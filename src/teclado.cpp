// teclado.cpp — Lógica del teclado del T-Deck (ver teclado.h). Sin Arduino ni LVGL.
#include <string.h>
#include "teclado.h"
#include "textos.h"

// Mapa de la matriz, copiado del firmware oficial del teclado (Keyboard_ESP32C3.ino).
// 0 = tecla especial (modificador, Intro, Retroceso, micrófono).
static const char MAPA_LETRAS[KB_COLS][KB_FILAS] = {
    {'q', 'w', 0,   'a', 0,   ' ', 0  },
    {'e', 's', 'd', 'p', 'x', 'z', 0  },
    {'r', 'g', 't', 0,   'v', 'c', 'f'},
    {'u', 'h', 'y', 0,   'b', 'n', 'j'},
    {'o', 'l', 'i', 0,   '$', 'm', 'k'},
};
static const char MAPA_SIMBOLOS[KB_COLS][KB_FILAS] = {
    {'#', '1', 0,   '*', 0,   0,   '0'},
    {'2', '4', '5', '@', '8', '7', 0  },
    {'3', '/', '(', 0,   '?', '9', '6'},
    {'_', ':', ')', 0,   '!', ',', ';'},
    {'+', '"', '-', 0,   0,   '.', '\''},
};
// Posiciones especiales (columna, fila)
#define K_SYM(c, r)    ((c) == 0 && (r) == 2)
#define K_ALT(c, r)    ((c) == 0 && (r) == 4)
#define K_MIC(c, r)    ((c) == 0 && (r) == 6)
#define K_SHIFT(c, r)  (((c) == 1 && (r) == 6) || ((c) == 2 && (r) == 3))
#define K_ENTER(c, r)  ((c) == 3 && (r) == 3)
#define K_BORRAR(c, r) ((c) == 4 && (r) == 3)

static const uint32_t DOBLE_TOQUE_MS = 600;   // dos toques en menos de esto = fijado
static const uint32_t TOQUE_MAX_MS = 800;     // mantener un modificador más tiempo no es un toque

const char *teclado_nombre(uint8_t c, uint8_t r)
{
    static char una[2];
    if (c >= KB_COLS || r >= KB_FILAS) return "?";
    if (K_SYM(c, r)) return TXT(SYM);
    if (K_ALT(c, r)) return TXT(ALT);
    if (K_MIC(c, r)) return TXT(MICROFONO);
    if (K_SHIFT(c, r)) return c == 1 ? TXT(MAYUS_IZQ) : TXT(MAYUS_DER);
    if (K_ENTER(c, r)) return TXT(INTRO_2);
    if (K_BORRAR(c, r)) return TXT(RETROCESO);
    if (MAPA_LETRAS[c][r] == ' ') return TXT(ESPACIO);
    una[0] = MAPA_LETRAS[c][r];
    una[1] = 0;
    return una;
}

bool teclado_posicion(char letra, uint8_t *col, uint8_t *fila)
{
    for (uint8_t c = 0; c < KB_COLS; c++)
        for (uint8_t r = 0; r < KB_FILAS; r++)
            if (MAPA_LETRAS[c][r] == letra) { *col = c; *fila = r; return true; }
    return false;
}

// ñ, tildes, ü, ¿, ¡  (código Unicode; 0 si la tecla no tiene versión española)
uint32_t teclado_componer(uint32_t c)
{
    switch (c) {
    case 'n': return 0xF1;  case 'N': return 0xD1;   // ñ Ñ
    case 'a': return 0xE1;  case 'A': return 0xC1;   // á Á
    case 'e': return 0xE9;  case 'E': return 0xC9;   // é É
    case 'i': return 0xED;  case 'I': return 0xCD;   // í Í
    case 'o': return 0xF3;  case 'O': return 0xD3;   // ó Ó
    case 'u': return 0xFA;  case 'U': return 0xDA;   // ú Ú
    case 'y': return 0xFC;  case 'Y': return 0xDC;   // ü Ü
    case '?': return 0xBF;                           // ¿
    case '!': return 0xA1;                           // ¡
    default:  return 0;
    }
}

