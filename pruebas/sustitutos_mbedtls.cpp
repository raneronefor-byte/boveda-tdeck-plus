// sustitutos_mbedtls.cpp — SOLO para las pruebas en la Raspberry Pi.
// Implementa con OpenSSL las funciones de mbedTLS que usa src/crypto.cpp
// (ver pruebas/mbedtls_pi/mbedtls/sustituto.h).
#include <stdio.h>
#include <string.h>
#include <openssl/core_names.h>
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/params.h>
#include "mbedtls/sustituto.h"

namespace {
struct Info { const char *digest; size_t largo; };
const Info SHA1 = {"SHA1", 20}, SHA256 = {"SHA256", 32}, SHA512 = {"SHA512", 64};
const Info *info_de(const mbedtls_md_info_t *i) { return (const Info *)i; }
}

const mbedtls_md_info_t *mbedtls_md_info_from_type(mbedtls_md_type_t t)
{
    switch (t) {
    case MBEDTLS_MD_SHA1: return (const mbedtls_md_info_t *)&SHA1;
    case MBEDTLS_MD_SHA256: return (const mbedtls_md_info_t *)&SHA256;
    case MBEDTLS_MD_SHA512: return (const mbedtls_md_info_t *)&SHA512;
    default: return nullptr;
    }
}

void mbedtls_md_init(mbedtls_md_context_t *c)
{
    c->md = nullptr;
    c->mac = nullptr;
    c->digest = "SHA256";
    c->largo = 32;
}

void mbedtls_md_free(mbedtls_md_context_t *c)
{
    if (c->mac) EVP_MAC_CTX_free((EVP_MAC_CTX *)c->mac);
    c->mac = nullptr;
    if (c->md) EVP_MD_CTX_free((EVP_MD_CTX *)c->md);
    c->md = nullptr;
}

int mbedtls_md_setup(mbedtls_md_context_t *c, const mbedtls_md_info_t *info, int hmac)
{
    if (!info) return -1;
    if (!hmac) {   // SHA-256 por partes
        c->digest = info_de(info)->digest;
        c->largo = info_de(info)->largo;
        c->md = EVP_MD_CTX_new();
        return c->md ? 0 : -1;
    }
    EVP_MAC *mac = EVP_MAC_fetch(nullptr, "HMAC", nullptr);
    if (!mac) return -1;
    c->mac = EVP_MAC_CTX_new(mac);
    EVP_MAC_free(mac);
    c->digest = info_de(info)->digest;
    c->largo = info_de(info)->largo;
    return c->mac ? 0 : -1;
}

int mbedtls_md(const mbedtls_md_info_t *info, const unsigned char *in, size_t n, unsigned char *out)
{
    unsigned int l = 0;
    return (info == (const mbedtls_md_info_t *)&SHA256 && EVP_Digest(in, n, out, &l, EVP_sha256(), nullptr) == 1 && l == 32) ? 0 : -1;
}

int mbedtls_md_hmac_starts(mbedtls_md_context_t *c, const unsigned char *key, size_t keylen)
{
    static const unsigned char VACIA[1] = {0};
    char dig[16];
    snprintf(dig, sizeof(dig), "%s", c->digest);
    OSSL_PARAM p[2] = {OSSL_PARAM_construct_utf8_string(OSSL_MAC_PARAM_DIGEST, dig, 0), OSSL_PARAM_construct_end()};
    return EVP_MAC_init((EVP_MAC_CTX *)c->mac, key ? key : VACIA, keylen, p) == 1 ? 0 : -1;
}

int mbedtls_md_hmac_update(mbedtls_md_context_t *c, const unsigned char *in, size_t n)
{
    return EVP_MAC_update((EVP_MAC_CTX *)c->mac, in, n) == 1 ? 0 : -1;
}

int mbedtls_md_hmac_finish(mbedtls_md_context_t *c, unsigned char *out)
{
    size_t l = 0;
    return (EVP_MAC_final((EVP_MAC_CTX *)c->mac, out, &l, c->largo) == 1 && l == c->largo) ? 0 : -1;
}

