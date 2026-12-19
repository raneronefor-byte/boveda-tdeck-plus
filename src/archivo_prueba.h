// archivo_prueba.h — El archivo de prueba de «Escribir un .txt por USB» (6.5): el mismo que
// pruebas/escribir_txt/prueba_es.txt (pruebas/prueba_teclado_usb.sh comprueba que son iguales). Diagnóstico lo
// sube por la web de verdad y lo escribe con el ordenador de mentira. Datos FALSOS. Va en la flash.
#pragma once
#include "textos.h"

static const char ARCHIVO_PRUEBA_ES[] = NO_T(
    "Línea 01: Prueba de la Bóveda: escribir un .txt por USB.\n"
    "Línea 02: vocales con tilde: á é í ó ú Á É Í Ó Ú\n"
    "Línea 03: eñes y diéresis: ñ Ñ ü Ü (pingüino, cigüeña, España)\n"
    "Línea 04: signos: ¿Qué tal? ¡Hola! \"dobles\" 'simples'\n"
    "Línea 05: más signos: . , ; : - _ ( ) [ ] { } / \\ | @ # $ % & * + = < > ?\n"
    "Línea 06: números: 0 1 2 3 4 5 6 7 8 9 · 3,14 · 1.000 · 50 % · 1º 2ª · 10 €\n"
    "\n"
    "Línea 08: (la línea 07 está vacía a propósito)\n"
    "Línea 09:     cuatro espacios delante y dos detrás  \n"
    "Línea 10: MAYÚSCULAS Y minúsculas mezcladas: ÁrBoL CaMiÓn\n"
    "Línea 11: palabras largas: electroencefalografista, otorrinolaringólogo\n"
    "Línea 12: fin del archivo de prueba.\n");
