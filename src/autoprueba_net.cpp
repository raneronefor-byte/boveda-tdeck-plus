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
#include "textos.h"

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
            if (net_icono_wmo(c) != t.ico) return mal(d, n, TXT(EL_CODIGO_DA_EL_ICONO_DEBERIA), c, (int)net_icono_wmo(c), (int)t.ico);
    if (net_icono_wmo(4) != TIEMPO_SOLNUBE || net_icono_wmo(-1) != TIEMPO_SOLNUBE)
        return mal(d, n, TXT(UN_CODIGO_DESCONOCIDO_NO_DA_SOL));
    if (strcmp(net_texto_wmo(0), TXT(DESPEJADO)) || strcmp(net_texto_wmo(73), TXT(NIEVE)) || strcmp(net_texto_wmo(96), TXT(TORMENTA)))
        return mal(d, n, TXT(LOS_NOMBRES_DEL_TIEMPO_NO_SON));
    snprintf(d, n, TXT(CODIGOS_WMO_CON_SU_ICONO_SOL_SOL), k);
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
        if (!net_ruta_tiempo(c.lat, c.lon, r, sizeof(r))) return mal(d, n, TXT(NO_DA_DIRECCION), c.lat, c.lon);
        snprintf(esperado, sizeof(esperado),
                 "/v1/forecast?latitude=%s&longitude=%s&current=temperature_2m,weather_code&timezone=auto", c.la, c.lo);
        if (strcmp(r, esperado) != 0) return mal(d, n, TXT(DA), c.lat, c.lon, r);
    }
    if (net_ruta_tiempo(91.0, 0, r, sizeof(r)) || net_ruta_tiempo(0, -181.0, r, sizeof(r)) ||
        net_ruta_tiempo(NAN, 0, r, sizeof(r)))
        return mal(d, n, TXT(ACEPTA_COORDENADAS_IMPOSIBLES));
    if (net_ruta_tiempo(40.4, -3.7, r, 40)) return mal(d, n, TXT(NO_AVISA_SI_LA_DIRECCION_NO_CABE));
    snprintf(d, n, TXT(CASOS_SOLO_1_DECIMAL_10_KM_SALE), (unsigned)(sizeof(C) / sizeof(C[0])));
    return true;
}

// --- 3. La respuesta de Open-Meteo ---------------------------------------------------------------------------
// La que dio el servidor el 2026-12-05 para Madrid (40.4, -3.7).
static const char RESP_OPEN_METEO[] = NO_T(
    "HTTP/1.1 200 OK\r\nDate: Sat, 05 Dec 2026 11:41:02 GMT\r\nContent-Type: application/json; charset=utf-8\r\n"
    "Connection: close\r\nX-RateLimit-Limit: 600.0\r\n\r\n"
    "{\"latitude\":40.39599,\"longitude\":-3.6793447,\"generationtime_ms\":0.029325485229492188,"
    "\"utc_offset_seconds\":3600,\"timezone\":\"Europe/Madrid\",\"timezone_abbreviation\":\"GMT+1\",\"elevation\":602.0,"
    "\"current_units\":{\"time\":\"iso8601\",\"interval\":\"seconds\",\"temperature_2m\":\"\xC2\xB0" "C\",\"weather_code\":"
    "\"wmo code\"},\"current\":{\"time\":\"2026-12-05T12:30\",\"interval\":900,\"temperature_2m\":8.5,\"weather_code\":1}}");

