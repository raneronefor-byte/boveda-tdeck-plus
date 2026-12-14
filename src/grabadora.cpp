// grabadora.cpp — Lo que se calcula en la Grabadora de voz. Ver grabadora.h.
#include "grabadora.h"
#include "idioma.h"
#include "textos.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

uint32_t grab_segundos_posibles(uint64_t libres)
{
    if (libres <= GRAB_MARGEN_SD) return 0;
    // Cada segundo ocupa 32 000 bytes de audio + las etiquetas de sus bloques (16 B cada 8 KB: menos de 64 B).
    uint64_t s = (libres - GRAB_MARGEN_SD) / (GRAB_BYTES_S + 64u);
    return s > GRAB_MAX_S ? GRAB_MAX_S : (uint32_t)s;
}

void grab_tiempo(uint32_t ms, char *out, size_t n)
{
    uint32_t s = ms / 1000u;
    if (s >= 3600u) snprintf(out, n, "%u:%02u:%02u", (unsigned)(s / 3600u), (unsigned)(s / 60u % 60u), (unsigned)(s % 60u));
    else snprintf(out, n, "%u:%02u", (unsigned)(s / 60u), (unsigned)(s % 60u));
}

static void poner32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static void poner16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

void grab_cabecera_wav(uint8_t out[GRAB_WAV_CAB], uint32_t n_bytes)
{
    memcpy(out, NO_T("RIFF"), 4);
    poner32(out + 4, 36u + n_bytes);
    memcpy(out + 8, NO_T("WAVEfmt "), 8);
    poner32(out + 16, 16);              // tamaño del bloque "fmt "
    poner16(out + 20, 1);               // PCM
    poner16(out + 22, 1);               // mono
    poner32(out + 24, GRAB_HZ);
    poner32(out + 28, GRAB_BYTES_S);    // bytes por segundo
    poner16(out + 32, 2);               // bytes por muestra
    poner16(out + 34, 16);              // bits
    memcpy(out + 36, "data", 4);
    poner32(out + 40, n_bytes);
}

void grab_nombre(char *out, size_t n, uint8_t dia, uint8_t mes, uint8_t hora, uint8_t min, uint32_t numero)
{
    if (dia >= 1 && dia <= 31 && mes >= 1 && mes <= 12 && hora < 24 && min < 60) {
        char f[24];   // «7 dic» · «Dec 7»
        snprintf(out, n, TXT(GRABACION), idioma_fecha(f, sizeof(f), FECHA_CORTA, 0, mes, dia), (unsigned)hora,
                 (unsigned)min);
    } else
        snprintf(out, n, TXT(GRABACION_2), (unsigned)numero);
}

uint8_t grab_ganancia(uint8_t sens)
{
    static const uint8_t G[GRAB_SENS_N] = {4, 8, 11};   // 12 dB, 24 dB y 33 dB
    return G[sens < GRAB_SENS_N ? sens : GRAB_SENS_DEF];
}

const char *grab_sens_texto(uint8_t sens)
{
    static const IdTexto T[GRAB_SENS_N] = {TX_BAJA, TX_MEDIA, TX_ALTA};
    return texto_de(T[sens < GRAB_SENS_N ? sens : GRAB_SENS_DEF]);
}

const char *grab_ruta_texto(uint8_t ruta)
{
    if (ruta == MIC_RUTA_LOS4) return TXT(LOS_4);   // «los 4» · «all 4»
    static const char *const T[MIC_RUTA_N] = {"1-2", "3-4", ""};
    return ruta < MIC_RUTA_N ? T[ruta] : "?";
}

static int16_t tope16(int32_t v) { return (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v); }

// Paso alto de 80 Hz (Butterworth de 2.º orden, transformación bilineal con fs = 16 kHz y Q = 0,7071). Coeficientes
// en Q30: b0 = b2 = 0,97803048, b1 = −2·b0, a1 = −1,95557824, a2 = 0,95654368. A 50 Hz quita 8,8 dB; a 10 Hz, 36 dB.
static const int64_t HPF_B0 = 1050152231;
static const int64_t HPF_A1 = -2099786147;
static const int64_t HPF_A2 = 1027080952;

