// audio_esp.cpp — Micrófono y altavoz de voz de la Grabadora. Ver audio_esp.h.
//
// Micrófono: ES7210 en modo esclavo, configurado por I2C (0x40, el mismo bus que el teclado; siempre desde la tarea
// de la pantalla) con el driver de Espressif (lib/es7210_espressif, Apache-2.0; desde la v0.7.11, antes el de LilyGo).
// Todo se ESCRIBE ENTERO, sin leer antes: en el T-Deck Plus, leer del ES7210 no da el registro pedido («60 00» en vez
// de «72 10» en la v0.7.10), y el driver de LilyGo ponía la ganancia leyendo, cambiando unos bits y escribiendo, así
// que Baja/Media/Alta no hacían nada. Primero se ponen en marcha los relojes del I2S y después se configura el chip
// (como en los ejemplos de Espressif). El ESP32-S3 es el maestro del I2S 1 (MCLK 48, LRCK 21, SCK 47, DIN 14) a
// 16 kHz, 16 bits, estéreo: los dos micrófonos de la pareja elegida (MicRuta, grabadora.h) llegan por los dos
// canales y se suman (grab_mezclar, con el paso alto de 80 Hz y, si hay zumbido, sus filtros de muesca: v0.7.11).
// DMA: 8 × 64 tramas de 4 bytes = 2 KB (como el ejemplo de LilyGo).
// Parejas (v0.7.10): el ES7210 saca los micrófonos 1-2 por SDOUT1 y los 3-4 por SDOUT2, y en el esquema del
// T-Deck las dos salidas llegan (con 1 kΩ cada una) al mismo pin. Hasta la v0.7.9 hablaban las dos a la vez; ahora
// se pide que la otra quede en alta impedancia (registro 0x12 del ES7210) y el pin lleva su resistencia interna a
// masa: si la pareja elegida no está conectada, llegan ceros exactos (mic_sin_senal) y la pantalla cambia a la otra.
// Elegir la pareja NUNCA impide grabar (en el primer T-Deck, el 0x12 releído no daba lo escrito y por eso no
// grababa): lo leído se guarda para Diagnóstico (mic_lectura) y, si el chip no se queda con él, graba como antes.
// Altavoz: el MAX98357A del I2S 0 (como los pitidos) a 16 kHz, estéreo. DMA: 4 × 128 tramas de 4 bytes = 2 KB.
//
// La tarea pequeña (3 KB de pila, núcleo 0, prioridad 20 desde la v0.7.9: nada del programa la retrasa) solo pasa
// el sonido entre el DMA y la PSRAM (el anillo, o la copia descifrada al escuchar: v0.7.10), por trozos de 1 KB
// (también en la PSRAM): nunca toca la tarjeta ni el bus SPI. Cifrar, descifrar y escribir lo hace la tarea de
// fondo de crypto_esp.cpp (ui_grabadora.cpp). Al parar: la tarea avisa de que ha salido de su bucle, se borra (su
// pila se suelta al momento) y se desinstala el I2S (su DMA, también).
#include <Arduino.h>
#include <Wire.h>
#include <string.h>
#include "driver/gpio.h"
#include "driver/i2s.h"
#include "board.h"
#include "audio_esp.h"
#include "es7210.h"
#include "memoria.h"
#include "utilidades.h"

#define PILA_AUDIO  3072
#define PRIO_AUDIO  20             // por encima de todo lo del programa (por debajo del esp_timer y del Wi-Fi)
#define COLA_EVENTOS 8             // avisos del DMA (cola llena = un corte); unos 150 B de RAM interna
#define TROZO       1024           // bytes que se leen o escriben del I2S cada vez (PSRAM)
#define MIC_I2S     I2S_NUM_1
#define VOZ_I2S     I2S_NUM_0
// Registros del ES7210 que se escriben aquí (fuera del driver):
#define ES7210_DIR  ES7210_ADDRRES_00   // 0x40 (AD0 y AD1 a masa en el T-Deck Plus)
#define REG_RELOJES 0x01           // CLOCK OFF: un bit por reloj (0x00: todos encendidos; 0x7F: apagados)
#define REG_APAGAR  0x06           // POWER DOWN
#define REG_SDP2    0x12           // SDP INTERFACE CONFIG 2 (bit 5: SDOUT2 en alta impedancia; bit 4: SDOUT1)
#define REG_ID1     0x3D           // identificación: 0x72 (y 0x3E: 0x10)
#define REG_GAN1    0x43           // MIC1..4 GAIN (0x43..0x46): bit 4 = entrada elegida; bits 3..0 = ganancia
#define REG_POT1    0x47           // MIC1..4 POWER (0x47..0x4A)
#define REG_POT12   0x4B           // MIC12 POWER: polarización, ADC y PGA de los micrófonos 1 y 2 (0x4C: 3 y 4)
#define REG_POT34   0x4C
#define POT_ENC     0x0F           // encendidos (el valor del driver de Espressif)
#define POT_APAG    0xFF           // apagados
#define SIN_SALTO   0xFFFFFFFFu
#define SIN_SENAL_TRAMAS (GRAB_HZ * 3u / 10u)   // 0,3 s

