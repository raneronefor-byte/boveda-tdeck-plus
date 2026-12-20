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
#include "rapidas.h"
#include "storage_seguro.h"
#include "textos.h"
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

// --- V8: con clave pública (modo 2) ---------------------------------------------------------------------------------
// Cada DEK de prueba tiene su par X25519 de prueba (datos FALSOS, nunca los de la bóveda). Mientras dura una prueba
// en modo 2, flujo_abrir saca la privada de aquí (y luego se devuelve la que hubiera: la de la bóveda).
static bool s_modo2 = false;
static void par_prueba(uint8_t v, uint8_t priv[X25519_TAM])
{
    for (int i = 0; i < X25519_TAM; i++) priv[i] = (uint8_t)(0x30 + i * 5 + v);
}
static bool privada_prueba(const uint8_t dek[CLAVE_TAM], uint8_t priv[X25519_TAM], uint8_t pub[X25519_TAM])
{
    for (uint8_t v = 0; v < 2; v++) {
        uint8_t k[CLAVE_TAM];
        dek_prueba(k, v);
        if (memcmp(k, dek, CLAVE_TAM) == 0) {
            par_prueba(v, priv);
            return x25519_publica(priv, pub);
        }
    }
    cripto_borrar(priv, X25519_TAM);
    return false;
}
// Un archivo nuevo, con la DEK (modo 1) o con la pública del par de esa DEK (modo 2).
static bool flujo_nuevo_prueba(Flujo *f, const uint8_t dek[CLAVE_TAM])
{
    if (!s_modo2) return flujo_nuevo(f, dek, CONT_GRABACION);
    uint8_t priv[X25519_TAM], pub[X25519_TAM];
    bool ok = privada_prueba(dek, priv, pub) && flujo_nuevo_publica(f, pub, CONT_GRABACION);
    cripto_borrar(priv, sizeof(priv));
    return ok;
}
// Hace una prueba de modo 1 en modo 2.
template <bool (*prueba)(char *, size_t)> static bool en_modo2(char *d, size_t n)
{
    const FlujoAyuda *antes = flujo_ayuda();
    const FlujoAyuda yo = {privada_prueba, nullptr};
    flujo_fijar_ayuda(&yo);
    s_modo2 = true;
    bool ok = prueba(d, n);
    s_modo2 = false;
    flujo_fijar_ayuda(antes);
    return ok;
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
    if (!flujo_nuevo_prueba(&f, dek)) return false;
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
    if (!b.ok()) return mal(d, n, TXT(SIN_MEMORIA));
    if (!ss_crear_carpeta(DIR_GRAB)) return mal(d, n, TXT(NO_SE_PUDO_CREAR), DIR_GRAB);
    uint8_t dek[CLAVE_TAM];
    dek_prueba(dek, 0);
    static const uint32_t TAMS[] = {0, 1, 2, FLUJO_BLOQUE - 1, FLUJO_BLOQUE, FLUJO_BLOQUE + 1, 3 * FLUJO_BLOQUE + 100};
    char ruta[SS_RUTA_MAX];
    ruta_de("a.bvg", ruta, sizeof(ruta));
    for (uint32_t t : TAMS) {
        uint64_t leido = 0;
        if (!escribir_falso(ruta, dek, t, false, 0, b)) return mal(d, n, TXT(NO_SE_PUDO_ESCRIBIR_BYTES), (unsigned)t);
        long tam = ss_tamano(ruta);
        if (tam < 0 || (uint64_t)tam != flujo_tam(t)) return mal(d, n, TXT(BYTES_OCUPAN_DEBERIAN), (unsigned)t, tam,
                                                                  (unsigned long long)flujo_tam(t));
        if (!leer_entero(ruta, dek, &leido, true, b) || leido != t)
            return mal(d, n, TXT(BYTES_NO_VUELVEN_IGUALES), (unsigned)t, (unsigned long long)leido);
    }
    snprintf(d, n, TXT(TAMANOS_DE_0_A_3_BLOQUES_Y_PICO),
             (unsigned)(sizeof(TAMS) / sizeof(TAMS[0])), (unsigned)FLUJO_BLOQUE);
    return true;
}

// --- 2. Nada en claro y sin nonces repetidos ----------------------------------------------------------------------
static bool t_sin_claro(char *d, size_t n)
{
    Bufs b;
    if (!b.ok()) return mal(d, n, TXT(SIN_MEMORIA));
    uint8_t dek[CLAVE_TAM];
    dek_prueba(dek, 0);
    char r1[SS_RUTA_MAX], r2[SS_RUTA_MAX];
    ruta_de("b1.bvg", r1, sizeof(r1));
    ruta_de("b2.bvg", r2, sizeof(r2));
    const uint32_t T = 2 * FLUJO_BLOQUE + 500;
    if (!escribir_falso(r1, dek, T, false, 0, b) || !escribir_falso(r2, dek, T, false, 0, b))
        return mal(d, n, TXT(NO_SE_PUDO_ESCRIBIR));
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
        return mal(d, n, TXT(SE_VE_AUDIO_SIN_CIFRAR_EN_LA));
    }
    // El mismo audio dos veces: sal, prefijo del nonce y bloques distintos.
    bool distinto = memcmp(a1 + 8, a2 + 8, 39) != 0 && memcmp(a1 + CONT_CAB, a2 + CONT_CAB, 64) != 0;
    free(a1);
    free(a2);
    if (!distinto) return mal(d, n, TXT(DOS_ARCHIVOS_CON_EL_MISMO_AUDIO));
    snprintf(d, n, TXT(NI_UN_TROZO_DEL_AUDIO_EN_CLARO));
    return true;
}

// --- 3. Manipulaciones ---------------------------------------------------------------------------------------------
static bool t_manipular(char *d, size_t n)
{
    Bufs b;
    if (!b.ok()) return mal(d, n, TXT(SIN_MEMORIA));
    uint8_t dek[CLAVE_TAM], otra[CLAVE_TAM];
    dek_prueba(dek, 0);
    dek_prueba(otra, 1);
    const uint32_t T = 3 * FLUJO_BLOQUE + 300;   // 3 llenos + el último
    char ruta[SS_RUTA_MAX];
    ruta_de("c.bvg", ruta, sizeof(ruta));
    if (!escribir_falso(ruta, dek, T, false, 0, b)) return mal(d, n, TXT(NO_SE_PUDO_ESCRIBIR));
    size_t m = 0;
    uint8_t *orig = ss_leer(ruta, &m, 1u << 20);
    if (!orig) return mal(d, n, TXT(NO_SE_PUDO_LEER));
    uint8_t *x = (uint8_t *)mem_datos(m + FLUJO_BLOQUE_CIF);
    if (!x) {
        free(orig);
        return mal(d, n, TXT(SIN_MEMORIA));
    }
    const char *fallo = nullptr;
    uint64_t leido = 0;
    for (int c = 0; c < 9 && !fallo; c++) {
        memcpy(x, orig, m);
        size_t tam = m;
        const char *que = "";
        const uint8_t *k = dek;
        switch (c) {
        case 0: x[flujo_pos(1) + 100] ^= 1; que = TXT(UN_BIT_CAMBIADO_EN_UN_BLOQUE); break;
        case 1: x[5] ^= 1; que = TXT(LA_CABECERA_CAMBIADA_TIPO); break;
        case 2: x[20] ^= 1; que = TXT(LA_SAL_CAMBIADA); break;
        case 3:   // los bloques 0 y 1 cambiados de sitio
            memcpy(x + flujo_pos(0), orig + flujo_pos(1), FLUJO_BLOQUE_CIF);
            memcpy(x + flujo_pos(1), orig + flujo_pos(0), FLUJO_BLOQUE_CIF);
            que = TXT(DOS_BLOQUES_CAMBIADOS_DE_SITIO);
            break;
        case 4: tam = (size_t)flujo_pos(3); que = TXT(SIN_EL_ULTIMO_BLOQUE_CORTADO); break;
        case 5: tam = (size_t)flujo_pos(2); que = TXT(SIN_LOS_DOS_ULTIMOS_BLOQUES); break;
        case 6:   // un bloque de más (copia del 2) antes del último
            memcpy(x + flujo_pos(4), orig + flujo_pos(3), m - flujo_pos(3));
            memcpy(x + flujo_pos(3), orig + flujo_pos(2), FLUJO_BLOQUE_CIF);
            tam = m + FLUJO_BLOQUE_CIF;
            que = TXT(UN_BLOQUE_REPETIDO_DE_MAS);
            break;
        case 7: k = otra; que = TXT(OTRA_DEK_OTRA_BOVEDA); break;
        case 8: tam = (size_t)flujo_pos(3) - 100; que = TXT(CORTADO_A_MITAD_DE_UN_BLOQUE); break;
        }
        char r2[SS_RUTA_MAX];
        ruta_de("c2.bvg", r2, sizeof(r2));
        SsArchivo *a = ss_abrir(r2, SS_CREAR);
        bool esc = a && ss_escribir(a, x, tam);
        if (!ss_cerrar(a) || !esc) fallo = TXT(NO_SE_PUDO_ESCRIBIR_LA_COPIA);
        else if (leer_entero(r2, k, &leido, false, b)) fallo = que;
    }
    free(x);
    free(orig);
    if (fallo) return mal(d, n, TXT(SE_ACEPTO), fallo);
    snprintf(d, n, TXT(N_9_MANIPULACIONES_RECHAZADAS_BIT));
    return true;
}

