// board.h — Pines del LilyGo T-Deck Plus y arranque del hardware.
// Pines copiados del repo oficial Xinyuan-LilyGO/T-Deck (examples/*/utilities.h).
// No inventar pines: si hace falta uno nuevo, sacarlo de ese archivo.
#pragma once
#include <stdint.h>

// Alimentación de periféricos: ponerlo en HIGH al arrancar.
#define BOARD_POWERON       10

#define BOARD_I2S_WS        5
#define BOARD_I2S_BCK       7
#define BOARD_I2S_DOUT      6

#define BOARD_I2C_SDA       18
#define BOARD_I2C_SCL       8

#define BOARD_BAT_ADC       4

#define BOARD_TOUCH_INT     16
#define BOARD_KEYBOARD_INT  46

// Bus SPI compartido: pantalla, microSD y LoRa.
#define BOARD_SDCARD_CS     39
#define BOARD_TFT_CS        12
#define RADIO_CS_PIN        9      // LoRa SX1262: siempre en HIGH (desactivado)

#define BOARD_TFT_DC        11
#define BOARD_TFT_BACKLIGHT 42

#define BOARD_SPI_MOSI      41
#define BOARD_SPI_MISO      38
#define BOARD_SPI_SCK       40

// Trackball (según el ejemplo UnitTest de LilyGo):
//   G02 = derecha, G01 = arriba, G04 = izquierda, G03 = abajo
#define BOARD_TBOX_G02      2
#define BOARD_TBOX_G01      3
#define BOARD_TBOX_G04      1
#define BOARD_TBOX_G03      15

#define BOARD_ES7210_MCLK   48
#define BOARD_ES7210_LRCK   21
#define BOARD_ES7210_SCK    47
#define BOARD_ES7210_DIN    14

// LoRa SX1262 (no se usa; solo para mantenerlo dormido)
#define RADIO_BUSY_PIN      13
#define RADIO_RST_PIN       17
#define RADIO_DIO1_PIN      45

// Botón BOOT = clic del trackball
#define BOARD_BOOT_PIN      0

#define BOARD_BL_PIN        42

// GPS (UART)
#define BOARD_GPS_TX_PIN    43
#define BOARD_GPS_RX_PIN    44

// Secuencia de arranque del hardware (alimentación, CS del SPI, bus SPI, I2C, LoRa dormido).
void board_init();

// Brillo de la retroiluminación: 0 (apagada) .. 16 (máximo).
void board_set_brightness(uint8_t value);

// Mutex del bus SPI compartido (pantalla + SD + LoRa). Es recursivo:
// la misma tarea puede tomarlo varias veces. Úsalo SIEMPRE alrededor de
// cualquier acceso a la pantalla o a la SD.
void board_spi_lock();
void board_spi_unlock();

// Ayuda RAII:  { SpiLock l; ...acceso a la SD... }
struct SpiLock {
    SpiLock() { board_spi_lock(); }
    ~SpiLock() { board_spi_unlock(); }
    SpiLock(const SpiLock &) = delete;
    SpiLock &operator=(const SpiLock &) = delete;
};

// La pantalla toma el mismo cerrojo con su propia función (v0.5.2). Así se sabe si otro (la SD o
// el LoRa) ha usado el bus desde el último dibujo: la pantalla va en modo SPI 3 (reloj en reposo
// en alto) y la SD en modo 0 (en bajo). Tras la SD hay que preparar el bus ANTES de seleccionar la
// pantalla (ui.cpp, ui_preparar_bus_pantalla); si no, el primer envío a la pantalla se pierde.
void board_spi_lock_pantalla();
void board_spi_unlock_pantalla();
// ¿Lo ha usado otro desde la última vez que se preguntó? Lo olvida al preguntar. Solo con el
// cerrojo tomado. Al arrancar dice que sí (no se sabe cómo dejó el bus quien lo usó antes).
bool board_spi_usado_por_otro();

struct SpiLockPantalla {
    SpiLockPantalla() { board_spi_lock_pantalla(); }
    ~SpiLockPantalla() { board_spi_unlock_pantalla(); }
    SpiLockPantalla(const SpiLockPantalla &) = delete;
    SpiLockPantalla &operator=(const SpiLockPantalla &) = delete;
};

// ¿Respondió el LoRa al comando de dormir? (solo informativo)
bool board_lora_dormido();
