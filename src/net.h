// net.h — Wi-Fi, hora (GPS, NTP o manual) y tiempo (Open-Meteo): Fase 6.
//
// Dos partes, como auth y crypto:
//  - net.cpp: lo que se calcula (icono según el código WMO, coordenadas redondeadas, la dirección
//    de Open-Meteo, leer su respuesta, paquetes NTP, elegir red, zonas horarias). Sin Arduino: se
//    prueba también en la Raspberry Pi (pruebas/prueba_red.sh).
//  - net_esp.cpp: lo del T-Deck (encender y apagar el Wi-Fi, buscar redes, conectarse, NTP por
//    UDP y HTTPS validando el certificado). Una tarea propia que existe solo mientras trabaja.
//
// Reglas:
//  - El Wi-Fi está apagado: se enciende solo para el tiempo, la hora por NTP o buscar redes, y se
//    apaga al terminar. Solo se conecta a las redes autorizadas (guardadas en la bóveda cifrada).
//  - WiFi.persistent(false) antes de encenderlo: nada del Wi-Fi se guarda en la NVS.
//  - HTTPS validando el certificado (nunca setInsecure()); a Open-Meteo solo van las coordenadas
//    redondeadas a 1 decimal (~10 km).
//  - Con el Wi-Fi encendido no se usa el TRNG (bootloader_random): crypto_esp.cpp lo impide.
// Nada de esto escribe en Serial: ni redes, ni claves, ni la posición.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "textos.h"

// =====================================================================================================
// Tiempo (Open-Meteo)
// =====================================================================================================
// Iconos: 0-1 Sol; 2-3, 45, 48 Sol/Nubes; 51-67, 80-82, 95-99 Lluvia; nieve (71-77,
// 85-86) -> Lluvia mientras no haya icono propio. Lo que no está en la lista -> Sol/Nubes.
enum IconoTiempo : uint8_t { TIEMPO_SOL = 0, TIEMPO_SOLNUBE, TIEMPO_LLUVIA };
IconoTiempo net_icono_wmo(int codigo);
const char *net_texto_wmo(int codigo);   // "Despejado", "Nubes", "Lluvia"…

#define NET_HOST_TIEMPO "api.open-meteo.com"
// Grados redondeados a 1 decimal, en décimas (40,4168 -> 404; -3,7038 -> -37).
int32_t net_decimas(double grados);
// Ruta y consulta de Open-Meteo con las coordenadas redondeadas a 1 decimal (~10 km), p. ej.
// "/v1/forecast?latitude=40.4&longitude=-3.7&current=temperature_2m,weather_code&timezone=auto".
bool net_ruta_tiempo(double lat, double lon, char *out, size_t n);
// La respuesta de Open-Meteo (JSON): temperatura (°C) y código WMO. false si falta algo o no
// tiene sentido.
bool net_leer_tiempo(const char *json, size_t n, float *temp, int *codigo);
// Respuesta HTTP/1.x entera (se pide en HTTP/1.0: sin trozos): código de estado y dónde empieza
// el cuerpo. false si no es una respuesta HTTP o está cortada antes del cuerpo.
bool net_http(const char *resp, size_t n, int *estado, size_t *cuerpo);

// =====================================================================================================
// Hora por NTP (RFC 5905): un solo paquete de ida y otro de vuelta, sin guardar nada.
// =====================================================================================================
#define NTP_TAM 48
// Petición de cliente (versión 4, modo 3). 'galleta' (8 bytes al azar) va como "hora de envío": la
// respuesta buena la devuelve en "originate" (así no cuela una respuesta que no es la nuestra).
void ntp_peticion(uint8_t pkt[NTP_TAM], const uint8_t galleta[8]);
enum ResultadoNtp : uint8_t {
    NTP_BIEN = 0, NTP_CORTO, NTP_MODO, NTP_GALLETA, NTP_ESTRATO, NTP_SIN_SINCRONIZAR, NTP_HORA_RARA,
    NTP_SIN_RESPUESTA, NTP_SIN_DNS,
};
// La respuesta: hora Unix en milisegundos (la de envío del servidor).
ResultadoNtp ntp_respuesta(const uint8_t *pkt, size_t n, const uint8_t galleta[8], int64_t *unix_ms);
const char *ntp_texto(ResultadoNtp r);
#define NTP_SERVIDORES 2
extern const char *const NTP_SERVIDOR[NTP_SERVIDORES];   // hora.roa.es (Real Observatorio de la Armada), es.pool.ntp.org

// =====================================================================================================
// Redes Wi-Fi
// =====================================================================================================
#define NET_SSID_MAX   32   // bytes (lo que admite el Wi-Fi)
#define NET_CLAVE_MAX  64   // bytes: de 8 a 63 caracteres, o 64 cifras hexadecimales
struct RedVista {
    char ssid[NET_SSID_MAX + 1];
    int8_t rssi;          // dBm (cuanto más cerca de 0, mejor)
    bool abierta;         // sin contraseña
};
// De las redes vistas, la autorizada con más señal. Devuelve su índice en 'autorizadas' (-1 si no
// hay ninguna cerca) y en '*vista' el de 'vistas'.
int net_elegir_red(const RedVista *vistas, size_t nv, const char *const *autorizadas, size_t na, int *vista);
enum ErrorRed : uint8_t { RED_VALIDA = 0, RED_SIN_NOMBRE, RED_NOMBRE_LARGO, RED_CLAVE_CORTA, RED_CLAVE_LARGA, RED_CLAVE_RARA };
// Nombre: de 1 a 32 bytes. Contraseña: vacía (red abierta), de 8 a 63 caracteres visibles o 64
// cifras hexadecimales.
ErrorRed net_validar_red(const char *ssid, const char *clave);
const char *net_texto_error_red(ErrorRed e);
const char *net_senal(int8_t rssi);   // "excelente", "buena", "regular" o "débil"

