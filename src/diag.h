// diag.h — Motivo del último reinicio y registro del último fallo.
//
// El usuario no ve el puerto serie (el T-Deck no va conectado a la Pi), así que:
//  - al arrancar se muestra unos segundos el motivo del último reinicio;
//  - si el programa falla, el manejador de fallos del ESP-IDF (envuelto con
//    -Wl,--wrap=esp_panic_handler) guarda en la memoria RTC, que sobrevive al
//    reinicio, el tipo de fallo, la dirección del código y la cadena de llamadas;
//  - al arrancar, ese registro se copia a la NVS (namespace "boveda") para
//    poder verlo en Diagnóstico aunque se apague el aparato.
// Con las direcciones y el firmware.elf guardado, en la Pi se sabe la línea exacta
// (xtensa-esp32s3-elf-addr2line). NO se guarda nada del usuario: ni teclas ni textos.
#pragma once
#include <stdint.h>

enum GravedadReinicio : uint8_t {
    REINICIO_NORMAL = 0,   // encendido, arranque desde Launcher...
    REINICIO_AVISO,        // motivo raro pero no un fallo
    REINICIO_FALLO,        // fallo del programa, bloqueo o caída de tensión
};

struct InfoFallo {
    uint32_t motivo_hw;        // esp_reset_reason_t del arranque en que se detectó
    uint32_t con_detalle;      // 1 = el manejador de fallos guardó los datos de abajo
    uint32_t tipo;             // panic_exception_t
    uint32_t nucleo;
    uint32_t pc;               // instrucción que falló
    uint32_t pila[4];          // cadena de llamadas (de dentro hacia fuera)
    char motivo[32];           // p. ej. "LoadProhibited"
    uint32_t pantalla;         // pantalla que estaba abierta
    uint32_t segundos;         // tiempo encendido hasta el fallo
    uint32_t fallos_seguidos;
    uint8_t elf[4];            // primeros bytes del SHA-256 del firmware.elf de ESA compilación
};

void diag_iniciar();                       // lo primero de setup()
void diag_marcar_pantalla(uint8_t id);     // qué pantalla está abierta (no es sensible)
void diag_tick();                          // llamar a menudo: tiempo encendido y memoria libre

// Desde la v0.4.3, para el registro de la microSD (registro.h): qué prueba de Diagnóstico
// está en marcha (nullptr = ninguna) y la memoria libre de cada segundo. Si el chip se
// reinicia por un fallo, al arrancar se sabe qué se estaba probando y cuánta memoria quedaba.
void diag_marcar_prueba(const char *nombre);
struct DiagAnterior {
    char prueba[64];       // "" si no había ninguna prueba en marcha
    bool hay_memoria;
    uint32_t interna;      // RAM interna libre (bytes), como mucho 1 s antes del fallo
    uint32_t dma_bloque;   // su bloque más grande que sirve al DMA
    uint32_t psram;        // PSRAM libre (bytes)
};
bool diag_anterior(DiagAnterior *out);     // false si el arranque anterior no dejó nada

GravedadReinicio diag_gravedad();
const char *diag_motivo();                 // motivo del reinicio actual, en español
bool diag_reinicio_por_usb();              // lo reinició un ordenador por el USB de fábrica del chip (V3)
bool diag_fallo_actual(InfoFallo *out);    // fallo detectado en ESTE arranque
bool diag_fallo_guardado(InfoFallo *out);  // último fallo guardado en la NVS
void diag_borrar_fallo_guardado();
const char *diag_tipo_fallo(uint32_t tipo);
void diag_elf_actual(uint8_t out[4]);      // SHA-256 (4 primeros bytes) del firmware en marcha
