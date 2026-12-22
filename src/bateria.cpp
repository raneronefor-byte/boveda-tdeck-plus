// bateria.cpp — Cálculos del indicador de batería. Sin Arduino: también en la Pi.
//
// Cómo se mide (bateria_esp.cpp): cada 5 s, 64 lecturas del ADC con la calibración de fábrica; aquí se quitan las
// más raras (bat_media_recortada) y se suavizan con un filtro. La lectura es la tensión que llega al aparato:
//  - Con el cable, la del USB menos un diodo (≈ 4,4–4,5 V en la lectura): la batería no se puede medir, pero se sabe
//    que hay cable (BAT_CABLE_ENTRA/SALE, con histéresis).
//  - Con carga (Wi-Fi, grabar, altavoz) la tensión baja. Al empezar la carga se mide cuánto baja (5 s después) y,
//    mientras dura, se suma a lo leído: así una grabación de 2 horas sigue bajando el porcentaje sin dar saltos. Al
//    acabar, 20 s sin leer (la batería se recupera).
//  - Sin cable, el porcentaje (y el voltaje mostrado) nunca sube, salvo el primer minuto de cada medida.
//
// El ×2 del divisor marca de menos (unos 5 %): Meshtastic usa 2,11 en vez de 2 para el T-Deck, y en los informes de
// la Pi, con el cable, la lectura daba 4,42–4,52 V cuando el USB menos el diodo es de unos 4,6–4,7 V (≈ 0,955). Por
// defecto se corrige un 5 % (BAT_FACTOR_DEF); «Batería llena ahora» lo ajusta a cada T-Deck.
#include "bateria.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "idioma.h"
#include "textos.h"

static const uint32_t ESPERA_CABLE_MS = 10000;   // tras quitar el cable, la tensión se asienta
static const uint32_t ESPERA_CARGA_MS = 5000;    // la carga acaba de empezar: aún no se sabe cuánto baja
static const uint32_t RECUPERA_MS = 20000;       // la carga acaba de terminar: la batería se recupera
static const uint32_t CALIENTE_MS = 60000;       // el primer minuto de una medida puede subir y bajar
static const float FILTRO = 0.25f;               // cuánto pesa cada lectura nueva
static const float PASO_MAX = 60.0f;             // mV: una lectura rara no mueve más que esto
static const float CAIDA_MAX = 400.0f;           // mV: más caída que esto es una lectura rara

static int comparar_u16(const void *a, const void *b)
{
    uint16_t x = *(const uint16_t *)a, y = *(const uint16_t *)b;
    return x < y ? -1 : x > y ? 1 : 0;
}

uint32_t bat_media_recortada(uint16_t *v, size_t n)
{
    if (!n) return 0;
    qsort(v, n, sizeof(v[0]), comparar_u16);
    size_t q = n / 4, desde = q, hasta = n - q;
    if (hasta <= desde) {
        desde = 0;
        hasta = n;
    }
    uint64_t s = 0;
    for (size_t i = desde; i < hasta; i++) s += v[i];
    return (uint32_t)((s + (hasta - desde) / 2) / (hasta - desde));
}

void bat_reiniciar(BatEstado &e, const BatConfig &cfg)
{
    memset(&e, 0, sizeof(e));
    e.cfg = cfg;
    e.pct = -1;
}

uint32_t bat_corregir(const BatConfig &c, uint32_t crudo)
{
    uint32_t f = (c.factor >= BAT_FACTOR_MIN && c.factor <= BAT_FACTOR_MAX) ? c.factor : BAT_FACTOR_DEF;
    return (uint32_t)(((uint64_t)crudo * f + 5000) / 10000);
}

static int pct_de(const BatEstado &e, float crudo)
{
    uint32_t c = crudo > 0 ? (uint32_t)(crudo + 0.5f) : 0;
    if (e.cfg.curva_ok) return bat_pct_curva(c, e.cfg.curva);
    return bat_pct_curva(bat_corregir(e.cfg, c), BAT_CURVA_LITIO);
}

