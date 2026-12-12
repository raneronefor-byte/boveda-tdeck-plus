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
#include "auth.h"
#include "autoprueba.h"
#include "basedatos.h"
#include "crypto.h"
#include "mbedtls/md.h"
#include "mbedtls/platform.h"
#include "mbedtls/x509_crt.h"
#include "memoria.h"
#include "net.h"
#include "soc/soc_memory_types.h"
#include "storage_seguro.h"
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
        snprintf(c.error, sizeof(c.error), "sin conexión (socket, errno %d)", errno);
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
        snprintf(c.error, sizeof(c.error), "no conecta por http (errno %d)", errno);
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
        snprintf(c.error, sizeof(c.error), "sin memoria para la conexión");
        return false;
    }
    if (esp_tls_conn_new_sync(WEB_IP, (int)strlen(WEB_IP), 443, &cfg, s_tls) != 1) {
        int e = 0, f = 0;
        esp_tls_get_and_clear_last_error(s_tls->error_handle, &e, &f);
        snprintf(c.error, sizeof(c.error), "no conecta por HTTPS (mbedTLS -0x%04X, verificación 0x%X)", (unsigned)-e,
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

static bool cli_leer(Cliente &c, bool *cerrar)
{
    size_t k = 0;
    char *fin = nullptr;
    uint32_t t0 = millis();
    while (!fin) {
        if (k + 1 >= sizeof(c.cab)) return snprintf(c.error, sizeof(c.error), "cabeceras demasiado largas"), false;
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
        snprintf(c.error, sizeof(c.error), r == 0 ? "el T-Deck cerró la conexión" : "error al leer (%d)", (int)r);
        return false;
    }
    size_t ncab = (size_t)(fin - c.cab) + 4;
    int estado = 0;
    if (sscanf(c.cab, "HTTP/1.1 %d", &estado) != 1) return snprintf(c.error, sizeof(c.error), "respuesta rara"), false;
    char v[24];
    if (!cabecera_de(c.cab, "Content-Length", v, sizeof(v)))
        return snprintf(c.error, sizeof(c.error), "respuesta sin Content-Length"), false;
    long len = strtol(v, nullptr, 10);
    if (len < 0 || len > 600000) return snprintf(c.error, sizeof(c.error), "Content-Length raro"), false;
    *cerrar = cabecera_de(c.cab, "Connection", v, sizeof(v)) && !strcasecmp(v, "close");
    c.resp = (char *)mem_reservar((size_t)len + 1);
    if (!c.resp) return snprintf(c.error, sizeof(c.error), "sin memoria para la respuesta"), false;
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
        return snprintf(c.error, sizeof(c.error), "respuesta cortada"), false;
    }
    c.resp[len] = 0;
    c.n_resp = (size_t)len;
    c.estado = estado;
    return true;
}

static void cli_peticion(Cliente &c)
{
    char cab[400];
    int l = snprintf(cab, sizeof(cab), "%s %s HTTP/1.1\r\nHost: " WEB_IP "\r\n", c.metodo, c.ruta);
    if (c.con_token && s_token[0])
        l += snprintf(cab + l, sizeof(cab) - (size_t)l, "Authorization: Bearer %s\r\n", s_token);
    if (c.cuerpo || c.declarado >= 0)
        l += snprintf(cab + l, sizeof(cab) - (size_t)l, "Content-Type: %s\r\nContent-Length: %ld\r\n",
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
            snprintf(c.error, sizeof(c.error), "sin respuesta en 60 s");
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
    if (!s_c) return "sin navegador";
    if (!s_c->estado) snprintf(t, sizeof(t), "sin respuesta: %s", s_c->error);
    else snprintf(t, sizeof(t), "%d %.100s", s_c->estado, s_c->resp ? s_c->resp : "");
    return t;
}

static bool entrar_con(const char *cuerpo)
{
    s_token[0] = 0;
    if (!pedir("POST", "/api/entrar", cuerpo, false) || s_c->estado != 200) return false;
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
    if (!s_pem || !s_c) return mal(d, n, "no hay memoria para el navegador de prueba");
    if (habia) soltar_respuesta();   // (la última respuesta se borra al soltarla: puede llevar contraseñas de prueba)
    memset(s_c, 0, sizeof(*s_c));
    if (!http && !ui_transferir_prueba_cert_pem(s_pem, 2048)) return mal(d, n, "no sale el certificado en PEM");
    if (s_cli_viva) return true;
    s_cli_salir = false;
    s_cli_viva = true;
    // Núcleo 0 (la pantalla y el servidor van en el 1). 8 KB de pila: el saludo TLS va aquí.
    if (xTaskCreatePinnedToCore(tarea_cliente, "navegador", 8192, nullptr, 1, &s_cli_tarea, 0) != pdPASS) {
        s_cli_viva = false;
        return mal(d, n, "no se pudo lanzar el navegador de prueba (RAM interna)");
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
            mal(d, n, "no hay memoria");
            break;
        }
        uint32_t t0 = millis();
        if (!web_cert_crear(a)) {
            mal(d, n, "no se pudo crear el certificado");
            break;
        }
        ms = millis() - t0;
        if (!web_cert_crear(b)) {
            mal(d, n, "no se pudo crear el segundo");
            break;
        }
        if (cripto_iguales(a->huella, b->huella, 32) || cripto_iguales(a->clave, b->clave, 32)) {
            mal(d, n, "¡dos certificados iguales!");
            break;
        }
        memcpy(x, a, sizeof(CertWeb));   // el certificado de uno con la clave del otro
        memcpy(x->clave, b->clave, b->n_clave);
        x->n_clave = b->n_clave;
        if (web_cert_comprobar(x)) {
            mal(d, n, "acepta una clave que no es la de su certificado");
            break;
        }
        if (!web_cert_pem(*a, pem, 2048) || strncmp(pem, "-----BEGIN CERTIFICATE-----\n", 28)) {
            mal(d, n, "no sale en PEM");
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
            mal(d, n, "no se valida para " WEB_IP " (mbedTLS -0x%04X, 0x%X)", (unsigned)-r, (unsigned)flags);
            break;
        }
        if (r2 == 0) {
            mal(d, n, "¡se valida también para otra dirección!");
            break;
        }
        BaseDatos *bd = new BaseDatos();
        CertWeb *y = (CertWeb *)mem_reservar(sizeof(CertWeb));
        bool vuelta = bd && y && web_cert_a_bd(*a, *bd) && web_cert_de_bd(*bd, y) && cripto_iguales(y->huella, a->huella, 32);
        mem_liberar(y);
        delete bd;
        if (!vuelta) {
            mal(d, n, "no vuelve igual de la base de datos (base64)");
            break;
        }
        ok = true;
        snprintf(d, n, "P-256 para " WEB_IP " (%u bytes; creado en %u ms); dos distintos; se valida solo y no "
                       "vale para otra dirección",
                 (unsigned)a->n_cert, (unsigned)ms);
    } while (false);
    mem_liberar(a);   // (las claves privadas se borran al soltarlas)
    mem_liberar(b);
    mem_liberar(x);
    mem_liberar(pem);
    return ok;
}

static bool t_drbg(char *d, size_t n)
{
    if (cripto_wifi_encendido() || cripto_drbg_armado()) return mal(d, n, "el Wi-Fi o el generador ya estaban encendidos");
    if (!net_reservar()) return mal(d, n, "el Wi-Fi está ocupado (tiempo u hora): repite en un momento");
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
    if (!armado) return mal(d, n, "no se pudo sembrar el generador con el TRNG");
    if (!da) return mal(d, n, "con la radio encendida no da bytes (o da dos veces lo mismo)");
    if (!niega) return mal(d, n, "¡con la radio encendida y sin el generador sigue dando bytes!");
    if (!vuelve) return mal(d, n, "al apagar la radio, el TRNG no vuelve");
    if (cripto_drbg_armado()) return mal(d, n, "el generador sigue armado");
    snprintf(d, n, "sembrado con el TRNG antes de la radio; con ella encendida da bytes nuevos; desarmado, se niega; "
                   "después vuelve el TRNG");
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
    if (!interna) return mal(d, n, "la memoria de mbedTLS no ha vuelto a la RAM interna");
    static const uint8_t K[] = "clave-falsa", M[] = "mensaje-falso";
    uint8_t mac[32];
    int r = mbedtls_md_hmac(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), K, sizeof(K) - 1, M, sizeof(M) - 1, mac);
    cripto_borrar(mac, sizeof(mac));
    if (r) return mal(d, n, "tras apagar, un HMAC de mbedTLS falla (mbedTLS -0x%04X)", (unsigned)-r);
    return true;
}