static bool r_respuesta(char *d, size_t n)
{
    int estado = 0;
    size_t ini = 0;
    size_t len = strlen(RESP_OPEN_METEO);
    if (!net_http(RESP_OPEN_METEO, len, &estado, &ini) || estado != 200)
        return mal(d, n, TXT(NO_RECONOCE_LA_RESPUESTA_HTTP));
    float t = 0;
    int c = -1;
    if (!net_leer_tiempo(RESP_OPEN_METEO + ini, len - ini, &t, &c) || fabsf(t - 8.5f) > 0.001f || c != 1)
        return mal(d, n, TXT(DE_LA_RESPUESTA_DE_OPEN_METEO), t, c);
    const char *entero = "{\"current\":{\"temperature_2m\":-3,\"weather_code\":71}}";
    if (!net_leer_tiempo(entero, strlen(entero), &t, &c) || t != -3.0f || c != 71)
        return mal(d, n, TXT(UNA_TEMPERATURA_SIN_DECIMALES_NO));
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
        if (net_leer_tiempo(m, strlen(m), &t, &c)) return mal(d, n, TXT(ACEPTA_UNA_RESPUESTA_MALA), m);
    const char *r404 = NO_T("HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\n\r\n");
    if (!net_http(r404, strlen(r404), &estado, &ini) || estado != 404) return mal(d, n, TXT(NO_RECONOCE_UN_404));
    const char *cortada = NO_T("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\n");
    if (net_http(cortada, strlen(cortada), &estado, &ini)) return mal(d, n, TXT(DA_POR_BUENA_UNA_RESPUESTA));
    if (net_http(NO_T("SSH-2.0-OpenSSH"), 15, &estado, &ini)) return mal(d, n, TXT(DA_POR_BUENA_UNA_RESPUESTA_QUE));
    snprintf(d, n, TXT(MADRID_8_5_C_CASI_DESPEJADO_7));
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
    if (p[0] != 0x23 || memcmp(p + 40, g, 8) != 0) return mal(d, n, TXT(LA_PETICION_NO_ES_DE_CLIENTE_V4));
    for (int i = 1; i < 40; i++)
        if (p[i]) return mal(d, n, TXT(LA_PETICION_LLEVA_ALGO_MAS_QUE), i);
    int64_t ms = 0;
    // 2026-11-29 (Unix 1796000000) y medio segundo; LI 0, versión 4, modo 4; estrato 1.
    respuesta_ntp(p, g, 0x24, 1, 0xEEB74780u, 0x80000000u);
    ResultadoNtp r = ntp_respuesta(p, NTP_TAM, g, &ms);
    if (r != NTP_BIEN || ms != 1796000000500LL)
        return mal(d, n, TXT(RESPUESTA_BUENA_Y_MS_DEBIA), ntp_texto(r), (long long)ms);
    respuesta_ntp(p, g, 0x24, 2, 0x081D6100u, 0);   // 2040-06-01: el contador ya ha dado la vuelta (era 1)
    if (ntp_respuesta(p, NTP_TAM, g, &ms) != NTP_BIEN || ms != 2222121600000LL)
        return mal(d, n, TXT(DESPUES_DE_2036_ERA_1_NO_DA_LA));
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
        if (r != m.esperado) return mal(d, n, TXT(UN_PAQUETE_MALO_DA_DEBIA), ntp_texto(r), ntp_texto(m.esperado));
        if (ms != 12345) return mal(d, n, TXT(UN_PAQUETE_MALO_CAMBIA_LA_HORA));
    }
    snprintf(d, n, TXT(PETICION_V4_CON_GALLETA_HORA));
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
    RedVista v[] = {vista(NO_T("Vecino"), -40), vista(NO_T("MiCasa"), -70), vista(NO_T("MiCasa"), -50), vista(NO_T("Bar"), -60), vista("", -30)};
    const char *aut[] = {NO_T("Bar"), NO_T("MiCasa"), NO_T("Lejana")};
    int iv = -1;
    int r = net_elegir_red(v, 5, aut, 3, &iv);
    if (r != 1 || iv != 2) return mal(d, n, TXT(ELIGE_LA_RED_VISTA_DEBIA_SER), r, iv);
    const char *solo_vecino[] = {"vecino"};   // las mayúsculas cuentan en el nombre de una red
    if (net_elegir_red(v, 5, solo_vecino, 1, &iv) != -1 || iv != -1) return mal(d, n, TXT(SE_CONECTA_A_UNA_RED_NO));
    if (net_elegir_red(v, 5, aut, 0, &iv) != -1) return mal(d, n, TXT(SIN_REDES_AUTORIZADAS_ELIGE));
    if (net_elegir_red(v, 0, aut, 3, &iv) != -1) return mal(d, n, TXT(SIN_REDES_CERCA_ELIGE_ALGUNA));
    const char *oculta[] = {""};
    if (net_elegir_red(v, 5, oculta, 1, &iv) != -1) return mal(d, n, TXT(ELIGE_UNA_RED_OCULTA_SIN_NOMBRE));
    if (strcmp(net_senal(-50), TXT(EXCELENTE)) || strcmp(net_senal(-60), TXT(BUENA)) || strcmp(net_senal(-75), TXT(REGULAR)) ||
        strcmp(net_senal(-85), TXT(DEBIL)))
        return mal(d, n, TXT(LOS_NOMBRES_DE_LA_SENAL_NO_SON));
    snprintf(d, n, TXT(SOLO_AUTORIZADAS_LA_DE_MAS_SENAL));
    return true;
}

