// boveda.cpp — Cabecera de claves y contenedor cifrado (ver boveda.h y docs/FORMATO.md).
// Sin Arduino: se prueba también en la Raspberry Pi (pruebas/prueba_cripto.sh).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "boveda.h"
#include "memoria.h"
#include "storage_seguro.h"
#include "textos.h"
#include "version.h"

static const uint8_t CAB_MAGIA[4] = {'B', 'V', 'D', 'K'};
static const uint8_t CONT_MAGIA[4] = {'B', 'V', 'D', 'A'};
static const char ETIQ_COACCION[] = "coaccion";
static const char INFO_CABECERA[] = NO_T("BVDK v1 cabecera");
static const char INFO_CONTENEDOR[] = NO_T("BVDA v1");
static const char INFO_X25519[] = NO_T("BVDK v2 x25519");

static void poner32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static uint32_t leer32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

// Posiciones dentro de la cabecera de claves (904 bytes la versión 1; 996 la 2).
enum : size_t {
    O_MAGIA = 0, O_VERSION = 4, O_KDF = 5, O_OPCIONES = 6, O_NPREG = 7, O_ITER = 8, O_GEN = 12,
    O_SAL_M = 16, O_NONCE_M = 48, O_DEK_M = 60, O_TAG_M = 92,
    O_SAL_R = 108, O_NONCE_R = 140, O_DEK_R = 172, O_TAG_R = 204,
    O_COACCION = 220, O_MAC = 252, O_PREG = 264, PREG_TAM = CAB_TXT_PREGUNTA + SAL_TAM + HASH_TAM,
    O_FIN_V1 = O_PREG + CAB_MAX_PREGUNTAS * PREG_TAM,   // 840: v1, aquí empiezan el HMAC y la suma
    // Versión 2 (V8): el par X25519 va entre las preguntas y el HMAC.
    O_XPUB = O_FIN_V1, O_XNONCE = O_XPUB + X25519_TAM, O_XPRIV = O_XNONCE + NONCE_TAM, O_XTAG = O_XPRIV + X25519_TAM,
    O_FIN_V2 = O_XTAG + TAG_TAM,                          // 932
};
static_assert(O_FIN_V1 == 840 && O_FIN_V1 + 2 * HASH_TAM == CAB_TAM, "formato de la cabecera v1");
static_assert(O_FIN_V2 == 932 && O_FIN_V2 + 2 * HASH_TAM == CAB_TAM_V2, "formato de la cabecera v2");
// Dónde va el HMAC (y detrás la suma) según la versión.
static size_t o_hmac(uint8_t version) { return version >= CAB_VERSION_X25519 ? O_FIN_V2 : O_FIN_V1; }

size_t cab_tam(const CabeceraClaves &c) { return o_hmac(c.version) + 2 * HASH_TAM; }

// AAD de una ranura: magia, versión de las ranuras (siempre 1: pasar la cabecera a la versión 2 no obliga a
// volver a envolver la DEK, para lo que haría falta la contraseña y el código de recuperación), KDF, N,
// ranura ('M'/'R') y su sal. (La cabecera entera va además en el HMAC.)
static size_t aad_ranura(const CabeceraClaves &c, char ranura, const uint8_t sal[SAL_TAM], uint8_t out[48])
{
    memcpy(out, CAB_MAGIA, 4);
    out[4] = 1;
    out[5] = c.kdf;
    poner32(out + 6, c.iteraciones);
    out[10] = (uint8_t)ranura;
    memcpy(out + 11, sal, SAL_TAM);
    return 11 + SAL_TAM;
}

static bool envolver(const CabeceraClaves &c, char ranura, const uint8_t sal[SAL_TAM],
                     const uint8_t k[CLAVE_TAM], const uint8_t dek[CLAVE_TAM],
                     uint8_t nonce[NONCE_TAM], uint8_t envuelta[CLAVE_TAM], uint8_t tag[TAG_TAM])
{
    uint8_t aad[48];
    size_t na = aad_ranura(c, ranura, sal, aad);
    return trng_llenar(nonce, NONCE_TAM) && gcm_cifrar(k, nonce, aad, na, dek, CLAVE_TAM, envuelta, tag);
}