// Letras con versión por pulsación larga (sin la y).
static bool candidata_larga(uint32_t c)
{
    switch (c) {
    case 'n': case 'a': case 'e': case 'i': case 'o': case 'u':
    case 'N': case 'A': case 'E': case 'I': case 'O': case 'U':
    case '?': case '!':
        return true;
    default:
        return false;
    }
}

static bool es_tecla_real(uint32_t r) { return r != 0 && r < RES_ESPECIAL; }

// --- Estado -------------------------------------------------------------------
struct ModTecla {
    bool fisico;         // pulsado ahora mismo
    EstadoMod estado;    // libre / una vez / fijo
    bool usado;          // se usó en combinación mientras estaba pulsado
    uint32_t t_pulsado;  // cuándo se pulsó
    uint32_t t_toque;    // cuándo terminó el último toque (para el doble toque)
};

struct Pendiente {
    bool activa;       // hay una letra esperando a saber si es pulsación larga
    bool disparada;    // ya salió su versión larga (ñ, á...)
    uint8_t col, fila, mods;
    uint32_t t;
    uint32_t base;     // la letra normal (ya con mayúscula si tocaba)
};

static ModTecla s_mod[MOD_N];
static Pendiente s_larga;
static uint8_t s_prev[KB_COLS];
static uint32_t s_t_suelta[KB_COLS][KB_FILAS];   // cuándo se soltó cada tecla (filtro de repeticiones)
static bool s_hay_suelta[KB_COLS][KB_FILAS];
static uint8_t s_ignorada[KB_COLS];              // teclas cuya pulsación se ignoró
static bool s_muerta = false;                    // modo tecla: se pulsó '$'
static uint8_t s_ult_byte = 0;
static uint32_t s_t_ult_byte = 0;

void teclado_reiniciar()
{
    memset(s_prev, 0, sizeof(s_prev));
    memset(s_ignorada, 0, sizeof(s_ignorada));
    memset(s_hay_suelta, 0, sizeof(s_hay_suelta));
    memset(&s_larga, 0, sizeof(s_larga));
    for (int m = 0; m < MOD_N; m++) {
        s_mod[m].fisico = false;
        s_mod[m].usado = false;
    }
    s_muerta = false;
}

EstadoMod teclado_estado_mod(Modificador m) { return m < MOD_N ? s_mod[m].estado : MOD_LIBRE; }
void teclado_set_estado_mod(Modificador m, EstadoMod e) { if (m < MOD_N) s_mod[m].estado = e; }
void teclado_aviso_tocado(Modificador m)
{
    if (m < MOD_N) s_mod[m].estado = (s_mod[m].estado == MOD_UNA_VEZ) ? MOD_FIJO : MOD_LIBRE;
}
bool teclado_muerta_pendiente() { return s_muerta; }

static bool mod_efectivo(Modificador m) { return s_mod[m].fisico || s_mod[m].estado != MOD_LIBRE; }

static int mod_de_tecla(uint8_t c, uint8_t r)
{
    if (K_SHIFT(c, r)) return MOD_MAYUS;
    if (K_ALT(c, r)) return MOD_ALT;
    if (K_SYM(c, r)) return MOD_SYM;
    return -1;
}

static uint8_t mods_efectivos()
{
    return (mod_efectivo(MOD_SYM) ? 1 : 0) | (mod_efectivo(MOD_ALT) ? 2 : 0) | (mod_efectivo(MOD_MAYUS) ? 4 : 0);
}

static void emitir(uint32_t res, uint8_t c, uint8_t r, uint8_t mods, const SalidaTeclado &s)
{
    if (es_tecla_real(res) && s.tecla) s.tecla(res);
    if (s.evento) s.evento(0, c, r, mods, 0, res);
}

