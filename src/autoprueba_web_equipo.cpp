// autoprueba_web_equipo.cpp — Pruebas de Transferir por la web EN el T-Deck (Fase 7).
// Lo que se calcula (claves, QR, sesión, API, CSV, la página) está en autoprueba_web.cpp y se prueba también en
// la Raspberry Pi. Aquí, lo que solo se puede ver en el aparato:
//   - El certificado: ECDSA P-256 para 192.168.4.1, dos distintos, su clave es la suya, y se valida él solo.
//   - El generador con la radio encendida (decisión técnica pendiente de confirmar): da bytes mientras está
//     armado y, desarmado con la radio encendida, se niega (como siempre).
//   - Transferir DE VERDAD (punto de acceso + HTTPS) sobre la bóveda de prueba de ui_bd.cpp: un «navegador»
//     dentro del propio T-Deck (una tarea con esp-tls que se conecta a 192.168.4.1 y valida el certificado)
//     entra, usa la API, sube y baja un archivo, importa un CSV falso, y se comprueba que en la tarjeta no queda
//     nada sin cifrar, la sesión, el bloqueo, el límite de fallos (con un contador de PRUEBA: el de la NVS no se
//     toca) y que al apagar no queda nada encendido (radio, generador, memoria de mbedTLS).
// Solo datos FALSOS. Nada de esto se escribe en Serial ni enseña claves.
#include <Arduino.h>
#include <esp_heap_caps.h>
#include <esp_tls.h>
#include <lwip/inet.h>
#include <lwip/sockets.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "archivo_prueba.h"
#include "auth.h"
#include "autoprueba.h"
#include "basedatos.h"
#include "copia_tar.h"
#include "crypto.h"
#include "mbedtls/md.h"
#include "mbedtls/platform.h"
#include "mbedtls/x509_crt.h"
#include "memoria.h"
#include "net.h"
#include "soc/soc_memory_types.h"
#include "storage_seguro.h"
#include "textos.h"
#include "ui_interno.h"
#include "web.h"
#include "web_esp.h"

__attribute__((format(printf, 3, 4))) static bool mal(char *d, size_t n, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(d, n, fmt, ap);
    va_end(ap);
    return false;
}

// =====================================================================================================
// El «navegador» de prueba: una tarea que hace peticiones HTTPS de una en una (conexión que se reutiliza).
// =====================================================================================================
struct Cliente {
    // la petición
    const char *metodo, *ruta, *tipo;
    const void *cuerpo;
    size_t n;
    long declarado;   // Content-Length que se anuncia (-1: el de verdad); para la prueba de «demasiado grande»
    bool con_token;
    // la respuesta
    int estado;       // 0 = sin respuesta
    char cab[1600];   // las cabeceras, tal cual
    char *resp;       // el cuerpo (mem_reservar), con un 0 al final
    size_t n_resp;
    char error[120];
    volatile bool hecho;
};
static Cliente *s_c = nullptr;              // PSRAM
static char *s_pem = nullptr;               // el certificado del T-Deck (PEM), la única raíz de confianza
static TaskHandle_t s_cli_tarea = nullptr;
static volatile bool s_cli_salir = false, s_cli_viva = false;
static bool s_roto = false;                 // una petición no terminó: las siguientes no se intentan
static esp_tls_t *s_tls = nullptr;
static bool s_cli_http = false;             // el navegador usa http (puerto 80, sin TLS)
static int s_sock = -1;                     // su conexión con http
static char s_token[WEB_SESION_TXT] = "";
static uint16_t s_fallos_reales = 0;        // el contador de la NVS al empezar (no debe cambiar)
static uint8_t s_huella1[32];
static char s_clave1[WEB_CLAVE_TXT] = "";
static uint32_t s_id_nota = 0;

static void cli_cerrar()
{
    if (s_tls) esp_tls_conn_destroy(s_tls);
    s_tls = nullptr;
    if (s_sock >= 0) close(s_sock);
    s_sock = -1;
}

static bool cli_abierta() { return s_cli_http ? s_sock >= 0 : s_tls != nullptr; }

// Con http: una conexión TCP normal al puerto 80 (20 s como mucho para cada lectura o escritura).
static bool cli_conectar_http(Cliente &c)
{
    s_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s_sock < 0) {
        snprintf(c.error, sizeof(c.error), TXT(SIN_CONEXION_SOCKET_ERRNO), errno);
        return false;
    }
    struct timeval tv;
    tv.tv_sec = 20;
    tv.tv_usec = 0;
    setsockopt(s_sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    setsockopt(s_sock, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
    struct sockaddr_in a;
    memset(&a, 0, sizeof(a));
    a.sin_family = AF_INET;
    a.sin_port = htons(80);
    a.sin_addr.s_addr = inet_addr(WEB_IP);
    if (connect(s_sock, (struct sockaddr *)&a, sizeof(a)) != 0) {
        snprintf(c.error, sizeof(c.error), TXT(NO_CONECTA_POR_HTTP_ERRNO), errno);
        cli_cerrar();
        return false;
    }
    return true;
}

static ssize_t cli_tx(const void *b, size_t n)
{
    return s_cli_http ? send(s_sock, b, n, 0) : esp_tls_conn_write(s_tls, b, n);
}

static ssize_t cli_rx(void *b, size_t n)
{
    return s_cli_http ? recv(s_sock, b, n, 0) : esp_tls_conn_read(s_tls, b, n);
}

static bool cli_conectar(Cliente &c)
{
    if (s_cli_http) return cli_conectar_http(c);
    esp_tls_cfg_t cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.cacert_buf = (const unsigned char *)s_pem;
    cfg.cacert_bytes = (unsigned)strlen(s_pem) + 1;
    cfg.timeout_ms = 20000;
    s_tls = esp_tls_init();
    if (!s_tls) {
        snprintf(c.error, sizeof(c.error), TXT(SIN_MEMORIA_PARA_LA_CONEXION));
        return false;
    }
    if (esp_tls_conn_new_sync(WEB_IP, (int)strlen(WEB_IP), 443, &cfg, s_tls) != 1) {
        int e = 0, f = 0;
        esp_tls_get_and_clear_last_error(s_tls->error_handle, &e, &f);
        snprintf(c.error, sizeof(c.error), TXT(NO_CONECTA_POR_HTTPS_MBEDTLS_0X), (unsigned)-e,
                 (unsigned)f);
        cli_cerrar();
        return false;
    }
    return true;
}

static bool cli_escribir(const void *b, size_t n)
{
    const uint8_t *p = (const uint8_t *)b;
    size_t hecho = 0;
    uint32_t t0 = millis();
    while (hecho < n) {
        ssize_t r = cli_tx(p + hecho, n - hecho);
        if (r > 0) {
            hecho += (size_t)r;
            continue;
        }
        if ((r == ESP_TLS_ERR_SSL_WANT_READ || r == ESP_TLS_ERR_SSL_WANT_WRITE) && millis() - t0 < 20000) {
            vTaskDelay(1);
            continue;
        }
        return false;
    }
    return true;
}

// Valor de una cabecera (sin mayúsculas/minúsculas en el nombre). false si no está.
static bool cabecera_de(const char *cab, const char *nombre, char *out, size_t n)
{
    size_t k = strlen(nombre);
    for (const char *l = strstr(cab, "\r\n"); l; l = strstr(l + 2, "\r\n")) {
        const char *x = l + 2;
        if (!strncasecmp(x, nombre, k) && x[k] == ':') {
            x += k + 1;
            while (*x == ' ') x++;
            const char *fin = strstr(x, "\r\n");
            size_t m = fin ? (size_t)(fin - x) : strlen(x);
            if (m >= n) m = n - 1;
            memcpy(out, x, m);
            out[m] = 0;
            return true;
        }
    }
    return false;
}

// Respuesta «por trozos» (Transfer-Encoding: chunked, la copia de seguridad): 'ya' bytes ya leídos tras las
// cabeceras están en 'pend'. Hasta 600 000 bytes.
static bool cli_trozos(Cliente &c, const char *pend, size_t ya)
{
    const size_t MAX = 600000;
    uint8_t b[512];
    size_t bi = 0, bn = 0;
    auto byte = [&](int *out) -> bool {
        if (ya) {
            *out = (uint8_t)*pend++;
            ya--;
            return true;
        }
        uint32_t t0 = millis();
        while (bi == bn) {
            ssize_t r = cli_rx(b, sizeof(b));
            if (r > 0) {
                bi = 0;
                bn = (size_t)r;
                break;
            }
            if ((r == ESP_TLS_ERR_SSL_WANT_READ || r == ESP_TLS_ERR_SSL_WANT_WRITE) && millis() - t0 < 20000) {
                vTaskDelay(1);
                continue;
            }
            return false;
        }
        *out = b[bi++];
        return true;
    };
    size_t total = 0;
    for (;;) {
        char linea[20];
        size_t k = 0;
        int x = 0;
        for (;;) {   // «<tamaño en hex>\r\n»
            if (!byte(&x)) return snprintf(c.error, sizeof(c.error), TXT(RESPUESTA_CORTADA)), false;
            if (x == '\n') break;
            if (x != '\r' && k + 1 < sizeof(linea)) linea[k++] = (char)x;
        }
        linea[k] = 0;
        size_t t = (size_t)strtoul(linea, nullptr, 16);
        if (!t) {   // el último: «0\r\n\r\n»
            int a = 0, z = 0;
            if (!byte(&a) || !byte(&z)) return snprintf(c.error, sizeof(c.error), TXT(RESPUESTA_CORTADA)), false;
            break;
        }
        if (total + t > MAX) return snprintf(c.error, sizeof(c.error), TXT(CONTENT_LENGTH_RARO)), false;
        char *nr = (char *)mem_redimensionar(c.resp, total + t + 1);
        if (!nr) return snprintf(c.error, sizeof(c.error), TXT(SIN_MEMORIA_PARA_LA_RESPUESTA_2)), false;
        c.resp = nr;
        for (size_t i = 0; i < t; i++) {
            if (!byte(&x)) return snprintf(c.error, sizeof(c.error), TXT(RESPUESTA_CORTADA)), false;
            c.resp[total++] = (char)x;
        }
        int a = 0, z = 0;   // «\r\n» tras los datos
        if (!byte(&a) || !byte(&z)) return snprintf(c.error, sizeof(c.error), TXT(RESPUESTA_CORTADA)), false;
    }
    if (!c.resp && !(c.resp = (char *)mem_reservar(1))) return false;
    c.resp[total] = 0;
    c.n_resp = total;
    return true;
}

static bool cli_leer(Cliente &c, bool *cerrar)
{
    size_t k = 0;
    char *fin = nullptr;
    uint32_t t0 = millis();
    while (!fin) {
        if (k + 1 >= sizeof(c.cab)) return snprintf(c.error, sizeof(c.error), TXT(CABECERAS_DEMASIADO_LARGAS)), false;
        ssize_t r = cli_rx(c.cab + k, sizeof(c.cab) - 1 - k);
        if (r > 0) {
            k += (size_t)r;
            c.cab[k] = 0;
            fin = strstr(c.cab, "\r\n\r\n");
            continue;
        }
        if ((r == ESP_TLS_ERR_SSL_WANT_READ || r == ESP_TLS_ERR_SSL_WANT_WRITE) && millis() - t0 < 20000) {
            vTaskDelay(1);
            continue;
        }
        snprintf(c.error, sizeof(c.error), r == 0 ? TXT(EL_T_DECK_CERRO_LA_CONEXION) : TXT(ERROR_AL_LEER), (int)r);
        return false;
    }
    size_t ncab = (size_t)(fin - c.cab) + 4;
    int estado = 0;
    if (sscanf(c.cab, NO_T("HTTP/1.1 %d"), &estado) != 1) return snprintf(c.error, sizeof(c.error), TXT(RESPUESTA_RARA)), false;
    char v[24];
    if (!cabecera_de(c.cab, NO_T("Content-Length"), v, sizeof(v))) {
        if (!cabecera_de(c.cab, NO_T("Transfer-Encoding"), v, sizeof(v)) || strcasecmp(v, NO_T("chunked")))
            return snprintf(c.error, sizeof(c.error), TXT(RESPUESTA_SIN_CONTENT_LENGTH)), false;
        *cerrar = cabecera_de(c.cab, NO_T("Connection"), v, sizeof(v)) && !strcasecmp(v, "close");
        bool ok = cli_trozos(c, c.cab + ncab, k - ncab);
        c.cab[ncab] = 0;   // (solo las cabeceras)
        if (ok) c.estado = estado;
        return ok;
    }
    long len = strtol(v, nullptr, 10);
    if (len < 0 || len > 600000) return snprintf(c.error, sizeof(c.error), TXT(CONTENT_LENGTH_RARO)), false;
    *cerrar = cabecera_de(c.cab, NO_T("Connection"), v, sizeof(v)) && !strcasecmp(v, "close");
    c.resp = (char *)mem_reservar((size_t)len + 1);
    if (!c.resp) return snprintf(c.error, sizeof(c.error), TXT(SIN_MEMORIA_PARA_LA_RESPUESTA_2)), false;
    size_t ya = k - ncab;
    if (ya > (size_t)len) ya = (size_t)len;
    memcpy(c.resp, c.cab + ncab, ya);
    c.cab[ncab] = 0;   // (solo las cabeceras)
    t0 = millis();
    while (ya < (size_t)len) {
        ssize_t r = cli_rx(c.resp + ya, (size_t)len - ya);
        if (r > 0) {
            ya += (size_t)r;
            continue;
        }
        if ((r == ESP_TLS_ERR_SSL_WANT_READ || r == ESP_TLS_ERR_SSL_WANT_WRITE) && millis() - t0 < 20000) {
            vTaskDelay(1);
            continue;
        }
        return snprintf(c.error, sizeof(c.error), TXT(RESPUESTA_CORTADA)), false;
    }
    c.resp[len] = 0;
    c.n_resp = (size_t)len;
    c.estado = estado;
    return true;
}

static void cli_peticion(Cliente &c)
{
    char cab[400];
    int l = snprintf(cab, sizeof(cab), NO_T("%s %s HTTP/1.1\r\nHost: ") WEB_IP "\r\n", c.metodo, c.ruta);
    if (c.con_token && s_token[0])
        l += snprintf(cab + l, sizeof(cab) - (size_t)l, NO_T("Authorization: Bearer %s\r\n"), s_token);
    if (c.cuerpo || c.declarado >= 0)
        l += snprintf(cab + l, sizeof(cab) - (size_t)l, NO_T("Content-Type: %s\r\nContent-Length: %ld\r\n"),
                      c.tipo ? c.tipo : "application/json", c.declarado >= 0 ? c.declarado : (long)c.n);
    l += snprintf(cab + l, sizeof(cab) - (size_t)l, "\r\n");
    for (int intento = 0; intento < 2; intento++) {
        bool nueva = false;
        if (!cli_abierta()) {
            if (!cli_conectar(c)) break;
            nueva = true;
        }
        bool cerrar = false;
        bool ok = cli_escribir(cab, (size_t)l) && (!c.n || cli_escribir(c.cuerpo, c.n)) && cli_leer(c, &cerrar);
        if (ok) {
            if (cerrar) cli_cerrar();
            break;
        }
        cli_cerrar();
        if (nueva || c.estado || c.resp) break;
        c.error[0] = 0;   // la conexión vieja ya estaba cerrada: otra vez con una nueva
    }
    cripto_borrar(cab, sizeof(cab));   // (lleva el código de la sesión)
}

static void tarea_cliente(void *)
{
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        if (s_cli_salir) break;
        cli_peticion(*s_c);
        s_c->hecho = true;
    }
    cli_cerrar();
    s_cli_viva = false;
    vTaskDelete(nullptr);
}

