// board.cpp — Secuencia de arranque del T-Deck Plus.
// Sigue los ejemplos oficiales de LilyGo (HelloWorld / UnitTest).
#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include "board.h"

static SemaphoreHandle_t s_spi_mutex = nullptr;
static bool s_lora_dormido = false;
// ¿Ha usado el bus alguien que no es la pantalla desde el último dibujo? (ver board.h)
static volatile bool s_usado_por_otro = true;

void board_spi_lock()
{
    if (s_spi_mutex) xSemaphoreTakeRecursive(s_spi_mutex, portMAX_DELAY);
}

void board_spi_unlock()
{
    s_usado_por_otro = true;   // aún con el cerrojo tomado
    if (s_spi_mutex) xSemaphoreGiveRecursive(s_spi_mutex);
}

void board_spi_lock_pantalla() { board_spi_lock(); }

void board_spi_unlock_pantalla()
{
    if (s_spi_mutex) xSemaphoreGiveRecursive(s_spi_mutex);
}

bool board_spi_usado_por_otro()
{
    bool r = s_usado_por_otro;
    s_usado_por_otro = false;
    return r;
}

bool board_lora_dormido() { return s_lora_dormido; }

// Duerme el SX1262 con su comando SetSleep (0x84) para que no gaste batería.
// No se usa RadioLib: solo dos bytes por SPI. Su CS se queda en HIGH después.
static void lora_dormir()
{
    pinMode(RADIO_BUSY_PIN, INPUT);
    uint32_t t0 = millis();
    while (digitalRead(RADIO_BUSY_PIN) == HIGH) {   // esperar a que esté libre
        if (millis() - t0 > 100) return;               // no responde: lo dejamos estar
        delay(1);
    }
    SpiLock l;
    SPI.beginTransaction(SPISettings(2000000, MSBFIRST, SPI_MODE0));
    digitalWrite(RADIO_CS_PIN, LOW);
    SPI.transfer(0x84);   // SetSleep
    SPI.transfer(0x00);   // arranque en frío, sin temporizador de despertar
    digitalWrite(RADIO_CS_PIN, HIGH);
    SPI.endTransaction();
    s_lora_dormido = true;
}

void board_init()
{
    // 1) Encender la alimentación de los periféricos.
    pinMode(BOARD_POWERON, OUTPUT);
    digitalWrite(BOARD_POWERON, HIGH);

    // 2) Todos los CS del bus SPI compartido en HIGH (nadie seleccionado).
    //    El de LoRa se queda en HIGH siempre: LoRa está descartado.
    pinMode(BOARD_SDCARD_CS, OUTPUT);
    pinMode(RADIO_CS_PIN, OUTPUT);
    pinMode(BOARD_TFT_CS, OUTPUT);
    digitalWrite(BOARD_SDCARD_CS, HIGH);
    digitalWrite(RADIO_CS_PIN, HIGH);
    digitalWrite(BOARD_TFT_CS, HIGH);

    s_spi_mutex = xSemaphoreCreateRecursiveMutex();

    // 3) Bus SPI compartido.
    pinMode(BOARD_SPI_MISO, INPUT_PULLUP);
    SPI.begin(BOARD_SPI_SCK, BOARD_SPI_MISO, BOARD_SPI_MOSI);

    // 4) Trackball y botón BOOT (clic de la bola).
    pinMode(BOARD_BOOT_PIN, INPUT_PULLUP);
    pinMode(BOARD_TBOX_G01, INPUT_PULLUP);
    pinMode(BOARD_TBOX_G02, INPUT_PULLUP);
    pinMode(BOARD_TBOX_G03, INPUT_PULLUP);
    pinMode(BOARD_TBOX_G04, INPUT_PULLUP);

    // 5) Bus I2C: teclado (0x55) y táctil GT911.
    Wire.begin(BOARD_I2C_SDA, BOARD_I2C_SCL);

    // 6) LoRa dormido.
    lora_dormir();
}

// El chip de retroiluminación del T-Deck tiene 16 niveles y se controla
// con pulsos en el pin (igual que en el ejemplo HelloWorld de LilyGo).
void board_set_brightness(uint8_t value)
{
    static uint8_t level = 0;
    const uint8_t steps = 16;
    if (value > steps) value = steps;
    if (value == 0) {
        digitalWrite(BOARD_BL_PIN, 0);
        delay(3);
        level = 0;
        return;
    }
    if (level == 0) {
        digitalWrite(BOARD_BL_PIN, 1);
        level = steps;
        delayMicroseconds(30);
    }
    int from = steps - level;
    int to = steps - value;
    int num = (steps + to - from) % steps;
    for (int i = 0; i < num; i++) {
        digitalWrite(BOARD_BL_PIN, 0);
        digitalWrite(BOARD_BL_PIN, 1);
    }
    level = value;
}