enum ModoAudio : uint8_t { A_NADA = 0, A_MIC, A_MIC_FALSO, A_MIC_CRUDO, A_VOZ, A_VOZ_COPIA };

static volatile uint8_t s_modo = A_NADA;
static volatile bool s_parar = false, s_fuera = false;   // pedir que pare / ya salió de su bucle
static volatile bool s_fin_datos = false, s_terminada = false;
static volatile uint8_t s_vol = GRAB_VOL_DEF;
static volatile uint16_t s_ganancia = 256;
static TaskHandle_t s_tarea = nullptr;
static Anillo *s_anillo = nullptr;
static CopiaAudio *s_copia = nullptr;
static uint8_t *s_trozo = nullptr;         // PSRAM: 2 × TROZO (al sonar, el estéreo ocupa el doble)
static MedidorNivel *s_medidor = nullptr;  // PSRAM, solo mientras graba
static std::atomic<uint32_t> s_pico{0}, s_perdidos{0}, s_bytes{0};
static std::atomic<uint32_t> s_cortes{0}, s_vacios{0}, s_saturadas{0}, s_muestras{0};
static std::atomic<uint32_t> s_pos_copia{0}, s_salto{SIN_SALTO};
static std::atomic<uint32_t> s_vistas{0}, s_no_cero{0};   // tramas vistas y tramas con algo distinto de cero
static QueueHandle_t s_cola = nullptr;     // avisos del driver I2S (la crea y la borra él)
static uint32_t s_pila_min = 0, s_semilla = 0, s_i_falso = 0;
static uint16_t s_nivel = 0;
static uint8_t s_ruta = MIC_RUTA_12;
static uint8_t s_gan = 0;                    // ganancia del ES7210 puesta al empezar (0..14)
static uint16_t s_zum[ZUM_MAX] = {0, 0};     // tonos que quitar (v0.7.11)
static FiltroDc *s_filtro = nullptr;        // PSRAM, solo mientras graba (con las muescas del zumbido)
static es7210_dev_handle_t s_codec = nullptr;   // el driver (en la PSRAM; se crea la primera vez y se queda)
static const char *s_error = "";
static Es7210Lectura s_lect;

// Saca los avisos del driver y cuenta los de 'tipo' (cola del DMA llena: un trozo de sonido perdido) si 'cuentan'.
static void contar_cortes(i2s_event_type_t tipo, bool cuentan)
{
    i2s_event_t ev;
    while (s_cola && xQueueReceive(s_cola, &ev, 0) == pdTRUE)
        if (cuentan && ev.type == tipo) s_cortes++;
}

static void apuntar_nivel(uint16_t pico)
{
    if (pico > s_pico.load()) s_pico.store(pico);
    if (s_medidor) nivel_trozo(s_medidor, pico);
}

static void bucle_mic(bool crudo)
{
    while (!s_parar) {
        size_t leidos = 0;
        if (i2s_read(MIC_I2S, s_trozo, TROZO, &leidos, pdMS_TO_TICKS(100)) != ESP_OK || leidos < 4) {
            vTaskDelay(1);   // nunca un bucle sin esperar (el vigilante de la tarea inactiva del núcleo 0)
            continue;
        }
        contar_cortes(I2S_EVENT_RX_Q_OVF, true);
        size_t tramas = leidos / 4;
        // ¿Llega algo por esta pareja? (sin conectar, el pin con su resistencia a masa da ceros exactos)
        const uint32_t *w = (const uint32_t *)s_trozo;
        uint32_t no_cero = 0;
        for (size_t i = 0; i < tramas; i++)
            if (w[i]) no_cero++;
        s_no_cero += no_cero;
        s_vistas += (uint32_t)tramas;
        if (crudo) {   // (Diagnóstico) el estéreo tal cual
            uint32_t n = (uint32_t)tramas * 4, m = anillo_meter(s_anillo, s_trozo, n);
            s_bytes += m;
            if (m < n) s_perdidos += n - m;
            continue;
        }
        uint16_t p = 0;
        grab_mezclar((const int16_t *)s_trozo, tramas, (int16_t *)s_trozo, s_filtro, &p);   // (en el sitio)
        apuntar_nivel(p);
        const int16_t *mono = (const int16_t *)s_trozo;
        uint32_t sat = 0;
        for (size_t i = 0; i < tramas; i++)
            if (mono[i] >= 32000 || mono[i] <= -32000) sat++;
        s_saturadas += sat;
        s_muestras += (uint32_t)tramas;
        uint32_t n = (uint32_t)tramas * 2, m = anillo_meter(s_anillo, s_trozo, n);
        s_bytes += m;
        if (m < n) s_perdidos += n - m;
    }
}