static bool desenvolver(const CabeceraClaves &c, char ranura, const uint8_t sal[SAL_TAM],
                        const uint8_t k[CLAVE_TAM], const uint8_t nonce[NONCE_TAM],
                        const uint8_t envuelta[CLAVE_TAM], const uint8_t tag[TAG_TAM], uint8_t dek[CLAVE_TAM])
{
    uint8_t aad[48];
    size_t na = aad_ranura(c, ranura, sal, aad);
    return gcm_descifrar(k, nonce, aad, na, envuelta, CLAVE_TAM, tag, dek);
}

bool cab_nueva(CabeceraClaves *c, uint32_t iteraciones)
{
    memset(c, 0, sizeof(*c));
    c->version = CAB_VERSION;
    c->kdf = CAB_KDF_PBKDF2;
    c->iteraciones = iteraciones;
    return iteraciones >= CAB_MIN_ITER && iteraciones <= PBKDF2_MAX_ITER &&
           trng_llenar(c->sal_m, SAL_TAM) && trng_llenar(c->sal_r, SAL_TAM) &&
           trng_llenar(c->verif_coaccion, HASH_TAM);
}

bool cab_derivar(const CabeceraClaves &c, const uint8_t sal[SAL_TAM], const void *secreto, size_t n,
                 uint8_t k[CLAVE_TAM])
{
    return c.kdf == CAB_KDF_PBKDF2 && pbkdf2_sha256(secreto, n, sal, SAL_TAM, c.iteraciones, k, CLAVE_TAM);
}

bool cab_envolver_maestra(CabeceraClaves *c, const uint8_t k_m[CLAVE_TAM], const uint8_t dek[CLAVE_TAM])
{
    return envolver(*c, 'M', c->sal_m, k_m, dek, c->nonce_m, c->dek_m, c->tag_m);
}

bool cab_envolver_recuperacion(CabeceraClaves *c, const uint8_t k_r[CLAVE_TAM], const uint8_t dek[CLAVE_TAM])
{
    return envolver(*c, 'R', c->sal_r, k_r, dek, c->nonce_r, c->dek_r, c->tag_r);
}

ResultadoClave cab_abrir(const CabeceraClaves &c, const uint8_t k[CLAVE_TAM], uint8_t dek[CLAVE_TAM])
{
    bool abre = desenvolver(c, 'M', c.sal_m, k, c.nonce_m, c.dek_m, c.tag_m, dek);
    uint8_t v[HASH_TAM];
    bool coaccion = hmac_sha256(k, CLAVE_TAM, ETIQ_COACCION, sizeof(ETIQ_COACCION) - 1, v) &&
                    cripto_iguales(v, c.verif_coaccion, HASH_TAM);
    cripto_borrar(v, sizeof(v));
    if (abre) return CLAVE_OK;
    cripto_borrar(dek, CLAVE_TAM);
    return coaccion ? CLAVE_COACCION : CLAVE_MAL;
}

bool cab_abrir_recuperacion(const CabeceraClaves &c, const uint8_t k_r[CLAVE_TAM], uint8_t dek[CLAVE_TAM])
{
    return desenvolver(c, 'R', c.sal_r, k_r, c.nonce_r, c.dek_r, c.tag_r, dek);
}

bool cab_nueva_sal_maestra(CabeceraClaves *c)
{
    return trng_llenar(c->sal_m, SAL_TAM) && cab_quitar_coaccion(c);
}

bool cab_nueva_sal_recuperacion(CabeceraClaves *c)
{
    return trng_llenar(c->sal_r, SAL_TAM);
}

bool cab_poner_coaccion(CabeceraClaves *c, const uint8_t k_coaccion[CLAVE_TAM])
{
    return hmac_sha256(k_coaccion, CLAVE_TAM, ETIQ_COACCION, sizeof(ETIQ_COACCION) - 1, c->verif_coaccion);
}

