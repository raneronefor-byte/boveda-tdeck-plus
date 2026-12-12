// autoprueba_grab.cpp — Pruebas de la Grabadora de voz que no necesitan el micrófono ni el
// altavoz: el cifrado en flujo (7.3) con audio FALSO, la recuperación tras un corte de luz, el borrado seguro, la
// cabecera .wav, los límites de tiempo y espacio, la mezcla (con el filtro de 80 Hz), el filtro de muesca y la búsqueda
// del zumbido (v0.7.11), el nivel de la voz, el volumen, el anillo, la copia de la PSRAM para escuchar, la lectura
// rápida de la tarjeta y el reintento si la tarjeta falla una vez (v0.7.11). Las mismas en la Raspberry
// Pi (pruebas/prueba_grabadora.sh) y en el T-Deck (Diagnóstico → «Grabadora» y «Probarlo todo»). Todo en
// /carpeta_segura/prueba_diag/grab, que se borra al terminar; con una DEK de prueba (nunca la de la bóveda).
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "autoprueba.h"
#include "basedatos.h"
#include "flujo.h"
#include "grabadora.h"
#include "memoria.h"
#include "storage_seguro.h"
#ifdef ARDUINO
#include <Arduino.h>
#endif

#define DIR_GRAB DIR_PRUEBA_BOVEDA "/grab"
static const uint32_t SEMILLA = 0x5EED1234u;

__attribute__((format(printf, 3, 4))) static bool mal(char *d, size_t n, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(d, n, fmt, ap);
    va_end(ap);
    return false;
}

static void dek_prueba(uint8_t k[CLAVE_TAM], uint8_t v)
{
    for (int i = 0; i < CLAVE_TAM; i++) k[i] = (uint8_t)(0xA0 + i * 3 + v);
}

// Bytes de claro desde el byte 'desde': las muestras falsas en little-endian.
static void claro_falso(uint8_t *out, uint64_t desde, size_t n)
{
    for (size_t j = 0; j < n; j++) {
        uint64_t b = desde + j;
        uint16_t m = (uint16_t)grab_muestra_falsa((uint32_t)(b / 2), SEMILLA);
        out[j] = (uint8_t)(b & 1 ? m >> 8 : m);
    }
}

// Búferes de trabajo en la PSRAM (los dos bloques).
struct Bufs {
    uint8_t *claro = nullptr, *cif = nullptr;
    Bufs()
    {
        claro = (uint8_t *)mem_datos(FLUJO_BLOQUE);
        cif = (uint8_t *)mem_datos(FLUJO_BLOQUE_CIF);
    }
    ~Bufs()
    {
        free(claro);
        free(cif);
    }
    bool ok() const { return claro && cif; }
};

static void ruta_de(const char *nombre, char *out, size_t n) { snprintf(out, n, "%s/%s", DIR_GRAB, nombre); }

// Cambia un byte del archivo dándole la vuelta a sus 8 bits: así siempre queda distinto. (v0.7.11: antes se escribía
// un valor fijo, y 1 de cada 256 veces la prueba fallaba sin motivo: el byte cifrado, al azar, ya valía eso.)
static bool alterar_byte(const char *ruta, uint64_t pos)
{
    SsArchivo *a = ss_abrir(ruta, SS_MODIFICAR);
    uint8_t x = 0;
    bool ok = a && ss_leer_en(a, pos, &x, 1) == 1;
    x ^= 0xFFu;
    ok = ok && ss_escribir_en(a, pos, &x, 1);
    return ss_cerrar(a) && ok;
}

// Escribe un archivo en flujo con 'n' bytes de audio falso. Con 'cortar', solo la cabecera y los bloques llenos,
// sin el último (como si se fuera la luz) y 'basura' bytes de un bloque a medias detrás.
static bool escribir_falso(const char *ruta, const uint8_t dek[CLAVE_TAM], uint64_t n, bool cortar, size_t basura,
                           Bufs &b)
{
    Flujo f;
    if (!flujo_nuevo(&f, dek, CONT_GRABACION)) return false;
    SsArchivo *a = ss_abrir(ruta, SS_CREAR);
    bool ok = a && ss_escribir(a, f.cab, CONT_CAB);
    uint64_t hecho = 0;
    while (ok && n - hecho >= FLUJO_BLOQUE) {
        claro_falso(b.claro, hecho, FLUJO_BLOQUE);
        ok = flujo_cifrar(&f, b.claro, FLUJO_BLOQUE, false, b.cif) && ss_escribir(a, b.cif, FLUJO_BLOQUE_CIF);
        hecho += FLUJO_BLOQUE;
    }
    if (ok && !cortar) {
        size_t r = (size_t)(n - hecho);
        claro_falso(b.claro, hecho, r);
        ok = flujo_cifrar(&f, b.claro, r, true, b.cif) && ss_escribir(a, b.cif, r + TAG_TAM);
    } else if (ok && basura) {
        memset(b.cif, 0x5A, basura);
        ok = ss_escribir(a, b.cif, basura);
    }
    flujo_borrar(&f);
    return ss_cerrar(a) && ok;
}

// Lee el archivo entero comprobando cada bloque; 'n' = bytes de claro. 'falso': comprueba que es el audio falso.
static bool leer_entero(const char *ruta, const uint8_t dek[CLAVE_TAM], uint64_t *n, bool falso, Bufs &b,
                        uint8_t *marca_final = nullptr)
{
    *n = 0;
    SsArchivo *a = ss_abrir(ruta, SS_LEER);
    if (!a) return false;
    uint8_t cab[CONT_CAB];
    Flujo f;
    uint32_t llenos = 0, resto = 0;
    uint8_t tipo = 0;
    bool ok = ss_leer_en(a, 0, cab, CONT_CAB) == CONT_CAB && flujo_abrir(&f, dek, cab, &tipo) &&
              tipo == CONT_GRABACION && flujo_medir(ss_tam_abierto(a), &llenos, &resto);
    uint8_t *esperado = falso ? (uint8_t *)mem_datos(FLUJO_BLOQUE) : nullptr;
    if (falso && !esperado) ok = false;
    for (uint32_t i = 0; ok && i <= llenos; i++) {
        size_t k = 0;
        ok = flujo_leer_bloque(a, &f, i, llenos, resto, b.cif, b.claro, &k);
        if (ok && falso) {
            claro_falso(esperado, *n, k);
            ok = memcmp(esperado, b.claro, k) == 0;
        }
        *n += k;
    }
    if (ok && marca_final) {   // ¿con qué marca cierra? (1 normal, 2 tras un corte)
        size_t nf = resto + TAG_TAM;
        ok = ss_leer_en(a, flujo_pos(llenos), b.cif, nf) == nf;
        *marca_final = ok && flujo_descifrar(&f, llenos, FLUJO_ULTIMO, b.cif, nf, b.claro) ? 1 : 2;
    }
    free(esperado);
    flujo_borrar(&f);
    ss_cerrar(a);
    return ok;
}

// --- 1. Ida y vuelta -------------------------------------------------------------------------------------------
static bool t_ida_vuelta(char *d, size_t n)
{
    Bufs b;
    if (!b.ok()) return mal(d, n, "sin memoria");
    if (!ss_crear_carpeta(DIR_GRAB)) return mal(d, n, "no se pudo crear %s", DIR_GRAB);
    uint8_t dek[CLAVE_TAM];
    dek_prueba(dek, 0);
    static const uint32_t TAMS[] = {0, 1, 2, FLUJO_BLOQUE - 1, FLUJO_BLOQUE, FLUJO_BLOQUE + 1, 3 * FLUJO_BLOQUE + 100};
    char ruta[SS_RUTA_MAX];
    ruta_de("a.bvg", ruta, sizeof(ruta));
    for (uint32_t t : TAMS) {
        uint64_t leido = 0;
        if (!escribir_falso(ruta, dek, t, false, 0, b)) return mal(d, n, "no se pudo escribir %u bytes", (unsigned)t);
        long tam = ss_tamano(ruta);
        if (tam < 0 || (uint64_t)tam != flujo_tam(t)) return mal(d, n, "%u bytes ocupan %ld (deberían %llu)", (unsigned)t, tam,
                                                                  (unsigned long long)flujo_tam(t));
        if (!leer_entero(ruta, dek, &leido, true, b) || leido != t)
            return mal(d, n, "%u bytes no vuelven iguales (%llu)", (unsigned)t, (unsigned long long)leido);
    }
    snprintf(d, n, "%u tamaños (de 0 a 3 bloques y pico): cifrado por bloques de %u B y de vuelta, byte a byte",
             (unsigned)(sizeof(TAMS) / sizeof(TAMS[0])), (unsigned)FLUJO_BLOQUE);
    return true;
}

