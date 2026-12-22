// crypto.cpp — Envoltorios de mbedTLS para la Bóveda (ver crypto.h).
// Sin Arduino: se compila igual en el T-Deck y en la Raspberry Pi.
#include <string.h>
#include "mbedtls/ecp.h"
#include "mbedtls/gcm.h"
#include "mbedtls/md.h"
#include "mbedtls/pkcs5.h"
#include "mbedtls/platform_util.h"
#if defined(MBEDTLS_HKDF_C)
#include "mbedtls/hkdf.h"
#endif
#include "crypto.h"
#include "errores.h"
#include "memoria.h"
#include "textos.h"

// Desde la v0.4.3 cada fallo apunta el código exacto de mbedTLS (errores.h) para el registro
// de diagnóstico. En el ESP32-S3 el AES y el SHA van por DMA y mbedTLS reserva sus contextos
// en la RAM interna: sin RAM interna libre, todo esto falla (incidencia de la v0.4.2).
// El GCM que se enlaza es gcm.c de mbedTLS, que comprueba cada resultado del AES: sin memoria
// devuelve un error, nunca un resultado malo dado por bueno.
static int apuntar_si_falla(IdTexto donde, int r)
{
    if (r != 0) err_apuntar(ERR_MBEDTLS, donde, r);
    return r;
}

void cripto_borrar(void *p, size_t n)
{
    if (p && n) mbedtls_platform_zeroize(p, n);
}

bool cripto_iguales(const void *a, const void *b, size_t n)
{
    const volatile uint8_t *x = (const volatile uint8_t *)a;
    const volatile uint8_t *y = (const volatile uint8_t *)b;
    uint8_t dif = 0;
    for (size_t i = 0; i < n; i++) dif |= x[i] ^ y[i];
    return dif == 0;
}

static const mbedtls_md_info_t *md_sha256()
{
    return mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
}

bool sha256(const void *datos, size_t n, uint8_t out[HASH_TAM])
{
    const mbedtls_md_info_t *info = md_sha256();
    return info && apuntar_si_falla(TX_SHA256_MBEDTLS_MD, mbedtls_md(info, (const unsigned char *)datos, n, out)) == 0;
}

struct Sha256Partes {
    mbedtls_md_context_t c;
    bool ok;
};

Sha256Partes *sha256_partes_nuevo()
{
    Sha256Partes *s = (Sha256Partes *)mem_reservar(sizeof(Sha256Partes));
    if (!s) return nullptr;
    mbedtls_md_init(&s->c);
    const mbedtls_md_info_t *info = md_sha256();
    s->ok = info && mbedtls_md_setup(&s->c, info, 0) == 0 && mbedtls_md_starts(&s->c) == 0;
    return s;
}

bool sha256_partes_sumar(Sha256Partes *s, const void *datos, size_t n)
{
    if (!s || !s->ok) return false;
    if (n && mbedtls_md_update(&s->c, (const unsigned char *)datos, n) != 0) s->ok = false;
    return s->ok;
}

bool sha256_partes_acabar(Sha256Partes *s, uint8_t out[HASH_TAM])
{
    if (!s) return false;
    bool ok = s->ok && (!out || mbedtls_md_finish(&s->c, out) == 0);
    mbedtls_md_free(&s->c);
    mem_liberar(s);
    return ok;
}

bool hmac_sha256(const void *clave, size_t nclave, const void *datos, size_t n, uint8_t out[HASH_TAM])
{
    const mbedtls_md_info_t *info = md_sha256();
    return info && apuntar_si_falla(TX_HMAC_SHA256_MBEDTLS_MD_HMAC,
                                    mbedtls_md_hmac(info, (const unsigned char *)clave, nclave,
                                                    (const unsigned char *)datos, n, out)) == 0;
}

bool hmac_alg(uint8_t alg, const void *clave, size_t nclave, const void *datos, size_t n, uint8_t out[64],
              size_t *nout)
{
    static const mbedtls_md_type_t TIPO[3] = {MBEDTLS_MD_SHA1, MBEDTLS_MD_SHA256, MBEDTLS_MD_SHA512};
    static const size_t LARGO[3] = {20, 32, 64};
    if (alg > 2 || !nout) return false;
    const mbedtls_md_info_t *info = mbedtls_md_info_from_type(TIPO[alg]);
    bool ok = info && apuntar_si_falla(TX_HMAC_ALG_MBEDTLS_MD_HMAC,
                                       mbedtls_md_hmac(info, (const unsigned char *)clave, nclave,
                                                       (const unsigned char *)datos, n, out)) == 0;
    *nout = ok ? LARGO[alg] : 0;
    return ok;
}