static bool t_encender(char *d, size_t n)
{
    if (!ui_transferir_prueba_encender(d, n, true)) return false;
    size_t k = strlen(d);
    if (!cripto_drbg_armado() || !cripto_wifi_encendido() || web_srv_estado() != SRV_ENCENDIDO || !net_ocupado())
        return mal(d, n, "encendido a medias (generador %d, radio %d, servidor %d)", cripto_drbg_armado(),
                   cripto_wifi_encendido(), (int)web_srv_estado());
    BaseDatos *bd = ui_bd_datos();
    if (!bd || bd->web_cert.vacio()) return mal(d, n, "el certificado no se guardó en la bóveda (de prueba)");
    void *g = mbedtls_calloc(1, 4096), *p = mbedtls_calloc(1, 64);
    bool psram = g && esp_ptr_external_ram(g), interna = p && !esp_ptr_external_ram(p);
    mbedtls_free(g);
    mbedtls_free(p);
    if (!psram || !interna) return mal(d, n, "la memoria de mbedTLS no va donde debe (grandes a la PSRAM: %d)", psram);
    ui_transferir_prueba_huella(s_huella1);
    snprintf(s_clave1, sizeof(s_clave1), "%s", ui_transferir_prueba_clave());
    if (!lanzar_cliente(d, n, false)) return false;
    snprintf(d + k, n - k, "; búferes grandes de mbedTLS en la PSRAM");
    return true;
}

static bool t_pagina(char *d, size_t n)
{
    size_t nh = 0;
    const char *th = nullptr;
    const uint8_t *h = web_archivo_pagina("/", &nh, &th);
    if (!pedir("GET", "/", nullptr, false) || s_c->estado != 200) return mal(d, n, "la página: %s", que_paso());
    if (s_c->n_resp != nh || memcmp(s_c->resp, h, nh)) return mal(d, n, "la página no llega entera");
    char v[200];
    static const char *const CAB[][2] = {{"Cache-Control", "no-store"},
                                         {"X-Content-Type-Options", "nosniff"},
                                         {"Referrer-Policy", "no-referrer"},
                                         {"X-Frame-Options", "DENY"},
                                         {"Content-Type", "text/html; charset=utf-8"}};
    for (auto &c : CAB)
        if (!cabecera_de(s_c->cab, c[0], v, sizeof(v)) || strcmp(v, c[1])) return mal(d, n, "falta %s: %s", c[0], c[1]);
    if (!cabecera_de(s_c->cab, "Content-Security-Policy", v, sizeof(v)) || strncmp(v, "default-src 'none'", 18))
        return mal(d, n, "falta la política de seguridad (CSP)");
    if (!pedir("GET", "/app.js", nullptr, false) || s_c->estado != 200 || !cabecera_de(s_c->cab, "Cache-Control", v, sizeof(v)) ||
        strcmp(v, "no-store"))
        return mal(d, n, "app.js: %s", que_paso());
    if (!pedir("GET", "/nada", nullptr, false) || s_c->estado != 404) return mal(d, n, "/nada no da 404: %s", que_paso());
    snprintf(d, n, "por HTTPS con el certificado validado; %u bytes; no-store, CSP, nosniff, sin Referer, sin marcos",
             (unsigned)nh);
    return true;
}