static bool r_validar_red(char *d, size_t n)
{
    struct Caso { const char *s, *k; ErrorRed e; };
    static const Caso C[] = {
        {NO_T("Casa"), "", RED_VALIDA},                              // abierta
        {NO_T("Casa"), "12345678", RED_VALIDA},
        {NO_T("Casa"), NO_T("clave con espacios y {}"), RED_VALIDA},
        {NO_T("Casa"), "0123456789abcdefABCDEF0123456789abcdef0123456789abcdef0123456789", RED_VALIDA},   // 64 hex
        {"", "12345678", RED_SIN_NOMBRE},
        {"012345678901234567890123456789012", "12345678", RED_NOMBRE_LARGO},   // 33 bytes
        {NO_T("Casa"), "1234567", RED_CLAVE_CORTA},
        {NO_T("Casa"), "g123456789012345678901234567890123456789012345678901234567890123", RED_CLAVE_LARGA},   // 64, no hex
        {NO_T("Casa"), NO_T("contrase\xC3\xB1" "a1"), RED_CLAVE_RARA},     // ñ
    };
    for (const Caso &c : C) {
        ErrorRed e = net_validar_red(c.s, c.k);
        if (e != c.e) return mal(d, n, TXT(RED_DA_ESPERADO), c.s, net_texto_error_red(e), net_texto_error_red(c.e));
    }
    snprintf(d, n, TXT(CASOS_NOMBRE_DE_1_A_32_BYTES),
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
                return mal(d, n, TXT(CON_EL_ORIGEN_PONER_LA_HORA), hora_texto_origen((OrigenHora)o),
                           hora_texto_fuente(f), deberia ? TXT(NO_PUEDE) : TXT(PUEDE));
        }
    if (!hora_fuente_fiable(FUENTE_GPS) || !hora_fuente_fiable(FUENTE_NTP) || hora_fuente_fiable(FUENTE_MANUAL) ||
        hora_fuente_fiable(FUENTE_NINGUNA))
        return mal(d, n, TXT(LA_HORA_MANUAL_CUENTA_COMO));
    snprintf(d, n, TXT(EL_GPS_NO_PISA_LA_HORA_MANUAL_NI));
    return true;
}

// Cambia la zona un momento y la deja como estaba (en el T-Deck es la del usuario).
struct ZonaTemporal {
    char antes[64];
    bool habia;
    ZonaTemporal()
    {
        const char *t = getenv(NO_T("TZ"));
        habia = t != nullptr;
        snprintf(antes, sizeof(antes), "%s", t ? t : "");
    }
    void poner(const char *tz)
    {
        setenv(NO_T("TZ"), tz, 1);
        tzset();
    }
    ~ZonaTemporal()
    {
        if (habia) setenv(NO_T("TZ"), antes, 1);
        else unsetenv(NO_T("TZ"));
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
    if (N_ZONAS != sizeof(ESPERADO) / sizeof(ESPERADO[0])) return mal(d, n, TXT(HAY_ZONAS_Y_COMPROBADAS), (unsigned)N_ZONAS,
                                                                      (unsigned)(sizeof(ESPERADO) / sizeof(ESPERADO[0])));
    if (zona_indice(NO_T("CET-1CEST,M3.5.0,M10.5.0/3")) != 0) return mal(d, n, TXT(LA_PRIMERA_ZONA_NO_ES_LA_DE));
    if (zona_indice(NO_T("XYZ3")) != -1) return mal(d, n, TXT(ENCUENTRA_UNA_ZONA_QUE_NO_ESTA));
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
                return mal(d, n, TXT(A_LAS_UTC_DA_DEBIA), texto_de(ZONAS[i].nombre), (long long)t, h, ESPERADO[i][k]);
        }
    }
    snprintf(d, n, TXT(ZONAS_INVIERNO_VERANO_Y_LOS_DOS), (unsigned)N_ZONAS);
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
            return mal(d, n, TXT(DA_DEBIA), texto_de(ZONAS[c.zona].nombre), c.dia, c.m, c.a, c.h, c.mi,
                       (long long)u, (long long)c.utc);
    }
    z.poner(ZONAS[0].posix);
    int64_t u = 0;
    if (hora_local_a_utc(2026, 2, 29, 10, 0, &u) || hora_local_a_utc(2026, 13, 1, 10, 0, &u) ||
        hora_local_a_utc(2026, 4, 31, 10, 0, &u) || hora_local_a_utc(2026, 5, 1, 24, 0, &u) ||
        hora_local_a_utc(2026, 5, 1, 10, 60, &u) || hora_local_a_utc(2024, 5, 1, 10, 0, &u))
        return mal(d, n, TXT(ACEPTA_UNA_FECHA_U_HORA));
    if (!hora_local_a_utc(2028, 2, 29, 10, 0, &u) || dias_del_mes(2028, 2) != 29 || dias_del_mes(2026, 2) != 28 ||
        dias_del_mes(2100, 2) != 28 || dias_del_mes(2000, 2) != 29)
        return mal(d, n, TXT(LOS_ANOS_BISIESTOS_NO_CUADRAN));
    snprintf(d, n, TXT(HORA_PUESTA_A_MANO_UTC_EXACTA));
    return true;
}

