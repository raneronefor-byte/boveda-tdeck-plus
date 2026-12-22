// ajustes.cpp — Ajustes no sensibles en la NVS (namespace propio "boveda").
#include <Arduino.h>
#include <Preferences.h>
#include "ajustes.h"
#include "textos.h"

static const char *NS = "boveda";               // namespace propio en la NVS compartida
static const char *TZ_MADRID = NO_T("CET-1CEST,M3.5.0,M10.5.0/3");
static const uint8_t ACC_VERSION = 1;

static ModoBola s_bola = BOLA_RATON;
static char s_tz[48] = NO_T("CET-1CEST,M3.5.0,M10.5.0/3");
static uint8_t s_origen_hora = 0;   // GPS
static uint8_t s_micro = 0;         // micrófonos 1-2
static uint16_t s_zum[2] = {0, 0};  // sin tonos que quitar
static uint8_t s_usb = 0;           // teclado USB: español, velocidad normal
static AjusteIdioma s_idioma = AJ_IDIOMA_SIN_ELEGIR;   // sin clave: español, y se pregunta si no hay bóveda
static bool s_borde = true;         // desplazar en los bordes: encendido

static AjusteIdioma idioma_valido(uint8_t v)
{
    return (v == AJ_IDIOMA_ES || v == AJ_IDIOMA_EN) ? (AjusteIdioma)v : AJ_IDIOMA_SIN_ELEGIR;
}

// Por defecto: todo activado, salvo ignorar repeticiones
// (puede comerse letras dobles como "ll" o "rr" si se activa sin necesitarlo).
static ConfigAcc s_acc = {
    ACC_VERSION,
    1,      // persistentes
    1,      // pulsacion_larga
    1,      // teclado_pantalla (antes boton_ene: mismo sitio en la NVS)
    1,      // atras_grande
    1,      // ojo
    0,      // letra normal
    1,      // bola a velocidad normal
    600,    // pulsación larga: 0,6 s
    0,      // no ignorar repeticiones
};

void ajustes_cargar()
{
    Preferences p;
    if (p.begin(NS, true)) {   // solo lectura (si no existe aún, falla y se usan los valores por defecto)
        uint8_t b = p.getUChar("bola", BOLA_RATON);
        s_bola = (b == BOLA_NAVEGACION) ? BOLA_NAVEGACION : BOLA_RATON;
        String tz = p.getString("tz", TZ_MADRID);
        if (tz.length() > 0 && tz.length() < sizeof(s_tz)) {
            strncpy(s_tz, tz.c_str(), sizeof(s_tz) - 1);
            s_tz[sizeof(s_tz) - 1] = 0;
        }
        uint8_t o = p.getUChar("hora", 0);
        s_origen_hora = o <= 2 ? o : 0;
        uint8_t m = p.getUChar("mic", 0);
        s_micro = m <= 1 ? m : 0;
        uint16_t z[2];
        if (p.getBytesLength("zum") == sizeof(z) && p.getBytes("zum", z, sizeof(z)) == sizeof(z))
            for (int i = 0; i < 2; i++) s_zum[i] = z[i] <= 8000 ? z[i] : 0;
        s_usb = p.getUChar("usb", 0) & 7;
        s_idioma = idioma_valido(p.getUChar("idioma", AJ_IDIOMA_SIN_ELEGIR));
        s_borde = p.getUChar("bord", 1) != 0;
        ConfigAcc c;
        if (p.getBytesLength("acc") == sizeof(c) && p.getBytes("acc", &c, sizeof(c)) == sizeof(c)
            && c.version == ACC_VERSION) {
            s_acc = c;
        }
        p.end();
    }
}

ModoBola ajustes_modo_bola() { return s_bola; }

void ajustes_set_modo_bola(ModoBola m)
{
    s_bola = m;
    Preferences p;
    if (p.begin(NS, false)) {
        p.putUChar("bola", (uint8_t)m);
        p.end();
    }
}

const ConfigAcc &ajustes_acc() { return s_acc; }

bool ajustes_borde() { return s_borde; }

void ajustes_set_borde(bool si)
{
    s_borde = si;
    Preferences p;
    if (p.begin(NS, false)) {
        p.putUChar("bord", si ? 1 : 0);
        p.end();
    }
}

void ajustes_set_acc(const ConfigAcc &c)
{
    s_acc = c;
    s_acc.version = ACC_VERSION;
    Preferences p;
    if (p.begin(NS, false)) {
        p.putBytes("acc", &s_acc, sizeof(s_acc));
        p.end();
    }
}

