// utf8.h — Texto UTF-8 seguro para LVGL.
//
// LVGL da por hecho que todo texto es UTF-8 válido. Si no lo es, algunas
// operaciones (p. ej. borrar un carácter) calculan mal la longitud y escriben
// fuera del texto: el T-Deck se cuelga. Por eso:
//   - el teclado entrega siempre UTF-8 válido (utf8_empaquetar_lvgl);
//   - todo texto que llegue de fuera (SD, CSV, red, USB) pasa por utf8_sanear()
//     antes de mostrarse o editarse.
//
// Sin dependencias de Arduino ni de LVGL: se prueba también en la Raspberry Pi
// (pruebas/prueba_utf8.sh).
#pragma once
#include <stddef.h>
#include <stdint.h>

// Escribe en `out` los bytes UTF-8 del código Unicode `cp`.
// Devuelve cuántos bytes (1..4), o 0 si `cp` no es un carácter válido.
uint8_t utf8_codificar(uint32_t cp, char out[4]);

// Valor que espera lv_textarea_add_char(): los bytes UTF-8 del carácter en el
// orden en que van en memoria (el primero en el byte bajo). Ej.: ñ (U+00F1,
// UTF-8 C3 B1) -> 0x0000B1C3. Devuelve 0 si `cp` no es válido.
uint32_t utf8_empaquetar_lvgl(uint32_t cp);

// Longitud (1..4) de la secuencia UTF-8 válida que empieza en `s`,
// o 0 si ahí hay un byte inválido o el fin del texto.
uint8_t utf8_secuencia(const char *s);

// ¿Es todo el texto UTF-8 válido? (estricto: sin secuencias cortadas,
// sobrelargas, sustitutos UTF-16 ni códigos por encima de U+10FFFF)
bool utf8_valido(const char *s);

// Repara el texto en su sitio: cada byte inválido pasa a ser '?'.
// Nunca alarga el texto. Devuelve cuántos bytes se han reparado.
size_t utf8_sanear(char *s);

// Número de caracteres de un texto válido.
size_t utf8_longitud(const char *s);