// --- Zumbido: filtro de muesca (v0.7.11) ---------------------------------------------------------------------------
// H(z) = (1 − 2·cos(w0)·z⁻¹ + z⁻²) / (1 + α − 2·cos(w0)·z⁻¹ + (1 − α)·z⁻²), con α = sin(w0) / (2·Q) y Q = f / ancho
// (Audio EQ Cookbook de R. Bristow-Johnson). Los coeficientes se calculan una vez (en double) y van en Q30.
void muesca_preparar(Muesca *m, float hz)
{
    *m = Muesca();
    if (!(hz >= (float)ZUM_HZ_MIN && hz <= (float)ZUM_HZ_MAX)) return;   // (también si no es un número)
    double ancho = hz / 10.0 < 50.0 ? 50.0 : hz / 10.0;
    double q = hz / ancho, w0 = 2.0 * M_PI * hz / (double)GRAB_HZ, alfa = sin(w0) / (2.0 * q), a0 = 1.0 + alfa;
    const double Q30 = 1073741824.0;
    m->b0 = (int32_t)lround(Q30 / a0);
    m->b1 = (int32_t)lround(-2.0 * cos(w0) / a0 * Q30);   // |b1| < 2: cabe en Q30 con signo
    m->a2 = (int32_t)lround((1.0 - alfa) / a0 * Q30);
    m->activa = true;
}

int32_t muesca_paso(Muesca *m, int32_t x)
{
    // y = b0·(x + x2) + b1·(x1 − y1) − a2·y2 (b2 = b0, a1 = b1). Señal en Q8 (< 2^26) y coeficientes en Q30 (< 2^31):
    // cada producto, por debajo de 2^57, cabe de sobra en 64 bits.
    int64_t acc = (int64_t)m->b0 * ((int64_t)x + m->x2) + (int64_t)m->b1 * ((int64_t)m->x1 - m->y1) -
                  (int64_t)m->a2 * m->y2;
    int32_t y = (int32_t)((acc + (1LL << 29)) >> 30);
    m->x2 = m->x1;
    m->x1 = x;
    m->y2 = m->y1;
    m->y1 = y;
    return y;
}

void grab_filtro_zumbido(FiltroDc *f, const uint16_t hz[ZUM_MAX])
{
    for (uint32_t i = 0; i < ZUM_MAX; i++) muesca_preparar(&f->zum[i], hz ? (float)hz[i] : 0.0f);
}

size_t grab_mezclar(const int16_t *estereo, size_t tramas, int16_t *mono, FiltroDc *f, uint16_t *pico)
{
    uint16_t p = pico ? *pico : 0;
    for (size_t i = 0; i < tramas; i++) {
        int32_t x = (int32_t)estereo[2 * i] + (int32_t)estereo[2 * i + 1];
        // y = b0·(x − 2·x1 + x2) − a1·y1 − a2·y2, con la señal en Q8 (los productos caben de sobra en 64 bits).
        int64_t acc = HPF_B0 * ((int64_t)(x - 2 * f->x1 + f->x2) * 256) - HPF_A1 * (int64_t)f->y1 -
                      HPF_A2 * (int64_t)f->y2;
        int32_t y = (int32_t)((acc + (1LL << 29)) >> 30);   // Q8
        f->x2 = f->x1;
        f->x1 = x;
        f->y2 = f->y1;
        f->y1 = y;
        for (uint32_t k = 0; k < ZUM_MAX; k++)
            if (f->zum[k].activa) y = muesca_paso(&f->zum[k], y);
        int16_t m = tope16((y + 128) >> 8);
        mono[i] = m;
        uint16_t a = (uint16_t)(m < 0 ? -(int32_t)m : m);
        if (a > p) p = a;
    }
    if (pico) *pico = p;
    return tramas;
}

