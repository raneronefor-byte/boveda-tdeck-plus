// flujo.h — Cifrado en flujo de archivos grandes, al estilo STREAM (como el streaming
// AES-GCM-HKDF de Tink). Lo usa la grabadora (6.2.10) y lo usará la Bóveda USB (7.2).
//
// El archivo es la cabecera de 56 bytes del contenedor de boveda.h, con modo = 1, y detrás los bloques:
//   0 "BVDA" · 4 versión 1 · 5 tipo · 6 modo 1 (flujo) · 7 reservado (0)
//   8 sal (32 B, del TRNG) · 40 prefijo del nonce (7 B, del TRNG) · 47 cinco ceros · 52 tamaño del bloque (4 B)
// subclave = HKDF-SHA256(DEK, sal, "BVDA v1 flujo")   (otra "info" que la del contenedor de un bloque)
// bloque i = AES-256-GCM(subclave, nonce = prefijo (7 B) ‖ i (4 B, big-endian) ‖ marca (1 B), AAD = cabecera)
//            + su etiqueta (16 B).
//   - Los bloques intermedios llevan FLUJO_BLOQUE bytes exactos y la marca 0.
//   - El último lleva de 0 a FLUJO_BLOQUE - 1 bytes y la marca 1. Siempre hay uno (puede ir vacío).
//   - Marca 2: el último bloque, vacío, con el que se cierra una grabación cortada por un corte de luz (la
//     única excepción a «no se pueden truncar»). Así nunca coincide con el nonce de un último
//     bloque normal que se quedase a medio escribir.
// Modo 2 (V8): con clave pública (X25519, RFC 7748), para grabar sin la DEK (la bóveda puede estar bloqueada):
//   6 modo 2 · 8 la pública efímera (32 B, en el sitio de la sal) · lo demás, igual.
//   secreto = X25519(efímera privada, pública de la bóveda) = X25519(privada de la bóveda, efímera pública)
//   subclave = HKDF-SHA256(secreto, sal = pública efímera ‖ pública de la bóveda, "BVDA v1 flujo x25519")
//   La efímera es nueva en cada archivo (del TRNG) y su privada y el secreto se borran en cuanto sale la subclave.
//   Abrirlo pide la privada de la bóveda, que va envuelta con la DEK en la cabecera de claves (boveda.h).
// Ningún nonce se repite: cada archivo tiene su sal (y por tanto su subclave) y cada bloque su número y marca.
// No se pueden reordenar, cambiar de archivo, quitar ni añadir bloques: el número va en el nonce, la cabecera
// en la AAD, y solo el último descifra con la marca 1 (si se corta el final, el que queda último no descifra).
//
// Sin Arduino: se prueba en la Raspberry Pi (pruebas/prueba_grabadora.sh).
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "boveda.h"
#include "crypto.h"

#define FLUJO_BLOQUE     8192u                       // bytes de claro por bloque
#define FLUJO_BLOQUE_CIF (FLUJO_BLOQUE + TAG_TAM)    // en la tarjeta
#define FLUJO_MAX_BLOQUES 0x40000u                   // 2 GB: mucho más de lo que hace falta

enum ModoFlujo : uint8_t { FLUJO_MODO_DEK = 1, FLUJO_MODO_PUBLICA = 2 };
enum MarcaFlujo : uint8_t { FLUJO_SIGUE = 0, FLUJO_ULTIMO = 1, FLUJO_CERRADO_TRAS_CORTE = 2 };

struct Flujo {
    uint8_t k[CLAVE_TAM];    // subclave del archivo (se borra con flujo_borrar)
    uint8_t cab[CONT_CAB];   // cabecera (va en la AAD de cada bloque)
    uint32_t bloque;         // el siguiente que se cifra
    bool cerrado;            // ya se cifró el último
};

// Archivo nuevo: sal y prefijo nuevos del TRNG. 'f->cab' es lo primero que se escribe en la tarjeta.
bool flujo_nuevo(Flujo *f, const uint8_t dek[CLAVE_TAM], uint8_t tipo);
// Archivo nuevo con la clave pública de la bóveda (modo 2): no hace falta la DEK.
bool flujo_nuevo_publica(Flujo *f, const uint8_t pub[X25519_TAM], uint8_t tipo);
// Abre la cabecera de un archivo que ya existe (false si no es un archivo en flujo válido). 'tipo' opcional.
// Modo 1, con la DEK. Modo 2, con la privada que corresponde a esa DEK (la da quien se apuntó con
// flujo_fijar_privada; sin él, false).
bool flujo_abrir(Flujo *f, const uint8_t dek[CLAVE_TAM], const uint8_t cab[CONT_CAB], uint8_t *tipo);
// Igual, pero si 'memo' (opcional) es ESE archivo (la misma cabecera), se usa su subclave sin calcular nada: abrir una
// grabación con clave pública cuesta un X25519 (~170 ms en el T-Deck), y así se calcula una sola vez, al abrir su
// pantalla, y no cada vez que empieza a sonar o salta. 'memo' lo guarda quien lo pide (en la PSRAM) y lo borra.
bool flujo_abrir_memo(Flujo *f, const uint8_t dek[CLAVE_TAM], const uint8_t cab[CONT_CAB], uint8_t *tipo,
                      const Flujo *memo);