// --- 2. Nada en claro y sin nonces repetidos ----------------------------------------------------------------------
static bool t_sin_claro(char *d, size_t n)
{
    Bufs b;
    if (!b.ok()) return mal(d, n, "sin memoria");
    uint8_t dek[CLAVE_TAM];
    dek_prueba(dek, 0);
    char r1[SS_RUTA_MAX], r2[SS_RUTA_MAX];
    ruta_de("b1.bvg", r1, sizeof(r1));
    ruta_de("b2.bvg", r2, sizeof(r2));
    const uint32_t T = 2 * FLUJO_BLOQUE + 500;
    if (!escribir_falso(r1, dek, T, false, 0, b) || !escribir_falso(r2, dek, T, false, 0, b))
        return mal(d, n, "no se pudo escribir");
    size_t n1 = 0, n2 = 0;
    uint8_t *a1 = ss_leer(r1, &n1, 1u << 20), *a2 = ss_leer(r2, &n2, 1u << 20);
    bool ok = a1 && a2 && n1 == n2;
    // Ningún trozo de 16 bytes del audio falso aparece tal cual en la tarjeta.
    uint8_t muestra[16];
    for (uint32_t desde = 0; ok && desde + 16 <= T; desde += 997) {
        claro_falso(muestra, desde, 16);
        for (size_t i = 0; ok && i + 16 <= n1; i++) ok = memcmp(a1 + i, muestra, 16) != 0;
    }
    if (!ok) {
        free(a1);
        free(a2);
        return mal(d, n, "se ve audio sin cifrar en la tarjeta");
    }
    // El mismo audio dos veces: sal, prefijo del nonce y bloques distintos.
    bool distinto = memcmp(a1 + 8, a2 + 8, 39) != 0 && memcmp(a1 + CONT_CAB, a2 + CONT_CAB, 64) != 0;
    free(a1);
    free(a2);
    if (!distinto) return mal(d, n, "dos archivos con el mismo audio salen iguales (¿nonce repetido?)");
    snprintf(d, n, "ni un trozo del audio en claro; el mismo audio dos veces sale distinto (sal y nonce nuevos)");
    return true;
}

// --- 3. Manipulaciones ---------------------------------------------------------------------------------------------
static bool t_manipular(char *d, size_t n)
{
    Bufs b;
    if (!b.ok()) return mal(d, n, "sin memoria");
    uint8_t dek[CLAVE_TAM], otra[CLAVE_TAM];
    dek_prueba(dek, 0);
    dek_prueba(otra, 1);
    const uint32_t T = 3 * FLUJO_BLOQUE + 300;   // 3 llenos + el último
    char ruta[SS_RUTA_MAX];
    ruta_de("c.bvg", ruta, sizeof(ruta));
    if (!escribir_falso(ruta, dek, T, false, 0, b)) return mal(d, n, "no se pudo escribir");
    size_t m = 0;
    uint8_t *orig = ss_leer(ruta, &m, 1u << 20);
    if (!orig) return mal(d, n, "no se pudo leer");
    uint8_t *x = (uint8_t *)mem_datos(m + FLUJO_BLOQUE_CIF);
    if (!x) {
        free(orig);
        return mal(d, n, "sin memoria");
    }
    const char *fallo = nullptr;
    uint64_t leido = 0;
    for (int c = 0; c < 9 && !fallo; c++) {
        memcpy(x, orig, m);
        size_t tam = m;
        const char *que = "";
        const uint8_t *k = dek;
        switch (c) {
        case 0: x[flujo_pos(1) + 100] ^= 1; que = "un bit cambiado en un bloque"; break;
        case 1: x[5] ^= 1; que = "la cabecera cambiada (tipo)"; break;
        case 2: x[20] ^= 1; que = "la sal cambiada"; break;
        case 3:   // los bloques 0 y 1 cambiados de sitio
            memcpy(x + flujo_pos(0), orig + flujo_pos(1), FLUJO_BLOQUE_CIF);
            memcpy(x + flujo_pos(1), orig + flujo_pos(0), FLUJO_BLOQUE_CIF);
            que = "dos bloques cambiados de sitio";
            break;
        case 4: tam = (size_t)flujo_pos(3); que = "sin el último bloque (cortado)"; break;
        case 5: tam = (size_t)flujo_pos(2); que = "sin los dos últimos bloques"; break;
        case 6:   // un bloque de más (copia del 2) antes del último
            memcpy(x + flujo_pos(4), orig + flujo_pos(3), m - flujo_pos(3));
            memcpy(x + flujo_pos(3), orig + flujo_pos(2), FLUJO_BLOQUE_CIF);
            tam = m + FLUJO_BLOQUE_CIF;
            que = "un bloque repetido de más";
            break;
        case 7: k = otra; que = "otra DEK (otra bóveda)"; break;
        case 8: tam = (size_t)flujo_pos(3) - 100; que = "cortado a mitad de un bloque"; break;
        }
        char r2[SS_RUTA_MAX];
        ruta_de("c2.bvg", r2, sizeof(r2));
        SsArchivo *a = ss_abrir(r2, SS_CREAR);
        bool esc = a && ss_escribir(a, x, tam);
        if (!ss_cerrar(a) || !esc) fallo = "no se pudo escribir la copia";
        else if (leer_entero(r2, k, &leido, false, b)) fallo = que;
    }
    free(x);
    free(orig);
    if (fallo) return mal(d, n, "se aceptó: %s", fallo);
    snprintf(d, n, "9 manipulaciones rechazadas (bit cambiado, cabecera, sal, bloques de sitio, cortado, de más, otra DEK)");
    return true;
}

// --- 4. Recuperar tras un corte de luz (7.3) ----------------------------------------------------------------------
static bool t_recuperar(char *d, size_t n)
{
    Bufs b;
    if (!b.ok()) return mal(d, n, "sin memoria");
    uint8_t dek[CLAVE_TAM], otra[CLAVE_TAM];
    dek_prueba(dek, 0);
    dek_prueba(otra, 1);
    char ruta[SS_RUTA_MAX];
    ruta_de("r.bvg", ruta, sizeof(ruta));
    uint64_t q = 0, leido = 0;
    uint8_t marca = 0;
    // a) cortado con un bloque a medias detrás: quedan los 3 llenos, cerrado con la marca 2
    if (!escribir_falso(ruta, dek, 3 * FLUJO_BLOQUE + 5000, true, 3000, b)) return mal(d, n, "no se pudo escribir (a)");
    ResultadoRecuperar r = flujo_recuperar(ruta, dek, CONT_GRABACION, &q);
    if (r != FR_CERRADO || q != 3 * FLUJO_BLOQUE) return mal(d, n, "a medias: resultado %d, %llu bytes", (int)r, (unsigned long long)q);
    if (!leer_entero(ruta, dek, &leido, true, b, &marca) || leido != q || marca != 2)
        return mal(d, n, "a medias: tras cerrarlo no se lee entero (%llu, marca %u)", (unsigned long long)leido, (unsigned)marca);
    // b) otra vez: ya está completo, no cambia nada
    long antes = ss_tamano(ruta);
    r = flujo_recuperar(ruta, dek, CONT_GRABACION, &q);
    if (r != FR_COMPLETO || q != 3 * FLUJO_BLOQUE || ss_tamano(ruta) != antes)
        return mal(d, n, "recuperar dos veces cambia el archivo (%d)", (int)r);
    // c) cortado justo entre bloques
    if (!escribir_falso(ruta, dek, 2 * FLUJO_BLOQUE, true, 0, b)) return mal(d, n, "no se pudo escribir (c)");
    r = flujo_recuperar(ruta, dek, CONT_GRABACION, &q);
    if (r != FR_CERRADO || q != 2 * FLUJO_BLOQUE || !leer_entero(ruta, dek, &leido, true, b) || leido != q)
        return mal(d, n, "entre bloques: %d, %llu", (int)r, (unsigned long long)q);
    // d) completo (el corte llegó tras cerrarlo): se queda entero, con su último bloque normal
    if (!escribir_falso(ruta, dek, FLUJO_BLOQUE + 777, false, 0, b)) return mal(d, n, "no se pudo escribir (d)");
    r = flujo_recuperar(ruta, dek, CONT_GRABACION, &q);
    if (r != FR_COMPLETO || q != FLUJO_BLOQUE + 777 || !leer_entero(ruta, dek, &leido, true, b, &marca) || marca != 1)
        return mal(d, n, "completo: %d, %llu", (int)r, (unsigned long long)q);
    // e) un bloque dañado en medio: se queda lo de antes
    if (!escribir_falso(ruta, dek, 4 * FLUJO_BLOQUE, true, 0, b)) return mal(d, n, "no se pudo escribir (e)");
    if (!alterar_byte(ruta, flujo_pos(2) + 9)) return mal(d, n, "no se pudo dañar (e)");
    r = flujo_recuperar(ruta, dek, CONT_GRABACION, &q);
    if (r != FR_CERRADO || q != 2 * FLUJO_BLOQUE || !leer_entero(ruta, dek, &leido, true, b) || leido != q)
        return mal(d, n, "bloque dañado: %d, %llu", (int)r, (unsigned long long)q);
    // f) solo media cabecera; g) no existe; h) de otra bóveda
    {
        SsArchivo *a = ss_abrir(ruta, SS_CREAR);
        bool ok = a && ss_escribir(a, "BVDA", 4);
        if (!ss_cerrar(a) || !ok) return mal(d, n, "no se pudo escribir (f)");
    }
    if ((r = flujo_recuperar(ruta, dek, CONT_GRABACION, &q)) != FR_SIN_CABECERA) return mal(d, n, "media cabecera: %d", (int)r);
    ss_borrar(ruta);
    if ((r = flujo_recuperar(ruta, dek, CONT_GRABACION, &q)) != FR_NO_ESTA) return mal(d, n, "sin archivo: %d", (int)r);
    if (!escribir_falso(ruta, otra, FLUJO_BLOQUE, true, 0, b)) return mal(d, n, "no se pudo escribir (h)");
    long t_otra = ss_tamano(ruta);
    r = flujo_recuperar(ruta, dek, CONT_GRABACION, &q);
    // (Con otra DEK la cabecera es válida pero ningún bloque descifra: se cierra vacío. Nunca se lee nada.)
    if ((r != FR_CERRADO && r != FR_DANADO) || q != 0) return mal(d, n, "de otra bóveda: %d, %llu", (int)r, (unsigned long long)q);
    (void)t_otra;
    snprintf(d, n, "a medias, entre bloques, completo, bloque dañado, sin cabecera, sin archivo, de otra bóveda: queda "
                   "lo que descifra y un bloque final nuevo");
    return true;
}