// Lo mostrado: en el primer minuto de la medida sigue a la lectura; después, solo baja.
static void mostrar(BatEstado &e, uint32_t ahora)
{
    int p = pct_de(e, e.crudo_f);
    uint32_t mv = bat_corregir(e.cfg, (uint32_t)(e.crudo_f + 0.5f));
    bool caliente = ahora - e.t_leido < CALIENTE_MS;
    if (e.pct < 0 || caliente || p < e.pct) e.pct = (int16_t)p;
    // El voltaje, de 10 en 10 mV: cambia cuando se aparta 8 mV o más de lo mostrado (así no baila entre dos).
    uint32_t redondo = (mv + 5) / 10 * 10;
    if (!e.mv || caliente || mv + 8 <= e.mv) e.mv = (uint16_t)redondo;
}

void bat_nueva_lectura(BatEstado &e, uint32_t crudo, bool carga, uint32_t ahora)
{
    e.ultimo_crudo = (uint16_t)(crudo > 65535 ? 65535 : crudo);
    // Cable: con histéresis.
    if (!e.cable && crudo >= BAT_CABLE_ENTRA) {
        e.cable = true;
        e.t_cable = ahora ? ahora : 1;
        e.leido = false;
        e.pct = -1;
        e.mv = 0;
        return;
    }
    if (e.cable) {
        if (crudo >= BAT_CABLE_SALE) return;
        e.cable = false;
        e.t_cable = ahora ? ahora : 1;
        e.carga_antes = false;
        return;
    }
    if (e.t_cable && ahora - e.t_cable < ESPERA_CABLE_MS) return;   // recién quitado: se asienta

    // Carga: cuánto baja y compensarlo.
    float x = (float)crudo;
    if (carga) {
        if (!e.carga_antes) {
            e.carga_antes = true;
            e.t_carga = ahora;
            e.caida_sabida = false;
            e.reposo = e.crudo_f;
        }
        if (!e.leido) {           // sin medida en reposo: no se sabe cuánto baja (se toma tal cual)
            e.caida = 0;
            e.caida_sabida = true;
        } else if (!e.caida_sabida) {
            if (ahora - e.t_carga < ESPERA_CARGA_MS) return;
            float c = e.reposo - x;
            e.caida = c < 0 ? 0 : (c > CAIDA_MAX ? CAIDA_MAX : c);
            e.caida_sabida = true;
        }
        x += e.caida;
    } else if (e.carga_antes) {
        e.carga_antes = false;
        e.t_carga = ahora;
        return;
    } else if (e.t_carga && ahora - e.t_carga < RECUPERA_MS) {
        return;
    }

    if (!e.leido) {
        e.leido = true;
        e.crudo_f = x;
        e.t_leido = ahora;
        e.pct = -1;
        e.mv = 0;
    } else {
        float d = x - e.crudo_f;
        if (d > PASO_MAX) d = PASO_MAX;
        if (d < -PASO_MAX) d = -PASO_MAX;
        e.crudo_f += d * FILTRO;
    }
    mostrar(e, ahora);
}

const char *bat_icono(const BatEstado &e)
{
    if (e.cable) return "\xEF\x83\xA7";        // LV_SYMBOL_CHARGE (rayo)
    if (e.pct >= 88) return "\xEF\x89\x80";    // LV_SYMBOL_BATTERY_FULL
    if (e.pct >= 63) return "\xEF\x89\x81";    // LV_SYMBOL_BATTERY_3
    if (e.pct >= 38) return "\xEF\x89\x82";    // LV_SYMBOL_BATTERY_2
    if (e.pct >= 13) return "\xEF\x89\x83";    // LV_SYMBOL_BATTERY_1
    return "\xEF\x89\x84";                     // LV_SYMBOL_BATTERY_EMPTY
}