int mbedtls_md_hmac(const mbedtls_md_info_t *info, const unsigned char *key, size_t keylen,
                    const unsigned char *in, size_t n, unsigned char *out)
{
    mbedtls_md_context_t c;
    mbedtls_md_init(&c);
    int r = mbedtls_md_setup(&c, info, 1);
    if (!r) r = mbedtls_md_hmac_starts(&c, key, keylen);
    if (!r) r = mbedtls_md_hmac_update(&c, in, n);
    if (!r) r = mbedtls_md_hmac_finish(&c, out);
    mbedtls_md_free(&c);
    return r;
}

int mbedtls_pkcs5_pbkdf2_hmac(mbedtls_md_context_t *, const unsigned char *pwd, size_t plen,
                              const unsigned char *sal, size_t slen, unsigned int iter,
                              uint32_t key_length, unsigned char *out)
{
    return PKCS5_PBKDF2_HMAC((const char *)pwd, (int)plen, sal, (int)slen, (int)iter, EVP_sha256(),
                             (int)key_length, out) == 1 ? 0 : -1;
}

void mbedtls_gcm_init(mbedtls_gcm_context *c) { memset(c, 0, sizeof(*c)); }
void mbedtls_gcm_free(mbedtls_gcm_context *c) { OPENSSL_cleanse(c, sizeof(*c)); }

int mbedtls_gcm_setkey(mbedtls_gcm_context *c, mbedtls_cipher_id_t id, const unsigned char *key, unsigned int bits)
{
    if (id != MBEDTLS_CIPHER_ID_AES || bits != 256) return -1;
    memcpy(c->clave, key, 32);
    c->lista = 1;
    return 0;
}

static int gcm(int cifrar, mbedtls_gcm_context *c, size_t n, const unsigned char *iv, size_t niv,
               const unsigned char *aad, size_t naad, const unsigned char *in, unsigned char *out,
               unsigned char *tag, size_t ntag)
{
    EVP_CIPHER_CTX *x = EVP_CIPHER_CTX_new();
    int l = 0;
    bool ok = x && c->lista;
    ok = ok && EVP_CipherInit_ex(x, EVP_aes_256_gcm(), nullptr, nullptr, nullptr, cifrar) == 1;
    ok = ok && EVP_CIPHER_CTX_ctrl(x, EVP_CTRL_GCM_SET_IVLEN, (int)niv, nullptr) == 1;
    ok = ok && EVP_CipherInit_ex(x, nullptr, nullptr, c->clave, iv, cifrar) == 1;
    if (ok && naad) ok = EVP_CipherUpdate(x, nullptr, &l, aad, (int)naad) == 1;
    if (ok && n) ok = EVP_CipherUpdate(x, out, &l, in, (int)n) == 1;
    if (ok && !cifrar) ok = EVP_CIPHER_CTX_ctrl(x, EVP_CTRL_GCM_SET_TAG, (int)ntag, tag) == 1;
    unsigned char resto[16];
    if (ok) ok = EVP_CipherFinal_ex(x, resto, &l) == 1;   // al descifrar: aquí se comprueba la etiqueta
    if (ok && cifrar) ok = EVP_CIPHER_CTX_ctrl(x, EVP_CTRL_GCM_GET_TAG, (int)ntag, tag) == 1;
    EVP_CIPHER_CTX_free(x);
    return ok ? 0 : -1;
}

int mbedtls_gcm_crypt_and_tag(mbedtls_gcm_context *c, int mode, size_t length, const unsigned char *iv,
                              size_t iv_len, const unsigned char *add, size_t add_len, const unsigned char *input,
                              unsigned char *output, size_t tag_len, unsigned char *tag)
{
    return gcm(mode == MBEDTLS_GCM_ENCRYPT, c, length, iv, iv_len, add, add_len, input, output, tag, tag_len);
}

int mbedtls_gcm_auth_decrypt(mbedtls_gcm_context *c, size_t length, const unsigned char *iv, size_t iv_len,
                             const unsigned char *add, size_t add_len, const unsigned char *tag, size_t tag_len,
                             const unsigned char *input, unsigned char *output)
{
    unsigned char t[16];
    if (tag_len > sizeof(t)) return -1;
    memcpy(t, tag, tag_len);
    if (gcm(0, c, length, iv, iv_len, add, add_len, input, output, t, tag_len) != 0) {
        if (length) OPENSSL_cleanse(output, length);   // como mbedTLS: no entrega nada
        return -0x0012;                                 // MBEDTLS_ERR_GCM_AUTH_FAILED
    }
    return 0;
}