// --- Zumbido: espectro y tonos fijos (v0.7.11) ---------------------------------------------------------------------
#define ZUM_ALREDEDOR 24u   // casillas a cada lado para medir el ruido (unos 190 Hz)
#define ZUM_HUECO     3u    // las del propio pico (la ventana de Hann lo reparte en ±2), fuera de esa cuenta

// Trabajo (en floats): re[N], im[N], ventana[N], giros (cos y sin, N/2 cada uno) y la suma[ZUM_BINS].
size_t zum_trabajo_bytes() { return (4u * ZUM_N + ZUM_BINS) * sizeof(float); }

// FFT compleja de ZUM_N puntos, en el sitio (radix 2), con los giros ya calculados: gc[k] − i·gs[k] = e^(−2πik/N).
static void fft(float *re, float *im, const float *gc, const float *gs)
{
    const uint32_t N = ZUM_N;
    for (uint32_t i = 1, j = 0; i < N; i++) {   // orden de bits al revés
        uint32_t bit = N >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) {
            float t = re[i];
            re[i] = re[j];
            re[j] = t;
            t = im[i];
            im[i] = im[j];
            im[j] = t;
        }
    }
    for (uint32_t len = 2; len <= N; len <<= 1) {
        uint32_t mitad = len / 2, paso = N / len;
        for (uint32_t i = 0; i < N; i += len)
            for (uint32_t k = 0; k < mitad; k++) {
                float wr = gc[k * paso], wi = gs[k * paso];
                uint32_t a = i + k, b = a + mitad;
                float tr = re[b] * wr - im[b] * wi, ti = re[b] * wi + im[b] * wr;
                re[b] = re[a] - tr;
                im[b] = im[a] - ti;
                re[a] += tr;
                im[a] += ti;
            }
    }
}

bool zum_espectro(const int16_t *x, size_t n, float *db, void *trabajo)
{
    if (!x || !db || !trabajo || n < ZUM_N) return false;
    const uint32_t N = ZUM_N, H = ZUM_N / 2u;
    float *re = (float *)trabajo, *im = re + N, *ventana = im + N, *gc = ventana + N, *gs = gc + H, *suma = gs + H;
    for (uint32_t i = 0; i < N; i++) ventana[i] = (float)(0.5 - 0.5 * cos(2.0 * M_PI * i / N));   // Hann
    for (uint32_t k = 0; k < H; k++) {
        gc[k] = (float)cos(2.0 * M_PI * k / N);
        gs[k] = (float)-sin(2.0 * M_PI * k / N);
    }
    for (uint32_t k = 0; k < ZUM_BINS; k++) suma[k] = 0;
    uint32_t trozos = 0;
    for (size_t ini = 0; ini + N <= n; ini += H) {   // trozos solapados a la mitad
        for (uint32_t i = 0; i < N; i++) {
            re[i] = (float)x[ini + i] * ventana[i];
            im[i] = 0;
        }
        fft(re, im, gc, gs);
        for (uint32_t k = 0; k < ZUM_BINS; k++) suma[k] += re[k] * re[k] + im[k] * im[k];
        trozos++;
    }
    for (uint32_t k = 0; k < ZUM_BINS; k++) db[k] = 10.0f * log10f(suma[k] / (float)trozos + 1e-3f);
    return true;
}

float zum_sobresale(const float *db, uint32_t k)
{
    if (k == 0 || k >= ZUM_BINS) return 0;
    float v[2 * ZUM_ALREDEDOR];
    uint32_t n = 0;
    uint32_t j0 = k > ZUM_ALREDEDOR ? k - ZUM_ALREDEDOR : 1u;   // (sin la continua)
    for (uint32_t j = j0; j <= k + ZUM_ALREDEDOR && j < ZUM_BINS; j++) {
        if (j + ZUM_HUECO >= k && j <= k + ZUM_HUECO) continue;
        v[n++] = db[j];
    }
    if (n < 8) return 0;
    for (uint32_t i = 1; i < n; i++) {   // (pocos valores: basta con insertar en orden)
        float t = v[i];
        uint32_t j = i;
        for (; j > 0 && v[j - 1] > t; j--) v[j] = v[j - 1];
        v[j] = t;
    }
    float mediana = (n & 1u) ? v[n / 2] : 0.5f * (v[n / 2 - 1] + v[n / 2]);
    return db[k] - mediana;
}