static void bucle_mic_falso()
{
    const uint32_t MUESTRAS = 256;   // 16 ms, como los trozos del micrófono de verdad
    TickType_t t = xTaskGetTickCount();
    while (!s_parar) {
        vTaskDelayUntil(&t, pdMS_TO_TICKS(16));
        int16_t *m = (int16_t *)s_trozo;
        uint16_t p = 0;
        for (uint32_t i = 0; i < MUESTRAS; i++) {
            m[i] = grab_muestra_falsa(s_i_falso + i, s_semilla);
            uint16_t a = (uint16_t)(m[i] < 0 ? -(int32_t)m[i] : m[i]);
            if (a > p) p = a;
        }
        s_i_falso += MUESTRAS;
        apuntar_nivel(p);
        uint32_t m2 = anillo_meter(s_anillo, s_trozo, MUESTRAS * 2);
        s_bytes += m2;
        if (m2 < MUESTRAS * 2) s_perdidos += MUESTRAS * 2 - m2;
    }
}

// Envía 'n' bytes de s_trozo al DMA del altavoz (espera a que haya sitio).
static void escribir_voz(size_t n)
{
    size_t escrito = 0, total = 0;
    while (total < n && !s_parar) {
        if (i2s_write(VOZ_I2S, s_trozo + total, n - total, &escrito, pdMS_TO_TICKS(100)) != ESP_OK) break;
        total += escrito;
    }
}

static void bucle_voz()
{
    uint32_t vacio_desde = 0;
    bool empezado = false, vacio = false;
    while (!s_parar) {
        uint32_t hay = anillo_lleno(s_anillo) & ~1u;
        // Cola llena del DMA = sonó un trozo sin sonido nuevo. Antes de empezar y tras el último trozo es lo normal;
        // en medio, un corte (v0.7.10: también después de voz_fin_datos mientras quede sonido en el anillo).
        bool acabado = s_fin_datos && !hay;
        contar_cortes(I2S_EVENT_TX_Q_OVF, empezado && !acabado);
        if (!hay) {
            if (empezado && !s_fin_datos && !vacio) {
                vacio = true;
                s_vacios++;
            }
            if (s_fin_datos) {
                // Lo último que queda en el DMA (32 ms) termina de sonar antes de avisar.
                if (!vacio_desde) vacio_desde = millis();
                else if (millis() - vacio_desde > 120) s_terminada = true;
            }
            vTaskDelay(pdMS_TO_TICKS(5));
            continue;
        }
        vacio_desde = 0;
        vacio = false;
        if (!empezado) {
            contar_cortes(I2S_EVENT_TX_Q_OVF, false);   // los del silencio de antes de empezar, fuera
            empezado = true;
        }
        uint32_t k = hay < TROZO ? hay : TROZO;
        anillo_sacar(s_anillo, s_trozo, k);
        grab_a_estereo((const int16_t *)s_trozo, k / 2, s_vol, (int16_t *)s_trozo, s_ganancia);   // (de atrás hacia delante)
        escribir_voz(k * 2);
        s_bytes += k;
    }
}

