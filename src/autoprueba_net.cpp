// autoprueba_net.cpp — Pruebas de lo que se calcula en la Fase 6 (Wi-Fi, hora y tiempo, y los cambios
// de seguridad de Configuración). Las mismas en la Raspberry Pi (pruebas/prueba_red.sh) y en el T-Deck
// (Diagnóstico → «Wi-Fi, hora y tiempo» y «Probarlo todo»). Solo datos FALSOS: redes inventadas, una
// cabecera de claves de prueba en la RAM (nada se escribe en la tarjeta) y coordenadas de Madrid.
// Los valores esperados de las zonas horarias se sacaron con Python (time.tzset con las mismas reglas).
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "auth.h"
#include "autoprueba.h"
#include "boveda.h"
#include "crypto.h"
#include "memoria.h"
#include "net.h"

__attribute__((format(printf, 3, 4))) static bool mal(char *d, size_t n, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(d, n, fmt, ap);
    va_end(ap);
    return false;
}

// --- 1. Iconos del tiempo -------------------------------------------------------------------
static bool r_wmo(char *d, size_t n)
{
    struct Tramo { int de, a; IconoTiempo ico; };
    static const Tramo T[] = {
        {0, 1, TIEMPO_SOL}, {2, 3, TIEMPO_SOLNUBE}, {45, 45, TIEMPO_SOLNUBE}, {48, 48, TIEMPO_SOLNUBE},
        {51, 67, TIEMPO_LLUVIA}, {80, 82, TIEMPO_LLUVIA}, {95, 99, TIEMPO_LLUVIA},
        {71, 77, TIEMPO_LLUVIA}, {85, 86, TIEMPO_LLUVIA},   // nieve: Lluvia mientras no haya icono propio
    };
    int k = 0;
    for (const Tramo &t : T)
        for (int c = t.de; c <= t.a; c++, k++)
            if (net_icono_wmo(c) != t.ico) return mal(d, n, "el código %d da el icono %d (debería ser %d)", c, (int)net_icono_wmo(c), (int)t.ico);
    if (net_icono_wmo(4) != TIEMPO_SOLNUBE || net_icono_wmo(-1) != TIEMPO_SOLNUBE)
        return mal(d, n, "un código desconocido no da Sol/Nubes");
    if (strcmp(net_texto_wmo(0), "Despejado") || strcmp(net_texto_wmo(73), "Nieve") || strcmp(net_texto_wmo(96), "Tormenta"))
        return mal(d, n, "los nombres del tiempo no son los esperados");
    snprintf(d, n, "%d códigos WMO con su icono (Sol, Sol/Nubes, Lluvia; la nieve, Lluvia)", k);
    return true;
}

// --- 2. Coordenadas redondeadas a ~10 km en la dirección de Open-Meteo -----------------------------------
static bool r_coordenadas(char *d, size_t n)
{
    struct Caso { double lat, lon; const char *la, *lo; };
    static const Caso C[] = {
        {40.4168, -3.7038, "40.4", "-3.7"},       // Madrid
        {28.4636, -16.2518, "28.5", "-16.3"},     // Santa Cruz de Tenerife
        {-33.45, -70.66, "-33.5", "-70.7"},       // mitades: lejos del cero
        {-0.04, 0.04, "0.0", "0.0"},              // sin "-0.0"
        {90.0, 180.0, "90.0", "180.0"},
        {43.26271234, -2.93528765, "43.3", "-2.9"},   // Bilbao, con muchos decimales
    };
    char r[200], esperado[200];
    for (const Caso &c : C) {
        if (!net_ruta_tiempo(c.lat, c.lon, r, sizeof(r))) return mal(d, n, "(%g, %g) no da dirección", c.lat, c.lon);
        snprintf(esperado, sizeof(esperado),
                 "/v1/forecast?latitude=%s&longitude=%s&current=temperature_2m,weather_code&timezone=auto", c.la, c.lo);
        if (strcmp(r, esperado) != 0) return mal(d, n, "(%g, %g) da «%s»", c.lat, c.lon, r);
    }
    if (net_ruta_tiempo(91.0, 0, r, sizeof(r)) || net_ruta_tiempo(0, -181.0, r, sizeof(r)) ||
        net_ruta_tiempo(NAN, 0, r, sizeof(r)))
        return mal(d, n, "acepta coordenadas imposibles");
    if (net_ruta_tiempo(40.4, -3.7, r, 40)) return mal(d, n, "no avisa si la dirección no cabe");
    snprintf(d, n, "%u casos: solo 1 decimal (~10 km) sale del T-Deck", (unsigned)(sizeof(C) / sizeof(C[0])));
    return true;
}