static void soltar_respuesta()
{
    if (!s_c) return;
    mem_liberar(s_c->resp);
    s_c->resp = nullptr;
    s_c->n_resp = 0;
}

// Una petición: se atiende al navegador y se guarda (como haría ui_loop) mientras se espera la respuesta.
static bool pedir(const char *metodo, const char *ruta, const char *cuerpo = nullptr, bool con_token = true,
                  const char *tipo = nullptr, size_t n = (size_t)-1, long declarado = -1)
{
    if (!s_c || !s_cli_viva || s_roto) return false;
    soltar_respuesta();
    Cliente &c = *s_c;
    c.metodo = metodo;
    c.ruta = ruta;
    c.tipo = tipo;
    c.cuerpo = cuerpo;
    c.n = cuerpo ? (n == (size_t)-1 ? strlen(cuerpo) : n) : 0;
    c.declarado = declarado;
    c.con_token = con_token;
    c.estado = 0;
    c.cab[0] = 0;
    c.error[0] = 0;
    c.hecho = false;
    xTaskNotifyGive(s_cli_tarea);
    uint32_t t0 = millis();
    while (!c.hecho) {
        ui_transferir_prueba_paso();
        vTaskDelay(pdMS_TO_TICKS(2));
        if (millis() - t0 > 60000) {
            s_roto = true;
            snprintf(c.error, sizeof(c.error), TXT(SIN_RESPUESTA_EN_60_S));
            return false;
        }
    }
    return c.estado > 0;
}

static long json_num(const char *clave)
{
    char k[40];
    snprintf(k, sizeof(k), "\"%s\":", clave);
    const char *p = s_c && s_c->resp ? strstr(s_c->resp, k) : nullptr;
    return p ? strtol(p + strlen(k), nullptr, 10) : -1;
}

static bool json_txt(const char *clave, char *out, size_t n)
{
    char k[40];
    snprintf(k, sizeof(k), "\"%s\":\"", clave);
    const char *p = s_c && s_c->resp ? strstr(s_c->resp, k) : nullptr;
    if (!p) return false;
    p += strlen(k);
    const char *fin = strchr(p, '"');
    if (!fin || (size_t)(fin - p) >= n) return false;
    memcpy(out, p, (size_t)(fin - p));
    out[fin - p] = 0;
    return true;
}

static bool resp_tiene(const char *x) { return s_c && s_c->resp && strstr(s_c->resp, x); }

// Texto corto de lo que pasó (para los detalles de los fallos).
static const char *que_paso()
{
    static char t[160];
    if (!s_c) return TXT(SIN_NAVEGADOR);
    if (!s_c->estado) snprintf(t, sizeof(t), TXT(SIN_RESPUESTA), s_c->error);
    else snprintf(t, sizeof(t), "%d %.100s", s_c->estado, s_c->resp ? s_c->resp : "");
    return t;
}

static bool entrar_con(const char *cuerpo)
{
    s_token[0] = 0;
    if (!pedir(NO_T("POST"), "/api/entrar", cuerpo, false) || s_c->estado != 200) return false;
    return json_txt("token", s_token, sizeof(s_token)) && strlen(s_token) == 32;
}

static bool entrar_con_clave()
{
    char b[64];
    snprintf(b, sizeof(b), "{\"clave\":\"%s\"}", ui_transferir_prueba_clave());
    bool ok = entrar_con(b);
    cripto_borrar(b, sizeof(b));
    return ok;
}

static void parar_cliente()
{
    if (s_cli_viva) {
        s_cli_salir = true;
        xTaskNotifyGive(s_cli_tarea);
        uint32_t t0 = millis();
        while (s_cli_viva && millis() - t0 < 30000) {
            ui_transferir_prueba_paso();
            vTaskDelay(pdMS_TO_TICKS(5));
        }
    }
    if (s_cli_viva) return;   // (atascada en una lectura: termina sola al cumplir su tiempo; no se suelta nada)
    s_cli_tarea = nullptr;
    soltar_respuesta();
    mem_liberar(s_c);
    s_c = nullptr;
    mem_liberar(s_pem);
    s_pem = nullptr;
    cripto_borrar(s_token, sizeof(s_token));
}

// (Con el navegador parado entre peticiones: lo que toca aquí solo lo usa él dentro de una petición.)
static bool lanzar_cliente(char *d, size_t n, bool http)
{
    s_roto = false;
    cli_cerrar();   // (la conexión de antes era con el otro servidor)
    s_cli_http = http;
    if (!s_pem) s_pem = (char *)mem_reservar(2048);
    bool habia = s_c != nullptr;
    if (!s_c) s_c = (Cliente *)mem_reservar(sizeof(Cliente));   // (mem_reservar no pone a cero)
    if (!s_pem || !s_c) return mal(d, n, TXT(NO_HAY_MEMORIA_PARA_EL_NAVEGADOR));
    if (habia) soltar_respuesta();   // (la última respuesta se borra al soltarla: puede llevar contraseñas de prueba)
    memset(s_c, 0, sizeof(*s_c));
    if (!http && !ui_transferir_prueba_cert_pem(s_pem, 2048)) return mal(d, n, TXT(NO_SALE_EL_CERTIFICADO_EN_PEM));
    if (s_cli_viva) return true;
    s_cli_salir = false;
    s_cli_viva = true;
    // Núcleo 0 (la pantalla y el servidor van en el 1). 8 KB de pila: el saludo TLS va aquí.
    if (xTaskCreatePinnedToCore(tarea_cliente, "navegador", 8192, nullptr, 1, &s_cli_tarea, 0) != pdPASS) {
        s_cli_viva = false;
        return mal(d, n, TXT(NO_SE_PUDO_LANZAR_EL_NAVEGADOR));
    }
    return true;
}

void web_prueba_limpiar()
{
    parar_cliente();
    ui_transferir_prueba_limpiar();
    ui_bd_prueba_limpiar();   // tus datos de vuelta y la carpeta de prueba fuera
    s_id_nota = 0;
    cripto_borrar(s_clave1, sizeof(s_clave1));
}

