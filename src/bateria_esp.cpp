// bateria_esp.cpp — El indicador de batería en el T-Deck: el ADC, la NVS y la calibración por
// descarga. Los cálculos están en bateria.cpp (también en la Pi).
//
// La calibración de fábrica del ADC viene grabada en el chip: esp_adc_cal_characterize() SOLO la lee (CERO
// BLOQUEOS: aquí nunca se escribe ni se quema nada). Se prepara una vez, no en cada lectura.
// El ADC lo usa también el TRNG (bootloader_random): cada medida va con su cerrojo (cripto_adc_tomar/soltar).
// Memoria: todo en la PSRAM (mem_reservar); en la RAM interna fija solo queda el puntero s_b.
#include <Arduino.h>
#include <Preferences.h>
#include <esp_adc_cal.h>
#include <stdio.h>
#include <string.h>

#include "audio_esp.h"
#include "bateria.h"
#include "board.h"
#include "crypto.h"
#include "memoria.h"
#include "registro.h"
#include "storage.h"
#include "storage_seguro.h"
#include "textos.h"
#include "utilidades.h"
#include "version.h"

namespace {
const char *NS = "boveda";
const char *CLAVE = "bat";
const uint32_t CADA_MS = 5000;        // una medida cada 5 s
const uint32_t CAL_CADA_MS = 60000;   // en la calibración, una línea por minuto
const int MUESTRAS = 64;

struct BatEsp {
    BatEstado e;
    esp_adc_cal_characteristics_t chars;
    uint8_t tipo;            // la calibración de fábrica que tiene el chip (bateria_tipo_calibracion)
    bool terminar_mirado;    // ya se miró si había una descarga a medias (una vez por arranque)
    bool cal_activa;         // la descarga va en este arranque
    uint32_t t_medida;
    uint32_t t_cal;
    uint32_t cal_min;
    char cal_ruta[REGISTRO_RUTA_MAX];
    uint16_t muestras[MUESTRAS];
};
BatEsp *s_b = nullptr;

BatConfig config_por_defecto()
{
    BatConfig c;
    memset(&c, 0, sizeof(c));
    c.version = BAT_CONFIG_VERSION;
    c.mostrar = BAT_VER_PCT;
    c.factor = BAT_FACTOR_DEF;
    return c;
}

bool guardar(const BatConfig &c)
{
    Preferences p;
    if (!p.begin(NS, false)) return false;
    bool ok = p.putBytes(CLAVE, &c, sizeof(c)) == sizeof(c);
    p.end();
    return ok;
}

// Tras cambiar el factor o la curva, lo mostrado se vuelve a calcular desde la lectura (el primer minuto puede subir).
void config_cambiada()
{
    s_b->e.pct = -1;
    s_b->e.mv = 0;
    s_b->e.t_leido = millis();
}

bool con_carga() { return cripto_wifi_encendido() || mic_activo() || voz_activa() || sonido_sonando(); }

void ruta_cal(unsigned num, char *out, size_t n)
{
    snprintf(out, n, NO_T("%s" DIR_REGISTRO "/v" BOVEDA_VERSION "/bateria_v" BOVEDA_VERSION "_%03u.txt"), ss_raiz(),
             num);
}

void apuntar_cal(const char *txt)
{
    if (s_b->cal_ruta[0]) registro_anadir(s_b->cal_ruta, txt);
}
}   // namespace

void bateria_iniciar()
{
    if (s_b) return;
    s_b = (BatEsp *)mem_reservar(sizeof(BatEsp));
    if (!s_b) return;
    BatConfig c = config_por_defecto();
    Preferences p;
    if (p.begin(NS, true)) {
        BatConfig l;
        if (p.getBytesLength(CLAVE) == sizeof(l) && p.getBytes(CLAVE, &l, sizeof(l)) == sizeof(l) &&
            l.version == BAT_CONFIG_VERSION) {
            c = l;
            if (c.mostrar > BAT_VER_AMBOS) c.mostrar = BAT_VER_PCT;
            if (c.factor < BAT_FACTOR_MIN || c.factor > BAT_FACTOR_MAX) c.factor = BAT_FACTOR_DEF;
        }
        p.end();
    }
    bat_reiniciar(s_b->e, c);
    esp_adc_cal_value_t t =
        esp_adc_cal_characterize(ADC_UNIT_1, ADC_ATTEN_DB_11, ADC_WIDTH_BIT_12, 1100, &s_b->chars);
    switch (t) {
    case ESP_ADC_CAL_VAL_EFUSE_VREF: s_b->tipo = 1; break;
    case ESP_ADC_CAL_VAL_EFUSE_TP: s_b->tipo = 2; break;
    case ESP_ADC_CAL_VAL_EFUSE_TP_FIT: s_b->tipo = 3; break;
    default: s_b->tipo = 0; break;
    }
}

