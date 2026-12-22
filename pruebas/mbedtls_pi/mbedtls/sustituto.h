// sustituto.h — SOLO para las pruebas en la Raspberry Pi (pruebas/prueba_cripto.sh).
// Las funciones de mbedTLS que usa src/crypto.cpp, hechas con OpenSSL (que ya está
// instalado en la Pi). Así se prueba el código de la Bóveda contra otra implementación
// independiente sin descargar nada. En el T-Deck se usa el mbedTLS de verdad, y
// Configuración → Diagnóstico repite allí los mismos vectores.
// No define MBEDTLS_HKDF_C, igual que el T-Deck: se prueba nuestro HKDF (RFC 5869).
#pragma once
#include <stddef.h>
#include <stdint.h>

// --- md.h ---------------------------------------------------------------------------
// (mismos números que en mbedTLS 2.28; SHA-1 y SHA-512 para los códigos TOTP de la Fase 5)
typedef enum { MBEDTLS_MD_NONE = 0, MBEDTLS_MD_SHA1 = 4, MBEDTLS_MD_SHA256 = 6, MBEDTLS_MD_SHA512 = 8 } mbedtls_md_type_t;
struct mbedtls_md_info_t;
typedef struct { void *mac; const char *digest; size_t largo; void *md; } mbedtls_md_context_t;
const mbedtls_md_info_t *mbedtls_md_info_from_type(mbedtls_md_type_t t);
void mbedtls_md_init(mbedtls_md_context_t *ctx);
void mbedtls_md_free(mbedtls_md_context_t *ctx);
int mbedtls_md_setup(mbedtls_md_context_t *ctx, const mbedtls_md_info_t *info, int hmac);
int mbedtls_md(const mbedtls_md_info_t *info, const unsigned char *in, size_t n, unsigned char *out);
int mbedtls_md_hmac(const mbedtls_md_info_t *info, const unsigned char *key, size_t keylen,
                    const unsigned char *in, size_t n, unsigned char *out);
int mbedtls_md_hmac_starts(mbedtls_md_context_t *ctx, const unsigned char *key, size_t keylen);
int mbedtls_md_hmac_update(mbedtls_md_context_t *ctx, const unsigned char *in, size_t n);
int mbedtls_md_hmac_finish(mbedtls_md_context_t *ctx, unsigned char *out);
int mbedtls_md_starts(mbedtls_md_context_t *ctx);
int mbedtls_md_update(mbedtls_md_context_t *ctx, const unsigned char *in, size_t n);
int mbedtls_md_finish(mbedtls_md_context_t *ctx, unsigned char *out);

// --- pkcs5.h ------------------------------------------------------------------------
int mbedtls_pkcs5_pbkdf2_hmac(mbedtls_md_context_t *ctx, const unsigned char *pwd, size_t plen,
                              const unsigned char *sal, size_t slen, unsigned int iter,
                              uint32_t key_length, unsigned char *out);

// --- gcm.h --------------------------------------------------------------------------
typedef enum { MBEDTLS_CIPHER_ID_AES = 2 } mbedtls_cipher_id_t;
#define MBEDTLS_GCM_ENCRYPT 1
#define MBEDTLS_GCM_DECRYPT 0
typedef struct { unsigned char clave[32]; int lista; } mbedtls_gcm_context;
void mbedtls_gcm_init(mbedtls_gcm_context *ctx);
void mbedtls_gcm_free(mbedtls_gcm_context *ctx);
int mbedtls_gcm_setkey(mbedtls_gcm_context *ctx, mbedtls_cipher_id_t cipher, const unsigned char *key,
                       unsigned int keybits);
int mbedtls_gcm_crypt_and_tag(mbedtls_gcm_context *ctx, int mode, size_t length, const unsigned char *iv,
                              size_t iv_len, const unsigned char *add, size_t add_len, const unsigned char *input,
                              unsigned char *output, size_t tag_len, unsigned char *tag);
int mbedtls_gcm_auth_decrypt(mbedtls_gcm_context *ctx, size_t length, const unsigned char *iv, size_t iv_len,
                             const unsigned char *add, size_t add_len, const unsigned char *tag, size_t tag_len,
                             const unsigned char *input, unsigned char *output);

// --- ecp.h / bignum.h (solo lo que usa x25519 de src/crypto.cpp: Curve25519) -------------
// Un «mpi» aquí son 32 bytes en little-endian. mbedtls_ecp_mul hace X25519 con OpenSSL (EVP_PKEY_X25519).
typedef enum { MBEDTLS_ECP_DP_NONE = 0, MBEDTLS_ECP_DP_CURVE25519 = 9 } mbedtls_ecp_group_id;
typedef struct { unsigned char le[32]; } mbedtls_mpi;
typedef struct { mbedtls_mpi X, Y, Z; } mbedtls_ecp_point;
typedef struct { mbedtls_ecp_group_id id; } mbedtls_ecp_group;
void mbedtls_ecp_group_init(mbedtls_ecp_group *g);
void mbedtls_ecp_group_free(mbedtls_ecp_group *g);
int mbedtls_ecp_group_load(mbedtls_ecp_group *g, mbedtls_ecp_group_id id);
void mbedtls_ecp_point_init(mbedtls_ecp_point *p);
void mbedtls_ecp_point_free(mbedtls_ecp_point *p);
void mbedtls_mpi_init(mbedtls_mpi *x);
void mbedtls_mpi_free(mbedtls_mpi *x);
int mbedtls_mpi_read_binary_le(mbedtls_mpi *x, const unsigned char *b, size_t n);
int mbedtls_mpi_write_binary_le(const mbedtls_mpi *x, unsigned char *b, size_t n);
int mbedtls_mpi_lset(mbedtls_mpi *x, int z);
int mbedtls_ecp_mul(mbedtls_ecp_group *g, mbedtls_ecp_point *r, const mbedtls_mpi *m, const mbedtls_ecp_point *p,
                    int (*f_rng)(void *, unsigned char *, size_t), void *p_rng);

// --- platform_util.h ----------------------------------------------------------------
void mbedtls_platform_zeroize(void *p, size_t n);