// --- 4. Recuperar tras un corte de luz (7.3) ----------------------------------------------------------------------
static bool t_recuperar(char *d, size_t n)
{
    Bufs b;
    if (!b.ok()) return mal(d, n, TXT(SIN_MEMORIA));
    uint8_t dek[CLAVE_TAM], otra[CLAVE_TAM];
    dek_prueba(dek, 0);
    dek_prueba(otra, 1);
    char ruta[SS_RUTA_MAX];
    ruta_de("r.bvg", ruta, sizeof(ruta));
    uint64_t q = 0, leido = 0;
    uint8_t marca = 0;
    // a) cortado con un bloque a medias detrás: quedan los 3 llenos, cerrado con la marca 2
    if (!escribir_falso(ruta, dek, 3 * FLUJO_BLOQUE + 5000, true, 3000, b)) return mal(d, n, TXT(NO_SE_PUDO_ESCRIBIR_A));
    ResultadoRecuperar r = flujo_recuperar(ruta, dek, CONT_GRABACION, &q);
    if (r != FR_CERRADO || q != 3 * FLUJO_BLOQUE) return mal(d, n, TXT(A_MEDIAS_RESULTADO_BYTES), (int)r, (unsigned long long)q);
    if (!leer_entero(ruta, dek, &leido, true, b, &marca) || leido != q || marca != 2)
        return mal(d, n, TXT(A_MEDIAS_TRAS_CERRARLO_NO_SE_LEE), (unsigned long long)leido, (unsigned)marca);
    // b) otra vez: ya está completo, no cambia nada
    long antes = ss_tamano(ruta);
    r = flujo_recuperar(ruta, dek, CONT_GRABACION, &q);
    if (r != FR_COMPLETO || q != 3 * FLUJO_BLOQUE || ss_tamano(ruta) != antes)
        return mal(d, n, TXT(RECUPERAR_DOS_VECES_CAMBIA_EL), (int)r);
    // c) cortado justo entre bloques
    if (!escribir_falso(ruta, dek, 2 * FLUJO_BLOQUE, true, 0, b)) return mal(d, n, TXT(NO_SE_PUDO_ESCRIBIR_C));
    r = flujo_recuperar(ruta, dek, CONT_GRABACION, &q);
    if (r != FR_CERRADO || q != 2 * FLUJO_BLOQUE || !leer_entero(ruta, dek, &leido, true, b) || leido != q)
        return mal(d, n, TXT(ENTRE_BLOQUES), (int)r, (unsigned long long)q);
    // d) completo (el corte llegó tras cerrarlo): se queda entero, con su último bloque normal
    if (!escribir_falso(ruta, dek, FLUJO_BLOQUE + 777, false, 0, b)) return mal(d, n, TXT(NO_SE_PUDO_ESCRIBIR_D));
    r = flujo_recuperar(ruta, dek, CONT_GRABACION, &q);
    if (r != FR_COMPLETO || q != FLUJO_BLOQUE + 777 || !leer_entero(ruta, dek, &leido, true, b, &marca) || marca != 1)
        return mal(d, n, TXT(COMPLETO), (int)r, (unsigned long long)q);
    // e) un bloque dañado en medio: se queda lo de antes
    if (!escribir_falso(ruta, dek, 4 * FLUJO_BLOQUE, true, 0, b)) return mal(d, n, TXT(NO_SE_PUDO_ESCRIBIR_E));
    if (!alterar_byte(ruta, flujo_pos(2) + 9)) return mal(d, n, TXT(NO_SE_PUDO_DANAR_E));
    r = flujo_recuperar(ruta, dek, CONT_GRABACION, &q);
    if (r != FR_CERRADO || q != 2 * FLUJO_BLOQUE || !leer_entero(ruta, dek, &leido, true, b) || leido != q)
        return mal(d, n, TXT(BLOQUE_DANADO), (int)r, (unsigned long long)q);
    // f) solo media cabecera; g) no existe; h) de otra bóveda
    {
        SsArchivo *a = ss_abrir(ruta, SS_CREAR);
        bool ok = a && ss_escribir(a, NO_T("BVDA"), 4);
        if (!ss_cerrar(a) || !ok) return mal(d, n, TXT(NO_SE_PUDO_ESCRIBIR_F));
    }
    if ((r = flujo_recuperar(ruta, dek, CONT_GRABACION, &q)) != FR_SIN_CABECERA) return mal(d, n, TXT(MEDIA_CABECERA), (int)r);
    ss_borrar(ruta);
    if ((r = flujo_recuperar(ruta, dek, CONT_GRABACION, &q)) != FR_NO_ESTA) return mal(d, n, TXT(SIN_ARCHIVO), (int)r);
    if (!escribir_falso(ruta, otra, FLUJO_BLOQUE, true, 0, b)) return mal(d, n, TXT(NO_SE_PUDO_ESCRIBIR_H));
    long t_otra = ss_tamano(ruta);
    r = flujo_recuperar(ruta, dek, CONT_GRABACION, &q);
    // (Con otra DEK la cabecera es válida pero ningún bloque descifra: se cierra vacío. Nunca se lee nada.)
    if ((r != FR_CERRADO && r != FR_DANADO) || q != 0) return mal(d, n, TXT(DE_OTRA_BOVEDA), (int)r, (unsigned long long)q);
    (void)t_otra;
    snprintf(d, n, TXT(A_MEDIAS_ENTRE_BLOQUES_COMPLETO));
    return true;
}