// --- 3. La respuesta de Open-Meteo ---------------------------------------------------------------------------
// La que dio el servidor el 2026-12-05 para Madrid (40.4, -3.7).
static const char RESP_OPEN_METEO[] =
    "HTTP/1.1 200 OK\r\nDate: Sat, 05 Dec 2026 11:41:02 GMT\r\nContent-Type: application/json; charset=utf-8\r\n"
    "Connection: close\r\nX-RateLimit-Limit: 600.0\r\n\r\n"
    "{\"latitude\":40.39599,\"longitude\":-3.6793447,\"generationtime_ms\":0.029325485229492188,"
    "\"utc_offset_seconds\":3600,\"timezone\":\"Europe/Madrid\",\"timezone_abbreviation\":\"GMT+1\",\"elevation\":602.0,"
    "\"current_units\":{\"time\":\"iso8601\",\"interval\":\"seconds\",\"temperature_2m\":\"\xC2\xB0" "C\",\"weather_code\":"
    "\"wmo code\"},\"current\":{\"time\":\"2026-12-05T12:30\",\"interval\":900,\"temperature_2m\":8.5,\"weather_code\":1}}";

static bool r_respuesta(char *d, size_t n)
{
    int estado = 0;
    size_t ini = 0;
    size_t len = strlen(RESP_OPEN_METEO);
    if (!net_http(RESP_OPEN_METEO, len, &estado, &ini) || estado != 200)
        return mal(d, n, "no reconoce la respuesta HTTP 200 de Open-Meteo");
    float t = 0;
    int c = -1;
    if (!net_leer_tiempo(RESP_OPEN_METEO + ini, len - ini, &t, &c) || fabsf(t - 8.5f) > 0.001f || c != 1)
        return mal(d, n, "de la respuesta de Open-Meteo sale %.1f °C y código %d (debía: 8,5 °C y 1)", t, c);
    const char *entero = "{\"current\":{\"temperature_2m\":-3,\"weather_code\":71}}";
    if (!net_leer_tiempo(entero, strlen(entero), &t, &c) || t != -3.0f || c != 71)
        return mal(d, n, "una temperatura sin decimales no se lee");
    const char *malos[] = {
        "{\"current\":{\"temperature_2m\":8.5}}",                          // sin código
        "{\"current\":{\"weather_code\":1}}",                              // sin temperatura
        "{\"current\":{\"temperature_2m\":\"8.5\",\"weather_code\":1}}",   // texto
        "{\"current\":{\"temperature_2m\":8.5,\"weather_code\":150}}",     // código imposible
        "{\"current\":{\"temperature_2m\":99,\"weather_code\":1}}",        // temperatura imposible
        "{\"current\":{\"temperature_2m\":8.5,\"weather_",                 // cortada
        "<html>error</html>",
    };
    for (const char *m : malos)
        if (net_leer_tiempo(m, strlen(m), &t, &c)) return mal(d, n, "acepta una respuesta mala: %s", m);
    const char *r404 = "HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\n\r\n";
    if (!net_http(r404, strlen(r404), &estado, &ini) || estado != 404) return mal(d, n, "no reconoce un 404");
    const char *cortada = "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\n";
    if (net_http(cortada, strlen(cortada), &estado, &ini)) return mal(d, n, "da por buena una respuesta cortada");
    if (net_http("SSH-2.0-OpenSSH", 15, &estado, &ini)) return mal(d, n, "da por buena una respuesta que no es HTTP");
    snprintf(d, n, "Madrid: 8,5 °C, casi despejado; 7 respuestas malas rechazadas");
    return true;
}

// --- 4. NTP ----------------------------------------------------------------------------------------------------
static void poner_u32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

static void respuesta_ntp(uint8_t p[NTP_TAM], const uint8_t galleta[8], uint8_t b0, uint8_t estrato, uint32_t seg, uint32_t fra)
{
    memset(p, 0, NTP_TAM);
    p[0] = b0;
    p[1] = estrato;
    memcpy(p + 24, galleta, 8);   // originate = nuestra galleta
    poner_u32(p + 40, seg);
    poner_u32(p + 44, fra);
}

