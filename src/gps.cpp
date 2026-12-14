// gps.cpp — GPS pasivo + hora del sistema (de dónde sale: ver gps.h y net.h).
// Nunca se escribe la posición en Serial ni en logs.
#include <Arduino.h>
#include <TinyGPS++.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>
#include "board.h"
#include "gps.h"
#include "textos.h"

#define SerialGPS Serial1

static TinyGPSPlus s_gps;
static GpsEstado s_estado = GPS_DETECTANDO;
static uint32_t s_baudios = 0;
static OrigenHora s_origen = HORA_GPS;
static FuenteHora s_fuente = FUENTE_NINGUNA;
static uint32_t s_t_ajuste = 0;

// Detección de la velocidad: se escucha un rato en cada una y se mira si
// llegan frases NMEA con la suma de control correcta.
static const uint32_t BAUDIOS[] = {38400, 9600, 115200};
static const uint8_t N_BAUDIOS = sizeof(BAUDIOS) / sizeof(BAUDIOS[0]);
static const uint32_t ESCUCHA_MS = 1300;
static uint8_t s_idx = 0;
static uint8_t s_rondas = 0;
static uint32_t s_t_inicio = 0;
static uint32_t s_ok_inicio = 0;
static uint32_t s_ultimo_dato_ms = 0;

static void probar_baudios(uint8_t idx)
{
    s_idx = idx;
    SerialGPS.updateBaudRate(BAUDIOS[idx]);
    while (SerialGPS.available()) SerialGPS.read();
    s_t_inicio = millis();
    s_ok_inicio = s_gps.passedChecksum();
}

void gps_iniciar()
{
    SerialGPS.setRxBufferSize(1024);
    SerialGPS.begin(BAUDIOS[0], SERIAL_8N1, BOARD_GPS_RX_PIN, BOARD_GPS_TX_PIN);
    probar_baudios(0);
}

void hora_set_zona(const char *tz_posix)
{
    setenv(NO_T("TZ"), tz_posix, 1);
    tzset();
}