// --- 5. Borrado seguro (7.5) -----------------------------------------------------------------------------------------
// --- 4b. Con clave pública (V8): la cabecera y quién puede abrirlo -------------------------------------------------
static bool t_publica(char *d, size_t n)
{
    Bufs b;
    if (!b.ok()) return mal(d, n, TXT(SIN_MEMORIA));
    if (!ss_crear_carpeta(DIR_GRAB)) return mal(d, n, TXT(NO_SE_PUDO_CREAR), DIR_GRAB);
    uint8_t dek[CLAVE_TAM], priv[X25519_TAM], pub[X25519_TAM], otra[X25519_TAM], otra_pub[X25519_TAM];
    dek_prueba(dek, 0);
    char r1[SS_RUTA_MAX], r2[SS_RUTA_MAX];
    ruta_de("p1.bvg", r1, sizeof(r1));
    ruta_de("p2.bvg", r2, sizeof(r2));
    const uint32_t T = FLUJO_BLOQUE + 999;
    if (!escribir_falso(r1, dek, T, false, 0, b) || !escribir_falso(r2, dek, T, false, 0, b))
        return mal(d, n, TXT(NO_SE_PUDO_ESCRIBIR));
    uint8_t c1[CONT_CAB], c2[CONT_CAB];
    SsArchivo *a = ss_abrir(r1, SS_LEER);
    bool ok = a && ss_leer_en(a, 0, c1, CONT_CAB) == CONT_CAB;
    ss_cerrar(a);
    a = ss_abrir(r2, SS_LEER);
    ok = ok && a && ss_leer_en(a, 0, c2, CONT_CAB) == CONT_CAB;
    ss_cerrar(a);
    if (!ok) return mal(d, n, TXT(NO_SE_PUDO_LEER));
    // Modo 2 en la cabecera y una efímera nueva en cada archivo (la que va en el sitio de la sal).
    if (flujo_modo(c1) != FLUJO_MODO_PUBLICA || memcmp(c1 + 8, c2 + 8, X25519_TAM) == 0)
        return mal(d, n, TXT(CON_CLAVE_PUBLICA_LA_CABECERA_NO));
    // Se abre con la privada de su par, nunca con la de otro par ni con la DEK sola (como si fuera modo 1).
    par_prueba(0, priv);
    par_prueba(1, otra);
    Flujo f;
    ok = x25519_publica(priv, pub) && x25519_publica(otra, otra_pub) && flujo_abrir_privada(&f, priv, pub, c1, nullptr);
    uint8_t k1[CLAVE_TAM];
    memcpy(k1, f.k, CLAVE_TAM);
    flujo_borrar(&f);
    Flujo g;
    bool otro_abre = flujo_abrir_privada(&g, otra, otra_pub, c1, nullptr) && memcmp(g.k, k1, CLAVE_TAM) == 0;
    flujo_borrar(&g);
    uint8_t c1_como_1[CONT_CAB];
    memcpy(c1_como_1, c1, CONT_CAB);
    c1_como_1[6] = FLUJO_MODO_DEK;
    bool dek_abre = false;
    if (flujo_abrir(&g, dek, c1_como_1, nullptr)) {   // (la cabecera vale, pero la subclave sale otra)
        SsArchivo *x = ss_abrir(r1, SS_LEER);
        uint32_t llenos = 0, resto = 0;
        size_t k = 0;
        dek_abre = x && flujo_medir(ss_tam_abierto(x), &llenos, &resto) &&
                   flujo_leer_bloque(x, &g, 0, llenos, resto, b.cif, b.claro, &k);
        ss_cerrar(x);
    }
    flujo_borrar(&g);
    cripto_borrar(priv, sizeof(priv));
    cripto_borrar(otra, sizeof(otra));
    cripto_borrar(k1, sizeof(k1));
    if (!ok) return mal(d, n, TXT(CON_CLAVE_PUBLICA_NO_SE_ABRE_CON));
    if (otro_abre || dek_abre) return mal(d, n, TXT(CON_CLAVE_PUBLICA_SE_ABRE_SIN_SU));
    // Sin nadie que dé la privada (la bóveda cerrada), flujo_abrir no puede abrirlo.
    const FlujoAyuda *antes = flujo_ayuda();
    flujo_fijar_ayuda(nullptr);
    bool sin = flujo_abrir(&g, dek, c1, nullptr);
    flujo_borrar(&g);
    // Recordado (oír justo después): abre ESE archivo sin la DEK, pero no otro.
    Flujo rec;
    uint8_t pv[X25519_TAM];
    par_prueba(0, pv);
    bool rec_ok = flujo_abrir_privada(&rec, pv, pub, c1, nullptr);
    cripto_borrar(pv, sizeof(pv));
    const FlujoAyuda con_rec = {nullptr, &rec};
    flujo_fijar_ayuda(&con_rec);
    bool abre_ese = rec_ok && flujo_abrir(&g, nullptr, c1, nullptr) && memcmp(g.k, rec.k, CLAVE_TAM) == 0;
    flujo_borrar(&g);
    bool abre_otro = flujo_abrir(&g, nullptr, c2, nullptr);
    flujo_borrar(&g);
    flujo_borrar(&rec);
    flujo_fijar_ayuda(antes);
    if (sin || abre_otro) return mal(d, n, TXT(CON_CLAVE_PUBLICA_SE_ABRE_SIN_SU));
    if (!abre_ese) return mal(d, n, TXT(CON_CLAVE_PUBLICA_NO_SE_ABRE_CON));
    snprintf(d, n, TXT(CON_CLAVE_PUBLICA_EFIMERA_NUEVA_EN));
    return true;
}

// --- 4b bis. La subclave preparada (V8, tras la huella 6536b85d) ---------------------------------------------------
// Abrir una grabación con clave pública cuesta un X25519 (~170 ms en el T-Deck). La pantalla de escuchar la prepara al
// abrir la grabación y la usa al empezar a sonar (flujo_abrir_memo, llenado_abrir): sin calcular nada, solo ESE archivo.
static bool t_memo(char *d, size_t n)
{
    Bufs b;
    if (!b.ok()) return mal(d, n, TXT(SIN_MEMORIA));
    if (!ss_crear_carpeta(DIR_GRAB)) return mal(d, n, TXT(NO_SE_PUDO_CREAR), DIR_GRAB);
    uint8_t dek[CLAVE_TAM];
    dek_prueba(dek, 0);
    char r1[SS_RUTA_MAX], r2[SS_RUTA_MAX];
    ruta_de("m1.bvg", r1, sizeof(r1));
    ruta_de("m2.bvg", r2, sizeof(r2));
    const uint32_t T = 2 * FLUJO_BLOQUE + 321;
    if (!escribir_falso(r1, dek, T, false, 0, b) || !escribir_falso(r2, dek, T, false, 0, b))
        return mal(d, n, TXT(NO_SE_PUDO_ESCRIBIR));
    uint8_t c1[CONT_CAB], c2[CONT_CAB];
    SsArchivo *a = ss_abrir(r1, SS_LEER);
    bool ok = a && ss_leer_en(a, 0, c1, CONT_CAB) == CONT_CAB;
    ss_cerrar(a);
    a = ss_abrir(r2, SS_LEER);
    ok = ok && a && ss_leer_en(a, 0, c2, CONT_CAB) == CONT_CAB;
    ss_cerrar(a);
    if (!ok) return mal(d, n, TXT(NO_SE_PUDO_LEER));
    // La subclave de r1, como al abrir su pantalla (con la privada).
    Flujo memo, f;
    if (!flujo_abrir(&memo, dek, c1, nullptr)) return mal(d, n, TXT(CON_CLAVE_PUBLICA_NO_SE_ABRE_CON));
    // Sin nadie que dé la privada: si abre, es que no calculó nada (usó la preparada).
    const FlujoAyuda *antes = flujo_ayuda();
    flujo_fijar_ayuda(nullptr);
    uint8_t tipo = 0;
    bool abre = flujo_abrir_memo(&f, nullptr, c1, &tipo, &memo) && tipo == CONT_GRABACION &&
                memcmp(f.k, memo.k, CLAVE_TAM) == 0;
    flujo_borrar(&f);
    uint32_t bytes = 0;
    LlenadoCopia *l = llenado_abrir(r1, dek, &bytes, &memo);   // (como la copia de la PSRAM al empezar a sonar)
    bool copia = l && bytes == T;
    llenado_cerrar(l);
    bool otro = flujo_abrir_memo(&f, dek, c2, nullptr, &memo);   // la de r1 no abre r2
    flujo_borrar(&f);
    l = llenado_abrir(r2, dek, &bytes, &memo);
    otro = otro || l;
    llenado_cerrar(l);
    flujo_borrar(&memo);   // a cero: ya no abre nada
    bool cero = flujo_abrir_memo(&f, dek, c1, nullptr, &memo);
    flujo_borrar(&f);
    flujo_fijar_ayuda(antes);
    // Con quien da la privada y sin subclave preparada, se abre igual (calculándola).
    bool sin_memo = flujo_abrir_memo(&f, dek, c2, nullptr, nullptr);
    flujo_borrar(&f);
    ss_borrar(r1);
    ss_borrar(r2);
    if (!abre || !copia) return mal(d, n, TXT(MEMO_NO_ABRE_SIN_CALCULAR));
    if (otro || cero) return mal(d, n, TXT(MEMO_ABRE_OTRO));
    if (!sin_memo) return mal(d, n, TXT(CON_CLAVE_PUBLICA_NO_SE_ABRE_CON));
    snprintf(d, n, TXT(MEMO_BIEN));
    return true;
}