// =====================================================================================================
// Las pruebas
// =====================================================================================================
static bool t_cert(char *d, size_t n)
{
    // (tarea de fondo: usa el TRNG con la radio apagada)
    CertWeb *a = (CertWeb *)mem_reservar(sizeof(CertWeb)), *b = (CertWeb *)mem_reservar(sizeof(CertWeb)),
            *x = (CertWeb *)mem_reservar(sizeof(CertWeb));
    char *pem = (char *)mem_reservar(2048);
    bool ok = false;
    uint32_t ms = 0;
    do {
        if (!a || !b || !x || !pem) {
            mal(d, n, TXT(NO_HAY_MEMORIA));
            break;
        }
        uint32_t t0 = millis();
        if (!web_cert_crear(a)) {
            mal(d, n, TXT(NO_SE_PUDO_CREAR_EL_CERTIFICADO));
            break;
        }
        ms = millis() - t0;
        if (!web_cert_crear(b)) {
            mal(d, n, TXT(NO_SE_PUDO_CREAR_EL_SEGUNDO));
            break;
        }
        if (cripto_iguales(a->huella, b->huella, 32) || cripto_iguales(a->clave, b->clave, 32)) {
            mal(d, n, TXT(DOS_CERTIFICADOS_IGUALES));
            break;
        }
        memcpy(x, a, sizeof(CertWeb));   // el certificado de uno con la clave del otro
        memcpy(x->clave, b->clave, b->n_clave);
        x->n_clave = b->n_clave;
        if (web_cert_comprobar(x)) {
            mal(d, n, TXT(ACEPTA_UNA_CLAVE_QUE_NO_ES_LA_DE));
            break;
        }
        if (!web_cert_pem(*a, pem, 2048) || strncmp(pem, NO_T("-----BEGIN CERTIFICATE-----\n"), 28)) {
            mal(d, n, TXT(NO_SALE_EN_PEM));
            break;
        }
        // Se valida él solo (como hará el navegador de prueba): firma, uso y el nombre 192.168.4.1.
        mbedtls_x509_crt crt;
        mbedtls_x509_crt_init(&crt);
        uint32_t flags = 0;
        int r = mbedtls_x509_crt_parse(&crt, (const unsigned char *)pem, strlen(pem) + 1);
        if (!r) r = mbedtls_x509_crt_verify(&crt, &crt, nullptr, WEB_IP, &flags, nullptr, nullptr);
        uint32_t flags2 = 0;
        int r2 = r ? r : mbedtls_x509_crt_verify(&crt, &crt, nullptr, "192.168.4.2", &flags2, nullptr, nullptr);
        mbedtls_x509_crt_free(&crt);
        if (r) {
            mal(d, n, TXT(NO_SE_VALIDA_PARA_MBEDTLS_0X_0X), WEB_IP, (unsigned)-r, (unsigned)flags);
            break;
        }
        if (r2 == 0) {
            mal(d, n, TXT(SE_VALIDA_TAMBIEN_PARA_OTRA));
            break;
        }
        BaseDatos *bd = new BaseDatos();
        CertWeb *y = (CertWeb *)mem_reservar(sizeof(CertWeb));
        bool vuelta = bd && y && web_cert_a_bd(*a, *bd) && web_cert_de_bd(*bd, y) && cripto_iguales(y->huella, a->huella, 32);
        mem_liberar(y);
        delete bd;
        if (!vuelta) {
            mal(d, n, TXT(NO_VUELVE_IGUAL_DE_LA_BASE_DE));
            break;
        }
        ok = true;
        snprintf(d, n, TXT(P_256_PARA_BYTES_CREADO_EN_MS),
                 WEB_IP, (unsigned)a->n_cert, (unsigned)ms);
    } while (false);
    mem_liberar(a);   // (las claves privadas se borran al soltarlas)
    mem_liberar(b);
    mem_liberar(x);
    mem_liberar(pem);
    return ok;
}

static bool t_drbg(char *d, size_t n)
{
    if (cripto_wifi_encendido() || cripto_drbg_armado()) return mal(d, n, TXT(EL_WI_FI_O_EL_GENERADOR_YA));
    if (!net_reservar()) return mal(d, n, TXT(EL_WI_FI_ESTA_OCUPADO_TIEMPO_U));
    bool armado = cripto_drbg_armar();
    cripto_aviso_wifi(true);   // como si la radio estuviese encendida (no se enciende nada)
    uint8_t a[64], b[64], c[16];
    bool da = armado && trng_llenar(a, sizeof(a)) && trng_llenar(b, sizeof(b)) && memcmp(a, b, sizeof(a)) != 0;
    cripto_drbg_desarmar();
    bool niega = !trng_llenar(c, sizeof(c));   // radio «encendida» y sin el generador: se niega (en la pantalla)
    cripto_aviso_wifi(false);
    bool vuelve = trng_llenar(c, sizeof(c));
    net_soltar();
    cripto_borrar(a, sizeof(a));
    cripto_borrar(b, sizeof(b));
    cripto_borrar(c, sizeof(c));
    if (!armado) return mal(d, n, TXT(NO_SE_PUDO_SEMBRAR_EL_GENERADOR));
    if (!da) return mal(d, n, TXT(CON_LA_RADIO_ENCENDIDA_NO_DA));
    if (!niega) return mal(d, n, TXT(CON_LA_RADIO_ENCENDIDA_Y_SIN_EL));
    if (!vuelve) return mal(d, n, TXT(AL_APAGAR_LA_RADIO_EL_TRNG_NO));
    if (cripto_drbg_armado()) return mal(d, n, TXT(EL_GENERADOR_SIGUE_ARMADO));
    snprintf(d, n, TXT(SEMBRADO_CON_EL_TRNG_ANTES_DE_LA));
    return true;
}

static bool t_preparar(char *d, size_t n)
{
    s_fallos_reales = auth_contadores().fallos;
    return ui_bd_prueba_preparar(d, n);
}

// mbedTLS reserva memoria otra vez como al arrancar (RAM interna) y funciona: un HMAC-SHA256, que reserva y suelta
// como el login. Fallo de la v0.7.0 y la v0.7.1: tras apagar Transferir con https, la siguiente reserva de mbedTLS
// se llamaba a sí misma sin fin y el T-Deck se reiniciaba. Si volviera, se reiniciaría AQUÍ y fallo_NNN.txt diría
// en qué prueba.
static bool mbedtls_como_al_arrancar(char *d, size_t n)
{
    void *g = mbedtls_calloc(1, 4096);
    bool interna = g && !esp_ptr_external_ram(g);
    mbedtls_free(g);
    if (!interna) return mal(d, n, TXT(LA_MEMORIA_DE_MBEDTLS_NO_HA));
    static const uint8_t K[] = "clave-falsa", M[] = "mensaje-falso";
    uint8_t mac[32];
    int r = mbedtls_md_hmac(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), K, sizeof(K) - 1, M, sizeof(M) - 1, mac);
    cripto_borrar(mac, sizeof(mac));
    if (r) return mal(d, n, TXT(TRAS_APAGAR_UN_HMAC_DE_MBEDTLS), (unsigned)-r);
    return true;
}

static bool t_encender(char *d, size_t n)
{
    if (!ui_transferir_prueba_encender(d, n, true)) return false;
    size_t k = strlen(d);
    if (!cripto_drbg_armado() || !cripto_wifi_encendido() || web_srv_estado() != SRV_ENCENDIDO || !net_ocupado())
        return mal(d, n, TXT(ENCENDIDO_A_MEDIAS_GENERADOR), cripto_drbg_armado(),
                   cripto_wifi_encendido(), (int)web_srv_estado());
    BaseDatos *bd = ui_bd_datos();
    if (!bd || bd->web_cert.vacio()) return mal(d, n, TXT(EL_CERTIFICADO_NO_SE_GUARDO_EN));
    void *g = mbedtls_calloc(1, 4096), *p = mbedtls_calloc(1, 64);
    bool psram = g && esp_ptr_external_ram(g), interna = p && !esp_ptr_external_ram(p);
    mbedtls_free(g);
    mbedtls_free(p);
    if (!psram || !interna) return mal(d, n, TXT(LA_MEMORIA_DE_MBEDTLS_NO_VA), psram);
    ui_transferir_prueba_huella(s_huella1);
    snprintf(s_clave1, sizeof(s_clave1), "%s", ui_transferir_prueba_clave());
    if (!lanzar_cliente(d, n, false)) return false;
    snprintf(d + k, n - k, TXT(BUFERES_GRANDES_DE_MBEDTLS_EN_LA));
    return true;
}

static bool t_pagina(char *d, size_t n)
{
    size_t nh = 0;
    const char *th = nullptr;
    const uint8_t *h = web_archivo_pagina("/", &nh, &th);
    if (!pedir(NO_T("GET"), "/", nullptr, false) || s_c->estado != 200) return mal(d, n, TXT(LA_PAGINA), que_paso());
    if (s_c->n_resp != nh || memcmp(s_c->resp, h, nh)) return mal(d, n, TXT(LA_PAGINA_NO_LLEGA_ENTERA));
    char v[200];
    static const char *const CAB[][2] = {{NO_T("Cache-Control"), "no-store"},
                                         {NO_T("X-Content-Type-Options"), "nosniff"},
                                         {NO_T("Referrer-Policy"), "no-referrer"},
                                         {NO_T("X-Frame-Options"), NO_T("DENY")},
                                         {NO_T("Content-Type"), NO_T("text/html; charset=utf-8")}};
    for (auto &c : CAB)
        if (!cabecera_de(s_c->cab, c[0], v, sizeof(v)) || strcmp(v, c[1])) return mal(d, n, TXT(FALTA_2), c[0], c[1]);
    if (!cabecera_de(s_c->cab, NO_T("Content-Security-Policy"), v, sizeof(v)) || strncmp(v, NO_T("default-src 'none'"), 18))
        return mal(d, n, TXT(FALTA_LA_POLITICA_DE_SEGURIDAD));
    if (!pedir(NO_T("GET"), "/app.js", nullptr, false) || s_c->estado != 200 || !cabecera_de(s_c->cab, NO_T("Cache-Control"), v, sizeof(v)) ||
        strcmp(v, "no-store"))
        return mal(d, n, NO_T("app.js: %s"), que_paso());
    if (!pedir(NO_T("GET"), "/nada", nullptr, false) || s_c->estado != 404) return mal(d, n, TXT(NADA_NO_DA_404), que_paso());
    snprintf(d, n, TXT(POR_HTTPS_CON_EL_CERTIFICADO),
             (unsigned)nh);
    return true;
}

static bool t_sin_sesion(char *d, size_t n)
{
    s_token[0] = 0;
    if (!pedir(NO_T("GET"), "/api/notas", nullptr, false) || s_c->estado != 401) return mal(d, n, TXT(SIN_CODIGO), que_paso());
    snprintf(s_token, sizeof(s_token), "00112233445566778899aabbccddeeff");
    bool ok = pedir(NO_T("GET"), "/api/notas") && s_c->estado == 401;
    s_token[0] = 0;
    if (!ok) return mal(d, n, TXT(CON_UN_CODIGO_INVENTADO), que_paso());
    if (!pedir(NO_T("POST"), "/api/nota", "{\"id\":0,\"t\":\"x\"}", false) || s_c->estado != 401)
        return mal(d, n, TXT(GUARDAR_SIN_ENTRAR), que_paso());
    snprintf(d, n, TXT(SIN_ENTRAR_NI_LEER_NI_GUARDAR));
    return true;
}

static bool t_mal(char *d, size_t n)
{
    ui_transferir_prueba_fallos(0);
    if (!pedir(NO_T("POST"), "/api/entrar", "{\"clave\":\"aaaa-bbbb-cccc-dddd\"}", false) || s_c->estado != 401 ||
        json_num("fallos") != 1)
        return mal(d, n, TXT(CONTRASENA_MAL), que_paso());
    if (!pedir(NO_T("POST"), "/api/entrar", "{\"clave\":\"aaaa-bbbb-cccc-dddd\"}", false) || s_c->estado != 429)
        return mal(d, n, TXT(NO_HACE_ESPERAR_TRAS_EL_FALLO), que_paso());
    if (ui_transferir_prueba_fallos_ahora() != 1) return mal(d, n, TXT(LA_ESPERA_CONTO_COMO_OTRO));
    if (auth_contadores().fallos != s_fallos_reales) return mal(d, n, TXT(HA_CAMBIADO_TU_CONTADOR_DE_LA));
    snprintf(d, n, TXT(N_401_CON_FALLOS_1_EL_SIGUIENTE),
             (unsigned)ui_transferir_prueba_espera_ms());
    return true;
}

