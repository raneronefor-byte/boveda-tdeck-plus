// auth_esp.cpp — Lo de la autenticación que es propio del T-Deck:
//  - el contador de fallos y los ajustes en la NVS (en la NVS, nunca en la SD),
//    en el namespace propio "boveda" (la NVS es la de M5Launcher: nunca se borra entera);
//  - la MAC de fábrica (5.6). Leerla no quema nada.
#include <Arduino.h>
#include <Preferences.h>
#include "esp_mac.h"
#include "auth.h"

static const char *NS = "boveda";

bool auth_nvs_leer_contadores(AuthContadores *c)
{
    Preferences p;
    if (!p.begin(NS, true)) return false;
    bool ok = p.getBytesLength("auth") == sizeof(*c) && p.getBytes("auth", c, sizeof(*c)) == sizeof(*c);
    p.end();
    return ok;
}

bool auth_nvs_guardar_contadores(const AuthContadores &c)
{
    Preferences p;
    if (!p.begin(NS, false)) return false;
    // putBytes escribe y confirma (nvs_commit): al volver, ya está guardado.
    bool ok = p.putBytes("auth", &c, sizeof(c)) == sizeof(c);
    p.end();
    return ok;
}

bool auth_nvs_leer_config(AuthConfig *c)
{
    Preferences p;
    if (!p.begin(NS, true)) return false;
    bool ok = p.getBytesLength("auth_cfg") == sizeof(*c) && p.getBytes("auth_cfg", c, sizeof(*c)) == sizeof(*c);
    p.end();
    return ok;
}

bool auth_nvs_guardar_config(const AuthConfig &c)
{
    Preferences p;
    if (!p.begin(NS, false)) return false;
    bool ok = p.putBytes("auth_cfg", &c, sizeof(c)) == sizeof(c);
    p.end();
    return ok;
}

void auth_mac_equipo(uint8_t mac[6])
{
    // La MAC grabada de fábrica (solo se lee).
    if (esp_efuse_mac_get_default(mac) != ESP_OK) memset(mac, 0, 6);
}