// =====================================================================================================
// Hora: de dónde sale y zonas horarias
// =====================================================================================================
// Origen elegido en Configuración (NVS, no es secreto). Por defecto, el GPS.
enum OrigenHora : uint8_t { HORA_GPS = 0, HORA_NTP, HORA_MANUAL, HORA_N };
// Quién puso la hora que tiene ahora el reloj.
enum FuenteHora : uint8_t { FUENTE_NINGUNA = 0, FUENTE_GPS, FUENTE_NTP, FUENTE_MANUAL };
// Solo el origen elegido pone en hora el reloj (el GPS no pisa la hora manual, ni al revés).
bool hora_fuente_permitida(OrigenHora origen, FuenteHora f);
// Fiable (para los códigos TOTP): la del GPS o la de NTP; nunca la manual.
bool hora_fuente_fiable(FuenteHora f);
const char *hora_texto_origen(OrigenHora o);   // "GPS", "Internet (NTP)", "Manual"
const char *hora_texto_fuente(FuenteHora f);

struct ZonaHoraria {
    IdTexto nombre;       // lo que se enseña (con texto_de(), en el idioma elegido)
    const char *posix;    // la regla (TZ)
};
extern const ZonaHoraria ZONAS[];
extern const size_t N_ZONAS;
int zona_indice(const char *posix);   // -1 si no está en la lista
bool fecha_valida(int anio, int mes, int dia);
int dias_del_mes(int anio, int mes);
// Fecha y hora LOCALES (con la zona activa, la de TZ) -> hora Unix (UTC). false si no es válida.
bool hora_local_a_utc(int anio, int mes, int dia, int hora, int min, int64_t *utc);

// =====================================================================================================
// Solo en el T-Deck (net_esp.cpp)
// =====================================================================================================
#define NET_MAX_REDES   20   // redes autorizadas (también el máximo de la base de datos)
#define NET_MAX_VISTAS  24   // redes que se enseñan al buscar

enum NetOp : uint8_t {
    NETOP_NADA = 0,
    NETOP_BUSCAR,     // enciende, busca redes y apaga
    NETOP_CONECTAR,   // busca, se conecta a la autorizada con más señal y hace NTP y/o el tiempo
};

// Lo que se pide. Lleva las contraseñas de las redes: net_lanzar lo copia a la PSRAM y la tarea lo
// borra al terminar; quien llama borra su copia (cripto_borrar).
struct PeticionNet {
    NetOp op;
    uint8_t n_redes;
    char ssid[NET_MAX_REDES][NET_SSID_MAX + 1];
    char clave[NET_MAX_REDES][NET_CLAVE_MAX + 1];
    bool con_ntp, con_tiempo;
    double lat, lon;   // ya redondeadas (con_tiempo)
};

struct ResultadoNet {
    NetOp op;
    bool cancelada;
    bool encendido;                  // el Wi-Fi llegó a encenderse
    uint8_t n_vistas;
    RedVista vistas[NET_MAX_VISTAS]; // de más a menos señal
    int red;                         // la red usada (índice de la petición), -1 si ninguna
    bool conectada;
    int8_t rssi;
    char msg[96];                    // qué falló (en español, para enseñarlo)
    // NTP
    bool ntp_ok;
    ResultadoNtp ntp_res;
    uint8_t ntp_servidor;
    int64_t ntp_unix_ms;             // la hora…
    uint32_t ntp_millis;             // …en este millis()
    // Tiempo
    bool tiempo_ok;
    float temp;
    int codigo;
    int http;                        // código HTTP (0 si no llegó)
    int tls_err;                     // error de mbedTLS al conectar por HTTPS (0 = ninguno)
    // Memoria y duración
    uint32_t ms_encendido;
    uint32_t interna_antes, interna_min, interna_despues;   // RAM interna libre
};

bool net_lanzar(const PeticionNet &p);   // false si ya hay algo en marcha o no hay memoria
bool net_ocupado();
// Transferir (Fase 7) usa la radio para su propio punto de acceso: la reserva entera mientras está encendido.
// Mientras tanto net_lanzar() no lanza nada (y net_ocupado() es true); si ya hay algo en marcha, false.
bool net_reservar();
void net_soltar();
// Una sola vez, al terminar: copia el resultado y lo da por recogido.
// Lo recoge solo quien la lanzó: 'numero' es el que devolvió net_numero() justo después de lanzarla
// (así las pruebas de Diagnóstico y la Configuración no se quitan el resultado la una a la otra).
bool net_resultado(uint32_t numero, ResultadoNet *r);
uint32_t net_numero();                   // el número de la última operación lanzada
void net_cancelar();                     // al bloquear: termina lo antes posible y apaga
bool net_wifi_encendido();               // la radio está encendida ahora mismo

// Certificados raíz con los que se valida el HTTPS de Open-Meteo (ISRG Root X1 y X2, de Let's
// Encrypt; net_certificados.cpp). Y, solo para la prueba sin red de Diagnóstico, la cadena que
// enseñó api.open-meteo.com el 2026-12-05.
extern const char NET_RAICES_PEM[];
extern const char NET_CADENA_PRUEBA_PEM[];