static bool r_ntp(char *d, size_t n)
{
    const uint8_t g[8] = {0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88};
    uint8_t p[NTP_TAM];
    ntp_peticion(p, g);
    if (p[0] != 0x23 || memcmp(p + 40, g, 8) != 0) return mal(d, n, "la petición no es de cliente v4 con la galleta");
    for (int i = 1; i < 40; i++)
        if (p[i]) return mal(d, n, "la petición lleva algo más que la galleta (byte %d)", i);
    int64_t ms = 0;
    // 2026-11-29 (Unix 1796000000) y medio segundo; LI 0, versión 4, modo 4; estrato 1.
    respuesta_ntp(p, g, 0x24, 1, 0xEEB74780u, 0x80000000u);
    ResultadoNtp r = ntp_respuesta(p, NTP_TAM, g, &ms);
    if (r != NTP_BIEN || ms != 1796000000500LL)
        return mal(d, n, "respuesta buena: %s y %lld ms (debía: 1796000000500)", ntp_texto(r), (long long)ms);
    respuesta_ntp(p, g, 0x24, 2, 0x081D6100u, 0);   // 2040-06-01: el contador ya ha dado la vuelta (era 1)
    if (ntp_respuesta(p, NTP_TAM, g, &ms) != NTP_BIEN || ms != 2222121600000LL)
        return mal(d, n, "después de 2036 (era 1) no da la fecha buena");
    struct Malo { uint8_t b0, estrato; uint32_t seg; bool otra_galleta; size_t len; ResultadoNtp esperado; };
    static const Malo M[] = {
        {0x24, 1, 0xEEB74780u, true, NTP_TAM, NTP_GALLETA},          // no es la respuesta a lo nuestro
        {0x23, 1, 0xEEB74780u, false, NTP_TAM, NTP_MODO},            // modo cliente
        {0x24, 0, 0xEEB74780u, false, NTP_TAM, NTP_ESTRATO},         // «beso de la muerte»
        {0xE4, 1, 0xEEB74780u, false, NTP_TAM, NTP_SIN_SINCRONIZAR}, // LI = 3
        {0x24, 1, 0xEEB74780u, false, 40, NTP_CORTO},
        {0x24, 1, 0xA9F3A880u, false, NTP_TAM, NTP_HORA_RARA},       // 1990
    };
    for (const Malo &m : M) {
        uint8_t otra[8] = {9, 9, 9, 9, 9, 9, 9, 9};
        respuesta_ntp(p, m.otra_galleta ? otra : g, m.b0, m.estrato, m.seg, 0);
        ms = 12345;
        r = ntp_respuesta(p, m.len, g, &ms);
        if (r != m.esperado) return mal(d, n, "un paquete malo da «%s» (debía: «%s»)", ntp_texto(r), ntp_texto(m.esperado));
        if (ms != 12345) return mal(d, n, "un paquete malo cambia la hora");
    }
    snprintf(d, n, "petición v4 con galleta; hora exacta (también tras 2036); 6 respuestas malas rechazadas");
    return true;
}

// --- 5. Redes -------------------------------------------------------------------------------------------------
static RedVista vista(const char *s, int8_t rssi)
{
    RedVista v;
    memset(&v, 0, sizeof(v));
    snprintf(v.ssid, sizeof(v.ssid), "%s", s);
    v.rssi = rssi;
    return v;
}

static bool r_elegir_red(char *d, size_t n)
{
    RedVista v[] = {vista("Vecino", -40), vista("MiCasa", -70), vista("MiCasa", -50), vista("Bar", -60), vista("", -30)};
    const char *aut[] = {"Bar", "MiCasa", "Lejana"};
    int iv = -1;
    int r = net_elegir_red(v, 5, aut, 3, &iv);
    if (r != 1 || iv != 2) return mal(d, n, "elige la red %d (vista %d); debía ser «MiCasa» con -50 dBm", r, iv);
    const char *solo_vecino[] = {"vecino"};   // las mayúsculas cuentan en el nombre de una red
    if (net_elegir_red(v, 5, solo_vecino, 1, &iv) != -1 || iv != -1) return mal(d, n, "se conecta a una red no autorizada");
    if (net_elegir_red(v, 5, aut, 0, &iv) != -1) return mal(d, n, "sin redes autorizadas elige alguna");
    if (net_elegir_red(v, 0, aut, 3, &iv) != -1) return mal(d, n, "sin redes cerca elige alguna");
    const char *oculta[] = {""};
    if (net_elegir_red(v, 5, oculta, 1, &iv) != -1) return mal(d, n, "elige una red oculta (sin nombre)");
    if (strcmp(net_senal(-50), "excelente") || strcmp(net_senal(-60), "buena") || strcmp(net_senal(-75), "regular") ||
        strcmp(net_senal(-85), "débil"))
        return mal(d, n, "los nombres de la señal no son los esperados");
    snprintf(d, n, "solo autorizadas, la de más señal; nunca ocultas ni parecidas");
    return true;
}