void mbedtls_platform_zeroize(void *p, size_t n) { OPENSSL_cleanse(p, n); }

// --- ecp (X25519) ------------------------------------------------------------------------
void mbedtls_ecp_group_init(mbedtls_ecp_group *g) { g->id = MBEDTLS_ECP_DP_NONE; }
void mbedtls_ecp_group_free(mbedtls_ecp_group *g) { g->id = MBEDTLS_ECP_DP_NONE; }
int mbedtls_ecp_group_load(mbedtls_ecp_group *g, mbedtls_ecp_group_id id)
{
    if (id != MBEDTLS_ECP_DP_CURVE25519) return -0x4E80;   // MBEDTLS_ERR_ECP_FEATURE_UNAVAILABLE
    g->id = id;
    return 0;
}
void mbedtls_ecp_point_init(mbedtls_ecp_point *p) { OPENSSL_cleanse(p, sizeof(*p)); }
void mbedtls_ecp_point_free(mbedtls_ecp_point *p) { OPENSSL_cleanse(p, sizeof(*p)); }
void mbedtls_mpi_init(mbedtls_mpi *x) { OPENSSL_cleanse(x, sizeof(*x)); }
void mbedtls_mpi_free(mbedtls_mpi *x) { OPENSSL_cleanse(x, sizeof(*x)); }
int mbedtls_mpi_read_binary_le(mbedtls_mpi *x, const unsigned char *b, size_t n)
{
    if (n > 32) return -0x0008;
    memset(x->le, 0, 32);
    memcpy(x->le, b, n);
    return 0;
}
int mbedtls_mpi_write_binary_le(const mbedtls_mpi *x, unsigned char *b, size_t n)
{
    if (n < 32) return -0x0008;
    memset(b, 0, n);
    memcpy(b, x->le, 32);
    return 0;
}
int mbedtls_mpi_lset(mbedtls_mpi *x, int z)
{
    memset(x->le, 0, 32);
    x->le[0] = (unsigned char)z;
    return 0;
}
unsigned g_ecp_mul_cuenta = 0;   // (pruebas) cuántos X25519 se han calculado: cada uno, ~170 ms en el T-Deck
int mbedtls_ecp_mul(mbedtls_ecp_group *g, mbedtls_ecp_point *r, const mbedtls_mpi *m, const mbedtls_ecp_point *p,
                    int (*)(void *, unsigned char *, size_t), void *)
{
    g_ecp_mul_cuenta++;
    if (g->id != MBEDTLS_ECP_DP_CURVE25519) return -0x4F80;   // MBEDTLS_ERR_ECP_BAD_INPUT_DATA
    EVP_PKEY *k = EVP_PKEY_new_raw_private_key(EVP_PKEY_X25519, nullptr, m->le, 32);
    EVP_PKEY *q = EVP_PKEY_new_raw_public_key(EVP_PKEY_X25519, nullptr, p->X.le, 32);
    EVP_PKEY_CTX *c = k ? EVP_PKEY_CTX_new(k, nullptr) : nullptr;
    size_t n = 32;
    int ok = c && q && EVP_PKEY_derive_init(c) == 1 && EVP_PKEY_derive_set_peer(c, q) == 1 &&
             EVP_PKEY_derive(c, r->X.le, &n) == 1 && n == 32;
    EVP_PKEY_CTX_free(c);
    EVP_PKEY_free(q);
    EVP_PKEY_free(k);
    return ok ? 0 : -0x4C80;   // MBEDTLS_ERR_ECP_INVALID_KEY
}

int mbedtls_md_starts(mbedtls_md_context_t *c)
{
    return c->md && EVP_DigestInit_ex((EVP_MD_CTX *)c->md, EVP_get_digestbyname(c->digest), nullptr) == 1 ? 0 : -1;
}

int mbedtls_md_update(mbedtls_md_context_t *c, const unsigned char *in, size_t n)
{
    return c->md && EVP_DigestUpdate((EVP_MD_CTX *)c->md, in, n) == 1 ? 0 : -1;
}

int mbedtls_md_finish(mbedtls_md_context_t *c, unsigned char *out)
{
    unsigned int l = 0;
    return c->md && EVP_DigestFinal_ex((EVP_MD_CTX *)c->md, out, &l) == 1 ? 0 : -1;
}