// --- 5. Borrado seguro (7.5) -----------------------------------------------------------------------------------------
static bool t_borrado(char *d, size_t n)
{
    Bufs b;
    if (!b.ok()) return mal(d, n, "sin memoria");
    uint8_t dek[CLAVE_TAM];
    dek_prueba(dek, 0);
    char ruta[SS_RUTA_MAX];
    ruta_de("s.bvg", ruta, sizeof(ruta));
    const uint32_t T = 2 * FLUJO_BLOQUE + 1234;
    if (!escribir_falso(ruta, dek, T, false, 0, b)) return mal(d, n, "no se pudo escribir");
    long tam = ss_tamano(ruta);
    volatile uint8_t prog = 0;
    if (!ss_sobrescribir_ceros(ruta, &prog) || prog != 100) return mal(d, n, "no se pudo sobrescribir (%u %%)", (unsigned)prog);
    size_t m = 0;
    uint8_t *x = ss_leer(ruta, &m, 1u << 20);
    bool ceros = x && (long)m == tam;
    for (size_t i = 0; ceros && i < m; i++) ceros = x[i] == 0;
    free(x);
    if (!ceros) return mal(d, n, "tras sobrescribir no todo es cero (o cambió de tamaño)");
    if (!escribir_falso(ruta, dek, T, false, 0, b)) return mal(d, n, "no se pudo escribir (2)");
    if (!ss_borrar_seguro(ruta) || ss_existe(ruta)) return mal(d, n, "el borrado seguro no lo quita");
    if (!ss_borrar_seguro(ruta)) return mal(d, n, "borrar lo que ya no está debería valer");
    if (ss_borrar_seguro("/fuera_de_la_carpeta.bvg") || ss_sobrescribir_ceros("/x.bvg"))
        return mal(d, n, "toca algo fuera de /carpeta_segura");
    snprintf(d, n, "%ld bytes sobrescritos con ceros (comprobado) y borrado; fuera de /carpeta_segura no toca nada", tam);
    return true;
}

// --- 6. Cabecera .wav ----------------------------------------------------------------------------------------------
static bool t_wav(char *d, size_t n)
{
    static const uint8_t E[GRAB_WAV_CAB] = {
        'R', 'I', 'F', 'F', 0x24, 0x7D, 0, 0, 'W', 'A', 'V', 'E', 'f', 'm', 't', ' ', 16, 0, 0, 0, 1, 0, 1, 0,
        0x80, 0x3E, 0, 0, 0x00, 0x7D, 0, 0, 2, 0, 16, 0, 'd', 'a', 't', 'a', 0x00, 0x7D, 0, 0};
    uint8_t c[GRAB_WAV_CAB];
    grab_cabecera_wav(c, 32000);
    for (size_t i = 0; i < GRAB_WAV_CAB; i++)
        if (c[i] != E[i]) return mal(d, n, "1 s de audio: el byte %u es %02X (debería %02X)", (unsigned)i, c[i], E[i]);
    grab_cabecera_wav(c, GRAB_MAX_BYTES);
    uint32_t riff = c[4] | (c[5] << 8) | ((uint32_t)c[6] << 16) | ((uint32_t)c[7] << 24);
    uint32_t data = c[40] | (c[41] << 8) | ((uint32_t)c[42] << 16) | ((uint32_t)c[43] << 24);
    if (riff != GRAB_MAX_BYTES + 36 || data != GRAB_MAX_BYTES) return mal(d, n, "2 min: tamaños mal (%u, %u)", (unsigned)riff, (unsigned)data);
    snprintf(d, n, "RIFF/WAVE PCM 16 bits mono 16 kHz, byte a byte; 2 min = %u bytes", (unsigned)GRAB_MAX_BYTES);
    return true;
}

// --- 6b. El .wav por trozos de la web: cabecera + audio descifrado bloque a bloque ----------------------------------
static bool t_wav_trozos(char *d, size_t n)
{
    Bufs b;
    if (!b.ok()) return mal(d, n, "sin memoria");
    uint8_t dek[CLAVE_TAM];
    dek_prueba(dek, 0);
    char ruta[SS_RUTA_MAX];
    ruta_de("w.bvg", ruta, sizeof(ruta));
    const uint32_t T = 2 * FLUJO_BLOQUE + 4000;
    if (!escribir_falso(ruta, dek, T, false, 0, b)) return mal(d, n, "no se pudo escribir");
    uint32_t audio = 0;
    LectorWav *l = wav_abrir(ruta, dek, &audio);
    if (!l || audio != T) {
        wav_cerrar(l);
        return mal(d, n, "no se abre (%u bytes)", (unsigned)audio);
    }
    uint8_t cab[GRAB_WAV_CAB], esperado[FLUJO_BLOQUE];
    grab_cabecera_wav(cab, T);
    uint64_t total = 0;
    int trozos = 0;
    bool err = false, ok = true;
    for (;;) {
        const uint8_t *p = nullptr;
        size_t k = wav_trozo(l, &p, &err);
        if (!k) break;
        if (trozos++ == 0) {
            ok = k == GRAB_WAV_CAB && !memcmp(p, cab, GRAB_WAV_CAB);
        } else {
            claro_falso(esperado, total, k);
            ok = ok && !memcmp(p, esperado, k);
            total += k;
        }
        if (!ok) break;
    }
    wav_cerrar(l);
    if (!ok || err || total != T || trozos != 4) return mal(d, n, "el .wav no sale bien (%d trozos, %llu bytes, error %d)", trozos,
                                                            (unsigned long long)total, (int)err);
    // Con un bloque alterado: se para con error al llegar a él (y no da lo alterado).
    if (!alterar_byte(ruta, flujo_pos(1) + 50)) return mal(d, n, "no se pudo alterar");
    l = wav_abrir(ruta, dek, &audio);
    trozos = 0;
    err = false;
    while (l) {
        const uint8_t *p = nullptr;
        if (!wav_trozo(l, &p, &err)) break;
        trozos++;
    }
    wav_cerrar(l);
    if (!err || trozos != 2) return mal(d, n, "con un bloque alterado no se para a tiempo (%d trozos)", trozos);
    if (wav_abrir("/carpeta_segura/no_existe.bvg", dek, &audio)) return mal(d, n, "abre una que no existe");
    snprintf(d, n, "cabecera y 3 bloques descifrados de uno en uno, byte a byte; con un bloque alterado se para ahí");
    return true;
}