// --- Modo raw -----------------------------------------------------------------
static void soltar_mod(Modificador m, uint8_t c, uint8_t r, uint32_t t, const uint8_t *ahora,
                       const ConfigAcc &acc, const SalidaTeclado &s)
{
    // Mayús tiene dos teclas: si la otra sigue pulsada, no se ha soltado.
    if (m == MOD_MAYUS && ((ahora[1] & (1 << 6)) || (ahora[2] & (1 << 3)))) return;
    ModTecla &k = s_mod[m];
    k.fisico = false;
    bool toque = !k.usado && (t - k.t_pulsado) < TOQUE_MAX_MS;
    k.usado = false;
    if (!toque) return;
    uint32_t res = 0;
    if (acc.persistentes) {
        switch (k.estado) {
        case MOD_LIBRE:
            k.estado = MOD_UNA_VEZ;
            k.t_toque = t;
            res = RES_MOD_UNA_VEZ;
            break;
        case MOD_UNA_VEZ:
            if (t - k.t_toque <= DOBLE_TOQUE_MS) {
                k.estado = MOD_FIJO;
                res = RES_MOD_FIJO;
            } else {
                k.estado = MOD_LIBRE;
                res = RES_MOD_LIBRE;
            }
            break;
        case MOD_FIJO:
            k.estado = MOD_LIBRE;
            res = RES_MOD_LIBRE;
            break;
        }
    } else if (k.estado != MOD_LIBRE) {
        // Sin teclas persistentes, un toque solo quita lo que quedase activo
        // (p. ej. el Bloq Mayús puesto desde la capa «ñá» del teclado en pantalla).
        k.estado = MOD_LIBRE;
        res = RES_MOD_LIBRE;
    }
    if (s.evento) s.evento(0, c, r, 0, 0, res);
}

// Resultado de una tecla normal con los modificadores efectivos.
static uint32_t resultado_tecla(uint8_t c, uint8_t r, bool sym, bool alt, bool shift, const SalidaTeclado &s)
{
    if (K_ENTER(c, r)) return TK_INTRO;
    if (K_BORRAR(c, r)) return TK_BORRAR;
    if (K_MIC(c, r) && !sym) return RES_MICRO;   // micrófono: solo un aviso (la Grabadora), nunca una letra
    char base = MAPA_LETRAS[c][r];
    uint32_t ch = sym ? (uint32_t)MAPA_SIMBOLOS[c][r] : (uint32_t)base;
    if (!ch) return 0;
    if (shift && ch >= 'a' && ch <= 'z') ch -= 32;
    if (alt && !sym) {
        if (base == 'c') return TK_SALIR;                         // Alt+C = Salir
        if (base == 'b') {                                        // Alt+B = luz del teclado
            if (s_mod[MOD_ALT].fisico) return 0;                  //   (con Alt mantenido ya lo hace el teclado)
            if (s.luz) s.luz();
            return RES_LUZ;
        }
        // Foco con Alt: solo W y S (Alt+a es "á": Alt+vocal = tilde).
        if (base == 'w') return TK_ANTERIOR;
        if (base == 's') return TK_SIGUIENTE;
    }
    if (alt) {
        uint32_t comp = teclado_componer(ch);                     // Alt+n = ñ, Alt+vocal = tilde...
        if (comp) return comp;
    }
    return ch;
}

// Si hay una letra esperando, sale ya como letra normal (otra tecla se ha pulsado).
static void resolver_larga(const SalidaTeclado &s)
{
    if (s_larga.activa && !s_larga.disparada) emitir(s_larga.base, s_larga.col, s_larga.fila, s_larga.mods, s);
    s_larga.activa = false;
}

