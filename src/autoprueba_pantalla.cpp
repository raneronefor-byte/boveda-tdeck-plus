// autoprueba_pantalla.cpp — Pruebas del bus que comparten la pantalla y la microSD (v0.5.2).
// Lo que vio el usuario en la v0.5.1: al entrar en la bóveda, la franja de arriba del menú seguía
// enseñando la pantalla anterior («5.1 · Fase 5» y algo que tapaba la nube del tiempo) hasta que
// pasaba la flechita por encima.
// La causa (ver volcar() en ui.cpp): la pantalla va en modo SPI 3 (reloj en reposo en ALTO) y la SD
// en modo 0 (en BAJO). Tras usar la SD, el reloj subía con la pantalla ya seleccionada: contaba un
// bit de más y el primer envío llegaba corrido y se perdía. Estas pruebas lo miran en el propio bus:
//  1. Tras leer la microSD el reloj queda en bajo; pedir los ajustes de la pantalla NO lo cambia
//     todavía (esa era la causa); con el bus preparado queda en alto ANTES de elegir la pantalla.
//  2. El primer dibujo tras usar la microSD prepara el bus antes de enviar nada; los siguientes no
//     (de pantalla a pantalla no hace falta).
// Solo lee el primer sector de la tarjeta (no escribe nada) y no apunta lo que contiene.
#include <Arduino.h>
#include <SD.h>
#include <SPI.h>
#include <driver/gpio.h>
#include <esp_heap_caps.h>
#include <lvgl.h>
#include <soc/gpio_periph.h>
#include <soc/io_mux_reg.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "autoprueba.h"
#include "board.h"
#include "crypto.h"
#include "storage.h"
#include "ui_interno.h"