// --- 7. Límites: 2 minutos y espacio de la microSD -----------------------------------------------------------------
static bool t_limites(char *d, size_t n)
{
    // 2 minutos por grabación (hasta la v0.7.9 eran 5).
    if (GRAB_MAX_S != 120 || GRAB_MAX_BYTES != 3840000u) return mal(d, n, "el límite no es de 2 minutos");
    struct C {
        uint64_t libres;
        uint32_t s;
    };
    const uint64_t M = GRAB_MARGEN_SD;
    const C casos[] = {
        {0, 0}, {M, 0}, {M + 32064u * 5, 5}, {M + 32064u * 10, 10}, {M + 32064u * 119, 119},
        {M + 32064u * 120, 120}, {M + 32064u * 300, 120}, {64ull << 30, 120},
    };
    for (const C &c : casos)
        if (grab_segundos_posibles(c.libres) != c.s)
            return mal(d, n, "con %llu bytes libres: %u s (deberían %u)", (unsigned long long)c.libres,
                       (unsigned)grab_segundos_posibles(c.libres), (unsigned)c.s);
    // Lo que cabe de verdad: 120 s en el formato de la tarjeta (con sus etiquetas) no pasan de lo calculado.
    if (flujo_tam(GRAB_MAX_BYTES) > 32064ull * 120) return mal(d, n, "las etiquetas ocupan más de lo calculado");
    char t[16];
    grab_tiempo(119999, t, sizeof(t));
    if (strcmp(t, "1:59")) return mal(d, n, "1:59 sale «%s»", t);
    grab_tiempo(120000, t, sizeof(t));
    if (strcmp(t, "2:00")) return mal(d, n, "2:00 sale «%s»", t);
    grab_tiempo(300000, t, sizeof(t));   // (las de antes, de 5 min, se siguen enseñando bien)
    if (strcmp(t, "5:00")) return mal(d, n, "5:00 sale «%s»", t);
    if (grab_ms(32000) != 1000 || grab_ms(GRAB_MAX_BYTES) != 120000) return mal(d, n, "duraciones mal");
    snprintf(d, n, "2 min como mucho (%u bytes); con poco espacio, solo lo que quepa dejando %u MB libres; "
                   "menos de %u s: no empieza", (unsigned)GRAB_MAX_BYTES, (unsigned)(GRAB_MARGEN_SD >> 20), (unsigned)GRAB_MIN_S);
    return true;
}

// --- 8. Mezcla del micrófono y volumen ------------------------------------------------------------------------------
static bool t_mezcla(char *d, size_t n)
{
    // Continua (un valor fijo) en los dos canales: el filtro la quita.
    int16_t est[2 * 256], mono[256];
    FiltroDc f;
    uint16_t pico = 0;
    for (int vuelta = 0; vuelta < 40; vuelta++) {
        for (int i = 0; i < 256; i++) est[2 * i] = est[2 * i + 1] = 3000;
        pico = 0;
        grab_mezclar(est, 256, mono, &f, &pico);
    }
    if (pico > 60) return mal(d, n, "la continua no se quita (queda %u)", (unsigned)pico);
    // Voz en un solo canal (el otro a 0): pasa entera; con tope si satura.
    FiltroDc g;
    for (int i = 0; i < 256; i++) {
        est[2 * i] = (int16_t)((i & 16) ? 8000 : -8000);   // onda cuadrada de 500 Hz
        est[2 * i + 1] = 0;
    }
    pico = 0;
    grab_mezclar(est, 256, mono, &g, &pico);
    if (pico < 7000 || pico > 17000) return mal(d, n, "un solo canal: pico %u", (unsigned)pico);
    for (int i = 0; i < 256; i++) est[2 * i] = est[2 * i + 1] = (int16_t)((i & 16) ? 30000 : -30000);
    FiltroDc h;
    grab_mezclar(est, 256, mono, &h, nullptr);
    // Los dos canales a tope suman más de 16 bits: se queda en el tope, sin dar la vuelta (no cambia de signo).
    if (mono[16] != 32767) return mal(d, n, "saturado: %d (debería 32767)", (int)mono[16]);
    for (int i = 16; i < 32; i++)
        if (mono[i] <= 0) return mal(d, n, "al saturar da la vuelta (muestra %d = %d)", i, (int)mono[i]);
    // Volumen: 0 = silencio; sube siempre; el máximo satura sin dar la vuelta; mono → estéreo.
    for (uint8_t v = 1; v <= GRAB_VOL_MAX; v++)
        if (grab_factor_volumen(v) <= grab_factor_volumen(v - 1)) return mal(d, n, "el volumen %u no sube", (unsigned)v);
    int16_t m2[4] = {1000, -1000, 30000, -30000}, e2[8];
    grab_a_estereo(m2, 4, 0, e2);
    for (int i = 0; i < 8; i++)
        if (e2[i]) return mal(d, n, "volumen 0 no es silencio");
    grab_a_estereo(m2, 4, GRAB_VOL_MAX, e2);
    if (e2[0] != e2[1] || e2[0] != 2000 || e2[4] != 32767 || e2[6] != -32768) return mal(d, n, "volumen máximo mal");
    int16_t mismo[8] = {100, -200, 300, -400};   // el mismo búfer de entrada y salida
    grab_a_estereo(mismo, 4, 8, mismo);
    if (mismo[0] != 100 || mismo[1] != 100 || mismo[6] != -400 || mismo[7] != -400) return mal(d, n, "en el mismo búfer, mal");
    if (grab_ganancia(0) >= grab_ganancia(1) || grab_ganancia(1) >= grab_ganancia(2) || grab_ganancia(2) > 14)
        return mal(d, n, "sensibilidades del micrófono mal");
    snprintf(d, n, "sin continua, un canal o los dos, sin salirse de 16 bits; volumen de 0 (silencio) a %u", (unsigned)GRAB_VOL_MAX);
    return true;
}

// --- 8b. Filtro de graves (80 Hz) ------------------------------------------------------------------------------------
// Un tono en un solo canal durante 0,5 s; se mide el pico de la segunda mitad (ya sin el arranque del filtro).
// Con 'zum', también con los filtros de muesca de esas frecuencias (v0.7.11).
static int pico_tono(float hz, const uint16_t *zum = nullptr)
{
    const int N = 8000;
    int16_t est[2 * 256], mono[256];
    FiltroDc f;
    if (zum) grab_filtro_zumbido(&f, zum);
    int pico = 0;
    for (int b = 0; b < N / 256; b++) {
        for (int i = 0; i < 256; i++) {
            int k = b * 256 + i;
            est[2 * i] = (int16_t)lrintf(10000.0f * sinf(2.0f * 3.14159265f * hz * (float)k / 16000.0f));
            est[2 * i + 1] = 0;
        }
        grab_mezclar(est, 256, mono, &f, nullptr);
        if (b >= N / 512)
            for (int i = 0; i < 256; i++) pico = abs(mono[i]) > pico ? abs(mono[i]) : pico;
    }
    return pico;
}

static bool t_filtro(char *d, size_t n)
{
    struct C {
        float hz;
        int min, max;
    };
    // Butterworth de 2.º orden a 80 Hz: a 10 Hz −36 dB, a 50 Hz −8,8 dB, a 100 Hz −1,5 dB, a 150 Hz −0,3 dB.
    const C casos[] = {{10, 0, 400}, {50, 2900, 4400}, {100, 7900, 8900}, {150, 9300, 10100}, {1000, 9700, 10200},
                       {4000, 9700, 10200}};
    int p[6];
    for (int i = 0; i < 6; i++) {
        p[i] = pico_tono(casos[i].hz);
        if (p[i] < casos[i].min || p[i] > casos[i].max)
            return mal(d, n, "un tono de %.0f Hz (10000) sale con %d (debería estar entre %d y %d)", (double)casos[i].hz,
                       p[i], casos[i].min, casos[i].max);
    }
    snprintf(d, n, "10 Hz → %d, 50 Hz → %d, 100 Hz → %d, 150 Hz → %d, 1 kHz → %d (de 10000): quita lo grave, deja la voz",
             p[0], p[1], p[2], p[3], p[4]);
    return true;
}

