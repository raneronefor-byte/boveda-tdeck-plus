// net.cpp — Lo que se calcula para el Wi-Fi, la hora y el tiempo (ver net.h). Sin Arduino: se prueba
// también en la Raspberry Pi (pruebas/prueba_red.sh), con las mismas pruebas que Diagnóstico.
#include <ArduinoJson.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "memoria.h"
#include "net.h"

namespace {
// El JSON de Open-Meteo, en la PSRAM del T-Deck (regla de memoria).
class AsignadorPsram : public ArduinoJson::Allocator {
public:
    void *allocate(size_t n) override { return mem_datos(n); }
    void deallocate(void *p) override { free(p); }
    void *reallocate(void *p, size_t n) override
    {
#ifdef ARDUINO
        return heap_caps_realloc(p, n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);   // (realloc podría ir a la interna)
#else
        return realloc(p, n);
#endif
    }
};
AsignadorPsram s_asignador;
}   // namespace

// =====================================================================================================
// Tiempo
// =====================================================================================================
IconoTiempo net_icono_wmo(int c)
{
    if (c == 0 || c == 1) return TIEMPO_SOL;
    if (c == 2 || c == 3 || c == 45 || c == 48) return TIEMPO_SOLNUBE;
    if ((c >= 51 && c <= 67) || (c >= 80 && c <= 82) || (c >= 95 && c <= 99)) return TIEMPO_LLUVIA;
    if ((c >= 71 && c <= 77) || c == 85 || c == 86) return TIEMPO_LLUVIA;   // nieve: sin icono propio
    return TIEMPO_SOLNUBE;
}

const char *net_texto_wmo(int c)
{
    if (c == 0) return "Despejado";
    if (c == 1) return "Casi despejado";
    if (c == 2) return "Algunas nubes";
    if (c == 3) return "Nublado";
    if (c == 45 || c == 48) return "Niebla";
    if (c >= 51 && c <= 57) return "Llovizna";
    if (c >= 61 && c <= 67) return "Lluvia";
    if (c >= 71 && c <= 77) return "Nieve";
    if (c >= 80 && c <= 82) return "Chubascos";
    if (c == 85 || c == 86) return "Chubascos de nieve";
    if (c >= 95 && c <= 99) return "Tormenta";
    return "Tiempo variable";
}

int32_t net_decimas(double g)
{
    // Al décimo más cercano (las mitades, lejos del cero): 40,45 -> 40,5 y -3,75 -> -3,8.
    return (int32_t)lround(g * 10.0);
}

static void decimas_txt(int32_t d, char *out, size_t n)
{
    int32_t a = d < 0 ? -d : d;
    snprintf(out, n, "%s%ld.%ld", d < 0 ? "-" : "", (long)(a / 10), (long)(a % 10));
}

bool net_ruta_tiempo(double lat, double lon, char *out, size_t n)
{
    if (!out || n == 0) return false;
    out[0] = 0;
    if (!(lat >= -90.0 && lat <= 90.0 && lon >= -180.0 && lon <= 180.0)) return false;   // (también NaN)
    char la[16], lo[16];
    decimas_txt(net_decimas(lat), la, sizeof(la));
    decimas_txt(net_decimas(lon), lo, sizeof(lo));
    int k = snprintf(out, n, "/v1/forecast?latitude=%s&longitude=%s&current=temperature_2m,weather_code&timezone=auto",
                     la, lo);
    if (k < 0 || (size_t)k >= n) {
        out[0] = 0;
        return false;
    }
    return true;
}

bool net_leer_tiempo(const char *json, size_t n, float *temp, int *codigo)
{
    if (!json || !temp || !codigo) return false;
    JsonDocument doc(&s_asignador);
    if (deserializeJson(doc, json, n)) return false;
    JsonVariantConst t = doc["current"]["temperature_2m"], c = doc["current"]["weather_code"];
    if (!(t.is<float>() || t.is<int>()) || !c.is<int>()) return false;
    float tv = t.as<float>();
    int cv = c.as<int>();
    if (!(tv > -90.0f && tv < 70.0f) || cv < 0 || cv > 99) return false;
    *temp = tv;
    *codigo = cv;
    return true;
}

bool net_http(const char *r, size_t n, int *estado, size_t *cuerpo)
{
    if (!r || n < 12 || strncmp(r, "HTTP/1.", 7) != 0 || r[8] != ' ') return false;
    int e = 0;
    for (int i = 9; i < 12; i++) {
        if (r[i] < '0' || r[i] > '9') return false;
        e = e * 10 + (r[i] - '0');
    }
    for (size_t i = 12; i + 3 < n; i++) {
        if (r[i] == '\r' && r[i + 1] == '\n' && r[i + 2] == '\r' && r[i + 3] == '\n') {
            *estado = e;
            *cuerpo = i + 4;
            return true;
        }
    }
    return false;
}

