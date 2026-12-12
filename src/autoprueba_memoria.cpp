// autoprueba_memoria.cpp — Pruebas de la memoria (v0.4.3): Diagnóstico → «Memoria» y las
// primeras de «Probarlo todo». Solo en el T-Deck.
//
// Incidencia de la v0.4.2 («Probarlo todo» dio 20 de 60): LVGL llenaba la RAM interna, y el
// AES y el SHA por DMA (y los contextos de mbedTLS, que solo pueden ir a la RAM interna) se
// quedaban sin memoria. Estas pruebas comprueban que ya no pasa y, además, lo reproducen a
// propósito un instante (con datos falsos: clave y texto a cero, vectores NIST) para ver que
// la causa es exactamente esa y que el cifrado avisa en vez de dar un resultado malo.
#include <Arduino.h>
#include <esp_heap_caps.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "autoprueba.h"
#include "crypto.h"
#include "errores.h"
#include "lv_mem_seguro.h"
#include "registro.h"

// Lo que debe quedar libre en la RAM interna. El cifrado necesita poco (unos cientos de
// bytes por operación), pero la tarjeta, las tareas y las fases siguientes (Wi-Fi, HTTPS)
// también la usan: así se ve con tiempo si algo empieza a comérsela.
static const uint32_t MIN_LIBRE = 48 * 1024, MIN_DMA = 16 * 1024, MIN_DESDE_ARRANQUE = 16 * 1024;

__attribute__((format(printf, 3, 4))) static bool mal(char *d, size_t n, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(d, n, fmt, ap);
    va_end(ap);
    return false;
}

static bool t_lvgl_psram(char *d, size_t n)
{
    LvMemUso u;
    lv_mem_seguro_uso(&u);
    char a[24], b[24];
    snprintf(d, n, "LVGL: %s B en PSRAM (%u bloques) · %s B en RAM interna (%u bloques)",
             registro_miles((uint32_t)u.bytes_psram, a, sizeof(a)), (unsigned)u.bloques_psram,
             registro_miles((uint32_t)u.bytes_interna, b, sizeof(b)), (unsigned)u.bloques_interna);
    // pico_interna: ni un solo bloque de LVGL ha ido a la RAM interna desde el arranque.
    return u.bloques_psram > 0 && u.bloques_interna == 0 && u.pico_interna == 0;
}

// La prueba «Sin RAM interna…» la llena a propósito: desde entonces, lo mínimo que guarda el
// ESP-IDF («desde el arranque») se queda en unos 7 KB hasta reiniciar y ya no dice nada (en la
// v0.4.3, una 2.ª pasada de «Probarlo todo» sin reiniciar daba aquí un fallo falso). Se guarda
// lo mínimo que había justo antes de la PRIMERA vez que se llena.
static bool s_llenada = false;
static uint32_t s_minimo_antes = 0;

uint32_t memoria_minima_real(bool *llenada_a_proposito)
{
    if (llenada_a_proposito) *llenada_a_proposito = s_llenada;
    return s_llenada ? s_minimo_antes : (uint32_t)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL);
}

static bool t_ram_interna(char *d, size_t n)
{
    MemoriaLibre m;
    registro_memoria(&m);
    bool llenada = false;
    uint32_t minima = memoria_minima_real(&llenada);
    char a[24], b[24], c[24];
    snprintf(d, n, "libre %s B · bloque para DMA %s B · lo menos desde el arranque %s B%s",
             registro_miles(m.interna, a, sizeof(a)), registro_miles(m.dma_bloque, b, sizeof(b)),
             registro_miles(minima, c, sizeof(c)), llenada ? " (sin contar la prueba que la llena)" : "");
    if (m.interna < MIN_LIBRE || m.dma_bloque < MIN_DMA || minima < MIN_DESDE_ARRANQUE) {
        size_t l = strlen(d);
        if (l < n) snprintf(d + l, n - l, " (hacen falta 48 KB, 16 KB y 16 KB)");
        return false;
    }
    return true;
}

// --- Reproducir la causa: llenar un instante la RAM interna que sirve al DMA -------------------
static void *s_relleno[160];

static size_t llenar_dma()
{
    size_t k = 0;
    while (k < sizeof(s_relleno) / sizeof(s_relleno[0])) {
        size_t m = heap_caps_get_largest_free_block(MALLOC_CAP_DMA);
        if (m < 16) break;
        void *p = nullptr;
        // El bloque mayor no siempre se puede pedir entero (marcas de control): si no, algo menos.
        for (size_t t = m; t >= 16 && !p; t = t * 3 / 4) p = heap_caps_malloc(t, MALLOC_CAP_DMA);
        if (!p) break;
        s_relleno[k++] = p;
    }
    return k;
}

static void soltar(size_t k)
{
    while (k) heap_caps_free(s_relleno[--k]);
}