// Días desde 1970-01-01 para una fecha civil (algoritmo de H. Hinnant).
static int64_t dias_desde_civil(int y, unsigned m, unsigned d)
{
    y -= m <= 2;
    const int64_t era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = (unsigned)(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + (int64_t)doe - 719468;
}

static void poner_hora(int64_t unix_ms, FuenteHora f)
{
    struct timeval tv;
    tv.tv_sec = (time_t)(unix_ms / 1000);
    tv.tv_usec = (suseconds_t)((unix_ms % 1000) * 1000);
    settimeofday(&tv, nullptr);
    s_fuente = f;
    s_t_ajuste = millis();
    if (!s_t_ajuste) s_t_ajuste = 1;
}

static void ajustar_hora_desde_gps()
{
    if (!hora_fuente_permitida(s_origen, FUENTE_GPS)) return;   // otro origen elegido: el GPS no la toca
    if (!s_gps.date.isValid() || !s_gps.time.isValid()) return;
    if (s_gps.time.age() > 1500) return;
    int y = s_gps.date.year();
    if (y < 2024 || y > 2099) return;   // antes del primer fijado algunos módulos dan 1980/2080
    time_t t = (time_t)(dias_desde_civil(y, s_gps.date.month(), s_gps.date.day()) * 86400LL
                        + s_gps.time.hour() * 3600 + s_gps.time.minute() * 60 + s_gps.time.second());
    time_t ahora = time(nullptr);
    if (s_fuente != FUENTE_GPS || llabs((long long)(ahora - t)) > 2) poner_hora((int64_t)t * 1000, FUENTE_GPS);
}

void hora_set_origen(OrigenHora o) { s_origen = o < HORA_N ? o : HORA_GPS; }
OrigenHora hora_origen() { return s_origen; }
FuenteHora hora_fuente() { return s_fuente; }
uint32_t hora_ms_desde_ajuste() { return s_t_ajuste ? millis() - s_t_ajuste : 0; }

bool hora_poner_ntp(int64_t unix_ms)
{
    if (!hora_fuente_permitida(s_origen, FUENTE_NTP)) return false;
    poner_hora(unix_ms, FUENTE_NTP);
    return true;
}

bool hora_poner_manual(int64_t unix_s)
{
    if (!hora_fuente_permitida(s_origen, FUENTE_MANUAL)) return false;
    poner_hora(unix_s * 1000, FUENTE_MANUAL);
    return true;
}

void gps_loop()
{
    while (SerialGPS.available()) {
        s_gps.encode((char)SerialGPS.read());
    }
    uint32_t ahora = millis();

    if (s_estado == GPS_DETECTANDO || s_estado == GPS_NO_ENCONTRADO) {
        if (s_gps.passedChecksum() >= s_ok_inicio + 2) {      // frases válidas: velocidad correcta
            s_baudios = BAUDIOS[s_idx];
            s_estado = GPS_SIN_POSICION;
            s_ultimo_dato_ms = ahora;
        } else if (ahora - s_t_inicio > ESCUCHA_MS) {
            uint8_t sig = (s_idx + 1) % N_BAUDIOS;
            if (sig == 0 && ++s_rondas >= 2) s_estado = GPS_NO_ENCONTRADO;   // sigue probando
            probar_baudios(sig);
        }
        return;
    }

    if (s_gps.passedChecksum() != s_ok_inicio) {
        s_ok_inicio = s_gps.passedChecksum();
        s_ultimo_dato_ms = ahora;
    }
    // Si deja de llegar nada durante 10 s, volver a detectar la velocidad.
    if (ahora - s_ultimo_dato_ms > 10000) {
        s_estado = GPS_DETECTANDO;
        s_baudios = 0;
        s_rondas = 0;
        probar_baudios(0);
        return;
    }

    bool posicion = s_gps.location.isValid() && s_gps.location.age() < 5000;
    s_estado = posicion ? GPS_CON_POSICION : GPS_SIN_POSICION;

    if (s_gps.time.isUpdated()) ajustar_hora_desde_gps();
}

GpsEstado gps_estado() { return s_estado; }

uint8_t gps_satelites()
{
    return (s_gps.satellites.isValid() && s_gps.satellites.age() < 5000) ? (uint8_t)s_gps.satellites.value() : 0;
}

uint32_t gps_baudios() { return s_baudios; }

bool hora_valida() { return s_fuente != FUENTE_NINGUNA; }

// La del GPS o la de NTP; nunca la puesta a mano.
bool hora_fiable() { return hora_fuente_fiable(s_fuente); }

// --- Posición (Fase 5) ------------------------------------------------------------------------
static bool s_hay_ultima = false;
static double s_ult_lat = 0, s_ult_lon = 0;
static bool s_simulada = false;
static PosicionGps s_sim;

void gps_simular(const PosicionGps *p)
{
    s_simulada = p != nullptr;
    if (p) s_sim = *p;
    else memset(&s_sim, 0, sizeof(s_sim));
}

void gps_posicion(PosicionGps *p)
{
    if (s_simulada) {
        *p = s_sim;
        return;
    }
    memset(p, 0, sizeof(*p));
    p->valida = s_gps.location.isValid() && s_gps.location.age() < 5000;
    if (!p->valida) return;
    p->lat = s_gps.location.lat();
    p->lon = s_gps.location.lng();
    p->edad_ms = s_gps.location.age();
    p->hay_altitud = s_gps.altitude.isValid() && s_gps.altitude.age() < 5000;
    if (p->hay_altitud) p->altitud_m = s_gps.altitude.meters();
    if (s_gps.speed.isValid() && s_gps.speed.age() < 5000) p->velocidad_kmh = s_gps.speed.kmph();
    p->hay_rumbo = s_gps.course.isValid() && s_gps.course.age() < 5000 && p->velocidad_kmh > 2;
    if (p->hay_rumbo) p->rumbo = s_gps.course.deg();
    if (s_gps.hdop.isValid()) p->hdop = s_gps.hdop.hdop();
    s_hay_ultima = true;
    s_ult_lat = p->lat;
    s_ult_lon = p->lon;
}

bool gps_ultima_posicion(double *lat, double *lon)
{
    if (s_simulada && s_sim.valida) {
        *lat = s_sim.lat;
        *lon = s_sim.lon;
        return true;
    }
    PosicionGps p;
    gps_posicion(&p);   // (de paso, apunta la última si la hay)
    if (!s_hay_ultima) return false;
    *lat = s_ult_lat;
    *lon = s_ult_lon;
    return true;
}
