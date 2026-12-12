// registro.h — Registro de diagnóstico en la microSD (desde la
// Fase 4): archivos de texto en /boveda_diagnostico/ que el usuario copia a la carpeta
// diagnostico/ del proyecto para leerlos, en vez de hacer fotos.
//   probarlo_todo_NNN.txt  cada «Probarlo todo»: versión, cada prueba con su resultado, el
//                          código de error exacto y la memoria libre antes y después.
//   fallo_NNN.txt          al arrancar tras un reinicio por un fallo (del programa, bloqueo
//                          o caída de tensión): tipo, direcciones, pantalla y prueba en marcha.
//   error_NNN.txt          un fallo grave sin reinicio (no se pudo guardar o leer la base de
//                          datos de notas y contraseñas).
// NUNCA datos del usuario: versiones, nombres de pruebas, códigos y cantidades de memoria.
// Nunca borra nada: el número sigue subiendo (hasta 999); los viejos se borran desde el PC.
// La parte de archivos y textos no depende de Arduino (pruebas/prueba_registro.sh).
#pragma once
#include <stddef.h>
#include <stdint.h>

#define DIR_REGISTRO      "/boveda_diagnostico"
#define REGISTRO_RUTA_MAX 300   // en el T-Deck, unos 45 caracteres; en la Pi la raíz es larga
#define REGISTRO_MAX_NUM  999

struct MemoriaLibre {
    uint32_t interna;          // RAM interna libre (bytes)
    uint32_t interna_bloque;   // su bloque libre más grande
    uint32_t dma_bloque;       // bloque libre más grande que sirve al DMA (AES y SHA)
    uint32_t interna_minima;   // lo menos que ha llegado a quedar desde el arranque
    uint32_t psram, psram_bloque;
};

// --- Archivos (sin Arduino) -------------------------------------------------------------------
// Crea DIR_REGISTRO/<prefijo>_NNN.txt (el siguiente número libre) con 'texto' y deja su ruta
// en 'ruta' (para registro_anadir). false sin tarjeta, con 999 archivos ya o si falla.
bool registro_nuevo(const char *prefijo, const char *texto, char *ruta, size_t n);
// Añade 'texto' al final: abre, escribe, sincroniza y cierra (aguanta un corte justo después).
// Solo escribe dentro de DIR_REGISTRO.
bool registro_anadir(const char *ruta, const char *texto);
// Nombre del archivo sin la carpeta (para enseñarlo en la pantalla).
const char *registro_nombre(const char *ruta);

// --- Textos (sin Arduino) ---------------------------------------------------------------------
// «165 432» (miles separados con un espacio, como recomienda la RAE). Devuelve buf.
const char *registro_miles(uint32_t v, char *buf, size_t n);
// «RAM interna libre 165 432 → 165 100 B (bloque mayor …; para DMA …) · PSRAM libre …».
// Sin 'despues', un solo valor. Devuelve lo escrito.
size_t registro_texto_memoria(char *buf, size_t n, const MemoriaLibre &antes, const MemoriaLibre *despues);
// Una línea por cada error técnico con número > 'desde' (errores.h), con 'sangria' delante.
size_t registro_texto_errores(char *buf, size_t n, uint32_t desde, const char *sangria);
// Copia 'txt' cambiando los símbolos de LVGL (iconos U+F000–U+F8FF, que en un archivo de texto no se ven) por
// palabras: [OK] [Intro] [borrar] [X] [<] [>] [teclado] y, los demás, [símbolo]. Nunca corta una letra por la
// mitad ni se pasa de 'n'. Devuelve lo escrito (sin el 0 del final).
size_t registro_legible(char *buf, size_t n, const char *txt);

// --- Solo en el T-Deck (registro_esp.cpp) ---------------------------------------------------------
void registro_memoria(MemoriaLibre *m);
// Cabecera común: título, versión y huella, tiempo encendido, hora (si se sabe), motivo del
// reinicio, memoria y lo que ocupa LVGL. Devuelve lo escrito.
size_t registro_cabecera(char *buf, size_t n, const char *titulo);
// Al arrancar, con la tarjeta ya montada: si el arranque anterior acabó en un fallo, fallo_NNN.txt.
void registro_fallo_al_arrancar();
// Fallo grave sin reinicio: error_NNN.txt con 'que' (texto FIJO), los errores apuntados desde
// 'err_desde' y la memoria. Como mucho 5 por arranque.
void registro_error_grave(const char *que, uint32_t err_desde);
