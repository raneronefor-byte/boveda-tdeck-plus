// crypto.h — Criptografía de la Bóveda.
//
// Todo con el mbedTLS del framework (2.28.1, Arduino 2.0.9 / IDF 4.4.4): AES-256-GCM,
// PBKDF2-HMAC-SHA256, SHA-256 y HMAC-SHA256. No hay primitivas hechas a mano.
// En el ESP32-S3, GCM es el gcm.c normal de mbedTLS con el AES por hardware (el chip no
// tiene GCM por hardware, así que no se usa MBEDTLS_GCM_ALT).
// HKDF-SHA256: el mbedTLS del framework viene SIN MBEDTLS_HKDF_C (mbedtls_hkdf no
// existe en la librería), así que se construye con HMAC exactamente como dice la
// RFC 5869. Se comprueba con sus vectores en Diagnóstico.
//
// crypto.cpp no depende de Arduino: también se compila y se prueba en la
// Raspberry Pi, con OpenSSL haciendo de mbedTLS (pruebas/prueba_cripto.sh).
// Lo propio del T-Deck (TRNG y tarea de fondo) está en crypto_esp.cpp.
#pragma once
#include <stddef.h>
#include <stdint.h>

#define CLAVE_TAM  32   // AES-256, DEK y KEK
#define NONCE_TAM  12   // GCM: 96 bits
#define TAG_TAM    16   // GCM: etiqueta de 128 bits
#define SAL_TAM    32
#define HASH_TAM   32   // SHA-256

// Borra de la RAM claves, contraseñas y datos descifrados (mbedtls_platform_zeroize).
void cripto_borrar(void *p, size_t n);
// Compara en tiempo constante (no delata en qué byte difieren).
bool cripto_iguales(const void *a, const void *b, size_t n);

bool sha256(const void *datos, size_t n, uint8_t out[HASH_TAM]);
// SHA-256 por partes (V9: el MANIFIESTO de la copia de seguridad). nullptr si no hay memoria; acabar() lo suelta.
struct Sha256Partes;
Sha256Partes *sha256_partes_nuevo();
bool sha256_partes_sumar(Sha256Partes *s, const void *datos, size_t n);
bool sha256_partes_acabar(Sha256Partes *s, uint8_t out[HASH_TAM]);   // (también con out = nullptr: solo soltarlo)
bool hmac_sha256(const void *clave, size_t nclave, const void *datos, size_t n, uint8_t out[HASH_TAM]);
// HMAC con SHA-1 (alg 0), SHA-256 (1) o SHA-512 (2), para los códigos TOTP (Fase 5). 'out'
// necesita 64 bytes; 'nout' recibe los que salen (20, 32 o 64).
bool hmac_alg(uint8_t alg, const void *clave, size_t nclave, const void *datos, size_t n, uint8_t out[64],
              size_t *nout);

// PBKDF2-HMAC-SHA256. Es lento a propósito: en el T-Deck se llama desde la tarea de fondo.
bool pbkdf2_sha256(const void *pwd, size_t npwd, const void *sal, size_t nsal, uint32_t iter,
                   uint8_t *out, size_t nout);

// HKDF-SHA256 (RFC 5869). Sin sal (nullptr) = 32 ceros, como dice la RFC.
// Usa mbedtls_hkdf si la librería lo trae; si no (el T-Deck), hkdf_sha256_rfc5869.
bool hkdf_sha256(const void *sal, size_t nsal, const void *ikm, size_t nikm,
                 const void *info, size_t ninfo, uint8_t *out, size_t nout);
bool hkdf_sha256_rfc5869(const void *sal, size_t nsal, const void *ikm, size_t nikm,
                         const void *info, size_t ninfo, uint8_t *out, size_t nout);

// AES-256-GCM con nonce de 96 bits y etiqueta de 128 bits. 'aad' se autentica sin cifrar.
// El nonce NUNCA se repite con la misma clave: quien llama lo saca del TRNG cada vez.
bool gcm_cifrar(const uint8_t clave[CLAVE_TAM], const uint8_t nonce[NONCE_TAM],
                const void *aad, size_t naad, const void *claro, size_t n,
                uint8_t *cifrado, uint8_t tag[TAG_TAM]);
// false (y 'claro' a cero) si la etiqueta no cuadra: datos alterados o clave incorrecta.
bool gcm_descifrar(const uint8_t clave[CLAVE_TAM], const uint8_t nonce[NONCE_TAM],
                   const void *aad, size_t naad, const void *cifrado, size_t n,
                   const uint8_t tag[TAG_TAM], uint8_t *claro);