static bool t_sin_ram_interna(char *d, size_t n)
{
    // Vectores NIST de GCM (casos 13 y 14): clave, nonce y texto a cero.
    static const uint8_t C14[16] = {0xce, 0xa7, 0x40, 0x3d, 0x4d, 0x60, 0x6b, 0x6e,
                                    0x07, 0x4e, 0xc5, 0xd3, 0xba, 0xf3, 0x9d, 0x18};
    static const uint8_t T14[16] = {0xd0, 0xd1, 0xc8, 0xa7, 0x99, 0x99, 0x6b, 0xf0,
                                    0x26, 0x5b, 0x98, 0xb5, 0xd4, 0x8a, 0xb9, 0x19};
    static const uint8_t T13[16] = {0x53, 0x0f, 0x8a, 0xfb, 0xc7, 0x45, 0x36, 0xb9,
                                    0xa9, 0x63, 0xb4, 0xf1, 0xc4, 0xcb, 0x73, 0x8b};
    uint8_t k[CLAVE_TAM] = {0}, iv[NONCE_TAM] = {0}, p[16] = {0}, c[16], t[TAG_TAM];

    size_t libre_antes = heap_caps_get_free_size(MALLOC_CAP_DMA);
    if (!s_llenada) {   // lo mínimo de verdad, antes de que esta prueba lo estropee
        s_minimo_antes = (uint32_t)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL);
        s_llenada = true;
    }
    // 1) La RAM interna para DMA, llena (como la dejaba LVGL en la v0.4.2). Solo un instante:
    //    nada más se ejecuta en esta tarea hasta soltarla.
    size_t nb = llenar_dma();
    size_t queda = heap_caps_get_largest_free_block(MALLOC_CAP_DMA);
    uint32_t e0 = err_ultimo(), r0 = err_reservas_fallidas();
    bool cifra = gcm_cifrar(k, iv, nullptr, 0, p, sizeof(p), c, t);
    bool cifra_vacio = gcm_cifrar(k, iv, nullptr, 0, p, 0, c, t);
    uint32_t r1 = err_reservas_fallidas();
    ErrorTecnico lista[16];
    size_t ne = err_desde(e0, lista, 16);
    // 2) Soltarla.
    soltar(nb);
    size_t libre_despues = heap_caps_get_free_size(MALLOC_CAP_DMA);
    // 3) Con la RAM libre otra vez, los vectores tienen que salir exactos.
    bool vuelve14 = gcm_cifrar(k, iv, nullptr, 0, p, sizeof(p), c, t) && !memcmp(c, C14, 16) && !memcmp(t, T14, 16);
    bool vuelve13 = gcm_cifrar(k, iv, nullptr, 0, p, 0, c, t) && !memcmp(t, T13, 16);

    if (queda >= 64) return mal(d, n, "no se pudo llenar la RAM interna (quedó un bloque de %u B): repítela", (unsigned)queda);
    if (cifra || cifra_vacio)
        return mal(d, n, "¡el AES cifró sin RAM interna para el DMA!: la causa del fallo de la v0.4.2 sería otra");
    if (r1 == r0) return mal(d, n, "el AES falló, pero sin apuntar ninguna reserva de memoria fallida");
    if (!vuelve14 || !vuelve13) return mal(d, n, "al soltar la RAM interna, el AES no volvió a funcionar");
    if (libre_despues + 1024 < libre_antes)   // (otras tareas pueden haber pedido algo)
        return mal(d, n, "no se devolvió toda la RAM interna (faltan %u B)", (unsigned)(libre_antes - libre_despues));

    // Detalle: el primer aviso de memoria y el código de mbedTLS que dio el cifrado.
    const ErrorTecnico *em = nullptr, *ec = nullptr;
    for (size_t i = 0; i < ne; i++) {
        if (!em && lista[i].tipo == ERR_MEMORIA) em = &lista[i];
        if (!ec && lista[i].tipo == ERR_MBEDTLS) ec = &lista[i];
    }
    if (ec && ec->codigo < 0)
        snprintf(d, n, "sin RAM interna: falla y avisa (%ld B de DMA sin sitio; mbedTLS -0x%04lX); al soltarla: bien",
                 em ? (long)em->codigo : 0L, (unsigned long)(-(long)ec->codigo));
    else
        snprintf(d, n, "sin RAM interna: falla y avisa (%ld B de DMA sin sitio); al soltarla: bien",
                 em ? (long)em->codigo : 0L);
    return true;
}

const Prueba PRUEBAS_MEMORIA[] = {
    {"La pantalla (LVGL) usa la PSRAM, no la RAM interna", 0, t_lvgl_psram},
    {"Queda RAM interna libre para el cifrado", 0, t_ram_interna},
    {"Sin RAM interna el AES falla y avisa; con RAM, vuelve", 0, t_sin_ram_interna},
};
const size_t N_PRUEBAS_MEMORIA = sizeof(PRUEBAS_MEMORIA) / sizeof(PRUEBAS_MEMORIA[0]);
