// net_esp.cpp — El Wi-Fi del T-Deck (ver net.h).
//
// Cada operación (buscar redes, o conectarse y pedir la hora y/o el tiempo) va en una tarea propia
// que se crea al lanzarla y desaparece al terminar (su pila, de la RAM interna, se suelta).
// Pasos, siempre en este orden:
//  1. Antes de encender nada: la "galleta" del NTP, del TRNG (con la radio apagada).
//  2. cripto_aviso_wifi(true): desde aquí el TRNG no se usa (crypto_esp.cpp lo impide sin carreras).
//  3. WiFi.persistent(false) y modo estación: nada del Wi-Fi se guarda en la NVS.
//  4. Buscar redes; si toca, conectarse SOLO a una autorizada (la de más señal).
//  5. NTP por UDP (hora.roa.es y, si no, es.pool.ntp.org) y el tiempo por HTTPS validando el
//     certificado con ISRG Root X1/X2 (nunca setInsecure()).
//  6. Apagar del todo (esp_wifi_stop + esp_wifi_deinit) y cripto_aviso_wifi(false).
//  7. Borrar de la memoria las contraseñas de las redes que se copiaron para la tarea.
// Nada se escribe en Serial.
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <WiFiUdp.h>
#include <esp_heap_caps.h>
#include <string.h>
#include "crypto.h"
#include "errores.h"
#include "memoria.h"
#include "net.h"

static TaskHandle_t s_tarea = nullptr;
static volatile bool s_ocupado = false, s_listo = false, s_cancelar = false, s_radio = false;
static uint32_t s_numero = 0;
static PeticionNet *s_pet = nullptr;     // en la PSRAM (lleva contraseñas): se borra al terminar
static ResultadoNet *s_res = nullptr;    // en la PSRAM

static const uint32_t CONECTAR_MS = 15000, NTP_MS = 2500, HTTP_MS = 12000;
static const size_t RESPUESTA_MAX = 4096;

bool net_ocupado() { return s_ocupado; }
bool net_wifi_encendido() { return s_radio; }
uint32_t net_numero() { return s_numero; }
void net_cancelar()
{
    if (s_ocupado) s_cancelar = true;
}

static void anotar_ram(ResultadoNet &r)
{
    uint32_t libre = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    if (libre < r.interna_min) r.interna_min = libre;
}

static void mensaje(ResultadoNet &r, const char *m)
{
    if (!r.msg[0]) snprintf(r.msg, sizeof(r.msg), "%s", m);
}

// Espera troceada (se puede cancelar).
static bool esperar(uint32_t ms)
{
    uint32_t t0 = millis();
    while (millis() - t0 < ms) {
        if (s_cancelar) return false;
        delay(20);
    }
    return true;
}

static void buscar(ResultadoNet &r)
{
    int n = WiFi.scanNetworks(false, false, false, 300);
    anotar_ram(r);
    if (n < 0) {
        mensaje(r, "No se pudo buscar redes.");
        return;
    }
    // De más a menos señal; si una red tiene varios puntos de acceso, solo el mejor.
    r.n_vistas = 0;
    for (int i = 0; i < n; i++) {
        String s = WiFi.SSID(i);
        if (s.length() == 0 || s.length() > NET_SSID_MAX) continue;   // oculta o rara
        int8_t rssi = (int8_t)WiFi.RSSI(i);
        bool abierta = WiFi.encryptionType(i) == WIFI_AUTH_OPEN;
        int ya = -1;
        for (int k = 0; k < r.n_vistas; k++)
            if (strcmp(r.vistas[k].ssid, s.c_str()) == 0) ya = k;
        if (ya >= 0) {
            if (rssi > r.vistas[ya].rssi) r.vistas[ya].rssi = rssi;
            continue;
        }
        if (r.n_vistas < NET_MAX_VISTAS) {
            RedVista &v = r.vistas[r.n_vistas++];
            snprintf(v.ssid, sizeof(v.ssid), "%s", s.c_str());
            v.rssi = rssi;
            v.abierta = abierta;
        } else {
            // Llena: si esta tiene más señal que la peor, la sustituye.
            int peor = 0;
            for (int k = 1; k < r.n_vistas; k++)
                if (r.vistas[k].rssi < r.vistas[peor].rssi) peor = k;
            if (rssi > r.vistas[peor].rssi) {
                snprintf(r.vistas[peor].ssid, sizeof(r.vistas[peor].ssid), "%s", s.c_str());
                r.vistas[peor].rssi = rssi;
                r.vistas[peor].abierta = abierta;
            }
        }
    }
    WiFi.scanDelete();
    for (int i = 1; i < r.n_vistas; i++)   // (inserción: son pocas)
        for (int k = i; k > 0 && r.vistas[k].rssi > r.vistas[k - 1].rssi; k--) {
            RedVista t = r.vistas[k];
            r.vistas[k] = r.vistas[k - 1];
            r.vistas[k - 1] = t;
        }
}

