// ui.h — Interfaz LVGL de la Bóveda (pantalla, tema y pantallas).
#pragma once
#include <stdint.h>

// Arranque de emergencia: la pantalla y su luz, lo primero (antes de LVGL), con texto del
// propio controlador. Enseña la versión y, si el arranque anterior falló, por qué (y si
// falla una y otra vez, se para 30 s para poder leerlo). Así nunca queda en negro.
void ui_arranque_iniciar();
// Paso del arranque (1..9): se ve en pantalla y se apunta en el registro de fallos.
void ui_arranque_paso(uint8_t paso);

void ui_iniciar();   // pantalla + LVGL + entradas + pantallas; muestra la principal
void ui_loop();      // atender LVGL, acciones (Atrás/Salir/Inicio) y refrescos

// El texto de un fallo guardado, igual que en la pantalla (solo direcciones del programa,
// nunca datos del usuario). Lo usa también el registro de la microSD (registro_esp.cpp).
struct InfoFallo;
void ui_texto_fallo(const InfoFallo &f, char *buf, unsigned n);
