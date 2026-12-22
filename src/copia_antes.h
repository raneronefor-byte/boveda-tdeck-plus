// copia_antes.h — Copia antes de cambiar de formato (V9).
// Justo antes de convertir los datos a un formato nuevo (antes de escribir nada, también formato.txt), se copian los
// archivos que se van a convertir a <carpeta>/antes/: la cabecera de claves y su copia, la base de datos (con
// backup/) y formato.txt (que allí se llama formato_original.txt). El audio y los archivos no (no se convierten). El
// índice de los archivos va dentro de la base de datos. Solo la de la última conversión: una nueva sustituye a la
// anterior.
//  - antes/formato.txt (texto, no es secreto) se escribe el ÚLTIMO: sin él, la copia está a medias y no cuenta.
//    Dice de qué versión son los datos copiados («cabecera N», «datos N», «firmware X» si se sabe) y qué versión hizo
//    la copia.
//  - La copia lleva la DEK envuelta con la contraseña y el código de recuperación de entonces: al cambiar
//    cualquiera de los dos se borra (borrado seguro); la autodestrucción y la coacción destruyen su cabecera.
// Sin Arduino: la Raspberry lo prueba (pruebas/prueba_versiones.sh) con las bóvedas falsas de cada versión.
#pragma once
#include <stddef.h>
#include <stdint.h>

#define CARPETA_ANTES       "antes"
#define ANTES_FORMATO_ORIG  "formato_original.txt"

struct AntesInfo {
    uint8_t cab;            // versión de la cabecera copiada
    uint8_t datos;          // versión de la base de datos copiada (0 = no se sabe: antes de la V8)
    char firmware[16];      // la versión de Bóveda que la escribió («» = no se sabe: antes de la V8)
    char hecha_por[16];     // la versión que hizo la copia
};

// La tarjeta tiene un formato más viejo que el de esta versión (al entrar se va a convertir).
bool antes_hace_falta(const char *dir);
// Hace la copia (borra antes la anterior). false si no se pudo (y no queda ninguna a medias que cuente).
bool antes_copiar(const char *dir);
// Si hay una copia completa y qué dice.
bool antes_hay(const char *dir, AntesInfo *info);
// Pone la copia en su sitio (cada archivo con su .tmp: un corte deja una versión buena) y quita de la carpeta lo que
// la copia no tenía (formato.txt de una versión más nueva). Después borra la copia: si se vuelve a entrar con esta
// versión, convierte otra vez (y hace otra copia).
bool antes_restaurar(const char *dir);
// Borrado seguro de la copia entera.
bool antes_borrar(const char *dir);
// La cabecera de la copia, sobrescrita con el TRNG (autodestrucción y coacción: antes de borrar lo demás).
bool antes_destruir_claves(const char *dir);
// El texto de antes/formato.txt y su lectura (sin la tarjeta: también las pruebas).
size_t antes_texto(const AntesInfo &i, char *out, size_t n);
bool antes_entender(const char *txt, size_t n, AntesInfo *i);