static uint32_t casilla(float hz)
{
    long k = lroundf(hz * (float)ZUM_N / (float)GRAB_HZ);
    if (k < 1) k = 1;
    if (k > (long)ZUM_BINS - 2) k = (long)ZUM_BINS - 2;
    return (uint32_t)k;
}

// Lo que más sobresale entre las casillas k−1, k y k+1 (1 ≤ k ≤ ZUM_BINS − 2).
static float mejor_cerca(const float *db, uint32_t k)
{
    float m = zum_sobresale(db, k);
    float a = zum_sobresale(db, k - 1), b = zum_sobresale(db, k + 1);
    if (a > m) m = a;
    if (b > m) m = b;
    return m;
}

float zum_sobresale_hz(const float *db, float hz) { return mejor_cerca(db, casilla(hz)); }

size_t zum_buscar(const float *db_a, const float *db_b, float min_db, ZumTono *out, size_t max)
{
    size_t n = 0;
    uint32_t k0 = casilla((float)ZUM_HZ_MIN), k1 = casilla((float)ZUM_HZ_MAX);
    uint32_t kk[8];   // casilla de cada tono de 'out' (para no repetir el mismo)
    if (max > 8) max = 8;
    for (uint32_t k = k0; k <= k1; k++) {
        if (!(db_a[k] > db_a[k - 1] && db_a[k] >= db_a[k + 1])) continue;   // un pico en la primera mitad…
        float sa = zum_sobresale(db_a, k);
        if (sa < min_db) continue;
        float sb = mejor_cerca(db_b, k);                                   // …y en la segunda, en el mismo sitio
        if (sb < min_db) continue;
        float s = sa < sb ? sa : sb;
        // Frecuencia entre casillas: parábola por las tres de alrededor (media de las dos mitades, en dB).
        float l0 = 0.5f * (db_a[k - 1] + db_b[k - 1]), l1 = 0.5f * (db_a[k] + db_b[k]),
              l2 = 0.5f * (db_a[k + 1] + db_b[k + 1]), den = l0 - 2.0f * l1 + l2, d = 0;
        if (den < 0) d = 0.5f * (l0 - l2) / den;
        if (d > 0.5f) d = 0.5f;
        if (d < -0.5f) d = -0.5f;
        ZumTono t = {((float)k + d) * (float)GRAB_HZ / (float)ZUM_N, s};
        // ¿El mismo tono que uno ya visto (a 3 casillas o menos)? Se queda el que más sobresale.
        size_t igual = n;
        for (size_t i = 0; i < n; i++)
            if (k - kk[i] <= ZUM_HUECO) igual = i;   // (k crece: kk[i] <= k)
        if (igual < n) {
            if (out[igual].db >= s) continue;
            for (size_t i = igual; i + 1 < n; i++) {   // se quita el de antes y se mete este en su sitio
                out[i] = out[i + 1];
                kk[i] = kk[i + 1];
            }
            n--;
        }
        size_t pos = n;   // en orden: del que más sobresale al que menos
        while (pos > 0 && out[pos - 1].db < s) pos--;
        if (pos >= max) continue;
        if (n == max) n--;   // el último se cae
        for (size_t i = n; i > pos; i--) {
            out[i] = out[i - 1];
            kk[i] = kk[i - 1];
        }
        out[pos] = t;
        kk[pos] = k;
        n++;
    }
    return n;
}

