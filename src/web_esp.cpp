// web_esp.cpp — Ver web_esp.h. Nada se escribe en Serial.
// esp_mem.h (las funciones de memoria de mbedTLS de ESP-IDF) no trae extern "C" y la incluye la configuración de
// mbedTLS (esp_config.h) en cuanto se incluye cualquier cabecera de mbedTLS: tiene que ir LA PRIMERA, así.
extern "C" {
#include "esp_mem.h"
}
#include <Arduino.h>
#include <WiFi.h>
#include <esp_event.h>
#include <esp_heap_caps.h>
#include <esp_http_server.h>
#include <esp_netif.h>
#include <esp_tls.h>
#include <esp_wifi.h>
#include <lwip/netif.h>
#include <lwip/pbuf.h>
#include <lwip/udp.h>
#include <string.h>
#include "crypto.h"
#include "errores.h"
#include "memoria.h"
#include "mbedtls/ctr_drbg.h"
#include "mbedtls/ecp.h"
#include "mbedtls/oid.h"
#include "mbedtls/pk.h"
#include "mbedtls/platform.h"
#include "mbedtls/x509_crt.h"
#include "textos.h"
#include "web_esp.h"

// Lo que usa mbedTLS para reservar memoria desde el arranque: las funciones de ESP-IDF (esp_mem.c; son las
// MBEDTLS_PLATFORM_STD_CALLOC/FREE de esp_config.h). Al apagar se vuelven a poner ESAS.
// OJO (fallo de la v0.7.0 y la v0.7.1): en mbedTLS 2.28, mbedtls_calloc y mbedtls_free NO son los punteros, sino
// funciones que llaman al puntero puesto. Guardarlas «para reponerlas» y reponerlas hace que se llamen a sí mismas
// sin fin: la pila se desborda («Double exception») en la siguiente reserva de mbedTLS (el login, por ejemplo).
// mbedTLS 2.28 no deja leer el puntero puesto, y nadie más lo cambia (solo esta tarea, con https).
// (esp_mem.h ya está incluido al principio del archivo, con extern "C".)
#if !defined(MBEDTLS_PLATFORM_MEMORY)
#error "Transferir cuenta con MBEDTLS_PLATFORM_MEMORY (esp_config.h de ESP-IDF)"
#endif

// ============================================================================================================
// Certificado
// ============================================================================================================
// SAN: el nombre DNS "192.168.4.1" (lo que mira mbedTLS 2.28, que no entiende las IP) y la IP 192.168.4.1
// (lo que miran los navegadores).
static const uint8_t SAN[] = {0x30, 0x13, 0x82, 0x0B, '1', '9', '2', '.', '1', '6', '8', '.', '4', '.', '1',
                              0x87, 0x04, 192, 168, 4, 1};
// Uso extendido: servidor TLS (iOS lo exige).
static const uint8_t EKU[] = {0x30, 0x0A, 0x06, 0x08, 0x2B, 0x06, 0x01, 0x05, 0x05, 0x07, 0x03, 0x01};

static int entropia_trng(void *, unsigned char *buf, size_t n)
{
    return trng_llenar(buf, n) ? 0 : MBEDTLS_ERR_CTR_DRBG_ENTROPY_SOURCE_FAILED;
}

