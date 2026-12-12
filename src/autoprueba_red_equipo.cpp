// autoprueba_red_equipo.cpp — Pruebas del Wi-Fi, la hora y el tiempo EN el T-Deck (Fase 6).
// Los cálculos (iconos, NTP, zonas horarias, elegir red…) están en autoprueba_net.cpp y se prueban
// también en la Raspberry Pi. Aquí, lo que solo se puede ver en el aparato:
//   - El Wi-Fi está apagado si no se usa.
//   - Con el Wi-Fi encendido, la pantalla no usa el generador aleatorio y la tarea de
//     fondo espera a que se apague.
//   - HTTPS sin red: la cadena de certificados que enseñó api.open-meteo.com se valida con nuestras
//     raíces, y falla con otro nombre, sin los intermedios o con la firma cambiada.
//   - Los ajustes (seguridad, zona horaria y origen de la hora) se guardan en la NVS y se recuperan
//     (y se dejan como estaban).
//   - Buscar redes dos veces: se enciende, se apaga, la RAM interna vuelve y la NVS no cambia (nada
//     del Wi-Fi se guarda en ella).
//   - Si hay una red guardada cerca: la hora por Internet (NTP) y el tiempo por HTTPS de verdad, con
//     coordenadas FALSAS (Madrid, 40,4 / -3,7). El resultado NO se aplica al reloj ni al tiempo.
// Nunca se escribe el nombre ni la contraseña de ninguna red (ni en la pantalla ni en el registro).
#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <esp_heap_caps.h>
#include <mbedtls/x509_crt.h>
#include <nvs.h>
#include <stdio.h>
#include <string.h>
#include <sys/time.h>
#include "ajustes.h"
#include "auth.h"
#include "autoprueba.h"
#include "basedatos.h"
#include "crypto.h"
#include "gps.h"
#include "memoria.h"
#include "net.h"
#include "ui_interno.h"

static PeticionNet *s_peticion = nullptr;   // la de la prueba con Internet (PSRAM; lleva contraseñas)

void red_prueba_limpiar()
{
    PeticionNet *p = __atomic_exchange_n(&s_peticion, (PeticionNet *)nullptr, __ATOMIC_SEQ_CST);
    if (p) mem_liberar(p);   // (se borra al soltarla)
    if (net_ocupado()) net_cancelar();
}

// --- Piezas ------------------------------------------------------------------------------------------
static bool esperar_libre(uint32_t ms)
{
    uint32_t t0 = millis();
    while (net_ocupado() && millis() - t0 < ms) vTaskDelay(pdMS_TO_TICKS(50));
    return !net_ocupado();
}

static bool esperar_resultado(uint32_t num, ResultadoNet *r, uint32_t ms)
{
    uint32_t t0 = millis();
    while (millis() - t0 < ms) {
        if (net_resultado(num, r)) return true;
        vTaskDelay(pdMS_TO_TICKS(50));
    }
    net_cancelar();
    t0 = millis();
    while (millis() - t0 < 15000) {
        if (net_resultado(num, r)) return true;
        vTaskDelay(pdMS_TO_TICKS(50));
    }
    return false;
}

static bool todo_ceros(const uint8_t *b, size_t n)
{
    uint8_t o = 0;
    for (size_t i = 0; i < n; i++) o |= b[i];
    return o == 0;
}

static bool radio_apagada() { return WiFi.getMode() == WIFI_OFF && !net_wifi_encendido() && !cripto_wifi_encendido(); }

static uint32_t kb(uint32_t b) { return (b + 512) / 1024; }

static void segundos(uint32_t ms, char *b, size_t n)
{
    snprintf(b, n, "%lu,%lu s", (unsigned long)(ms / 1000), (unsigned long)(ms % 1000 / 100));
}

static bool nvs_entradas(size_t *usadas)
{
    nvs_stats_t st;
    if (nvs_get_stats(nullptr, &st) != ESP_OK) return false;
    *usadas = st.used_entries;
    return true;
}

// --- 1. Apagado -------------------------------------------------------------------------------------
static bool r_apagado(char *d, size_t n)
{
    // (En la tarea de fondo: si el Wi-Fi estaba trabajando, p. ej. actualizando el tiempo, se espera.)
    if (!esperar_libre(60000)) {
        snprintf(d, n, "el Wi-Fi lleva más de 1 min trabajando");
        return false;
    }
    if (!radio_apagada()) {
        snprintf(d, n, "sin usarlo sigue encendido (modo %d, radio %d, aviso %d)", (int)WiFi.getMode(),
                 (int)net_wifi_encendido(), (int)cripto_wifi_encendido());
        return false;
    }
    snprintf(d, n, "radio apagada");
    return true;
}

