// csv_import.h — Importar las contraseñas exportadas de Google.
//
// Se detecta por la cabecera: name,url,username,password (y a veces note), en cualquier orden y sin
// distinguir mayúsculas. Parser CSV de verdad (RFC 4180): comillas, "" dentro de comillas, comas y saltos
// de línea dentro de los campos, finales de línea \r\n o \n, y la marca BOM del principio.
// Se agrupa por web igual que el gestor de contraseñas (bd_sitio): varios usuarios por web y sin
// duplicados (misma web y mismo usuario, como bd_duplicada):
//  - si ya está con la MISMA contraseña, se salta («repetida»);
//  - si ya está con OTRA contraseña, NO se toca nada («distinta»): se avisa para revisarla a mano (así
//    nunca se pisa una contraseña más nueva con una vieja de Google).
// Las nuevas van al grupo «Google (CSV)» (ORIGEN_GOOGLE). Se compara con
// las de los DOS grupos: una que ya está en «Mías» no se añade otra vez, y volver a
// importar el CSV (con cambios) solo añade lo nuevo.
// El CSV solo vive en la RAM: quien llama lo borra (cripto_borrar) en cuanto termina.
// Sin Arduino ni LVGL: se prueba en la Raspberry Pi (pruebas/prueba_web.sh).
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "basedatos.h"

#define CSV_MAX_CAMPOS     16    // columnas que se miran por fila (las demás se ignoran)
#define CSV_MAX_AVISOS     30    // webs «distintas» o «demasiado largas» que se enseñan como mucho

struct ResumenCsv {
    bool es_google;          // false: la cabecera no es la de Google (no se ha tocado nada)
    bool roto;               // unas comillas sin cerrar: el archivo está cortado (no se ha tocado nada)
    uint32_t filas;          // filas de datos leídas (sin la cabecera ni las vacías)
    uint32_t nuevas;         // añadidas a la bóveda
    uint32_t repetidas;      // ya estaban, con la misma contraseña
    uint32_t distintas;      // ya estaban con OTRA contraseña: no se han tocado
    uint32_t vacias;         // sin web, o sin usuario ni contraseña
    uint32_t largas;         // algún campo no cabe (no se recorta una contraseña): no se han añadido
    uint32_t sin_sitio;      // no caben más contraseñas en la bóveda
};

// Un aviso para enseñar: la web y el usuario de una fila que no se añadió (distinta o demasiado larga).
struct AvisoCsv {
    bool larga;   // true = demasiado larga; false = ya estaba con otra contraseña
    Texto web, usuario;
};

// Añade a 'bd' las contraseñas del CSV (al final de bd.entradas, con ids nuevos y fecha 'ahora_unix').
// Si devuelve false (sin memoria), 'bd' queda como estaba. Las nuevas van en
// bd.entradas[n_antes..]: para deshacer, csv_deshacer(bd, n_antes, siguiente_antes).
bool csv_importar(BaseDatos &bd, const char *csv, size_t n, uint32_t ahora_unix, ResumenCsv *r,
                  VectorSeguro<AvisoCsv> *avisos);
void csv_deshacer(BaseDatos &bd, size_t n_antes, uint32_t siguiente_antes);

// --- Lector de CSV (lo usa csv_importar; público para las pruebas) -----------------------------
class LectorCsv {
public:
    LectorCsv(const char *s, size_t n);
    ~LectorCsv();
    LectorCsv(const LectorCsv &) = delete;
    LectorCsv &operator=(const LectorCsv &) = delete;
    bool memoria() const { return buf_ != nullptr; }   // false: no hubo memoria (no lee nada)
    // Lee la siguiente fila (las vacías se saltan). false al terminar o si hay unas comillas sin cerrar
    // (entonces roto() = true).
    bool fila();
    bool roto() const { return roto_; }
    size_t campos() const { return n_; }               // los de esta fila (como mucho CSV_MAX_CAMPOS)
    const char *campo(size_t i) const;                  // "" si no existe; UTF-8 ya saneado

private:
    const char *s_;
    size_t len_, pos_ = 0;
    char *buf_;                 // los campos de la fila actual, uno tras otro (memoria que se borra)
    size_t cap_;
    size_t ini_[CSV_MAX_CAMPOS];
    size_t n_ = 0;
    bool roto_ = false;
};
