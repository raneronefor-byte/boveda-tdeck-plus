// diag.cpp — Motivo del último reinicio y registro del último fallo (ver diag.h).
#include <Arduino.h>
#include <Preferences.h>
#include <esp_attr.h>
#include <esp_heap_caps.h>
#include <esp_ota_ops.h>
#include <esp_system.h>
#include "esp_debug_helpers.h"
#include "esp_rom_sys.h"
#include "soc/reset_reasons.h"
#include "esp_private/panic_internal.h"
#include "soc/cpu.h"
#include "soc/soc_memory_types.h"
#include "xtensa/xtensa_context.h"
#include "diag.h"

#define MAGIA 0x42564431u   // "BVD1"

// Registro en la memoria RTC: no se borra al reiniciar (sí al apagar).
struct RegistroRtc {
    uint32_t magia;
    uint32_t pantalla;
    uint32_t segundos;
    uint32_t fallo;            // 1 = lo ha rellenado el manejador de fallos
    uint32_t tipo;
    uint32_t nucleo;
    uint32_t pc;
    uint32_t pila[4];
    char motivo[32];
    uint32_t fallos_seguidos;
    uint32_t suma;             // comprobación de que el registro no es basura
};
RTC_NOINIT_ATTR static RegistroRtc s_rtc;

// Desde la v0.4.3 (registro de la microSD): prueba en marcha y memoria libre de cada segundo.
// Aparte de RegistroRtc para no cambiar lo que copia el manejador de fallos.
#define MAGIA_EXTRA 0x42564432u   // "BVD2"
struct RegistroExtra {
    uint32_t magia;
    uint32_t hay_memoria, interna, dma_bloque, psram;
    char prueba[64];
    uint32_t suma;
};
RTC_NOINIT_ATTR static RegistroExtra s_rtc2;
static DiagAnterior s_anterior;
static bool s_hay_anterior = false;

static uint32_t suma_extra(const RegistroExtra *r)
{
    const uint32_t *p = (const uint32_t *)r;
    const uint32_t n = offsetof(RegistroExtra, suma) / 4;
    uint32_t h = 0x811C9DC5u;
    for (uint32_t i = 0; i < n; i++) h = (h ^ p[i]) * 0x01000193u;
    return h;
}

static uint32_t IRAM_ATTR calcular_suma(const RegistroRtc *r)
{
    const uint32_t *p = (const uint32_t *)r;
    const uint32_t n = offsetof(RegistroRtc, suma) / 4;
    uint32_t h = 0x811C9DC5u;
    for (uint32_t i = 0; i < n; i++) h = (h ^ p[i]) * 0x01000193u;
    return h;
}

// ---------------------------------------------------------------------------
// Manejador de fallos: se ejecuta cuando el programa falla, justo antes de que
// el ESP-IDF imprima el error (que nadie ve) y reinicie. Solo escribe en la RTC.
// ---------------------------------------------------------------------------
extern "C" void __real_esp_panic_handler(panic_info_t *info);

extern "C" void IRAM_ATTR __wrap_esp_panic_handler(panic_info_t *info)
{
    if (info && s_rtc.magia == MAGIA) {
        s_rtc.fallo = 1;
        s_rtc.tipo = (uint32_t)info->exception;
        s_rtc.nucleo = (uint32_t)info->core;
        s_rtc.pc = (uint32_t)info->addr;

        for (int i = 0; i < 32; i++) s_rtc.motivo[i] = 0;
        const char *r = info->reason;
        if (r && (esp_ptr_in_drom(r) || esp_ptr_byte_accessible(r))) {
            for (int i = 0; i < 31 && r[i]; i++) s_rtc.motivo[i] = r[i];
        }

        for (int i = 0; i < 4; i++) s_rtc.pila[i] = 0;
        const XtExcFrame *f = (const XtExcFrame *)info->frame;
        if (f && esp_ptr_byte_accessible(f)) {
            esp_backtrace_frame_t fr;
            fr.pc = (uint32_t)f->pc;
            fr.sp = (uint32_t)f->a1;
            fr.next_pc = (uint32_t)f->a0;
            fr.exc_frame = f;
            int k = 0;
            s_rtc.pila[k++] = esp_cpu_process_stack_pc(fr.pc);
            bool sana = esp_stack_ptr_is_sane(fr.sp);
            while (sana && k < 4 && fr.next_pc != 0) {
                if (!esp_backtrace_get_next_frame(&fr)) break;
                s_rtc.pila[k++] = esp_cpu_process_stack_pc(fr.pc);
            }
        }
        s_rtc.suma = calcular_suma(&s_rtc);
    }
    __real_esp_panic_handler(info);
}