bool pbkdf2_sha256(const void *pwd, size_t npwd, const void *sal, size_t nsal, uint32_t iter,
                   uint8_t *out, size_t nout)
{
    const mbedtls_md_info_t *info = md_sha256();
    if (!info || iter == 0 || nout == 0 || nout > 0xFFFFFFFFu) return false;
    mbedtls_md_context_t ctx;
    mbedtls_md_init(&ctx);
    bool ok = apuntar_si_falla(TX_PBKDF2_MBEDTLS_MD_SETUP, mbedtls_md_setup(&ctx, info, 1)) == 0 &&
              apuntar_si_falla(TX_PBKDF2_MBEDTLS_PKCS5_PBKDF2_HMAC,
                               mbedtls_pkcs5_pbkdf2_hmac(&ctx, (const unsigned char *)pwd, npwd,
                                                         (const unsigned char *)sal, nsal, iter,
                                                         (uint32_t)nout, out)) == 0;
    mbedtls_md_free(&ctx);   // también borra el estado HMAC (depende de la contraseña)
    if (!ok) cripto_borrar(out, nout);
    return ok;
}

// RFC 5869, sección 2: Extract (PRK = HMAC(sal, IKM)) y Expand
// (T(i) = HMAC(PRK, T(i-1) | info | i)), con el HMAC-SHA256 de mbedTLS.
bool hkdf_sha256_rfc5869(const void *sal, size_t nsal, const void *ikm, size_t nikm,
                         const void *info, size_t ninfo, uint8_t *out, size_t nout)
{
    const mbedtls_md_info_t *md = md_sha256();
    if (!md || nout == 0 || nout > 255 * HASH_TAM) return false;
    static const uint8_t CEROS[HASH_TAM] = {0};
    if (!sal || nsal == 0) {   // "if not provided, it is set to a string of HashLen zeros"
        sal = CEROS;
        nsal = sizeof(CEROS);
    }
    uint8_t prk[HASH_TAM], t[HASH_TAM];
    bool ok = hmac_sha256(sal, nsal, ikm, nikm, prk);

    mbedtls_md_context_t ctx;
    mbedtls_md_init(&ctx);
    ok = ok && apuntar_si_falla(TX_HKDF_MBEDTLS_MD_SETUP, mbedtls_md_setup(&ctx, md, 1)) == 0;
    size_t hecho = 0, nt = 0;
    for (uint8_t i = 1; ok && hecho < nout; i++) {
        ok = apuntar_si_falla(TX_HKDF_HMAC_STARTS, mbedtls_md_hmac_starts(&ctx, prk, sizeof(prk))) == 0;
        if (ok && nt) ok = apuntar_si_falla(TX_HKDF_HMAC_UPDATE, mbedtls_md_hmac_update(&ctx, t, nt)) == 0;
        if (ok && ninfo)
            ok = apuntar_si_falla(TX_HKDF_HMAC_UPDATE,
                                  mbedtls_md_hmac_update(&ctx, (const unsigned char *)info, ninfo)) == 0;
        if (ok) ok = apuntar_si_falla(TX_HKDF_HMAC_UPDATE, mbedtls_md_hmac_update(&ctx, &i, 1)) == 0;
        if (ok) ok = apuntar_si_falla(TX_HKDF_HMAC_FINISH, mbedtls_md_hmac_finish(&ctx, t)) == 0;
        nt = sizeof(t);
        size_t k = (nout - hecho < sizeof(t)) ? nout - hecho : sizeof(t);
        if (ok) memcpy(out + hecho, t, k);
        hecho += k;
    }
    mbedtls_md_free(&ctx);
    cripto_borrar(prk, sizeof(prk));
    cripto_borrar(t, sizeof(t));
    if (!ok) cripto_borrar(out, nout);
    return ok;
}

bool hkdf_sha256(const void *sal, size_t nsal, const void *ikm, size_t nikm,
                 const void *info, size_t ninfo, uint8_t *out, size_t nout)
{
#if defined(MBEDTLS_HKDF_C)
    const mbedtls_md_info_t *md = md_sha256();
    bool ok = md && apuntar_si_falla(TX_HKDF_MBEDTLS_HKDF, mbedtls_hkdf(md, (const unsigned char *)sal, sal ? nsal : 0,
                                                                  (const unsigned char *)ikm, nikm,
                                                                  (const unsigned char *)info, ninfo, out, nout)) == 0;
    if (!ok && out) cripto_borrar(out, nout);
    return ok;
#else
    return hkdf_sha256_rfc5869(sal, nsal, ikm, nikm, info, ninfo, out, nout);
#endif
}