// --- 7. Seguridad (Configuración): lo que se puede elegir vale ---------------------------------------------
static bool r_opciones_seguridad(char *d, size_t n)
{
    AuthConfig c = auth_config_defecto();
    if (!auth_config_valida(c)) return mal(d, n, TXT(LOS_AJUSTES_POR_DEFECTO_NO_VALEN));
    if (c.limite_fallos != 10 || c.intentos_pregunta != 1 || c.retraso_max_s != 900 || c.bloqueo_s != 300)
        return mal(d, n, TXT(LOS_DE_POR_DEFECTO_NO_SON_10));
    for (size_t i = 0; i < AUTH_N_OPC_LIMITE; i++) {
        AuthConfig x = c;
        x.limite_fallos = AUTH_OPC_LIMITE[i];
        if (!auth_config_valida(x)) return mal(d, n, TXT(EL_LIMITE_DE_FALLOS_NO_VALE), AUTH_OPC_LIMITE[i]);
    }
    for (size_t i = 0; i < AUTH_N_OPC_INTENTOS; i++) {
        AuthConfig x = c;
        x.intentos_pregunta = AUTH_OPC_INTENTOS[i];
        if (!auth_config_valida(x)) return mal(d, n, TXT(INTENTOS_EN_LA_PREGUNTA_NO_VALE), AUTH_OPC_INTENTOS[i]);
    }
    for (size_t i = 0; i < AUTH_N_OPC_RETRASO; i++) {
        AuthConfig x = c;
        x.retraso_max_s = AUTH_OPC_RETRASO[i];
        if (!auth_config_valida(x)) return mal(d, n, TXT(UN_RETRASO_MAXIMO_DE_S_NO_VALE), AUTH_OPC_RETRASO[i]);
    }
    for (size_t i = 0; i < AUTH_N_OPC_BLOQUEO; i++) {
        AuthConfig x = c;
        x.bloqueo_s = AUTH_OPC_BLOQUEO[i];
        if (!auth_config_valida(x)) return mal(d, n, TXT(UN_BLOQUEO_DE_S_NO_VALE), AUTH_OPC_BLOQUEO[i]);
    }
    // Que estén las de por defecto (si no, la pantalla no sabría enseñarlas).
    bool l = false, r = false, b = false;
    for (size_t i = 0; i < AUTH_N_OPC_LIMITE; i++) l = l || AUTH_OPC_LIMITE[i] == c.limite_fallos;
    for (size_t i = 0; i < AUTH_N_OPC_RETRASO; i++) r = r || AUTH_OPC_RETRASO[i] == c.retraso_max_s;
    for (size_t i = 0; i < AUTH_N_OPC_BLOQUEO; i++) b = b || AUTH_OPC_BLOQUEO[i] == c.bloqueo_s;
    if (!l || !r || !b) return mal(d, n, TXT(LOS_VALORES_POR_DEFECTO_NO_ESTAN));
    AuthConfig x = c;
    x.limite_fallos = 0;
    AuthConfig y = c;
    y.bloqueo_s = 10;
    if (auth_config_valida(x) || auth_config_valida(y)) return mal(d, n, TXT(ACEPTA_AJUSTES_IMPOSIBLES_0));
    // El retraso tras muchos fallos no pasa del máximo elegido.
    x = c;
    x.retraso_max_s = 60;
    if (auth_retraso_ms_cfg(9, x) != 60000 || auth_retraso_ms_cfg(4, x) != 10000)
        return mal(d, n, TXT(CON_1_MIN_DE_MAXIMO_LOS_RETRASOS));
    snprintf(d, n, TXT(OPCIONES_VALIDAS_LAS_DE_POR),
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
    static const char *PWD = NO_T("prueba falsa de la fase seis"), *PWD2 = NO_T("otra prueba falsa bastante larga"),
                      *COA = NO_T("coaccion falsa de prueba");
    uint8_t dek[CLAVE_TAM];
    char cod1[CODIGO_REC_TXT], cod2[CODIGO_REC_TXT];
    if (!cab_nueva(&D.cab, CAB_MIN_ITER) || !trng_llenar(dek, CLAVE_TAM) || !codigo_rec_generar(cod1) ||
        !codigo_rec_generar(cod2))
        return mal(d, n, TXT(NO_SE_PUDO_PREPARAR_LA_CABECERA));
    // Contraseña y código de recuperación iniciales.
    auth_actualizar_borrar(&D.tu);
    D.tu.con_contrasena = D.tu.con_codigo = true;
    snprintf(D.tu.contrasena, sizeof(D.tu.contrasena), "%s", PWD);
    snprintf(D.tu.codigo, sizeof(D.tu.codigo), "%s", cod1);
    memcpy(D.tu.dek, dek, CLAVE_TAM);
    if (!auth_aplicar_cambios(&D.cab, &D.tu)) return mal(d, n, TXT(NO_SE_PUDO_PONER_LA_CONTRASENA));
    // Comprobar la contraseña actual (antes de cada cambio de Seguridad).
    if (!auth_comprobar_en(D.cab, PWD, dek)) return mal(d, n, TXT(LA_CONTRASENA_BUENA_NO_SE));
    if (auth_comprobar_en(D.cab, NO_T("prueba falsa de la fase siete"), dek) || auth_comprobar_en(D.cab, "", dek))
        return mal(d, n, TXT(UNA_CONTRASENA_EQUIVOCADA_O));
    uint8_t otra[CLAVE_TAM];
    memcpy(otra, dek, CLAVE_TAM);
    otra[0] ^= 1;
    if (auth_comprobar_en(D.cab, PWD, otra)) return mal(d, n, TXT(VALE_CON_OTRA_DEK_DISTINTA_DE_LA));
    // Código de coacción: en Configuración no sirve como contraseña (y no destruye nada).
    auth_actualizar_borrar(&D.tu);
    D.tu.con_coaccion = true;
    snprintf(D.tu.coaccion, sizeof(D.tu.coaccion), "%s", COA);
    memcpy(D.tu.dek, dek, CLAVE_TAM);
    if (!auth_aplicar_cambios(&D.cab, &D.tu)) return mal(d, n, TXT(NO_SE_PUDO_PONER_EL_CODIGO_DE));
    if (auth_comprobar_en(D.cab, COA, dek)) return mal(d, n, TXT(EL_CODIGO_DE_COACCION_VALE_PARA));
    if (!auth_comprobar_en(D.cab, PWD, dek)) return mal(d, n, TXT(TRAS_PONER_LA_COACCION_LA));
    // Código de coacción igual que la contraseña: no vale (5.5).
    auth_actualizar_borrar(&D.tu);
    D.tu.con_coaccion = true;
    snprintf(D.tu.coaccion, sizeof(D.tu.coaccion), "%s", PWD);
    memcpy(D.tu.dek, dek, CLAVE_TAM);
    D.antes = D.cab;
    if (auth_aplicar_cambios(&D.cab, &D.tu) || !D.tu.coaccion_es_clave)
        return mal(d, n, TXT(ACEPTA_UN_CODIGO_DE_COACCION));
    D.cab = D.antes;   // (como hace el trabajo de verdad: si falla, la cabecera no se guarda)
    // Código de recuperación nuevo: el viejo deja de valer; el nuevo abre la MISMA DEK.
    if (!abre_con_codigo(D.cab, cod1, dek)) return mal(d, n, TXT(EL_CODIGO_DE_RECUPERACION_DE));
    auth_actualizar_borrar(&D.tu);
    D.tu.con_codigo = true;
    snprintf(D.tu.codigo, sizeof(D.tu.codigo), "%s", cod2);
    memcpy(D.tu.dek, dek, CLAVE_TAM);
    if (!auth_aplicar_cambios(&D.cab, &D.tu)) return mal(d, n, TXT(NO_SE_PUDO_PONER_EL_CODIGO_DE_2));
    if (!abre_con_codigo(D.cab, cod2, dek)) return mal(d, n, TXT(EL_CODIGO_DE_RECUPERACION_NUEVO));
    if (abre_con_codigo(D.cab, cod1, dek)) return mal(d, n, TXT(EL_CODIGO_DE_RECUPERACION_VIEJO));
    if (!auth_comprobar_en(D.cab, PWD, dek)) return mal(d, n, TXT(CAMBIAR_EL_CODIGO_ESTROPEA_LA));
    // Contraseña nueva (y la coacción, otra vez o quitada, 5.5): la vieja deja de valer; la DEK es la misma.
    auth_actualizar_borrar(&D.tu);
    D.tu.con_contrasena = D.tu.con_coaccion = true;
    snprintf(D.tu.contrasena, sizeof(D.tu.contrasena), "%s", PWD2);
    D.tu.coaccion[0] = 0;
    memcpy(D.tu.dek, dek, CLAVE_TAM);
    if (!auth_aplicar_cambios(&D.cab, &D.tu)) return mal(d, n, TXT(NO_SE_PUDO_CAMBIAR_LA_CONTRASENA));
    if (auth_comprobar_en(D.cab, PWD, dek)) return mal(d, n, TXT(LA_CONTRASENA_VIEJA_SIGUE));
    if (!auth_comprobar_en(D.cab, PWD2, dek)) return mal(d, n, TXT(LA_CONTRASENA_NUEVA_NO_ABRE_LA));
    uint8_t k[CLAVE_TAM], x[CLAVE_TAM];
    bool coa_viva = cab_derivar(D.cab, D.cab.sal_m, COA, strlen(COA), k) && cab_abrir(D.cab, k, x) == CLAVE_COACCION;
    cripto_borrar(k, sizeof(k));
    cripto_borrar(x, sizeof(x));
    if (coa_viva) return mal(d, n, TXT(TRAS_CAMBIAR_LA_CONTRASENA_EL));
    if (!abre_con_codigo(D.cab, cod2, dek)) return mal(d, n, TXT(CAMBIAR_LA_CONTRASENA_ESTROPEA));
    cripto_borrar(dek, sizeof(dek));
    cripto_borrar(otra, sizeof(otra));
    cripto_borrar(cod1, sizeof(cod1));
    cripto_borrar(cod2, sizeof(cod2));
    snprintf(d, n, TXT(COMPROBAR_LA_ACTUAL_LA_DE));
    return true;
}

static bool r_cambios_seguridad(char *d, size_t n)
{
    DatosCambios *D = (DatosCambios *)mem_reservar(sizeof(DatosCambios));
    if (!D) return mal(d, n, TXT(SIN_MEMORIA_PARA_LA_CABECERA_DE), (unsigned)sizeof(DatosCambios));
    memset(D, 0, sizeof(*D));
    bool ok = cambios(*D, d, n);
    mem_liberar(D);   // (se borra entero al soltarlo)
    return ok;
}

const Prueba PRUEBAS_RED[] = {
    {TX_TIEMPO_ICONO_SEGUN_EL_CODIGO_WMO, 0, r_wmo},
    {TX_TIEMPO_COORDENADAS_REDONDEADAS_A, 0, r_coordenadas},
    {TX_TIEMPO_LEER_LA_RESPUESTA_DE_OPEN, 0, r_respuesta},
    {TX_HORA_POR_INTERNET_NTP_PAQUETES, 0, r_ntp},
    {TX_WI_FI_ELEGIR_SOLO_REDES, 0, r_elegir_red},
    {TX_WI_FI_NOMBRE_Y_CONTRASENA, 0, r_validar_red},
    {TX_HORA_SOLO_MANDA_EL_ORIGEN, 0, r_origen_hora},
    {TX_ZONAS_HORARIAS_Y_CAMBIOS_DE_HORA, 0, r_zonas},
    {TX_HORA_PUESTA_A_MANO, 0, r_hora_manual},
    {TX_SEGURIDAD_OPCIONES_DE, 0, r_opciones_seguridad},
    {TX_SEGURIDAD_CONTRASENA_COACCION_Y, 0, r_cambios_seguridad},
};
const size_t N_PRUEBAS_RED = sizeof(PRUEBAS_RED) / sizeof(PRUEBAS_RED[0]);