// --- 4c. Grabaciones rápidas (V8): nombre y fecha cifrados con la pública, el límite y la lista -------------------
static bool t_rapidas(char *d, size_t n)
{
    Bufs b;
    if (!b.ok()) return mal(d, n, TXT(SIN_MEMORIA));
    const char *car = DIR_GRAB "/rapidas";
    ss_borrar_arbol(car);
    if (!ss_crear_carpeta(car)) return mal(d, n, TXT(NO_SE_PUDO_CREAR), car);
    uint8_t dek[CLAVE_TAM], otra[CLAVE_TAM], priv[X25519_TAM], pub[X25519_TAM];
    dek_prueba(dek, 0);
    dek_prueba(otra, 1);
    if (!privada_prueba(dek, priv, pub)) return mal(d, n, TXT(SIN_MEMORIA));
    cripto_borrar(priv, sizeof(priv));
    RapCuenta c;
    if (!rap_contar(car, &c) || c.n != 0 || rap_queda(c) != (uint64_t)RAP_MAX_S * GRAB_BYTES_S)
        return mal(d, n, TXT(RAPIDAS_LA_CUENTA_NO_CUADRA), (unsigned)c.n);
    // Tres grabaciones (audio falso, la del medio con un nombre con ñ y tildes).
    static const char *const FID[3] = {"00112233445566aa", "00112233445566bb", "00112233445566cc"};
    const char *nombre_n = NO_T("Grabación rápida: año ñandú");
    const uint32_t TAM[3] = {FLUJO_BLOQUE * 2 + 10, 5, 3 * FLUJO_BLOQUE};
    char ra[SS_RUTA_MAX], ri[SS_RUTA_MAX];
    uint64_t total = 0;
    for (int i = 0; i < 3; i++) {
        if (!rap_rutas(car, FID[i], ra, ri, sizeof(ra)) ||
            !escribir_falso(ra, dek, TAM[i], false, 0, b) ||
            !rap_info_escribir(ri, pub, 1700000000u + (uint32_t)i, i == 1 ? nombre_n : NO_T("Prueba")))
            return mal(d, n, TXT(NO_SE_PUDO_ESCRIBIR));
        total += TAM[i];
    }
    if (!rap_contar(car, &c) || c.n != 3 || c.bytes_audio != total)
        return mal(d, n, TXT(RAPIDAS_LA_CUENTA_NO_CUADRA), (unsigned)c.n);
    char fids[12][RAP_FID + 1];
    if (rap_listar(car, fids, 12) != 3) return mal(d, n, TXT(RAPIDAS_LA_LISTA_NO_CUADRA));
    // El nombre y la fecha salen con su DEK (la privada de su par), nunca con otra.
    uint32_t fecha = 0;
    char nombre[RAP_NOMBRE_MAX];
    rap_rutas(car, FID[1], ra, ri, sizeof(ra));
    bool ok = rap_info_leer(ri, dek, &fecha, nombre, sizeof(nombre)) && fecha == 1700000001u &&
              strcmp(nombre, nombre_n) == 0 && !rap_info_leer(ri, otra, &fecha, nombre, sizeof(nombre));
    // Nada del nombre en claro en la tarjeta.
    size_t m = 0;
    uint8_t *x = ss_leer(ri, &m, 4096);
    for (size_t i = 0; ok && x && i + 8 <= m; i++) ok = memcmp(x + i, NO_T("ndú"), 4) != 0 && memcmp(x + i, NO_T("Grabaci"), 7) != 0;
    free(x);
    if (!ok) return mal(d, n, TXT(RAPIDAS_EL_NOMBRE_NO_SE_LEE_BIEN));
    // Límite: con 10 grabaciones, ya no queda; y con 2 horas en total, tampoco (aunque sean menos de 10).
    RapCuenta diez = {RAP_MAX_N, 1000}, dos_h = {2, (uint64_t)RAP_MAX_S * GRAB_BYTES_S}, casi = {9, 1000};
    if (rap_queda(diez) || rap_queda(dos_h) || rap_queda(casi) != (uint64_t)RAP_MAX_S * GRAB_BYTES_S - 1000)
        return mal(d, n, TXT(RAPIDAS_EL_LIMITE_NO_CUADRA));
    // Un archivo que no es suyo (otro nombre) no cuenta.
    {
        char r[SS_RUTA_MAX];
        snprintf(r, sizeof(r), "%s/%s", car, NO_T("otro.txt"));
        SsArchivo *a = ss_abrir(r, SS_CREAR);
        bool e = a && ss_escribir(a, "x", 1);
        ss_cerrar(a);
        if (!e || !rap_contar(car, &c) || c.n != 3 || rap_listar(car, fids, 12) != 3)
            return mal(d, n, TXT(RAPIDAS_LA_LISTA_NO_CUADRA));
    }
    ss_borrar_arbol(car);
    snprintf(d, n, TXT(RAPIDAS_BIEN));
    return true;
}

static bool t_borrado(char *d, size_t n)
{
    Bufs b;
    if (!b.ok()) return mal(d, n, TXT(SIN_MEMORIA));
    uint8_t dek[CLAVE_TAM];
    dek_prueba(dek, 0);
    char ruta[SS_RUTA_MAX];
    ruta_de("s.bvg", ruta, sizeof(ruta));
    const uint32_t T = 2 * FLUJO_BLOQUE + 1234;
    if (!escribir_falso(ruta, dek, T, false, 0, b)) return mal(d, n, TXT(NO_SE_PUDO_ESCRIBIR));
    long tam = ss_tamano(ruta);
    volatile uint8_t prog = 0;
    if (!ss_sobrescribir_ceros(ruta, &prog) || prog != 100) return mal(d, n, TXT(NO_SE_PUDO_SOBRESCRIBIR), (unsigned)prog);
    size_t m = 0;
    uint8_t *x = ss_leer(ruta, &m, 1u << 20);
    bool ceros = x && (long)m == tam;
    for (size_t i = 0; ceros && i < m; i++) ceros = x[i] == 0;
    free(x);
    if (!ceros) return mal(d, n, TXT(TRAS_SOBRESCRIBIR_NO_TODO_ES));
    if (!escribir_falso(ruta, dek, T, false, 0, b)) return mal(d, n, TXT(NO_SE_PUDO_ESCRIBIR_2));
    if (!ss_borrar_seguro(ruta) || ss_existe(ruta)) return mal(d, n, TXT(EL_BORRADO_SEGURO_NO_LO_QUITA));
    if (!ss_borrar_seguro(ruta)) return mal(d, n, TXT(BORRAR_LO_QUE_YA_NO_ESTA_DEBERIA));
    if (ss_borrar_seguro("/fuera_de_la_carpeta.bvg") || ss_sobrescribir_ceros("/x.bvg"))
        return mal(d, n, TXT(TOCA_ALGO_FUERA_DE_CARPETA));
    // (V8) Uno largo (muchos trozos) y la tarjeta falla dos veces al sobrescribirlo: se repite ese trozo y queda todo a
    // cero. Antes, un solo fallo lo daba todo por perdido («Descartar» decía E-AUD-16 con la tarjeta bien puesta).
    const uint32_t TL = 40 * FLUJO_BLOQUE + 77;
    if (!escribir_falso(ruta, dek, TL, false, 0, b)) return mal(d, n, TXT(NO_SE_PUDO_ESCRIBIR_2));
    long tl = ss_tamano(ruta);
    ss_prueba_fallar(2);
    bool sobre = ss_sobrescribir_ceros(ruta, &prog);
    ss_prueba_fallar(0);
    x = ss_leer(ruta, &m, 1u << 20);
    ceros = x && (long)m == tl;
    for (size_t i = 0; ceros && i < m; i++) ceros = x[i] == 0;
    free(x);
    if (!sobre || !ceros) return mal(d, n, TXT(SOBRE_FALLA_NO_REPITE));
    // Y si la tarjeta falla siempre: lo dice (false), pero el archivo se borra igual (va cifrado).
    ss_prueba_fallar(1000);
    bool dice = !ss_borrar_seguro(ruta);
    ss_prueba_fallar(0);
    if (!dice || ss_existe(ruta)) return mal(d, n, TXT(SOBRE_FALLA_SIEMPRE));
    snprintf(d, n, TXT(BYTES_SOBRESCRITOS_CON_CEROS), tam);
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
        if (c[i] != E[i]) return mal(d, n, TXT(N_1_S_DE_AUDIO_EL_BYTE_ES_DEBERIA), (unsigned)i, c[i], E[i]);
    grab_cabecera_wav(c, GRAB_MAX_BYTES);
    uint32_t riff = c[4] | (c[5] << 8) | ((uint32_t)c[6] << 16) | ((uint32_t)c[7] << 24);
    uint32_t data = c[40] | (c[41] << 8) | ((uint32_t)c[42] << 16) | ((uint32_t)c[43] << 24);
    if (riff != GRAB_MAX_BYTES + 36 || data != GRAB_MAX_BYTES) return mal(d, n, TXT(N_2_H_TAMANOS_MAL), (unsigned)riff, (unsigned)data);
    snprintf(d, n, TXT(RIFF_WAVE_PCM_16_BITS_MONO_16), (unsigned)GRAB_MAX_BYTES);
    return true;
}