bool gcm_cifrar(const uint8_t clave[CLAVE_TAM], const uint8_t nonce[NONCE_TAM],
                const void *aad, size_t naad, const void *claro, size_t n,
                uint8_t *cifrado, uint8_t tag[TAG_TAM])
{
    uint8_t vacio[1] = {0};
    if (n == 0) {          // sin datos (p. ej. solo autenticar): punteros válidos igualmente
        claro = vacio;
        cifrado = vacio;
    }
    mbedtls_gcm_context ctx;
    mbedtls_gcm_init(&ctx);
    bool ok = apuntar_si_falla(TX_GCM_CIFRAR_MBEDTLS_GCM_SETKEY,
                               mbedtls_gcm_setkey(&ctx, MBEDTLS_CIPHER_ID_AES, clave, 256)) == 0 &&
              apuntar_si_falla(TX_GCM_CIFRAR_MBEDTLS_GCM_CRYPT_AND,
                               mbedtls_gcm_crypt_and_tag(&ctx, MBEDTLS_GCM_ENCRYPT, n, nonce, NONCE_TAM,
                                                         (const unsigned char *)aad, naad,
                                                         (const unsigned char *)claro, cifrado, TAG_TAM, tag)) == 0;
    mbedtls_gcm_free(&ctx);   // borra la clave expandida
    return ok;
}

bool gcm_descifrar(const uint8_t clave[CLAVE_TAM], const uint8_t nonce[NONCE_TAM],
                   const void *aad, size_t naad, const void *cifrado, size_t n,
                   const uint8_t tag[TAG_TAM], uint8_t *claro)
{
    uint8_t vacio[1] = {0};
    uint8_t *destino = claro;
    if (n == 0) {
        cifrado = vacio;
        destino = vacio;
    }
    mbedtls_gcm_context ctx;
    mbedtls_gcm_init(&ctx);
    // (Con otra clave o datos alterados apunta -0x0012, GCM_AUTH_FAILED: es lo esperado.)
    bool ok = apuntar_si_falla(TX_GCM_DESCIFRAR_MBEDTLS_GCM_SETKEY,
                               mbedtls_gcm_setkey(&ctx, MBEDTLS_CIPHER_ID_AES, clave, 256)) == 0 &&
              apuntar_si_falla(TX_GCM_DESCIFRAR_MBEDTLS_GCM_AUTH,
                               mbedtls_gcm_auth_decrypt(&ctx, n, nonce, NONCE_TAM, (const unsigned char *)aad, naad,
                                                        tag, TAG_TAM, (const unsigned char *)cifrado, destino)) == 0;
    mbedtls_gcm_free(&ctx);
    if (!ok && n) cripto_borrar(claro, n);
    return ok;
}

// --- Código de recuperación ----------------------------------------------------
static const char BASE32[] = NO_T("ABCDEFGHIJKLMNOPQRSTUVWXYZ234567");

void codigo_rec_formatear(const uint8_t b[16], char out[CODIGO_REC_TXT])
{
    int o = 0;
    for (int i = 0; i < 25; i++) {          // 25 grupos de 5 bits = los 125 primeros bits
        if (i && i % 5 == 0) out[o++] = '-';
        int bit = i * 5, byte = bit / 8, desp = bit % 8;
        uint16_t v = (uint16_t)(b[byte] << 8) | (byte + 1 < 16 ? b[byte + 1] : 0);
        out[o++] = BASE32[(v >> (11 - desp)) & 0x1F];
    }
    out[o] = 0;
}

bool codigo_rec_generar(char out[CODIGO_REC_TXT])
{
    uint8_t b[16];
    bool ok = trng_llenar(b, sizeof(b));
    if (ok) codigo_rec_formatear(b, out);
    else out[0] = 0;
    cripto_borrar(b, sizeof(b));
    return ok;
}

bool codigo_rec_normalizar(const char *e, char out[CODIGO_REC_NORM])
{
    int n = 0;
    bool ok = e != nullptr;
    for (; ok && *e; e++) {
        char c = *e;
        if (c == ' ' || c == '-' || c == '.' || c == '\t') continue;
        if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
        if (c == '0') c = 'O';
        else if (c == '1') c = 'I';
        else if (c == '8') c = 'B';
        ok = ((c >= 'A' && c <= 'Z') || (c >= '2' && c <= '7')) && n < 25;
        if (ok) out[n++] = c;
    }
    ok = ok && n == 25;
    out[ok ? 25 : 0] = 0;
    if (!ok) cripto_borrar(out, CODIGO_REC_NORM);
    return ok;
}

