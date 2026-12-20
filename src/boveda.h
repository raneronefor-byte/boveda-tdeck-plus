// boveda.h — Formato de la bóveda en la microSD.
// Detalle byte a byte en docs/FORMATO.md.
//
// Jerarquía de claves (la contraseña NUNCA es la clave ni se guarda):
//   DEK          = 32 bytes del TRNG; cifra todos los datos.
//   KEK_maestra  = PBKDF2(contraseña, sal_m, N)  -> envuelve la DEK (AES-256-GCM).
//   KEK_recup.   = PBKDF2(código de recuperación, sal_r, N) -> envuelve otra copia.
//   Coacción     = HMAC(PBKDF2(código de coacción, sal_m, N), "coaccion"): un verificador
//                  que siempre existe (relleno aleatorio si no hay código).
//   Preguntas    = PBKDF2(respuesta normalizada, sal propia, N): no descifran nada.
//   X25519 (v2)  = par de las grabaciones con clave pública (V8): la privada, envuelta con
//                  AES-256-GCM(HKDF(DEK, "BVDK v2 x25519")); la pública, en claro (va en el HMAC).
// Cada ranura autentica como AAD sus parámetros (magia, versión, KDF, N y su sal).
// Toda la cabecera va además firmada con HMAC(HKDF(DEK, "BVDK v1 cabecera")) — se
// comprueba tras abrirla — y lleva una suma SHA-256 para detectar daños y usar la copia.
//
// Archivos cifrados ("contenedor"): cabecera (magia, versión, tipo, sal, nonce,
// longitud) autenticada como AAD + datos AES-256-GCM. Cada archivo tiene su propia
// subclave = HKDF(DEK, sal del archivo) y un nonce nuevo del TRNG en cada guardado.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "crypto.h"

// --- Cabecera de claves -------------------------------------------------------------
#define CAB_TAM            904        // versión 1 (hasta la V7)
#define CAB_TAM_V2         996        // versión 2 (V8): + la clave pública y la privada envuelta
#define CAB_TAM_MAX        CAB_TAM_V2
#define CAB_VERSION        1          // la de una cabecera nueva sin par X25519 (cab_nueva)
#define CAB_VERSION_X25519 2          // con par X25519 (cab_poner_x25519)
#define CAB_KDF_PBKDF2     1          // PBKDF2-HMAC-SHA256
#define CAB_MAX_PREGUNTAS  3
#define CAB_TXT_PREGUNTA   128        // bytes UTF-8 con el 0 final
#define CAB_MIN_ITER       1000u      // la bóveda real usa el N calibrado (~2-3 s)
#define CAB_OPC_MINUSCULAS 0x01       // respuestas pasadas a minúsculas

#define ARCHIVO_CLAVES       "claves.bvk"
#define ARCHIVO_CLAVES_COPIA "claves_copia.bvk"
#define ARCHIVO_DATOS        "boveda.bvd"

struct PreguntaSeg {
    char texto[CAB_TXT_PREGUNTA];
    uint8_t sal[SAL_TAM];
    uint8_t hash[HASH_TAM];
};

struct CabeceraClaves {
    uint8_t version, kdf, opciones, num_preguntas;
    uint32_t iteraciones;            // N
    uint32_t generacion;             // sube en cada guardado
    uint8_t sal_m[SAL_TAM], nonce_m[NONCE_TAM], dek_m[CLAVE_TAM], tag_m[TAG_TAM];
    uint8_t sal_r[SAL_TAM], nonce_r[NONCE_TAM], dek_r[CLAVE_TAM], tag_r[TAG_TAM];
    uint8_t verif_coaccion[HASH_TAM];
    uint8_t mac[6];                  // MAC de fábrica del T-Deck (vinculación, 5.6)
    PreguntaSeg pregunta[CAB_MAX_PREGUNTAS];
    // Versión 2 (V8): par X25519 de las grabaciones. Con la versión 1, todo a cero.
    uint8_t x_pub[X25519_TAM];
    uint8_t x_nonce[NONCE_TAM], x_priv[X25519_TAM], x_tag[TAG_TAM];   // la privada, envuelta
    uint8_t hmac[HASH_TAM];
};
// (La cabecera no es secreta: en el T-Deck va en la PSRAM, auth.cpp.)