static bool conectar(ResultadoNet &r, const PeticionNet &p)
{
    const char *aut[NET_MAX_REDES];
    for (uint8_t i = 0; i < p.n_redes && i < NET_MAX_REDES; i++) aut[i] = p.ssid[i];
    int vista = -1;
    r.red = net_elegir_red(r.vistas, r.n_vistas, aut, p.n_redes, &vista);
    if (r.red < 0) {
        mensaje(r, p.n_redes ? "Ninguna red guardada está cerca." : "No hay redes guardadas (Configuración → Wi-Fi).");
        return false;
    }
    r.rssi = r.vistas[vista].rssi;
    WiFi.setAutoReconnect(false);
    WiFi.begin(p.ssid[r.red], p.clave[r.red][0] ? p.clave[r.red] : nullptr);
    uint32_t t0 = millis();
    wl_status_t e = WiFi.status();
    while (e != WL_CONNECTED && millis() - t0 < CONECTAR_MS) {
        if (!esperar(100)) return false;
        e = WiFi.status();
        if (e == WL_CONNECT_FAILED) break;
    }
    anotar_ram(r);
    if (e != WL_CONNECTED) {
        mensaje(r, e == WL_CONNECT_FAILED ? "La red no acepta la conexión (¿contraseña equivocada?)."
                                          : "La red no responde (¿contraseña equivocada o señal débil?).");
        return false;
    }
    r.conectada = true;
    return true;
}

static void hora_ntp(ResultadoNet &r, const uint8_t galleta[8])
{
    r.ntp_res = NTP_SIN_RESPUESTA;
    for (uint8_t s = 0; s < NTP_SERVIDORES && !s_cancelar; s++) {
        r.ntp_servidor = s;
        IPAddress ip;
        if (!WiFi.hostByName(NTP_SERVIDOR[s], ip)) {
            r.ntp_res = NTP_SIN_DNS;
            continue;
        }
        WiFiUDP u;
        uint16_t puerto = (uint16_t)(40000 + ((galleta[0] << 8 | galleta[1]) % 20000));
        if (!u.begin(puerto)) continue;
        uint8_t pkt[NTP_TAM];
        ntp_peticion(pkt, galleta);
        uint32_t t1 = millis();
        bool enviado = u.beginPacket(ip, 123) && u.write(pkt, NTP_TAM) == NTP_TAM && u.endPacket();
        r.ntp_res = NTP_SIN_RESPUESTA;
        while (enviado && millis() - t1 < NTP_MS && !s_cancelar) {
            int len = u.parsePacket();
            if (len > 0) {
                uint8_t resp[NTP_TAM];
                int k = u.read(resp, sizeof(resp));
                uint32_t t4 = millis();
                int64_t ms = 0;
                r.ntp_res = ntp_respuesta(resp, k > 0 ? (size_t)k : 0, galleta, &ms);
                if (r.ntp_res == NTP_BIEN) {
                    r.ntp_unix_ms = ms + (int64_t)((t4 - t1) / 2);   // medio viaje de vuelta
                    r.ntp_millis = t4;
                    r.ntp_ok = true;
                }
                if (r.ntp_res != NTP_GALLETA) break;   // una respuesta ajena: se sigue esperando la buena
            }
            delay(20);
        }
        u.stop();
        if (r.ntp_ok) return;
    }
}