bool web_cert_crear(CertWeb *c)
{
    memset(c, 0, sizeof(*c));
    mbedtls_ctr_drbg_context drbg;
    mbedtls_pk_context pk;
    mbedtls_x509write_cert crt;
    mbedtls_mpi serie;
    mbedtls_ctr_drbg_init(&drbg);
    mbedtls_pk_init(&pk);
    mbedtls_x509write_crt_init(&crt);
    mbedtls_mpi_init(&serie);
    uint8_t *buf = (uint8_t *)mem_reservar(CERT_DER_MAX);
    uint8_t s[16];
    static const char PERS[] = "boveda-certificado";
    int r = buf ? 0 : MBEDTLS_ERR_X509_ALLOC_FAILED;
    if (!r) r = mbedtls_ctr_drbg_seed(&drbg, entropia_trng, nullptr, (const unsigned char *)PERS, sizeof(PERS) - 1);
    if (!r) r = mbedtls_pk_setup(&pk, mbedtls_pk_info_from_type(MBEDTLS_PK_ECKEY));
    if (!r) r = mbedtls_ecp_gen_key(MBEDTLS_ECP_DP_SECP256R1, mbedtls_pk_ec(pk), mbedtls_ctr_drbg_random, &drbg);
    if (!r) r = mbedtls_ctr_drbg_random(&drbg, s, sizeof(s));
    if (!r) {
        s[0] = (uint8_t)((s[0] & 0x7F) | 0x40);   // número de serie positivo de 16 bytes
        r = mbedtls_mpi_read_binary(&serie, s, sizeof(s));
    }
    if (!r) {
        mbedtls_x509write_crt_set_version(&crt, MBEDTLS_X509_CRT_VERSION_3);
        mbedtls_x509write_crt_set_md_alg(&crt, MBEDTLS_MD_SHA256);
        mbedtls_x509write_crt_set_subject_key(&crt, &pk);
        mbedtls_x509write_crt_set_issuer_key(&crt, &pk);
        r = mbedtls_x509write_crt_set_subject_name(&crt, NO_T("CN=192.168.4.1,O=Boveda T-Deck"));
    }
    if (!r) r = mbedtls_x509write_crt_set_issuer_name(&crt, NO_T("CN=192.168.4.1,O=Boveda T-Deck"));
    if (!r) r = mbedtls_x509write_crt_set_serial(&crt, &serie);
    // Desde 2019: los requisitos de iOS para certificados de después del 1-7-2019 (825 días como mucho) no
    // le afectan, así que vale muchos años (el T-Deck no siempre tiene la hora). Se cambia en Configuración.
    if (!r) r = mbedtls_x509write_crt_set_validity(&crt, "20190101000000", "20491231235959");
    if (!r) r = mbedtls_x509write_crt_set_basic_constraints(&crt, 0, -1);
    if (!r) r = mbedtls_x509write_crt_set_key_usage(&crt, MBEDTLS_X509_KU_DIGITAL_SIGNATURE);
    if (!r) r = mbedtls_x509write_crt_set_subject_key_identifier(&crt);
    if (!r)
        r = mbedtls_x509write_crt_set_extension(&crt, MBEDTLS_OID_SUBJECT_ALT_NAME, MBEDTLS_OID_SIZE(MBEDTLS_OID_SUBJECT_ALT_NAME),
                                                0, SAN, sizeof(SAN));
    if (!r)
        r = mbedtls_x509write_crt_set_extension(&crt, MBEDTLS_OID_EXTENDED_KEY_USAGE,
                                                MBEDTLS_OID_SIZE(MBEDTLS_OID_EXTENDED_KEY_USAGE), 0, EKU, sizeof(EKU));
    int n = 0;
    if (!r) {   // (se escribe al FINAL de buf)
        n = mbedtls_x509write_crt_der(&crt, buf, CERT_DER_MAX, mbedtls_ctr_drbg_random, &drbg);
        if (n > 0 && (size_t)n <= CERT_DER_MAX) {
            memcpy(c->cert, buf + CERT_DER_MAX - n, (size_t)n);
            c->n_cert = (size_t)n;
        } else {
            r = n < 0 ? n : MBEDTLS_ERR_X509_BUFFER_TOO_SMALL;
        }
    }
    if (!r) {
        n = mbedtls_pk_write_key_der(&pk, buf, CERT_DER_MAX);
        if (n > 0 && (size_t)n <= CERT_CLAVE_MAX) {
            memcpy(c->clave, buf + CERT_DER_MAX - n, (size_t)n);
            c->n_clave = (size_t)n;
        } else {
            r = n < 0 ? n : MBEDTLS_ERR_X509_BUFFER_TOO_SMALL;
        }
    }
    mem_liberar(buf);   // (lleva la clave privada: se borra al soltarla)
    cripto_borrar(s, sizeof(s));
    mbedtls_mpi_free(&serie);
    mbedtls_x509write_crt_free(&crt);
    mbedtls_pk_free(&pk);
    mbedtls_ctr_drbg_free(&drbg);
    if (r) {
        err_apuntar(ERR_MBEDTLS, TX_TRANSFERIR_CREAR_EL_CERTIFICADO, r);
        cripto_borrar(c, sizeof(*c));
        return false;
    }
    return web_cert_comprobar(c);
}

bool web_cert_comprobar(CertWeb *c)
{
    if (!c->n_cert || !c->n_clave || c->n_cert > CERT_DER_MAX || c->n_clave > CERT_CLAVE_MAX) return false;
    mbedtls_x509_crt crt;
    mbedtls_pk_context pk;
    mbedtls_x509_crt_init(&crt);
    mbedtls_pk_init(&pk);
    int r = mbedtls_x509_crt_parse_der(&crt, c->cert, c->n_cert);
    if (!r) r = mbedtls_pk_parse_key(&pk, c->clave, c->n_clave, nullptr, 0);
    bool ok = !r && mbedtls_pk_get_type(&crt.pk) == MBEDTLS_PK_ECKEY &&
              mbedtls_pk_ec(crt.pk)->grp.id == MBEDTLS_ECP_DP_SECP256R1 && mbedtls_pk_check_pair(&crt.pk, &pk) == 0;
    // El SAN: "192.168.4.1" como nombre DNS y como IP.
    bool dns = false, ip = false;
    for (const mbedtls_x509_sequence *s = &crt.subject_alt_names; ok && s; s = s->next) {
        if (s->buf.tag == (MBEDTLS_ASN1_CONTEXT_SPECIFIC | 2) && s->buf.len == 11 && !memcmp(s->buf.p, "192.168.4.1", 11))
            dns = true;
        static const uint8_t IP[4] = {192, 168, 4, 1};
        if (s->buf.tag == (MBEDTLS_ASN1_CONTEXT_SPECIFIC | 7) && s->buf.len == 4 && !memcmp(s->buf.p, IP, 4)) ip = true;
    }
    ok = ok && dns && ip;
    mbedtls_pk_free(&pk);
    mbedtls_x509_crt_free(&crt);
    if (r) err_apuntar(ERR_MBEDTLS, TX_TRANSFERIR_LEER_EL_CERTIFICADO, r);
    return ok && sha256(c->cert, c->n_cert, c->huella);
}

bool web_cert_de_bd(const BaseDatos &bd, CertWeb *c)
{
    memset(c, 0, sizeof(*c));
    if (bd.web_clave.vacio() || bd.web_cert.vacio()) return false;
    bool ok = web_b64_decodificar(bd.web_clave.c(), c->clave, sizeof(c->clave), &c->n_clave) &&
              web_b64_decodificar(bd.web_cert.c(), c->cert, sizeof(c->cert), &c->n_cert) && web_cert_comprobar(c);
    if (!ok) cripto_borrar(c, sizeof(*c));
    return ok;
}