bool cab_quitar_coaccion(CabeceraClaves *c)
{
    return trng_llenar(c->verif_coaccion, HASH_TAM);   // relleno: no delata si había código
}

bool cab_preparar_pregunta(CabeceraClaves *c, uint8_t i, const char *texto)
{
    if (i >= CAB_MAX_PREGUNTAS || !texto || strlen(texto) >= CAB_TXT_PREGUNTA) return false;
    PreguntaSeg &p = c->pregunta[i];
    memset(p.texto, 0, sizeof(p.texto));
    strcpy(p.texto, texto);
    memset(p.hash, 0, sizeof(p.hash));
    if (i >= c->num_preguntas) c->num_preguntas = i + 1;
    return trng_llenar(p.sal, SAL_TAM);
}

void cab_fijar_respuesta(CabeceraClaves *c, uint8_t i, const uint8_t hash[HASH_TAM])
{
    if (i < CAB_MAX_PREGUNTAS) memcpy(c->pregunta[i].hash, hash, HASH_TAM);
}

bool cab_comprobar_respuesta(const CabeceraClaves &c, uint8_t i, const uint8_t hash[HASH_TAM])
{
    return i < c.num_preguntas && cripto_iguales(c.pregunta[i].hash, hash, HASH_TAM);
}

void cab_poner_mac(CabeceraClaves *c, const uint8_t mac[6]) { memcpy(c->mac, mac, 6); }

// --- Par X25519 (versión 2) ---
// Clave que envuelve la privada = HKDF(DEK, "BVDK v2 x25519"); AAD = magia ‖ 'X' ‖ la pública.
static bool clave_x25519(const uint8_t dek[CLAVE_TAM], uint8_t k[CLAVE_TAM])
{
    return hkdf_sha256(nullptr, 0, dek, CLAVE_TAM, INFO_X25519, sizeof(INFO_X25519) - 1, k, CLAVE_TAM);
}

static void aad_x25519(const uint8_t pub[X25519_TAM], uint8_t out[5 + X25519_TAM])
{
    memcpy(out, CAB_MAGIA, 4);
    out[4] = 'X';
    memcpy(out + 5, pub, X25519_TAM);
}

bool cab_poner_x25519(CabeceraClaves *c, const uint8_t dek[CLAVE_TAM])
{
    uint8_t priv[X25519_TAM], pub[X25519_TAM], k[CLAVE_TAM], nonce[NONCE_TAM], env[X25519_TAM], tag[TAG_TAM];
    uint8_t aad[5 + X25519_TAM];
    bool ok = trng_llenar(priv, sizeof(priv)) && x25519_publica(priv, pub) && clave_x25519(dek, k) &&
              trng_llenar(nonce, sizeof(nonce));
    if (ok) {
        aad_x25519(pub, aad);
        ok = gcm_cifrar(k, nonce, aad, sizeof(aad), priv, X25519_TAM, env, tag);
    }
    if (ok) {
        memcpy(c->x_pub, pub, X25519_TAM);
        memcpy(c->x_nonce, nonce, NONCE_TAM);
        memcpy(c->x_priv, env, X25519_TAM);
        memcpy(c->x_tag, tag, TAG_TAM);
        c->version = CAB_VERSION_X25519;
    }
    cripto_borrar(priv, sizeof(priv));
    cripto_borrar(k, sizeof(k));
    return ok;
}

bool cab_x25519_privada(const CabeceraClaves &c, const uint8_t dek[CLAVE_TAM], uint8_t priv[X25519_TAM], bool comprobar)
{
    uint8_t k[CLAVE_TAM], pub[X25519_TAM], aad[5 + X25519_TAM];
    bool ok = cab_tiene_x25519(c) && clave_x25519(dek, k);
    if (ok) {
        aad_x25519(c.x_pub, aad);
        ok = gcm_descifrar(k, c.x_nonce, aad, sizeof(aad), c.x_priv, X25519_TAM, c.x_tag, priv) &&
             (!comprobar || (x25519_publica(priv, pub) && cripto_iguales(pub, c.x_pub, X25519_TAM)));
    }
    cripto_borrar(k, sizeof(k));
    if (!ok) cripto_borrar(priv, X25519_TAM);
    return ok;
}