static void tiempo(ResultadoNet &r, const PeticionNet &p)
{
    char ruta[160];
    if (!net_ruta_tiempo(p.lat, p.lon, ruta, sizeof(ruta))) {
        mensaje(r, "Coordenadas imposibles para el tiempo.");
        return;
    }
    char *buf = (char *)mem_datos(RESPUESTA_MAX + 1);   // PSRAM (regla de memoria)
    if (!buf) {
        err_apuntar(ERR_MEMORIA, "tiempo: respuesta (PSRAM)", (int32_t)(RESPUESTA_MAX + 1), MALLOC_CAP_SPIRAM);
        mensaje(r, "Sin memoria para la respuesta del tiempo.");
        return;
    }
    size_t u = 0;
    {
        WiFiClientSecure c;
        c.setCACert(NET_RAICES_PEM);   // valida la cadena y el nombre (nunca setInsecure)
        c.setHandshakeTimeout(12);
        c.setTimeout(10);
        bool ok = c.connect(NET_HOST_TIEMPO, 443) == 1;
        anotar_ram(r);
        if (!ok) {
            char e[8];
            r.tls_err = c.lastError(e, sizeof(e));
            if (!r.tls_err) r.tls_err = -1;
            err_apuntar(ERR_MBEDTLS, "tiempo: conectar por HTTPS con Open-Meteo", r.tls_err);
            mensaje(r, "No se pudo abrir la conexión segura con Open-Meteo.");
        } else {
            c.printf("GET %s HTTP/1.0\r\nHost: %s\r\nUser-Agent: Boveda-TDeck\r\nAccept: application/json\r\n"
                     "Connection: close\r\n\r\n",
                     ruta, NET_HOST_TIEMPO);
            uint32_t t0 = millis();
            while (millis() - t0 < HTTP_MS && !s_cancelar && u < RESPUESTA_MAX) {
                int a = c.available();
                if (a > 0) {
                    int k = c.read((uint8_t *)buf + u, (size_t)a < RESPUESTA_MAX - u ? (size_t)a : RESPUESTA_MAX - u);
                    if (k > 0) u += (size_t)k;
                } else if (!c.connected()) {
                    break;
                } else {
                    delay(20);
                }
            }
            anotar_ram(r);
        }
        c.stop();
    }
    buf[u] = 0;
    int estado = 0;
    size_t ini = 0;
    if (net_http(buf, u, &estado, &ini)) {
        r.http = estado;
        if (estado == 200 && net_leer_tiempo(buf + ini, u - ini, &r.temp, &r.codigo)) r.tiempo_ok = true;
        else if (estado == 200) mensaje(r, "Open-Meteo respondió algo que no se entiende.");
        else mensaje(r, "Open-Meteo no dio el tiempo (error del servidor).");
    } else if (!r.tls_err) {
        mensaje(r, "La respuesta del tiempo llegó cortada.");
    }
    memset(buf, 0, u);
    free(buf);
}