bool web_cert_a_bd(const CertWeb &c, BaseDatos &bd)
{
    size_t nk = web_b64_tam(c.n_clave) + 1, nc = web_b64_tam(c.n_cert) + 1;
    char *k = (char *)mem_reservar(nk), *x = (char *)mem_reservar(nc);
    Texto tk, tc;
    bool ok = k && x && web_b64_codificar(c.clave, c.n_clave, k, nk) && web_b64_codificar(c.cert, c.n_cert, x, nc) &&
              tk.poner(k, BD_MAX_WEB_B64) && tc.poner(x, BD_MAX_WEB_B64);
    mem_liberar(k);
    mem_liberar(x);
    if (!ok) return false;
    bd.web_clave = std::move(tk);
    bd.web_cert = std::move(tc);
    return true;
}

bool web_cert_pem(const CertWeb &c, char *out, size_t n)
{
    static const char INI[] = NO_T("-----BEGIN CERTIFICATE-----\n"), FIN[] = NO_T("-----END CERTIFICATE-----\n");
    size_t b = web_b64_tam(c.n_cert);
    size_t total = strlen(INI) + b + b / 64 + 1 + strlen(FIN) + 1;
    char *t = (char *)mem_reservar(b + 1);
    if (total > n || !t || !web_b64_codificar(c.cert, c.n_cert, t, b + 1)) {
        mem_liberar(t);
        return false;
    }
    size_t k = 0;
    memcpy(out, INI, strlen(INI));
    k += strlen(INI);
    for (size_t i = 0; i < b; i += 64) {
        size_t l = b - i < 64 ? b - i : 64;
        memcpy(out + k, t + i, l);
        k += l;
        out[k++] = '\n';
    }
    memcpy(out + k, FIN, strlen(FIN) + 1);
    mem_liberar(t);
    return true;
}