// --- Nivel de la voz ------------------------------------------------------------------------------------------
// Franjas de un cuarto de octava (1,5 dB): la 0, picos de menos de 16; luego 4 por cada potencia de 2.
static uint32_t franja(uint16_t p)
{
    if (p < 16) return 0;
    uint32_t msb = 31u - (uint32_t)__builtin_clz((unsigned)p);   // 4..14
    uint32_t frac = ((uint32_t)p >> (msb - 2u)) & 3u;
    uint32_t b = (msb - 4u) * 4u + frac + 1u;
    return b < NIVEL_BINS ? b : NIVEL_BINS - 1u;
}

static uint16_t techo_franja(uint32_t b)
{
    if (b == 0) return 15;
    uint32_t msb = (b - 1u) / 4u + 4u, frac = (b - 1u) % 4u;
    uint32_t v = ((4u + frac + 1u) << (msb - 2u)) - 1u;
    return (uint16_t)(v > 32767u ? 32767u : v);
}

void nivel_empezar(MedidorNivel *m) { memset(m, 0, sizeof(*m)); }

void nivel_trozo(MedidorNivel *m, uint16_t pico)
{
    if (++m->trozos <= NIVEL_SALTAR) return;   // el micrófono aún está arrancando
    m->bins[franja(pico)]++;
}

uint16_t nivel_resultado(const MedidorNivel *m)
{
    uint64_t total = 0;
    for (uint32_t i = 0; i < NIVEL_BINS; i++) total += m->bins[i];
    if (!total) return 0;
    uint64_t hasta = (total * 98u + 99u) / 100u, suma = 0;   // el 98 % de los trozos (redondeando hacia arriba)
    for (uint32_t i = 0; i < NIVEL_BINS; i++) {
        suma += m->bins[i];
        if (suma >= hasta) return techo_franja(i);
    }
    return techo_franja(NIVEL_BINS - 1u);
}

uint16_t grab_ganancia_escucha(uint16_t nivel)
{
    if (!nivel) return 256;   // grabaciones de antes de la v0.7.10: tal cual
    uint32_t g = (16384u * 256u) / nivel;
    if (g < 256u) g = 256u;     // nunca se baja
    if (g > 2048u) g = 2048u;   // como mucho ×8 (+18 dB): el ruido del fondo sube igual
    return (uint16_t)g;
}

uint16_t grab_factor_volumen(uint8_t vol)
{
    static const uint16_t F[GRAB_VOL_MAX + 1] = {0, 16, 26, 40, 60, 90, 128, 180, 256, 362, 512};
    return F[vol > GRAB_VOL_MAX ? GRAB_VOL_MAX : vol];
}

void grab_a_estereo(const int16_t *mono, size_t n, uint8_t vol, int16_t *estereo, uint16_t ganancia)
{
    int32_t f = (int32_t)(((uint32_t)grab_factor_volumen(vol) * ganancia) / 256u);   // Q8 (hasta ×16)
    // De atrás hacia delante: así 'estereo' puede ser el mismo búfer que 'mono'.
    for (size_t i = n; i-- > 0;) {
        int16_t v = tope16(((int32_t)mono[i] * f) / 256);
        estereo[2 * i] = v;
        estereo[2 * i + 1] = v;
    }
}

// --- Copia descifrada en la PSRAM ----------------------------------------------------------------------------
bool copia_preparar(CopiaAudio *c, uint8_t *datos, uint32_t n)
{
    for (auto &h : c->hechos) h.store(0, std::memory_order_relaxed);
    c->leyendo.store(0, std::memory_order_relaxed);
    c->datos = datos;
    c->n = n;
    c->bloques = n / COPIA_BLOQUE + 1u;   // + el último (a medias, o vacío si n es múltiplo del bloque)
    if (!datos || !n || c->bloques > COPIA_MAX_BLOQUES) {
        c->datos = nullptr;
        c->n = c->bloques = 0;
        return false;
    }
    return true;
}