// ---------------------------------------------------------------------------
// Al arrancar
// ---------------------------------------------------------------------------
static esp_reset_reason_t s_motivo = ESP_RST_UNKNOWN;
static bool s_por_usb = false;   // lo reinició un ordenador por el USB de fábrica del chip (V3)
static GravedadReinicio s_gravedad = REINICIO_NORMAL;
static bool s_hay_fallo = false;
static InfoFallo s_fallo;

void diag_elf_actual(uint8_t out[4])
{
    const esp_app_desc_t *d = esp_ota_get_app_description();
    for (int i = 0; i < 4; i++) out[i] = d ? d->app_elf_sha256[i] : 0;
}

void diag_iniciar()
{
    s_motivo = esp_reset_reason();
    // El USB de fábrica del chip (puerto serie y JTAG) está activo hasta que la Bóveda pone el suyo (solo teclado) y
    // mientras está M5Launcher: en ese rato, un ordenador puede reiniciar el chip. Lo dice el motivo de la ROM (el
    // framework no lo distingue). Si M5Launcher arrancó en medio, aquí se ve «desde Launcher» y no se sabe.
    soc_reset_reason_t rom = esp_rom_get_reset_reason(0);
    s_por_usb = (rom == RESET_REASON_CORE_USB_UART || rom == RESET_REASON_CORE_USB_JTAG);
    bool rtc_valido = (s_motivo != ESP_RST_POWERON) && s_rtc.magia == MAGIA
                      && s_rtc.suma == calcular_suma(&s_rtc);

    switch (s_motivo) {
    case ESP_RST_PANIC:
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:
    case ESP_RST_BROWNOUT:
        s_gravedad = REINICIO_FALLO;
        break;
    case ESP_RST_POWERON:
    case ESP_RST_SW:
        s_gravedad = REINICIO_NORMAL;
        break;
    default:
        s_gravedad = REINICIO_AVISO;
        break;
    }
    if (s_por_usb && s_gravedad == REINICIO_NORMAL) s_gravedad = REINICIO_AVISO;
    // Si el manejador de fallos dejó datos, hubo un fallo aunque Launcher haya
    // reiniciado después (entonces el chip diría "reinicio por software").
    if (rtc_valido && s_rtc.fallo) s_gravedad = REINICIO_FALLO;

    uint32_t seguidos = rtc_valido ? s_rtc.fallos_seguidos : 0;
    if (s_gravedad == REINICIO_FALLO) {
        seguidos++;
        memset(&s_fallo, 0, sizeof(s_fallo));
        s_fallo.motivo_hw = (uint32_t)s_motivo;
        s_fallo.fallos_seguidos = seguidos;
        diag_elf_actual(s_fallo.elf);
        if (rtc_valido) {
            s_fallo.pantalla = s_rtc.pantalla;
            s_fallo.segundos = s_rtc.segundos;
            if (s_rtc.fallo) {
                s_fallo.con_detalle = 1;
                s_fallo.tipo = s_rtc.tipo;
                s_fallo.nucleo = s_rtc.nucleo;
                s_fallo.pc = s_rtc.pc;
                memcpy(s_fallo.pila, s_rtc.pila, sizeof(s_fallo.pila));
                memcpy(s_fallo.motivo, s_rtc.motivo, sizeof(s_fallo.motivo));
                s_fallo.motivo[sizeof(s_fallo.motivo) - 1] = 0;
            }
        }
        s_hay_fallo = true;
        // Guardarlo en la NVS (namespace propio) para verlo después en Diagnóstico.
        Preferences p;
        if (p.begin("boveda", false)) {
            p.putBytes("ult_fallo", &s_fallo, sizeof(s_fallo));
            p.end();
        }
    } else {
        seguidos = 0;
    }

    // Registro nuevo para este arranque.
    memset(&s_rtc, 0, sizeof(s_rtc));
    s_rtc.magia = MAGIA;
    s_rtc.fallos_seguidos = seguidos;
    s_rtc.suma = calcular_suma(&s_rtc);

    // Lo del arranque anterior (prueba en marcha y memoria) y, después, a cero para este.
    if (s_motivo != ESP_RST_POWERON && s_rtc2.magia == MAGIA_EXTRA && s_rtc2.suma == suma_extra(&s_rtc2)) {
        memset(&s_anterior, 0, sizeof(s_anterior));
        memcpy(s_anterior.prueba, s_rtc2.prueba, sizeof(s_anterior.prueba));
        s_anterior.prueba[sizeof(s_anterior.prueba) - 1] = 0;
        s_anterior.hay_memoria = s_rtc2.hay_memoria != 0;
        s_anterior.interna = s_rtc2.interna;
        s_anterior.dma_bloque = s_rtc2.dma_bloque;
        s_anterior.psram = s_rtc2.psram;
        s_hay_anterior = true;
    }
    memset(&s_rtc2, 0, sizeof(s_rtc2));
    s_rtc2.magia = MAGIA_EXTRA;
    s_rtc2.suma = suma_extra(&s_rtc2);
}