void bat_texto(const BatEstado &e, char *out, size_t n, bool sin_icono)
{
    if (!n) return;
    out[0] = 0;
    const char *ico = sin_icono ? "" : bat_icono(e);
    const char *sep = sin_icono ? "" : NO_T(" ");
    if (e.cable) {
        snprintf(out, n, NO_T("%s%s%s"), ico, sep, TXT(BAT_CON_CABLE));
        return;
    }
    if (!e.leido || e.pct < 0) return;
    char v[16], p[16];
    snprintf(v, sizeof(v), NO_T("%u.%02u"), (unsigned)(e.mv / 1000), (unsigned)(e.mv % 1000 / 10));
    char coma = idioma_coma_decimal();
    for (char *s = v; *s; s++)
        if (*s == '.') *s = coma;
    snprintf(p, sizeof(p), TXT(BAT_PCT), (int)e.pct);
    switch (e.cfg.mostrar) {
    case BAT_VER_V: snprintf(out, n, TXT(BAT_ICONO_V), ico, sep, v); break;
    case BAT_VER_AMBOS: snprintf(out, n, TXT(BAT_ICONO_PCT_V), ico, sep, p, v); break;
    default: snprintf(out, n, NO_T("%s%s%s"), ico, sep, p); break;
    }
}

bool bat_calcular_curva(const uint16_t *mv, size_t n, uint16_t curva[BAT_PUNTOS], uint16_t *trabajo)
{
    if (!mv || !trabajo || n < (size_t)BAT_CAL_MIN_MIN + BAT_CAL_MARGEN || n > BAT_CAL_MAX_MIN) return false;
    size_t L = n - BAT_CAL_MARGEN;   // los minutos que cuentan: el último es el 0 %
    // Copia con los huecos rellenos (la lectura de antes; al principio, la primera que haya).
    uint16_t *a = trabajo, *b = trabajo + L;
    uint16_t primero = 0;
    for (size_t i = 0; i < L && !primero; i++) primero = mv[i];
    size_t huecos = 0;
    uint16_t ult = primero;
    for (size_t i = 0; i < L; i++) {
        if (mv[i]) ult = mv[i];
        else huecos++;
        a[i] = ult;
    }
    bool ok = primero && huecos * 4 < L;   // con más de un cuarto sin lectura no vale
    // Mediana de 5 minutos: quita los saltos sueltos.
    for (size_t i = 0; ok && i < L; i++) {
        uint16_t w[5];
        size_t k = 0;
        for (long j = (long)i - 2; j <= (long)i + 2; j++)
            if (j >= 0 && j < (long)L) w[k++] = a[j];
        qsort(w, k, sizeof(w[0]), comparar_u16);
        b[i] = w[k / 2];
    }
    for (int k = 0; ok && k < BAT_PUNTOS; k++) {
        double t = (double)k * (double)(L - 1) / (BAT_PUNTOS - 1);   // el minuto del (100 - 5k) %
        size_t i = (size_t)t;
        double f = t - (double)i;
        double v = (i + 1 < L) ? b[i] + f * ((double)b[i + 1] - b[i]) : b[L - 1];
        curva[k] = (uint16_t)(v + 0.5);
        if (k && curva[k] > curva[k - 1]) curva[k] = curva[k - 1];   // siempre baja
    }
    // Lo razonable para una celda de litio leída en crudo: empieza alto, acaba bajo y baja de verdad.
    return ok && curva[0] >= 3500 && curva[0] <= 4400 && curva[BAT_PUNTOS - 1] >= 2800 &&
           curva[0] >= curva[BAT_PUNTOS - 1] + 200;
}

bool bat_factor_llena(uint32_t crudo, uint16_t *factor)
{
    if (!crudo) return false;
    uint32_t f = (uint32_t)(((uint64_t)BAT_LLENA_MV * 10000 + crudo / 2) / crudo);
    if (f < BAT_FACTOR_MIN || f > BAT_FACTOR_MAX) return false;
    *factor = (uint16_t)f;
    return true;
}

bool bat_leer_linea(const char *linea, uint32_t *minuto, uint32_t *mv)
{
    if (!linea) return false;
    char *fin = nullptr;
    unsigned long m = strtoul(linea, &fin, 10);
    if (fin == linea || *fin != ';') return false;
    const char *p = fin + 1;
    unsigned long v = strtoul(p, &fin, 10);
    if (fin == p || (*fin && *fin != '\r' && *fin != '\n')) return false;
    if (m > BAT_CAL_MAX_MIN || v > 6000) return false;
    *minuto = (uint32_t)m;
    *mv = (uint32_t)v;
    return true;
}