// --- 8b2. Filtro de muesca del zumbido (v0.7.11) -----------------------------------------------------------------------
// Quita un tono fijo (al menos 30 dB) y deja lo demás casi igual (menos de 1 dB fuera de su sitio).
static bool t_muesca(char *d, size_t n)
{
    const float fs[] = {200, 1000, 2500, 6000};
    int peor_dentro = 0;
    float peor_fuera = 0;
    for (float f0 : fs) {
        const uint16_t zum[ZUM_MAX] = {(uint16_t)f0, 0};
        int con = pico_tono(f0, zum), sin = pico_tono(f0);
        if (con * 31 > sin)   // −30 dB = 1/31,6
            return mal(d, n, "un tono de %.0f Hz con su muesca sale con %d (sin ella, %d): no se quita", (double)f0, con, sin);
        peor_dentro = con > peor_dentro ? con : peor_dentro;
        const float otras[] = {f0 * 0.5f, f0 * 2.0f};
        for (float f1 : otras) {
            if (f1 < 150.0f || f1 > 7900.0f) continue;
            int a = pico_tono(f1, zum), b = pico_tono(f1);
            float perdida = 20.0f * log10f((float)b / (float)(a > 0 ? a : 1));
            if (perdida > 1.0f)
                return mal(d, n, "la muesca de %.0f Hz baja un tono de %.0f Hz %.1f dB (debería menos de 1)", (double)f0,
                           (double)f1, (double)perdida);
            peor_fuera = perdida > peor_fuera ? perdida : peor_fuera;
        }
    }
    // Dos a la vez; y sin frecuencia (0) o fuera de 150..7900 Hz, sin filtro: igual que sin muescas.
    const uint16_t dos[ZUM_MAX] = {1000, 3000};
    if (pico_tono(1000, dos) * 31 > pico_tono(1000) || pico_tono(3000, dos) * 31 > pico_tono(3000))
        return mal(d, n, "con dos muescas (1000 y 3000 Hz) alguna no quita su tono");
    const uint16_t nada[ZUM_MAX] = {0, 0}, fuera[ZUM_MAX] = {100, 8000};
    const float prueba_sin[] = {120.0f, 1000.0f, 7000.0f};
    for (float f1 : prueba_sin)
        if (pico_tono(f1, nada) != pico_tono(f1) || pico_tono(f1, fuera) != pico_tono(f1))
            return mal(d, n, "sin muesca (0, 100 u 8000 Hz) el tono de %.0f Hz cambia", (double)f1);
    snprintf(d, n, "200, 1000, 2500 y 6000 Hz: su tono (10000) queda en %d o menos; a una octava pierde %.2f dB como "
                   "mucho; dos a la vez, bien",
             peor_dentro, (double)peor_fuera);
    return true;
}

// --- 8b3. Buscar el zumbido en el ruido (v0.7.11) ---------------------------------------------------------------------
// Ruido falso (casi gaussiano, de un generador fijo) con o sin tonos. Lo que hace Diagnóstico con el micrófono de verdad:
// el espectro de cada mitad, los tonos que sobresalen en las dos y, con sus muescas, que dejen de sobresalir.
static uint32_t s_azar_zum;
static int16_t ruido_zum(float amplitud)
{
    float s = 0;
    for (int i = 0; i < 4; i++) {   // suma de 4 uniformes: casi gaussiano (desviación ≈ amplitud)
        s_azar_zum = s_azar_zum * 1664525u + 1013904223u;
        s += (float)(s_azar_zum >> 8) / 16777216.0f - 0.5f;
    }
    return (int16_t)lrintf(s * amplitud * 1.732f);
}

struct TonoFalso {
    float hz, amp;
    bool solo_primera;   // solo en la primera mitad (un tono que cambia: no es zumbido)
};

// 2 s: ruido + tonos en 'x' (32000 muestras); espectro de cada mitad en a y b.
static bool zum_falso(int16_t *x, const TonoFalso *t, size_t nt, float *a, float *b, void *trabajo, bool muescas,
                      const uint16_t *zum)
{
    const size_t N = 2u * GRAB_HZ, M = N / 2;
    s_azar_zum = 0xC0FFEEu;
    for (size_t i = 0; i < N; i++) {
        float v = ruido_zum(300.0f);
        for (size_t k = 0; k < nt; k++)
            if (!t[k].solo_primera || i < M)
                v += t[k].amp * sinf(2.0f * 3.14159265f * fmodf(t[k].hz * (float)i / (float)GRAB_HZ, 1.0f));
        x[i] = (int16_t)lrintf(v);
    }
    if (muescas) {   // por la misma mezcla que al grabar (filtro de 80 Hz + muescas), de 256 en 256 tramas
        FiltroDc f;
        grab_filtro_zumbido(&f, zum);
        int16_t est[2 * 256];
        for (size_t i = 0; i < N; i += 256) {
            for (size_t j = 0; j < 256; j++) {
                est[2 * j] = x[i + j];
                est[2 * j + 1] = 0;
            }
            grab_mezclar(est, 256, x + i, &f, nullptr);
        }
    }
    return zum_espectro(x, M, a, trabajo) && zum_espectro(x + M, M, b, trabajo);
}

static bool t_zumbido(char *d, size_t n)
{
    const size_t N = 2u * GRAB_HZ;
    int16_t *x = (int16_t *)mem_datos(N * sizeof(int16_t));
    float *a = (float *)mem_datos(ZUM_BINS * sizeof(float)), *b = (float *)mem_datos(ZUM_BINS * sizeof(float));
    void *trabajo = mem_datos(zum_trabajo_bytes());
    const char *fallo = nullptr;
    char txt[96] = "";
    ZumTono t[3];
    size_t k = 0;
    float s_antes = 0, s_despues = 0, hz_hallado = 0;
    if (!x || !a || !b || !trabajo) fallo = "sin memoria";
    // 1) Solo ruido: ningún tono.
    if (!fallo) {
        if (!zum_falso(x, nullptr, 0, a, b, trabajo, false, nullptr)) fallo = "no calcula el espectro";
        else if ((k = zum_buscar(a, b, ZUM_UMBRAL_DB, t, 3)) != 0) {
            fallo = "con solo ruido ve un tono";
            snprintf(txt, sizeof(txt), " (%.0f Hz, %.1f dB)", (double)t[0].hz, (double)t[0].db);
        }
    }
    // 2) Un tono fijo de 1234,5 Hz (30 % del ruido en amplitud): se halla a ±8 Hz y su muesca lo quita.
    const TonoFalso uno[] = {{1234.5f, 300.0f, false}};
    if (!fallo) {
        zum_falso(x, uno, 1, a, b, trabajo, false, nullptr);
        k = zum_buscar(a, b, 3.0f, t, 3);
        if (k == 0 || fabsf(t[0].hz - 1234.5f) > 8.0f || t[0].db < ZUM_UMBRAL_DB) {
            fallo = "no halla un tono fijo de 1234,5 Hz";
            if (k) snprintf(txt, sizeof(txt), " (halla %.1f Hz, %.1f dB)", (double)t[0].hz, (double)t[0].db);
        } else {
            hz_hallado = t[0].hz;
            s_antes = t[0].db;
            const uint16_t zum[ZUM_MAX] = {(uint16_t)lrintf(hz_hallado), 0};
            zum_falso(x, uno, 1, a, b, trabajo, true, zum);
            float sa = zum_sobresale_hz(a, hz_hallado), sb = zum_sobresale_hz(b, hz_hallado);
            s_despues = sa > sb ? sa : sb;
            if (s_despues >= 6.0f) {
                fallo = "su muesca no lo quita";
                snprintf(txt, sizeof(txt), " (sobresale %.1f dB; antes %.1f)", (double)s_despues, (double)s_antes);
            }
        }
    }
    // 3) Dos tonos fijos: los dos, primero el que más sobresale.
    const TonoFalso dos[] = {{700.0f, 200.0f, false}, {4321.0f, 600.0f, false}};
    if (!fallo) {
        zum_falso(x, dos, 2, a, b, trabajo, false, nullptr);
        k = zum_buscar(a, b, ZUM_UMBRAL_DB, t, 3);
        if (k != 2 || fabsf(t[0].hz - 4321.0f) > 8.0f || fabsf(t[1].hz - 700.0f) > 8.0f) {
            fallo = "con dos tonos (700 y 4321 Hz) no los halla bien";
            snprintf(txt, sizeof(txt), " (halla %u: %.0f y %.0f Hz)", (unsigned)k, (double)(k > 0 ? t[0].hz : 0.0f),
                     (double)(k > 1 ? t[1].hz : 0.0f));
        }
    }
    // 4) Un tono que no sigue (solo en la primera mitad): no es zumbido.
    const TonoFalso cambia[] = {{2000.0f, 600.0f, true}};
    if (!fallo) {
        zum_falso(x, cambia, 1, a, b, trabajo, false, nullptr);
        if ((k = zum_buscar(a, b, ZUM_UMBRAL_DB, t, 3)) != 0) {
            fallo = "un tono que no sigue (solo 1 s) cuenta como zumbido";
            snprintf(txt, sizeof(txt), " (%.0f Hz)", (double)t[0].hz);
        }
    }
    if (x) memset(x, 0, N * sizeof(int16_t));
    free(x);
    free(a);
    free(b);
    free(trabajo);
    if (fallo) return mal(d, n, "%s%s", fallo, txt);
    snprintf(d, n, "solo ruido: nada; 1234,5 Hz: lo halla en %.1f Hz (sobresale %.0f dB y con su muesca %.1f); dos "
                   "tonos, bien; uno que cambia, no",
             (double)hz_hallado, (double)s_antes, (double)s_despues);
    return true;
}