void teclado_raw(const uint8_t *ahora, uint32_t t, const ConfigAcc &acc, const SalidaTeclado &s)
{
    // 1) Teclas soltadas (primero: así el orden de las letras se respeta)
    for (uint8_t c = 0; c < KB_COLS; c++) {
        uint8_t sueltas = s_prev[c] & ~ahora[c];
        for (uint8_t r = 0; sueltas && r < KB_FILAS; r++) {
            uint8_t bit = 1 << r;
            if (!(sueltas & bit)) continue;
            int m = mod_de_tecla(c, r);
            if (m >= 0) {
                soltar_mod((Modificador)m, c, r, t, ahora, acc, s);
                continue;
            }
            if (s_ignorada[c] & bit) {           // su pulsación se ignoró: tampoco cuenta al soltar
                s_ignorada[c] &= ~bit;
                continue;
            }
            s_t_suelta[c][r] = t;
            s_hay_suelta[c][r] = true;
            if (s_larga.activa && s_larga.col == c && s_larga.fila == r) {
                if (!s_larga.disparada) emitir(s_larga.base, c, r, s_larga.mods, s);   // toque corto: letra normal
                s_larga.activa = false;
            }
        }
    }

    // 2) Teclas pulsadas
    for (uint8_t c = 0; c < KB_COLS; c++) {
        uint8_t nuevas = ahora[c] & ~s_prev[c];
        for (uint8_t r = 0; nuevas && r < KB_FILAS; r++) {
            uint8_t bit = 1 << r;
            if (!(nuevas & bit)) continue;
            int m = mod_de_tecla(c, r);
            if (m >= 0) {
                resolver_larga(s);
                ModTecla &k = s_mod[m];
                if (!k.fisico) {
                    k.fisico = true;
                    k.t_pulsado = t;
                    k.usado = false;
                }
                continue;
            }
            // Filtro de repeticiones: la misma tecla otra vez demasiado pronto.
            if (acc.rebote_ms && s_hay_suelta[c][r] && t - s_t_suelta[c][r] < acc.rebote_ms) {
                s_ignorada[c] |= bit;
                if (s.evento) s.evento(0, c, r, mods_efectivos(), 0, RES_IGNORADA);
                continue;
            }
            resolver_larga(s);

            bool sym = mod_efectivo(MOD_SYM), alt = mod_efectivo(MOD_ALT), shift = mod_efectivo(MOD_MAYUS);
            uint8_t mods = mods_efectivos();
            for (int i = 0; i < MOD_N; i++) {
                if (s_mod[i].fisico) s_mod[i].usado = true;                     // combinación clásica
                if (s_mod[i].estado == MOD_UNA_VEZ) s_mod[i].estado = MOD_LIBRE; // se gasta con esta tecla
            }
            uint32_t res = resultado_tecla(c, r, sym, alt, shift, s);
            if (acc.pulsacion_larga && !alt && candidata_larga(res)) {
                s_larga.activa = true;                 // espera: ¿toque o pulsación larga?
                s_larga.disparada = false;
                s_larga.col = c;
                s_larga.fila = r;
                s_larga.mods = mods;
                s_larga.t = t;
                s_larga.base = res;
                continue;
            }
            emitir(res, c, r, mods, s);
        }
    }
    memcpy(s_prev, ahora, KB_COLS);

    // 3) ¿Ha llegado la pulsación larga?
    if (s_larga.activa && !s_larga.disparada && t - s_larga.t >= acc.larga_ms) {
        uint32_t comp = teclado_componer(s_larga.base);
        emitir(comp ? comp : s_larga.base, s_larga.col, s_larga.fila, s_larga.mods, s);
        s_larga.disparada = true;   // al soltarla ya no sale nada más
    }
}