// Bytes 0..o_hmac sin el HMAC ni la suma.
static void serializar_cuerpo(const CabeceraClaves &c, uint8_t b[CAB_TAM_MAX])
{
    memset(b, 0, CAB_TAM_MAX);
    memcpy(b + O_MAGIA, CAB_MAGIA, 4);
    b[O_VERSION] = c.version;
    b[O_KDF] = c.kdf;
    b[O_OPCIONES] = c.opciones;
    b[O_NPREG] = c.num_preguntas;
    poner32(b + O_ITER, c.iteraciones);
    poner32(b + O_GEN, c.generacion);
    memcpy(b + O_SAL_M, c.sal_m, SAL_TAM);
    memcpy(b + O_NONCE_M, c.nonce_m, NONCE_TAM);
    memcpy(b + O_DEK_M, c.dek_m, CLAVE_TAM);
    memcpy(b + O_TAG_M, c.tag_m, TAG_TAM);
    memcpy(b + O_SAL_R, c.sal_r, SAL_TAM);
    memcpy(b + O_NONCE_R, c.nonce_r, NONCE_TAM);
    memcpy(b + O_DEK_R, c.dek_r, CLAVE_TAM);
    memcpy(b + O_TAG_R, c.tag_r, TAG_TAM);
    memcpy(b + O_COACCION, c.verif_coaccion, HASH_TAM);
    memcpy(b + O_MAC, c.mac, 6);
    for (int i = 0; i < CAB_MAX_PREGUNTAS; i++) {
        uint8_t *p = b + O_PREG + i * PREG_TAM;
        memcpy(p, c.pregunta[i].texto, CAB_TXT_PREGUNTA);
        p[CAB_TXT_PREGUNTA - 1] = 0;
        memcpy(p + CAB_TXT_PREGUNTA, c.pregunta[i].sal, SAL_TAM);
        memcpy(p + CAB_TXT_PREGUNTA + SAL_TAM, c.pregunta[i].hash, HASH_TAM);
    }
    if (cab_tiene_x25519(c)) {
        memcpy(b + O_XPUB, c.x_pub, X25519_TAM);
        memcpy(b + O_XNONCE, c.x_nonce, NONCE_TAM);
        memcpy(b + O_XPRIV, c.x_priv, X25519_TAM);
        memcpy(b + O_XTAG, c.x_tag, TAG_TAM);
    }
}

static bool hmac_cabecera(const uint8_t cuerpo[CAB_TAM_MAX], const uint8_t dek[CLAVE_TAM], uint8_t out[HASH_TAM])
{
    uint8_t k[CLAVE_TAM];
    bool ok = hkdf_sha256(nullptr, 0, dek, CLAVE_TAM, INFO_CABECERA, sizeof(INFO_CABECERA) - 1, k, sizeof(k)) &&
              hmac_sha256(k, sizeof(k), cuerpo, o_hmac(cuerpo[O_VERSION]), out);
    cripto_borrar(k, sizeof(k));
    return ok;
}

bool cab_serializar(CabeceraClaves *c, const uint8_t dek[CLAVE_TAM], uint8_t out[CAB_TAM_MAX])
{
    serializar_cuerpo(*c, out);
    if (!hmac_cabecera(out, dek, c->hmac)) return false;
    size_t oh = o_hmac(c->version);
    memcpy(out + oh, c->hmac, HASH_TAM);
    return sha256(out, oh + HASH_TAM, out + oh + HASH_TAM);
}