static void tarea_net(void *)
{
    PeticionNet &p = *s_pet;
    ResultadoNet &r = *s_res;
    memset(&r, 0, sizeof(r));
    r.op = p.op;
    r.red = -1;
    r.interna_antes = r.interna_min = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);

    // 1. La galleta del NTP, del TRNG, ANTES de encender la radio.
    uint8_t galleta[8] = {0};
    bool con_ntp = p.op == NETOP_CONECTAR && p.con_ntp && trng_llenar(galleta, sizeof(galleta));
    if (p.op == NETOP_CONECTAR && p.con_ntp && !con_ntp) r.ntp_res = NTP_SIN_RESPUESTA;

    // 2-3. Encender (el TRNG queda bloqueado mientras tanto).
    cripto_aviso_wifi(true);
    s_radio = true;
    uint32_t t_on = millis();
    WiFi.persistent(false);   // nada a la NVS
    if (WiFi.mode(WIFI_STA)) {
        r.encendido = true;
        anotar_ram(r);
        // 4. Buscar y, si toca, conectarse.
        if (!s_cancelar) buscar(r);
        if (p.op == NETOP_CONECTAR && !s_cancelar && conectar(r, p)) {
            // 5. Hora y tiempo.
            if (con_ntp && !s_cancelar) hora_ntp(r, galleta);
            if (p.con_tiempo && !s_cancelar) tiempo(r, p);
        }
        if (r.conectada) WiFi.disconnect(false, false);   // (sin borrar nada: no toca la NVS)
    } else {
        mensaje(r, "No se pudo encender el Wi-Fi.");
    }
    // 6. Apagar del todo: esp_wifi_stop y esp_wifi_deinit (WiFiGeneric.cpp). Después, el TRNG vuelve.
    WiFi.mode(WIFI_OFF);
    r.ms_encendido = millis() - t_on;
    s_radio = false;
    cripto_aviso_wifi(false);
    cripto_borrar(galleta, sizeof(galleta));

    // 7. Las contraseñas de las redes, fuera de la memoria.
    cripto_borrar(s_pet, sizeof(*s_pet));
    r.cancelada = s_cancelar;
    if (r.cancelada) mensaje(r, "Cancelado.");
    r.interna_despues = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    __sync_synchronize();
    s_listo = true;
    s_ocupado = false;
    s_tarea = nullptr;
    vTaskDelete(nullptr);
}

static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;
static bool s_reservado = false;

bool net_reservar()
{
    taskENTER_CRITICAL(&s_mux);
    bool libre = !s_ocupado;
    if (libre) {
        s_ocupado = true;
        s_reservado = true;
    }
    taskEXIT_CRITICAL(&s_mux);
    return libre;
}

void net_soltar()
{
    taskENTER_CRITICAL(&s_mux);
    if (s_reservado) {
        s_reservado = false;
        s_ocupado = false;
    }
    taskEXIT_CRITICAL(&s_mux);
}

bool net_lanzar(const PeticionNet &p)
{
    // La pantalla (Configuración) y la tarea de fondo (Diagnóstico) pueden lanzarlo: solo una a la vez.
    if (p.op == NETOP_NADA) return false;
    taskENTER_CRITICAL(&s_mux);
    bool libre = !s_ocupado;
    if (libre) s_ocupado = true;
    taskEXIT_CRITICAL(&s_mux);
    if (!libre) return false;
    if (!s_pet) s_pet = (PeticionNet *)mem_datos(sizeof(PeticionNet));
    if (!s_res) s_res = (ResultadoNet *)mem_datos(sizeof(ResultadoNet));
    if (!s_pet || !s_res) {
        s_ocupado = false;
        err_apuntar(ERR_MEMORIA, "Wi-Fi: peticion y resultado (PSRAM)", (int32_t)(sizeof(PeticionNet) + sizeof(ResultadoNet)), MALLOC_CAP_SPIRAM);
        return false;
    }
    memcpy(s_pet, &p, sizeof(p));
    s_listo = false;
    s_cancelar = false;
    s_numero++;
    // 12 KB de pila (el HTTPS la necesita); en la RAM interna, solo mientras dura.
    if (xTaskCreatePinnedToCore(tarea_net, "wifi", 12288, nullptr, 1, &s_tarea, 1) != pdPASS) {
        cripto_borrar(s_pet, sizeof(*s_pet));
        s_ocupado = false;
        err_apuntar(ERR_MEMORIA, "Wi-Fi: pila de su tarea (RAM interna)", 12288, MALLOC_CAP_INTERNAL);
        return false;
    }
    return true;
}

bool net_resultado(uint32_t numero, ResultadoNet *r)
{
    if (s_ocupado || !s_listo || !s_res || numero != s_numero) return false;
    s_listo = false;
    if (r) memcpy(r, s_res, sizeof(*r));
    return true;
}