// --- X25519 (RFC 7748) ------------------------------------------------------------
bool x25519(const uint8_t escalar[X25519_TAM], const uint8_t u[X25519_TAM], uint8_t out[X25519_TAM])
{
    uint8_t k[X25519_TAM], x[X25519_TAM];
    memcpy(k, escalar, X25519_TAM);
    k[0] &= 248;   // RFC 7748 §5: «decodeScalar25519»
    k[31] &= 127;
    k[31] |= 64;
    memcpy(x, u, X25519_TAM);
    x[31] &= 127;   // «decodeUCoordinate»: el bit 255 no cuenta
    mbedtls_ecp_group g;
    mbedtls_ecp_point p, r;
    mbedtls_mpi d;
    mbedtls_ecp_group_init(&g);
    mbedtls_ecp_point_init(&p);
    mbedtls_ecp_point_init(&r);
    mbedtls_mpi_init(&d);
    bool ok = apuntar_si_falla(TX_X25519_MBEDTLS_ECP_GROUP_LOAD, mbedtls_ecp_group_load(&g, MBEDTLS_ECP_DP_CURVE25519)) == 0 &&
              apuntar_si_falla(TX_X25519_MBEDTLS_MPI, mbedtls_mpi_read_binary_le(&d, k, X25519_TAM)) == 0 &&
              apuntar_si_falla(TX_X25519_MBEDTLS_MPI, mbedtls_mpi_read_binary_le(&p.X, x, X25519_TAM)) == 0 &&
              apuntar_si_falla(TX_X25519_MBEDTLS_MPI, mbedtls_mpi_lset(&p.Z, 1)) == 0 &&
              apuntar_si_falla(TX_X25519_MBEDTLS_ECP_MUL, mbedtls_ecp_mul(&g, &r, &d, &p, nullptr, nullptr)) == 0 &&
              apuntar_si_falla(TX_X25519_MBEDTLS_MPI, mbedtls_mpi_write_binary_le(&r.X, out, X25519_TAM)) == 0;
    mbedtls_mpi_free(&d);   // (mbedTLS pone a cero lo que suelta)
    mbedtls_ecp_point_free(&r);
    mbedtls_ecp_point_free(&p);
    mbedtls_ecp_group_free(&g);
    cripto_borrar(k, sizeof(k));
    if (ok) {
        uint8_t o = 0;
        for (int i = 0; i < X25519_TAM; i++) o |= out[i];
        if (!o) {
            err_apuntar(ERR_MBEDTLS, TX_X25519_SECRETO_CERO, 0);
            ok = false;
        }
    }
    if (!ok) cripto_borrar(out, X25519_TAM);
    return ok;
}

bool x25519_publica(const uint8_t privada[X25519_TAM], uint8_t publica[X25519_TAM])
{
    static const uint8_t NUEVE[X25519_TAM] = {9};
    return x25519(privada, NUEVE, publica);
}

// --- Calibración ----------------------------------------------------------------
bool pbkdf2_calibrar(uint32_t objetivo_ms, uint32_t *iter_por_s, uint32_t *n)
{
    static const char PWD[] = NO_T("calibracion de la boveda");
    uint8_t sal[SAL_TAM], out[CLAVE_TAM];
    memset(sal, 0x5A, sizeof(sal));
    uint32_t iter = 2000, t = 0;
    for (int intento = 0; intento < 6; intento++) {
        uint32_t t0 = cripto_ms();
        if (!pbkdf2_sha256(PWD, sizeof(PWD) - 1, sal, sizeof(sal), iter, out, sizeof(out))) return false;
        t = cripto_ms() - t0;
        if (t >= 400 || iter >= 4000000u) break;   // medida de al menos 0,4 s
        uint32_t factor = t ? (450 + t - 1) / t : 10;
        if (factor > 10) factor = 10;
        if (factor < 2) factor = 2;
        iter *= factor;
    }
    cripto_borrar(out, sizeof(out));
    if (t == 0) t = 1;
    uint64_t vel = (uint64_t)iter * 1000u / t;
    uint64_t N = vel * objetivo_ms / 1000u;
    N = (N + 500) / 1000 * 1000;
    if (N < PBKDF2_MIN_ITER) N = PBKDF2_MIN_ITER;
    if (N > PBKDF2_MAX_ITER) N = PBKDF2_MAX_ITER;
    *iter_por_s = (uint32_t)vel;
    *n = (uint32_t)N;
    return true;
}