bool cab_desde_bytes(const uint8_t *b, size_t n, CabeceraClaves *c)
{
    uint8_t suma[HASH_TAM];
    if (!b || n < CAB_TAM || memcmp(b + O_MAGIA, CAB_MAGIA, 4) != 0) return false;
    uint8_t v = b[O_VERSION];
    if ((v != CAB_VERSION && v != CAB_VERSION_X25519) || n != o_hmac(v) + 2 * HASH_TAM) return false;
    size_t oh = o_hmac(v), os = oh + HASH_TAM;
    if (!sha256(b, os, suma) || !cripto_iguales(suma, b + os, HASH_TAM)) return false;
    uint32_t it = leer32(b + O_ITER);
    if (b[O_KDF] != CAB_KDF_PBKDF2 || b[O_NPREG] > CAB_MAX_PREGUNTAS || it < CAB_MIN_ITER || it > PBKDF2_MAX_ITER)
        return false;
    memset(c, 0, sizeof(*c));
    c->version = b[O_VERSION];
    c->kdf = b[O_KDF];
    c->opciones = b[O_OPCIONES];
    c->num_preguntas = b[O_NPREG];
    c->iteraciones = it;
    c->generacion = leer32(b + O_GEN);
    memcpy(c->sal_m, b + O_SAL_M, SAL_TAM);
    memcpy(c->nonce_m, b + O_NONCE_M, NONCE_TAM);
    memcpy(c->dek_m, b + O_DEK_M, CLAVE_TAM);
    memcpy(c->tag_m, b + O_TAG_M, TAG_TAM);
    memcpy(c->sal_r, b + O_SAL_R, SAL_TAM);
    memcpy(c->nonce_r, b + O_NONCE_R, NONCE_TAM);
    memcpy(c->dek_r, b + O_DEK_R, CLAVE_TAM);
    memcpy(c->tag_r, b + O_TAG_R, TAG_TAM);
    memcpy(c->verif_coaccion, b + O_COACCION, HASH_TAM);
    memcpy(c->mac, b + O_MAC, 6);
    for (int i = 0; i < CAB_MAX_PREGUNTAS; i++) {
        const uint8_t *p = b + O_PREG + i * PREG_TAM;
        memcpy(c->pregunta[i].texto, p, CAB_TXT_PREGUNTA);
        c->pregunta[i].texto[CAB_TXT_PREGUNTA - 1] = 0;   // siempre terminado
        memcpy(c->pregunta[i].sal, p + CAB_TXT_PREGUNTA, SAL_TAM);
        memcpy(c->pregunta[i].hash, p + CAB_TXT_PREGUNTA + SAL_TAM, HASH_TAM);
    }
    if (v >= CAB_VERSION_X25519) {
        memcpy(c->x_pub, b + O_XPUB, X25519_TAM);
        memcpy(c->x_nonce, b + O_XNONCE, NONCE_TAM);
        memcpy(c->x_priv, b + O_XPRIV, X25519_TAM);
        memcpy(c->x_tag, b + O_XTAG, TAG_TAM);
    }
    memcpy(c->hmac, b + oh, HASH_TAM);
    return true;
}

bool cab_comprobar_hmac(const CabeceraClaves &c, const uint8_t dek[CLAVE_TAM])
{
    uint8_t cuerpo[CAB_TAM_MAX], h[HASH_TAM];
    serializar_cuerpo(c, cuerpo);
    bool ok = hmac_cabecera(cuerpo, dek, h) && cripto_iguales(h, c.hmac, HASH_TAM);
    cripto_borrar(h, sizeof(h));
    return ok;
}

// --- Cabecera en la tarjeta ----------------------------------------------------------
static bool ruta_en(const char *dir, const char *nombre, char *out, size_t n)
{
    int k = snprintf(out, n, "%s/%s", dir, nombre);
    return k > 0 && (size_t)k < n && ss_ruta_valida(out);
}

static bool verificar_cabecera(const uint8_t *d, size_t n, void *)
{
    CabeceraClaves c;
    return cab_desde_bytes(d, n, &c);
}