// Desde la copia descifrada de la PSRAM (v0.7.10).
static void bucle_voz_copia()
{
    CopiaAudio *c = s_copia;
    uint32_t pos = s_pos_copia.load() & ~1u, fin_desde = 0;
    bool empezado = false, esperando = true, vacio = false;   // esperando: al empezar o tras un salto
    while (!s_parar) {
        uint32_t salto = s_salto.exchange(SIN_SALTO);
        if (salto != SIN_SALTO) {
            pos = (salto > c->n ? c->n : salto) & ~1u;
            s_pos_copia.store(pos);
            esperando = true;
            vacio = false;
            fin_desde = 0;
        }
        c->leyendo.store(pos, std::memory_order_relaxed);   // la tarea de fondo descifra primero lo de aquí
        bool al_final = pos >= c->n;
        contar_cortes(I2S_EVENT_TX_Q_OVF, empezado && !esperando && !al_final);
        if (al_final) {
            if (!fin_desde) fin_desde = millis();
            else if (millis() - fin_desde > 120) s_terminada = true;   // lo del DMA (32 ms) ya ha sonado
            vTaskDelay(pdMS_TO_TICKS(5));
            continue;
        }
        uint32_t k = copia_disponible(c, pos, TROZO) & ~1u;
        if (!k) {   // aún no está descifrado
            if (empezado && !esperando && !vacio) {
                vacio = true;
                s_vacios++;
            }
            vTaskDelay(pdMS_TO_TICKS(2));
            continue;
        }
        if (esperando) {
            contar_cortes(I2S_EVENT_TX_Q_OVF, false);   // el silencio de la espera no es un corte
            esperando = false;
        }
        vacio = false;
        empezado = true;
        memcpy(s_trozo, c->datos + pos, k);
        grab_a_estereo((const int16_t *)s_trozo, k / 2, s_vol, (int16_t *)s_trozo, s_ganancia);
        escribir_voz(k * 2);
        pos += k;
        s_pos_copia.store(pos);
        s_bytes += k;
    }
}

static void tarea_audio(void *)
{
    uint8_t modo = s_modo;
    if (modo == A_MIC || modo == A_MIC_CRUDO) bucle_mic(modo == A_MIC_CRUDO);
    else if (modo == A_MIC_FALSO) bucle_mic_falso();
    else if (modo == A_VOZ) bucle_voz();
    else if (modo == A_VOZ_COPIA) bucle_voz_copia();
    s_pila_min = uxTaskGetStackHighWaterMark(nullptr);
    s_fuera = true;
    for (;;) vTaskSuspend(nullptr);   // quien la paró la borra (así su pila se suelta al momento)
}

static bool arrancar_tarea(uint8_t modo)
{
    s_parar = false;
    s_fuera = false;
    s_modo = modo;
    s_pico.store(0);
    s_perdidos.store(0);
    s_bytes.store(0);
    s_cortes.store(0);
    s_vacios.store(0);
    s_saturadas.store(0);
    s_muestras.store(0);
    s_vistas.store(0);
    s_no_cero.store(0);
    s_tarea = nullptr;
    if (xTaskCreatePinnedToCore(tarea_audio, "audio", PILA_AUDIO, nullptr, PRIO_AUDIO, &s_tarea, 0) != pdPASS) {
        s_tarea = nullptr;
        s_error = "no hay RAM interna para la tarea del audio";
        return false;
    }
    return true;
}

static void parar_tarea()
{
    if (!s_tarea) return;
    s_parar = true;
    uint32_t t0 = millis();
    while (!s_fuera && millis() - t0 < 1000) delay(2);
    if (!s_fuera) vTaskSuspend(s_tarea);   // (no debería pasar: lo más que espera es 100 ms)
    vTaskDelete(s_tarea);
    s_tarea = nullptr;
}

static bool reservar_trozo()
{
    if (!s_trozo) s_trozo = (uint8_t *)mem_datos(2 * TROZO);
    if (!s_trozo) s_error = "no hay PSRAM para el audio";
    return s_trozo != nullptr;
}

static void soltar_trozo()
{
    if (s_trozo) {
        memset(s_trozo, 0, 2 * TROZO);   // era sonido: a cero
        free(s_trozo);
        s_trozo = nullptr;
    }
    free(s_medidor);   // (solo cuenta picos: nada que borrar)
    s_medidor = nullptr;
    if (s_filtro) {
        memset(static_cast<void *>(s_filtro), 0, sizeof(FiltroDc));   // (guarda las últimas muestras: a cero)
        free(s_filtro);
        s_filtro = nullptr;
    }
}

// --- Micrófono -------------------------------------------------------------------------------------------------
bool mic_presente()
{
    Wire.beginTransmission(ES7210_DIR);
    return Wire.endTransmission() == 0;
}

static void lectura_vacia()
{
    memset(&s_lect, 0, sizeof(s_lect));
    for (int i = 0; i < 2; i++) s_lect.id_sin[i] = s_lect.id_con[i] = s_lect.id_stop[i] = -1;
    s_lect.reg12_leido = -1;
    for (int i = 0; i < 4; i++) s_lect.ganancia[i] = -1;
}

// Escribe un registro entero (con el Wire de Arduino; la usa también el driver, ver lib/es7210_espressif/CAMBIOS.md).
// Cuenta las escrituras y las que el chip no confirma (Diagnóstico).
static esp_err_t escribir_reg(void *, uint8_t dir, uint8_t reg, uint8_t v)
{
    Wire.beginTransmission(dir);
    Wire.write(reg);
    Wire.write(v);
    bool ok = Wire.endTransmission() == 0;
    s_lect.escrituras++;
    if (!ok) s_lect.sin_ack++;
    return ok ? ESP_OK : ESP_FAIL;
}

