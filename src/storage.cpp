// storage.cpp — microSD con el mutex del bus SPI.
// La tarjeta NUNCA se formatea (en ella están M5Launcher, otros firmwares y mapas).
// Las escrituras de la bóveda (atómicas, con copias) están en storage_seguro.cpp.
#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include "board.h"
#include "storage.h"
#include "storage_seguro.h"

// storage_seguro.cpp usa el mismo cerrojo del bus SPI que la pantalla.
void ss_bloquear() { board_spi_lock(); }
void ss_desbloquear() { board_spi_unlock(); }

static bool s_lista = false;
static uint32_t s_total_mb = 0;
static uint32_t s_usado_mb = 0;

bool storage_iniciar()
{
    SpiLock l;
    // Primero rápido; si la tarjeta no lo admite, a la velocidad de los ejemplos de LilyGo.
    s_lista = SD.begin(BOARD_SDCARD_CS, SPI, 20000000U, "/sd", 5, false);
    if (!s_lista) {
        SD.end();
        s_lista = SD.begin(BOARD_SDCARD_CS, SPI, 800000U, "/sd", 5, false);
    }
    if (s_lista && SD.cardType() == CARD_NONE) {
        SD.end();
        s_lista = false;
    }
    if (s_lista) {
        s_total_mb = (uint32_t)(SD.totalBytes() / (1024ULL * 1024ULL));
        s_usado_mb = (uint32_t)(SD.usedBytes() / (1024ULL * 1024ULL));
        ss_fijar_raiz("/sd");   // solo con tarjeta: sin raíz, storage_seguro no hace nada
    }
    return s_lista;
}

bool storage_sd_lista() { return s_lista; }
uint32_t storage_sd_total_mb() { return s_total_mb; }
uint32_t storage_sd_usado_mb() { return s_usado_mb; }

// Para la Grabadora (storage_seguro.h): lo que queda libre en la microSD.
bool ss_espacio_libre(uint64_t *libres)
{
    uint64_t t = 0, u = 0;
    if (!storage_sd_espacio(&t, &u) || u > t) return false;
    *libres = t - u;
    return true;
}

bool storage_sd_espacio(uint64_t *total, uint64_t *usado)
{
    if (!s_lista) return false;
    SpiLock l;
    *total = SD.totalBytes();
    *usado = SD.usedBytes();
    s_total_mb = (uint32_t)(*total / (1024ULL * 1024ULL));
    s_usado_mb = (uint32_t)(*usado / (1024ULL * 1024ULL));
    return *total > 0;
}