bool cab_guardar(const char *dir, CabeceraClaves *c, const uint8_t dek[CLAVE_TAM])
{
    char p[SS_RUTA_MAX], s[SS_RUTA_MAX];
    uint8_t b[CAB_TAM_MAX];
    if (!ruta_en(dir, ARCHIVO_CLAVES, p, sizeof(p)) || !ruta_en(dir, ARCHIVO_CLAVES_COPIA, s, sizeof(s)))
        return false;
    c->generacion++;
    size_t n = cab_tam(*c);
    bool ok = cab_serializar(c, dek, b) &&
              ss_escribir_atomico(p, b, n, verificar_cabecera, nullptr, 0) &&
              ss_escribir_atomico(s, b, n, verificar_cabecera, nullptr, 0);
    cripto_borrar(b, sizeof(b));
    return ok;
}

bool cab_cargar(const char *dir, CabeceraClaves *c, uint8_t *origen)
{
    char p[SS_RUTA_MAX], s[SS_RUTA_MAX];
    if (!ruta_en(dir, ARCHIVO_CLAVES, p, sizeof(p)) || !ruta_en(dir, ARCHIVO_CLAVES_COPIA, s, sizeof(s)))
        return false;
    size_t np = 0, ns = 0;
    uint8_t *bp = ss_leer_verificado(p, &np, CAB_TAM_MAX, verificar_cabecera, nullptr, 0, nullptr);
    uint8_t *bs = ss_leer_verificado(s, &ns, CAB_TAM_MAX, verificar_cabecera, nullptr, 0, nullptr);
    bool ok = false;
    if (bp) {
        // La principal manda (se escribe primero). Si la copia falta o es distinta
        // (corte entre las dos escrituras), se rehace a partir de la principal.
        ok = cab_desde_bytes(bp, np, c);
        if (ok && (!bs || ns != np || memcmp(bs, bp, np) != 0))
            ss_escribir_atomico(s, bp, np, verificar_cabecera, nullptr, 0);
        if (origen) *origen = 0;
    } else if (bs) {
        ok = cab_desde_bytes(bs, ns, c);
        if (ok) ss_escribir_atomico(p, bs, ns, verificar_cabecera, nullptr, 0);
        if (origen) *origen = 1;
    }
    free(bp);
    free(bs);
    return ok;
}

// --- La versión del formato (V8) ----------------------------------------------------------------------------------
uint8_t cab_version_en_tarjeta(const char *dir)
{
    uint8_t v = 0;
    const char *nombres[2] = {ARCHIVO_CLAVES, ARCHIVO_CLAVES_COPIA};
    for (int i = 0; i < 2; i++) {
        char r[SS_RUTA_MAX];
        uint8_t b[5];
        SsArchivo *a = ruta_en(dir, nombres[i], r, sizeof(r)) ? ss_abrir(r, SS_LEER) : nullptr;
        if (a && ss_leer_en(a, 0, b, sizeof(b)) == sizeof(b) && memcmp(b, CAB_MAGIA, 4) == 0 && b[4] > v) v = b[4];
        ss_cerrar(a);
    }
    return v;
}

// formato.txt: «BOVEDA-FORMATO», «cabecera N», «datos N» y la versión del firmware que lo escribió (solo informa).
static const char FORMATO_MAGIA[] = NO_T("BOVEDA-FORMATO");

size_t formato_texto(uint8_t cab, uint8_t datos, char *out, size_t n)
{
    int k = snprintf(out, n, NO_T("%s\ncabecera %u\ndatos %u\nfirmware %s\n"), FORMATO_MAGIA, (unsigned)cab,
                     (unsigned)datos, BOVEDA_VERSION);
    return (k > 0 && (size_t)k < n) ? (size_t)k : 0;
}

bool formato_entender(const char *txt, size_t n, uint8_t *cab, uint8_t *datos)
{
    char b[FORMATO_TAM_MAX + 1];
    if (!txt || n == 0 || n > FORMATO_TAM_MAX) return false;
    memcpy(b, txt, n);
    b[n] = 0;
    if (strncmp(b, FORMATO_MAGIA, sizeof(FORMATO_MAGIA) - 1) != 0) return false;
    int c = -1, d = -1;
    for (char *l = strchr(b, '\n'); l; l = strchr(l + 1, '\n')) {
        unsigned v = 0;
        if (sscanf(l + 1, NO_T("cabecera %u"), &v) == 1 && v <= 255) c = (int)v;
        else if (sscanf(l + 1, NO_T("datos %u"), &v) == 1 && v <= 255) d = (int)v;
    }
    if (c < 0 || d < 0) return false;
    *cab = (uint8_t)c;
    *datos = (uint8_t)d;
    return true;
}