const BatEstado *bateria_estado() { return s_b ? &s_b->e : nullptr; }

uint8_t bateria_tipo_calibracion() { return s_b ? s_b->tipo : 0; }

bool bateria_leer_crudo(uint32_t *crudo)
{
    *crudo = 0;
    if (!s_b) return false;
    cripto_adc_tomar();   // el TRNG usa el ADC: nunca a la vez
    analogSetPinAttenuation(BOARD_BAT_ADC, ADC_11db);
    for (int i = 0; i < MUESTRAS; i++) s_b->muestras[i] = (uint16_t)analogRead(BOARD_BAT_ADC);
    cripto_adc_soltar();
    for (int i = 0; i < MUESTRAS; i++)
        s_b->muestras[i] = (uint16_t)esp_adc_cal_raw_to_voltage(s_b->muestras[i], &s_b->chars);
    *crudo = bat_media_recortada(s_b->muestras, MUESTRAS) * 2;   // divisor 1:2 de la placa
    return *crudo > 1000 && *crudo < 5500;
}

// La lectura de siempre (Estado del equipo, la Grabadora): ya corregida con el factor.
bool bateria_leer_mv(uint32_t *mv)
{
    uint32_t c = 0;
    if (!s_b) bateria_iniciar();
    bool ok = bateria_leer_crudo(&c);
    *mv = s_b ? bat_corregir(s_b->e.cfg, c) : c;
    return ok;
}

bool bateria_set_mostrar(uint8_t m)
{
    if (!s_b || m > BAT_VER_AMBOS) return false;
    s_b->e.cfg.mostrar = m;
    return guardar(s_b->e.cfg);
}

int bateria_llena_ahora(uint16_t *factor)
{
    if (!s_b) return BAT_LLENA_SIN_LECTURA;
    BatEstado &e = s_b->e;
    if (e.cable) return BAT_LLENA_CABLE;
    if (!e.leido || millis() - e.t_leido < 30000) return BAT_LLENA_ESPERA;
    uint16_t f = 0;
    if (!bat_factor_llena((uint32_t)(e.crudo_f + 0.5f), &f)) return BAT_LLENA_RARA;
    BatConfig c = e.cfg;
    c.factor = f;
    c.ajustado = 1;
    if (!guardar(c)) return BAT_LLENA_NVS;
    e.cfg = c;
    config_cambiada();
    if (factor) *factor = f;
    return BAT_LLENA_OK;
}

bool bateria_quitar_ajuste()
{
    if (!s_b) return false;
    BatConfig c = s_b->e.cfg;
    c.factor = BAT_FACTOR_DEF;
    c.ajustado = 0;
    if (!guardar(c)) return false;
    s_b->e.cfg = c;
    config_cambiada();
    return true;
}

bool bateria_quitar_curva()
{
    if (!s_b) return false;
    BatConfig c = s_b->e.cfg;
    c.curva_ok = 0;
    if (!guardar(c)) return false;
    s_b->e.cfg = c;
    config_cambiada();
    return true;
}

bool bateria_cal_en_marcha() { return s_b && s_b->cal_activa; }
uint32_t bateria_cal_minutos() { return s_b && s_b->cal_activa ? s_b->cal_min : 0; }

bool bateria_cal_empezar(char *ruta, size_t n)
{
    if (ruta && n) ruta[0] = 0;
    if (!s_b || s_b->e.cable || !storage_sd_lista()) return false;
    const size_t N = 1600;
    char *t = (char *)mem_reservar(N);
    if (!t) return false;
    size_t u = registro_cabecera(t, N, TXT(BAT_CAL_TITULO));
    snprintf(t + u, N - u, TXT(BAT_CAL_CABECERA), (unsigned)s_b->e.cfg.factor, (unsigned)s_b->tipo);
    unsigned num = registro_nuevo_contado("bateria", t, s_b->cal_ruta, sizeof(s_b->cal_ruta));
    mem_liberar(t);
    if (!num) return false;
    BatConfig c = s_b->e.cfg;
    c.calibrando = 1;
    c.cal_num = (uint16_t)num;
    if (!guardar(c)) {
        s_b->cal_ruta[0] = 0;
        return false;
    }
    s_b->e.cfg = c;
    s_b->cal_activa = true;
    s_b->cal_min = 0;
    s_b->t_cal = millis() - CAL_CADA_MS;   // la primera línea, ya
    if (ruta) snprintf(ruta, n, "%s", registro_en_tarjeta(s_b->cal_ruta));
    return true;
}