// --- 8c. Nivel de la voz (para subirla al escucharla en el T-Deck) --------------------------------------------------
static bool t_nivel(char *d, size_t n)
{
    MedidorNivel m;
    nivel_empezar(&m);
    if (nivel_resultado(&m) != 0) return mal(d, n, "sin datos debería dar 0");
    for (uint32_t i = 0; i < NIVEL_SALTAR; i++) nivel_trozo(&m, 30000);   // el arranque del micrófono no cuenta
    for (int i = 0; i < 300; i++) nivel_trozo(&m, (uint16_t)(900 + (i % 7) * 20));   // voz floja (900..1020)
    for (int i = 0; i < 3; i++) nivel_trozo(&m, 25000);   // tres golpes sueltos (1 %): no cuentan
    uint16_t nv = nivel_resultado(&m);
    if (nv < 1020 || nv > 1300) return mal(d, n, "voz floja con golpes: nivel %u (debería ~1020-1300)", (unsigned)nv);
    struct G {
        uint16_t nivel, ganancia;
    };
    const G g[] = {{0, 256}, {32767, 256}, {16384, 256}, {8192, 512}, {4096, 1024}, {1000, 2048}, {10, 2048}};
    for (const G &x : g)
        if (grab_ganancia_escucha(x.nivel) != x.ganancia)
            return mal(d, n, "nivel %u: ganancia %u (debería %u)", (unsigned)x.nivel,
                       (unsigned)grab_ganancia_escucha(x.nivel), (unsigned)x.ganancia);
    // La ganancia se aplica con el volumen y sin salirse de 16 bits.
    int16_t m2[3] = {1000, -1000, 20000}, e2[6];
    grab_a_estereo(m2, 3, 8, e2, 1024);   // volumen 8 (tal cual) × 4
    if (e2[0] != 4000 || e2[1] != 4000 || e2[2] != -4000 || e2[4] != 32767) return mal(d, n, "la ganancia no se aplica bien");
    snprintf(d, n, "voz floja → nivel %u, ganancia ×%u (como mucho ×8, nunca baja); los golpes sueltos no cuentan",
             (unsigned)nv, (unsigned)(grab_ganancia_escucha(nv) / 256));
    return true;
}

// --- 8d. Copia de la PSRAM: qué bloque toca descifrar y cuánto se puede oír ---------------------------------------
static bool t_copia(char *d, size_t n)
{
    static_assert(COPIA_BLOQUE == FLUJO_BLOQUE, "la copia va por bloques del cifrado en flujo");
    uint8_t *datos = (uint8_t *)mem_datos(4u * COPIA_BLOQUE);
    if (!datos) return mal(d, n, "sin memoria");
    CopiaAudio c;
    bool ok = true;
    const char *falla = "";
    auto mal_si = [&](bool cond, const char *t) {
        if (ok && cond) {
            ok = false;
            falla = t;
        }
    };
    const uint32_t N = 3u * COPIA_BLOQUE + 100u;   // 3 bloques llenos y el último con 100 bytes
    mal_si(copia_preparar(&c, datos, 0), "acepta una copia vacía");
    mal_si(copia_preparar(&c, datos, (COPIA_MAX_BLOQUES + 1u) * COPIA_BLOQUE), "acepta una de más de 2 min");
    mal_si(!copia_preparar(&c, datos, N), "no se prepara");
    mal_si(c.bloques != 4 || copia_tam_bloque(&c, 3) != 100 || copia_tam_bloque(&c, 0) != COPIA_BLOQUE, "bloques mal");
    mal_si(copia_siguiente(&c) != 0 || copia_disponible(&c, 0, 1u << 20) != 0, "al empezar no está nada");
    c.leyendo.store(2u * COPIA_BLOQUE + 10u);   // suena por el bloque 2: ese primero, luego el 3 y luego los de antes
    uint32_t orden[4];
    for (int i = 0; i < 4; i++) {
        orden[i] = copia_siguiente(&c);
        copia_marcar(&c, orden[i]);
    }
    mal_si(orden[0] != 2 || orden[1] != 3 || orden[2] != 0 || orden[3] != 1, "no descifra primero lo que va a sonar");
    mal_si(!copia_completa(&c) || copia_siguiente(&c) != c.bloques, "no se da por entera");
    mal_si(copia_disponible(&c, 0, 1u << 20) != N, "entera: no se puede oír de un tirón");
    mal_si(copia_disponible(&c, N - 50, 1u << 20) != 50 || copia_disponible(&c, N, 1u << 20) != 0, "el final, mal");
    mal_si(copia_disponible(&c, 100, 1024) != 1024, "no respeta el máximo");
    // Con un hueco: se oye hasta el hueco.
    copia_preparar(&c, datos, N);
    copia_marcar(&c, 0);
    copia_marcar(&c, 2);
    mal_si(copia_disponible(&c, 10, 1u << 20) != COPIA_BLOQUE - 10, "pasa por encima de un bloque sin descifrar");
    mal_si(copia_disponible(&c, COPIA_BLOQUE, 1u << 20) != 0, "da sonido de un bloque sin descifrar");
    copia_marcar(&c, 3);
    c.leyendo.store(N);   // al final (el último ya está): da la vuelta y busca el primero que falte
    mal_si(copia_siguiente(&c) != 1, "al final no vuelve a por lo que falta");
    // Múltiplo exacto del bloque: el último va vacío (solo la etiqueta).
    mal_si(!copia_preparar(&c, datos, 2u * COPIA_BLOQUE) || c.bloques != 3 || copia_tam_bloque(&c, 2) != 0,
           "con un múltiplo del bloque, el último vacío no cuenta");
    free(datos);
    if (!ok) return mal(d, n, "%s", falla);
    snprintf(d, n, "primero el bloque que suena y los siguientes, luego los de antes; solo se oye lo ya descifrado");
    return true;
}

// --- 8e. Llenar la copia desde la grabación cifrada (lo que hace la tarea de fondo al escuchar) ---------------------
static bool t_copia_llenado(char *d, size_t n)
{
    Bufs b;
    if (!b.ok()) return mal(d, n, "sin memoria");
    uint8_t dek[CLAVE_TAM];
    dek_prueba(dek, 0);
    char ruta[SS_RUTA_MAX];
    ruta_de("c.bvg", ruta, sizeof(ruta));
    const uint32_t T = 5u * FLUJO_BLOQUE + 1000u;   // 6 bloques (el último, a medias)
    if (!escribir_falso(ruta, dek, T, false, 0, b)) return mal(d, n, "no se pudo escribir");
    uint32_t audio = 0;
    LlenadoCopia *l = llenado_abrir(ruta, dek, &audio);
    if (!l || audio != T) {
        llenado_cerrar(l);
        return mal(d, n, "no se abre (%u bytes)", (unsigned)audio);
    }
    uint32_t tam = (T / COPIA_BLOQUE + 1u) * COPIA_BLOQUE;
    uint8_t *datos = (uint8_t *)mem_datos(tam);
    CopiaAudio c;
    if (!datos || !copia_preparar(&c, datos, T)) {
        llenado_cerrar(l);
        free(datos);
        return mal(d, n, "sin memoria para la copia");
    }
    c.leyendo.store(3u * FLUJO_BLOQUE + 7u);   // como si sonara por el bloque 3
    uint32_t orden[6], k = 0;
    int r;
    while ((r = llenado_paso(l, &c)) == 1 && k < 6) {
        // (el último marcado es el que acaba de descifrar)
        for (uint32_t i = 0; i < c.bloques; i++) {
            bool ya = false;
            for (uint32_t j = 0; j < k; j++) ya = ya || orden[j] == i;
            if (copia_hecho(&c, i) && !ya) orden[k] = i;
        }
        k++;
    }
    llenado_cerrar(l);
    bool orden_ok = k == 6 && orden[0] == 3 && orden[1] == 4 && orden[2] == 5 && orden[3] == 0 && orden[4] == 1 &&
                    orden[5] == 2;
    uint8_t *esperado = (uint8_t *)mem_datos(T);
    bool igual = esperado != nullptr;
    if (esperado) {
        claro_falso(esperado, 0, T);
        igual = memcmp(esperado, datos, T) == 0;
    }
    free(esperado);
    if (r != 0 || !copia_completa(&c)) {
        free(datos);
        return mal(d, n, "no termina de llenarse (%d, %u bloques)", r, (unsigned)k);
    }
    if (!orden_ok) {
        free(datos);
        return mal(d, n, "no descifra primero lo que va a sonar");
    }
    if (!igual) {
        free(datos);
        return mal(d, n, "lo descifrado en la copia no es el audio que se grabó");
    }
    // Con un bloque alterado en la tarjeta: se para ahí con error y ese bloque no se marca (ni se puede oír).
    if (!alterar_byte(ruta, flujo_pos(2) + 77)) {
        free(datos);
        return mal(d, n, "no se pudo alterar");
    }
    l = llenado_abrir(ruta, dek, &audio);
    copia_preparar(&c, datos, T);
    int r2 = 0, pasos = 0;
    while (l && (r2 = llenado_paso(l, &c)) == 1 && pasos < 10) pasos++;
    llenado_cerrar(l);
    bool para = r2 == -1 && pasos == 2 && copia_hecho(&c, 1) && !copia_hecho(&c, 2) &&
                copia_disponible(&c, 2u * FLUJO_BLOQUE, 1u << 20) == 0;
    // Una copia que no es de este archivo (otro tamaño): no se toca.
    l = llenado_abrir(ruta, dek, &audio);
    copia_preparar(&c, datos, T - 2);
    bool otra = llenado_paso(l, &c) == -1;
    llenado_cerrar(l);
    memset(datos, 0, tam);
    free(datos);
    if (!para) return mal(d, n, "con un bloque alterado no se para ahí (%d, %d pasos)", r2, pasos);
    if (!otra) return mal(d, n, "llena una copia de otro tamaño");
    snprintf(d, n, "6 bloques en orden 3-4-5-0-1-2 (primero lo que suena), cada byte bien; con un bloque alterado se "
                   "para ahí y no se oye");
    return true;
}