// --- 2. El generador aleatorio en la pantalla, con el Wi-Fi encendido ----------------------------------
static bool r_trng_pantalla(char *d, size_t n)
{
    if (net_ocupado()) {
        snprintf(d, n, "el Wi-Fi está trabajando: repite la prueba en unos segundos");
        return false;
    }
    uint8_t b[32];
    memset(b, 0x5A, sizeof(b));
    cripto_aviso_wifi(true);   // (solo el aviso: la radio sigue apagada)
    bool con_wifi = trng_llenar(b, sizeof(b));
    bool ceros = todo_ceros(b, sizeof(b));
    cripto_aviso_wifi(false);
    bool sin_wifi = trng_llenar(b, sizeof(b)) && !todo_ceros(b, sizeof(b));
    cripto_borrar(b, sizeof(b));
    if (con_wifi || !ceros) {
        snprintf(d, n, "con el Wi-Fi encendido, la pantalla obtuvo números aleatorios (no debe)");
        return false;
    }
    if (!sin_wifi) {
        snprintf(d, n, "con el Wi-Fi apagado, el generador no vuelve a funcionar");
        return false;
    }
    snprintf(d, n, "se niega con el Wi-Fi y vuelve al apagarlo (el aviso de error es a propósito)");
    return true;
}

// --- 3. HTTPS sin red: la cadena de Open-Meteo ---------------------------------------------------------
static int verificar(mbedtls_x509_crt *cadena, mbedtls_x509_crt *ca, const char *nombre, uint32_t *flags)
{
    *flags = 0;
    return mbedtls_x509_crt_verify(cadena, ca, nullptr, nombre, flags, nullptr, nullptr);
}

static bool r_tls(char *d, size_t n)
{
    mbedtls_x509_crt ca, cad, sola, mala;
    mbedtls_x509_crt_init(&ca);
    mbedtls_x509_crt_init(&cad);
    mbedtls_x509_crt_init(&sola);
    mbedtls_x509_crt_init(&mala);
    bool ok = false;
    uint8_t *copia = nullptr;
    uint32_t f = 0;
    int e = mbedtls_x509_crt_parse(&ca, (const unsigned char *)NET_RAICES_PEM, strlen(NET_RAICES_PEM) + 1);
    if (e != 0) {
        snprintf(d, n, "no se leen los certificados raíz (mbedTLS -0x%04X)", (unsigned)-e);
        goto fin;
    }
    e = mbedtls_x509_crt_parse(&cad, (const unsigned char *)NET_CADENA_PRUEBA_PEM, strlen(NET_CADENA_PRUEBA_PEM) + 1);
    if (e != 0 || !cad.next) {
        snprintf(d, n, "no se lee la cadena de prueba (mbedTLS -0x%04X)", (unsigned)-e);
        goto fin;
    }
    // a) La cadena buena con su nombre: válida.
    e = verificar(&cad, &ca, NET_HOST_TIEMPO, &f);
    if (e != 0 || f != 0) {
        snprintf(d, n, "la cadena buena no se valida (mbedTLS -0x%04X, motivos 0x%lX)", (unsigned)-e, (unsigned long)f);
        goto fin;
    }
    // b) Con otro nombre: falla por el nombre.
    e = verificar(&cad, &ca, "api.open-meteo.org", &f);
    if (e == 0 || !(f & MBEDTLS_X509_BADCERT_CN_MISMATCH)) {
        snprintf(d, n, "con otro nombre no falla como debe (mbedTLS -0x%04X, motivos 0x%lX)", (unsigned)-e, (unsigned long)f);
        goto fin;
    }
    // c) Solo el certificado del servidor, sin los intermedios: no se puede confiar en él.
    e = mbedtls_x509_crt_parse_der(&sola, cad.raw.p, cad.raw.len);
    if (e == 0) e = verificar(&sola, &ca, NET_HOST_TIEMPO, &f);
    if (e == 0 || !(f & MBEDTLS_X509_BADCERT_NOT_TRUSTED)) {
        snprintf(d, n, "sin los intermedios no falla como debe (mbedTLS -0x%04X, motivos 0x%lX)", (unsigned)-e, (unsigned long)f);
        goto fin;
    }
    // d) La firma del certificado del servidor, con un bit cambiado: falla.
    copia = (uint8_t *)mem_datos(cad.raw.len);
    if (!copia) {
        snprintf(d, n, "sin memoria (%u B, PSRAM)", (unsigned)cad.raw.len);
        goto fin;
    }
    memcpy(copia, cad.raw.p, cad.raw.len);
    copia[cad.raw.len - 1] ^= 0x01;   // el último byte es de la firma
    e = mbedtls_x509_crt_parse_der(&mala, copia, cad.raw.len);
    for (mbedtls_x509_crt *x = cad.next; x && e == 0; x = x->next) e = mbedtls_x509_crt_parse_der(&mala, x->raw.p, x->raw.len);
    if (e == 0) e = verificar(&mala, &ca, NET_HOST_TIEMPO, &f);
    if (e == 0 || !(f & MBEDTLS_X509_BADCERT_NOT_TRUSTED)) {
        snprintf(d, n, "con la firma cambiada no falla como debe (mbedTLS -0x%04X, motivos 0x%lX)", (unsigned)-e, (unsigned long)f);
        goto fin;
    }
    snprintf(d, n, "4 de 4: buena, otro nombre, sin intermedios y firma cambiada");
    ok = true;
fin:
    if (copia) free(copia);
    mbedtls_x509_crt_free(&ca);
    mbedtls_x509_crt_free(&cad);
    mbedtls_x509_crt_free(&sola);
    mbedtls_x509_crt_free(&mala);
    return ok;
}