// ============================================================================================================
// Memoria de mbedTLS mientras Transferir está encendido: los bloques grandes (los búferes de cada conexión,
// ~16 KB) a la PSRAM; los pequeños (contextos y cálculos) siguen en la RAM interna. free() sirve para los dos.
// ============================================================================================================
static void *calloc_transferir(size_t n, size_t tam)
{
    if (n && tam > ((size_t)-1) / n) return nullptr;
    if (n * tam >= 1024) {
        void *p = heap_caps_calloc(n, tam, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        if (p) return p;
    }
    return heap_caps_calloc(n, tam, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
}
static void free_transferir(void *p) { heap_caps_free(p); }

// ============================================================================================================
// Estado
// ============================================================================================================
static TaskHandle_t s_tarea = nullptr;
static volatile EstadoServidor s_estado = SRV_APAGADO;
static volatile bool s_parar = false, s_parando = false;
static char s_error[96] = "";
struct CfgServidor : ConfigServidor {     // y, con ella, cómo va el punto de acceso (así no gasta RAM interna)
    volatile uint32_t dhcp_directas;      // respuestas DHCP directas enviadas (la tarea de la red)
    volatile uint32_t dhcp_dadas;         // direcciones aceptadas por quien se ha conectado (la tarea de eventos)
    volatile EstadoAp ap;
    volatile int8_t rssi;
    volatile uint8_t aviso;
    bool avisado;
    uint32_t t_conecta, t_reinicio, t_mira;
    uint32_t pet_antes, directas_antes;
};
static CfgServidor *s_cfg = nullptr;      // copia (PSRAM; lleva la clave del Wi-Fi): se borra al apagar
static CertWeb *s_cert = nullptr;         // copia (PSRAM; lleva la clave privada): se borra al apagar
static httpd_handle_t s_httpd = nullptr;
static esp_tls_cfg_server_t s_tls;
static volatile uint32_t s_ult_peticion = 0, s_peticiones = 0, s_interna_min = 0, s_interna_antes = 0;

EstadoServidor web_srv_estado() { return s_estado; }
const char *web_srv_error() { return s_error; }
uint32_t web_srv_ult_peticion() { return s_ult_peticion; }
uint32_t web_srv_peticiones() { return s_peticiones; }
uint32_t web_srv_interna_min() { return s_interna_min; }
uint32_t web_srv_interna_antes() { return s_interna_antes; }
// Pila libre mínima de cada tarea (bytes; en ESP-IDF, uxTaskGetStackHighWaterMark cuenta bytes).
static volatile uint32_t s_pila_control = 0, s_pila_httpd = 0;
static void anotar_pila(volatile uint32_t &minimo)
{
    uint32_t l = (uint32_t)uxTaskGetStackHighWaterMark(nullptr);
    if (!minimo || l < minimo) minimo = l;
}
uint32_t web_srv_pila_control_min() { return s_pila_control; }
uint32_t web_srv_pila_httpd_min() { return s_pila_httpd; }
int web_srv_clientes() { return s_estado == SRV_ENCENDIDO ? WiFi.softAPgetStationNum() : 0; }

static void anotar_ram()
{
    uint32_t l = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    if (!s_interna_min || l < s_interna_min) s_interna_min = l;
}

// ============================================================================================================
// TLS sobre el servidor HTTP de ESP-IDF (como esp_https_server, pero con NUESTRA copia del certificado y de
// la clave: así la clave se borra de la RAM al apagar).
// ============================================================================================================
static int tls_recv(httpd_handle_t hd, int fd, char *buf, size_t len, int)
{
    esp_tls_t *tls = (esp_tls_t *)httpd_sess_get_transport_ctx(hd, fd);
    if (!tls) return HTTPD_SOCK_ERR_FAIL;
    ssize_t r = esp_tls_conn_read(tls, buf, len);
    if (r == ESP_TLS_ERR_SSL_WANT_READ || r == ESP_TLS_ERR_SSL_WANT_WRITE) return HTTPD_SOCK_ERR_TIMEOUT;
    return r < 0 ? HTTPD_SOCK_ERR_FAIL : (int)r;
}

static int tls_send(httpd_handle_t hd, int fd, const char *buf, size_t len, int)
{
    esp_tls_t *tls = (esp_tls_t *)httpd_sess_get_transport_ctx(hd, fd);
    if (!tls) return HTTPD_SOCK_ERR_FAIL;
    ssize_t r = esp_tls_conn_write(tls, buf, len);
    if (r == ESP_TLS_ERR_SSL_WANT_READ || r == ESP_TLS_ERR_SSL_WANT_WRITE) return HTTPD_SOCK_ERR_TIMEOUT;
    return r < 0 ? HTTPD_SOCK_ERR_FAIL : (int)r;
}

static int tls_pendiente(httpd_handle_t hd, int fd)
{
    esp_tls_t *tls = (esp_tls_t *)httpd_sess_get_transport_ctx(hd, fd);
    if (!tls) return 0;
    ssize_t n = esp_tls_get_bytes_avail(tls);
    return n > 0 ? (int)n : 0;
}

static void tls_cerrar(void *ctx) { esp_tls_server_session_delete((esp_tls_t *)ctx); }

static esp_err_t tls_abrir(httpd_handle_t hd, int fd)
{
    if (s_parando) return ESP_FAIL;
    esp_tls_t *tls = (esp_tls_t *)calloc(1, sizeof(esp_tls_t));
    if (!tls) return ESP_ERR_NO_MEM;
    anotar_ram();
    if (esp_tls_server_session_create(&s_tls, fd, tls) != 0) {   // (el saludo TLS, aquí mismo)
        esp_tls_server_session_delete(tls);
        anotar_ram();
        return ESP_FAIL;
    }
    anotar_ram();
    httpd_sess_set_transport_ctx(hd, fd, tls, tls_cerrar);
    httpd_sess_set_recv_override(hd, fd, tls_recv);
    httpd_sess_set_send_override(hd, fd, tls_send);
    httpd_sess_set_pending_override(hd, fd, tls_pendiente);
    return ESP_OK;
}

// ============================================================================================================
// Puente: una petición a la vez (el servidor tiene una sola tarea). Estados, siempre con s_mux:
//   LIBRE -> PEDIDA (servidor) -> EN_CURSO (pantalla) -> HECHA (pantalla) -> LIBRE (servidor, tras enviar)
//   PEDIDA -> LIBRE (servidor: se apaga antes de que la pantalla la coja)
//   EN_CURSO -> ABANDONADA (servidor: la pantalla no contesta en 2 min) -> LIBRE (pantalla, al terminar)
// ============================================================================================================
enum EstadoPuente : uint8_t { PU_LIBRE = 0, PU_PEDIDA, PU_EN_CURSO, PU_HECHA, PU_ABANDONADA };
static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;
static volatile EstadoPuente s_puente = PU_LIBRE;
static PeticionWeb s_pet;
static const uint32_t ABANDONAR_MS = 120000;

static void soltar_peticion()
{
    if (s_pet.fin && s_pet.ctx) s_pet.fin(s_pet.ctx);   // (respuesta por trozos que no se llegó a enviar entera)
    s_pet.fin = nullptr;
    s_pet.ctx = nullptr;
    s_pet.trozo = nullptr;
    mem_liberar(s_pet.cuerpo);
    mem_liberar(s_pet.resp);
    s_pet.cuerpo = s_pet.resp = nullptr;
    s_pet.n = s_pet.n_resp = 0;
    cripto_borrar(s_pet.token, sizeof(s_pet.token));
}

void web_srv_bucle(AtenderWeb atender)
{
    bool coger = false;
    taskENTER_CRITICAL(&s_mux);
    if (s_puente == PU_PEDIDA) {
        s_puente = PU_EN_CURSO;
        coger = true;
    }
    taskEXIT_CRITICAL(&s_mux);
    if (coger) atender(s_pet);
}

void web_srv_responder()
{
    bool soltar = false;
    taskENTER_CRITICAL(&s_mux);
    if (s_puente == PU_EN_CURSO) {
        s_puente = PU_HECHA;
    } else if (s_puente == PU_ABANDONADA) {
        soltar = true;
    }
    taskEXIT_CRITICAL(&s_mux);
    if (soltar) {   // (el servidor ya no la espera: nadie más la toca)
        soltar_peticion();
        taskENTER_CRITICAL(&s_mux);
        s_puente = PU_LIBRE;
        taskEXIT_CRITICAL(&s_mux);
    }
}

bool web_srv_atendiendo() { return s_puente == PU_EN_CURSO || s_puente == PU_ABANDONADA; }

// --- Respuestas ---------------------------------------------------------------------------------------------
// (media-src blob: desde la 0.7.8: «Escuchar» una grabación descargada con fetch en el propio navegador)
static const char CSP[] = NO_T("default-src 'none'; script-src 'self'; style-src 'self'; img-src 'self' data:; "
                          "media-src blob:; connect-src 'self'; form-action 'none'; frame-ancestors 'none'; "
                          "base-uri 'none'");

static void cabeceras(httpd_req_t *req)
{
    // Nada se guarda en el navegador (7.6) y la página no se puede meter en otra.
    httpd_resp_set_hdr(req, NO_T("Cache-Control"), "no-store");
    httpd_resp_set_hdr(req, NO_T("Pragma"), "no-cache");
    httpd_resp_set_hdr(req, NO_T("X-Content-Type-Options"), "nosniff");
    httpd_resp_set_hdr(req, NO_T("Referrer-Policy"), "no-referrer");
    httpd_resp_set_hdr(req, NO_T("X-Frame-Options"), NO_T("DENY"));
    httpd_resp_set_hdr(req, NO_T("Content-Security-Policy"), CSP);
    httpd_resp_set_hdr(req, NO_T("Cross-Origin-Opener-Policy"), "same-origin");
    httpd_resp_set_hdr(req, NO_T("Cross-Origin-Resource-Policy"), "same-origin");
}

static const char *estado_txt(int e)
{
    switch (e) {
    case 200: return NO_T("200 OK");
    case 400: return NO_T("400 Bad Request");
    case 401: return NO_T("401 Unauthorized");
    case 403: return NO_T("403 Forbidden");
    case 404: return NO_T("404 Not Found");
    case 409: return NO_T("409 Conflict");
    case 413: return NO_T("413 Payload Too Large");
    case 414: return NO_T("414 URI Too Long");
    case 429: return NO_T("429 Too Many Requests");
    case 500: return NO_T("500 Internal Server Error");
    default: return NO_T("503 Service Unavailable");
    }
}

static esp_err_t enviar_json(httpd_req_t *req, int estado, const char *json)
{
    cabeceras(req);
    httpd_resp_set_status(req, estado_txt(estado));
    httpd_resp_set_type(req, NO_T("application/json; charset=utf-8"));
    return httpd_resp_send(req, json, HTTPD_RESP_USE_STRLEN);
}

// "/api/nota?id=3" -> ruta "/api/nota", query "id=3". false si no cabe.
static bool separar(const char *uri, char *ruta, size_t nr, char *query, size_t nq)
{
    const char *q = strchr(uri, '?');
    size_t lr = q ? (size_t)(q - uri) : strlen(uri);
    if (lr >= nr) return false;
    memcpy(ruta, uri, lr);
    ruta[lr] = 0;
    query[0] = 0;
    if (q) {
        size_t lq = strlen(q + 1);
        if (lq >= nq) return false;
        memcpy(query, q + 1, lq + 1);
    }
    return true;
}

static size_t limite_cuerpo(bool post, const char *ruta)
{
    if (!post) return 0;
    if (!strcmp(ruta, "/api/csv")) return WEB_CSV_MAX;
    if (!strcmp(ruta, "/api/archivo")) return WEB_ARCHIVO_MAX + 400;   // (+ el nombre, en la primera línea)
    return WEB_JSON_MAX;
}

// Respuesta por trozos (ver PeticionWeb): cada trozo se envía en cuanto llega. Si Transferir se apaga (también al
// bloquear el T-Deck) o un trozo falla (un bloque que no descifra, 7.3), se corta: el navegador no recibe un .wav
// completo y lo descarta.
static esp_err_t enviar_trozos(httpd_req_t *req)
{
    cabeceras(req);
    httpd_resp_set_status(req, estado_txt(200));
    httpd_resp_set_type(req, s_pet.tipo ? s_pet.tipo : "application/octet-stream");
    if (s_pet.disposicion[0]) httpd_resp_set_hdr(req, NO_T("Content-Disposition"), s_pet.disposicion);
    esp_err_t e = ESP_OK;
    for (;;) {
        if (s_parando) {
            e = ESP_FAIL;
            break;
        }
        const uint8_t *datos = nullptr;
        bool error = false;
        size_t k = s_pet.trozo(s_pet.ctx, &datos, &error);
        if (error) {
            e = ESP_FAIL;
            break;
        }
        if (!k) {
            e = httpd_resp_send_chunk(req, nullptr, 0);   // fin
            break;
        }
        e = httpd_resp_send_chunk(req, (const char *)datos, (ssize_t)k);
        if (e != ESP_OK) break;   // el navegador se fue
        s_ult_peticion = millis();   // (una descarga larga también es uso)
    }
    soltar_peticion();   // (llama a 'fin')
    taskENTER_CRITICAL(&s_mux);
    s_puente = PU_LIBRE;
    taskEXIT_CRITICAL(&s_mux);
    anotar_ram();
    return e;   // ESP_FAIL: se cierra la conexión (el navegador ve que no terminó)
}

static esp_err_t atender_api(httpd_req_t *req, bool post, const char *ruta, const char *query)
{
    if (s_parando) return enviar_json(req, 503, TXT(ERROR_TRANSFERIR_SE_ESTA));
    size_t max = limite_cuerpo(post, ruta);
    if (req->content_len > max) {
        httpd_resp_set_hdr(req, NO_T("Connection"), "close");
        return enviar_json(req, 413, TXT(ERROR_ES_DEMASIADO_GRANDE));
    }
    // El servidor no coge otra hasta terminar esta: el puente está libre (salvo una abandonada).
    if (s_puente != PU_LIBRE) return enviar_json(req, 503, TXT(ERROR_EL_T_DECK_ESTA_OCUPADO));
    soltar_peticion();
    memset(&s_pet, 0, sizeof(s_pet));
    s_pet.post = post;
    snprintf(s_pet.ruta, sizeof(s_pet.ruta), "%s", ruta);
    snprintf(s_pet.query, sizeof(s_pet.query), "%s", query);
    char auth[96];
    if (httpd_req_get_hdr_value_str(req, NO_T("Authorization"), auth, sizeof(auth)) == ESP_OK)
        s_pet.con_token = web_bearer(auth, s_pet.token);
    cripto_borrar(auth, sizeof(auth));
    size_t n = req->content_len;
    if (n) {
        s_pet.cuerpo = (char *)mem_reservar(n + 1);
        if (!s_pet.cuerpo) {
            err_apuntar(ERR_MEMORIA, TX_TRANSFERIR_CUERPO_DE_LA_PETICION, (int32_t)(n + 1), MALLOC_CAP_SPIRAM);
            return enviar_json(req, 503, TXT(ERROR_NO_HAY_MEMORIA_EN_EL_T));
        }
        size_t hecho = 0;
        int esperas = 0;
        while (hecho < n) {
            int r = httpd_req_recv(req, s_pet.cuerpo + hecho, n - hecho);
            if (r == HTTPD_SOCK_ERR_TIMEOUT && ++esperas < 4) continue;
            if (r <= 0) {
                soltar_peticion();
                return ESP_FAIL;   // (se cierra la conexión)
            }
            hecho += (size_t)r;
        }
        s_pet.cuerpo[n] = 0;
        s_pet.n = n;
    }
    // A la pantalla, y esperar su respuesta.
    taskENTER_CRITICAL(&s_mux);
    s_puente = PU_PEDIDA;
    taskEXIT_CRITICAL(&s_mux);
    uint32_t t0 = millis();
    for (;;) {
        bool hecha = false, cancelada = false, abandonada = false;
        taskENTER_CRITICAL(&s_mux);
        if (s_puente == PU_HECHA) {
            hecha = true;
        } else if (s_puente == PU_PEDIDA && (s_parando || millis() - t0 > 20000)) {
            s_puente = PU_LIBRE;   // la pantalla no la cogió: es nuestra
            cancelada = true;
        } else if (s_puente == PU_EN_CURSO && millis() - t0 > ABANDONAR_MS) {
            s_puente = PU_ABANDONADA;   // la pantalla la soltará al terminar
            abandonada = true;
        }
        taskEXIT_CRITICAL(&s_mux);
        if (hecha) break;
        if (cancelada) {
            soltar_peticion();
            return enviar_json(req, 503, TXT(ERROR_EL_T_DECK_ESTA_OCUPADO));
        }
        if (abandonada) return enviar_json(req, 503, TXT(ERROR_EL_T_DECK_NO_CONTESTA));
        vTaskDelay(pdMS_TO_TICKS(5));
    }
    // Enviar lo que preparó la pantalla.
    if (s_pet.trozo && s_pet.estado == 200) return enviar_trozos(req);
    cabeceras(req);
    httpd_resp_set_status(req, estado_txt(s_pet.estado));
    httpd_resp_set_type(req, s_pet.texto ? NO_T("text/plain; charset=utf-8") : NO_T("application/json; charset=utf-8"));
    if (s_pet.disposicion[0]) httpd_resp_set_hdr(req, NO_T("Content-Disposition"), s_pet.disposicion);
    esp_err_t e = s_pet.resp ? httpd_resp_send(req, s_pet.resp, s_pet.n_resp)
                             : (httpd_resp_set_status(req, estado_txt(503)),
                                httpd_resp_send(req, TXT(ERROR_NO_HAY_MEMORIA_EN_EL_T), HTTPD_RESP_USE_STRLEN));
    soltar_peticion();
    taskENTER_CRITICAL(&s_mux);
    s_puente = PU_LIBRE;
    taskEXIT_CRITICAL(&s_mux);
    anotar_ram();
    return e;
}

static esp_err_t manejar(httpd_req_t *req)
{
    bool post = req->method == HTTP_POST;
    anotar_pila(s_pila_httpd);
    s_ult_peticion = millis();
    s_peticiones = s_peticiones + 1;
    char ruta[64], query[128];
    if (!separar(req->uri, ruta, sizeof(ruta), query, sizeof(query)))
        return enviar_json(req, 414, TXT(ERROR_DIRECCION_DEMASIADO_LARGA));
    if (!strncmp(ruta, "/api/", 5)) return atender_api(req, post, ruta, query);
    if (post) return enviar_json(req, 404, TXT(ERROR_NO_EXISTE));
    size_t n = 0;
    const char *tipo = nullptr;
    const uint8_t *d = web_archivo_pagina(ruta, &n, &tipo);
    if (!d) return enviar_json(req, 404, TXT(ERROR_NO_EXISTE));
    cabeceras(req);
    httpd_resp_set_type(req, tipo);
    return httpd_resp_send(req, (const char *)d, (ssize_t)n);
}

// ============================================================================================================
// Encender y apagar
// ============================================================================================================
static void fallo(const char *m)
{
    if (!s_error[0]) snprintf(s_error, sizeof(s_error), "%s", m);
}

static const uint32_t PILA_CONTROL = 8192;

// --- La dirección (DHCP) de quien se conecta ------------------------------------------------------------------
// El servidor DHCP de ESP-IDF solo contesta en difusión (por radio, sin confirmar ni repetir). Aquí se intercala
// antes de su udp_sendto (opción --wrap=udp_sendto del enlazador) y se envía además la misma respuesta directa a
// quien la pidió (web_dhcp_marco). Lo demás que pasa por udp_sendto no se toca. Va en la tarea de la red (lwIP).
static void dhcp_directa(struct pbuf *p)
{
    if (!s_cfg || s_estado == SRV_APAGADO) return;
    const uint32_t yo = PP_HTONL(LWIP_MAKEU32(192, 168, 4, 1));
    struct netif *nif = netif_list;
    while (nif && !(netif_is_up(nif) && nif->linkoutput && nif->hwaddr_len == 6 &&
                    ip4_addr_get_u32(netif_ip4_addr(nif)) == yo))
        nif = nif->next;
    if (!nif) return;
    struct pbuf *q = pbuf_alloc(PBUF_RAW, (u16_t)(DHCP_CABECERAS + p->tot_len), PBUF_RAM);
    if (!q) return;
    static const uint8_t IP_AP[4] = {192, 168, 4, 1};
    uint8_t *m = (uint8_t *)q->payload;
    if (pbuf_copy_partial(p, m + DHCP_CABECERAS, p->tot_len, 0) == p->tot_len &&
        web_dhcp_marco(m, p->tot_len, nif->hwaddr, IP_AP)) {
        nif->linkoutput(nif, q);
        s_cfg->dhcp_directas = s_cfg->dhcp_directas + 1;
    }
    pbuf_free(q);
}

extern "C" err_t __real_udp_sendto(struct udp_pcb *pcb, struct pbuf *p, const ip_addr_t *a, u16_t puerto);
extern "C" err_t __wrap_udp_sendto(struct udp_pcb *pcb, struct pbuf *p, const ip_addr_t *a, u16_t puerto)
{
    if (pcb && p && puerto == 68 && pcb->local_port == 67) dhcp_directa(p);
    return __real_udp_sendto(pcb, p, a, puerto);
}

static void al_dar_direccion(void *, esp_event_base_t, int32_t, void *)
{
    if (s_cfg) s_cfg->dhcp_dadas = s_cfg->dhcp_dadas + 1;
}

// Una vez por segundo: ¿quien se ha conectado tiene ya su dirección?
static void vigilar_ap()
{
    CfgServidor &c = *s_cfg;
    uint32_t ahora = millis();
    if (ahora - c.t_mira < 1000) return;
    c.t_mira = ahora;
    wifi_sta_list_t l;
    memset(&l, 0, sizeof(l));
    if (esp_wifi_ap_get_sta_list(&l) != ESP_OK || l.num <= 0) {
        c.ap = AP_NADIE;
        c.t_conecta = 0;
        c.dhcp_dadas = 0;
        c.directas_antes = c.dhcp_directas;
        return;
    }
    c.rssi = l.sta[0].rssi;
    if (!c.t_conecta) {
        c.t_conecta = ahora | 1u;
        c.t_reinicio = ahora;
        c.pet_antes = s_peticiones;
        c.avisado = false;
    }
    // (con una dirección puesta a mano en el ordenador no hay DHCP: vale que el navegador haya pedido algo)
    if (c.dhcp_dadas || s_peticiones != c.pet_antes) {
        c.ap = AP_LISTO;
        return;
    }
    c.ap = AP_SIN_DIRECCION;
    bool oida = c.dhcp_directas != c.directas_antes;
    esp_netif_t *nif = esp_netif_get_handle_from_ifkey(NO_T("WIFI_AP_DEF"));
    if (!oida && nif && ahora - c.t_reinicio >= 10000) {   // no llega ninguna petición: el servidor DHCP, otra vez
        c.t_reinicio = ahora;
        esp_netif_dhcps_stop(nif);
        esp_netif_dhcps_start(nif);
    }
    if (!c.avisado && ahora - c.t_conecta >= 20000) {
        c.avisado = true;
        esp_netif_dhcp_status_t st = ESP_NETIF_DHCP_INIT;
        if (nif) esp_netif_dhcps_get_status(nif, &st);
        if (oida) err_apuntar(ERR_OTRO, TX_AP_NO_LLEGA_LA_DIRECCION, c.rssi, c.dhcp_directas - c.directas_antes);
        else err_apuntar(ERR_OTRO, TX_AP_NO_PIDE_DIRECCION, c.rssi, (uint32_t)st);
        c.aviso = oida ? 2 : 1;
    }
}

EstadoAp web_srv_ap(int *rssi)
{
    if (rssi) *rssi = 0;
    if (s_estado != SRV_ENCENDIDO || !s_cfg) return AP_NADIE;
    if (rssi) *rssi = s_cfg->rssi;
    return s_cfg->ap;
}

uint8_t web_srv_aviso_ap()
{
    if (!s_cfg || !s_cfg->aviso) return 0;
    uint8_t a = s_cfg->aviso;
    s_cfg->aviso = 0;
    return a;
}

uint32_t web_srv_dhcp_directas() { return s_cfg ? s_cfg->dhcp_directas : 0; }

static void tarea_control(void *)
{
    s_interna_antes = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    s_interna_min = 0;
    anotar_ram();
    bool drbg = false, radio = false, memoria = false;
    // 1. La semilla del generador, del TRNG, con la radio APAGADA.
    drbg = cripto_drbg_armar();
    if (!drbg) fallo(TXT(NO_SE_PUDO_PREPARAR_EL_GENERADOR));
    // 2. Los búferes grandes de mbedTLS, a la PSRAM (solo con https: con http no hay TLS).
    if (!s_error[0] && s_cfg->https) {
        mbedtls_platform_set_calloc_free(calloc_transferir, free_transferir);
        memoria = true;
    }
    // 3. El punto de acceso: WPA2, una conexión como mucho, nada a la NVS (WiFi.persistent(false)).
    if (!s_error[0]) {
        cripto_aviso_wifi(true);
        radio = true;
        WiFi.persistent(false);
        if (!WiFi.mode(WIFI_AP)) {
            fallo(TXT(NO_SE_PUDO_ENCENDER_EL_WI_FI));
        } else {
            anotar_ram();
            IPAddress ip(192, 168, 4, 1), mascara(255, 255, 255, 0);
            esp_event_handler_register(IP_EVENT, IP_EVENT_AP_STAIPASSIGNED, al_dar_direccion, nullptr);
            if (!WiFi.softAPConfig(ip, ip, mascara) || !WiFi.softAP(s_cfg->ssid, s_cfg->wpa, 6, 0, 1))
                fallo(TXT(NO_SE_PUDO_CREAR_LA_RED_WI_FI));
        }
        anotar_ram();
        anotar_pila(s_pila_control);
    }
    // 4. El servidor: http (puerto 80) o https (443, con TLS).
    if (!s_error[0]) {
        memset(&s_tls, 0, sizeof(s_tls));
        httpd_config_t hc = HTTPD_DEFAULT_CONFIG();
        if (s_cfg->https) {
            s_tls.servercert_buf = s_cert->cert;
            s_tls.servercert_bytes = (unsigned)s_cert->n_cert;
            s_tls.serverkey_buf = s_cert->clave;
            s_tls.serverkey_bytes = (unsigned)s_cert->n_clave;
            hc.server_port = 443;
            hc.open_fn = tls_abrir;
        } else {
            hc.server_port = 80;
        }
        hc.ctrl_port = 32770;
        hc.max_open_sockets = 3;      // (los navegadores abren 2 o 3; las viejas se cierran solas)
        hc.lru_purge_enable = true;
        hc.max_uri_handlers = 4;
        hc.max_resp_headers = 12;
        hc.stack_size = 12288;        // el saludo TLS va en esta tarea
        hc.task_priority = 1;         // como la pantalla, en el núcleo 1: se reparten el tiempo
        hc.core_id = 1;
        hc.recv_wait_timeout = 10;
        hc.send_wait_timeout = 10;
        hc.uri_match_fn = httpd_uri_match_wildcard;
        if (httpd_start(&s_httpd, &hc) != ESP_OK) {
            s_httpd = nullptr;
            fallo(s_cfg->https ? TXT(NO_SE_PUDO_ENCENDER_EL_SERVIDOR) : TXT(NO_SE_PUDO_ENCENDER_EL_SERVIDOR_2));
        } else {
            httpd_uri_t u;
            memset(&u, 0, sizeof(u));   // (sin WebSocket)
            u.uri = "/*";
            u.handler = manejar;
            u.method = HTTP_GET;
            httpd_register_uri_handler(s_httpd, &u);
            u.method = HTTP_POST;
            httpd_register_uri_handler(s_httpd, &u);
        }
        anotar_ram();
        anotar_pila(s_pila_control);
    }
    if (!s_error[0]) {
        s_ult_peticion = millis();
        s_estado = SRV_ENCENDIDO;
        while (!s_parar) {
            anotar_ram();
            vigilar_ap();
            anotar_pila(s_pila_control);
            vTaskDelay(pdMS_TO_TICKS(100));
        }
    }
    // Apagar, al revés.
    s_estado = SRV_APAGANDO;
    s_parando = true;
    if (s_httpd) {
        httpd_stop(s_httpd);   // espera a la petición en curso y cierra las conexiones
        s_httpd = nullptr;
    }
    memset(&s_tls, 0, sizeof(s_tls));
    if (radio) {
        esp_event_handler_unregister(IP_EVENT, IP_EVENT_AP_STAIPASSIGNED, al_dar_direccion);
        WiFi.mode(WIFI_OFF);   // esp_wifi_stop + esp_wifi_deinit
        anotar_pila(s_pila_control);
        cripto_aviso_wifi(false);
    }
    // Las de ESP-IDF, las del arranque (nunca mbedtls_calloc/mbedtls_free: ver arriba). Lo reservado con
    // calloc_transferir se puede soltar con ellas (las dos acaban en heap_caps_free).
    if (memoria) mbedtls_platform_set_calloc_free(esp_mbedtls_mem_calloc, esp_mbedtls_mem_free);
    if (drbg) cripto_drbg_desarmar();
    cripto_borrar(s_cert, sizeof(*s_cert));   // la clave privada, fuera de la RAM
    cripto_borrar(s_cfg, sizeof(*s_cfg));     // la clave del Wi-Fi
    soltar_peticion();
    taskENTER_CRITICAL(&s_mux);
    s_puente = PU_LIBRE;
    taskEXIT_CRITICAL(&s_mux);
    __sync_synchronize();
    s_tarea = nullptr;
    s_estado = SRV_APAGADO;
    vTaskDelete(nullptr);
}

bool web_srv_encender(const ConfigServidor &c)
{
    if (s_estado != SRV_APAGADO || s_tarea || (c.https && !c.cert)) return false;
    if (!s_cfg) s_cfg = (CfgServidor *)mem_datos(sizeof(CfgServidor));
    if (!s_cert) s_cert = (CertWeb *)mem_datos(sizeof(CertWeb));
    if (!s_cfg || !s_cert) {
        err_apuntar(ERR_MEMORIA, TX_TRANSFERIR_CONFIGURACION_PSRAM, (int32_t)(sizeof(CfgServidor) + sizeof(CertWeb)),
                    MALLOC_CAP_SPIRAM);
        return false;
    }
    cripto_borrar(s_cfg, sizeof(*s_cfg));
    *static_cast<ConfigServidor *>(s_cfg) = c;
    if (c.https) memcpy(s_cert, c.cert, sizeof(CertWeb));
    else cripto_borrar(s_cert, sizeof(*s_cert));
    s_cfg->cert = s_cert;
    s_error[0] = 0;
    s_parar = s_parando = false;
    s_peticiones = 0;
    s_pila_control = s_pila_httpd = 0;
    s_estado = SRV_ENCENDIENDO;
    // 8 KB de pila (RAM interna), solo mientras Transferir está encendido (enciende y apaga el Wi-Fi; las
    // pruebas comprueban cuánta le sobra: web_srv_pila_control_min).
    if (xTaskCreatePinnedToCore(tarea_control, "transferir", PILA_CONTROL, nullptr, 1, &s_tarea, 1) != pdPASS) {
        s_tarea = nullptr;
        s_estado = SRV_APAGADO;
        cripto_borrar(s_cfg, sizeof(*s_cfg));
        cripto_borrar(s_cert, sizeof(*s_cert));
        err_apuntar(ERR_MEMORIA, TX_TRANSFERIR_PILA_DE_SU_TAREA_RAM, PILA_CONTROL, MALLOC_CAP_INTERNAL);
        return false;
    }
    return true;
}

void web_srv_apagar()
{
    if (s_estado != SRV_APAGADO) s_parar = true;
}