static bool reg_poner(uint8_t reg, uint8_t v) { return escribir_reg(nullptr, ES7210_DIR, reg, v) == ESP_OK; }

// (Diagnóstico) Lee un registro; -1 si no contesta. Normalmente con «repeated start» (pedir el registro y leerlo en
// la misma transacción); 'con_stop': con un STOP en medio (dos transacciones), por si el chip solo lee así.
static int16_t leer_reg(uint8_t reg, bool con_stop)
{
    Wire.beginTransmission(ES7210_DIR);
    Wire.write(reg);
    if (Wire.endTransmission(con_stop) != 0) return -1;
    if (Wire.requestFrom((uint16_t)ES7210_DIR, (size_t)1, true) != 1) return -1;
    int v = Wire.read();
    return v < 0 ? (int16_t)-1 : (int16_t)v;
}

// Lo que se escribe en el registro 0x12 para cada pareja.
static uint8_t sdp2_de(uint8_t ruta)
{
    if (ruta == MIC_RUTA_34) return 0x10;     // SDOUT1 en alta impedancia
    if (ruta == MIC_RUTA_LOS4) return 0x00;   // las dos salidas a la vez (lo de hasta la v0.7.9)
    return 0x20;                              // SDOUT2 en alta impedancia
}

// Elige la pareja 'ruta' con la ganancia 'g' (0..14), con escrituras enteras: en sus dos entradas, la ganancia con el
// bit 4 (entrada elegida); en las otras dos, sin él; la otra pareja, apagada (polarización, ADC y PGA, como hacía el
// driver de LilyGo); y que hable solo su salida (0x12). Nada de esto impide grabar (ver arriba).
static void poner_pareja(uint8_t ruta, uint8_t g)
{
    bool p12 = ruta != MIC_RUTA_34, p34 = ruta != MIC_RUTA_12;
    for (uint8_t i = 0; i < 4; i++) {
        bool usa = i < 2 ? p12 : p34;
        s_lect.ganancia_esc[i] = (uint8_t)((usa ? 0x10 : 0x00) | (g & 0x0F));
        reg_poner((uint8_t)(REG_GAN1 + i), s_lect.ganancia_esc[i]);
    }
    reg_poner(REG_POT12, p12 ? POT_ENC : POT_APAG);
    reg_poner(REG_POT34, p34 ? POT_ENC : POT_APAG);
    s_lect.reg12 = sdp2_de(ruta);
    reg_poner(REG_SDP2, s_lect.reg12);
}

// (Diagnóstico) Con los relojes del I2S en marcha: la identificación de las dos formas y, con la que funcione (o con
// la normal, si ninguna), el 0x12 y las ganancias.
static void leer_en_marcha()
{
    for (uint8_t i = 0; i < 2; i++) {
        s_lect.id_con[i] = leer_reg((uint8_t)(REG_ID1 + i), false);
        s_lect.id_stop[i] = leer_reg((uint8_t)(REG_ID1 + i), true);
    }
    if (s_lect.id_con[0] == 0x72 && s_lect.id_con[1] == 0x10) s_lect.forma = 1;
    else if (s_lect.id_stop[0] == 0x72 && s_lect.id_stop[1] == 0x10) s_lect.forma = 2;
    else s_lect.forma = 0;
    bool stop = s_lect.forma == 2;
    s_lect.reg12_leido = leer_reg(REG_SDP2, stop);
    for (uint8_t i = 0; i < 4; i++) s_lect.ganancia[i] = leer_reg((uint8_t)(REG_GAN1 + i), stop);
}