static bool t_sin_sesion(char *d, size_t n)
{
    s_token[0] = 0;
    if (!pedir("GET", "/api/notas", nullptr, false) || s_c->estado != 401) return mal(d, n, "sin código: %s", que_paso());
    snprintf(s_token, sizeof(s_token), "00112233445566778899aabbccddeeff");
    bool ok = pedir("GET", "/api/notas") && s_c->estado == 401;
    s_token[0] = 0;
    if (!ok) return mal(d, n, "con un código inventado: %s", que_paso());
    if (!pedir("POST", "/api/nota", "{\"id\":0,\"t\":\"x\"}", false) || s_c->estado != 401)
        return mal(d, n, "guardar sin entrar: %s", que_paso());
    snprintf(d, n, "sin entrar, ni leer ni guardar: 401");
    return true;
}

static bool t_mal(char *d, size_t n)
{
    ui_transferir_prueba_fallos(0);
    if (!pedir("POST", "/api/entrar", "{\"clave\":\"aaaa-bbbb-cccc-dddd\"}", false) || s_c->estado != 401 ||
        json_num("fallos") != 1)
        return mal(d, n, "contraseña mal: %s", que_paso());
    if (!pedir("POST", "/api/entrar", "{\"clave\":\"aaaa-bbbb-cccc-dddd\"}", false) || s_c->estado != 429)
        return mal(d, n, "no hace esperar tras el fallo: %s", que_paso());
    if (ui_transferir_prueba_fallos_ahora() != 1) return mal(d, n, "la espera contó como otro intento");
    if (auth_contadores().fallos != s_fallos_reales) return mal(d, n, "¡ha cambiado tu contador de la NVS!");
    snprintf(d, n, "401 con «fallos: 1»; el siguiente intento, 429 (espera %u ms); tu contador no cambia",
             (unsigned)ui_transferir_prueba_espera_ms());
    return true;
}

static bool t_qr(char *d, size_t n)
{
    ui_transferir_prueba_fallos(0);
    char q[WEB_QR_TXT], q2[WEB_QR_TXT], b[64];
    if (!ui_transferir_prueba_qr(q, sizeof(q))) return mal(d, n, "no hay código QR");
    snprintf(b, sizeof(b), "{\"qr\":\"%s\"}", q);
    if (!entrar_con(b)) return cripto_borrar(b, sizeof(b)), mal(d, n, "con el QR: %s", que_paso());
    if (!pedir("GET", "/api/estado") || s_c->estado != 200 || json_num("notas") != 0)
        return cripto_borrar(b, sizeof(b)), mal(d, n, "dentro, /api/estado: %s", que_paso());
    char tok[WEB_SESION_TXT];
    memcpy(tok, s_token, sizeof(tok));
    bool otra = entrar_con(b);   // el mismo código, otra vez
    int e = s_c->estado;
    memcpy(s_token, tok, sizeof(tok));
    cripto_borrar(tok, sizeof(tok));
    cripto_borrar(b, sizeof(b));
    if (otra || e != 401) return mal(d, n, "¡el código QR vale dos veces! (%d)", e);
    ui_transferir_prueba_fallos(0);
    if (!ui_transferir_prueba_qr(q2, sizeof(q2)) || !strcmp(q, q2)) return mal(d, n, "la pantalla no enseña un código nuevo");
    cripto_borrar(q, sizeof(q));
    cripto_borrar(q2, sizeof(q2));
    snprintf(d, n, "entra con el código; usado otra vez, 401; en la pantalla sale uno nuevo");
    return true;
}

static bool t_clave(char *d, size_t n)
{
    ui_transferir_prueba_fallos(0);
    char viejo[WEB_SESION_TXT];
    memcpy(viejo, s_token, sizeof(viejo));
    if (!entrar_con_clave()) return mal(d, n, "con la contraseña web: %s", que_paso());
    char nuevo[WEB_SESION_TXT];
    memcpy(nuevo, s_token, sizeof(nuevo));
    memcpy(s_token, viejo, sizeof(viejo));
    bool viejo_no = pedir("GET", "/api/estado") && s_c->estado == 401;
    memcpy(s_token, nuevo, sizeof(nuevo));
    cripto_borrar(viejo, sizeof(viejo));
    cripto_borrar(nuevo, sizeof(nuevo));
    if (!viejo_no) return mal(d, n, "la sesión de antes sigue valiendo: %s", que_paso());
    if (!pedir("GET", "/api/estado") || s_c->estado != 200) return mal(d, n, "dentro: %s", que_paso());
    if (ui_transferir_prueba_fallos_ahora() != 0) return mal(d, n, "entrar bien no pone los fallos a 0");
    snprintf(d, n, "entra (PBKDF2 en la tarea de fondo); una sesión a la vez: la de antes ya no vale");
    return true;
}