bool copia_hecho(const CopiaAudio *c, uint32_t bloque)
{
    if (bloque >= c->bloques) return false;
    return (c->hechos[bloque / 32u].load(std::memory_order_acquire) >> (bloque % 32u)) & 1u;
}

void copia_marcar(CopiaAudio *c, uint32_t bloque)
{
    if (bloque >= c->bloques) return;
    c->hechos[bloque / 32u].fetch_or(1u << (bloque % 32u), std::memory_order_release);
}

uint32_t copia_disponible(const CopiaAudio *c, uint32_t pos, uint32_t max)
{
    uint32_t r = 0, p = pos;
    while (p < c->n && r < max) {
        uint32_t i = p / COPIA_BLOQUE;
        if (!copia_hecho(c, i)) break;
        uint32_t fin = (i + 1u) * COPIA_BLOQUE;
        if (fin > c->n) fin = c->n;
        r += fin - p;
        p = fin;
    }
    return r > max ? max : r;
}

uint32_t copia_siguiente(const CopiaAudio *c)
{
    if (!c->bloques) return 0;
    uint32_t s = c->leyendo.load(std::memory_order_relaxed) / COPIA_BLOQUE;
    if (s >= c->bloques) s = 0;
    for (uint32_t k = 0; k < c->bloques; k++) {
        uint32_t b = s + k;
        if (b >= c->bloques) b -= c->bloques;
        if (!copia_hecho(c, b)) return b;
    }
    return c->bloques;
}

bool copia_completa(const CopiaAudio *c) { return c->bloques && copia_siguiente(c) == c->bloques; }

uint32_t copia_tam_bloque(const CopiaAudio *c, uint32_t i)
{
    if (i >= c->bloques) return 0;
    uint32_t ini = i * COPIA_BLOQUE;
    if (ini >= c->n) return 0;
    return c->n - ini < COPIA_BLOQUE ? c->n - ini : COPIA_BLOQUE;
}

bool anillo_preparar(Anillo *a, uint8_t *buf, uint32_t cap)
{
    if (!buf || cap < 2 || (cap & (cap - 1)) != 0) return false;
    a->buf = buf;
    a->cap = cap;
    a->metidos.store(0);
    a->sacados.store(0);
    return true;
}

uint32_t anillo_lleno(const Anillo *a)
{
    return a->metidos.load(std::memory_order_acquire) - a->sacados.load(std::memory_order_acquire);
}

uint32_t anillo_libre(const Anillo *a) { return a->cap - anillo_lleno(a); }

uint32_t anillo_meter(Anillo *a, const void *d, uint32_t n)
{
    uint32_t m = a->metidos.load(std::memory_order_relaxed);
    uint32_t libre = a->cap - (m - a->sacados.load(std::memory_order_acquire));
    if (n > libre) n = libre;
    uint32_t pos = m & (a->cap - 1), primero = a->cap - pos;
    if (primero > n) primero = n;
    memcpy(a->buf + pos, d, primero);
    memcpy(a->buf, (const uint8_t *)d + primero, n - primero);
    a->metidos.store(m + n, std::memory_order_release);
    return n;
}

uint32_t anillo_sacar(Anillo *a, void *d, uint32_t n)
{
    uint32_t s = a->sacados.load(std::memory_order_relaxed);
    uint32_t hay = a->metidos.load(std::memory_order_acquire) - s;
    if (n > hay) n = hay;
    uint32_t pos = s & (a->cap - 1), primero = a->cap - pos;
    if (primero > n) primero = n;
    memcpy(d, a->buf + pos, primero);
    memcpy((uint8_t *)d + primero, a->buf, n - primero);
    a->sacados.store(s + n, std::memory_order_release);
    return n;
}

int16_t grab_muestra_falsa(uint32_t i, uint32_t semilla)
{
    uint32_t x = (i + 1u) * 2654435761u ^ semilla;
    x ^= x >> 15;
    x *= 2246822519u;
    x ^= x >> 13;
    return (int16_t)(x >> 16);
}
