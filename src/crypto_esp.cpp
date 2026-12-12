// crypto_esp.cpp — Lo de la criptografía que es propio del T-Deck (ESP32-S3):
//
// 1) TRNG: esp_fill_random() solo es aleatoriedad verdadera con la
//    radio encendida o con bootloader_random_enable() activo. Como Bluetooth está
//    apagado y el Wi-Fi casi siempre también, TODAS las sales, claves y nonces se
//    generan entre bootloader_random_enable() y bootloader_random_disable(), con
//    el Wi-Fi apagado y sin leer el ADC mientras tanto (un cerrojo lo garantiza).
//
// 2) Tarea de fondo para PBKDF2 (tarda ~2-3 s a propósito): así la pantalla sigue
//    viva. Va en el núcleo 1, con la misma prioridad que loop(): el vigilante de
//    tareas (5 s, reinicia el chip) solo vigila la tarea inactiva del núcleo 0, y
//    con la misma prioridad loop() sigue recibiendo su turno para la pantalla.
#include <Arduino.h>
#include <string.h>
#include "bootloader_random.h"
#include "esp_random.h"
#include "mbedtls/ctr_drbg.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "crypto.h"
#include "errores.h"

static SemaphoreHandle_t s_cerrojo = nullptr;   // TRNG <-> ADC <-> Wi-Fi
static volatile bool s_wifi = false;            // cambia solo con el cerrojo tomado
static TaskHandle_t s_tarea = nullptr;          // la tarea de fondo (más abajo)
// Transferir (Fase 7): generador determinista sembrado con el TRNG antes de encender la radio.
static mbedtls_ctr_drbg_context s_drbg;         // (RAM interna: es un contexto de cifrado)
static volatile bool s_drbg_armado = false;     // cambia solo con el cerrojo tomado

// Con el Wi-Fi encendido (Fase 6) no se usa bootloader_random. La comprobación va con el
// cerrojo tomado: el Wi-Fi no se puede encender a mitad de una generación (net_esp.cpp lo enciende
// con cripto_aviso_wifi(true), que espera a este mismo cerrojo).
//  - En la tarea de fondo (guardar la bóveda, PBKDF2…): se espera a que se apague (como mucho 90 s;
//    una sesión del Wi-Fi dura unos segundos y tiene sus propios límites de tiempo).
//  - En la de la pantalla (generador, dados…): no se espera (la pantalla se quedaría parada); falla
//    y quien llama lo explica (cripto_wifi_encendido()).
static const uint32_t ESPERA_WIFI_MS = 90000;

bool trng_llenar(void *buf, size_t n)
{
    if (n == 0) return true;
    if (!buf) return false;
    if (!s_cerrojo) {
        memset(buf, 0, n);
        err_apuntar(ERR_OTRO, "trng_llenar: sin iniciar", 0);
        return false;
    }
    bool esperar = s_tarea && xTaskGetCurrentTaskHandle() == s_tarea;
    uint32_t t0 = millis();
    for (;;) {
        xSemaphoreTake(s_cerrojo, portMAX_DELAY);
        if (!s_wifi || s_drbg_armado) break;   // seguimos con el cerrojo: el Wi-Fi no se enciende hasta soltarlo
        xSemaphoreGive(s_cerrojo);
        if (!esperar || millis() - t0 > ESPERA_WIFI_MS) {
            memset(buf, 0, n);
            err_apuntar(ERR_OTRO, "trng_llenar: con el Wi-Fi encendido no se usa", esperar ? 1 : 0);
            return false;
        }
        vTaskDelay(pdMS_TO_TICKS(50));
    }
    if (s_drbg_armado) {
        // Transferir encendido: del DRBG, con bytes de la radio (aleatorios de verdad) como entrada adicional.
        uint8_t extra[32];
        esp_fill_random(extra, sizeof(extra));
        uint8_t *p = (uint8_t *)buf;
        size_t hecho = 0;
        int r = 0;
        while (hecho < n && r == 0) {
            size_t k = n - hecho;
            if (k > MBEDTLS_CTR_DRBG_MAX_REQUEST) k = MBEDTLS_CTR_DRBG_MAX_REQUEST;
            r = mbedtls_ctr_drbg_random_with_add(&s_drbg, p + hecho, k, hecho ? nullptr : extra, hecho ? 0 : sizeof(extra));
            hecho += k;
        }
        cripto_borrar(extra, sizeof(extra));
        xSemaphoreGive(s_cerrojo);
        if (r != 0) {
            cripto_borrar(buf, n);
            err_apuntar(ERR_MBEDTLS, "trng_llenar: CTR_DRBG", r);
            return false;
        }
    } else {
        bootloader_random_enable();
        esp_fill_random(buf, n);
        bootloader_random_disable();
        xSemaphoreGive(s_cerrojo);
    }

    // Un generador atascado repetiría la misma palabra de 32 bits: esa salida no se usa.
    if (n >= 12) {
        const uint8_t *b = (const uint8_t *)buf;
        bool distinta = false;
        for (size_t i = 4; i + 4 <= n && !distinta; i += 4) distinta = memcmp(b, b + i, 4) != 0;
        if (!distinta) {
            cripto_borrar(buf, n);
            err_apuntar(ERR_OTRO, "trng_llenar: salida atascada (se descarta)", 0);
            return false;
        }
    }
    return true;
}