static bool t_qr(char *d, size_t n)
{
    ui_transferir_prueba_fallos(0);
    char q[WEB_QR_TXT], q2[WEB_QR_TXT], b[64];
    if (!ui_transferir_prueba_qr(q, sizeof(q))) return mal(d, n, TXT(NO_HAY_CODIGO_QR));
    snprintf(b, sizeof(b), "{\"qr\":\"%s\"}", q);
    if (!entrar_con(b)) return cripto_borrar(b, sizeof(b)), mal(d, n, TXT(CON_EL_QR), que_paso());
    if (!pedir(NO_T("GET"), "/api/estado") || s_c->estado != 200 || json_num("notas") != 0)
        return cripto_borrar(b, sizeof(b)), mal(d, n, TXT(DENTRO_API_ESTADO), que_paso());
    char tok[WEB_SESION_TXT];
    memcpy(tok, s_token, sizeof(tok));
    bool otra = entrar_con(b);   // el mismo código, otra vez
    int e = s_c->estado;
    memcpy(s_token, tok, sizeof(tok));
    cripto_borrar(tok, sizeof(tok));
    cripto_borrar(b, sizeof(b));
    if (otra || e != 401) return mal(d, n, TXT(EL_CODIGO_QR_VALE_DOS_VECES), e);
    ui_transferir_prueba_fallos(0);
    if (!ui_transferir_prueba_qr(q2, sizeof(q2)) || !strcmp(q, q2)) return mal(d, n, TXT(LA_PANTALLA_NO_ENSENA_UN_CODIGO));
    cripto_borrar(q, sizeof(q));
    cripto_borrar(q2, sizeof(q2));
    snprintf(d, n, TXT(ENTRA_CON_EL_CODIGO_USADO_OTRA));
    return true;
}

static bool t_clave(char *d, size_t n)
{
    ui_transferir_prueba_fallos(0);
    char viejo[WEB_SESION_TXT];
    memcpy(viejo, s_token, sizeof(viejo));
    if (!entrar_con_clave()) return mal(d, n, TXT(CON_LA_CONTRASENA_WEB), que_paso());
    char nuevo[WEB_SESION_TXT];
    memcpy(nuevo, s_token, sizeof(nuevo));
    memcpy(s_token, viejo, sizeof(viejo));
    bool viejo_no = pedir(NO_T("GET"), "/api/estado") && s_c->estado == 401;
    memcpy(s_token, nuevo, sizeof(nuevo));
    cripto_borrar(viejo, sizeof(viejo));
    cripto_borrar(nuevo, sizeof(nuevo));
    if (!viejo_no) return mal(d, n, TXT(LA_SESION_DE_ANTES_SIGUE), que_paso());
    if (!pedir(NO_T("GET"), "/api/estado") || s_c->estado != 200) return mal(d, n, TXT(DENTRO), que_paso());
    if (ui_transferir_prueba_fallos_ahora() != 0) return mal(d, n, TXT(ENTRAR_BIEN_NO_PONE_LOS_FALLOS_A));
    snprintf(d, n, TXT(ENTRA_PBKDF2_EN_LA_TAREA_DE));
    return true;
}

static bool t_notas(char *d, size_t n)
{
    if (!pedir(NO_T("POST"), "/api/nota", NO_T("{\"id\":0,\"t\":\"Nota de prueba Ñandú\",\"x\":\"Texto secreto de prueba 7Q\",\"c\":2}")) ||
        s_c->estado != 200 || json_num("id") <= 0)
        return mal(d, n, TXT(CREAR_2), que_paso());
    long id = json_num("id");
    if (!pedir(NO_T("GET"), "/api/notas") || s_c->estado != 200 || !resp_tiene(NO_T("Nota de prueba Ñandú")) ||
        resp_tiene(NO_T("Texto secreto")))
        return mal(d, n, TXT(LA_LISTA), que_paso());
    char ruta[40], b[160];
    snprintf(ruta, sizeof(ruta), "/api/nota?id=%ld", id);
    if (!pedir(NO_T("GET"), ruta) || s_c->estado != 200 || !resp_tiene(NO_T("Texto secreto de prueba 7Q")))
        return mal(d, n, TXT(VER_2), que_paso());
    snprintf(b, sizeof(b), NO_T("{\"id\":%ld,\"t\":\"Nota cambiada\",\"x\":\"Otro texto 7Q\",\"c\":3}"), id);
    if (!pedir(NO_T("POST"), "/api/nota", b) || s_c->estado != 200) return mal(d, n, TXT(CAMBIAR_2), que_paso());
    BaseDatos *bd = ui_bd_datos();
    if (!bd || bd->notas.size() != 1 || strcmp(bd->notas[0].titulo.c(), NO_T("Nota cambiada")))
        return mal(d, n, TXT(EN_EL_T_DECK_NO_ESTA_LA_NOTA));
    bool tiene = true;
    if (!ui_bd_prueba_archivo_tiene(NO_T("Otro texto 7Q"), &tiene) || tiene)
        return mal(d, n, TXT(LA_NOTA_ESTA_SIN_CIFRAR_EN_LA));
    snprintf(b, sizeof(b), "{\"id\":%ld}", id);
    if (!pedir(NO_T("POST"), "/api/nota/borrar", b) || s_c->estado != 200 || ui_bd_datos()->notas.size() != 0)
        return mal(d, n, TXT(BORRAR_3), que_paso());
    if (!pedir(NO_T("POST"), "/api/nota", NO_T("{\"id\":0,\"t\":\"Se queda\",\"x\":\"Para después del reinicio\",\"c\":1}")) ||
        s_c->estado != 200)
        return mal(d, n, TXT(LA_NOTA_QUE_SE_QUEDA), que_paso());
    s_id_nota = (uint32_t)json_num("id");
    snprintf(d, n, TXT(CREAR_LISTA_SIN_EL_TEXTO_VER));
    return true;
}

static bool t_claves(char *d, size_t n)
{
    static const char C[] = "{\"id\":0,\"w\":\"https://ejemplo.com/login\",\"u\":\"ana@ejemplo.com\",\"p\":\"Clave-Falsa-123\","
                            "\"n\":\"\",\"o\":\"\"}";
    if (!pedir(NO_T("POST"), "/api/clave", C) || s_c->estado != 200 || json_num("id") <= 0)
        return mal(d, n, TXT(CREAR_2), que_paso());
    long id = json_num("id");
    if (!pedir(NO_T("POST"), "/api/clave", C) || s_c->estado != 409) return mal(d, n, TXT(REPETIDA_NO_DA_409), que_paso());
    if (!pedir(NO_T("GET"), "/api/claves") || s_c->estado != 200 || !resp_tiene("ana@ejemplo.com") || resp_tiene(NO_T("Clave-Falsa-123")))
        return mal(d, n, TXT(LA_LISTA_LLEVA_LA_CONTRASENA), que_paso());
    char ruta[40];
    snprintf(ruta, sizeof(ruta), "/api/clave?id=%ld", id);
    if (!pedir(NO_T("GET"), ruta) || s_c->estado != 200 || !resp_tiene(NO_T("Clave-Falsa-123"))) return mal(d, n, TXT(VER_2), que_paso());
    bool tiene = true;
    if (!ui_bd_prueba_archivo_tiene(NO_T("Clave-Falsa-123"), &tiene) || tiene)
        return mal(d, n, TXT(LA_CONTRASENA_ESTA_SIN_CIFRAR_EN));
    snprintf(d, n, TXT(CREAR_REPETIDA_409_LISTA_SIN));
    return true;
}

static bool t_archivos(char *d, size_t n)
{
    static const char CONT[] = NO_T("Línea uno del archivo de prueba 9Z\nLínea dos\n");
    static const char SUBIDA[] = NO_T("prueba ñ.txt\nLínea uno del archivo de prueba 9Z\nLínea dos\n");
    if (!pedir(NO_T("POST"), "/api/archivo", "malo.exe\nxx", true, "application/octet-stream") || s_c->estado != 400)
        return mal(d, n, TXT(ACEPTA_UN_EXE), que_paso());
    if (!pedir(NO_T("POST"), "/api/archivo", SUBIDA, true, "application/octet-stream") || s_c->estado != 200 || json_num("id") <= 0)
        return mal(d, n, TXT(SUBIR), que_paso());
    long id = json_num("id");
    BaseDatos *bd = ui_bd_datos();
    if (!bd || bd->archivos.size() != 1 || strcmp(bd->archivos[0].nombre.c(), NO_T("prueba ñ.txt")))
        return mal(d, n, TXT(NO_ESTA_EN_EL_INDICE));
    char ruta[SS_RUTA_MAX];
    snprintf(ruta, sizeof(ruta), "%s/archivos/%s.bva", ui_bd_carpeta(), bd->archivos[0].fid);
    size_t nb = 0;
    uint8_t *raw = ss_leer(ruta, &nb, 200000);
    if (!raw) return mal(d, n, TXT(NO_ESTA_EN_LA_TARJETA));
    bool claro = false;
    static const char *const BUSCAR[] = {NO_T("archivo de prueba 9Z"), NO_T("prueba ñ.txt")};
    for (const char *x : BUSCAR)
        for (size_t i = 0; i + strlen(x) <= nb && !claro; i++) claro = !memcmp(raw + i, x, strlen(x));
    free(raw);
    if (claro) return mal(d, n, TXT(EL_ARCHIVO_O_SU_NOMBRE_ESTA_SIN));
    if (!pedir(NO_T("GET"), "/api/archivos") || s_c->estado != 200 || !resp_tiene(NO_T("prueba ñ.txt")) || resp_tiene(bd->archivos[0].fid))
        return mal(d, n, TXT(LA_LISTA), que_paso());
    char r[40], v[300];
    snprintf(r, sizeof(r), "/api/archivo?id=%ld", id);
    if (!pedir(NO_T("GET"), r) || s_c->estado != 200 || s_c->n_resp != sizeof(CONT) - 1 || memcmp(s_c->resp, CONT, sizeof(CONT) - 1))
        return mal(d, n, TXT(BAJAR), que_paso());
    if (!cabecera_de(s_c->cab, NO_T("Content-Disposition"), v, sizeof(v)) || strncmp(v, "attachment;", 11) ||
        !strstr(v, "filename*=UTF-8''prueba%20%C3%B1.txt"))
        return mal(d, n, TXT(CONTENT_DISPOSITION), v);
    char b[40];
    snprintf(b, sizeof(b), "{\"id\":%ld}", id);
    if (!pedir(NO_T("POST"), "/api/archivo/borrar", b) || s_c->estado != 200) return mal(d, n, TXT(BORRAR_3), que_paso());
    if (ss_existe(ruta) || !ui_bd_datos()->archivos.empty()) return mal(d, n, TXT(BORRADO_PERO_SIGUE_EN_LA_TARJETA));
    snprintf(d, n, TXT(UN_EXE_NO_SUBIR_PRUEBA_N_TXT));
    return true;
}

