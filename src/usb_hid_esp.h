// usb_hid_esp.h — El teclado USB de verdad (V3 = v0.7.12) y, desde la V6, el ratón. Solo en el T-Deck (Arduino).
// Por el cable USB, el T-Deck es SOLO un teclado y un ratón (HID, una sola interfaz): ni puerto serie, ni pendrive,
// ni DFU, ni WebUSB. Así el ordenador no puede reiniciarlo ni ponerlo en modo descarga (con el puerto serie de la
// v0.7.11 sí podía). El ratón solo se mueve con la pantalla de «Teclado y ratón» abierta.
// El modo USB se elige al compilar (platformio.ini: ARDUINO_USB_CDC_ON_BOOT=0; boards/T-Deck-Plus.json:
// ARDUINO_USB_MODE=0) y aquí solo se encienden el teclado y el ratón. Nada de esto toca un eFuse.
// La RAM interna que usa (las tareas «usbd» y de eventos del USB) es la misma que ya usaba el puerto serie de
// antes, más unos 100 B fijos por la descripción del ratón (V6): Diagnóstico → Memoria lo comprueba.
#pragma once
#include <stdint.h>
#include "teclado_raton.h"
#include "teclado_usb.h"

void usb_hid_iniciar();              // LO PRIMERO de setup(): el USB, solo como teclado y ratón
bool usb_hid_iniciado();
bool usb_hid_conectado();            // enchufado a un ordenador que lo ha reconocido (y no dormido)
int8_t usb_hid_bloq_mayus();         // luz del Bloq Mayús del ordenador: 1, 0 o -1 (aún no lo ha dicho)
const SalidaUsb &usb_hid_salida();   // el «ordenador» de verdad, para el escritor (teclado_usb.h): nunca Intro
// «Teclado y ratón» (V6): el envío «libre» (cualquier tecla, también Intro, y el ratón). Solo funciona entre
// usb_hid_libre(true) y usb_hid_libre(false), que solo llama esa pantalla (prueba_teclado_raton.sh lo comprueba).
void usb_hid_libre(bool si);
bool usb_hid_libre_activo();
bool usb_hid_hay_raton();             // el ratón se apuntó al encender el USB (había PSRAM para él)
const SalidaHid &usb_hid_salida_libre();

// Para Diagnóstico («Teclado USB»): lo que el T-Deck le dice al ordenador que es.
struct InfoUsb {
    uint16_t vid = 0, pid = 0, bcd = 0;
    uint8_t clase = 0xFF;          // clase del dispositivo (0 = la dice cada interfaz)
    uint8_t interfaces = 0;        // interfaces del descriptor de configuración
    uint8_t hid = 0;               // de ellas, de teclado/HID (clase 0x03)
    // Lo que hay dentro de la interfaz HID (V6): las colecciones de la descripción de informes.
    uint8_t teclados = 0;          // de teclado (Generic Desktop / Keyboard)
    uint8_t ratones = 0;           // de ratón (Generic Desktop / Mouse)
    uint8_t otras = 0;             // cualquier otra cosa (no debe haber)
    bool iad = false;              // hay un descriptor IAD (de varias funciones juntas)
    char serie[24] = "";           // número de serie
    bool serie_es_mac = false;     // el número de serie es la MAC (no debe)
    bool descarga_forzada = false; // el bit de «arrancar en modo descarga» está puesto (no debe)
    bool phy_teclado = false;      // los cables USB del chip van a nuestro teclado (TinyUSB), no al USB de fábrica
};
bool usb_hid_info(InfoUsb *out);    // false si el USB no se pudo encender