// --- 4. Ajustes en la NVS ------------------------------------------------------------------------------
static bool leer_nvs(char *tz, size_t ntz, uint8_t *hora)
{
    Preferences p;
    if (!p.begin("boveda", true)) return false;
    String t = p.getString("tz", "");
    *hora = p.getUChar("hora", 255);
    p.end();
    snprintf(tz, ntz, "%s", t.c_str());
    return true;
}

static bool misma_config(const AuthConfig &a, const AuthConfig &b)
{
    return a.limite_fallos == b.limite_fallos && a.intentos_pregunta == b.intentos_pregunta &&
           a.retraso_max_s == b.retraso_max_s && a.bloqueo_s == b.bloqueo_s;
}

static bool r_nvs(char *d, size_t n)
{
    const char *fallo = nullptr;
    // Seguridad (5.2, 5.4 y 5.7)
    AuthConfig c0 = auth_config(), c1 = c0, leida, mala;
    c1.limite_fallos = c0.limite_fallos == 15 ? 20 : 15;
    c1.bloqueo_s = c0.bloqueo_s == 600 ? 900 : 600;
    if (!auth_set_config(c1)) fallo = "no se guarda la configuración de seguridad";
    else if (!auth_nvs_leer_config(&leida) || !misma_config(leida, c1)) fallo = "la configuración de seguridad no se lee igual de la NVS";
    else if (!misma_config(auth_config(), c1)) fallo = "la configuración de seguridad no se aplica";
    if (!fallo) {
        mala = c1;
        mala.limite_fallos = 0;
        if (auth_set_config(mala) || !misma_config(auth_config(), c1)) fallo = "acepta un límite de 0 fallos";
    }
    bool vuelve = auth_set_config(c0) && auth_nvs_leer_config(&leida) && misma_config(leida, c0);
    if (!fallo && !vuelve) fallo = "no se deja como estaba la configuración de seguridad";

    // Zona horaria y origen de la hora
    char tz0[64], tz[64];
    snprintf(tz0, sizeof(tz0), "%s", ajustes_zona_horaria());
    uint8_t o0 = ajustes_origen_hora(), o;
    int z = zona_indice(tz0);
    const char *otra = ZONAS[z == 1 ? 2 : 1].posix;
    uint8_t o1 = (uint8_t)((o0 + 1) % HORA_N);
    if (!fallo) {
        if (!ajustes_set_zona_horaria(otra) || !ajustes_set_origen_hora(o1)) fallo = "no se guardan la zona o el origen de la hora";
        else if (!leer_nvs(tz, sizeof(tz), &o) || strcmp(tz, otra) != 0 || o != o1) fallo = "la zona o el origen no se leen igual de la NVS";
        else if (ajustes_set_origen_hora(HORA_N)) fallo = "acepta un origen de la hora que no existe";
    }
    vuelve = ajustes_set_zona_horaria(tz0) && ajustes_set_origen_hora(o0) && leer_nvs(tz, sizeof(tz), &o) &&
             strcmp(tz, tz0) == 0 && o == o0;
    if (!fallo && !vuelve) fallo = "no se dejan como estaban la zona o el origen de la hora";
    if (fallo) {
        snprintf(d, n, "%s", fallo);
        return false;
    }
    snprintf(d, n, "seguridad, zona y origen: guardar, leer, rechazar lo imposible y dejarlo como estaba");
    return true;
}