static bool t_csv(char *d, size_t n)
{
    static const char CSV[] = NO_T("name,url,username,password,note\r\n"
                                   "Ejemplo,https://csv.ejemplo.org/,luis,Pw-Csv-Falsa-1,\r\n"
                                   "Otro,https://otro.ejemplo.net/entrar,marta,\"Pw,con,comas\",\"una nota\"\r\n");
    if (!pedir(NO_T("POST"), "/api/csv", CSV, true, "text/csv") || s_c->estado != 200 || json_num("nuevas") != 2)
        return mal(d, n, TXT(IMPORTAR_2), que_paso());
    BaseDatos *bd = ui_bd_datos();
    bool luis = false, marta = false;
    for (const Entrada &e : bd->entradas) {
        if (!strcmp(e.usuario.c(), "luis") && !strcmp(e.clave.c(), NO_T("Pw-Csv-Falsa-1"))) luis = true;
        if (!strcmp(e.usuario.c(), "marta") && !strcmp(e.clave.c(), NO_T("Pw,con,comas"))) marta = true;
    }
    if (!luis || !marta) return mal(d, n, TXT(NO_ESTAN_LAS_DOS_CONTRASENAS));
    bool tiene = true;
    if (!ui_bd_prueba_archivo_tiene(NO_T("Pw-Csv-Falsa-1"), &tiene) || tiene) return mal(d, n, TXT(SIN_CIFRAR_EN_LA_TARJETA));
    if (!pedir(NO_T("POST"), "/api/csv", CSV, true, "text/csv") || s_c->estado != 200 || json_num("nuevas") != 0 ||
        json_num("repetidas") != 2)
        return mal(d, n, TXT(IMPORTARLO_OTRA_VEZ_DUPLICA), que_paso());
    snprintf(d, n, TXT(N_2_NUEVAS_UNA_CON_COMAS_ENTRE));
    return true;
}

static bool t_grande(char *d, size_t n)
{
    // Como un navegador: 20 000 bytes (más de 16 KB), cuerpo incluido. El T-Deck contesta 413 sin guardarlos.
    // (Anunciarlos sin mandarlos no sirve: el servidor de ESP-IDF no mira la petición hasta que llega el primer
    // byte del cuerpo, y a los 10 s corta con un 408. Así falló en la v0.7.1.)
    const size_t N = 20000;
    char *b = (char *)mem_reservar(N);
    if (!b) return mal(d, n, TXT(SIN_MEMORIA_PARA_LA_PRUEBA_B_EN), (unsigned)N);
    memset(b, 'a', N);
    bool ok = pedir(NO_T("POST"), "/api/nota", b, true, "application/json", N) && s_c->estado == 413;
    if (s_c->hecho) mem_liberar(b);   // (si el navegador se quedó colgado, aún podría estar leyéndolo)
    if (!ok) return mal(d, n, TXT(NO_DA_413), que_paso());
    cli_cerrar();   // (el T-Deck pidió cerrar la conexión)
    if (!pedir(NO_T("GET"), "/api/estado") || s_c->estado != 200) return mal(d, n, TXT(DESPUES), que_paso());
    snprintf(d, n, TXT(MAS_DE_16_KB_413_SIN_GUARDARLO));
    return true;
}

static bool t_recargar(char *d, size_t n)
{
    if (!ui_bd_prueba_recargar(d, n)) return false;
    BaseDatos *bd = ui_bd_datos();
    if (!bd) return mal(d, n, TXT(LA_BOVEDA_DE_PRUEBA_NO_SE_ABRE));
    if (bd->notas.size() != 1 || strcmp(bd->notas[0].titulo.c(), NO_T("Se queda")) || bd->entradas.size() != 3 ||
        !bd->archivos.empty() || bd->web_cert.vacio())
        return mal(d, n, TXT(TRAS_EL_REINICIO_NOTAS),
                   (unsigned)bd->notas.size(), (unsigned)bd->entradas.size(), (unsigned)bd->archivos.size(),
                   bd->web_cert.vacio() ? TXT(NO_MINUSCULA) : TXT(SI));
    snprintf(d, n, TXT(N_1_NOTA_3_CONTRASENAS_Y_EL));
    return true;
}

static bool t_salir(char *d, size_t n)
{
    if (!pedir(NO_T("POST"), "/api/salir", "{}") || s_c->estado != 200) return mal(d, n, TXT(SALIR), que_paso());
    if (!pedir(NO_T("GET"), "/api/notas") || s_c->estado != 401) return mal(d, n, TXT(TRAS_SALIR_SIGUE_DENTRO), que_paso());
    ui_transferir_prueba_fallos(0);
    if (!entrar_con_clave() || !pedir(NO_T("GET"), "/api/estado") || s_c->estado != 200) return mal(d, n, TXT(VOLVER_A_ENTRAR), que_paso());
    ui_transferir_prueba_envejecer_sesion();
    if (!pedir(NO_T("GET"), "/api/notas") || s_c->estado != 401 || !resp_tiene("caducado"))
        return mal(d, n, TXT(LA_SESION_NO_CADUCA), que_paso());
    snprintf(d, n, TXT(SALIR_CIERRA_LA_SESION_5_MIN_SIN));
    return true;
}

static bool t_limite(char *d, size_t n)
{
    uint16_t lim = auth_config().limite_fallos;
    ui_transferir_prueba_fallos((uint16_t)(lim - 1));
    if (!pedir(NO_T("POST"), "/api/entrar", "{\"clave\":\"aaaa-bbbb-cccc-dddd\"}", false) || s_c->estado != 403)
        return mal(d, n, TXT(EL_FALLO_NO_DA_403), (unsigned)lim, que_paso());
    uint32_t t0 = millis();
    while (ui_transferir_activo() && millis() - t0 < 30000) {
        ui_transferir_prueba_paso();
        vTaskDelay(pdMS_TO_TICKS(5));
    }
    cli_cerrar();
    if (ui_transferir_activo()) return mal(d, n, TXT(TRANSFERIR_NO_SE_PARA));
    if (!ui_transferir_prueba_limite()) return mal(d, n, TXT(NO_AVISA_DE_QUE_SE_PASO_EL));
    if (!auth_sesion_abierta()) return mal(d, n, TXT(EN_LA_PRUEBA_HA_BLOQUEADO_TU_T));
    if (auth_contadores().fallos != s_fallos_reales) return mal(d, n, TXT(HA_CAMBIADO_TU_CONTADOR_DE_LA));
    if (cripto_wifi_encendido() || cripto_drbg_armado()) return mal(d, n, TXT(PARADO_PERO_LA_RADIO_O_EL));
    if (!mbedtls_como_al_arrancar(d, n)) return false;
    snprintf(d, n, TXT(FALLO_DE_403_Y_SE_PARA_DE_VERDAD),
             (unsigned)lim, (unsigned)lim);
    return true;
}

static bool t_otra_vez(char *d, size_t n)
{
    ui_transferir_prueba_fallos(0);
    if (!ui_transferir_prueba_encender(d, n, true)) return false;
    uint8_t h[32];
    ui_transferir_prueba_huella(h);
    bool misma = cripto_iguales(h, s_huella1, 32);
    bool otra_clave = strcmp(ui_transferir_prueba_clave(), s_clave1) != 0;
    if (!misma) return mal(d, n, TXT(EL_CERTIFICADO_GUARDADO_NO_SE));
    if (!otra_clave) return mal(d, n, TXT(LA_CONTRASENA_WEB_ES_LA_MISMA));
    if (!lanzar_cliente(d, n, false)) return false;
    if (!entrar_con_clave() || !pedir(NO_T("GET"), "/api/estado") || s_c->estado != 200 || json_num("claves") != 3)
        return mal(d, n, TXT(DENTRO_OTRA_VEZ), que_paso());
    snprintf(d, n, TXT(MISMA_HUELLA_CERTIFICADO_DE_LA));
    return true;
}

static bool t_bloquear(char *d, size_t n)
{
    ui_transferir_al_bloquear();   // lo mismo que hace el bloqueo (a mano o por tiempo) del T-Deck
    if (ui_transferir_prueba_sesion_abierta()) return mal(d, n, TXT(LA_SESION_WEB_SIGUE_ABIERTA));
    bool fuera = !pedir(NO_T("GET"), "/api/notas") || s_c->estado != 200;
    uint32_t t0 = millis();
    while (ui_transferir_activo() && millis() - t0 < 30000) {
        ui_transferir_prueba_paso();
        vTaskDelay(pdMS_TO_TICKS(5));
    }
    cli_cerrar();
    if (!fuera) return mal(d, n, TXT(TRAS_BLOQUEAR_EL_NAVEGADOR_SIGUE));
    if (ui_transferir_activo()) return mal(d, n, TXT(TRANSFERIR_NO_SE_APAGA_AL));
    snprintf(d, n, TXT(AL_BLOQUEAR_LA_SESION_SE_CIERRA), (unsigned)(millis() - t0));
    return true;
}


// --- http (lo de por defecto desde la v0.7.1) y lo que se ve en el T-Deck -----------------
// Pila libre mínima que se exige a las dos tareas de Transferir (bytes).
static const uint32_t PILA_MIN = 1024;

static bool t_pila_https(char *d, size_t n)
{
    // La sesión https que se acaba de apagar: lo que sobró de pila (se mide en la propia tarea).
    uint32_t c = web_srv_pila_control_min(), h = web_srv_pila_httpd_min();
    if (c < PILA_MIN) return mal(d, n, TXT(A_LA_TAREA_QUE_ENCIENDE_Y_APAGA), (unsigned)c);
    if (h < PILA_MIN) return mal(d, n, TXT(A_LA_QUE_ATIENDE_AL_NAVEGADOR), (unsigned)h);
    snprintf(d, n, TXT(SOBRAN_BYTES_DE_PILA_AL_ENCENDER), (unsigned)c, (unsigned)h);
    return true;
}

static bool t_modo(char *d, size_t n)
{
    if (ui_transferir_activo()) return mal(d, n, TXT(TRANSFERIR_SIGUE_ENCENDIDO));
    BaseDatos *bd = ui_bd_datos();
    if (!bd || bd->web_https != 0) return mal(d, n, TXT(LA_BOVEDA_DE_PRUEBA_NO_EMPIEZA));
    if (!ui_transferir_prueba_modo(true, d, n) || !ui_bd_prueba_recargar(d, n)) return false;
    bd = ui_bd_datos();
    if (!bd || bd->web_https != 1) return mal(d, n, TXT(HTTPS_NO_SIGUE_PUESTO_TRAS_EL));
    if (!ui_transferir_prueba_modo(false, d, n) || !ui_bd_prueba_recargar(d, n)) return false;
    bd = ui_bd_datos();
    if (!bd || bd->web_https != 0) return mal(d, n, TXT(HTTP_NO_SIGUE_PUESTO_TRAS_EL));
    snprintf(d, n, TXT(EMPIEZA_EN_HTTP_HTTPS_Y_HTTP_SE));
    return true;
}