static bool r_validar_red(char *d, size_t n)
{
    struct Caso { const char *s, *k; ErrorRed e; };
    static const Caso C[] = {
        {"Casa", "", RED_VALIDA},                              // abierta
        {"Casa", "12345678", RED_VALIDA},
        {"Casa", "clave con espacios y {}", RED_VALIDA},
        {"Casa", "0123456789abcdefABCDEF0123456789abcdef0123456789abcdef0123456789", RED_VALIDA},   // 64 hex
        {"", "12345678", RED_SIN_NOMBRE},
        {"012345678901234567890123456789012", "12345678", RED_NOMBRE_LARGO},   // 33 bytes
        {"Casa", "1234567", RED_CLAVE_CORTA},
        {"Casa", "g123456789012345678901234567890123456789012345678901234567890123", RED_CLAVE_LARGA},   // 64, no hex
        {"Casa", "contrase\xC3\xB1" "a1", RED_CLAVE_RARA},     // ñ
    };
    for (const Caso &c : C) {
        ErrorRed e = net_validar_red(c.s, c.k);
        if (e != c.e) return mal(d, n, "red «%s»: da «%s» (esperado «%s»)", c.s, net_texto_error_red(e), net_texto_error_red(c.e));
    }
    snprintf(d, n, "%u casos: nombre de 1 a 32 bytes; contraseña vacía, de 8 a 63 o 64 hexadecimales",
             (unsigned)(sizeof(C) / sizeof(C[0])));
    return true;
}

// --- 6. Hora: solo manda el origen elegido; la manual nunca es fiable ---------------------------------------
static bool r_origen_hora(char *d, size_t n)
{
    static const FuenteHora F[] = {FUENTE_NINGUNA, FUENTE_GPS, FUENTE_NTP, FUENTE_MANUAL};
    for (int o = 0; o < HORA_N; o++)
        for (FuenteHora f : F) {
            bool deberia = (o == HORA_GPS && f == FUENTE_GPS) || (o == HORA_NTP && f == FUENTE_NTP) ||
                           (o == HORA_MANUAL && f == FUENTE_MANUAL);
            if (hora_fuente_permitida((OrigenHora)o, f) != deberia)
                return mal(d, n, "con el origen «%s», %s %s poner la hora", hora_texto_origen((OrigenHora)o),
                           hora_texto_fuente(f), deberia ? "no puede" : "puede");
        }
    if (!hora_fuente_fiable(FUENTE_GPS) || !hora_fuente_fiable(FUENTE_NTP) || hora_fuente_fiable(FUENTE_MANUAL) ||
        hora_fuente_fiable(FUENTE_NINGUNA))
        return mal(d, n, "la hora manual cuenta como fiable (o la del GPS/NTP no)");
    snprintf(d, n, "el GPS no pisa la hora manual ni la de NTP (ni al revés); la manual no vale para los códigos TOTP");
    return true;
}

// Cambia la zona un momento y la deja como estaba (en el T-Deck es la del usuario).
struct ZonaTemporal {
    char antes[64];
    bool habia;
    ZonaTemporal()
    {
        const char *t = getenv("TZ");
        habia = t != nullptr;
        snprintf(antes, sizeof(antes), "%s", t ? t : "");
    }
    void poner(const char *tz)
    {
        setenv("TZ", tz, 1);
        tzset();
    }
    ~ZonaTemporal()
    {
        if (habia) setenv("TZ", antes, 1);
        else unsetenv("TZ");
        tzset();
    }
};

