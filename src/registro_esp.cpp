// registro_esp.cpp — Lo del registro de diagnóstico que es propio del T-Deck (ver registro.h):
// medir la memoria, la cabecera de cada archivo, el fallo al arrancar y los fallos graves.
// NUNCA datos del usuario: versión, tiempos, códigos, nombres de pruebas y memoria.
#include <Arduino.h>
#include <Preferences.h>
#include <esp_heap_caps.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "autoprueba.h"
#include "diag.h"
#include "errores.h"
#include "gps.h"
#include "lv_mem_seguro.h"
#include "registro.h"
#include "storage.h"
#include "textos.h"
#include "ui.h"
#include "version.h"

namespace {
__attribute__((format(printf, 4, 5))) void poner(char *buf, size_t n, size_t &u, const char *fmt, ...)
{
    if (u >= n) return;
    va_list ap;
    va_start(ap, fmt);
    int k = vsnprintf(buf + u, n - u, fmt, ap);
    va_end(ap);
    if (k > 0) u = (u + (size_t)k < n) ? u + (size_t)k : n - 1;
}
}

void registro_memoria(MemoriaLibre *m)
{
    m->interna = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    m->interna_bloque = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
    m->dma_bloque = heap_caps_get_largest_free_block(MALLOC_CAP_DMA);
    // (sin contar la prueba de Diagnóstico que la llena a propósito: autoprueba_memoria.cpp)
    m->interna_minima = memoria_minima_real(nullptr);
    m->psram = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
    m->psram_bloque = heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM);
}

size_t registro_cabecera(char *buf, size_t n, const char *titulo)
{
    size_t u = 0;
    if (!buf || n == 0) return 0;
    buf[0] = 0;
    uint8_t elf[4];
    diag_elf_actual(elf);
    poner(buf, n, u, TXT(BOVEDA_FIRMWARE_PARA_LILYGO_T), titulo ? titulo : TXT(REGISTRO));
    poner(buf, n, u, TXT(FIRMWARE_V_HUELLA), BOVEDA_VERSION, BOVEDA_FASE, elf[0], elf[1],
          elf[2], elf[3]);
    uint32_t s = millis() / 1000;
    poner(buf, n, u, TXT(ENCENDIDO_HACE_H_MIN_S), (unsigned long)(s / 3600),
          (unsigned long)(s / 60 % 60), (unsigned long)(s % 60));
    if (hora_valida()) {
        time_t t = time(nullptr);
        struct tm tl;
        char h[32];
        if (localtime_r(&t, &tl) && strftime(h, sizeof(h), NO_T("%Y-%m-%d %H:%M:%S"), &tl))
            poner(buf, n, u, TXT(HORA_LOCAL), h);
    } else {
        poner(buf, n, u, TXT(HORA_AUN_DESCONOCIDA_SIN_GPS));
    }
    poner(buf, n, u, TXT(ESTE_ARRANQUE), diag_motivo());

    MemoriaLibre m;
    registro_memoria(&m);
    char t[300], a[24];
    registro_texto_memoria(t, sizeof(t), m, nullptr);
    poner(buf, n, u, TXT(MEMORIA), t);
    bool llenada = false;
    memoria_minima_real(&llenada);
    poner(buf, n, u, TXT(RAM_INTERNA_LO_MINIMO_QUE_HA),
          registro_miles(m.interna_minima, a, sizeof(a)),
          llenada ? TXT(SIN_CONTAR_LA_PRUEBA_SIN_RAM) : "");
    LvMemUso lv;
    lv_mem_seguro_uso(&lv);
    char b1[24], b2[24], b3[24], b4[24];
    poner(buf, n, u, TXT(LVGL_PANTALLAS_B_EN_PSRAM),
          registro_miles((uint32_t)lv.bytes_psram, b1, sizeof(b1)), (unsigned long)lv.bloques_psram,
          registro_miles((uint32_t)lv.pico_psram, b2, sizeof(b2)), registro_miles((uint32_t)lv.bytes_interna, b3, sizeof(b3)),
          (unsigned long)lv.bloques_interna, registro_miles((uint32_t)lv.pico_interna, b4, sizeof(b4)));
    poner(buf, n, u, TXT(ERRORES_TECNICOS_APUNTADOS_DESDE),
          (unsigned long)err_ultimo(), (unsigned long)err_reservas_fallidas());
    return u;
}