// --- 5. Buscar redes dos veces ---------------------------------------------------------------------------
static bool r_buscar(char *d, size_t n)
{
    ResultadoNet *r = (ResultadoNet *)mem_datos(sizeof(ResultadoNet));
    PeticionNet *p = (PeticionNet *)mem_reservar(sizeof(PeticionNet));
    bool ok = false;
    size_t nvs0 = 0, nvs1 = 0;
    uint32_t ram[2] = {0, 0}, espera_max = 0, min_wifi = UINT32_MAX, ms_on = 0;
    bool visto = false;
    uint8_t vistas = 0;
    if (!r || !p) {
        snprintf(d, n, "sin memoria (PSRAM)");
        goto fin;
    }
    memset(p, 0, sizeof(*p));
    p->op = NETOP_BUSCAR;
    if (!nvs_entradas(&nvs0)) {
        snprintf(d, n, "no se lee el estado de la NVS");
        goto fin;
    }
    for (int k = 0; k < 2; k++) {
        if (!esperar_libre(60000)) {
            snprintf(d, n, "el Wi-Fi lleva más de 1 min trabajando");
            goto fin;
        }
        if (!net_lanzar(*p)) {
            snprintf(d, n, "no se pudo empezar (memoria o tarea)");
            goto fin;
        }
        uint32_t num = net_numero();
        // Cuando el Wi-Fi avisa de que se enciende, el generador aleatorio (aquí, en la tarea de
        // fondo) tiene que esperar a que se apague.
        uint32_t t0 = millis();
        while (!cripto_wifi_encendido() && net_ocupado() && millis() - t0 < 5000) vTaskDelay(pdMS_TO_TICKS(5));
        if (cripto_wifi_encendido()) {
            visto = true;
            uint8_t b[16];
            uint32_t t1 = millis();
            bool hecho = trng_llenar(b, sizeof(b));
            uint32_t dt = millis() - t1;
            bool ya_apagado = !cripto_wifi_encendido();
            cripto_borrar(b, sizeof(b));
            if (!hecho || !ya_apagado) {
                snprintf(d, n, "el generador aleatorio no esperó a que se apagara el Wi-Fi");
                esperar_resultado(num, r, 60000);
                goto fin;
            }
            if (dt > espera_max) espera_max = dt;
        }
        if (!esperar_resultado(num, r, 60000)) {
            snprintf(d, n, "no termina (más de 1 min)");
            goto fin;
        }
        if (!r->encendido) {
            snprintf(d, n, "%s", r->msg[0] ? r->msg : "no se encendió");
            goto fin;
        }
        vistas = r->n_vistas;
        ms_on = r->ms_encendido;
        if (r->interna_min < min_wifi) min_wifi = r->interna_min;
        if (!radio_apagada()) {
            snprintf(d, n, "al terminar sigue encendido");
            goto fin;
        }
        vTaskDelay(pdMS_TO_TICKS(300));   // (que se suelte lo que el Wi-Fi suelta al final)
        ram[k] = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    }
    if (!visto) {
        snprintf(d, n, "el Wi-Fi no avisó al generador aleatorio de que se encendía");
        goto fin;
    }
    if (!nvs_entradas(&nvs1) || nvs1 != nvs0) {
        snprintf(d, n, "la NVS cambió (%u entradas usadas antes, %u después)", (unsigned)nvs0, (unsigned)nvs1);
        goto fin;
    }
    {
        int32_t dif = (int32_t)ram[1] - (int32_t)ram[0];
        if (dif < -2048) {
            snprintf(d, n, "la RAM interna no vuelve: %ld B menos tras la 2.ª vez", (long)-dif);
            goto fin;
        }
        char s1[16], s2[16];
        segundos(ms_on, s1, sizeof(s1));
        segundos(espera_max, s2, sizeof(s2));
        snprintf(d, n, "%u redes cerca; encendido %s; el generador esperó %s; RAM interna %lu KB (mín. %lu KB con el Wi-Fi); NVS igual",
                 vistas, s1, s2, (unsigned long)kb(ram[1]), (unsigned long)kb(min_wifi));
    }
    ok = true;
fin:
    if (p) mem_liberar(p);
    if (r) free(r);
    return ok;
}