static bool r_zonas(char *d, size_t n)
{
    // UTC: 15-1-2026 12:00, 15-7-2026 12:00, cambios de hora de marzo y octubre de 2026 (justo antes y justo
    // al llegar a la 01:00 UTC).
    static const time_t INSTANTES[6] = {1768478400, 1784116800, 1774745999, 1774746000, 1792889999, 1792890000};
    static const char *ESPERADO[][6] = {
        {"13:00:00", "14:00:00", "01:59:59", "03:00:00", "02:59:59", "02:00:00"},   // península
        {"12:00:00", "13:00:00", "00:59:59", "02:00:00", "01:59:59", "01:00:00"},   // Canarias
        {"14:00:00", "15:00:00", "02:59:59", "04:00:00", "03:59:59", "03:00:00"},   // Europa del este
        {"12:00:00", "12:00:00", "00:59:59", "01:00:00", "00:59:59", "01:00:00"},   // UTC
        {"06:00:00", "06:00:00", "18:59:59", "19:00:00", "18:59:59", "19:00:00"},   // México
        {"07:00:00", "07:00:00", "19:59:59", "20:00:00", "19:59:59", "20:00:00"},   // Colombia
        {"08:00:00", "08:00:00", "20:59:59", "21:00:00", "20:59:59", "21:00:00"},   // Venezuela
        {"09:00:00", "09:00:00", "21:59:59", "22:00:00", "21:59:59", "22:00:00"},   // Argentina
        {"07:00:00", "08:00:00", "20:59:59", "21:00:00", "20:59:59", "21:00:00"},   // Nueva York
        {"04:00:00", "05:00:00", "17:59:59", "18:00:00", "17:59:59", "18:00:00"},   // Los Ángeles
    };
    if (N_ZONAS != sizeof(ESPERADO) / sizeof(ESPERADO[0])) return mal(d, n, "hay %u zonas y %u comprobadas", (unsigned)N_ZONAS,
                                                                      (unsigned)(sizeof(ESPERADO) / sizeof(ESPERADO[0])));
    if (zona_indice("CET-1CEST,M3.5.0,M10.5.0/3") != 0) return mal(d, n, "la primera zona no es la de Madrid (por defecto)");
    if (zona_indice("XYZ3") != -1) return mal(d, n, "encuentra una zona que no está");
    ZonaTemporal z;
    for (size_t i = 0; i < N_ZONAS; i++) {
        z.poner(ZONAS[i].posix);
        for (int k = 0; k < 6; k++) {
            struct tm lt;
            time_t t = INSTANTES[k];
            localtime_r(&t, &lt);
            char h[12];
            snprintf(h, sizeof(h), "%02d:%02d:%02d", lt.tm_hour, lt.tm_min, lt.tm_sec);
            if (strcmp(h, ESPERADO[i][k]) != 0)
                return mal(d, n, "%s: a las %lld UTC da %s (debía: %s)", ZONAS[i].nombre, (long long)t, h, ESPERADO[i][k]);
        }
    }
    snprintf(d, n, "%u zonas, invierno, verano y los dos cambios de hora de 2026", (unsigned)N_ZONAS);
    return true;
}

static bool r_hora_manual(char *d, size_t n)
{
    ZonaTemporal z;
    struct Caso { int zona, a, m, dia, h, mi; int64_t utc; };
    static const Caso C[] = {
        {0, 2026, 12, 5, 18, 30, 1796491800LL},   // Madrid, invierno (UTC+1)
        {0, 2026, 7, 1, 9, 15, 1782890100LL},     // Madrid, verano (UTC+2)
        {1, 2026, 12, 5, 18, 30, 1796495400LL},   // Canarias (UTC+0)
    };
    for (const Caso &c : C) {
        z.poner(ZONAS[c.zona].posix);
        int64_t u = 0;
        if (!hora_local_a_utc(c.a, c.m, c.dia, c.h, c.mi, &u) || u != c.utc)
            return mal(d, n, "%s, %d-%d-%d %02d:%02d da %lld (debía: %lld)", ZONAS[c.zona].nombre, c.dia, c.m, c.a, c.h, c.mi,
                       (long long)u, (long long)c.utc);
    }
    z.poner(ZONAS[0].posix);
    int64_t u = 0;
    if (hora_local_a_utc(2026, 2, 29, 10, 0, &u) || hora_local_a_utc(2026, 13, 1, 10, 0, &u) ||
        hora_local_a_utc(2026, 4, 31, 10, 0, &u) || hora_local_a_utc(2026, 5, 1, 24, 0, &u) ||
        hora_local_a_utc(2026, 5, 1, 10, 60, &u) || hora_local_a_utc(2024, 5, 1, 10, 0, &u))
        return mal(d, n, "acepta una fecha u hora imposible");
    if (!hora_local_a_utc(2028, 2, 29, 10, 0, &u) || dias_del_mes(2028, 2) != 29 || dias_del_mes(2026, 2) != 28 ||
        dias_del_mes(2100, 2) != 28 || dias_del_mes(2000, 2) != 29)
        return mal(d, n, "los años bisiestos no cuadran");
    snprintf(d, n, "hora puesta a mano -> UTC exacta (invierno, verano y Canarias); fechas imposibles rechazadas");
    return true;
}