// Modo 2, con la privada y la pública de la bóveda (las pruebas y la grabación rápida).
bool flujo_abrir_privada(Flujo *f, const uint8_t priv[X25519_TAM], const uint8_t pub[X25519_TAM],
                         const uint8_t cab[CONT_CAB], uint8_t *tipo);
inline uint8_t flujo_modo(const uint8_t cab[CONT_CAB]) { return cab[6]; }
// (V8) Ayuda para abrir los archivos con clave pública (modo 2). La guarda quien la da (en el T-Deck, en la PSRAM:
// aquí solo queda un puntero fijo, sección 2).
//  - privada: saca la privada (y la pública) X25519 de la bóveda a la que pertenece una DEK (la cabecera de la
//    bóveda abierta o la de prueba). Borra 'priv' si devuelve false.
//  - recordado: un archivo que se acaba de grabar sin la DEK (la grabación rápida, para oírla justo después): si la
//    cabecera es la suya, se usa su subclave (con cualquier DEK, también nullptr). Solo abre ESE archivo.
typedef bool (*FlujoPrivada)(const uint8_t dek[CLAVE_TAM], uint8_t priv[X25519_TAM], uint8_t pub[X25519_TAM]);
struct FlujoAyuda {
    FlujoPrivada privada;
    const Flujo *recordado;
};
void flujo_fijar_ayuda(const FlujoAyuda *a);   // nullptr: ninguna
const FlujoAyuda *flujo_ayuda();               // (las pruebas la cambian un momento y la devuelven)
// Cifra el bloque siguiente: 'n' = FLUJO_BLOQUE si no es el último; < FLUJO_BLOQUE si lo es.
// 'out' recibe n + TAG_TAM bytes. Tras el último no se puede cifrar nada más.
bool flujo_cifrar(Flujo *f, const uint8_t *claro, size_t n, bool ultimo, uint8_t *out);
// Solo para cerrar una grabación cortada: el último bloque, vacío, con la marca 2 (out: TAG_TAM bytes).
bool flujo_cerrar_tras_corte(Flujo *f, uint8_t out[TAG_TAM]);
// Descifra el bloque 'i' con la marca 'marca'. 'n_cif' = bytes en la tarjeta (claro + TAG_TAM).
// false (y 'claro' a cero) si no cuadra: alterado, de otro archivo, en otro sitio o con otra marca.
bool flujo_descifrar(const Flujo *f, uint32_t i, uint8_t marca, const uint8_t *cif, size_t n_cif, uint8_t *claro);
void flujo_borrar(Flujo *f);

// Tamaño en la tarjeta de un archivo completo con 'n_claro' bytes.
uint64_t flujo_tam(uint64_t n_claro);
// Al revés: con ese tamaño, 'llenos' bloques intermedios y un último de 'resto' bytes. false si ningún archivo
// completo puede medir eso.
bool flujo_medir(uint64_t tam, uint32_t *llenos, uint32_t *resto);
// Dónde empieza el bloque 'i' en el archivo.
inline uint64_t flujo_pos(uint32_t i) { return CONT_CAB + (uint64_t)i * FLUJO_BLOQUE_CIF; }

// --- Con la tarjeta (storage_seguro) --------------------------------------------------------------------------
// Lee y descifra el bloque 'i' de un archivo completo ya medido (llenos/resto de flujo_medir). 'cif' y 'claro'
// de FLUJO_BLOQUE_CIF y FLUJO_BLOQUE bytes. 'n' = bytes de claro. Acepta el último con la marca 1 o, si va
// vacío, con la 2. false si falla la lectura o la etiqueta (entonces hay que abortar y descartar).
struct SsArchivo;
bool flujo_leer_bloque(SsArchivo *a, const Flujo *f, uint32_t i, uint32_t llenos, uint32_t resto, uint8_t *cif,
                       uint8_t *claro, size_t *n);

// Recuperar la grabación que estaba en curso al cortarse la luz (solo para las marcadas
// «grabando» en el índice cifrado):
//  - si el archivo ya estaba completo (se cortó entre cerrarlo y guardar el índice), se deja como está;
//  - si no, se comprueban sus bloques completos en orden, se recorta tras el último que descifra y se cierra
//    con un bloque final nuevo (marca 2).
enum ResultadoRecuperar : uint8_t {
    FR_COMPLETO = 0,   // ya estaba entero
    FR_CERRADO,        // cerrado con lo que había hasta el corte
    FR_NO_ESTA,        // no existe (se cortó antes de crearlo): quitar del índice
    FR_SIN_CABECERA,   // ni la cabecera llegó entera: no hay nada grabado (borrar)
    FR_DANADO,         // cabecera que no es de esta bóveda o no es de este tipo (borrar)
    FR_ERROR_SD,       // no se pudo leer o escribir: se volverá a intentar la próxima vez
};
// 'n_claro': bytes de claro que quedan. Reserva sus búferes en la PSRAM y los borra al terminar.
ResultadoRecuperar flujo_recuperar(const char *ruta, const uint8_t dek[CLAVE_TAM], uint8_t tipo, uint64_t *n_claro);