// --- 6b. El .wav por trozos de la web: cabecera + audio descifrado bloque a bloque ----------------------------------
static bool t_wav_trozos(char *d, size_t n)
{
    Bufs b;
    if (!b.ok()) return mal(d, n, TXT(SIN_MEMORIA));
    uint8_t dek[CLAVE_TAM];
    dek_prueba(dek, 0);
    char ruta[SS_RUTA_MAX];
    ruta_de("w.bvg", ruta, sizeof(ruta));
    const uint32_t T = 2 * FLUJO_BLOQUE + 4000;
    if (!escribir_falso(ruta, dek, T, false, 0, b)) return mal(d, n, TXT(NO_SE_PUDO_ESCRIBIR));
    uint32_t audio = 0;
    LectorWav *l = wav_abrir(ruta, dek, &audio);
    if (!l || audio != T) {
        wav_cerrar(l);
        return mal(d, n, TXT(NO_SE_ABRE_BYTES), (unsigned)audio);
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
    if (!ok || err || total != T || trozos != 4) return mal(d, n, TXT(EL_WAV_NO_SALE_BIEN_TROZOS_BYTES), trozos,
                                                            (unsigned long long)total, (int)err);
    // Con un bloque alterado: se para con error al llegar a él (y no da lo alterado).
    if (!alterar_byte(ruta, flujo_pos(1) + 50)) return mal(d, n, TXT(NO_SE_PUDO_ALTERAR));
    l = wav_abrir(ruta, dek, &audio);
    trozos = 0;
    err = false;
    while (l) {
        const uint8_t *p = nullptr;
        if (!wav_trozo(l, &p, &err)) break;
        trozos++;
    }
    wav_cerrar(l);
    if (!err || trozos != 2) return mal(d, n, TXT(CON_UN_BLOQUE_ALTERADO_NO_SE), trozos);
    if (wav_abrir("/carpeta_segura/no_existe.bvg", dek, &audio)) return mal(d, n, TXT(ABRE_UNA_QUE_NO_EXISTE));
    snprintf(d, n, TXT(CABECERA_Y_3_BLOQUES_DESCIFRADOS));
    return true;
}

// --- 7. Límites: 2 horas y espacio de la microSD ------------------------------------------------------------------
static bool t_limites(char *d, size_t n)
{
    // 2 horas por grabación (V8; hasta la V7, 2 minutos, y hasta la v0.7.9, 5). La copia para oír enseguida, solo
    // para las de hasta 2 minutos (las largas se oyen leyendo la microSD).
    if (GRAB_MAX_S != 7200 || GRAB_MAX_BYTES != 230400000u || COPIA_MAX_BYTES != 3840000u)
        return mal(d, n, TXT(EL_LIMITE_NO_ES_DE_2_HORAS));
    struct C {
        uint64_t libres;
        uint32_t s;
    };
    const uint64_t M = GRAB_MARGEN_SD;
    const C casos[] = {
        {0, 0}, {M, 0}, {M + 32064u * 5, 5}, {M + 32064u * 10, 10}, {M + 32064u * 119, 119},
        {M + 32064ull * 7199, 7199}, {M + 32064ull * 7200, 7200}, {M + 32064ull * 9000, 7200}, {64ull << 30, 7200},
    };
    for (const C &c : casos)
        if (grab_segundos_posibles(c.libres) != c.s)
            return mal(d, n, TXT(CON_BYTES_LIBRES_S_DEBERIAN), (unsigned long long)c.libres,
                       (unsigned)grab_segundos_posibles(c.libres), (unsigned)c.s);
    // Lo que cabe de verdad: 2 h en el formato de la tarjeta (con sus etiquetas) no pasan de lo calculado.
    if (flujo_tam(GRAB_MAX_BYTES) > 32064ull * 7200) return mal(d, n, TXT(LAS_ETIQUETAS_OCUPAN_MAS_DE_LO));
    char t[16];
    grab_tiempo(119999, t, sizeof(t));
    if (strcmp(t, "1:59")) return mal(d, n, TXT(N_1_59_SALE), t);
    grab_tiempo(120000, t, sizeof(t));
    if (strcmp(t, "2:00")) return mal(d, n, TXT(N_2_00_SALE), t);
    grab_tiempo(300000, t, sizeof(t));   // (las de antes, de 5 min, se siguen enseñando bien)
    if (strcmp(t, "5:00")) return mal(d, n, TXT(N_5_00_SALE), t);
    grab_tiempo(7200000, t, sizeof(t));
    if (strcmp(t, "2:00:00")) return mal(d, n, TXT(N_2_00_00_SALE), t);
    if (grab_ms(32000) != 1000 || grab_ms(GRAB_MAX_BYTES) != 7200000) return mal(d, n, TXT(DURACIONES_MAL));
    snprintf(d, n, TXT(N_2_H_COMO_MUCHO_BYTES_CON_POCO), (unsigned)GRAB_MAX_BYTES, (unsigned)(GRAB_MARGEN_SD >> 20), (unsigned)GRAB_MIN_S);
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
    if (pico > 60) return mal(d, n, TXT(LA_CONTINUA_NO_SE_QUITA_QUEDA), (unsigned)pico);
    // Voz en un solo canal (el otro a 0): pasa entera; con tope si satura.
    FiltroDc g;
    for (int i = 0; i < 256; i++) {
        est[2 * i] = (int16_t)((i & 16) ? 8000 : -8000);   // onda cuadrada de 500 Hz
        est[2 * i + 1] = 0;
    }
    pico = 0;
    grab_mezclar(est, 256, mono, &g, &pico);
    if (pico < 7000 || pico > 17000) return mal(d, n, TXT(UN_SOLO_CANAL_PICO), (unsigned)pico);
    for (int i = 0; i < 256; i++) est[2 * i] = est[2 * i + 1] = (int16_t)((i & 16) ? 30000 : -30000);
    FiltroDc h;
    grab_mezclar(est, 256, mono, &h, nullptr);
    // Los dos canales a tope suman más de 16 bits: se queda en el tope, sin dar la vuelta (no cambia de signo).
    if (mono[16] != 32767) return mal(d, n, TXT(SATURADO_DEBERIA_32767), (int)mono[16]);
    for (int i = 16; i < 32; i++)
        if (mono[i] <= 0) return mal(d, n, TXT(AL_SATURAR_DA_LA_VUELTA_MUESTRA), i, (int)mono[i]);
    // Volumen: 0 = silencio; sube siempre; el máximo satura sin dar la vuelta; mono → estéreo.
    for (uint8_t v = 1; v <= GRAB_VOL_MAX; v++)
        if (grab_factor_volumen(v) <= grab_factor_volumen(v - 1)) return mal(d, n, TXT(EL_VOLUMEN_NO_SUBE), (unsigned)v);
    int16_t m2[4] = {1000, -1000, 30000, -30000}, e2[8];
    grab_a_estereo(m2, 4, 0, e2);
    for (int i = 0; i < 8; i++)
        if (e2[i]) return mal(d, n, TXT(VOLUMEN_0_NO_ES_SILENCIO));
    grab_a_estereo(m2, 4, GRAB_VOL_MAX, e2);
    if (e2[0] != e2[1] || e2[0] != 2000 || e2[4] != 32767 || e2[6] != -32768) return mal(d, n, TXT(VOLUMEN_MAXIMO_MAL));
    int16_t mismo[8] = {100, -200, 300, -400};   // el mismo búfer de entrada y salida
    grab_a_estereo(mismo, 4, 8, mismo);
    if (mismo[0] != 100 || mismo[1] != 100 || mismo[6] != -400 || mismo[7] != -400) return mal(d, n, TXT(EN_EL_MISMO_BUFER_MAL));
    if (grab_ganancia(0) >= grab_ganancia(1) || grab_ganancia(1) >= grab_ganancia(2) || grab_ganancia(2) > 14)
        return mal(d, n, TXT(SENSIBILIDADES_DEL_MICROFONO_MAL));
    snprintf(d, n, TXT(SIN_CONTINUA_UN_CANAL_O_LOS_DOS), (unsigned)GRAB_VOL_MAX);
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
            return mal(d, n, TXT(UN_TONO_DE_HZ_10000_SALE_CON), (double)casos[i].hz,
                       p[i], casos[i].min, casos[i].max);
    }
    snprintf(d, n, TXT(N_10_HZ_50_HZ_100_HZ_150_HZ_1_KHZ),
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
            return mal(d, n, TXT(UN_TONO_DE_HZ_CON_SU_MUESCA_SALE), (double)f0, con, sin);
        peor_dentro = con > peor_dentro ? con : peor_dentro;
        const float otras[] = {f0 * 0.5f, f0 * 2.0f};
        for (float f1 : otras) {
            if (f1 < 150.0f || f1 > 7900.0f) continue;
            int a = pico_tono(f1, zum), b = pico_tono(f1);
            float perdida = 20.0f * log10f((float)b / (float)(a > 0 ? a : 1));
            if (perdida > 1.0f)
                return mal(d, n, TXT(LA_MUESCA_DE_HZ_BAJA_UN_TONO_DE), (double)f0,
                           (double)f1, (double)perdida);
            peor_fuera = perdida > peor_fuera ? perdida : peor_fuera;
        }
    }
    // Dos a la vez; y sin frecuencia (0) o fuera de 150..7900 Hz, sin filtro: igual que sin muescas.
    const uint16_t dos[ZUM_MAX] = {1000, 3000};
    if (pico_tono(1000, dos) * 31 > pico_tono(1000) || pico_tono(3000, dos) * 31 > pico_tono(3000))
        return mal(d, n, TXT(CON_DOS_MUESCAS_1000_Y_3000_HZ));
    const uint16_t nada[ZUM_MAX] = {0, 0}, fuera[ZUM_MAX] = {100, 8000};
    const float prueba_sin[] = {120.0f, 1000.0f, 7000.0f};
    for (float f1 : prueba_sin)
        if (pico_tono(f1, nada) != pico_tono(f1) || pico_tono(f1, fuera) != pico_tono(f1))
            return mal(d, n, TXT(SIN_MUESCA_0_100_U_8000_HZ_EL), (double)f1);
    snprintf(d, n, TXT(N_200_1000_2500_Y_6000_HZ_SU_TONO),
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
    if (!x || !a || !b || !trabajo) fallo = TXT(SIN_MEMORIA);
    // 1) Solo ruido: ningún tono.
    if (!fallo) {
        if (!zum_falso(x, nullptr, 0, a, b, trabajo, false, nullptr)) fallo = TXT(NO_CALCULA_EL_ESPECTRO);
        else if ((k = zum_buscar(a, b, ZUM_UMBRAL_DB, t, 3)) != 0) {
            fallo = TXT(CON_SOLO_RUIDO_VE_UN_TONO);
            snprintf(txt, sizeof(txt), NO_T(" (%.0f Hz, %.1f dB)"), (double)t[0].hz, (double)t[0].db);
        }
    }
    // 2) Un tono fijo de 1234,5 Hz (30 % del ruido en amplitud): se halla a ±8 Hz y su muesca lo quita.
    const TonoFalso uno[] = {{1234.5f, 300.0f, false}};
    if (!fallo) {
        zum_falso(x, uno, 1, a, b, trabajo, false, nullptr);
        k = zum_buscar(a, b, 3.0f, t, 3);
        if (k == 0 || fabsf(t[0].hz - 1234.5f) > 8.0f || t[0].db < ZUM_UMBRAL_DB) {
            fallo = TXT(NO_HALLA_UN_TONO_FIJO_DE_1234_5);
            if (k) snprintf(txt, sizeof(txt), TXT(HALLA_HZ_DB), (double)t[0].hz, (double)t[0].db);
        } else {
            hz_hallado = t[0].hz;
            s_antes = t[0].db;
            const uint16_t zum[ZUM_MAX] = {(uint16_t)lrintf(hz_hallado), 0};
            zum_falso(x, uno, 1, a, b, trabajo, true, zum);
            float sa = zum_sobresale_hz(a, hz_hallado), sb = zum_sobresale_hz(b, hz_hallado);
            s_despues = sa > sb ? sa : sb;
            if (s_despues >= 6.0f) {
                fallo = TXT(SU_MUESCA_NO_LO_QUITA);
                snprintf(txt, sizeof(txt), TXT(SOBRESALE_DB_ANTES), (double)s_despues, (double)s_antes);
            }
        }
    }
    // 3) Dos tonos fijos: los dos, primero el que más sobresale.
    const TonoFalso dos[] = {{700.0f, 200.0f, false}, {4321.0f, 600.0f, false}};
    if (!fallo) {
        zum_falso(x, dos, 2, a, b, trabajo, false, nullptr);
        k = zum_buscar(a, b, ZUM_UMBRAL_DB, t, 3);
        if (k != 2 || fabsf(t[0].hz - 4321.0f) > 8.0f || fabsf(t[1].hz - 700.0f) > 8.0f) {
            fallo = TXT(CON_DOS_TONOS_700_Y_4321_HZ_NO);
            snprintf(txt, sizeof(txt), TXT(HALLA_Y_HZ), (unsigned)k, (double)(k > 0 ? t[0].hz : 0.0f),
                     (double)(k > 1 ? t[1].hz : 0.0f));
        }
    }
    // 4) Un tono que no sigue (solo en la primera mitad): no es zumbido.
    const TonoFalso cambia[] = {{2000.0f, 600.0f, true}};
    if (!fallo) {
        zum_falso(x, cambia, 1, a, b, trabajo, false, nullptr);
        if ((k = zum_buscar(a, b, ZUM_UMBRAL_DB, t, 3)) != 0) {
            fallo = TXT(UN_TONO_QUE_NO_SIGUE_SOLO_1_S);
            snprintf(txt, sizeof(txt), NO_T(" (%.0f Hz)"), (double)t[0].hz);
        }
    }
    if (x) memset(x, 0, N * sizeof(int16_t));
    free(x);
    free(a);
    free(b);
    free(trabajo);
    if (fallo) return mal(d, n, "%s%s", fallo, txt);
    snprintf(d, n, TXT(SOLO_RUIDO_NADA_1234_5_HZ_LO),
             (double)hz_hallado, (double)s_antes, (double)s_despues);
    return true;
}

// --- 8c. Nivel de la voz (para subirla al escucharla en el T-Deck) --------------------------------------------------
static bool t_nivel(char *d, size_t n)
{
    MedidorNivel m;
    nivel_empezar(&m);
    if (nivel_resultado(&m) != 0) return mal(d, n, TXT(SIN_DATOS_DEBERIA_DAR_0));
    for (uint32_t i = 0; i < NIVEL_SALTAR; i++) nivel_trozo(&m, 30000);   // el arranque del micrófono no cuenta
    for (int i = 0; i < 300; i++) nivel_trozo(&m, (uint16_t)(900 + (i % 7) * 20));   // voz floja (900..1020)
    for (int i = 0; i < 3; i++) nivel_trozo(&m, 25000);   // tres golpes sueltos (1 %): no cuentan
    uint16_t nv = nivel_resultado(&m);
    if (nv < 1020 || nv > 1300) return mal(d, n, TXT(VOZ_FLOJA_CON_GOLPES_NIVEL), (unsigned)nv);
    struct G {
        uint16_t nivel, ganancia;
    };
    const G g[] = {{0, 256}, {32767, 256}, {16384, 256}, {8192, 512}, {4096, 1024}, {1000, 2048}, {10, 2048}};
    for (const G &x : g)
        if (grab_ganancia_escucha(x.nivel) != x.ganancia)
            return mal(d, n, TXT(NIVEL_GANANCIA_DEBERIA), (unsigned)x.nivel,
                       (unsigned)grab_ganancia_escucha(x.nivel), (unsigned)x.ganancia);
    // La ganancia se aplica con el volumen y sin salirse de 16 bits.
    int16_t m2[3] = {1000, -1000, 20000}, e2[6];
    grab_a_estereo(m2, 3, 8, e2, 1024);   // volumen 8 (tal cual) × 4
    if (e2[0] != 4000 || e2[1] != 4000 || e2[2] != -4000 || e2[4] != 32767) return mal(d, n, TXT(LA_GANANCIA_NO_SE_APLICA_BIEN));
    snprintf(d, n, TXT(VOZ_FLOJA_NIVEL_GANANCIA_COMO),
             (unsigned)nv, (unsigned)(grab_ganancia_escucha(nv) / 256));
    return true;
}

// --- 8d. Copia de la PSRAM: qué bloque toca descifrar y cuánto se puede oír ---------------------------------------
static bool t_copia(char *d, size_t n)
{
    static_assert(COPIA_BLOQUE == FLUJO_BLOQUE, "la copia va por bloques del cifrado en flujo");
    uint8_t *datos = (uint8_t *)mem_datos(4u * COPIA_BLOQUE);
    if (!datos) return mal(d, n, TXT(SIN_MEMORIA));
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
    mal_si(copia_preparar(&c, datos, 0), TXT(ACEPTA_UNA_COPIA_VACIA));
    mal_si(copia_preparar(&c, datos, (COPIA_MAX_BLOQUES + 1u) * COPIA_BLOQUE), TXT(ACEPTA_UNA_DE_MAS_DE_2_MIN));
    mal_si(!copia_preparar(&c, datos, N), TXT(NO_SE_PREPARA));
    mal_si(c.bloques != 4 || copia_tam_bloque(&c, 3) != 100 || copia_tam_bloque(&c, 0) != COPIA_BLOQUE, TXT(BLOQUES_MAL));
    mal_si(copia_siguiente(&c) != 0 || copia_disponible(&c, 0, 1u << 20) != 0, TXT(AL_EMPEZAR_NO_ESTA_NADA));
    c.leyendo.store(2u * COPIA_BLOQUE + 10u);   // suena por el bloque 2: ese primero, luego el 3 y luego los de antes
    uint32_t orden[4];
    for (int i = 0; i < 4; i++) {
        orden[i] = copia_siguiente(&c);
        copia_marcar(&c, orden[i]);
    }
    mal_si(orden[0] != 2 || orden[1] != 3 || orden[2] != 0 || orden[3] != 1, TXT(NO_DESCIFRA_PRIMERO_LO_QUE_VA_A));
    mal_si(!copia_completa(&c) || copia_siguiente(&c) != c.bloques, TXT(NO_SE_DA_POR_ENTERA));
    mal_si(copia_disponible(&c, 0, 1u << 20) != N, TXT(ENTERA_NO_SE_PUEDE_OIR_DE_UN));
    mal_si(copia_disponible(&c, N - 50, 1u << 20) != 50 || copia_disponible(&c, N, 1u << 20) != 0, TXT(EL_FINAL_MAL));
    mal_si(copia_disponible(&c, 100, 1024) != 1024, TXT(NO_RESPETA_EL_MAXIMO));
    // Con un hueco: se oye hasta el hueco.
    copia_preparar(&c, datos, N);
    copia_marcar(&c, 0);
    copia_marcar(&c, 2);
    mal_si(copia_disponible(&c, 10, 1u << 20) != COPIA_BLOQUE - 10, TXT(PASA_POR_ENCIMA_DE_UN_BLOQUE_SIN));
    mal_si(copia_disponible(&c, COPIA_BLOQUE, 1u << 20) != 0, TXT(DA_SONIDO_DE_UN_BLOQUE_SIN));
    copia_marcar(&c, 3);
    c.leyendo.store(N);   // al final (el último ya está): da la vuelta y busca el primero que falte
    mal_si(copia_siguiente(&c) != 1, TXT(AL_FINAL_NO_VUELVE_A_POR_LO_QUE));
    // Múltiplo exacto del bloque: el último va vacío (solo la etiqueta).
    mal_si(!copia_preparar(&c, datos, 2u * COPIA_BLOQUE) || c.bloques != 3 || copia_tam_bloque(&c, 2) != 0,
           TXT(CON_UN_MULTIPLO_DEL_BLOQUE_EL));
    free(datos);
    if (!ok) return mal(d, n, "%s", falla);
    snprintf(d, n, TXT(PRIMERO_EL_BLOQUE_QUE_SUENA_Y));
    return true;
}

// --- 8e. Llenar la copia desde la grabación cifrada (lo que hace la tarea de fondo al escuchar) ---------------------
static bool t_copia_llenado(char *d, size_t n)
{
    Bufs b;
    if (!b.ok()) return mal(d, n, TXT(SIN_MEMORIA));
    uint8_t dek[CLAVE_TAM];
    dek_prueba(dek, 0);
    char ruta[SS_RUTA_MAX];
    ruta_de("c.bvg", ruta, sizeof(ruta));
    const uint32_t T = 5u * FLUJO_BLOQUE + 1000u;   // 6 bloques (el último, a medias)
    if (!escribir_falso(ruta, dek, T, false, 0, b)) return mal(d, n, TXT(NO_SE_PUDO_ESCRIBIR));
    uint32_t audio = 0;
    LlenadoCopia *l = llenado_abrir(ruta, dek, &audio);
    if (!l || audio != T) {
        llenado_cerrar(l);
        return mal(d, n, TXT(NO_SE_ABRE_BYTES), (unsigned)audio);
    }
    uint32_t tam = (T / COPIA_BLOQUE + 1u) * COPIA_BLOQUE;
    uint8_t *datos = (uint8_t *)mem_datos(tam);
    CopiaAudio c;
    if (!datos || !copia_preparar(&c, datos, T)) {
        llenado_cerrar(l);
        free(datos);
        return mal(d, n, TXT(SIN_MEMORIA_PARA_LA_COPIA));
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
        return mal(d, n, TXT(NO_TERMINA_DE_LLENARSE_BLOQUES), r, (unsigned)k);
    }
    if (!orden_ok) {
        free(datos);
        return mal(d, n, TXT(NO_DESCIFRA_PRIMERO_LO_QUE_VA_A));
    }
    if (!igual) {
        free(datos);
        return mal(d, n, TXT(LO_DESCIFRADO_EN_LA_COPIA_NO_ES));
    }
    // Con un bloque alterado en la tarjeta: se para ahí con error y ese bloque no se marca (ni se puede oír).
    if (!alterar_byte(ruta, flujo_pos(2) + 77)) {
        free(datos);
        return mal(d, n, TXT(NO_SE_PUDO_ALTERAR));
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
    if (!para) return mal(d, n, TXT(CON_UN_BLOQUE_ALTERADO_NO_SE_2), r2, pasos);
    if (!otra) return mal(d, n, TXT(LLENA_UNA_COPIA_DE_OTRO_TAMANO));
    snprintf(d, n, TXT(N_6_BLOQUES_EN_ORDEN_3_4_5_0_1_2));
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
    if (!buf) return mal(d, n, TXT(SIN_MEMORIA));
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
        if (!ok) return mal(d, n, TXT(EL_BLOQUE_NO_SE_PUDO_ESCRIBIR_NI),
                            (unsigned long)i_mal);
        return mal(d, n, TXT(NO_SE_PUDO_CERRAR_EL_ARCHIVO));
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
    if (!ok) return mal(d, n, TXT(NO_SE_PUDO_LEER_POR_TROZOS));
    if (malos) return mal(d, n, TXT(BYTES_LEIDOS_NO_SON_LOS_ESCRITOS), (unsigned long)malos);
    if (!fin_ok) return mal(d, n, TXT(AL_FINAL_DEL_ARCHIVO_LEE_DE_MAS));
    if (!medio) return mal(d, n, TXT(ESCRIBIR_EN_MEDIO_O_RECORTAR_NO));
#ifdef ARDUINO
    uint32_t kbs_lee = t_lee ? (uint32_t)((uint64_t)BLOQUE * NB * 1000u / 1024u / t_lee) : 99999;
    uint32_t kbs_esc = t_esc ? (uint32_t)((uint64_t)BLOQUE * NB * 1000u / 1024u / t_esc) : 99999;
    // Para escuchar hacen falta 32 KB/s (y descifrar va a unos 200); para grabar, lo mismo al escribir.
    if (kbs_lee < 200) return mal(d, n, TXT(LEE_A_KB_S_HACEN_FALTA_200_PARA), (unsigned long)kbs_lee);
    if (kbs_esc < 40) return mal(d, n, TXT(ESCRIBE_A_KB_S_HACEN_FALTA_40), (unsigned long)kbs_esc);
    snprintf(d, n, TXT(N_256_KB_POR_BLOQUES_DE_8_KB_LEE_A),
             (unsigned long)kbs_lee, (unsigned long)kbs_esc,
             repetidas ? TXT(UN_FALLO_PUNTUAL_DE_LA_TARJETA_A) : "");
#else
    (void)t_lee;
    (void)t_esc;
    snprintf(d, n, TXT(N_256_KB_POR_BLOQUES_DE_8_KB_EN),
             repetidas ? TXT(UN_FALLO_PUNTUAL_A_LA_2_BIEN) : "");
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
    if (!buf) return mal(d, n, TXT(SIN_MEMORIA));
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
        return mal(d, n, TXT(CON_UN_FALLO_A_MEDIAS_REPETIDAS),
                   ok ? TXT(EL_ARCHIVO_NO_QUEDA_EXACTO) : TXT(NO_SE_REPITE), (unsigned long)rep, (unsigned long)m,
                   (unsigned long)malos);
    if (!avisa) return mal(d, n, TXT(CON_DOS_FALLOS_SEGUIDOS_NO_AVISA));
    if (tam < (long)B) return mal(d, n, TXT(TRAS_DOS_FALLOS_SEGUIDOS_SE), tam);
    snprintf(d, n, TXT(FALLOS_SIMULADOS_UNO_A_MEDIAS_SE));
    return true;
}

// --- 9. Anillo entre tareas ------------------------------------------------------------------------------------------
static bool t_anillo(char *d, size_t n)
{
    uint8_t buf[64], dentro[100], fuera[100];
    Anillo a;
    if (anillo_preparar(&a, buf, 60)) return mal(d, n, TXT(ACEPTA_UNA_CAPACIDAD_QUE_NO_ES));
    if (!anillo_preparar(&a, buf, 64)) return mal(d, n, TXT(NO_SE_PREPARA));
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
        if (anillo_lleno(&a) > 64) return mal(d, n, TXT(MAS_LLENO_QUE_SU_CAPACIDAD));
        uint32_t s = anillo_sacar(&a, fuera, (uint32_t)(vuelta * 5 % 37) + 1);
        for (uint32_t i = 0; i < s; i++)
            if (fuera[i] != esp++) return mal(d, n, TXT(SALE_DESORDENADO_EN_LA_VUELTA), vuelta);
        total += s;
    }
    uint8_t lleno[100];
    memset(lleno, 1, sizeof(lleno));
    anillo_sacar(&a, fuera, 100);
    if (anillo_meter(&a, lleno, 100) != 64 || anillo_libre(&a) != 0 || anillo_meter(&a, lleno, 1) != 0)
        return mal(d, n, TXT(LLENO_ACEPTA_DE_MAS));
    if (anillo_sacar(&a, fuera, 100) != 64 || anillo_lleno(&a) != 0) return mal(d, n, TXT(VACIO_DA_DE_MAS));
    snprintf(d, n, TXT(BYTES_EN_ORDEN_CON_LA_VUELTA_DE), (unsigned)total);
    return true;
}

// --- 10. Nombres y lista en la base de datos -------------------------------------------------------------------------
static bool t_nombres(char *d, size_t n)
{
    char t[64];
    const bool en = idioma_actual() == IDIOMA_EN;   // el nombre por defecto sale en el idioma elegido
    grab_nombre(t, sizeof(t), 7, 12, 18, 5, 3);
    if (strcmp(t, en ? NO_T("Recording Dec 7 18:05") : NO_T("Grabación 7 dic 18:05"))) return mal(d, n, TXT(CON_HORA), t);
    grab_nombre(t, sizeof(t), 0, 0, 0, 0, 3);
    if (strcmp(t, en ? NO_T("Recording 3") : NO_T("Grabación 3"))) return mal(d, n, TXT(SIN_HORA), t);
    // Índice cifrado: nombre, fecha, duración y estado de ida y vuelta por el JSON de la base de datos.
    BaseDatos a, b;
    GrabacionBd g;
    g.id = a.nuevo_id();
    g.fecha = 1796000000;
    g.bytes = 12345;
    g.estado = GRAB_GRABANDO;
    g.nivel = 1234;
    strcpy(g.fid, "0123456789abcdef");
    if (!g.nombre.poner(NO_T("Reunión «ñ» € 20 °C"), BD_MAX_NOMBRE_GRAB)) return mal(d, n, TXT(SIN_MEMORIA));
    a.grabaciones.push_back(std::move(g));
    a.grab_vol = 3;
    a.grab_sens = 2;
    size_t m = 0;
    char *j = bd_a_json(a, &m);
    bool ok = j && bd_desde_json(b, j, m) == BD_OK && b.grabaciones.size() == 1 && b.grabaciones[0].bytes == 12345 &&
              b.grabaciones[0].estado == GRAB_GRABANDO && b.grabaciones[0].fecha == 1796000000 &&
              b.grabaciones[0].nivel == 1234 &&
              !strcmp(b.grabaciones[0].nombre.c(), NO_T("Reunión «ñ» € 20 °C")) && !strcmp(b.grabaciones[0].fid, "0123456789abcdef") &&
              b.grab_vol == 3 && b.grab_sens == 2;
    mem_liberar(j);
    if (!ok) return mal(d, n, TXT(EL_INDICE_DE_GRABACIONES_NO));
    // Las de antes de la v0.7.10 no llevan nivel: suenan tal cual.
    BaseDatos c;
    static const char VIEJA[] = "{\"v\":6,\"grab\":[{\"id\":5,\"b\":64000,\"f\":\"0123456789abcdef\",\"n\":\"x\"}]}";
    if (bd_desde_json(c, VIEJA, sizeof(VIEJA) - 1) != BD_OK || c.grabaciones.size() != 1 || c.grabaciones[0].nivel != 0)
        return mal(d, n, TXT(UNA_GRABACION_DE_ANTES_SIN_NIVEL));
    snprintf(d, n, TXT(GRABACION_7_DIC_18_05_O));
    return true;
}

static bool t_limpiar(char *d, size_t n)
{
    bool ok = ss_borrar_arbol(DIR_GRAB);
    ss_borrar_carpeta_vacia(DIR_PRUEBA_BOVEDA);
    if (!ok) return mal(d, n, TXT(NO_SE_PUDO_BORRAR_2), DIR_GRAB);
    snprintf(d, n, TXT(CARPETA_DE_PRUEBA_BORRADA));
    return true;
}

void autoprueba_grab_limpiar()
{
    ss_borrar_arbol(DIR_GRAB);
    ss_borrar_carpeta_vacia(DIR_PRUEBA_BOVEDA);
}

const Prueba PRUEBAS_GRAB[] = {
    {TX_CIFRADO_POR_BLOQUES_DE_IDA_Y, PR_CRITICA | PR_LENTA, t_ida_vuelta},
    {TX_NADA_DE_AUDIO_EN_CLARO_EN_LA, PR_LENTA, t_sin_claro},
    {TX_BLOQUES_ALTERADOS_MOVIDOS, PR_LENTA, t_manipular},
    {TX_CORTE_DE_LUZ_GRABANDO_SE_GUARDA, PR_LENTA, t_recuperar},
    {TX_CON_CLAVE_PUBLICA_IDA_Y_VUELTA, PR_CRITICA | PR_LENTA, en_modo2<t_ida_vuelta>},
    {TX_CON_CLAVE_PUBLICA_NADA_EN_CLARO, PR_LENTA, en_modo2<t_sin_claro>},
    {TX_CON_CLAVE_PUBLICA_MANIPULACIONES, PR_LENTA, en_modo2<t_manipular>},
    {TX_CON_CLAVE_PUBLICA_CORTE_DE_LUZ, PR_LENTA, en_modo2<t_recuperar>},
    {TX_CON_CLAVE_PUBLICA_QUIEN_LA_ABRE, PR_LENTA, en_modo2<t_publica>},
    {TX_MEMO_TITULO, PR_LENTA, en_modo2<t_memo>},
    {TX_GRABACIONES_RAPIDAS_NOMBRE_LIMITE, PR_LENTA, en_modo2<t_rapidas>},
    {TX_BORRADO_SEGURO_CEROS_DE_UNA, PR_LENTA, t_borrado},
    {TX_CABECERA_WAV_PARA_LA_WEB, 0, t_wav},
    {TX_EL_WAV_DE_LA_WEB_DESCIFRADO_POR, PR_LENTA, t_wav_trozos},
    {TX_LIMITE_DE_2_HORAS_Y_ESPACIO_DE, 0, t_limites},
    {TX_MEZCLA_DEL_MICROFONO_Y_VOLUMEN, 0, t_mezcla},
    {TX_FILTRO_DE_GRAVES_DE_80_HZ_QUITA, 0, t_filtro},
    {TX_FILTRO_DE_MUESCA_QUITA_UN_TONO, 0, t_muesca},
    {TX_ZUMBIDO_HALLA_UN_TONO_FIJO_EN_EL, PR_LENTA, t_zumbido},
    {TX_NIVEL_DE_LA_VOZ_SUBIR_AL, 0, t_nivel},
    {TX_COPIA_PARA_ESCUCHAR_PRIMERO_LO, 0, t_copia},
    {TX_COPIA_PARA_ESCUCHAR_DESCIFRAR_EN, PR_LENTA, t_copia_llenado},
    {TX_LA_MICROSD_POR_TROZOS_EXACTA_Y, PR_LENTA, t_trozos_sd},
    {TX_LA_MICROSD_FALLA_UNA_VEZ_SE, PR_LENTA, t_reintento},
    {TX_ANILLO_ENTRE_TAREAS_MICROFONO, 0, t_anillo},
    {TX_NOMBRES_E_INDICE_CIFRADO_DE_LAS, 0, t_nombres},
    {TX_BORRAR_LA_CARPETA_DE_PRUEBA, PR_SIEMPRE, t_limpiar},
};
const size_t N_PRUEBAS_GRAB = sizeof(PRUEBAS_GRAB) / sizeof(PRUEBAS_GRAB[0]);
