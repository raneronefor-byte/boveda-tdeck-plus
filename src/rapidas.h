// rapidas.h — Grabaciones rápidas (V8): las que se hacen desde la pantalla de la contraseña, sin la
// DEK. Van en /carpeta_segura/rapidas/, cifradas con la clave pública de la bóveda (flujo.h, modo 2):
//   <id>.bvg  el audio (como las de la Grabadora)
//   <id>.bvi  el nombre y la fecha: un archivo en flujo de un solo bloque, tipo CONT_GRAB_INFO, cifrado igual
//             (sin la DEK no se puede tocar el índice de la base de datos)
// Al entrar con la contraseña pasan a la lista de la Grabadora (ui_grabadora.cpp) y salen de aquí.
// Sin entrar, como mucho RAP_MAX_N grabaciones o RAP_MAX_S segundos en total, lo que llegue antes.
// Sin Arduino: se prueba en la Raspberry Pi (pruebas/prueba_grabadora.sh).
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "crypto.h"
#include "storage_seguro.h"

#define RAP_CARPETA     CARPETA_SEGURA "/rapidas"
#define RAP_MAX_N       10u
#define RAP_MAX_S       7200u   // 2 horas en total
#define RAP_FID         16      // cifras hexadecimales del nombre (64 bits al azar, como BD_ARCH_FID)
#define RAP_NOMBRE_MAX  64      // bytes UTF-8 del nombre con el 0 final

// Las rutas del audio y del archivo de nombre y fecha de la grabación 'fid'.
bool rap_rutas(const char *carpeta, const char *fid, char *audio, char *info, size_t n);

// Cuántas hay y cuánto audio suman (por el tamaño de los archivos: no hace falta abrirlas).
struct RapCuenta {
    uint32_t n;
    uint64_t bytes_audio;
};
bool rap_contar(const char *carpeta, RapCuenta *c);
// Bytes de audio que aún se pueden grabar sin entrar (0 = ya no: 10 grabaciones o 2 horas).
uint64_t rap_queda(const RapCuenta &c);

// Las grabaciones de la carpeta (las que tienen audio o nombre), hasta 'max'. Devuelve cuántas.
int rap_listar(const char *carpeta, char (*fids)[RAP_FID + 1], int max);

// El archivo de nombre y fecha ('fecha' = segundos Unix, 0 = sin hora fiable).
bool rap_info_escribir(const char *ruta, const uint8_t pub[X25519_TAM], uint32_t fecha, const char *nombre);
// Lo lee con la DEK (flujo_abrir con la ayuda de flujo.h). false si no está, está dañado o es de otra bóveda.
bool rap_info_leer(const char *ruta, const uint8_t dek[CLAVE_TAM], uint32_t *fecha, char *nombre, size_t n);