void cripto_aviso_wifi(bool encendido)
{
    // Con el cerrojo: si el TRNG (o el ADC) está trabajando, se espera a que termine.
    if (s_cerrojo) xSemaphoreTake(s_cerrojo, portMAX_DELAY);
    s_wifi = encendido;
    if (s_cerrojo) xSemaphoreGive(s_cerrojo);
}

bool cripto_wifi_encendido() { return s_wifi; }

// Semilla: con bootloader_random activo (radio apagada) al armar; con la radio encendida, si mbedTLS vuelve a
// sembrar (cada 10 000 peticiones), esp_fill_random() ya es aleatorio de verdad.
static int fuente_drbg(void *, unsigned char *buf, size_t n)
{
    esp_fill_random(buf, n);
    return 0;
}

bool cripto_drbg_armar()
{
    if (!s_cerrojo) return false;
    xSemaphoreTake(s_cerrojo, portMAX_DELAY);
    if (s_drbg_armado) {
        xSemaphoreGive(s_cerrojo);
        return true;
    }
    if (s_wifi) {   // la semilla tiene que salir del TRNG con la radio apagada
        xSemaphoreGive(s_cerrojo);
        err_apuntar(ERR_OTRO, "cripto_drbg_armar: el Wi-Fi ya estaba encendido", 0);
        return false;
    }
    static const char PERS[] = "boveda-transferir";
    mbedtls_ctr_drbg_init(&s_drbg);
    bootloader_random_enable();
    int r = mbedtls_ctr_drbg_seed(&s_drbg, fuente_drbg, nullptr, (const unsigned char *)PERS, sizeof(PERS) - 1);
    bootloader_random_disable();
    if (r == 0) {
        mbedtls_ctr_drbg_set_prediction_resistance(&s_drbg, MBEDTLS_CTR_DRBG_PR_OFF);
        s_drbg_armado = true;
    } else {
        mbedtls_ctr_drbg_free(&s_drbg);
        err_apuntar(ERR_MBEDTLS, "cripto_drbg_armar: semilla", r);
    }
    xSemaphoreGive(s_cerrojo);
    return r == 0;
}

void cripto_drbg_desarmar()
{
    if (!s_cerrojo) return;
    xSemaphoreTake(s_cerrojo, portMAX_DELAY);
    if (s_drbg_armado) mbedtls_ctr_drbg_free(&s_drbg);   // (lo pone a cero)
    s_drbg_armado = false;
    xSemaphoreGive(s_cerrojo);
}

bool cripto_drbg_armado() { return s_drbg_armado; }

void cripto_adc_tomar()
{
    if (s_cerrojo) xSemaphoreTake(s_cerrojo, portMAX_DELAY);
}

void cripto_adc_soltar()
{
    if (s_cerrojo) xSemaphoreGive(s_cerrojo);
}

uint32_t cripto_ms() { return millis(); }

// --- Tarea de fondo -----------------------------------------------------------
static TrabajoCripto volatile s_fn = nullptr;
static void *volatile s_arg = nullptr;
static volatile bool s_ocupado = false;
// Número de cada trabajo: los trabajos van de uno en uno, así que "terminado el n" es
// "el último terminado es n o posterior".
static uint32_t s_lanzados = 0;
static volatile uint32_t s_numero = 0, s_terminado = 0;

static void tarea_cripto(void *)
{
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        TrabajoCripto f = s_fn;
        uint32_t n = s_numero;
        if (f) f(s_arg);
        s_fn = nullptr;
        __sync_synchronize();   // los resultados quedan escritos antes de avisar
        s_terminado = n;
        s_ocupado = false;
    }
}

void cripto_iniciar()
{
    if (!s_cerrojo) s_cerrojo = xSemaphoreCreateMutex();
    // 16 KB de pila: desde la Fase 3 la tarea también escribe y borra en la SD (cabeceras,
    // coacción, autodestrucción), y FatFs con nombres largos usa la pila.
    if (!s_tarea) xTaskCreatePinnedToCore(tarea_cripto, "cripto", 16384, nullptr, 1, &s_tarea, 1);
}

uint32_t cripto_lanzar_n(TrabajoCripto fn, void *arg)
{
    if (!s_tarea || !fn || s_ocupado) return 0;
    if (++s_lanzados == 0) s_lanzados = 1;   // el 0 significa "no se lanzó"
    s_numero = s_lanzados;
    s_fn = fn;
    s_arg = arg;
    s_ocupado = true;
    __sync_synchronize();
    xTaskNotifyGive(s_tarea);
    return s_lanzados;
}

bool cripto_lanzar(TrabajoCripto fn, void *arg) { return cripto_lanzar_n(fn, arg) != 0; }

bool cripto_terminado(uint32_t numero) { return numero && (int32_t)(s_terminado - numero) >= 0; }

bool cripto_ocupado() { return s_ocupado; }