// --- 7. Seguridad (Configuración): lo que se puede elegir vale ---------------------------------------------
static bool r_opciones_seguridad(char *d, size_t n)
{
    AuthConfig c = auth_config_defecto();
    if (!auth_config_valida(c)) return mal(d, n, "los ajustes por defecto no valen");
    if (c.limite_fallos != 10 || c.intentos_pregunta != 1 || c.retraso_max_s != 900 || c.bloqueo_s != 300)
        return mal(d, n, "los de por defecto no son 10 fallos, 1 intento, 15 min y 5 min");
    for (size_t i = 0; i < AUTH_N_OPC_LIMITE; i++) {
        AuthConfig x = c;
        x.limite_fallos = AUTH_OPC_LIMITE[i];
        if (!auth_config_valida(x)) return mal(d, n, "el límite de %u fallos no vale", AUTH_OPC_LIMITE[i]);
    }
    for (size_t i = 0; i < AUTH_N_OPC_INTENTOS; i++) {
        AuthConfig x = c;
        x.intentos_pregunta = AUTH_OPC_INTENTOS[i];
        if (!auth_config_valida(x)) return mal(d, n, "%u intentos en la pregunta no vale", AUTH_OPC_INTENTOS[i]);
    }
    for (size_t i = 0; i < AUTH_N_OPC_RETRASO; i++) {
        AuthConfig x = c;
        x.retraso_max_s = AUTH_OPC_RETRASO[i];
        if (!auth_config_valida(x)) return mal(d, n, "un retraso máximo de %u s no vale", AUTH_OPC_RETRASO[i]);
    }
    for (size_t i = 0; i < AUTH_N_OPC_BLOQUEO; i++) {
        AuthConfig x = c;
        x.bloqueo_s = AUTH_OPC_BLOQUEO[i];
        if (!auth_config_valida(x)) return mal(d, n, "un bloqueo de %u s no vale", AUTH_OPC_BLOQUEO[i]);
    }
    // Que estén las de por defecto (si no, la pantalla no sabría enseñarlas).
    bool l = false, r = false, b = false;
    for (size_t i = 0; i < AUTH_N_OPC_LIMITE; i++) l = l || AUTH_OPC_LIMITE[i] == c.limite_fallos;
    for (size_t i = 0; i < AUTH_N_OPC_RETRASO; i++) r = r || AUTH_OPC_RETRASO[i] == c.retraso_max_s;
    for (size_t i = 0; i < AUTH_N_OPC_BLOQUEO; i++) b = b || AUTH_OPC_BLOQUEO[i] == c.bloqueo_s;
    if (!l || !r || !b) return mal(d, n, "los valores por defecto no están entre los que se pueden elegir");
    AuthConfig x = c;
    x.limite_fallos = 0;
    AuthConfig y = c;
    y.bloqueo_s = 10;
    if (auth_config_valida(x) || auth_config_valida(y)) return mal(d, n, "acepta ajustes imposibles (0 fallos, 10 s)");
    // El retraso tras muchos fallos no pasa del máximo elegido.
    x = c;
    x.retraso_max_s = 60;
    if (auth_retraso_ms_cfg(9, x) != 60000 || auth_retraso_ms_cfg(4, x) != 10000)
        return mal(d, n, "con 1 min de máximo, los retrasos no cuadran");
    snprintf(d, n, "%u opciones válidas; las de por defecto, entre ellas",
             (unsigned)(AUTH_N_OPC_LIMITE + AUTH_N_OPC_INTENTOS + AUTH_N_OPC_RETRASO + AUTH_N_OPC_BLOQUEO));
    return true;
}

// --- 8. Cambios de seguridad sobre una cabecera de PRUEBA en la RAM (nada se escribe) ----------------------
// En la PSRAM (regla de memoria): mem_reservar, que además lo borra al soltarlo.
struct DatosCambios {
    TrabajoActualizar tu;
    CabeceraClaves cab, antes;
};

