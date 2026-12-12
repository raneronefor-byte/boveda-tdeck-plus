// gps.h — GPS por UART con TinyGPS++ (u-blox MIA-M10Q o Quectel L76K según el lote).
// Solo recibe: no se envía nada al módulo (pasivo y privado).
// Su hora UTC pone en hora el reloj del sistema; la hora local sale de la zona horaria.
#pragma once
#include <stdint.h>
#include "net.h"   // OrigenHora, FuenteHora

enum GpsEstado : uint8_t {
    GPS_DETECTANDO = 0,   // probando velocidades del puerto
    GPS_NO_ENCONTRADO,    // no llega nada válido a ninguna velocidad (sigue reintentando)
    GPS_SIN_POSICION,     // hay GPS, pero aún sin posición
    GPS_CON_POSICION,     // posición válida
};

void gps_iniciar();
void gps_loop();                 // llamar a menudo desde loop(): lee el puerto sin bloquear

GpsEstado gps_estado();
uint8_t gps_satelites();
uint32_t gps_baudios();          // velocidad detectada (0 si aún no)

// Lo que da el GPS ahora (Fase 5, pantalla del GPS). 'valida' = posición de hace menos de 5 s.
struct PosicionGps {
    bool valida;
    double lat, lon;          // grados (sur y oeste, negativos)
    bool hay_altitud;
    double altitud_m;
    double velocidad_kmh;
    bool hay_rumbo;
    double rumbo;             // grados, solo si se mueve
    double hdop;              // precisión (cuanto más bajo, mejor; 0 = no se sabe)
    uint32_t edad_ms;         // cuánto hace de la última posición
};
void gps_posicion(PosicionGps *p);
// La última posición buena de este arranque (solo en la RAM: nunca se guarda en la tarjeta ni
// en la NVS). false si aún no ha habido ninguna.
bool gps_ultima_posicion(double *lat, double *lon);
// Solo para las pruebas automáticas: una posición falsa (nullptr = volver al GPS de verdad).
void gps_simular(const PosicionGps *p);

// --- Hora del sistema (Fase 6: GPS, NTP o Manual) -------------------------------------
// Solo el origen elegido en Configuración pone en hora el reloj (net.h: hora_fuente_permitida). Al
// cambiar de origen, la hora que había se queda (con su fuente) hasta que el nuevo la ponga.
void hora_set_origen(OrigenHora o);
OrigenHora hora_origen();
FuenteHora hora_fuente();               // quién puso la hora que tiene ahora el reloj
uint32_t hora_ms_desde_ajuste();        // cuánto hace (0 si nunca)
// La ponen NTP (net_esp.cpp) y la pantalla de la hora manual. false si su origen no es el elegido.
bool hora_poner_ntp(int64_t unix_ms);
bool hora_poner_manual(int64_t unix_s);  // se pierde al apagar (no hay RTC con pila)
// Hay hora (de quien sea).
bool hora_valida();
// Hora fiable para los códigos TOTP: la del GPS o la de NTP; nunca la manual.
bool hora_fiable();
// Aplica la zona horaria POSIX (p. ej. "CET-1CEST,M3.5.0,M10.5.0/3").
void hora_set_zona(const char *tz_posix);
