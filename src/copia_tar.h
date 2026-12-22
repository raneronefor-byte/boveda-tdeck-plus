// copia_tar.h — «Descargar copia de seguridad» de Transferir (V9).
// Toda la carpeta de la bóveda en un solo .tar, cifrada tal cual está (nada se descifra), leída de la microSD por
// trozos mientras se envía: nunca entera en la memoria. Al final, MANIFIESTO.txt con el tamaño y el SHA-256 de cada
// archivo, para saber si llegó entera.
//  - Dentro del .tar, cada archivo va como carpeta_segura/<ruta>: se puede descomprimir en la raíz de la microSD
//    para recuperar la bóveda. El MANIFIESTO va fuera de esa carpeta.
//  - «Sin grabaciones»: sin grabaciones/ ni rapidas/ (más rápida).
//  - No entran: los .tmp (guardados a medias), prueba_diag/ (Diagnóstico), borrando/ (lo apartado tras la coacción)
//    ni lo que diga 'excluir' (la grabación en marcha).
// Sin Arduino: la Raspberry lo prueba (pruebas/prueba_copia.sh) y el lector (7.7) abre el .tar tal cual.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "textos.h"

#define COPIA_MANIFIESTO   NO_T("MANIFIESTO.txt")
#define COPIA_PREFIJO      NO_T("carpeta_segura/")

struct CopiaTar;
// 'dir': la carpeta de la bóveda; 'excluir' (opcional): true para no meter esa ruta (relativa a 'dir'); 'fecha':
// hora Unix para el .tar (0 = no se sabe). nullptr si no hay memoria o la carpeta no se puede leer.
CopiaTar *copia_tar_abrir(const char *dir, bool sin_grabaciones, bool (*excluir)(const char *rel), uint32_t fecha);
// El siguiente trozo (0 = fin). '*error': un archivo no se pudo leer entero (la descarga se corta).
size_t copia_tar_trozo(CopiaTar *c, const uint8_t **datos, bool *error);
void copia_tar_cerrar(CopiaTar *c);
uint32_t copia_tar_archivos(const CopiaTar *c);   // cuántos archivos lleva
uint64_t copia_tar_bytes(const CopiaTar *c);      // lo que mide el .tar entero