const char *ajustes_zona_horaria() { return s_tz; }

bool ajustes_set_zona_horaria(const char *posix)
{
    if (!posix || !posix[0] || strlen(posix) >= sizeof(s_tz)) return false;
    Preferences p;
    if (!p.begin(NS, false)) return false;
    bool ok = p.putString("tz", posix) == strlen(posix);
    p.end();
    if (ok) snprintf(s_tz, sizeof(s_tz), "%s", posix);
    return ok;
}

uint8_t ajustes_origen_hora() { return s_origen_hora; }

bool ajustes_set_origen_hora(uint8_t o)
{
    if (o > 2) return false;
    Preferences p;
    if (!p.begin(NS, false)) return false;
    bool ok = p.putUChar("hora", o) == 1;
    p.end();
    if (ok) s_origen_hora = o;
    return ok;
}

uint8_t ajustes_micro() { return s_micro; }

bool ajustes_set_micro(uint8_t ruta)
{
    if (ruta > 1) return false;   // (en la NVS solo 1-2 o 3-4; «los 4» es solo para Diagnóstico)
    if (ruta == s_micro) return true;
    Preferences p;
    if (!p.begin(NS, false)) return false;
    bool ok = p.putUChar("mic", ruta) == 1;
    p.end();
    if (ok) s_micro = ruta;
    return ok;
}

void ajustes_zumbido(uint16_t hz[2])
{
    hz[0] = s_zum[0];
    hz[1] = s_zum[1];
}

bool ajustes_set_zumbido(const uint16_t hz[2])
{
    uint16_t z[2] = {hz[0] <= 8000 ? hz[0] : (uint16_t)0, hz[1] <= 8000 ? hz[1] : (uint16_t)0};
    if (z[0] == s_zum[0] && z[1] == s_zum[1]) return true;
    Preferences p;
    if (!p.begin(NS, false)) return false;
    bool ok = p.putBytes("zum", z, sizeof(z)) == sizeof(z);
    p.end();
    if (ok) {
        s_zum[0] = z[0];
        s_zum[1] = z[1];
    }
    return ok;
}

uint8_t ajustes_usb_dist() { return s_usb & 1; }
uint8_t ajustes_usb_vel() { return (s_usb >> 1) & 1; }
bool ajustes_usb_natural() { return !(s_usb & 4); }

bool ajustes_set_usb(uint8_t dist, uint8_t vel, bool natural)
{
    uint8_t v = (uint8_t)((dist ? 1 : 0) | (vel ? 2 : 0) | (natural ? 0 : 4));
    if (v == s_usb) return true;
    Preferences p;
    if (!p.begin(NS, false)) return false;
    bool ok = p.putUChar("usb", v) == 1;
    p.end();
    if (ok) s_usb = v;
    return ok;
}

void ajustes_cargar_idioma()
{
    Preferences p;
    if (p.begin(NS, true)) {   // solo lectura (si no existe aún, falla: sin elegir)
        s_idioma = idioma_valido(p.getUChar("idioma", AJ_IDIOMA_SIN_ELEGIR));
        s_borde = p.getUChar("bord", 1) != 0;
        p.end();
    }
}

AjusteIdioma ajustes_idioma() { return s_idioma; }

bool ajustes_set_idioma(AjusteIdioma idioma)
{
    idioma = idioma_valido(idioma);
    if (idioma == AJ_IDIOMA_SIN_ELEGIR) return false;
    if (idioma == s_idioma) return true;
    Preferences p;
    if (!p.begin(NS, false)) return false;
    bool ok = p.putUChar("idioma", idioma) == 1;
    p.end();
    if (ok) s_idioma = idioma;
    return ok;
}

bool ajustes_xpub(uint8_t pub[32])
{
    Preferences p;
    if (!p.begin(NS, true)) return false;
    bool ok = p.isKey("xpub") && p.getBytesLength("xpub") == 32 && p.getBytes("xpub", pub, 32) == 32;
    p.end();
    return ok;
}

bool ajustes_set_xpub(const uint8_t pub[32])
{
    uint8_t antes[32];
    if (ajustes_xpub(antes) && memcmp(antes, pub, 32) == 0) return true;
    Preferences p;
    if (!p.begin(NS, false)) return false;
    bool ok = p.putBytes("xpub", pub, 32) == 32;
    p.end();
    return ok;
}