namespace {
bool mal(char *d, size_t n, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(d, n, fmt, ap);
    va_end(ap);
    return false;
}

// Lee el nivel de verdad del pin del reloj (GPIO 40) sin cambiar su función: sigue siendo del SPI.
// Solo enciende la entrada del pin (si no lo estaba) y la deja como estaba al terminar.
struct LeerReloj {
    bool entrada_antes;
    LeerReloj()
    {
        entrada_antes = REG_GET_BIT(GPIO_PIN_MUX_REG[BOARD_SPI_SCK], FUN_IE) != 0;
        PIN_INPUT_ENABLE(GPIO_PIN_MUX_REG[BOARD_SPI_SCK]);
    }
    ~LeerReloj()
    {
        if (!entrada_antes) PIN_INPUT_DISABLE(GPIO_PIN_MUX_REG[BOARD_SPI_SCK]);
    }
    int nivel() const { return gpio_get_level((gpio_num_t)BOARD_SPI_SCK); }
};

// Un sector de la tarjeta, en la PSRAM (regla de memoria); se pone a cero al soltarlo.
struct Sector {
    uint8_t *p = (uint8_t *)heap_caps_malloc(512, MALLOC_CAP_SPIRAM);
    ~Sector()
    {
        if (!p) return;
        memset(p, 0, 512);
        heap_caps_free(p);
    }
};

// Que la tarea de fondo no use la microSD a la vez (p. ej. un guardado de una prueba anterior).
bool esperar_fondo(char *d, size_t n)
{
    uint32_t t0 = millis();
    while (cripto_ocupado()) {
        if (millis() - t0 > 10000) return mal(d, n, "la tarea de fondo sigue ocupada tras 10 s");
        delay(10);
    }
    return true;
}

bool b_reloj(char *d, size_t n)
{
    if (!storage_sd_lista()) return mal(d, n, "no hay microSD: hace falta para probarlo");
    uint32_t hz = 0;
    uint8_t modo = 0;
    ui_spi_pantalla(&hz, &modo);
    if (modo != SPI_MODE3 && modo != SPI_MODE2)
        return mal(d, n, "la pantalla va en modo SPI %u (se esperaba el 3, reloj en reposo en alto)", (unsigned)modo);
    if (!esperar_fondo(d, n)) return false;
    Sector s;
    if (!s.p) return mal(d, n, "sin memoria para leer un sector (512 B en la PSRAM)");

    bool leido = false;
    int tras_sd = -1, sin_preparar = -1, preparado = -1;
    {
        SpiLock l;   // nadie más usa el bus mientras tanto (tampoco la pantalla)
        LeerReloj r;
        leido = SD.readRAW(s.p, 0);
        tras_sd = r.nivel();
        // Lo que hace TFT_eSPI justo antes de elegir la pantalla (su CS en bajo), sin enviar nada:
        SPI.beginTransaction(SPISettings(hz, MSBFIRST, modo));
        sin_preparar = r.nivel();
        SPI.endTransaction();
        // El arreglo: un byte con nadie seleccionado, con los ajustes de la pantalla.
        ui_preparar_bus_pantalla();
        preparado = r.nivel();
    }
    if (!leido) return mal(d, n, "no se pudo leer la microSD (sector 0)");
    if (tras_sd != 0) return mal(d, n, "tras leer la microSD el reloj está en alto (se esperaba en bajo: modo 0)");
    if (sin_preparar != 0)
        return mal(d, n, "el reloj ya sube sin preparar el bus: la causa no es la que creíamos (avisa abriendo una incidencia en GitHub y adjunta este archivo)");
    if (preparado != 1) return mal(d, n, "con el bus preparado el reloj sigue en bajo: la pantalla perdería el primer envío");
    snprintf(d, n, "Tras la microSD, reloj en bajo; sin preparar seguiría en bajo al elegir la pantalla (la causa); "
                   "preparado, en alto");
    return true;
}

bool b_primer_dibujo(char *d, size_t n)
{
    if (!storage_sd_lista()) return mal(d, n, "no hay microSD: hace falta para probarlo");
    if (!esperar_fondo(d, n)) return false;
    Sector s;
    if (!s.p) return mal(d, n, "sin memoria para leer un sector (512 B en la PSRAM)");
    lv_obj_t *scr = lv_scr_act();
    lv_obj_invalidate(scr);
    lv_refr_now(nullptr);   // la pantalla al día antes de empezar

    bool leido;
    {
        SpiLock l;   // como al leer la bóveda
        leido = SD.readRAW(s.p, 0);
    }
    if (!leido) return mal(d, n, "no se pudo leer la microSD (sector 0)");
    InfoBusPantalla a, b, c;
    ui_bus_info(&a);
    lv_obj_invalidate(scr);   // la pantalla entera, como al entrar en la bóveda
    lv_refr_now(nullptr);
    ui_bus_info(&b);
    lv_obj_invalidate(scr);   // otra vez, sin usar la microSD entre medias
    lv_refr_now(nullptr);
    ui_bus_info(&c);

    if (b.volcados == a.volcados) return mal(d, n, "no se dibujó nada tras usar la microSD");
    if (b.preparados != a.preparados + 1)
        return mal(d, n, "tras la microSD el bus se preparó %lu veces (debía ser 1)",
                   (unsigned long)(b.preparados - a.preparados));
    if (b.volcados_al_preparar != a.volcados)
        return mal(d, n, "el bus se preparó tarde: tras %lu envíos a la pantalla",
                   (unsigned long)(b.volcados_al_preparar - a.volcados));
    if (c.volcados == b.volcados) return mal(d, n, "la segunda vez no se dibujó nada");
    if (c.preparados != b.preparados) return mal(d, n, "sin usar la microSD se volvió a preparar el bus (no hacía falta)");
    snprintf(d, n, "Tras la microSD, bus preparado antes del primero de %lu envíos; sin la microSD entre medias, "
                   "%lu envíos sin preparar",
             (unsigned long)(b.volcados - a.volcados), (unsigned long)(c.volcados - b.volcados));
    return true;
}
}   // namespace

const Prueba PRUEBAS_PANTALLA[] = {
    {"Bus: el reloj queda listo para la pantalla tras la microSD", 0, b_reloj},
    {"Bus: el primer dibujo tras la microSD lo prepara antes", 0, b_primer_dibujo},
};
const size_t N_PRUEBAS_PANTALLA = sizeof(PRUEBAS_PANTALLA) / sizeof(PRUEBAS_PANTALLA[0]);