static bool t_http_encender(char *d, size_t n)
{
    ui_transferir_prueba_fallos(0);
    if (!ui_transferir_prueba_encender(d, n, false)) return false;
    size_t k = strlen(d);
    if (!cripto_drbg_armado() || !cripto_wifi_encendido() || web_srv_estado() != SRV_ENCENDIDO || !net_ocupado())
        return mal(d, n, TXT(ENCENDIDO_A_MEDIAS_GENERADOR), cripto_drbg_armado(),
                   cripto_wifi_encendido(), (int)web_srv_estado());
    void *g = mbedtls_calloc(1, 4096);
    bool interna = g && !esp_ptr_external_ram(g);
    mbedtls_free(g);
    if (!interna) return mal(d, n, TXT(CON_HTTP_LA_MEMORIA_DE_MBEDTLS));
    if (!lanzar_cliente(d, n, true)) return false;
    snprintf(d + k, n - k, TXT(MBEDTLS_SIN_TOCAR));
    return true;
}

static bool t_http_pagina(char *d, size_t n)
{
    size_t nh = 0;
    const char *th = nullptr;
    const uint8_t *h = web_archivo_pagina("/", &nh, &th);
    if (!pedir(NO_T("GET"), "/", nullptr, false) || s_c->estado != 200) return mal(d, n, TXT(LA_PAGINA), que_paso());
    if (s_c->n_resp != nh || memcmp(s_c->resp, h, nh)) return mal(d, n, TXT(LA_PAGINA_NO_LLEGA_ENTERA));
    char v[200];
    if (!cabecera_de(s_c->cab, NO_T("Cache-Control"), v, sizeof(v)) || strcmp(v, "no-store")) return mal(d, n, TXT(FALTA_NO_STORE));
    if (!cabecera_de(s_c->cab, NO_T("Content-Security-Policy"), v, sizeof(v)) || strncmp(v, NO_T("default-src 'none'"), 18))
        return mal(d, n, TXT(FALTA_LA_POLITICA_DE_SEGURIDAD));
    if (!pedir(NO_T("GET"), "/api/notas", nullptr, false) || s_c->estado != 401) return mal(d, n, TXT(SIN_ENTRAR), que_paso());
    snprintf(d, n, TXT(POR_HTTP_PUERTO_80_BYTES_NO), (unsigned)nh);
    return true;
}

static bool t_http_entrar(char *d, size_t n)
{
    ui_transferir_prueba_fallos(0);
    char q[WEB_QR_TXT], b[64];
    if (!ui_transferir_prueba_qr(q, sizeof(q))) return mal(d, n, TXT(NO_HAY_CODIGO_QR));
    snprintf(b, sizeof(b), "{\"qr\":\"%s\"}", q);
    bool ok = entrar_con(b);
    cripto_borrar(b, sizeof(b));
    cripto_borrar(q, sizeof(q));
    if (!ok) return mal(d, n, TXT(CON_EL_QR), que_paso());
    if (!pedir(NO_T("GET"), "/api/estado") || s_c->estado != 200 || json_num("notas") != 1 || json_num("claves") != 3)
        return mal(d, n, TXT(DENTRO), que_paso());
    if (!entrar_con_clave() || !pedir(NO_T("GET"), "/api/estado") || s_c->estado != 200)
        return mal(d, n, TXT(CON_LA_CONTRASENA_WEB), que_paso());
    snprintf(d, n, TXT(ENTRA_CON_EL_QR_Y_CON_LA));
    return true;
}

// Los botones «Escribir por USB» de la pantalla de Transferir (6.5), con el ordenador de mentira.
static bool t_http_usb(char *d, size_t n)
{
    static const IdTexto QUE[] = {TX_USB_CLAVE_DEL_WI_FI, TX_USB_DIRECCION, TX_USB_CONTRASENA_WEB};
    uint16_t total = 0;
    for (uint8_t i = 0; i < 3; i++) {
        uint16_t r = 0, e = 0;
        bool intro = false;
        bool ok = ui_transferir_prueba_usb(i, &r, &e, &intro);
        if (!ok || intro || r != e || !e)
            return mal(d, n, TXT(BOTON_USB_DE_TRANSFERIR_MAL), texto_de(QUE[i]), (unsigned)r, (unsigned)e);
        total += r;
    }
    snprintf(d, n, TXT(BOTONES_USB_DE_TRANSFERIR_BIEN), (unsigned)total);
    return true;
}

// Entrar aprobando en el T-Deck (6.5): el navegador pide permiso, el T-Deck enseña el mismo número y responde.
static bool t_http_aprobar(char *d, size_t n)
{
    ui_transferir_prueba_fallos(0);
    bool ok = false;
    char num[8], pide[40], b[64], panel[120];
    do {
        if (!ui_transferir_prueba_aprobar(true)) {
            mal(d, n, TXT(TRANSFERIR_NO_ESTA_ENCENDIDO));
            break;
        }
        if (!pedir(NO_T("GET"), "/api/modo", nullptr, false) || s_c->estado != 200 || !resp_tiene("\"aprobar\":true")) {
            mal(d, n, TXT(APR_MODO_MAL), que_paso());
            break;
        }
        snprintf(b, sizeof(b), "{\"clave\":\"%s\"}", ui_transferir_prueba_clave());
        bool con_clave = pedir(NO_T("POST"), "/api/entrar", b, false) && s_c->estado == 200;
        cripto_borrar(b, sizeof(b));
        if (con_clave || ui_transferir_prueba_fallos_ahora() != 0) {
            mal(d, n, TXT(APR_ENTRA_CON_LA_CONTRASENA), que_paso());
            break;
        }
        // «No»: el navegador se entera y no entra.
        if (!pedir(NO_T("POST"), "/api/pedir", "{}", false) || s_c->estado != 200 || !json_txt("pide", pide, sizeof(pide)) ||
            !json_txt("numero", num, sizeof(num)) || strlen(num) != 4) {
            mal(d, n, TXT(APR_PEDIR_MAL), que_paso());
            break;
        }
        if (!ui_transferir_prueba_apr_panel(panel, sizeof(panel)) || !strstr(panel, num)) {
            mal(d, n, TXT(APR_EL_PANEL_NO_ENSENA_EL_NUMERO), num);
            break;
        }
        snprintf(b, sizeof(b), "{\"pide\":\"%s\"}", pide);
        if (!pedir(NO_T("POST"), "/api/pedido", b, false) || s_c->estado != 200 || !resp_tiene("\"espera\":true")) {
            mal(d, n, TXT(APR_NO_ESPERA), que_paso());
            break;
        }
        ui_transferir_prueba_apr_responder(false);
        if (!pedir(NO_T("POST"), "/api/pedido", b, false) || s_c->estado != 403 ||
            ui_transferir_prueba_apr_panel(panel, sizeof(panel))) {
            mal(d, n, TXT(APR_EL_NO_NO_LLEGA_2), que_paso());
            break;
        }
        // «Sí»: entra una sola vez.
        if (!pedir(NO_T("POST"), "/api/pedir", "{}", false) || s_c->estado != 200 || !json_txt("pide", pide, sizeof(pide))) {
            mal(d, n, TXT(APR_PEDIR_MAL), que_paso());
            break;
        }
        snprintf(b, sizeof(b), "{\"pide\":\"%s\"}", pide);
        ui_transferir_prueba_apr_responder(true);
        s_token[0] = 0;
        if (!pedir(NO_T("POST"), "/api/pedido", b, false) || s_c->estado != 200 || !json_txt("token", s_token, sizeof(s_token)) ||
            !pedir(NO_T("GET"), "/api/estado") || s_c->estado != 200) {
            mal(d, n, TXT(APR_EL_SI_NO_ABRE_LA_SESION), que_paso());
            break;
        }
        if (!pedir(NO_T("POST"), "/api/pedido", b, false) || s_c->estado != 409) {
            mal(d, n, TXT(APR_EL_SI_VALE_MAS_DE_UNA_VEZ));
            break;
        }
        ok = true;
    } while (false);
    cripto_borrar(pide, sizeof(pide));
    cripto_borrar(b, sizeof(b));
    // Como estaba: con la contraseña.
    if (!ui_transferir_prueba_aprobar(false) || (ok && !entrar_con_clave())) return ok ? mal(d, n, TXT(CON_LA_CONTRASENA_WEB), que_paso()) : false;
    if (ok) snprintf(d, n, TXT(APR_TDECK_TODO_BIEN), num);
    return ok;
}

// La línea del MANIFIESTO para un archivo: «<sha256> <bytes> carpeta_segura/<rel>\n».
static void linea_manifiesto(const uint8_t h[HASH_TAM], unsigned long t, const char *rel, char *linea, size_t nl)
{
    int k = 0;
    for (size_t i = 0; i < HASH_TAM; i++) k += snprintf(linea + k, nl - (size_t)k, "%02x", h[i]);
    snprintf(linea + k, nl - (size_t)k, " %lu %s%s\n", t, COPIA_PREFIJO, rel);
}

// ¿Lleva el MANIFIESTO la línea de 'rel' (relativa a la carpeta de la bóveda) con el SHA-256 y el tamaño de lo que
// llegó dentro del .tar? Con 'tarjeta', además, igual que el archivo de la tarjeta (solo para uno que no cambia
// durante la prueba: boveda.bvd se guarda justo al acabar la descarga, que lo hace esperar).
static bool manifiesto_cuadra(const char *man, const char *t, size_t nt, const char *rel, bool tarjeta)
{
    char nombre[100], linea[200];
    snprintf(nombre, sizeof(nombre), "%s%s", COPIA_PREFIJO, rel);
    const char *dat = nullptr;
    unsigned long tam = 0;
    for (size_t i = 0; i + 512 <= nt; i += 512) {
        if (memcmp(t + i + 257, "ustar", 6)) continue;
        unsigned long tm = strtoul(t + i + 124, nullptr, 8);
        if (!strcmp(t + i, nombre)) {
            dat = t + i + 512;
            tam = tm;
            if (i + 512 + tm > nt) return false;
            break;
        }
        i += (tm + 511) / 512 * 512;
    }
    uint8_t h[HASH_TAM];
    if (!dat || !sha256(dat, tam, h)) return false;
    linea_manifiesto(h, tam, rel, linea, sizeof(linea));
    if (!strstr(man, linea)) return false;
    if (!tarjeta) return true;
    char ruta[SS_RUTA_MAX];
    snprintf(ruta, sizeof(ruta), "%s/%s", ui_bd_carpeta(), rel);
    if (ss_tamano(ruta) != (long)tam) return false;
    uint8_t *b = (uint8_t *)mem_reservar(4096);
    Sha256Partes *sp = b ? sha256_partes_nuevo() : nullptr;
    SsArchivo *a = sp ? ss_abrir(ruta, SS_LEER) : nullptr;
    bool ok = a != nullptr;
    for (unsigned long pos = 0; ok && pos < tam;) {
        size_t q = tam - pos > 4096 ? 4096 : (size_t)(tam - pos);
        ok = ss_leer_en(a, pos, b, q) == q && sha256_partes_sumar(sp, b, q);
        pos += q;
    }
    ss_cerrar(a);
    uint8_t h2[HASH_TAM];
    ok = sha256_partes_acabar(sp, ok ? h2 : nullptr) && ok;
    mem_liberar(b);
    return ok && !memcmp(h, h2, HASH_TAM);
}

// ¿Lleva el .tar recibido alguna entrada que empiece por 'pref'?
static bool tar_lleva(const char *t, size_t nt, const char *pref)
{
    for (size_t i = 0; i + 512 <= nt; i += 512)
        if (!strncmp(t + i, pref, strlen(pref)) && !memcmp(t + i + 257, "ustar", 6)) return true;
    return false;
}