enum ResultadoClave : uint8_t { CLAVE_MAL = 0, CLAVE_OK, CLAVE_COACCION };

// Cabecera nueva: sales nuevas del TRNG y verificador de coacción aleatorio (sin código).
bool cab_nueva(CabeceraClaves *c, uint32_t iteraciones);
// K = PBKDF2(secreto, sal, N). LENTO (~2-3 s con el N calibrado): en la tarea de fondo.
bool cab_derivar(const CabeceraClaves &c, const uint8_t sal[SAL_TAM], const void *secreto, size_t n,
                 uint8_t k[CLAVE_TAM]);
bool cab_envolver_maestra(CabeceraClaves *c, const uint8_t k_m[CLAVE_TAM], const uint8_t dek[CLAVE_TAM]);
bool cab_envolver_recuperacion(CabeceraClaves *c, const uint8_t k_r[CLAVE_TAM], const uint8_t dek[CLAVE_TAM]);
// Un intento de entrada: K = PBKDF2(entrada, sal_m, N) calculada UNA vez. Si desenvuelve
// la DEK -> CLAVE_OK; si HMAC(K, "coaccion") coincide (tiempo constante) -> CLAVE_COACCION.
// Las dos comprobaciones se hacen siempre, para no delatar si hay código de coacción.
ResultadoClave cab_abrir(const CabeceraClaves &c, const uint8_t k[CLAVE_TAM], uint8_t dek[CLAVE_TAM]);
bool cab_abrir_recuperacion(const CabeceraClaves &c, const uint8_t k_r[CLAVE_TAM], uint8_t dek[CLAVE_TAM]);
// Cambio de contraseña: sal maestra nueva. La coacción queda desactivada (depende de la
// sal): hay que volver a pedir el código o dejarla así.
bool cab_nueva_sal_maestra(CabeceraClaves *c);
bool cab_nueva_sal_recuperacion(CabeceraClaves *c);
bool cab_poner_coaccion(CabeceraClaves *c, const uint8_t k_coaccion[CLAVE_TAM]);   // k con sal_m
bool cab_quitar_coaccion(CabeceraClaves *c);
// Pregunta i: texto + sal nueva; luego hash = cab_derivar(c, c.pregunta[i].sal, respuesta).
bool cab_preparar_pregunta(CabeceraClaves *c, uint8_t i, const char *texto);
void cab_fijar_respuesta(CabeceraClaves *c, uint8_t i, const uint8_t hash[HASH_TAM]);
bool cab_comprobar_respuesta(const CabeceraClaves &c, uint8_t i, const uint8_t hash[HASH_TAM]);
void cab_poner_mac(CabeceraClaves *c, const uint8_t mac[6]);
// --- Par X25519 de las grabaciones (V8, versión 2) ---
inline bool cab_tiene_x25519(const CabeceraClaves &c) { return c.version >= CAB_VERSION_X25519; }
// Par nuevo (privada del TRNG), envuelto con la DEK; la cabecera pasa a la versión 2. Para guardarla, cab_guardar.
bool cab_poner_x25519(CabeceraClaves *c, const uint8_t dek[CLAVE_TAM]);
// La privada (desenvuelta con la DEK). false (y 'priv' a cero) si no hay par, si no desenvuelve o, con 'comprobar',
// si no corresponde a la pública de la cabecera. Sin 'comprobar' se ahorra un X25519 (~170 ms en el T-Deck): la
// etiqueta GCM ya autentica la privada junto con la pública (van en la AAD), y al entrar se comprueba entera.
bool cab_x25519_privada(const CabeceraClaves &c, const uint8_t dek[CLAVE_TAM], uint8_t priv[X25519_TAM],
                        bool comprobar = true);
size_t cab_tam(const CabeceraClaves &c);   // 904 (v1) o 996 (v2)

// Bytes <-> estructura. Serializar calcula el HMAC (con la DEK) y la suma SHA-256; escribe cab_tam(*c) bytes.
bool cab_serializar(CabeceraClaves *c, const uint8_t dek[CLAVE_TAM], uint8_t out[CAB_TAM_MAX]);
bool cab_desde_bytes(const uint8_t *b, size_t n, CabeceraClaves *c);   // suma, magia, versión (1 o 2) y tamaño
bool cab_comprobar_hmac(const CabeceraClaves &c, const uint8_t dek[CLAVE_TAM]);