// Configura el ES7210 (con los relojes del I2S ya en marcha): el driver de Espressif (reinicio, formato I2S de 16 bits,
// 16 kHz con MCLK = 256 × 16 kHz, polarización de 2,87 V, la ganancia de 'sens' y encendido), los relojes del chip y la
// pareja. false si el chip no confirma alguna escritura del driver.
static bool codec_empezar(uint8_t sens, uint8_t ruta)
{
    if (!s_codec) {
        es7210_i2c_config_t c;
        memset(&c, 0, sizeof(c));
        c.write_reg = escribir_reg;
        c.i2c_addr = ES7210_DIR;
        if (es7210_new_codec(&c, &s_codec) != ESP_OK) {
            s_codec = nullptr;
            s_error = "no hay PSRAM para el micrófono";
            return false;
        }
    }
    s_gan = grab_ganancia(sens);
    es7210_codec_config_t cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.sample_rate_hz = GRAB_HZ;
    cfg.mclk_ratio = 256;                     // el del I2S (I2S_MCLK_MULTIPLE_256)
    cfg.i2s_format = ES7210_I2S_FMT_I2S;
    cfg.bit_width = ES7210_I2S_BITS_16B;
    cfg.mic_bias = ES7210_MIC_BIAS_2V87;      // la de antes (0x70)
    cfg.mic_gain = (es7210_mic_gain_t)s_gan;
    cfg.flags.tdm_enable = 0;
    // Los relojes del chip, encendidos antes y después: codec_parar los apaga (0x01) y el reinicio por programa del
    // driver puede no tocar ese registro.
    reg_poner(REG_RELOJES, 0x00);
    if (es7210_config_codec(s_codec, &cfg) != ESP_OK) {
        s_error = "el micrófono (ES7210) no acepta la configuración";
        return false;
    }
    reg_poner(REG_RELOJES, 0x00);
    poner_pareja(ruta, s_gan);   // (nunca impide grabar)
    return true;
}

// Apaga el ES7210 (micrófonos, ADC, PGA y relojes), también con escrituras enteras.
static void codec_parar()
{
    for (uint8_t r = REG_POT1; r <= REG_POT34; r++) reg_poner(r, POT_APAG);   // 0x47..0x4C
    reg_poner(REG_RELOJES, 0x7F);
    reg_poner(REG_APAGAR, 0x07);
}

static bool i2s_mic_instalar()
{
    i2s_config_t c;
    memset(&c, 0, sizeof(c));
    c.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX);
    c.sample_rate = GRAB_HZ;
    c.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
    c.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;   // los dos micrófonos de la pareja: se suman
    c.communication_format = I2S_COMM_FORMAT_STAND_I2S;
    c.intr_alloc_flags = ESP_INTR_FLAG_LEVEL1;
    c.dma_buf_count = 8;
    c.dma_buf_len = 64;                                // 8 × 64 × 4 = 2 KB
    c.use_apll = false;
    c.tx_desc_auto_clear = true;
    c.fixed_mclk = 0;
    c.mclk_multiple = I2S_MCLK_MULTIPLE_256;
    c.bits_per_chan = I2S_BITS_PER_CHAN_16BIT;
    s_cola = nullptr;
    if (i2s_driver_install(MIC_I2S, &c, COLA_EVENTOS, &s_cola) != ESP_OK) {
        s_cola = nullptr;
        s_error = "no se pudo preparar el I2S del micrófono";
        return false;
    }
    i2s_pin_config_t p;
    memset(&p, 0, sizeof(p));
    p.mck_io_num = BOARD_ES7210_MCLK;
    p.bck_io_num = BOARD_ES7210_SCK;
    p.ws_io_num = BOARD_ES7210_LRCK;
    p.data_out_num = I2S_PIN_NO_CHANGE;
    p.data_in_num = BOARD_ES7210_DIN;
    if (i2s_set_pin(MIC_I2S, &p) != ESP_OK) {
        i2s_driver_uninstall(MIC_I2S);
        s_cola = nullptr;
        s_error = "no se pudieron poner los pines del micrófono";
        return false;
    }
    // Resistencia interna a masa en la entrada: si la salida elegida no está conectada, llegan ceros (no ruido).
    gpio_pulldown_en((gpio_num_t)BOARD_ES7210_DIN);
    i2s_zero_dma_buffer(MIC_I2S);
    return true;
}

static void i2s_mic_quitar()
{
    i2s_driver_uninstall(MIC_I2S);   // suelta el DMA (y su cola de avisos)
    s_cola = nullptr;
    gpio_pulldown_dis((gpio_num_t)BOARD_ES7210_DIN);
}