// --- X25519 (RFC 7748), para las grabaciones con clave pública (V8) ---------
// Con mbedtls_ecp (Curve25519) del framework: CONFIG_MBEDTLS_ECDH_C y CURVE25519 vienen activados.
// Todo en little-endian, como la RFC. 'escalar' se «recorta» como dice la RFC (bits 0-2 y 255 a 0, bit 254 a 1)
// y al punto 'u' se le quita el bit 255. false si mbedTLS falla, si rechaza el punto o si el resultado sale todo
// ceros (un punto de orden pequeño: nunca se usa ese secreto). 'out' queda a cero si falla.
#define X25519_TAM 32
bool x25519(const uint8_t escalar[X25519_TAM], const uint8_t u[X25519_TAM], uint8_t out[X25519_TAM]);
// La pública de una privada: x25519(privada, 9).
bool x25519_publica(const uint8_t privada[X25519_TAM], uint8_t publica[X25519_TAM]);

// --- Generador aleatorio verdadero (TRNG) ------------------------------------
// En el T-Deck (crypto_esp.cpp): esp_fill_random() entre bootloader_random_enable()
// y bootloader_random_disable(), con el Wi-Fi apagado y sin lecturas del ADC.
// false si no se puede usar ahora (Wi-Fi encendido) o si la salida parece atascada:
// entonces NO hay que usar 'buf' (queda a cero).
bool trng_llenar(void *buf, size_t n);

// Milisegundos desde el arranque (para medir tiempos).
uint32_t cripto_ms();

// --- Código de recuperación ------------------------------------
// 25 caracteres base32 (RFC 4648: A-Z y 2-7) en grupos de 5: "ABCDE-FGHIJ-…" (125 bits).
#define CODIGO_REC_TXT  30   // 25 + 4 guiones + 0 final
#define CODIGO_REC_NORM 26   // 25 + 0 final
void codigo_rec_formatear(const uint8_t bytes[16], char out[CODIGO_REC_TXT]);
bool codigo_rec_generar(char out[CODIGO_REC_TXT]);   // con el TRNG
// Acepta minúsculas, espacios y guiones; 0 -> O, 1 -> I, 8 -> B (confusiones al copiarlo
// del papel). false si no quedan exactamente 25 caracteres válidos.
bool codigo_rec_normalizar(const char *entrada, char out[CODIGO_REC_NORM]);

// --- Calibración de PBKDF2 (N para que tarde ~2-3 s) -------------
#define PBKDF2_MIN_ITER 10000u
#define PBKDF2_MAX_ITER 10000000u
#define PBKDF2_OBJETIVO_MS 2500u   // lo que tarda abrir la bóveda (asistente y Diagnóstico)
// Mide la velocidad de este equipo y calcula N para 'objetivo_ms' (redondeado a
// millares). Tarda ~1 s: en el T-Deck, en la tarea de fondo.
bool pbkdf2_calibrar(uint32_t objetivo_ms, uint32_t *iter_por_s, uint32_t *n);

// --- Solo en el T-Deck (crypto_esp.cpp) ---------------------------------------
void cripto_iniciar();                             // cerrojo del TRNG y tarea de fondo
typedef void (*TrabajoCripto)(void *arg);
bool cripto_lanzar(TrabajoCripto fn, void *arg);   // false si ya hay un trabajo en marcha
bool cripto_ocupado();                             // true mientras el trabajo no termine
// Como cripto_lanzar, pero devuelve el número de ese trabajo (0 si la tarea estaba ocupada):
// así cada pantalla sabe cuándo ha terminado el SUYO aunque luego empiece otro.
uint32_t cripto_lanzar_n(TrabajoCripto fn, void *arg);
bool cripto_terminado(uint32_t numero);
// El Wi-Fi (net_esp.cpp, Fase 6) avisa al encenderse y al apagarse del todo. Mientras está encendido,
// trng_llenar() espera en la tarea de fondo y falla en la de la pantalla.
void cripto_aviso_wifi(bool encendido);
bool cripto_wifi_encendido();
// Transferir (Fase 7): mientras su punto de
// acceso está encendido, trng_llenar() saca los bytes de un CTR_DRBG de mbedTLS (AES-256) sembrado con el TRNG
// JUSTO ANTES de encender la radio (armar, con el Wi-Fi apagado), mezclando en cada petición bytes de
// esp_fill_random() (con la radio encendida, aleatorio de verdad). Desarmar lo borra de la RAM (tras apagar).
bool cripto_drbg_armar();       // false si el Wi-Fi ya está encendido o el TRNG falla
void cripto_drbg_desarmar();
bool cripto_drbg_armado();
// Quien lea el ADC (p. ej. la batería) debe hacerlo entre estas dos llamadas, para
// no coincidir nunca con el TRNG (bootloader_random usa el ADC).
void cripto_adc_tomar();
void cripto_adc_soltar();