static bool abre_con_codigo(const CabeceraClaves &c, const char *codigo, const uint8_t dek[CLAVE_TAM])
{
    char norm[CODIGO_REC_NORM];
    uint8_t k[CLAVE_TAM], x[CLAVE_TAM];
    bool ok = codigo_rec_normalizar(codigo, norm) && cab_derivar(c, c.sal_r, norm, strlen(norm), k) &&
              cab_abrir_recuperacion(c, k, x) && memcmp(x, dek, CLAVE_TAM) == 0;
    cripto_borrar(norm, sizeof(norm));
    cripto_borrar(k, sizeof(k));
    cripto_borrar(x, sizeof(x));
    return ok;
}

static bool cambios(DatosCambios &D, char *d, size_t n)
{
    static const char *PWD = "prueba falsa de la fase seis", *PWD2 = "otra prueba falsa bastante larga",
                      *COA = "coaccion falsa de prueba";
    uint8_t dek[CLAVE_TAM];
    char cod1[CODIGO_REC_TXT], cod2[CODIGO_REC_TXT];
    if (!cab_nueva(&D.cab, CAB_MIN_ITER) || !trng_llenar(dek, CLAVE_TAM) || !codigo_rec_generar(cod1) ||
        !codigo_rec_generar(cod2))
        return mal(d, n, "no se pudo preparar la cabecera de prueba (¿TRNG?)");
    // Contraseña y código de recuperación iniciales.
    auth_actualizar_borrar(&D.tu);
    D.tu.con_contrasena = D.tu.con_codigo = true;
    snprintf(D.tu.contrasena, sizeof(D.tu.contrasena), "%s", PWD);
    snprintf(D.tu.codigo, sizeof(D.tu.codigo), "%s", cod1);
    memcpy(D.tu.dek, dek, CLAVE_TAM);
    if (!auth_aplicar_cambios(&D.cab, &D.tu)) return mal(d, n, "no se pudo poner la contraseña de prueba");
    // Comprobar la contraseña actual (antes de cada cambio de Seguridad).
    if (!auth_comprobar_en(D.cab, PWD, dek)) return mal(d, n, "la contraseña buena no se reconoce");
    if (auth_comprobar_en(D.cab, "prueba falsa de la fase siete", dek) || auth_comprobar_en(D.cab, "", dek))
        return mal(d, n, "una contraseña equivocada (o vacía) se da por buena");
    uint8_t otra[CLAVE_TAM];
    memcpy(otra, dek, CLAVE_TAM);
    otra[0] ^= 1;
    if (auth_comprobar_en(D.cab, PWD, otra)) return mal(d, n, "vale con otra DEK distinta de la de la sesión");
    // Código de coacción: en Configuración no sirve como contraseña (y no destruye nada).
    auth_actualizar_borrar(&D.tu);
    D.tu.con_coaccion = true;
    snprintf(D.tu.coaccion, sizeof(D.tu.coaccion), "%s", COA);
    memcpy(D.tu.dek, dek, CLAVE_TAM);
    if (!auth_aplicar_cambios(&D.cab, &D.tu)) return mal(d, n, "no se pudo poner el código de coacción");
    if (auth_comprobar_en(D.cab, COA, dek)) return mal(d, n, "el código de coacción vale para cambiar la seguridad");
    if (!auth_comprobar_en(D.cab, PWD, dek)) return mal(d, n, "tras poner la coacción, la contraseña ya no vale");
    // Código de coacción igual que la contraseña: no vale (5.5).
    auth_actualizar_borrar(&D.tu);
    D.tu.con_coaccion = true;
    snprintf(D.tu.coaccion, sizeof(D.tu.coaccion), "%s", PWD);
    memcpy(D.tu.dek, dek, CLAVE_TAM);
    D.antes = D.cab;
    if (auth_aplicar_cambios(&D.cab, &D.tu) || !D.tu.coaccion_es_clave)
        return mal(d, n, "acepta un código de coacción igual que la contraseña");
    D.cab = D.antes;   // (como hace el trabajo de verdad: si falla, la cabecera no se guarda)
    // Código de recuperación nuevo: el viejo deja de valer; el nuevo abre la MISMA DEK.
    if (!abre_con_codigo(D.cab, cod1, dek)) return mal(d, n, "el código de recuperación de prueba no abre");
    auth_actualizar_borrar(&D.tu);
    D.tu.con_codigo = true;
    snprintf(D.tu.codigo, sizeof(D.tu.codigo), "%s", cod2);
    memcpy(D.tu.dek, dek, CLAVE_TAM);
    if (!auth_aplicar_cambios(&D.cab, &D.tu)) return mal(d, n, "no se pudo poner el código de recuperación nuevo");
    if (!abre_con_codigo(D.cab, cod2, dek)) return mal(d, n, "el código de recuperación nuevo no abre la bóveda");
    if (abre_con_codigo(D.cab, cod1, dek)) return mal(d, n, "el código de recuperación VIEJO sigue abriendo");
    if (!auth_comprobar_en(D.cab, PWD, dek)) return mal(d, n, "cambiar el código estropea la contraseña");
    // Contraseña nueva (y la coacción, otra vez o quitada, 5.5): la vieja deja de valer; la DEK es la misma.
    auth_actualizar_borrar(&D.tu);
    D.tu.con_contrasena = D.tu.con_coaccion = true;
    snprintf(D.tu.contrasena, sizeof(D.tu.contrasena), "%s", PWD2);
    D.tu.coaccion[0] = 0;
    memcpy(D.tu.dek, dek, CLAVE_TAM);
    if (!auth_aplicar_cambios(&D.cab, &D.tu)) return mal(d, n, "no se pudo cambiar la contraseña");
    if (auth_comprobar_en(D.cab, PWD, dek)) return mal(d, n, "la contraseña VIEJA sigue valiendo");
    if (!auth_comprobar_en(D.cab, PWD2, dek)) return mal(d, n, "la contraseña nueva no abre la misma DEK");
    uint8_t k[CLAVE_TAM], x[CLAVE_TAM];
    bool coa_viva = cab_derivar(D.cab, D.cab.sal_m, COA, strlen(COA), k) && cab_abrir(D.cab, k, x) == CLAVE_COACCION;
    cripto_borrar(k, sizeof(k));
    cripto_borrar(x, sizeof(x));
    if (coa_viva) return mal(d, n, "tras cambiar la contraseña, el código de coacción viejo sigue activo");
    if (!abre_con_codigo(D.cab, cod2, dek)) return mal(d, n, "cambiar la contraseña estropea el código de recuperación");
    cripto_borrar(dek, sizeof(dek));
    cripto_borrar(otra, sizeof(otra));
    cripto_borrar(cod1, sizeof(cod1));
    cripto_borrar(cod2, sizeof(cod2));
    snprintf(d, n, "comprobar la actual (la de coacción no vale), código nuevo (el viejo deja de valer) y contraseña nueva "
                   "(misma DEK, coacción quitada)");
    return true;
}