static bool t_notas(char *d, size_t n)
{
    if (!pedir("POST", "/api/nota", "{\"id\":0,\"t\":\"Nota de prueba Ñandú\",\"x\":\"Texto secreto de prueba 7Q\",\"c\":2}") ||
        s_c->estado != 200 || json_num("id") <= 0)
        return mal(d, n, "crear: %s", que_paso());
    long id = json_num("id");
    if (!pedir("GET", "/api/notas") || s_c->estado != 200 || !resp_tiene("Nota de prueba Ñandú") ||
        resp_tiene("Texto secreto"))
        return mal(d, n, "la lista: %s", que_paso());
    char ruta[40], b[160];
    snprintf(ruta, sizeof(ruta), "/api/nota?id=%ld", id);
    if (!pedir("GET", ruta) || s_c->estado != 200 || !resp_tiene("Texto secreto de prueba 7Q"))
        return mal(d, n, "ver: %s", que_paso());
    snprintf(b, sizeof(b), "{\"id\":%ld,\"t\":\"Nota cambiada\",\"x\":\"Otro texto 7Q\",\"c\":3}", id);
    if (!pedir("POST", "/api/nota", b) || s_c->estado != 200) return mal(d, n, "cambiar: %s", que_paso());
    BaseDatos *bd = ui_bd_datos();
    if (!bd || bd->notas.size() != 1 || strcmp(bd->notas[0].titulo.c(), "Nota cambiada"))
        return mal(d, n, "en el T-Deck no está la nota cambiada");
    bool tiene = true;
    if (!ui_bd_prueba_archivo_tiene("Otro texto 7Q", &tiene) || tiene)
        return mal(d, n, "¡la nota está sin cifrar en la tarjeta (o no se puede leer)!");
    snprintf(b, sizeof(b), "{\"id\":%ld}", id);
    if (!pedir("POST", "/api/nota/borrar", b) || s_c->estado != 200 || ui_bd_datos()->notas.size() != 0)
        return mal(d, n, "borrar: %s", que_paso());
    if (!pedir("POST", "/api/nota", "{\"id\":0,\"t\":\"Se queda\",\"x\":\"Para después del reinicio\",\"c\":1}") ||
        s_c->estado != 200)
        return mal(d, n, "la nota que se queda: %s", que_paso());
    s_id_nota = (uint32_t)json_num("id");
    snprintf(d, n, "crear, lista (sin el texto), ver, cambiar y borrar; guardado cifrado en la tarjeta");
    return true;
}

static bool t_claves(char *d, size_t n)
{
    static const char C[] = "{\"id\":0,\"w\":\"https://ejemplo.com/login\",\"u\":\"ana@ejemplo.com\",\"p\":\"Clave-Falsa-123\","
                            "\"n\":\"\",\"o\":\"\"}";
    if (!pedir("POST", "/api/clave", C) || s_c->estado != 200 || json_num("id") <= 0)
        return mal(d, n, "crear: %s", que_paso());
    long id = json_num("id");
    if (!pedir("POST", "/api/clave", C) || s_c->estado != 409) return mal(d, n, "repetida no da 409: %s", que_paso());
    if (!pedir("GET", "/api/claves") || s_c->estado != 200 || !resp_tiene("ana@ejemplo.com") || resp_tiene("Clave-Falsa-123"))
        return mal(d, n, "la lista (¿lleva la contraseña?): %s", que_paso());
    char ruta[40];
    snprintf(ruta, sizeof(ruta), "/api/clave?id=%ld", id);
    if (!pedir("GET", ruta) || s_c->estado != 200 || !resp_tiene("Clave-Falsa-123")) return mal(d, n, "ver: %s", que_paso());
    bool tiene = true;
    if (!ui_bd_prueba_archivo_tiene("Clave-Falsa-123", &tiene) || tiene)
        return mal(d, n, "¡la contraseña está sin cifrar en la tarjeta (o no se puede leer)!");
    snprintf(d, n, "crear, repetida (409), lista SIN contraseñas y ver; cifrada en la tarjeta");
    return true;
}

static bool t_archivos(char *d, size_t n)
{
    static const char CONT[] = "Línea uno del archivo de prueba 9Z\nLínea dos\n";
    static const char SUBIDA[] = "prueba ñ.txt\nLínea uno del archivo de prueba 9Z\nLínea dos\n";
    if (!pedir("POST", "/api/archivo", "malo.exe\nxx", true, "application/octet-stream") || s_c->estado != 400)
        return mal(d, n, "acepta un .exe: %s", que_paso());
    if (!pedir("POST", "/api/archivo", SUBIDA, true, "application/octet-stream") || s_c->estado != 200 || json_num("id") <= 0)
        return mal(d, n, "subir: %s", que_paso());
    long id = json_num("id");
    BaseDatos *bd = ui_bd_datos();
    if (!bd || bd->archivos.size() != 1 || strcmp(bd->archivos[0].nombre.c(), "prueba ñ.txt"))
        return mal(d, n, "no está en el índice");
    char ruta[SS_RUTA_MAX];
    snprintf(ruta, sizeof(ruta), "%s/archivos/%s.bva", ui_bd_carpeta(), bd->archivos[0].fid);
    size_t nb = 0;
    uint8_t *raw = ss_leer(ruta, &nb, 200000);
    if (!raw) return mal(d, n, "no está en la tarjeta");
    bool claro = false;
    static const char *const BUSCAR[] = {"archivo de prueba 9Z", "prueba ñ.txt"};
    for (const char *x : BUSCAR)
        for (size_t i = 0; i + strlen(x) <= nb && !claro; i++) claro = !memcmp(raw + i, x, strlen(x));
    free(raw);
    if (claro) return mal(d, n, "¡el archivo (o su nombre) está sin cifrar en la tarjeta!");
    if (!pedir("GET", "/api/archivos") || s_c->estado != 200 || !resp_tiene("prueba ñ.txt") || resp_tiene(bd->archivos[0].fid))
        return mal(d, n, "la lista: %s", que_paso());
    char r[40], v[300];
    snprintf(r, sizeof(r), "/api/archivo?id=%ld", id);
    if (!pedir("GET", r) || s_c->estado != 200 || s_c->n_resp != sizeof(CONT) - 1 || memcmp(s_c->resp, CONT, sizeof(CONT) - 1))
        return mal(d, n, "bajar: %s", que_paso());
    if (!cabecera_de(s_c->cab, "Content-Disposition", v, sizeof(v)) || strncmp(v, "attachment;", 11) ||
        !strstr(v, "filename*=UTF-8''prueba%20%C3%B1.txt"))
        return mal(d, n, "Content-Disposition: %s", v);
    char b[40];
    snprintf(b, sizeof(b), "{\"id\":%ld}", id);
    if (!pedir("POST", "/api/archivo/borrar", b) || s_c->estado != 200) return mal(d, n, "borrar: %s", que_paso());
    if (ss_existe(ruta) || !ui_bd_datos()->archivos.empty()) return mal(d, n, "borrado, pero sigue en la tarjeta o en el índice");
    snprintf(d, n, "un .exe no; subir «prueba ñ.txt», cifrado con un nombre al azar; bajarlo igual; borrarlo de la tarjeta");
    return true;
}