static void cal_parar(const char *motivo)
{
    if (!s_b) return;
    if (motivo) apuntar_cal(motivo);
    s_b->cal_activa = false;
    s_b->cal_ruta[0] = 0;
    BatConfig c = s_b->e.cfg;
    c.calibrando = 0;
    guardar(c);
    s_b->e.cfg = c;
}

void bateria_cal_cancelar() { cal_parar(TXT(BAT_CAL_CANCELADA_LINEA)); }

int bateria_cal_terminar()
{
    if (!s_b || !s_b->e.cfg.calibrando || s_b->cal_activa || !storage_sd_lista()) return 0;
    char ruta[REGISTRO_RUTA_MAX];
    ruta_cal(s_b->e.cfg.cal_num, ruta, sizeof(ruta));
    uint16_t *mv = (uint16_t *)mem_reservar((BAT_CAL_MAX_MIN + 1) * 3 * sizeof(uint16_t));   // (+ el trabajo)
    size_t n = 0;
    if (mv) {
        ss_bloquear();
        FILE *f = fopen(ruta, "r");
        if (f) {
            char linea[64];
            while (fgets(linea, sizeof(linea), f)) {
                uint32_t m = 0, v = 0;
                if (!bat_leer_linea(linea, &m, &v) || m > BAT_CAL_MAX_MIN) continue;
                mv[m] = (uint16_t)v;
                if (m + 1 > n) n = m + 1;
            }
            fclose(f);
        }
        ss_desbloquear();
    }
    BatConfig c = s_b->e.cfg;
    uint16_t curva[BAT_PUNTOS];
    bool ok = mv && bat_calcular_curva(mv, n, curva, mv + BAT_CAL_MAX_MIN + 1);
    mem_liberar(mv);
    c.calibrando = 0;
    if (ok) {
        memcpy(c.curva, curva, sizeof(curva));
        c.curva_ok = 1;
        c.cal_minutos = (uint16_t)n;
    }
    ok = guardar(c) && ok;
    s_b->e.cfg = c;
    if (ok) config_cambiada();
    // El resultado, al final del archivo (solo números).
    char t[400];
    if (ok) {
        int k = snprintf(t, sizeof(t), TXT(BAT_CAL_RESULTADO_LINEA), (unsigned)n);
        for (int i = 0; i < BAT_PUNTOS && k > 0 && (size_t)k < sizeof(t); i++)
            k += snprintf(t + k, sizeof(t) - k, NO_T(" %u"), (unsigned)curva[i]);
        if (k > 0 && (size_t)k < sizeof(t) - 1) snprintf(t + k, sizeof(t) - k, NO_T("\n"));
    } else {
        snprintf(t, sizeof(t), TXT(BAT_CAL_NO_VALE_LINEA), (unsigned)n);
    }
    char r[REGISTRO_RUTA_MAX];
    snprintf(r, sizeof(r), "%s", ruta);
    registro_anadir(r, t);
    return ok ? 1 : -1;
}

void bateria_tick()
{
    if (!s_b) return;
    uint32_t ahora = millis();
    if (!s_b->terminar_mirado && storage_sd_lista()) {
        s_b->terminar_mirado = true;
        bateria_cal_terminar();
    }
    if (s_b->t_medida && ahora - s_b->t_medida < CADA_MS) return;
    s_b->t_medida = ahora ? ahora : 1;
    // Con la radio encendida (también la de Transferir) no se toca el ADC: se queda lo último medido.
    if (cripto_wifi_encendido()) return;
    uint32_t crudo = 0;
    if (!bateria_leer_crudo(&crudo)) return;
    bat_nueva_lectura(s_b->e, crudo, con_carga(), ahora);
    if (s_b->cal_activa) {
        if (s_b->e.cable) {
            cal_parar(TXT(BAT_CAL_CABLE_LINEA));
            return;
        }
        if (ahora - s_b->t_cal >= CAL_CADA_MS) {
            s_b->t_cal += CAL_CADA_MS;
            if (ahora - s_b->t_cal >= CAL_CADA_MS) s_b->t_cal = ahora;   // (no se acumulan atrasos)
            char l[24];
            snprintf(l, sizeof(l), NO_T("%lu;%lu\n"), (unsigned long)s_b->cal_min, (unsigned long)crudo);
            apuntar_cal(l);
            s_b->cal_min++;
            if (s_b->cal_min > BAT_CAL_MAX_MIN) cal_parar(TXT(BAT_CAL_DEMASIADO_LINEA));
        }
    }
}