static bool r_cambios_seguridad(char *d, size_t n)
{
    DatosCambios *D = (DatosCambios *)mem_reservar(sizeof(DatosCambios));
    if (!D) return mal(d, n, "sin memoria para la cabecera de prueba (%u B en la PSRAM)", (unsigned)sizeof(DatosCambios));
    memset(D, 0, sizeof(*D));
    bool ok = cambios(*D, d, n);
    mem_liberar(D);   // (se borra entero al soltarlo)
    return ok;
}

const Prueba PRUEBAS_RED[] = {
    {"Tiempo: icono según el código WMO", 0, r_wmo},
    {"Tiempo: coordenadas redondeadas a ~10 km", 0, r_coordenadas},
    {"Tiempo: leer la respuesta de Open-Meteo", 0, r_respuesta},
    {"Hora por Internet (NTP): paquetes", 0, r_ntp},
    {"Wi-Fi: elegir solo redes autorizadas", 0, r_elegir_red},
    {"Wi-Fi: nombre y contraseña válidos", 0, r_validar_red},
    {"Hora: solo manda el origen elegido", 0, r_origen_hora},
    {"Zonas horarias (y cambios de hora)", 0, r_zonas},
    {"Hora puesta a mano", 0, r_hora_manual},
    {"Seguridad: opciones de Configuración", 0, r_opciones_seguridad},
    {"Seguridad: contraseña, coacción y código nuevos (prueba)", 0, r_cambios_seguridad},
};
const size_t N_PRUEBAS_RED = sizeof(PRUEBAS_RED) / sizeof(PRUEBAS_RED[0]);