// =====================================================================================================
// NTP
// =====================================================================================================
const char *const NTP_SERVIDOR[NTP_SERVIDORES] = {"hora.roa.es", "es.pool.ntp.org"};

static const uint64_t NTP_A_UNIX = 2208988800ULL;   // segundos de 1900-01-01 a 1970-01-01

void ntp_peticion(uint8_t p[NTP_TAM], const uint8_t galleta[8])
{
    memset(p, 0, NTP_TAM);
    p[0] = (0 << 6) | (4 << 3) | 3;   // LI 0, versión 4, modo 3 (cliente)
    memcpy(p + 40, galleta, 8);       // "transmit timestamp": vuelve como "originate"
}

ResultadoNtp ntp_respuesta(const uint8_t *p, size_t n, const uint8_t galleta[8], int64_t *unix_ms)
{
    if (!p || n < NTP_TAM) return NTP_CORTO;
    uint8_t li = p[0] >> 6, modo = p[0] & 7, estrato = p[1];
    if (modo != 4) return NTP_MODO;                          // tiene que ser "servidor"
    if (memcmp(p + 24, galleta, 8) != 0) return NTP_GALLETA;  // no es la respuesta a lo nuestro
    if (estrato == 0 || estrato > 15) return NTP_ESTRATO;     // 0 = "beso de la muerte" (no contestes más)
    if (li == 3) return NTP_SIN_SINCRONIZAR;                  // el servidor no sabe la hora
    uint32_t seg = ((uint32_t)p[40] << 24) | ((uint32_t)p[41] << 16) | ((uint32_t)p[42] << 8) | p[43];
    uint32_t fra = ((uint32_t)p[44] << 24) | ((uint32_t)p[45] << 16) | ((uint32_t)p[46] << 8) | p[47];
    // Era NTP: a partir del 7-2-2036 el contador de segundos vuelve a empezar.
    uint64_t s = seg;
    if (seg < 0x80000000u) s += 0x100000000ULL;
    int64_t u = (int64_t)(s - NTP_A_UNIX);
    if (u < 1735689600LL || u > 4102444800LL) return NTP_HORA_RARA;   // antes de 2025 o después de 2099
    *unix_ms = u * 1000 + (int64_t)(((uint64_t)fra * 1000) >> 32);
    return NTP_BIEN;
}

const char *ntp_texto(ResultadoNtp r)
{
    switch (r) {
    case NTP_BIEN: return "bien";
    case NTP_CORTO: return "respuesta cortada";
    case NTP_MODO: return "no es una respuesta de servidor";
    case NTP_GALLETA: return "no responde a nuestra pregunta (descartada)";
    case NTP_ESTRATO: return "el servidor pide que no le pregunten";
    case NTP_SIN_SINCRONIZAR: return "el servidor no sabe la hora";
    case NTP_HORA_RARA: return "da una fecha imposible";
    case NTP_SIN_RESPUESTA: return "no contesta";
    case NTP_SIN_DNS: return "no se encuentra el servidor (DNS)";
    }
    return "?";
}

// =====================================================================================================
// Redes Wi-Fi
// =====================================================================================================
int net_elegir_red(const RedVista *v, size_t nv, const char *const *aut, size_t na, int *vista)
{
    int mejor = -1, mejor_v = -1;
    for (size_t i = 0; i < nv; i++) {
        if (!v[i].ssid[0]) continue;   // red oculta
        for (size_t k = 0; k < na; k++) {
            if (!aut[k] || strcmp(aut[k], v[i].ssid) != 0) continue;
            if (mejor_v < 0 || v[i].rssi > v[mejor_v].rssi) {
                mejor = (int)k;
                mejor_v = (int)i;
            }
            break;
        }
    }
    if (vista) *vista = mejor_v;
    return mejor;
}