static bool t_csv(char *d, size_t n)
{
    static const char CSV[] = "name,url,username,password,note\r\n"
                              "Ejemplo,https://csv.ejemplo.org/,luis,Pw-Csv-Falsa-1,\r\n"
                              "Otro,https://otro.ejemplo.net/entrar,marta,\"Pw,con,comas\",\"una nota\"\r\n";
    if (!pedir("POST", "/api/csv", CSV, true, "text/csv") || s_c->estado != 200 || json_num("nuevas") != 2)
        return mal(d, n, "importar: %s", que_paso());
    BaseDatos *bd = ui_bd_datos();
    bool luis = false, marta = false;
    for (const Entrada &e : bd->entradas) {
        if (!strcmp(e.usuario.c(), "luis") && !strcmp(e.clave.c(), "Pw-Csv-Falsa-1")) luis = true;
        if (!strcmp(e.usuario.c(), "marta") && !strcmp(e.clave.c(), "Pw,con,comas")) marta = true;
    }
    if (!luis || !marta) return mal(d, n, "no están las dos contraseñas importadas");
    bool tiene = true;
    if (!ui_bd_prueba_archivo_tiene("Pw-Csv-Falsa-1", &tiene) || tiene) return mal(d, n, "¡sin cifrar en la tarjeta!");
    if (!pedir("POST", "/api/csv", CSV, true, "text/csv") || s_c->estado != 200 || json_num("nuevas") != 0 ||
        json_num("repetidas") != 2)
        return mal(d, n, "importarlo otra vez duplica: %s", que_paso());
    snprintf(d, n, "2 nuevas (una con comas entre comillas); otra vez, 0 nuevas y 2 repetidas; cifradas en la tarjeta");
    return true;
}

static bool t_grande(char *d, size_t n)
{
    // Como un navegador: 20 000 bytes (más de 16 KB), cuerpo incluido. El T-Deck contesta 413 sin guardarlos.
    // (Anunciarlos sin mandarlos no sirve: el servidor de ESP-IDF no mira la petición hasta que llega el primer
    // byte del cuerpo, y a los 10 s corta con un 408. Así falló en la v0.7.1.)
    const size_t N = 20000;
    char *b = (char *)mem_reservar(N);
    if (!b) return mal(d, n, "sin memoria para la prueba (%u B en la PSRAM)", (unsigned)N);
    memset(b, 'a', N);
    bool ok = pedir("POST", "/api/nota", b, true, "application/json", N) && s_c->estado == 413;
    if (s_c->hecho) mem_liberar(b);   // (si el navegador se quedó colgado, aún podría estar leyéndolo)
    if (!ok) return mal(d, n, "no da 413: %s", que_paso());
    cli_cerrar();   // (el T-Deck pidió cerrar la conexión)
    if (!pedir("GET", "/api/estado") || s_c->estado != 200) return mal(d, n, "después: %s", que_paso());
    snprintf(d, n, "más de 16 KB: 413 sin guardarlo; después sigue funcionando");
    return true;
}

static bool t_recargar(char *d, size_t n)
{
    if (!ui_bd_prueba_recargar(d, n)) return false;
    BaseDatos *bd = ui_bd_datos();
    if (!bd) return mal(d, n, "la bóveda de prueba no se abre");
    if (bd->notas.size() != 1 || strcmp(bd->notas[0].titulo.c(), "Se queda") || bd->entradas.size() != 3 ||
        !bd->archivos.empty() || bd->web_cert.vacio())
        return mal(d, n, "tras el reinicio: %u notas, %u contraseñas, %u archivos, certificado %s",
                   (unsigned)bd->notas.size(), (unsigned)bd->entradas.size(), (unsigned)bd->archivos.size(),
                   bd->web_cert.vacio() ? "no" : "sí");
    snprintf(d, n, "1 nota, 3 contraseñas y el certificado siguen ahí, leídos de la tarjeta");
    return true;
}

static bool t_salir(char *d, size_t n)
{
    if (!pedir("POST", "/api/salir", "{}") || s_c->estado != 200) return mal(d, n, "salir: %s", que_paso());
    if (!pedir("GET", "/api/notas") || s_c->estado != 401) return mal(d, n, "tras salir sigue dentro: %s", que_paso());
    ui_transferir_prueba_fallos(0);
    if (!entrar_con_clave() || !pedir("GET", "/api/estado") || s_c->estado != 200) return mal(d, n, "volver a entrar: %s", que_paso());
    ui_transferir_prueba_envejecer_sesion();
    if (!pedir("GET", "/api/notas") || s_c->estado != 401 || !resp_tiene("caducado"))
        return mal(d, n, "la sesión no caduca: %s", que_paso());
    snprintf(d, n, "salir cierra la sesión; 5 min sin usarla, caduca");
    return true;
}