void diag_marcar_prueba(const char *nombre)
{
    memset(s_rtc2.prueba, 0, sizeof(s_rtc2.prueba));
    if (nombre) {
        size_t n = strlen(nombre);
        if (n > sizeof(s_rtc2.prueba) - 1) {
            n = sizeof(s_rtc2.prueba) - 1;
            while (n && ((uint8_t)nombre[n] & 0xC0) == 0x80) n--;   // sin cortar una letra UTF-8
        }
        memcpy(s_rtc2.prueba, nombre, n);
    }
    s_rtc2.suma = suma_extra(&s_rtc2);
}

bool diag_anterior(DiagAnterior *out)
{
    if (!s_hay_anterior) return false;
    if (out) *out = s_anterior;
    return true;
}

void diag_marcar_pantalla(uint8_t id)
{
    s_rtc.pantalla = id;
    s_rtc.suma = calcular_suma(&s_rtc);
}

void diag_tick()
{
    uint32_t s = millis() / 1000;
    if (s != s_rtc.segundos) {
        s_rtc.segundos = s;
        // Un rato funcionando bien: deja de contar como "fallos seguidos".
        if (s > 120 && s_rtc.fallos_seguidos) s_rtc.fallos_seguidos = 0;
        s_rtc.suma = calcular_suma(&s_rtc);
        // Memoria libre de este segundo (si el chip falla, el registro dice cuánta quedaba).
        s_rtc2.interna = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
        s_rtc2.dma_bloque = heap_caps_get_largest_free_block(MALLOC_CAP_DMA);
        s_rtc2.psram = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
        s_rtc2.hay_memoria = 1;
        s_rtc2.suma = suma_extra(&s_rtc2);
    }
}

GravedadReinicio diag_gravedad() { return s_gravedad; }
bool diag_reinicio_por_usb() { return s_por_usb; }

const char *diag_motivo()
{
    if (s_hay_fallo && s_fallo.con_detalle && s_motivo == ESP_RST_SW)
        return "El programa falló (y se volvió a arrancar)";
    if (s_por_usb) return "Lo reinició un ordenador por USB (por el USB de fábrica del chip)";
    switch (s_motivo) {
    case ESP_RST_POWERON:   return "Encendido normal";
    case ESP_RST_SW:        return "Arranque desde Launcher (normal)";
    case ESP_RST_PANIC:     return "El programa falló y se reinició";
    case ESP_RST_INT_WDT:   return "Bloqueo: el vigilante de interrupciones reinició";
    case ESP_RST_TASK_WDT:  return "Bloqueo: una tarea dejó de responder";
    case ESP_RST_WDT:       return "Bloqueo: un vigilante reinició el chip";
    case ESP_RST_BROWNOUT:  return "Caída de tensión (¿batería baja?)";
    case ESP_RST_EXT:       return "Reinicio por el pin de reset";
    case ESP_RST_DEEPSLEEP: return "Salida del modo de bajo consumo";
    case ESP_RST_SDIO:      return "Reinicio por SDIO";
    default:                return "Motivo desconocido";
    }
}

const char *diag_tipo_fallo(uint32_t tipo)
{
    switch (tipo) {
    case PANIC_EXCEPTION_DEBUG: return "punto de depuración";
    case PANIC_EXCEPTION_IWDT:  return "bloqueo con interrupciones paradas";
    case PANIC_EXCEPTION_TWDT:  return "una tarea dejó de responder";
    case PANIC_EXCEPTION_ABORT: return "error interno (abort)";
    case PANIC_EXCEPTION_FAULT: return "acceso a memoria no válido";
    default:                    return "desconocido";
    }
}

bool diag_fallo_actual(InfoFallo *out)
{
    if (!s_hay_fallo) return false;
    if (out) *out = s_fallo;
    return true;
}

bool diag_fallo_guardado(InfoFallo *out)
{
    Preferences p;
    if (!p.begin("boveda", true)) return false;
    bool ok = p.getBytesLength("ult_fallo") == sizeof(InfoFallo);
    if (ok && out) p.getBytes("ult_fallo", out, sizeof(InfoFallo));
    p.end();
    if (ok && out) out->motivo[sizeof(out->motivo) - 1] = 0;
    return ok;
}

void diag_borrar_fallo_guardado()
{
    Preferences p;
    if (p.begin("boveda", false)) {
        p.remove("ult_fallo");   // solo esta clave de nuestro namespace
        p.end();
    }
}