// Pide la copia y dice «Sí» en el T-Deck: el enlace de un solo uso en 'ruta'. false si algo no va.
static bool copia_aprobada(bool sin, char *ruta, size_t nr, char *d, size_t n)
{
    char pide[40], b[64], llave[40];
    bool ok = false;
    do {
        if (!pedir(NO_T("POST"), NO_T("/api/copia/pedir"), sin ? "{\"sin\":true}" : "{\"sin\":false}") ||
            s_c->estado != 200 || !json_txt("pide", pide, sizeof(pide))) {
            mal(d, n, TXT(APR_PEDIR_MAL), que_paso());
            break;
        }
        snprintf(b, sizeof(b), "{\"pide\":\"%s\"}", pide);
        ui_transferir_prueba_apr_responder(true);
        if (!pedir(NO_T("POST"), NO_T("/api/copia/pedido"), b) || s_c->estado != 200 ||
            !json_txt("descargar", llave, sizeof(llave)) || strlen(llave) != 32) {
            mal(d, n, TXT(COPIA_P_SIN_ENLACE), que_paso());
            break;
        }
        snprintf(ruta, nr, NO_T("/api/copia?d=%s"), llave);
        ok = true;
    } while (false);
    cripto_borrar(pide, sizeof(pide));
    cripto_borrar(b, sizeof(b));
    cripto_borrar(llave, sizeof(llave));
    return ok;
}

// Descargar copia de seguridad (7.6, V9): pedirla, el T-Deck pregunta («No» y «Sí»), el enlace vale una vez y el
// .tar llega entero (ustar, el MANIFIESTO al final con el SHA-256 de cada archivo y dos bloques de ceros).
#define COPIA_P_FIJO "prueba_copia.bin"
static bool t_http_copia(char *d, size_t n)
{
    char pide[40], num[8], b[64], panel[320], ruta[120], fijo[SS_RUTA_MAX];
    bool ok = false;
    // Un archivo falso, de más de un trozo, que nadie cambia (la bóveda de prueba no tiene cabecera de claves).
    snprintf(fijo, sizeof(fijo), "%s/%s", ui_bd_carpeta(), COPIA_P_FIJO);
    const size_t TAM_FIJO = 9001;
    uint8_t *f = (uint8_t *)mem_reservar(TAM_FIJO);
    for (size_t i = 0; f && i < TAM_FIJO; i++) f[i] = (uint8_t)(i * 31 + (i >> 8));
    bool puesto = f && ss_escribir_atomico(fijo, f, TAM_FIJO, nullptr, nullptr, 0);
    mem_liberar(f);
    if (!puesto) return mal(d, n, TXT(NO_SE_PUEDE_ESCRIBIR_EN_LA));
    do {
        // Un enlace inventado no vale, y sin la sesión no se puede pedir.
        if (!pedir(NO_T("GET"), NO_T("/api/copia?d=00112233445566778899aabbccddeeff"), nullptr, false) ||
            s_c->estado != 403) {
            mal(d, n, TXT(COPIA_P_ENLACE_INVENTADO), que_paso());
            break;
        }
        if (!pedir(NO_T("POST"), NO_T("/api/copia/pedir"), "{\"sin\":false}", false) || s_c->estado != 401) {
            mal(d, n, TXT(COPIA_P_SIN_SESION), que_paso());
            break;
        }
        // «No».
        if (!pedir(NO_T("POST"), NO_T("/api/copia/pedir"), "{\"sin\":false}") || s_c->estado != 200 ||
            !json_txt("pide", pide, sizeof(pide)) || !json_txt("numero", num, sizeof(num))) {
            mal(d, n, TXT(APR_PEDIR_MAL), que_paso());
            break;
        }
        if (!ui_transferir_prueba_apr_panel(panel, sizeof(panel)) || !strstr(panel, num)) {
            mal(d, n, TXT(APR_EL_PANEL_NO_ENSENA_EL_NUMERO), num);
            break;
        }
        snprintf(b, sizeof(b), "{\"pide\":\"%s\"}", pide);
        if (!pedir(NO_T("POST"), NO_T("/api/copia/pedido"), b) || s_c->estado != 200 || !resp_tiene("\"espera\":true")) {
            mal(d, n, TXT(APR_NO_ESPERA), que_paso());
            break;
        }
        ui_transferir_prueba_apr_responder(false);
        if (!pedir(NO_T("POST"), NO_T("/api/copia/pedido"), b) || s_c->estado != 403) {
            mal(d, n, TXT(APR_EL_NO_NO_LLEGA_2), que_paso());
            break;
        }
        // «Sí»: la copia completa.
        if (!copia_aprobada(false, ruta, sizeof(ruta), d, n)) break;
        if (!pedir(NO_T("GET"), ruta, nullptr, false) || s_c->estado != 200) {
            mal(d, n, TXT(COPIA_P_NO_LLEGA), que_paso());
            break;
        }
        const char *t = s_c->resp;
        size_t nt = s_c->n_resp;
        bool ceros = nt >= 2048 && nt % 512 == 0;
        for (size_t i = nt >= 1024 ? nt - 1024 : 0; ceros && i < nt; i++) ceros = t[i] == 0;
        if (!ceros || strncmp(t, COPIA_PREFIJO, strlen(COPIA_PREFIJO)) || memcmp(t + 257, "ustar", 6) ||
            !strstr(s_c->cab, NO_T("application/x-tar")) || !strstr(s_c->cab, NO_T(".tar"))) {
            mal(d, n, TXT(COPIA_P_NO_ES_UN_TAR), (unsigned)nt);
            break;
        }
        // El MANIFIESTO: la última entrada (la cabecera de 512 B va delante del texto).
        const char *man = nullptr;
        for (size_t i = 0; i + 512 <= nt; i += 512)
            if (!strcmp(t + i, COPIA_MANIFIESTO) && !memcmp(t + i + 257, "ustar", 6)) man = t + i + 512;
        const char *na = man ? strstr(man, NO_T("archivos ")) : nullptr;
        const char *malo = nullptr;
        if (!man || !na || strncmp(man, NO_T("BOVEDA-COPIA-DE-SEGURIDAD\n"), 26) || !strstr(man, NO_T("tipo completa")))
            malo = COPIA_MANIFIESTO;
        else if (!manifiesto_cuadra(man, t, nt, COPIA_P_FIJO, true)) malo = COPIA_P_FIJO;
        else if (!manifiesto_cuadra(man, t, nt, NO_T("boveda.bvd"), false)) malo = NO_T("boveda.bvd");
        if (malo) {
            mal(d, n, TXT(COPIA_P_MANIFIESTO_MAL), malo);
            break;
        }
        unsigned archivos = (unsigned)strtoul(na + 9, nullptr, 10);
        // El enlace ya no vale otra vez, y nada se queda «descargando».
        if (!pedir(NO_T("GET"), ruta, nullptr, false) || s_c->estado != 403 || ui_transferir_copia_en_marcha()) {
            mal(d, n, TXT(COPIA_P_ENLACE_DOS_VECES), que_paso());
            break;
        }
        // Sin grabaciones.
        if (!copia_aprobada(true, ruta, sizeof(ruta), d, n)) break;
        if (!pedir(NO_T("GET"), ruta, nullptr, false) || s_c->estado != 200 || !strstr(s_c->cab, NO_T("sin-grabaciones"))) {
            mal(d, n, TXT(COPIA_P_NO_LLEGA), que_paso());
            break;
        }
        if (tar_lleva(s_c->resp, s_c->n_resp, NO_T("carpeta_segura/grabaciones/")) ||
            tar_lleva(s_c->resp, s_c->n_resp, NO_T("carpeta_segura/rapidas/"))) {
            mal(d, n, TXT(COPIA_P_LLEVA_GRABACIONES));
            break;
        }
        snprintf(d, n, TXT(COPIA_P_BIEN), (unsigned)nt, archivos);
        ok = true;
    } while (false);
    cripto_borrar(ruta, sizeof(ruta));
    cripto_borrar(pide, sizeof(pide));
    cripto_borrar(b, sizeof(b));
    soltar_respuesta();
    ss_borrar(fijo);
    return ok;
}

// El servidor DHCP: una petición de dirección (DISCOVER) de un aparato inventado, desde el propio T-Deck. Tiene que
// contestar, y también con la respuesta directa (web_esp.cpp). Esa dirección se olvida al apagar.
static bool t_dhcp(char *d, size_t n)
{
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s < 0) return mal(d, n, TXT(AP_P_NO_CONTESTA), 1);
    const size_t TAM = 300;
    uint8_t *m = (uint8_t *)mem_reservar(TAM);
    bool enviado = false;
    uint32_t antes = web_srv_dhcp_directas(), t0 = millis();
    if (m) {
        static const uint8_t YO[6] = {0x02, 0xB0, 0xDA, 0x00, 0x00, 0x01};
        static const uint8_t OPC[] = {0x63, 0x82, 0x53, 0x63, 53, 1, 1, 255};   // DISCOVER
        memset(m, 0, TAM);
        m[0] = 1, m[1] = 1, m[2] = 6;
        m[4] = 0x42, m[5] = 0x56, m[6] = 0x44, m[7] = 0x41;
        m[10] = 0x80;   // (que conteste en difusión)
        memcpy(m + 28, YO, sizeof(YO));
        memcpy(m + 236, OPC, sizeof(OPC));
        struct sockaddr_in a;
        memset(&a, 0, sizeof(a));
        a.sin_family = AF_INET;
        a.sin_port = htons(67);
        a.sin_addr.s_addr = inet_addr(WEB_IP);
        enviado = sendto(s, m, TAM, 0, (struct sockaddr *)&a, sizeof(a)) == (int)TAM;
    }
    while (enviado && web_srv_dhcp_directas() == antes && millis() - t0 < 2000) delay(5);
    uint32_t t = millis() - t0;
    close(s);
    mem_liberar(m);
    if (!enviado) return mal(d, n, TXT(AP_P_NO_CONTESTA), 2);
    if (web_srv_dhcp_directas() == antes) return mal(d, n, TXT(AP_P_NO_CONTESTA), 3);
    snprintf(d, n, TXT(AP_P_BIEN), (unsigned)t);
    return true;
}

// ¿'a' y 'b' son el mismo texto sin contar los saltos de línea? (el lector quita los de donde parte un trozo)
static bool igual_sin_saltos(const char *a, size_t na, const char *b, size_t nb)
{
    size_t i = 0, j = 0;
    for (;;) {
        while (i < na && a[i] == '\n') i++;
        while (j < nb && b[j] == '\n') j++;
        if (i == na || j == nb) return i == na && j == nb;
        if (a[i++] != b[j++]) return false;
    }
}