static bool es_hex(char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'); }

ErrorRed net_validar_red(const char *ssid, const char *clave)
{
    size_t ns = ssid ? strlen(ssid) : 0;
    if (ns == 0) return RED_SIN_NOMBRE;
    if (ns > NET_SSID_MAX) return RED_NOMBRE_LARGO;
    size_t nc = clave ? strlen(clave) : 0;
    if (nc == 0) return RED_VALIDA;   // red abierta
    if (nc == 64) {
        for (size_t i = 0; i < 64; i++)
            if (!es_hex(clave[i])) return RED_CLAVE_LARGA;
        return RED_VALIDA;
    }
    if (nc < 8) return RED_CLAVE_CORTA;
    if (nc > 63) return RED_CLAVE_LARGA;
    for (size_t i = 0; i < nc; i++)
        if ((unsigned char)clave[i] < 0x20 || (unsigned char)clave[i] > 0x7E) return RED_CLAVE_RARA;
    return RED_VALIDA;
}

const char *net_texto_error_red(ErrorRed e)
{
    switch (e) {
    case RED_VALIDA: return "";
    case RED_SIN_NOMBRE: return "Falta el nombre de la red.";
    case RED_NOMBRE_LARGO: return "El nombre de la red es demasiado largo (32 letras sin tilde como mucho).";
    case RED_CLAVE_CORTA: return "La contraseña del Wi-Fi tiene al menos 8 caracteres (o déjala vacía si la red es abierta).";
    case RED_CLAVE_LARGA: return "La contraseña del Wi-Fi tiene como mucho 63 caracteres.";
    case RED_CLAVE_RARA: return "La contraseña del Wi-Fi no puede llevar ñ ni tildes.";
    }
    return "";
}

const char *net_senal(int8_t rssi)
{
    if (rssi >= -55) return "excelente";
    if (rssi >= -67) return "buena";
    if (rssi >= -78) return "regular";
    return "débil";
}

// =====================================================================================================
// Hora
// =====================================================================================================
bool hora_fuente_permitida(OrigenHora o, FuenteHora f)
{
    return (o == HORA_GPS && f == FUENTE_GPS) || (o == HORA_NTP && f == FUENTE_NTP) ||
           (o == HORA_MANUAL && f == FUENTE_MANUAL);
}

bool hora_fuente_fiable(FuenteHora f) { return f == FUENTE_GPS || f == FUENTE_NTP; }

const char *hora_texto_origen(OrigenHora o)
{
    switch (o) {
    case HORA_GPS: return "GPS";
    case HORA_NTP: return "Internet (NTP)";
    case HORA_MANUAL: return "Manual";
    default: return "?";
    }
}

const char *hora_texto_fuente(FuenteHora f)
{
    switch (f) {
    case FUENTE_GPS: return "el GPS";
    case FUENTE_NTP: return "Internet (NTP)";
    case FUENTE_MANUAL: return "a mano";
    default: return "nadie todavía";
    }
}

const ZonaHoraria ZONAS[] = {
    {"Península, Baleares, Ceuta y Melilla", "CET-1CEST,M3.5.0,M10.5.0/3"},   // Europe/Madrid (por defecto)
    {"Canarias (y Portugal, Reino Unido)", "WET0WEST,M3.5.0/1,M10.5.0"},
    {"Europa del este (Grecia, Finlandia)", "EET-2EEST,M3.5.0/3,M10.5.0/4"},
    {"UTC (sin cambio de hora)", "UTC0"},
    {"México (centro)", "CST6"},
    {"Colombia, Perú y Ecuador", "COT5"},
    {"Venezuela y Bolivia", "VET4"},
    {"Argentina y Uruguay", "ART3"},
    {"Nueva York (EE. UU., este)", "EST5EDT,M3.2.0,M11.1.0"},
    {"Los Ángeles (EE. UU., oeste)", "PST8PDT,M3.2.0,M11.1.0"},
};
const size_t N_ZONAS = sizeof(ZONAS) / sizeof(ZONAS[0]);

int zona_indice(const char *posix)
{
    if (!posix) return -1;
    for (size_t i = 0; i < N_ZONAS; i++)
        if (strcmp(ZONAS[i].posix, posix) == 0) return (int)i;
    return -1;
}

int dias_del_mes(int a, int m)
{
    static const uint8_t D[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (m < 1 || m > 12) return 0;
    if (m == 2 && ((a % 4 == 0 && a % 100 != 0) || a % 400 == 0)) return 29;
    return D[m - 1];
}

bool fecha_valida(int a, int m, int d) { return a >= 2025 && a <= 2037 && d >= 1 && d <= dias_del_mes(a, m); }

bool hora_local_a_utc(int a, int m, int d, int h, int mi, int64_t *utc)
{
    if (!utc || !fecha_valida(a, m, d) || h < 0 || h > 23 || mi < 0 || mi > 59) return false;
    struct tm t;
    memset(&t, 0, sizeof(t));
    t.tm_year = a - 1900;
    t.tm_mon = m - 1;
    t.tm_mday = d;
    t.tm_hour = h;
    t.tm_min = mi;
    t.tm_isdst = -1;   // que lo decida la zona (horario de verano o no)
    time_t r = mktime(&t);
    if (r == (time_t)-1) return false;
    *utc = (int64_t)r;
    return true;
}