void registro_fallo_al_arrancar()
{
    InfoFallo f;
    if (diag_gravedad() != REINICIO_FALLO || !diag_fallo_actual(&f) || !storage_sd_lista()) return;
    // En un bucle de fallos: un archivo por cada uno de los 5 primeros y luego uno de cada 10.
    if (f.fallos_seguidos > 5 && f.fallos_seguidos % 10 != 0) return;
    const size_t N = 1600;   // en la PSRAM y solo mientras hace falta (la RAM interna, para el DMA)
    char *t = (char *)heap_caps_malloc(N, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!t) return;
    size_t u = registro_cabecera(t, N, TXT(REINICIO_POR_UN_FALLO));
    char fallo[320];
    ui_texto_fallo(f, fallo, sizeof(fallo));
    poner(t, N, u, TXT(EL_ARRANQUE_ANTERIOR_ACABO_EN_UN), fallo);
    DiagAnterior x;
    if (diag_anterior(&x)) {
        poner(t, N, u, TXT(PRUEBA_DE_DIAGNOSTICO_EN_MARCHA), x.prueba[0] ? x.prueba : TXT(NINGUNA));
        if (x.hay_memoria) {
            char a[24], b[24], c[24];
            poner(t, N, u,
                  TXT(MEMORIA_LIBRE_COMO_MUCHO_1_S),
                  registro_miles(x.interna, a, sizeof(a)), registro_miles(x.dma_bloque, b, sizeof(b)),
                  registro_miles(x.psram, c, sizeof(c)));
        }
    }
    if (f.con_detalle) {
        poner(t, N, u, TXT(PARA_QUIEN_REVISE_EL_FALLO), f.elf[0],
              f.elf[1], f.elf[2], f.elf[3]);
        poner(t, N, u, " 0x%08lX", (unsigned long)f.pc);
        for (int i = 0; i < 4; i++)
            if (f.pila[i]) poner(t, N, u, " 0x%08lX", (unsigned long)f.pila[i]);
        poner(t, N, u, "\n");
    }
    registro_nuevo_contado("fallo", t, nullptr, 0);
    heap_caps_free(t);
}

unsigned registro_nuevo_contado(const char *prefijo, const char *texto, char *ruta, size_t n)
{
    char clave[16];   // (la NVS admite claves de hasta 15 letras: «r_probarlo_todo»)
    int k = snprintf(clave, sizeof(clave), "r_%s", prefijo ? prefijo : "");
    if (k <= 0 || (size_t)k >= sizeof(clave)) return 0;
    Preferences p;
    bool nvs = p.begin("boveda", false);
    unsigned minimo = nvs ? registro_desde_apunte(p.getUInt(clave, 0)) : 0;
    unsigned num = registro_nuevo(prefijo, texto, ruta, n, minimo);
    if (num && nvs) p.putUInt(clave, registro_apunte(num));
    if (nvs) p.end();
    return num;
}

void registro_error_grave(const char *que, uint32_t err_desde)
{
    static uint8_t s_hechos = 0;
    if (s_hechos >= 5 || !storage_sd_lista()) return;   // como mucho 5 por arranque
    s_hechos++;
    const size_t N = 2400;   // en la PSRAM y solo mientras hace falta
    char *t = (char *)heap_caps_malloc(N, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!t) return;
    size_t u = registro_cabecera(t, N, TXT(FALLO_GRAVE_SIN_REINICIO));
    poner(t, N, u, TXT(QUE_PASO), que ? que : "?");
    if (u < N) {
        size_t k = registro_texto_errores(t + u, N - u, err_desde, "  ");
        u += k;
        if (k == 0) poner(t, N, u, TXT(NO_SE_APUNTO_NINGUN_ERROR));
    }
    registro_nuevo_contado("error", t, nullptr, 0);
    heap_caps_free(t);
}