static bool t_http_lector(char *d, size_t n)
{
    // Un texto con líneas cortas, vacías, una muy larga sin espacios (con eñes: 2 bytes cada una) y otra larga
    // con espacios. La primera línea de la subida es el nombre (así lo manda la página).
    const size_t MAX = 12000;
    char *t = (char *)mem_reservar(MAX);
    if (!t) return mal(d, n, TXT(NO_HAY_MEMORIA));
    size_t u = (size_t)snprintf(t, MAX, NO_T("Libro de prueba ñ.txt\n"));
    size_t ini = u;
    for (int i = 0; i < 100 && u < MAX - 200; i++)
        u += (size_t)snprintf(t + u, MAX - u, NO_T("Línea %d de la prueba del lector: «ñandú» y más texto.\n"), i);
    u += (size_t)snprintf(t + u, MAX - u, "\n\n");
    for (int i = 0; i < 300 && u < MAX - 200; i++) u += (size_t)snprintf(t + u, MAX - u, "ñ");
    u += (size_t)snprintf(t + u, MAX - u, "\n");
    for (int i = 0; i < 80 && u < MAX - 200; i++) u += (size_t)snprintf(t + u, MAX - u, "palabra%d ", i);
    u += (size_t)snprintf(t + u, MAX - u, NO_T("\nFinal sin salto de línea"));
    bool ok = false;
    long id = -1;
    char *v = nullptr;
    do {
        if (!pedir(NO_T("POST"), "/api/archivo", t, true, "application/octet-stream", u) || s_c->estado != 200 ||
            (id = json_num("id")) <= 0) {
            mal(d, n, TXT(SUBIR), que_paso());
            break;
        }
        char primero[BD_MAX_NOMBRE_ARCH * 4 + 1];
        size_t k = ui_transferir_prueba_lista(primero, sizeof(primero));
        if (k != 1 || strcmp(primero, NO_T("Libro de prueba ñ.txt"))) {
            mal(d, n, TXT(LA_LISTA_DEL_T_DECK_ARCHIVOS_EL), (unsigned)k, primero);
            break;
        }
        size_t nv = 0, mayor = 0;
        uint32_t trozos = 0;
        bool u8 = false;
        v = ui_transferir_prueba_ver((uint32_t)id, &nv, &trozos, &mayor, &u8);
        if (!v) {
            mal(d, n, TXT(EL_LECTOR_NO_LO_ABRE));
            break;
        }
        if (!igual_sin_saltos(t + ini, u - ini, v, nv)) {
            mal(d, n, TXT(EL_LECTOR_NO_ENSENA_EL_TEXTO));
            break;
        }
        if (!u8) {
            mal(d, n, TXT(UN_TROZO_PARTE_UNA_LETRA_EN_DOS));
            break;
        }
        if (mayor > TR_TROZO_VER || trozos < 10) {
            mal(d, n, TXT(TROZOS_RAROS_EL_MAYOR_DE_BYTES), (unsigned)trozos, (unsigned)mayor);
            break;
        }
        if (ui_transferir_prueba_cerrar_ver() != 0) {
            mal(d, n, TXT(AL_CERRAR_EL_LECTOR_EL_TEXTO));
            break;
        }
        char b[40];
        snprintf(b, sizeof(b), "{\"id\":%ld}", id);
        id = -1;
        if (!pedir(NO_T("POST"), "/api/archivo/borrar", b) || s_c->estado != 200) {
            mal(d, n, TXT(BORRAR_3), que_paso());
            break;
        }
        ok = true;
        snprintf(d, n, TXT(BYTES_EN_TROZOS_EL_MAYOR_BYTES),
                 (unsigned)(u - ini), (unsigned)trozos, (unsigned)mayor);
    } while (false);
    ui_transferir_prueba_cerrar_ver();
    mem_liberar(v);   // (se borran al soltarlos)
    mem_liberar(t);
    return ok;
}

// Un .txt subido por la web de verdad (el archivo de prueba de pruebas/escribir_txt/prueba_es.txt, como lo manda
// la página: el nombre, un salto de línea y el contenido) se escribe por USB desde el lector (6.5).
static bool t_http_txt(char *d, size_t n)
{
    static const char NOMBRE[] = NO_T("prueba_es.txt\n");
    size_t nn = strlen(NOMBRE), na = strlen(ARCHIVO_PRUEBA_ES);
    char *t = (char *)mem_reservar(nn + na + 1);
    if (!t) return mal(d, n, TXT(NO_HAY_MEMORIA));
    memcpy(t, NOMBRE, nn);
    memcpy(t + nn, ARCHIVO_PRUEBA_ES, na + 1);
    long id = -1;
    bool ok = pedir(NO_T("POST"), "/api/archivo", t, true, "application/octet-stream", nn + na) && s_c->estado == 200 &&
              (id = json_num("id")) > 0;
    mem_liberar(t);
    if (!ok) return mal(d, n, TXT(SUBIR), que_paso());
    ok = ui_transferir_prueba_txt((uint32_t)id, d, n);
    char b[40];
    snprintf(b, sizeof(b), "{\"id\":%ld}", id);
    if (!pedir(NO_T("POST"), "/api/archivo/borrar", b) || s_c->estado != 200) return mal(d, n, TXT(BORRAR_3), que_paso());
    return ok;
}

static bool t_apagar(char *d, size_t n)
{
    char a[64];
    bool apagado = ui_transferir_prueba_apagar(a, sizeof(a));
    parar_cliente();
    if (!apagado) return mal(d, n, "%s", a);
    if (s_cli_viva) return mal(d, n, TXT(EL_NAVEGADOR_DE_PRUEBA_NO));
    if (cripto_wifi_encendido()) return mal(d, n, TXT(LA_RADIO_SIGUE_ENCENDIDA));
    if (cripto_drbg_armado()) return mal(d, n, TXT(EL_GENERADOR_SIGUE_ARMADO_2));
    if (net_ocupado()) return mal(d, n, TXT(EL_WI_FI_SIGUE_RESERVADO));
    if (web_srv_estado() != SRV_APAGADO) return mal(d, n, TXT(EL_SERVIDOR_NO_ESTA_APAGADO));
    if (!mbedtls_como_al_arrancar(d, n)) return false;
    uint32_t antes = web_srv_interna_antes(), minimo = web_srv_interna_min();
    uint32_t ahora = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    if (minimo < 10000)
        return mal(d, n, TXT(RAM_INTERNA_LIBRE_ANTES_SOLO), (unsigned)antes,
                   (unsigned)minimo);
    uint32_t pc = web_srv_pila_control_min(), ph = web_srv_pila_httpd_min();
    if (pc && pc < PILA_MIN) return mal(d, n, TXT(A_LA_TAREA_QUE_ENCIENDE_Y_APAGA), (unsigned)pc);
    if (ph && ph < PILA_MIN) return mal(d, n, TXT(A_LA_QUE_ATIENDE_AL_NAVEGADOR_2), (unsigned)ph);
    snprintf(d, n, TXT(RADIO_GENERADOR_Y_SERVIDOR),
             (unsigned)antes, (unsigned)minimo, (unsigned)ahora);
    return true;
}

static bool t_devolver(char *d, size_t n)
{
    ui_transferir_prueba_limpiar();
    cripto_borrar(s_clave1, sizeof(s_clave1));
    if (auth_contadores().fallos != s_fallos_reales) return mal(d, n, TXT(HA_CAMBIADO_TU_CONTADOR_DE_LA));
    return ui_bd_prueba_devolver(d, n);
}

// Las de en medio solo si Transferir sigue encendido para la prueba (si se cortó, no se toca nada).
template <bool (*prueba)(char *, size_t)> static bool encendido(char *d, size_t n)
{
    if (!ui_transferir_activo() || !s_cli_viva) return mal(d, n, TXT(TRANSFERIR_NO_ESTA_ENCENDIDO));
    if (s_roto) return mal(d, n, TXT(EL_NAVEGADOR_DE_PRUEBA_SE_QUEDO));
    return prueba(d, n);
}

const Prueba PRUEBAS_WEB_EQUIPO[] = {
    {TX_CERTIFICADO_P_256_PARA_192_168_4, PR_LENTA, t_cert},
    {TX_GENERADOR_ALEATORIO_CON_LA_RADIO, 0, t_drbg},
    {TX_APARTAR_TUS_DATOS_Y_PREPARAR_LA, PR_CRITICA, t_preparar},
    {TX_ENCENDER_TRANSFERIR_WI_FI_PROPIO, PR_CRITICA, t_encender},
    {TX_LA_PAGINA_POR_HTTPS_Y_SIN_CACHE, 0, encendido<t_pagina>},
    {TX_SIN_ENTRAR_NADA_401, 0, encendido<t_sin_sesion>},
    {TX_CONTRASENA_WEB_MAL_CUENTA_Y_HACE, 0, encendido<t_mal>},
    {TX_CODIGO_QR_ENTRA_UNA_SOLA_VEZ, 0, encendido<t_qr>},
    {TX_CONTRASENA_WEB_BIEN, 0, encendido<t_clave>},
    {TX_NOTAS_DESDE_EL_NAVEGADOR, 0, encendido<t_notas>},
    {TX_CONTRASENAS_DESDE_EL_NAVEGADOR, 0, encendido<t_claves>},
    {TX_ARCHIVOS_SUBIR_BAJAR_Y_BORRAR, 0, encendido<t_archivos>},
    {TX_IMPORTAR_UN_CSV_DE_GOOGLE_FALSO, 0, encendido<t_csv>},
    {TX_DEMASIADO_GRANDE_413, 0, encendido<t_grande>},
    {TX_REINICIO_SIMULADO_TODO_SIGUE_AHI, 0, encendido<t_recargar>},
    {TX_SALIR_Y_SESION_CADUCADA, 0, encendido<t_salir>},
    {TX_LIMITE_DE_FALLOS_SE_PARA, 0, encendido<t_limite>},
    {TX_OTRA_VEZ_MISMA_HUELLA_CONTRASENA, 0, t_otra_vez},
    {TX_BLOQUEAR_EL_T_DECK_CIERRA_LA, 0, encendido<t_bloquear>},
    {TX_PILA_DE_LAS_TAREAS_DE_TRANSFERIR, 0, t_pila_https},
    {TX_CONFIGURACION_HTTP_O_HTTPS, 0, t_modo},
    {TX_ENCENDER_POR_HTTP_LO_DE_POR, PR_CRITICA, t_http_encender},
    {TX_LA_PAGINA_POR_HTTP, 0, encendido<t_http_pagina>},
    {TX_ENTRAR_POR_HTTP_CODIGO_QR_Y, 0, encendido<t_http_entrar>},
    {TX_BOTONES_ESCRIBIR_POR_USB_DE_TRANSFERIR, 0, encendido<t_http_usb>},
    {TX_ENTRAR_APROBANDO_EN_EL_TDECK_DE_VERDAD, 0, encendido<t_http_aprobar>},
    {TX_COPIA_P_NOMBRE, 0, encendido<t_http_copia>},
    {TX_ARCHIVOS_GUARDADOS_LISTA_Y, 0, encendido<t_http_lector>},
    {TX_UN_TXT_SUBIDO_POR_LA_WEB_SE_ESCRIBE, 0, encendido<t_http_txt>},
    {TX_AP_P_NOMBRE, 0, encendido<t_dhcp>},
    {TX_APAGAR_NO_QUEDA_NADA_ENCENDIDO, PR_SIEMPRE, t_apagar},
    {TX_DEVOLVER_TUS_DATOS_Y_BORRAR_LA, PR_SIEMPRE, t_devolver},
};
const size_t N_PRUEBAS_WEB_EQUIPO = sizeof(PRUEBAS_WEB_EQUIPO) / sizeof(PRUEBAS_WEB_EQUIPO[0]);
