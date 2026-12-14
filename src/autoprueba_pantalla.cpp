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
#include "textos.h"
#include "ui_interno.h"

namespace {
__attribute__((format(printf, 3, 4))) bool mal(char *d, size_t n, const char *fmt, ...)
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
        if (millis() - t0 > 10000) return mal(d, n, TXT(LA_TAREA_DE_FONDO_SIGUE_OCUPADA));
        delay(10);
    }
    return true;
}

bool b_reloj(char *d, size_t n)
{
    if (!storage_sd_lista()) return mal(d, n, TXT(NO_HAY_MICROSD_HACE_FALTA_PARA));
    uint32_t hz = 0;
    uint8_t modo = 0;
    ui_spi_pantalla(&hz, &modo);
    if (modo != SPI_MODE3 && modo != SPI_MODE2)
        return mal(d, n, TXT(LA_PANTALLA_VA_EN_MODO_SPI_SE), (unsigned)modo);
    if (!esperar_fondo(d, n)) return false;
    Sector s;
    if (!s.p) return mal(d, n, TXT(SIN_MEMORIA_PARA_LEER_UN_SECTOR));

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
    if (!leido) return mal(d, n, TXT(NO_SE_PUDO_LEER_LA_MICROSD));
    if (tras_sd != 0) return mal(d, n, TXT(TRAS_LEER_LA_MICROSD_EL_RELOJ));
    if (sin_preparar != 0)
        return mal(d, n, TXT(EL_RELOJ_YA_SUBE_SIN_PREPARAR_EL));
    if (preparado != 1) return mal(d, n, TXT(CON_EL_BUS_PREPARADO_EL_RELOJ));
    snprintf(d, n, TXT(TRAS_LA_MICROSD_RELOJ_EN_BAJO));
    return true;
}

bool b_primer_dibujo(char *d, size_t n)
{
    if (!storage_sd_lista()) return mal(d, n, TXT(NO_HAY_MICROSD_HACE_FALTA_PARA));
    if (!esperar_fondo(d, n)) return false;
    Sector s;
    if (!s.p) return mal(d, n, TXT(SIN_MEMORIA_PARA_LEER_UN_SECTOR));
    lv_obj_t *scr = lv_scr_act();
    lv_obj_invalidate(scr);
    lv_refr_now(nullptr);   // la pantalla al día antes de empezar

    bool leido;
    {
        SpiLock l;   // como al leer la bóveda
        leido = SD.readRAW(s.p, 0);
    }
    if (!leido) return mal(d, n, TXT(NO_SE_PUDO_LEER_LA_MICROSD));
    InfoBusPantalla a, b, c;
    ui_bus_info(&a);
    lv_obj_invalidate(scr);   // la pantalla entera, como al entrar en la bóveda
    lv_refr_now(nullptr);
    ui_bus_info(&b);
    lv_obj_invalidate(scr);   // otra vez, sin usar la microSD entre medias
    lv_refr_now(nullptr);
    ui_bus_info(&c);

    if (b.volcados == a.volcados) return mal(d, n, TXT(NO_SE_DIBUJO_NADA_TRAS_USAR_LA));
    if (b.preparados != a.preparados + 1)
        return mal(d, n, TXT(TRAS_LA_MICROSD_EL_BUS_SE),
                   (unsigned long)(b.preparados - a.preparados));
    if (b.volcados_al_preparar != a.volcados)
        return mal(d, n, TXT(EL_BUS_SE_PREPARO_TARDE_TRAS),
                   (unsigned long)(b.volcados_al_preparar - a.volcados));
    if (c.volcados == b.volcados) return mal(d, n, TXT(LA_SEGUNDA_VEZ_NO_SE_DIBUJO_NADA));
    if (c.preparados != b.preparados) return mal(d, n, TXT(SIN_USAR_LA_MICROSD_SE_VOLVIO_A));
    snprintf(d, n, TXT(TRAS_LA_MICROSD_BUS_PREPARADO),
             (unsigned long)(b.volcados - a.volcados), (unsigned long)(c.volcados - b.volcados));
    return true;
}
}   // namespace

const Prueba PRUEBAS_PANTALLA[] = {
    {TX_BUS_EL_RELOJ_QUEDA_LISTO_PARA_LA, 0, b_reloj},
    {TX_BUS_EL_PRIMER_DIBUJO_TRAS_LA, 0, b_primer_dibujo},
};
const size_t N_PRUEBAS_PANTALLA = sizeof(PRUEBAS_PANTALLA) / sizeof(PRUEBAS_PANTALLA[0]);
