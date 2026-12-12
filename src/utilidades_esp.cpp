// utilidades_esp.cpp — Lo de las Utilidades que es propio del T-Deck (ver utilidades.h):
//  - el altavoz (amplificador MAX98357A por I2S, pines de board.h: WS 5, BCK 7, DOUT 6);
//  - la batería (ADC del GPIO 4, con un divisor de tensión 1:2 en la placa).
#include <Arduino.h>
#include <math.h>
#include <string.h>
#include "driver/i2s.h"
#include "board.h"
#include "crypto.h"
#include "audio_esp.h"
#include "utilidades.h"

// --- Altavoz -------------------------------------------------------------------------------------------
// 8000 muestras por segundo, 16 bits, estéreo (el amplificador mezcla los dos canales).
// DMA: 4 búferes de 128 tramas de 4 bytes = 2 KB de RAM interna (solo mientras suena).
static const uint32_t FRECUENCIA = 8000;
static const int DMA_BUFERES = 4, DMA_TRAMAS = 128;
static const int16_t VOLUMEN = 9000;   // de 32767

static bool s_i2s = false;
static Tono s_tonos[8];
static uint8_t s_n = 0, s_veces = 0, s_i = 0;
static uint32_t s_quedan = 0;        // muestras que faltan del tono actual
static float s_fase = 0;
static bool s_tocando = false;
static uint32_t s_fin_ms = 0;        // cuándo soltar el I2S (tras vaciarse el DMA)

static bool instalar()
{
    if (s_i2s) return true;
    i2s_config_t c;
    memset(&c, 0, sizeof(c));
    c.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX);
    c.sample_rate = FRECUENCIA;
    c.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
    c.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
    c.communication_format = I2S_COMM_FORMAT_STAND_I2S;
    c.intr_alloc_flags = 0;
    c.dma_buf_count = DMA_BUFERES;
    c.dma_buf_len = DMA_TRAMAS;
    c.use_apll = false;
    c.tx_desc_auto_clear = true;   // si falta comida, suena silencio (no un zumbido)
    if (i2s_driver_install(I2S_NUM_0, &c, 0, nullptr) != ESP_OK) return false;
    i2s_pin_config_t p;
    memset(&p, 0, sizeof(p));
    p.mck_io_num = I2S_PIN_NO_CHANGE;
    p.bck_io_num = BOARD_I2S_BCK;
    p.ws_io_num = BOARD_I2S_WS;
    p.data_out_num = BOARD_I2S_DOUT;
    p.data_in_num = I2S_PIN_NO_CHANGE;
    if (i2s_set_pin(I2S_NUM_0, &p) != ESP_OK) {
        i2s_driver_uninstall(I2S_NUM_0);
        return false;
    }
    i2s_zero_dma_buffer(I2S_NUM_0);
    s_i2s = true;
    return true;
}

static void desinstalar()
{
    if (!s_i2s) return;
    i2s_driver_uninstall(I2S_NUM_0);   // suelta la memoria DMA
    s_i2s = false;
}

static void siguiente_tono()
{
    while (s_i < s_n || s_veces > 1) {
        if (s_i >= s_n) {   // otra vuelta del patrón
            s_i = 0;
            s_veces--;
        }
        const Tono &t = s_tonos[s_i++];
        s_quedan = (uint32_t)t.ms * FRECUENCIA / 1000;
        if (s_quedan) return;
    }
    s_quedan = 0;
    s_tocando = false;
    s_fin_ms = millis() + 150;   // lo que queda en el DMA (64 ms) termina de sonar
}

bool sonido_tocar(const Tono *tonos, uint8_t n, uint8_t veces)
{
    if (!tonos || !n || !veces) return false;
    if (voz_activa()) voz_parar();   // (0.7.8) un aviso, p. ej. la alarma del temporizador, corta la grabación que suena
    if (n > sizeof(s_tonos) / sizeof(s_tonos[0])) n = sizeof(s_tonos) / sizeof(s_tonos[0]);
    if (!instalar()) return false;
    memcpy(s_tonos, tonos, n * sizeof(Tono));
    s_n = n;
    s_veces = veces;
    s_i = 0;
    s_fase = 0;
    s_tocando = true;
    siguiente_tono();
    sonido_loop();
    return true;
}

void sonido_parar()
{
    s_tocando = false;
    s_quedan = 0;
    desinstalar();
}

bool sonido_sonando() { return s_tocando; }
bool sonido_instalado() { return s_i2s; }

void sonido_loop()
{
    if (!s_i2s) return;
    if (!s_tocando) {
        if ((int32_t)(millis() - s_fin_ms) >= 0) desinstalar();
        return;
    }
    int16_t buf[DMA_TRAMAS * 2];
    for (int vuelta = 0; vuelta < DMA_BUFERES && s_tocando; vuelta++) {
        uint16_t hz = s_tonos[s_i ? s_i - 1 : 0].hz;
        uint32_t k = s_quedan < (uint32_t)DMA_TRAMAS ? s_quedan : (uint32_t)DMA_TRAMAS;
        float paso = 2.0f * (float)M_PI * hz / FRECUENCIA;
        for (uint32_t i = 0; i < k; i++) {
            int16_t v = hz ? (int16_t)(VOLUMEN * sinf(s_fase)) : 0;
            s_fase += paso;
            if (s_fase > 2.0f * (float)M_PI) s_fase -= 2.0f * (float)M_PI;
            buf[2 * i] = buf[2 * i + 1] = v;
        }
        size_t escrito = 0;
        i2s_write(I2S_NUM_0, buf, k * 4, &escrito, 0);   // sin esperar: lo que quepa
        uint32_t tramas = (uint32_t)(escrito / 4);
        if (tramas < k) {   // el DMA está lleno: lo que no cupo se repetirá en la vuelta siguiente
            s_fase -= paso * (k - tramas);
            s_quedan -= tramas;
            return;
        }
        s_quedan -= tramas;
        if (!s_quedan) siguiente_tono();
    }
}

// --- Batería -----------------------------------------------------------------------------------------
bool bateria_leer_mv(uint32_t *mv)
{
    cripto_adc_tomar();   // el TRNG usa el ADC: nunca a la vez
    analogSetPinAttenuation(BOARD_BAT_ADC, ADC_11db);
    uint32_t s = 0;
    for (int i = 0; i < 8; i++) s += analogReadMilliVolts(BOARD_BAT_ADC);
    cripto_adc_soltar();
    *mv = s / 8 * 2;   // divisor 1:2 de la placa
    return *mv > 1000 && *mv < 5500;
}