// En la tarjeta: principal + copia, cada una con escritura atómica.
bool cab_guardar(const char *dir, CabeceraClaves *c, const uint8_t dek[CLAVE_TAM]);

// --- La versión del formato (V8; pedido tras volver de la V8 a la V7) -----------------------------------------------
// Una versión de Bóveda que encuentra una bóveda de otra más nueva lo dice claramente y no ofrece «Empezar de cero»
// (la V7 decía «falta la cabecera de claves o está dañada»). Dos pistas, que se leen SIN la contraseña:
//  - El byte de versión de la cabecera de claves (tras la magia): la versión que pone, aunque esta no la conozca
//    (0 si no hay cabecera o no es de Bóveda).
//  - /carpeta_segura/formato.txt (texto, no es secreto): la versión de la cabecera y de la base de datos que escribió
//    la última versión que la abrió, por si una versión futura cambia hasta el nombre de los archivos.
#define CAB_VERSION_MAX   CAB_VERSION_X25519   // la más nueva que abre esta versión
#define ARCHIVO_FORMATO   "formato.txt"
#define FORMATO_TAM_MAX   256
uint8_t cab_version_en_tarjeta(const char *dir);
bool formato_leer(const char *dir, uint8_t *cab, uint8_t *datos);        // false si no está o no se entiende
bool formato_guardar(const char *dir, uint8_t cab, uint8_t datos);       // solo escribe si cambia
// El texto de formato.txt y su lectura (sin la tarjeta: también las pruebas).
size_t formato_texto(uint8_t cab, uint8_t datos, char *out, size_t n);
bool formato_entender(const char *txt, size_t n, uint8_t *cab, uint8_t *datos);
// 'origen': 0 = principal, 1 = se usó la copia (y se reparó la principal).
bool cab_cargar(const char *dir, CabeceraClaves *c, uint8_t *origen);
// Autodestrucción/coacción: sobrescribe con el TRNG la cabecera, su copia y sus .tmp, y las borra.
bool cab_destruir(const char *dir);

// --- Contenedor de datos cifrados ------------------------------------------------------
#define CONT_CAB  56
#define CONT_MAX  (8u * 1024u * 1024u)
// CONT_GRABACION (0.7.8): audio de la grabadora, cifrado en flujo (modo 1, flujo.h).
// CONT_GRAB_INFO (V8): nombre y fecha de una grabación rápida (rapidas.h), cifrado en flujo con la clave pública.
enum TipoContenedor : uint8_t { CONT_BASE_DATOS = 1, CONT_INDICE = 2, CONT_ARCHIVO = 3, CONT_GRABACION = 4, CONT_GRAB_INFO = 5,
                                CONT_PRUEBA = 0x50 };

size_t cont_tam(size_t n_claro);   // cabecera + datos + etiqueta
bool cont_cifrar(const uint8_t dek[CLAVE_TAM], uint8_t tipo, const void *claro, size_t n, uint8_t *out);
bool cont_info(const uint8_t *in, size_t n, uint8_t *tipo, size_t *n_claro);
// false si está dañado, es de otra bóveda o se ha manipulado (y 'claro' queda a cero).
bool cont_descifrar(const uint8_t dek[CLAVE_TAM], const uint8_t *in, size_t n, uint8_t *tipo,
                    uint8_t *claro, size_t *n_claro);

// Guardar/cargar con escritura atómica + 3 copias en backup/.
bool datos_guardar(const char *ruta, const uint8_t dek[CLAVE_TAM], uint8_t tipo, const void *claro, size_t n);
// Igual, con 'copias' copias de seguridad (0..SS_MAX_COPIAS). Los archivos subidos por Transferir (Fase 7)
// no cambian una vez guardados: van sin copias (su índice, en la base de datos, sí las tiene).
bool datos_guardar_copias(const char *ruta, const uint8_t dek[CLAVE_TAM], uint8_t tipo, const void *claro, size_t n,
                          uint8_t copias);
// Devuelve los datos descifrados (malloc: bórralos con cripto_borrar y libéralos con free).
// 'origen' como en ss_leer_verificado (0 = el archivo; 1 = .tmp; 2.. = copia 1..).
uint8_t *datos_cargar(const char *ruta, const uint8_t dek[CLAVE_TAM], size_t *n, uint8_t *tipo, uint8_t *origen);