// --- 8f. La tarjeta por trozos: exacto y rápido (v0.7.10: los tirones de la v0.7.9 venían de leer byte a byte) ------
static uint32_t ms_ahora()
{
#ifdef ARDUINO
    return millis();
#else
    return 0;   // (en la Pi no se mide la velocidad: es otro disco)
#endif
}

static bool t_trozos_sd(char *d, size_t n)
{
    char ruta[SS_RUTA_MAX];
    ruta_de("t.bin", ruta, sizeof(ruta));
    const uint32_t BLOQUE = FLUJO_BLOQUE_CIF, NB = 32;   // 32 bloques como los de una grabación: 262 656 bytes
    uint8_t *buf = (uint8_t *)mem_datos(BLOQUE);
    if (!buf) return mal(d, n, "sin memoria");
    auto patron = [](uint32_t pos) { return (uint8_t)((pos * 2654435761u) >> 24); };
    SsArchivo *a = ss_abrir(ruta, SS_CREAR);
    bool ok = a != nullptr;
    uint32_t t0 = ms_ahora(), repetidas = 0, i_mal = 0;
    for (uint32_t i = 0; ok && i < NB; i++) {   // como la grabadora: si la tarjeta falla una vez, se repite (v0.7.11)
        for (uint32_t j = 0; j < BLOQUE; j++) buf[j] = patron(i * BLOQUE + j);
        ok = ss_anadir(a, (uint64_t)i * BLOQUE, buf, BLOQUE, &repetidas);
        if (!ok) i_mal = i;
    }
    bool cerrado = ss_cerrar(a);
    uint32_t t_esc = ms_ahora() - t0;
    if (!ok || !cerrado) {
        free(buf);
        ss_borrar(ruta);
        if (!ok) return mal(d, n, "el bloque %lu no se pudo escribir ni a la 2.ª vez: la tarjeta falla seguido (no fue puntual)",
                            (unsigned long)i_mal);
        return mal(d, n, "no se pudo cerrar el archivo (sincronizar)");
    }
    // Leer como al escuchar: bloque a bloque, cada uno en su sitio.
    a = ss_abrir(ruta, SS_LEER);
    ok = a && ss_tam_abierto(a) == (uint64_t)BLOQUE * NB;
    t0 = ms_ahora();
    uint32_t malos = 0;
    for (uint32_t i = 0; ok && i < NB; i++) {
        uint32_t b = (i * 7u) % NB;   // en desorden (también hacia atrás)
        ok = ss_leer_en(a, (uint64_t)b * BLOQUE, buf, BLOQUE) == BLOQUE;
        for (uint32_t j = 0; ok && j < BLOQUE; j++)
            if (buf[j] != patron(b * BLOQUE + j)) malos++;
    }
    uint32_t t_lee = ms_ahora() - t0;
    // Al final: pedir más de lo que hay da solo lo que hay; más allá, nada.
    bool fin_ok = ok && ss_leer_en(a, (uint64_t)BLOQUE * NB - 100, buf, BLOQUE) == 100 &&
                  ss_leer_en(a, (uint64_t)BLOQUE * NB + 5, buf, 10) == 0;
    // Escribir en medio (como al cerrar una grabación cortada) y recortar.
    memset(buf, 0xEE, 64);
    bool medio = ok && ss_cerrar(a);
    a = medio ? ss_abrir(ruta, SS_MODIFICAR) : nullptr;
    medio = a && ss_escribir_en(a, 1000, buf, 64) && ss_recortar(a, 5000) && ss_tam_abierto(a) == 5000 &&
            ss_leer_en(a, 990, buf, 100) == 100 && buf[9] == patron(999) && buf[10] == 0xEE && buf[73] == 0xEE &&
            buf[74] == patron(1064);
    ss_cerrar(a);
    free(buf);
    ss_borrar(ruta);
    if (!ok) return mal(d, n, "no se pudo leer por trozos");
    if (malos) return mal(d, n, "%lu bytes leídos no son los escritos", (unsigned long)malos);
    if (!fin_ok) return mal(d, n, "al final del archivo lee de más o de menos");
    if (!medio) return mal(d, n, "escribir en medio o recortar no sale bien");
#ifdef ARDUINO
    uint32_t kbs_lee = t_lee ? (uint32_t)((uint64_t)BLOQUE * NB * 1000u / 1024u / t_lee) : 99999;
    uint32_t kbs_esc = t_esc ? (uint32_t)((uint64_t)BLOQUE * NB * 1000u / 1024u / t_esc) : 99999;
    // Para escuchar hacen falta 32 KB/s (y descifrar va a unos 200); para grabar, lo mismo al escribir.
    if (kbs_lee < 200) return mal(d, n, "lee a %lu KB/s (hacen falta 200 para escuchar sin tirones)", (unsigned long)kbs_lee);
    if (kbs_esc < 40) return mal(d, n, "escribe a %lu KB/s (hacen falta 40 para grabar)", (unsigned long)kbs_esc);
    snprintf(d, n, "256 KB por bloques de 8 KB: lee a %lu KB/s y escribe a %lu KB/s; cada byte en su sitio%s",
             (unsigned long)kbs_lee, (unsigned long)kbs_esc,
             repetidas ? " (un fallo puntual de la tarjeta: a la 2.ª, bien)" : "");
#else
    (void)t_lee;
    (void)t_esc;
    snprintf(d, n, "256 KB por bloques de 8 KB, en desorden: cada byte en su sitio; final, escribir en medio y recortar%s",
             repetidas ? " (un fallo puntual: a la 2.ª, bien)" : "");
#endif
    return true;
}

// --- 8g. Si la tarjeta falla una vez, se repite (v0.7.11) -------------------------------------------------------------
// El fallo se simula (ss_prueba_fallar): llega la mitad del bloque y da EIO, como el que se vio en la v0.7.10.
static bool t_reintento(char *d, size_t n)
{
    char ruta[SS_RUTA_MAX];
    ruta_de("r.bin", ruta, sizeof(ruta));
    const uint32_t B = 1000, NB = 6;
    uint8_t *buf = (uint8_t *)mem_datos(B);
    if (!buf) return mal(d, n, "sin memoria");
    auto patron = [](uint32_t pos) { return (uint8_t)((pos * 2246822519u) >> 24); };
    // 1) El 3.er bloque falla una vez a medias: se repite y el archivo queda exacto.
    SsArchivo *a = ss_abrir(ruta, SS_CREAR);
    uint32_t rep = 0;
    bool ok = a != nullptr;
    for (uint32_t i = 0; ok && i < NB; i++) {
        for (uint32_t j = 0; j < B; j++) buf[j] = patron(i * B + j);
        if (i == 2) ss_prueba_fallar(1);
        ok = ss_anadir(a, (uint64_t)i * B, buf, B, &rep);
    }
    ss_prueba_fallar(0);
    ok = ss_cerrar(a) && ok;
    size_t m = 0;
    uint8_t *todo = ok ? ss_leer(ruta, &m, NB * B + 10) : nullptr;
    uint32_t malos = 0;
    for (size_t k = 0; todo && k < m; k++)
        if (todo[k] != patron((uint32_t)k)) malos++;
    bool uno = ok && todo && m == NB * B && !malos && rep == 1;
    free(todo);
    // 2) Dos fallos seguidos: avisa del error (no lo repite sin fin) y lo de antes sigue ahí.
    a = ss_abrir(ruta, SS_CREAR);
    bool antes = a && ss_anadir(a, 0, buf, B, nullptr);
    ss_prueba_fallar(2);
    bool avisa = antes && !ss_anadir(a, B, buf, B, nullptr);
    ss_prueba_fallar(0);
    ss_cerrar(a);
    long tam = ss_tamano(ruta);
    ss_borrar(ruta);
    free(buf);
    if (!uno)
        return mal(d, n, "con un fallo a medias %s (repetidas %lu, %lu bytes, %lu mal)",
                   ok ? "el archivo no queda exacto" : "no se repite", (unsigned long)rep, (unsigned long)m,
                   (unsigned long)malos);
    if (!avisa) return mal(d, n, "con dos fallos seguidos no avisa del error");
    if (tam < (long)B) return mal(d, n, "tras dos fallos seguidos se pierde lo de antes (quedan %ld bytes)", tam);
    snprintf(d, n, "fallos simulados: uno a medias se repite (archivo exacto); dos seguidos avisan del error sin perder "
                   "lo de antes");
    return true;
}