bool formato_leer(const char *dir, uint8_t *cab, uint8_t *datos)
{
    char r[SS_RUTA_MAX];
    if (!ruta_en(dir, ARCHIVO_FORMATO, r, sizeof(r)) || !ss_existe(r)) return false;
    size_t n = 0;
    uint8_t *t = ss_leer(r, &n, FORMATO_TAM_MAX);
    bool ok = t && formato_entender((const char *)t, n, cab, datos);
    free(t);
    return ok;
}

bool formato_guardar(const char *dir, uint8_t cab, uint8_t datos)
{
    char r[SS_RUTA_MAX], t[FORMATO_TAM_MAX];
    size_t n = formato_texto(cab, datos, t, sizeof(t));
    if (!n || !ruta_en(dir, ARCHIVO_FORMATO, r, sizeof(r))) return false;
    size_t m = 0;
    uint8_t *ya = ss_existe(r) ? ss_leer(r, &m, FORMATO_TAM_MAX) : nullptr;
    bool igual = ya && m == n && memcmp(ya, t, n) == 0;
    free(ya);
    return igual || ss_escribir_atomico(r, t, n, nullptr, nullptr, 0);
}

bool cab_destruir(const char *dir)
{
    const char *nombres[2] = {ARCHIVO_CLAVES, ARCHIVO_CLAVES_COPIA};
    bool ok = true;
    for (int i = 0; i < 2; i++) {
        char r[SS_RUTA_MAX], t[SS_RUTA_MAX];
        if (!ruta_en(dir, nombres[i], r, sizeof(r)) || !ss_ruta_tmp(r, t, sizeof(t))) {
            ok = false;
            continue;
        }
        const char *rutas[2] = {r, t};
        for (int k = 0; k < 2; k++) {
            if (!ss_existe(rutas[k])) continue;
            ok = ss_sobrescribir_aleatorio(rutas[k]) && ok;
            ok = ss_borrar(rutas[k]) && ok;
        }
    }
    return ok;
}

// --- Contenedor ------------------------------------------------------------------------
// 0 magia "BVDA" · 4 versión · 5 tipo · 6 modo (0 = bloque único) · 7 reservado
// 8 sal (32) · 40 nonce (12) · 52 longitud (4) · 56 datos cifrados · etiqueta (16)
static bool subclave(const uint8_t dek[CLAVE_TAM], const uint8_t sal[SAL_TAM], uint8_t k[CLAVE_TAM])
{
    return hkdf_sha256(sal, SAL_TAM, dek, CLAVE_TAM, INFO_CONTENEDOR, sizeof(INFO_CONTENEDOR) - 1, k, CLAVE_TAM);
}

size_t cont_tam(size_t n_claro) { return CONT_CAB + n_claro + TAG_TAM; }

bool cont_cifrar(const uint8_t dek[CLAVE_TAM], uint8_t tipo, const void *claro, size_t n, uint8_t *out)
{
    if (n > CONT_MAX) return false;
    memcpy(out, CONT_MAGIA, 4);
    out[4] = 1;
    out[5] = tipo;
    out[6] = 0;
    out[7] = 0;
    poner32(out + 52, (uint32_t)n);
    if (!trng_llenar(out + 8, SAL_TAM + NONCE_TAM)) return false;   // sal y nonce nuevos
    uint8_t k[CLAVE_TAM];
    bool ok = subclave(dek, out + 8, k) &&
              gcm_cifrar(k, out + 40, out, CONT_CAB, claro, n, out + CONT_CAB, out + CONT_CAB + n);
    cripto_borrar(k, sizeof(k));
    return ok;
}

