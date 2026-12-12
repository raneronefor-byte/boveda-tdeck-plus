// ajustes.cpp — Ajustes no sensibles en la NVS (namespace propio "boveda").
#include <Arduino.h>
#include <Preferences.h>
#include "ajustes.h"

static const char *NS = "boveda";               // namespace propio en la NVS compartida
static const char *TZ_MADRID = "CET-1CEST,M3.5.0,M10.5.0/3";
static const uint8_t ACC_VERSION = 1;

static ModoBola s_bola = BOLA_RATON;
static char s_tz[48] = "CET-1CEST,M3.5.0,M10.5.0/3";
static uint8_t s_origen_hora = 0;   // GPS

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
