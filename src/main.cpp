// main.cpp — Bóveda — firmware para LilyGO T-Deck Plus
// Fase 1: hardware e interfaz base (LVGL en español, teclado, trackball, táctil,
// swipe, SD con mutex, GPS + hora local, pantalla principal y menús vacíos).
// Fase 2: criptografía (TRNG, PBKDF2 calibrado, AES-256-GCM, HKDF, formato de la
// bóveda, escritura atómica y copias) y sus pruebas en Configuración → Diagnóstico.
// Fase 3: autenticación (asistente inicial, login con contador en la NVS y retrasos,
// recuperación, autodestrucción, coacción, vinculación y bloqueo automático): auth.cpp
// y ui_auth.cpp. Pantalla principal en 3 columnas con el botón Utilidades.
// Fase 4: Notas y Contraseñas (basedatos.cpp + ui_bd.cpp): base de datos JSON cifrada en la
// microSD, listas en orden alfabético con búsqueda y «¿Guardar o descartar cambios?».
// v0.4.3: la memoria de LVGL va a la PSRAM (la RAM interna, para el cifrado por DMA) y
// registro de diagnóstico en la microSD (/boveda_diagnostico/, registro.h).
// Sin Bluetooth, sin LoRa (dormido) y sin Wi-Fi.
#include <Arduino.h>
#include "bateria.h"
#include "board.h"
#include "ajustes.h"
#include "crypto.h"
#include "diag.h"
#include "errores.h"
#include "gps.h"
#include "idioma.h"
#include "registro.h"
#include "storage.h"
#include "ui.h"
#include "usb_hid_esp.h"

// Pila de loop(): 16 KB en vez de 8 KB. La interfaz llama a la criptografía y a la SD
// (FatFs con nombres largos usa la pila), y así sobra margen. Arduino la deja cambiar
// definiendo esta función (en el núcleo está como "weak").
size_t getArduinoLoopTaskStackSize(void) { return 16 * 1024; }

void setup()
{
    // El USB, lo primero (V3): SOLO como teclado. Desde aquí, el USB de fábrica del chip (puerto
    // serie y JTAG, con el que un ordenador puede reiniciarlo o ponerlo en modo descarga) ya no está en el cable.
    usb_hid_iniciar();
    diag_iniciar();                          // motivo del último reinicio (no cambia por encender el USB)
    err_iniciar();                           // apuntar cada reserva de memoria fallida (v0.4.3)
    board_init();                            // alimentación de periféricos y bus SPI
    // El idioma (V4), antes de encender la pantalla: el arranque ya sale en el idioma elegido (sin elegir,
    // en español). Solo lee una clave de la NVS.
    ajustes_cargar_idioma();
    idioma_poner(ajustes_idioma() == AJ_IDIOMA_EN ? IDIOMA_EN : IDIOMA_ES);
    // La pantalla y su luz, ya: si algo falla después, se ve el paso y el porqué (y el
    // fallo del arranque anterior) en vez de una pantalla negra (desde la v0.4.1).
    ui_arranque_iniciar();
    ui_arranque_paso(1);
    cripto_iniciar();                        // cerrojo del TRNG y tarea de fondo (PBKDF2)
    ui_arranque_paso(2);
    ajustes_cargar();
    bateria_iniciar();                       // (V9) el indicador: la NVS y la calibración de fábrica del ADC (solo se lee)
    hora_set_zona(ajustes_zona_horaria());   // por defecto Europe/Madrid
    hora_set_origen((OrigenHora)ajustes_origen_hora());   // GPS (por defecto), NTP o Manual (Fase 6)
    ui_arranque_paso(3);
    storage_iniciar();
    // Si el arranque anterior acabó en un fallo: /boveda_diagnostico/fallo_NNN.txt (antes de
    // LVGL, por si el fallo se repite más adelante en el arranque).
    registro_fallo_al_arrancar();
    ui_arranque_paso(4);
    gps_iniciar();
    ui_arranque_paso(5);
    ui_iniciar();                            // pasos 6 a 9 dentro
}

void loop()
{
    gps_loop();
    ui_loop();
    delay(5);
}