static bool t_limite(char *d, size_t n)
{
    uint16_t lim = auth_config().limite_fallos;
    ui_transferir_prueba_fallos((uint16_t)(lim - 1));
    if (!pedir("POST", "/api/entrar", "{\"clave\":\"aaaa-bbbb-cccc-dddd\"}", false) || s_c->estado != 403)
        return mal(d, n, "el fallo %u no da 403: %s", (unsigned)lim, que_paso());
    uint32_t t0 = millis();
    while (ui_transferir_activo() && millis() - t0 < 30000) {
        ui_transferir_prueba_paso();
        vTaskDelay(pdMS_TO_TICKS(5));
    }
    cli_cerrar();
    if (ui_transferir_activo()) return mal(d, n, "Transferir no se para");
    if (!ui_transferir_prueba_limite()) return mal(d, n, "no avisa de que se pasó el límite");
    if (!auth_sesion_abierta()) return mal(d, n, "¡en la prueba ha bloqueado tu T-Deck!");
    if (auth_contadores().fallos != s_fallos_reales) return mal(d, n, "¡ha cambiado tu contador de la NVS!");
    if (cripto_wifi_encendido() || cripto_drbg_armado()) return mal(d, n, "parado, pero la radio o el generador siguen");
    if (!mbedtls_como_al_arrancar(d, n)) return false;
    snprintf(d, n, "fallo %u de %u: 403 y se para (de verdad, el T-Deck volvería a su entrada; en la prueba no); "
                   "mbedTLS vuelve a como al arrancar",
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
    if (!misma) return mal(d, n, "el certificado guardado no se usó: otra huella");
    if (!otra_clave) return mal(d, n, "¡la contraseña web es la misma que la vez anterior!");
    if (!lanzar_cliente(d, n, false)) return false;
    if (!entrar_con_clave() || !pedir("GET", "/api/estado") || s_c->estado != 200 || json_num("claves") != 3)
        return mal(d, n, "dentro otra vez: %s", que_paso());
    snprintf(d, n, "misma huella (certificado de la bóveda); contraseña web nueva; los datos siguen ahí");
    return true;
}

static bool t_bloquear(char *d, size_t n)
{
    ui_transferir_al_bloquear();   // lo mismo que hace el bloqueo (a mano o por tiempo) del T-Deck
    if (ui_transferir_prueba_sesion_abierta()) return mal(d, n, "la sesión web sigue abierta");
    bool fuera = !pedir("GET", "/api/notas") || s_c->estado != 200;
    uint32_t t0 = millis();
    while (ui_transferir_activo() && millis() - t0 < 30000) {
        ui_transferir_prueba_paso();
        vTaskDelay(pdMS_TO_TICKS(5));
    }
    cli_cerrar();
    if (!fuera) return mal(d, n, "¡tras bloquear, el navegador sigue leyendo notas!");
    if (ui_transferir_activo()) return mal(d, n, "Transferir no se apaga al bloquear");
    snprintf(d, n, "al bloquear, la sesión se cierra al momento y Transferir se apaga (en %u ms)", (unsigned)(millis() - t0));
    return true;
}


// --- http (lo de por defecto desde la v0.7.1) y lo que se ve en el T-Deck -----------------
// Pila libre mínima que se exige a las dos tareas de Transferir (bytes).
static const uint32_t PILA_MIN = 1024;

static bool t_pila_https(char *d, size_t n)
{
    // La sesión https que se acaba de apagar: lo que sobró de pila (se mide en la propia tarea).
    uint32_t c = web_srv_pila_control_min(), h = web_srv_pila_httpd_min();
    if (c < PILA_MIN) return mal(d, n, "a la tarea que enciende y apaga solo le sobraron %u bytes de pila", (unsigned)c);
    if (h < PILA_MIN) return mal(d, n, "a la que atiende al navegador (con TLS) solo le sobraron %u bytes", (unsigned)h);
    snprintf(d, n, "sobran %u bytes de pila al encender y apagar, y %u al atender con TLS", (unsigned)c, (unsigned)h);
    return true;
}

static bool t_modo(char *d, size_t n)
{
    if (ui_transferir_activo()) return mal(d, n, "Transferir sigue encendido");
    BaseDatos *bd = ui_bd_datos();
    if (!bd || bd->web_https != 0) return mal(d, n, "la bóveda de prueba no empieza en http");
    if (!ui_transferir_prueba_modo(true, d, n) || !ui_bd_prueba_recargar(d, n)) return false;
    bd = ui_bd_datos();
    if (!bd || bd->web_https != 1) return mal(d, n, "https no sigue puesto tras el reinicio simulado");
    if (!ui_transferir_prueba_modo(false, d, n) || !ui_bd_prueba_recargar(d, n)) return false;
    bd = ui_bd_datos();
    if (!bd || bd->web_https != 0) return mal(d, n, "http no sigue puesto tras el reinicio simulado");
    snprintf(d, n, "empieza en http; https y http se guardan cifrados en la bóveda y siguen tras un reinicio simulado");
    return true;
}

static bool t_http_encender(char *d, size_t n)
{
    ui_transferir_prueba_fallos(0);
    if (!ui_transferir_prueba_encender(d, n, false)) return false;
    size_t k = strlen(d);
    if (!cripto_drbg_armado() || !cripto_wifi_encendido() || web_srv_estado() != SRV_ENCENDIDO || !net_ocupado())
        return mal(d, n, "encendido a medias (generador %d, radio %d, servidor %d)", cripto_drbg_armado(),
                   cripto_wifi_encendido(), (int)web_srv_estado());
    void *g = mbedtls_calloc(1, 4096);
    bool interna = g && !esp_ptr_external_ram(g);
    mbedtls_free(g);
    if (!interna) return mal(d, n, "con http, la memoria de mbedTLS no debería cambiar");
    if (!lanzar_cliente(d, n, true)) return false;
    snprintf(d + k, n - k, "; mbedTLS sin tocar");
    return true;
}

static bool t_http_pagina(char *d, size_t n)
{
    size_t nh = 0;
    const char *th = nullptr;
    const uint8_t *h = web_archivo_pagina("/", &nh, &th);
    if (!pedir("GET", "/", nullptr, false) || s_c->estado != 200) return mal(d, n, "la página: %s", que_paso());
    if (s_c->n_resp != nh || memcmp(s_c->resp, h, nh)) return mal(d, n, "la página no llega entera");
    char v[200];
    if (!cabecera_de(s_c->cab, "Cache-Control", v, sizeof(v)) || strcmp(v, "no-store")) return mal(d, n, "falta no-store");
    if (!cabecera_de(s_c->cab, "Content-Security-Policy", v, sizeof(v)) || strncmp(v, "default-src 'none'", 18))
        return mal(d, n, "falta la política de seguridad (CSP)");
    if (!pedir("GET", "/api/notas", nullptr, false) || s_c->estado != 401) return mal(d, n, "sin entrar: %s", que_paso());
    snprintf(d, n, "por http (puerto 80): %u bytes, no-store y CSP; sin entrar, 401", (unsigned)nh);
    return true;
}

static bool t_http_entrar(char *d, size_t n)
{
    ui_transferir_prueba_fallos(0);
    char q[WEB_QR_TXT], b[64];
    if (!ui_transferir_prueba_qr(q, sizeof(q))) return mal(d, n, "no hay código QR");
    snprintf(b, sizeof(b), "{\"qr\":\"%s\"}", q);
    bool ok = entrar_con(b);
    cripto_borrar(b, sizeof(b));
    cripto_borrar(q, sizeof(q));
    if (!ok) return mal(d, n, "con el QR: %s", que_paso());
    if (!pedir("GET", "/api/estado") || s_c->estado != 200 || json_num("notas") != 1 || json_num("claves") != 3)
        return mal(d, n, "dentro: %s", que_paso());
    if (!entrar_con_clave() || !pedir("GET", "/api/estado") || s_c->estado != 200)
        return mal(d, n, "con la contraseña web: %s", que_paso());
    snprintf(d, n, "entra con el QR y con la contraseña web; ve los datos de prueba (1 nota y 3 contraseñas)");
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
    if (!t) return mal(d, n, "no hay memoria");
    size_t u = (size_t)snprintf(t, MAX, "Libro de prueba ñ.txt\n");
    size_t ini = u;
    for (int i = 0; i < 100 && u < MAX - 200; i++)
        u += (size_t)snprintf(t + u, MAX - u, "Línea %d de la prueba del lector: «ñandú» y más texto.\n", i);
    u += (size_t)snprintf(t + u, MAX - u, "\n\n");
    for (int i = 0; i < 300 && u < MAX - 200; i++) u += (size_t)snprintf(t + u, MAX - u, "ñ");
    u += (size_t)snprintf(t + u, MAX - u, "\n");
    for (int i = 0; i < 80 && u < MAX - 200; i++) u += (size_t)snprintf(t + u, MAX - u, "palabra%d ", i);
    u += (size_t)snprintf(t + u, MAX - u, "\nFinal sin salto de línea");
    bool ok = false;
    long id = -1;
    char *v = nullptr;
    do {
        if (!pedir("POST", "/api/archivo", t, true, "application/octet-stream", u) || s_c->estado != 200 ||
            (id = json_num("id")) <= 0) {
            mal(d, n, "subir: %s", que_paso());
            break;
        }
        char primero[BD_MAX_NOMBRE_ARCH * 4 + 1];
        size_t k = ui_transferir_prueba_lista(primero, sizeof(primero));
        if (k != 1 || strcmp(primero, "Libro de prueba ñ.txt")) {
            mal(d, n, "la lista del T-Deck: %u archivos, el primero «%.60s»", (unsigned)k, primero);
            break;
        }
        size_t nv = 0, mayor = 0;
        uint32_t trozos = 0;
        bool u8 = false;
        v = ui_transferir_prueba_ver((uint32_t)id, &nv, &trozos, &mayor, &u8);
        if (!v) {
            mal(d, n, "el lector no lo abre");
            break;
        }
        if (!igual_sin_saltos(t + ini, u - ini, v, nv)) {
            mal(d, n, "el lector no enseña el texto entero o lo cambia");
            break;
        }
        if (!u8) {
            mal(d, n, "un trozo parte una letra en dos (UTF-8 roto)");
            break;
        }
        if (mayor > TR_TROZO_VER || trozos < 10) {
            mal(d, n, "trozos raros: %u, el mayor de %u bytes", (unsigned)trozos, (unsigned)mayor);
            break;
        }
        if (ui_transferir_prueba_cerrar_ver() != 0) {
            mal(d, n, "al cerrar el lector, el texto sigue en la pantalla");
            break;
        }
        char b[40];
        snprintf(b, sizeof(b), "{\"id\":%ld}", id);
        id = -1;
        if (!pedir("POST", "/api/archivo/borrar", b) || s_c->estado != 200) {
            mal(d, n, "borrar: %s", que_paso());
            break;
        }
        ok = true;
        snprintf(d, n, "%u bytes en %u trozos (el mayor, %u bytes; ninguna letra partida); en la lista con su nombre; "
                       "al cerrar no queda nada",
                 (unsigned)(u - ini), (unsigned)trozos, (unsigned)mayor);
    } while (false);
    ui_transferir_prueba_cerrar_ver();
    mem_liberar(v);   // (se borran al soltarlos)
    mem_liberar(t);
    return ok;
}

static bool t_apagar(char *d, size_t n)
{
    char a[64];
    bool apagado = ui_transferir_prueba_apagar(a, sizeof(a));
    parar_cliente();
    if (!apagado) return mal(d, n, "%s", a);
    if (s_cli_viva) return mal(d, n, "el navegador de prueba no termina");
    if (cripto_wifi_encendido()) return mal(d, n, "¡la radio sigue encendida!");
    if (cripto_drbg_armado()) return mal(d, n, "¡el generador sigue armado!");
    if (net_ocupado()) return mal(d, n, "el Wi-Fi sigue reservado");
    if (web_srv_estado() != SRV_APAGADO) return mal(d, n, "el servidor no está apagado");
    if (!mbedtls_como_al_arrancar(d, n)) return false;
    uint32_t antes = web_srv_interna_antes(), minimo = web_srv_interna_min();
    uint32_t ahora = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    if (minimo < 10000)
        return mal(d, n, "RAM interna libre: %u antes, solo %u como mínimo con Transferir encendido", (unsigned)antes,
                   (unsigned)minimo);
    uint32_t pc = web_srv_pila_control_min(), ph = web_srv_pila_httpd_min();
    if (pc && pc < PILA_MIN) return mal(d, n, "a la tarea que enciende y apaga solo le sobraron %u bytes de pila", (unsigned)pc);
    if (ph && ph < PILA_MIN) return mal(d, n, "a la que atiende al navegador solo le sobraron %u bytes de pila", (unsigned)ph);
    snprintf(d, n, "radio, generador y servidor apagados; mbedTLS como antes. RAM interna libre: %u antes, %u como "
                   "mínimo encendido, %u ahora",
             (unsigned)antes, (unsigned)minimo, (unsigned)ahora);
    return true;
}

static bool t_devolver(char *d, size_t n)
{
    ui_transferir_prueba_limpiar();
    cripto_borrar(s_clave1, sizeof(s_clave1));
    if (auth_contadores().fallos != s_fallos_reales) return mal(d, n, "¡ha cambiado tu contador de la NVS!");
    return ui_bd_prueba_devolver(d, n);
}

// Las de en medio solo si Transferir sigue encendido para la prueba (si se cortó, no se toca nada).
template <bool (*prueba)(char *, size_t)> static bool encendido(char *d, size_t n)
{
    if (!ui_transferir_activo() || !s_cli_viva) return mal(d, n, "Transferir no está encendido para la prueba");
    if (s_roto) return mal(d, n, "el navegador de prueba se quedó esperando una respuesta antes");
    return prueba(d, n);
}

const Prueba PRUEBAS_WEB_EQUIPO[] = {
    {"Certificado: P-256 para 192.168.4.1", PR_LENTA, t_cert},
    {"Generador aleatorio con la radio encendida", 0, t_drbg},
    {"Apartar tus datos y preparar la prueba", PR_CRITICA, t_preparar},
    {"Encender Transferir (Wi-Fi propio y HTTPS)", PR_CRITICA, t_encender},
    {"La página, por HTTPS y sin caché", 0, encendido<t_pagina>},
    {"Sin entrar: nada (401)", 0, encendido<t_sin_sesion>},
    {"Contraseña web mal: cuenta y hace esperar", 0, encendido<t_mal>},
    {"Código QR: entra una sola vez", 0, encendido<t_qr>},
    {"Contraseña web bien", 0, encendido<t_clave>},
    {"Notas desde el navegador", 0, encendido<t_notas>},
    {"Contraseñas desde el navegador", 0, encendido<t_claves>},
    {"Archivos: subir, bajar y borrar", 0, encendido<t_archivos>},
    {"Importar un CSV de Google (falso)", 0, encendido<t_csv>},
    {"Demasiado grande: 413", 0, encendido<t_grande>},
    {"Reinicio simulado: todo sigue ahí", 0, encendido<t_recargar>},
    {"Salir y sesión caducada", 0, encendido<t_salir>},
    {"Límite de fallos: se para", 0, encendido<t_limite>},
    {"Otra vez: misma huella, contraseña nueva", 0, t_otra_vez},
    {"Bloquear el T-Deck cierra la sesión web", 0, encendido<t_bloquear>},
    {"Pila de las tareas de Transferir (https)", 0, t_pila_https},
    {"Configuración: http o https, guardado cifrado", 0, t_modo},
    {"Encender por http (lo de por defecto)", PR_CRITICA, t_http_encender},
    {"La página por http", 0, encendido<t_http_pagina>},
    {"Entrar por http (código QR y contraseña)", 0, encendido<t_http_entrar>},
    {"Archivos guardados: lista y lector del T-Deck", 0, encendido<t_http_lector>},
    {"Apagar: no queda nada encendido", PR_SIEMPRE, t_apagar},
    {"Devolver tus datos y borrar la prueba", PR_SIEMPRE, t_devolver},
};
const size_t N_PRUEBAS_WEB_EQUIPO = sizeof(PRUEBAS_WEB_EQUIPO) / sizeof(PRUEBAS_WEB_EQUIPO[0]);