// --- 6. Preparar la prueba con Internet -------------------------------------------------------------
static bool r_preparar_internet(char *d, size_t n)
{
    red_prueba_limpiar();
    BaseDatos *bd = ui_bd_datos();
    if (!bd || ui_bd_en_prueba()) {
        snprintf(d, n, "la bóveda no está lista: la parte con Internet se salta");
        return true;
    }
    if (bd->redes.empty()) {
        snprintf(d, n, "no tienes redes Wi-Fi guardadas: la parte con Internet se salta");
        return true;
    }
    PeticionNet *p = (PeticionNet *)mem_reservar(sizeof(PeticionNet));
    if (!p) {
        snprintf(d, n, "sin memoria (%u B, PSRAM)", (unsigned)sizeof(PeticionNet));
        return false;
    }
    memset(p, 0, sizeof(*p));
    p->op = NETOP_CONECTAR;
    for (const RedWifi &x : bd->redes) {
        if (p->n_redes >= NET_MAX_REDES) break;
        snprintf(p->ssid[p->n_redes], sizeof(p->ssid[0]), "%s", x.ssid.c());
        snprintf(p->clave[p->n_redes], sizeof(p->clave[0]), "%s", x.clave.c());
        p->n_redes++;
    }
    p->con_ntp = true;
    p->con_tiempo = true;
    p->lat = 40.4;   // FALSAS: Madrid, ya redondeadas a 1 decimal
    p->lon = -3.7;
    bool hay = p->n_redes > 0;
    __atomic_store_n(&s_peticion, p, __ATOMIC_SEQ_CST);
    // (v0.7.11) Sin cuántas redes tienes guardadas: el registro se puede adjuntar a una incidencia pública.
    snprintf(d, n, "%s", hay ? "con tus redes guardadas (no se enseñan)" : "no tienes redes guardadas");
    return true;
}