static bool mic_empezar_modo(Anillo *destino, uint8_t sens, uint8_t modo, uint8_t ruta, uint32_t semilla)
{
    s_error = "";
    if (s_modo != A_NADA || !destino) {
        s_error = "el audio ya está en marcha";
        return false;
    }
    if (!reservar_trozo()) return false;
    if (modo != A_MIC_CRUDO) {
        s_medidor = (MedidorNivel *)mem_datos(sizeof(MedidorNivel));
        s_filtro = (FiltroDc *)mem_datos(sizeof(FiltroDc));
        if (!s_medidor || !s_filtro) {
            soltar_trozo();
            s_error = "no hay PSRAM para el audio";
            return false;
        }
        nivel_empezar(s_medidor);
    }
    s_nivel = 0;
    s_anillo = destino;
    if (s_filtro) {   // (en el modo crudo no hay filtro)
        *s_filtro = FiltroDc();
        grab_filtro_zumbido(s_filtro, s_zum);   // (v0.7.11)
    }
    s_semilla = semilla;
    s_i_falso = 0;
    if (modo == A_MIC_FALSO) {
        if (!arrancar_tarea(A_MIC_FALSO)) {
            s_modo = A_NADA;
            soltar_trozo();
            return false;
        }
        return true;
    }
    if (!mic_presente()) {
        s_error = "el micrófono (ES7210) no responde";
        soltar_trozo();
        return false;
    }
    lectura_vacia();
    for (uint8_t i = 0; i < 2; i++) s_lect.id_sin[i] = leer_reg((uint8_t)(REG_ID1 + i), false);   // (Diagnóstico)
    if (!i2s_mic_instalar()) {   // primero los relojes (MCLK, BCLK y LRCK)…
        soltar_trozo();
        return false;
    }
    bool ok = codec_empezar(sens, ruta);   // …y después el chip
    if (!ok && s_codec) {                  // (otra vez, por si el bus I2C falló un momento)
        delay(10);
        ok = codec_empezar(sens, ruta);
    }
    if (!ok) {
        i2s_mic_quitar();
        codec_parar();
        soltar_trozo();
        return false;
    }
    leer_en_marcha();
    if (s_cola) xQueueReset(s_cola);   // los avisos de cola llena de mientras se configuraba el chip no son cortes
    if (!arrancar_tarea(modo)) {
        s_modo = A_NADA;
        i2s_mic_quitar();
        codec_parar();
        soltar_trozo();
        return false;
    }
    return true;
}

bool mic_empezar(Anillo *destino, uint8_t sens, bool falso, uint32_t semilla)
{
    return mic_empezar_modo(destino, sens, falso ? A_MIC_FALSO : A_MIC, s_ruta, semilla);
}

bool mic_empezar_crudo(Anillo *destino, uint8_t sens, uint8_t ruta)
{
    return mic_empezar_modo(destino, sens, A_MIC_CRUDO, ruta < MIC_RUTA_N ? ruta : (uint8_t)MIC_RUTA_12, 0);
}

void mic_parar()
{
    uint8_t modo = s_modo;
    if (modo != A_MIC && modo != A_MIC_FALSO && modo != A_MIC_CRUDO) return;
    parar_tarea();
    if (modo != A_MIC_FALSO) {
        i2s_mic_quitar();
        codec_parar();
    }
    if (s_medidor) s_nivel = nivel_resultado(s_medidor);
    s_modo = A_NADA;
    s_anillo = nullptr;
    soltar_trozo();
}

bool mic_activo() { return s_modo == A_MIC || s_modo == A_MIC_FALSO || s_modo == A_MIC_CRUDO; }
uint16_t mic_tomar_pico() { return (uint16_t)s_pico.exchange(0); }
uint32_t mic_perdidos() { return s_perdidos.load(); }
void mic_poner_ruta(uint8_t ruta) { s_ruta = ruta < MIC_RUTA_N ? ruta : (uint8_t)MIC_RUTA_12; }
uint8_t mic_ruta() { return s_ruta; }
uint16_t mic_nivel() { return s_nivel; }

bool mic_sin_senal()
{
    if (s_modo != A_MIC && s_modo != A_MIC_CRUDO) return false;
    return s_vistas.load() >= SIN_SENAL_TRAMAS && s_no_cero.load() == 0;
}

bool mic_cambiar_ruta(uint8_t ruta)
{
    if ((s_modo != A_MIC && s_modo != A_MIC_CRUDO) || ruta >= MIC_RUTA_N) return false;
    poner_pareja(ruta, s_gan);
    leer_en_marcha();
    s_ruta = ruta;
    s_no_cero.store(0);
    s_vistas.store(0);
    return true;
}

void mic_lectura(Es7210Lectura *l) { *l = s_lect; }

void mic_poner_zumbido(const uint16_t hz[ZUM_MAX])
{
    for (uint32_t i = 0; i < ZUM_MAX; i++) s_zum[i] = hz ? hz[i] : 0;
}