// --- 9. Anillo entre tareas ------------------------------------------------------------------------------------------
static bool t_anillo(char *d, size_t n)
{
    uint8_t buf[64], dentro[100], fuera[100];
    Anillo a;
    if (anillo_preparar(&a, buf, 60)) return mal(d, n, "acepta una capacidad que no es potencia de 2");
    if (!anillo_preparar(&a, buf, 64)) return mal(d, n, "no se prepara");
    // Que los contadores den la vuelta de los 32 bits sin perder nada.
    a.metidos.store(0xFFFFFFF0u);
    a.sacados.store(0xFFFFFFF0u);
    uint32_t total = 0;
    uint8_t sig = 0, esp = 0;
    for (int vuelta = 0; vuelta < 50; vuelta++) {
        uint32_t k = (uint32_t)(vuelta * 7 % 41) + 1;
        for (uint32_t i = 0; i < k; i++) dentro[i] = sig++;
        uint32_t m = anillo_meter(&a, dentro, k);
        sig = (uint8_t)(sig - (k - m));   // lo que no cupo se vuelve a ofrecer
        if (anillo_lleno(&a) > 64) return mal(d, n, "más lleno que su capacidad");
        uint32_t s = anillo_sacar(&a, fuera, (uint32_t)(vuelta * 5 % 37) + 1);
        for (uint32_t i = 0; i < s; i++)
            if (fuera[i] != esp++) return mal(d, n, "sale desordenado en la vuelta %d", vuelta);
        total += s;
    }
    uint8_t lleno[100];
    memset(lleno, 1, sizeof(lleno));
    anillo_sacar(&a, fuera, 100);
    if (anillo_meter(&a, lleno, 100) != 64 || anillo_libre(&a) != 0 || anillo_meter(&a, lleno, 1) != 0)
        return mal(d, n, "lleno: acepta de más");
    if (anillo_sacar(&a, fuera, 100) != 64 || anillo_lleno(&a) != 0) return mal(d, n, "vacío: da de más");
    snprintf(d, n, "%u bytes en orden, con la vuelta de los contadores; lleno y vacío", (unsigned)total);
    return true;
}

// --- 10. Nombres y lista en la base de datos -------------------------------------------------------------------------
static bool t_nombres(char *d, size_t n)
{
    char t[64];
    grab_nombre(t, sizeof(t), 7, 12, 18, 5, 3);
    if (strcmp(t, "Grabación 7 dic 18:05")) return mal(d, n, "con hora: «%s»", t);
    grab_nombre(t, sizeof(t), 0, 0, 0, 0, 3);
    if (strcmp(t, "Grabación 3")) return mal(d, n, "sin hora: «%s»", t);
    // Índice cifrado: nombre, fecha, duración y estado de ida y vuelta por el JSON de la base de datos.
    BaseDatos a, b;
    GrabacionBd g;
    g.id = a.nuevo_id();
    g.fecha = 1796000000;
    g.bytes = 12345;
    g.estado = GRAB_GRABANDO;
    g.nivel = 1234;
    strcpy(g.fid, "0123456789abcdef");
    if (!g.nombre.poner("Reunión «ñ» € 20 °C", BD_MAX_NOMBRE_GRAB)) return mal(d, n, "sin memoria");
    a.grabaciones.push_back(std::move(g));
    a.grab_vol = 3;
    a.grab_sens = 2;
    size_t m = 0;
    char *j = bd_a_json(a, &m);
    bool ok = j && bd_desde_json(b, j, m) == BD_OK && b.grabaciones.size() == 1 && b.grabaciones[0].bytes == 12345 &&
              b.grabaciones[0].estado == GRAB_GRABANDO && b.grabaciones[0].fecha == 1796000000 &&
              b.grabaciones[0].nivel == 1234 &&
              !strcmp(b.grabaciones[0].nombre.c(), "Reunión «ñ» € 20 °C") && !strcmp(b.grabaciones[0].fid, "0123456789abcdef") &&
              b.grab_vol == 3 && b.grab_sens == 2;
    mem_liberar(j);
    if (!ok) return mal(d, n, "el índice de grabaciones no vuelve igual");
    // Las de antes de la v0.7.10 no llevan nivel: suenan tal cual.
    BaseDatos c;
    static const char VIEJA[] = "{\"v\":6,\"grab\":[{\"id\":5,\"b\":64000,\"f\":\"0123456789abcdef\",\"n\":\"x\"}]}";
    if (bd_desde_json(c, VIEJA, sizeof(VIEJA) - 1) != BD_OK || c.grabaciones.size() != 1 || c.grabaciones[0].nivel != 0)
        return mal(d, n, "una grabación de antes (sin nivel) no se lee bien");
    snprintf(d, n, "«Grabación 7 dic 18:05» o «Grabación 3» sin hora; el índice cifrado (nombre, fecha, duración, "
                   "estado, nivel) de ida y vuelta");
    return true;
}

static bool t_limpiar(char *d, size_t n)
{
    bool ok = ss_borrar_arbol(DIR_GRAB);
    ss_borrar_carpeta_vacia(DIR_PRUEBA_BOVEDA);
    if (!ok) return mal(d, n, "no se pudo borrar %s", DIR_GRAB);
    snprintf(d, n, "carpeta de prueba borrada");
    return true;
}

void autoprueba_grab_limpiar()
{
    ss_borrar_arbol(DIR_GRAB);
    ss_borrar_carpeta_vacia(DIR_PRUEBA_BOVEDA);
}

const Prueba PRUEBAS_GRAB[] = {
    {"Cifrado por bloques de ida y vuelta (audio falso)", PR_CRITICA | PR_LENTA, t_ida_vuelta},
    {"Nada de audio en claro en la tarjeta; nonces nuevos", PR_LENTA, t_sin_claro},
    {"Bloques alterados, movidos, cortados o de más: se rechazan", PR_LENTA, t_manipular},
    {"Corte de luz grabando: se guarda lo grabado", PR_LENTA, t_recuperar},
    {"Borrado seguro (ceros) de una grabación", PR_LENTA, t_borrado},
    {"Cabecera .wav para la web", 0, t_wav},
    {"El .wav de la web, descifrado por trozos", PR_LENTA, t_wav_trozos},
    {"Límite de 2 minutos y espacio de la microSD", 0, t_limites},
    {"Mezcla del micrófono y volumen", 0, t_mezcla},
    {"Filtro de graves de 80 Hz: quita el zumbido, deja la voz", 0, t_filtro},
    {"Filtro de muesca: quita un tono fijo y deja lo demás", 0, t_muesca},
    {"Zumbido: halla un tono fijo en el ruido (audio falso)", PR_LENTA, t_zumbido},
    {"Nivel de la voz: subir al escuchar las grabaciones flojas", 0, t_nivel},
    {"Copia para escuchar: primero lo que va a sonar", 0, t_copia},
    {"Copia para escuchar: descifrar en la PSRAM, bloque a bloque", PR_LENTA, t_copia_llenado},
    {"La microSD por trozos: exacta y rápida", PR_LENTA, t_trozos_sd},
    {"La microSD falla una vez: se repite sin perder nada", PR_LENTA, t_reintento},
    {"Anillo entre tareas (micrófono → cifrado)", 0, t_anillo},
    {"Nombres e índice cifrado de las grabaciones", 0, t_nombres},
    {"Borrar la carpeta de prueba", PR_SIEMPRE, t_limpiar},
};
const size_t N_PRUEBAS_GRAB = sizeof(PRUEBAS_GRAB) / sizeof(PRUEBAS_GRAB[0]);
