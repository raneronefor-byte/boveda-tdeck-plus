// storage_seguro.h — Archivos de la bóveda en la microSD:
// escritura atómica, copias de seguridad rotativas, recuperación tras un corte de
// luz y borrados SOLO dentro de /carpeta_segura/. La tarjeta NUNCA se formatea.
//
// No depende de Arduino: usa fopen/rename/remove de la librería C, que en el
// T-Deck van a la SD montada en "/sd". Así también se prueba en la Raspberry Pi
// (pruebas/prueba_cripto.sh) con una carpeta temporal como "tarjeta".
#pragma once
#include <stddef.h>
#include <stdint.h>

#define CARPETA_SEGURA "/carpeta_segura"
#define SS_RUTA_MAX    160
#define SS_MAX_COPIAS  3

// Dónde está montada la tarjeta ("/sd" en el T-Deck; una carpeta temporal en la Pi).
// false (y sin raíz: nada funciona) si es demasiado larga.
bool ss_fijar_raiz(const char *raiz);
const char *ss_raiz();   // "" si no hay tarjeta montada (la usa también registro.cpp)
// Cerrojo del bus SPI compartido: en el T-Deck lo da storage.cpp; en la Pi no hace nada.
void ss_bloquear();
void ss_desbloquear();

// Todas las rutas son de la tarjeta ("/carpeta_segura/...") y deben estar DENTRO de
// /carpeta_segura: fuera de ella estas funciones no leen, no escriben y no borran.
bool ss_ruta_valida(const char *ruta);
bool ss_existe(const char *ruta);
bool ss_es_carpeta(const char *ruta);
long ss_tamano(const char *ruta);                  // -1 si no existe
bool ss_crear_carpeta(const char *ruta);           // también las de encima
// Lee el archivo entero (malloc: libéralo con free). nullptr si no existe o pasa de 'max'.
uint8_t *ss_leer(const char *ruta, size_t *n, size_t max);

typedef bool (*SsVerificar)(const uint8_t *datos, size_t n, void *ctx);

// Escritura atómica: escribe 'ruta.tmp', lo cierra, lo vuelve a leer y
// comprueba que es idéntico y que 'verificar' lo acepta (p. ej. que descifra). Solo
// entonces pasa la versión anterior a backup/ (rotando 'copias' versiones: .1 es la más
// reciente) y renombra el .tmp. Un corte de luz en cualquier momento deja una versión buena.
bool ss_escribir_atomico(const char *ruta, const void *datos, size_t n,
                         SsVerificar verificar, void *ctx, uint8_t copias);

// Lee 'ruta' comprobándola con 'verificar'. Si falta o está dañada, prueba 'ruta.tmp'
// (corte justo al guardar) y luego las copias de backup/; si una vale, la restaura.
enum SsOrigen : uint8_t { SS_ARCHIVO = 0, SS_TEMPORAL = 1, SS_COPIA_1 = 2 };   // copia i = 1 + i
uint8_t *ss_leer_verificado(const char *ruta, size_t *n, size_t max, SsVerificar verificar,
                            void *ctx, uint8_t copias, uint8_t *origen);

bool ss_borrar(const char *ruta);                  // un archivo
// Una carpeta con todo su contenido (true si ya no existía). Suelta el bus SPI entre
// archivo y archivo: se puede llamar desde la tarea de fondo sin congelar la pantalla.
bool ss_borrar_arbol(const char *ruta);
bool ss_borrar_carpeta_vacia(const char *ruta);    // solo si está vacía
// Entradas de la carpeta sin contar las de 'ignorar' (-1 si no existe o no se puede leer).
int ss_contar_entradas(const char *ruta, const char *const *ignorar, size_t n_ignorar);
// Mueve todo lo que hay en la carpeta 'ruta' (menos 'destino') a 'ruta/destino', que se
// crea si no existe. Es casi instantáneo (solo renombra): después se borra 'ruta/destino'
// con ss_borrar_arbol(), p. ej. en segundo plano tras la coacción.
bool ss_apartar(const char *ruta, const char *destino);
// Sobrescribe el archivo entero con datos del TRNG y lo sincroniza.
// Si el TRNG no respondiese, lo sobrescribe con ceros (la clave envuelta desaparece igual).
bool ss_sobrescribir_aleatorio(const char *ruta);

// Rutas auxiliares: 'ruta.tmp' y la copia i (1..3): <carpeta>/backup/<nombre>.<i>
bool ss_ruta_tmp(const char *ruta, char *out, size_t n);
bool ss_ruta_copia(const char *ruta, uint8_t i, char *out, size_t n);