bool cont_info(const uint8_t *in, size_t n, uint8_t *tipo, size_t *n_claro)
{
    if (!in || n < CONT_CAB + TAG_TAM || memcmp(in, CONT_MAGIA, 4) != 0 || in[4] != 1 || in[6] != 0)
        return false;
    uint32_t l = leer32(in + 52);
    if (l > CONT_MAX || (size_t)l + CONT_CAB + TAG_TAM != n) return false;
    if (tipo) *tipo = in[5];
    if (n_claro) *n_claro = l;
    return true;
}

bool cont_descifrar(const uint8_t dek[CLAVE_TAM], const uint8_t *in, size_t n, uint8_t *tipo,
                    uint8_t *claro, size_t *n_claro)
{
    size_t l = 0;
    uint8_t t = 0;
    if (!cont_info(in, n, &t, &l)) return false;
    uint8_t k[CLAVE_TAM];
    bool ok = subclave(dek, in + 8, k) &&
              gcm_descifrar(k, in + 40, in, CONT_CAB, in + CONT_CAB, l, in + CONT_CAB + l, claro);
    cripto_borrar(k, sizeof(k));
    if (!ok) return false;
    if (tipo) *tipo = t;
    if (n_claro) *n_claro = l;
    return true;
}

namespace {
struct CtxDatos {
    const uint8_t *dek;
    bool quedarse;      // guardar lo descifrado (al cargar)
    uint8_t *claro;
    size_t n;
    uint8_t tipo;
};
}

static void soltar_claro(CtxDatos *c)
{
    if (c->claro) {
        cripto_borrar(c->claro, c->n);
        free(c->claro);
    }
    c->claro = nullptr;
    c->n = 0;
}

// Comprueba que un contenedor descifra con la DEK (y, al cargar, se queda con los datos).
static bool verificar_datos(const uint8_t *d, size_t n, void *p)
{
    CtxDatos *c = (CtxDatos *)p;
    size_t l = 0;
    uint8_t tipo = 0;
    if (!cont_info(d, n, &tipo, &l)) return false;
    uint8_t *claro = (uint8_t *)mem_datos(l);   // PSRAM; se borra antes de free
    if (!claro) return false;
    bool ok = cont_descifrar(c->dek, d, n, &tipo, claro, &l);
    if (ok && c->quedarse) {
        soltar_claro(c);
        c->claro = claro;
        c->n = l;
        c->tipo = tipo;
    } else {
        cripto_borrar(claro, l);
        free(claro);
    }
    return ok;
}

bool datos_guardar(const char *ruta, const uint8_t dek[CLAVE_TAM], uint8_t tipo, const void *claro, size_t n)
{
    return datos_guardar_copias(ruta, dek, tipo, claro, n, SS_MAX_COPIAS);
}

bool datos_guardar_copias(const char *ruta, const uint8_t dek[CLAVE_TAM], uint8_t tipo, const void *claro, size_t n,
                          uint8_t copias)
{
    if (n > CONT_MAX || copias > SS_MAX_COPIAS) return false;
    size_t tam = cont_tam(n);
    uint8_t *buf = (uint8_t *)mem_datos(tam);
    if (!buf) return false;
    CtxDatos ctx = {dek, false, nullptr, 0, 0};
    bool ok = cont_cifrar(dek, tipo, claro, n, buf) &&
              ss_escribir_atomico(ruta, buf, tam, verificar_datos, &ctx, copias);
    free(buf);
    return ok;
}

uint8_t *datos_cargar(const char *ruta, const uint8_t dek[CLAVE_TAM], size_t *n, uint8_t *tipo, uint8_t *origen)
{
    CtxDatos ctx = {dek, true, nullptr, 0, 0};
    size_t m = 0;
    uint8_t *cifrado = ss_leer_verificado(ruta, &m, cont_tam(CONT_MAX), verificar_datos, &ctx, SS_MAX_COPIAS, origen);
    if (!cifrado) {
        soltar_claro(&ctx);
        return nullptr;
    }
    free(cifrado);
    *n = ctx.n;
    if (tipo) *tipo = ctx.tipo;
    return ctx.claro;
}