// --- Voz -------------------------------------------------------------------------------------------------------
static bool i2s_voz_instalar()
{
    i2s_config_t c;
    memset(&c, 0, sizeof(c));
    c.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX);
    c.sample_rate = GRAB_HZ;
    c.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
    c.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
    c.communication_format = I2S_COMM_FORMAT_STAND_I2S;
    c.intr_alloc_flags = 0;
    c.dma_buf_count = 4;
    c.dma_buf_len = 128;                               // 4 × 128 × 4 = 2 KB
    c.use_apll = false;
    c.tx_desc_auto_clear = true;                       // si falta sonido, silencio (no un zumbido)
    s_cola = nullptr;
    if (i2s_driver_install(VOZ_I2S, &c, COLA_EVENTOS, &s_cola) != ESP_OK) {
        s_cola = nullptr;
        s_error = "no se pudo preparar el altavoz";
        return false;
    }
    i2s_pin_config_t p;
    memset(&p, 0, sizeof(p));
    p.mck_io_num = I2S_PIN_NO_CHANGE;
    p.bck_io_num = BOARD_I2S_BCK;
    p.ws_io_num = BOARD_I2S_WS;
    p.data_out_num = BOARD_I2S_DOUT;
    p.data_in_num = I2S_PIN_NO_CHANGE;
    if (i2s_set_pin(VOZ_I2S, &p) != ESP_OK) {
        i2s_driver_uninstall(VOZ_I2S);
        s_cola = nullptr;
        s_error = "no se pudieron poner los pines del altavoz";
        return false;
    }
    i2s_zero_dma_buffer(VOZ_I2S);
    return true;
}

static bool voz_empezar_modo(uint8_t modo, uint8_t vol, uint16_t ganancia)
{
    sonido_parar();   // los pitidos sueltan su I2S (es el mismo altavoz)
    if (!reservar_trozo()) return false;
    s_vol = vol > GRAB_VOL_MAX ? GRAB_VOL_MAX : vol;
    s_ganancia = ganancia ? ganancia : 256;
    s_fin_datos = false;
    s_terminada = false;
    if (!i2s_voz_instalar()) {
        soltar_trozo();
        return false;
    }
    if (!arrancar_tarea(modo)) {
        s_modo = A_NADA;
        i2s_driver_uninstall(VOZ_I2S);
        s_cola = nullptr;
        soltar_trozo();
        return false;
    }
    return true;
}

bool voz_empezar(Anillo *origen, uint8_t vol, uint16_t ganancia)
{
    s_error = "";
    if (s_modo != A_NADA || !origen) {
        s_error = "el audio ya está en marcha";
        return false;
    }
    s_anillo = origen;
    s_copia = nullptr;
    if (voz_empezar_modo(A_VOZ, vol, ganancia)) return true;
    s_anillo = nullptr;
    return false;
}

bool voz_empezar_copia(CopiaAudio *copia, uint32_t pos, uint8_t vol, uint16_t ganancia)
{
    s_error = "";
    if (s_modo != A_NADA || !copia || !copia->datos) {
        s_error = "el audio ya está en marcha";
        return false;
    }
    s_copia = copia;
    s_anillo = nullptr;
    s_pos_copia.store((pos > copia->n ? copia->n : pos) & ~1u);
    s_salto.store(SIN_SALTO);
    copia->leyendo.store(s_pos_copia.load());
    if (voz_empezar_modo(A_VOZ_COPIA, vol, ganancia)) return true;
    s_copia = nullptr;
    return false;
}

void voz_ir_a(uint32_t pos)
{
    if (s_modo != A_VOZ_COPIA || !s_copia) return;
    s_copia->leyendo.store(pos);   // (la tarea de fondo se pone ya con lo de allí)
    s_salto.store(pos & ~1u);
}

uint32_t voz_posicion()
{
    uint32_t s = s_salto.load();
    return s != SIN_SALTO ? s : s_pos_copia.load();
}

void voz_volumen(uint8_t vol) { s_vol = vol > GRAB_VOL_MAX ? GRAB_VOL_MAX : vol; }
void voz_fin_datos() { s_fin_datos = true; }
bool voz_terminada() { return (s_modo == A_VOZ || s_modo == A_VOZ_COPIA) && s_terminada; }
bool voz_activa() { return s_modo == A_VOZ || s_modo == A_VOZ_COPIA; }

void voz_parar()
{
    if (s_modo != A_VOZ && s_modo != A_VOZ_COPIA) return;
    parar_tarea();
    i2s_driver_uninstall(VOZ_I2S);
    s_cola = nullptr;
    s_modo = A_NADA;
    s_anillo = nullptr;
    s_copia = nullptr;
    soltar_trozo();
}

uint32_t audio_bytes() { return s_bytes.load(); }
void audio_calidad(AudioCalidad *c)
{
    c->cortes = s_cortes.load();
    c->vacios = s_vacios.load();
    c->saturadas = s_saturadas.load();
    c->muestras = s_muestras.load();
}
uint32_t audio_pila_min() { return s_pila_min; }
const char *audio_error() { return s_error; }