// --- 7. Con Internet: NTP y tiempo de verdad ---------------------------------------------------------
static bool r_internet(char *d, size_t n)
{
    PeticionNet *p = __atomic_exchange_n(&s_peticion, (PeticionNet *)nullptr, __ATOMIC_SEQ_CST);
    if (!p) {
        snprintf(d, n, "sin redes guardadas: no se prueba con Internet (añade la de casa en Configuración → Wi-Fi)");
        return true;
    }
    ResultadoNet *r = (ResultadoNet *)mem_datos(sizeof(ResultadoNet));
    bool ok = false;
    size_t nvs0 = 0, nvs1 = 0;
    bool lanzada = false;
    uint32_t num = 0;
    if (r && esperar_libre(60000) && nvs_entradas(&nvs0)) {
        lanzada = net_lanzar(*p);
        num = net_numero();
    }
    mem_liberar(p);   // las contraseñas, fuera (net_lanzar tiene su copia, que borra al terminar)
    if (!r) {
        snprintf(d, n, "sin memoria (PSRAM)");
        return false;
    }
    if (!lanzada) {
        snprintf(d, n, "no se pudo empezar (Wi-Fi ocupado, NVS o memoria)");
        goto fin;
    }
    if (!esperar_resultado(num, r, 90000)) {
        snprintf(d, n, "no termina (más de 90 s)");
        goto fin;
    }
    if (!radio_apagada()) {
        snprintf(d, n, "al terminar sigue encendido");
        goto fin;
    }
    if (!nvs_entradas(&nvs1) || nvs1 != nvs0) {
        snprintf(d, n, "la NVS cambió al conectarse (%u entradas usadas antes, %u después)", (unsigned)nvs0, (unsigned)nvs1);
        goto fin;
    }
    if (!r->conectada) {
        if (r->red < 0 && r->encendido) {
            // (v0.7.11) Sin cuántas redes tienes guardadas: el registro se puede adjuntar a una incidencia pública.
            snprintf(d, n, "ninguna de tus redes guardadas está cerca: se salta (repítela en casa)");
            ok = true;
        } else {
            snprintf(d, n, "no se pudo conectar a una red guardada: %s", r->msg[0] ? r->msg : "?");
        }
        goto fin;
    }
    if (!r->ntp_ok) {
        snprintf(d, n, "conectado, pero sin hora por Internet: %s", ntp_texto(r->ntp_res));
        goto fin;
    }
    if (!r->tiempo_ok || r->http != 200 || r->temp < -60 || r->temp > 60 || r->codigo < 0 || r->codigo > 99) {
        snprintf(d, n, "conectado, pero sin tiempo: %s (HTTP %d, mbedTLS -0x%04X)", r->msg[0] ? r->msg : "respuesta rara", r->http,
                 (unsigned)(r->tls_err < 0 ? -r->tls_err : r->tls_err));
        goto fin;
    }
    {
        char t[48] = "reloj sin hora fiable: no se compara";
        if (hora_fiable()) {
            struct timeval tv;
            gettimeofday(&tv, nullptr);
            int64_t reloj = (int64_t)tv.tv_sec * 1000 + tv.tv_usec / 1000;
            int64_t ntp = r->ntp_unix_ms + (int64_t)(millis() - r->ntp_millis);
            int64_t dif = reloj - ntp;
            if (dif < 0) dif = -dif;
            if (dif > 10000) {
                snprintf(d, n, "el reloj (puesto por %s) y la hora de Internet se llevan %ld s", hora_texto_fuente(hora_fuente()),
                         (long)(dif / 1000));
                goto fin;
            }
            char s[16];
            segundos((uint32_t)dif, s, sizeof(s));
            snprintf(t, sizeof(t), "el reloj difiere %s", s);
        }
        char c[16];
        snprintf(c, sizeof(c), "%.1f", r->temp);
        for (char *q = c; *q; q++)
            if (*q == '.') *q = ',';
        snprintf(d, n, "señal %s; NTP de %s (%s); tiempo %s °C, código %d; RAM interna mín. %lu KB", net_senal(r->rssi),
                 NTP_SERVIDOR[r->ntp_servidor < NTP_SERVIDORES ? r->ntp_servidor : 0], t, c, r->codigo,
                 (unsigned long)kb(r->interna_min));
    }
    ok = true;
fin:
    memset(r, 0, sizeof(*r));
    free(r);
    return ok;
}

// --- 8. Limpieza ---------------------------------------------------------------------------------------
static bool r_limpiar(char *d, size_t n)
{
    bool estaba = net_ocupado();
    red_prueba_limpiar();
    if (estaba) {
        snprintf(d, n, "el Wi-Fi seguía trabajando: se le pidió que pare");
        return true;
    }
    if (!radio_apagada()) {
        snprintf(d, n, "el Wi-Fi sigue encendido");
        return false;
    }
    snprintf(d, n, "nada de la prueba en la memoria y el Wi-Fi apagado");
    return true;
}

const Prueba PRUEBAS_RED_EQUIPO[] = {
    {"El Wi-Fi está apagado si no se usa", PR_LENTA | PR_CRITICA, r_apagado},
    {"Con el Wi-Fi encendido, la pantalla no usa el generador aleatorio", 0, r_trng_pantalla},
    {"HTTPS sin red: el certificado de Open-Meteo se comprueba bien", PR_LENTA, r_tls},
    {"Ajustes de seguridad y de la hora: se guardan en la NVS y se dejan como estaban", 0, r_nvs},
    {"Buscar redes 2 veces: se apaga solo, la RAM vuelve, la NVS no cambia y el generador espera", PR_LENTA, r_buscar},
    {"Preparar la prueba con Internet (tus redes guardadas, sin enseñarlas)", 0, r_preparar_internet},
    {"Con una red guardada cerca: hora por Internet y tiempo de verdad (coordenadas falsas)", PR_LENTA, r_internet},
    {"Limpieza: nada de la prueba en la memoria y el Wi-Fi apagado", PR_SIEMPRE, r_limpiar},
};
const size_t N_PRUEBAS_RED_EQUIPO = sizeof(PRUEBAS_RED_EQUIPO) / sizeof(PRUEBAS_RED_EQUIPO[0]);