// --- Modo tecla (firmware antiguo): un carácter ASCII por pulsación -----------
// Aquí no hay teclas persistentes ni pulsación larga (el teclado no avisa de
// los modificadores ni de cuándo se suelta una tecla).
void teclado_byte(uint8_t b, uint32_t t, const ConfigAcc &acc, const SalidaTeclado &s)
{
    if (b == 0) return;
    if (acc.rebote_ms && b == s_ult_byte && t - s_t_ult_byte < acc.rebote_ms) {
        if (s.evento) s.evento(1, 0, 0, 0, b, RES_IGNORADA);
        return;
    }
    s_ult_byte = b;
    s_t_ult_byte = t;

    uint32_t ultimo = 0;
    auto meter = [&](uint32_t k) {
        if (s.tecla) s.tecla(k);
        ultimo = k;
    };

    uint32_t k = 0;
    switch (b) {
    case 0x0D: k = TK_INTRO; break;
    case 0x08: k = TK_BORRAR; break;
    case 0x0C: k = TK_SALIR; break;            // Alt+C = Salir
    default:
        if (b >= 0x20 && b <= 0x7E) k = b;
        break;
    }
    // Bloq Mayús (puesto desde la capa «ñá» del teclado en pantalla) también vale aquí.
    if (s_mod[MOD_MAYUS].estado != MOD_LIBRE && k >= 'a' && k <= 'z') k -= 32;

    if (k == 0) {
        // byte desconocido: no se usa
    } else if (k < 0x20) {                     // tecla especial: cancela la tecla muerta
        if (s_muerta) { s_muerta = false; meter('$'); }
        meter(k);
    } else if (s_muerta) {
        s_muerta = false;
        uint32_t c = (k == '$') ? '$' : teclado_componer(k);
        if (c) {
            meter(c);
        } else {
            meter('$');
            meter(k);
        }
    } else if (k == '$') {
        s_muerta = true;
        ultimo = RES_TECLA_MUERTA;
    } else {
        meter(k);
    }
    if (s.evento) s.evento(1, 0, 0, 0, b, ultimo);
}

// --- Gestos con el dedo ------------------------------------------------------------------------------------------
// De izquierda a derecha (Atrás): los mismos números de siempre (35 px para saberlo, 70 px para que cuente).
// Hacia abajo sobre el teclado: 22 px para saberlo (menos que una fila de teclas: así una tecla tocada con el dedo
// un poco torcido no se pierde) y 30 px para cerrarlo. Los dos, más rectos que en diagonal.
static int absoluto(int v) { return v < 0 ? -v : v; }

Gesto gesto_en_curso(int dx, int dy, int y0, int zona_teclado)
{
    if (dx > 35 && absoluto(dy) * 2 < dx) return GESTO_ATRAS;
    if (zona_teclado > 0 && y0 >= zona_teclado && dy > 22 && absoluto(dx) * 2 < dy) return GESTO_BAJAR_TECLADO;
    return GESTO_NADA;
}

bool gesto_completo(Gesto g, int dx, int dy)
{
    if (g == GESTO_ATRAS) return dx > 70;
    if (g == GESTO_BAJAR_TECLADO) return dy > 30;
    return false;
}

// --- Atajo del micrófono: dos pulsaciones seguidas ------------------------------------------------------------------
bool mic_doble_pulsar(MicDoble &m, uint32_t ahora, bool tragada)
{
    if ((m.trag & 4u) && (uint16_t)((uint16_t)ahora - m.t) < MIC_DOBLE_MS) {
        if (m.dobles < 9) m.dobles++;
        m.trag = (uint8_t)((m.trag & 1u) ? 2u : 0u);   // (y ninguna esperando)
        return false;
    }
    m.t = (uint16_t)ahora;
    m.trag = (uint8_t)(4u | (tragada ? 1u : 0u) | (m.trag & 2u));
    return !tragada;
}

uint8_t mic_doble_tomar(MicDoble &m, bool *primera_tragada)
{
    uint8_t k = m.dobles;
    m.dobles = 0;
    if (primera_tragada) *primera_tragada = (m.trag & 2u) != 0;
    return k;
}
