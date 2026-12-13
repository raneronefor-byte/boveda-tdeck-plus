// autoprueba_web.cpp — Pruebas de lo que se CALCULA en Transferir por la web (Fase 7).
// Las mismas en la Raspberry Pi (pruebas/prueba_web.sh) y en el T-Deck (Diagnóstico → «Transferir» y
// «Probarlo todo»). Solo datos FALSOS en una base de datos de la RAM: nada se escribe en la tarjeta ni
// sale por la red. Los valores esperados de base32 se sacaron con Python (base64.b32encode).
#include <ArduinoJson.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "autoprueba.h"
#include "basedatos.h"
#include "crypto.h"
#include "csv_import.h"
#include "memoria.h"
#include "web.h"

namespace {
class AsignadorPrueba : public ArduinoJson::Allocator {
public:
    void *allocate(size_t n) override { return mem_reservar(n); }
    void deallocate(void *p) override { mem_liberar(p); }
    void *reallocate(void *p, size_t n) override { return mem_redimensionar(p, n); }
};
AsignadorPrueba s_asig;
}   // namespace

__attribute__((format(printf, 3, 4))) static bool mal(char *d, size_t n, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(d, n, fmt, ap);
    va_end(ap);
    return false;
}

// Una petición a la API sobre 'bd'. Deja la respuesta leída en 'doc'.
static ResultadoApi api(BaseDatos &bd, bool post, const char *ruta, const char *query, const char *cuerpo, int *estado,
                        JsonDocument &doc, DeshacerWeb &d)
{
    PeticionApi p = {post, ruta, query ? query : "", cuerpo, cuerpo ? strlen(cuerpo) : 0, 1764950400u};
    RespuestaWeb r;
    ResultadoApi res = web_api(bd, p, r, d);
    *estado = r.estado;
    doc.clear();
    if (r.cuerpo) deserializeJson(doc, r.cuerpo, r.n);
    web_respuesta_soltar(r);
    return res;
}

// Huella de toda la base de datos (para ver que «deshacer» la deja exactamente igual).
static bool huella_bd(const BaseDatos &bd, uint8_t h[HASH_TAM])
{
    size_t n = 0;
    char *j = bd_a_json(bd, &n);
    if (!j) return false;
    bool ok = sha256(j, n, h);
    mem_liberar(j);
    return ok;
}

// --- 1. Nombres y claves al azar -------------------------------------------------------------------------
static bool w_claves(char *d, size_t n)
{
    char s[WEB_SSID_TXT], w[WEB_WPA_TXT], c[WEB_CLAVE_TXT], k[WEB_CLAVE_NORM];
    const uint8_t a_ssid[WEB_SSID_AZAR] = {0x00, 0x44, 0x32, 0x14};
    web_ssid(a_ssid, s);
    if (strcmp(s, "Boveda-ABCDEF")) return mal(d, n, "nombre de la red: «%s»", s);
    uint8_t a_wpa[WEB_WPA_AZAR];
    for (int i = 0; i < WEB_WPA_AZAR; i++) a_wpa[i] = (uint8_t)(i + 1);
    web_clave_wpa(a_wpa, w);
    if (strcmp(w, "aebag-bafay-dqqci-kbmga")) return mal(d, n, "clave del Wi-Fi mal formada");
    const uint8_t a_c[WEB_CLAVE_AZAR] = {0x12, 0x34, 0x56, 0x78, 0x9a, 0xbc, 0xde, 0xf0, 0x0f, 0xed};
    web_clave_web(a_c, c);
    if (strcmp(c, "ci2f-m6e2-xtpp-ad7n")) return mal(d, n, "contraseña web mal formada");
    // Escribirla en el navegador: mayúsculas, sin guiones, con espacios… da igual.
    const char *bien[] = {"ci2f-m6e2-xtpp-ad7n", "CI2FM6E2XTPPAD7N", " ci2f m6e2 xtpp ad7n ", "ci2f.m6e2.xtpp.ad7n"};
    for (const char *e : bien)
        if (!web_clave_normalizar(e, k) || strcmp(k, "ci2fm6e2xtppad7n")) return mal(d, n, "no acepta «%s»", e);
    // 0, 1 y 8 no existen en el alfabeto: valen por o, l y b.
    if (!web_clave_normalizar("0118-aaaa-aaaa-aaaa", k) || strcmp(k, "ollbaaaaaaaaaaaa")) return mal(d, n, "0/1/8 no valen por o/l/b");
    const char *malas[] = {"ci2f-m6e2-xtpp-ad7", "ci2f-m6e2-xtpp-ad7nn", "ci2f-m6e2-xtpp-ad7ñ", "ci2f_m6e2_xtpp_ad7n", ""};
    for (const char *e : malas)
        if (web_clave_normalizar(e, k)) return mal(d, n, "acepta «%s»", e);
    snprintf(d, n, "red, Wi-Fi WPA2 (100 bits) y contraseña web (80 bits) bien formadas");
    return true;
}

// --- 2. Código del QR de un solo uso ------------------------------------------------------------------------
static bool w_token(char *d, size_t n)
{
    uint8_t t[WEB_QR_TAM], v[WEB_QR_TAM];
    char txt[WEB_QR_TXT];
    for (int i = 0; i < WEB_QR_TAM; i++) t[i] = (uint8_t)i;
    web_token_txt(t, txt);
    if (strcmp(txt, "aaaqeayeaudaocajbifqydiob4")) return mal(d, n, "código: «%s»", txt);
    memset(t, 0xFF, sizeof(t));
    web_token_txt(t, txt);
    if (strcmp(txt, "77777777777777777777777774")) return mal(d, n, "código (todo unos): «%s»", txt);
    for (int k = 0; k < 50; k++) {
        if (!trng_llenar(t, sizeof(t))) return mal(d, n, "el generador aleatorio no responde");
        web_token_txt(t, txt);
        if (!web_token_leer(txt, v) || memcmp(t, v, sizeof(t))) return mal(d, n, "ida y vuelta mal");
    }
    if (web_token_leer("77777777777777777777777777", v)) return mal(d, n, "acepta bits de relleno");
    if (web_token_leer("aaaqeayeaudaocajbifqydiob", v) || web_token_leer("aaaqeayeaudaocajbifqydiob4a", v) ||
        web_token_leer("aaaqeayeaudaocajbifqydio04", v))
        return mal(d, n, "acepta un código mal escrito");
    snprintf(d, n, "128 bits en 26 letras, ida y vuelta (50 al azar)");
    return true;
}

// --- 3. Lo que llevan los dos QR ----------------------------------------------------------------------------
static bool w_qr(char *d, size_t n)
{
    char q[WEB_QR_MAX];
    if (!web_qr_wifi("Boveda-ABCDEF", "aebag-bafay-dqqci-kbmga", q, sizeof(q)) ||
        strcmp(q, "WIFI:T:WPA;S:Boveda-ABCDEF;P:aebag-bafay-dqqci-kbmga;;"))
        return mal(d, n, "QR del Wi-Fi: «%s»", q);
    if (!web_qr_wifi("a;b,c:d\"e\\f", "x;y", q, sizeof(q)) || strcmp(q, "WIFI:T:WPA;S:a\\;b\\,c\\:d\\\"e\\\\f;P:x\\;y;;"))
        return mal(d, n, "QR del Wi-Fi: no escapa ; , : \" \\");
    char pocas[20];
    if (web_qr_wifi("Boveda-ABCDEF", "aebag-bafay-dqqci-kbmga", pocas, sizeof(pocas))) return mal(d, n, "no avisa si no cabe");
    if (!web_qr_pagina("aaaqeayeaudaocajbifqydiob4", true, q, sizeof(q)) ||
        strcmp(q, "https://192.168.4.1/#t=aaaqeayeaudaocajbifqydiob4"))
        return mal(d, n, "QR de la página (https): «%s»", q);
    if (!web_qr_pagina("aaaqeayeaudaocajbifqydiob4", false, q, sizeof(q)) ||
        strcmp(q, "http://192.168.4.1/#t=aaaqeayeaudaocajbifqydiob4"))
        return mal(d, n, "QR de la página (http): «%s»", q);
    if (strcmp(web_direccion(false), "http://192.168.4.1") || strcmp(web_direccion(true), "https://192.168.4.1"))
        return mal(d, n, "la dirección para escribir a mano no es la buena");
    snprintf(d, n, "Wi-Fi %u y página %u caracteres con http (uno más con https; el código, tras #: no viaja en la "
                   "petición)",
             (unsigned)strlen("WIFI:T:WPA;S:Boveda-ABCDEF;P:aebag-bafay-dqqci-kbmga;;"), (unsigned)strlen(q));
    return true;
}

// --- 4. Base64 (RFC 4648 §10) --------------------------------------------------------------------------------
static bool w_base64(char *d, size_t n)
{
    static const char *const CLARO[] = {"", "f", "fo", "foo", "foob", "fooba", "foobar"};
    static const char *const B64[] = {"", "Zg==", "Zm8=", "Zm9v", "Zm9vYg==", "Zm9vYmE=", "Zm9vYmFy"};
    char out[16];
    uint8_t vuelta[16];
    for (int i = 0; i < 7; i++) {
        size_t k = strlen(CLARO[i]), m = 0;
        if (!web_b64_codificar((const uint8_t *)CLARO[i], k, out, sizeof(out)) || strcmp(out, B64[i]))
            return mal(d, n, "«%s» -> «%s»", CLARO[i], out);
        if (!web_b64_decodificar(B64[i], vuelta, sizeof(vuelta), &m) || m != k || memcmp(vuelta, CLARO[i], k))
            return mal(d, n, "«%s» no vuelve", B64[i]);
    }
    const char *malas[] = {"Zg=", "Z===", "Zm9v!A==", "Zg==Zg==", "=Zm9"};
    for (const char *e : malas) {
        size_t m = 0;
        if (web_b64_decodificar(e, vuelta, sizeof(vuelta), &m)) return mal(d, n, "acepta «%s»", e);
    }
    uint8_t azar[500], azar2[500];
    char *b = (char *)mem_reservar(web_b64_tam(sizeof(azar)) + 1);
    if (!b) return mal(d, n, "sin memoria");
    bool ok = trng_llenar(azar, sizeof(azar));
    size_t m = 0;
    ok = ok && web_b64_codificar(azar, sizeof(azar), b, web_b64_tam(sizeof(azar)) + 1) &&
         web_b64_decodificar(b, azar2, sizeof(azar2), &m) && m == sizeof(azar) && !memcmp(azar, azar2, m);
    mem_liberar(b);
    if (!ok) return mal(d, n, "500 bytes al azar no vuelven igual");
    snprintf(d, n, "los 7 vectores de la RFC 4648 y 500 bytes al azar");
    return true;
}

// --- 5. Authorization: Bearer -----------------------------------------------------------------------------
static bool w_bearer(char *d, size_t n)
{
    uint8_t t[WEB_SESION_TAM];
    if (!web_bearer("Bearer 00112233445566778899aabbccddeeff", t) || t[0] != 0x00 || t[15] != 0xFF)
        return mal(d, n, "no lee una cabecera buena");
    if (!web_bearer("  bearer   00112233445566778899AABBCCDDEEFF ", t) || t[10] != 0xAA) return mal(d, n, "no admite espacios");
    const char *malas[] = {"Bearer", "Bearer 00112233445566778899aabbccddeef", "Bearer 00112233445566778899aabbccddeeff00",
                           "Basic 00112233445566778899aabbccddeeff", "Bearer 00112233445566778899aabbccddeeff x",
                           "Bearer00112233445566778899aabbccddeeff", ""};
    for (const char *e : malas)
        if (web_bearer(e, t)) return mal(d, n, "acepta «%s»", e);
    snprintf(d, n, "128 bits en hexadecimal; nada de cookies (sin CSRF)");
    return true;
}

// --- 6. Sesión de 5 minutos ----------------------------------------------------------------------------------
static bool w_sesion(char *d, size_t n)
{
    uint8_t t[WEB_SESION_TAM], otro[WEB_SESION_TAM];
    memset(t, 0x5A, sizeof(t));
    memcpy(otro, t, sizeof(t));
    otro[15] ^= 1;
    // Cerca del final de millis() (vuelve a 0 a los 49 días): también tiene que funcionar.
    const uint32_t bases[] = {1000u, 0xFFFFFFFFu - 60000u};
    for (uint32_t t0 : bases) {
        SesionWeb s;
        if (web_sesion_comprobar(s, t, t0) != SES_NINGUNA) return mal(d, n, "sin abrir no da «ninguna»");
        web_sesion_abrir(s, t, t0);
        if (web_sesion_comprobar(s, otro, t0 + 10) != SES_OTRA) return mal(d, n, "acepta otro código");
        if (web_sesion_comprobar(s, t, t0 + WEB_SESION_MS - 1) != SES_VALIDA) return mal(d, n, "caduca antes de 5 min");
        // El uso renueva los 5 min.
        uint32_t t1 = t0 + WEB_SESION_MS - 1;
        if (web_sesion_quedan_ms(s, t1) != WEB_SESION_MS) return mal(d, n, "usarla no renueva los 5 min");
        if (web_sesion_comprobar(s, t, t1 + WEB_SESION_MS - 1) != SES_VALIDA) return mal(d, n, "caduca antes (renovada)");
        uint32_t t2 = t1 + WEB_SESION_MS - 1;
        if (web_sesion_comprobar(s, t, t2 + WEB_SESION_MS) != SES_CADUCADA) return mal(d, n, "no caduca a los 5 min");
        if (s.abierta || web_sesion_comprobar(s, t, t2 + WEB_SESION_MS + 1) != SES_NINGUNA)
            return mal(d, n, "tras caducar sigue abierta");
        uint8_t cero[WEB_SESION_TAM] = {0};
        if (memcmp(s.token, cero, sizeof(cero))) return mal(d, n, "el código no se borra al caducar");
        web_sesion_abrir(s, t, t0);
        web_sesion_cerrar(s);
        if (web_sesion_comprobar(s, t, t0 + 1) != SES_NINGUNA) return mal(d, n, "«Salir» no la cierra");
    }
    snprintf(d, n, "5 min sin uso (cada petición los renueva) y también cuando millis() da la vuelta");
    return true;
}

// --- 7. Tiempos del punto de acceso ----------------------------------------------------------------------------
static bool w_tiempos(char *d, size_t n)
{
    const uint32_t bases[] = {5000u, 0xFFFFFFFFu - 100000u};
    for (uint32_t t0 : bases) {
        if (web_ap_apagar(t0, t0, t0 + WEB_AP_INACTIVO_MS - 1) != WA_SEGUIR) return mal(d, n, "se apaga antes de 10 min");
        if (web_ap_apagar(t0, t0, t0 + WEB_AP_INACTIVO_MS) != WA_INACTIVO) return mal(d, n, "no se apaga a los 10 min sin uso");
        // Usándolo cada 9 min, aguanta hasta los 30 min y ni uno más.
        uint32_t ult = t0 + WEB_AP_MAX_MS - 60000u;
        if (web_ap_apagar(t0, ult, t0 + WEB_AP_MAX_MS - 1) != WA_SEGUIR) return mal(d, n, "se apaga antes de 30 min");
        if (web_ap_apagar(t0, ult, t0 + WEB_AP_MAX_MS) != WA_MAXIMO) return mal(d, n, "pasa de 30 min");
        if (web_ap_quedan_ms(t0, t0, t0) != WEB_AP_INACTIVO_MS) return mal(d, n, "tiempo que queda (al empezar)");
        if (web_ap_quedan_ms(t0, ult, t0 + WEB_AP_MAX_MS - 1000u) != 1000u) return mal(d, n, "tiempo que queda (al final)");
    }
    snprintf(d, n, "10 min sin uso y 30 min como mucho (también cuando millis() da la vuelta)");
    return true;
}

// --- 8. Huella del certificado -------------------------------------------------------------------------------
static bool w_huella(char *d, size_t n)
{
    uint8_t h[32];
    for (int i = 0; i < 32; i++) h[i] = (uint8_t)(i * 7 + 0xA0);
    char t[WEB_HUELLA_TXT];
    web_huella_txt(h, t, 0);
    if (strlen(t) != 95 || strncmp(t, "A0:A7:AE:B5:", 12) || strcmp(t + 93, "79")) return mal(d, n, "«%s»", t);
    web_huella_txt(h, t, 8);
    int saltos = 0;
    for (const char *p = t; *p; p++) saltos += *p == '\n';
    if (saltos != 3 || t[23] != '\n') return mal(d, n, "en 4 líneas: %d saltos", saltos);
    snprintf(d, n, "SHA-256 en 32 pares AB:CD como la enseña el navegador (4 líneas en la pantalla)");
    return true;
}

// --- 9. API: notas ----------------------------------------------------------------------------------------------
static bool w_api_notas(char *d, size_t n)
{
    BaseDatos bd;
    DeshacerWeb dw;
    JsonDocument doc(&s_asig);
    int e = 0;
    if (api(bd, true, "/api/nota", "", "{\"t\":\"Ñandú\",\"x\":\"Corre muchísimo\",\"c\":2}", &e, doc, dw) != API_GUARDAR ||
        e != 200 || !(doc["ok"] | false))
        return mal(d, n, "crear: %d", e);
    uint32_t id = doc["id"] | 0u;
    web_olvidar(dw);
    api(bd, true, "/api/nota", "", "{\"t\":\"árbol\",\"x\":\"Regar\"}", &e, doc, dw);
    web_olvidar(dw);
    if (api(bd, false, "/api/notas", "", nullptr, &e, doc, dw) != API_RESPONDER || e != 200) return mal(d, n, "lista: %d", e);
    JsonArrayConst l = doc["notas"];
    if (l.size() != 2 || strcmp(l[0]["t"] | "", "árbol") || strcmp(l[1]["t"] | "", "Ñandú") || (l[1]["c"] | 0) != 2)
        return mal(d, n, "lista mal (orden o colores)");
    if (!l[0]["x"].isNull()) return mal(d, n, "la lista lleva el texto entero");
    char q[24];
    snprintf(q, sizeof(q), "id=%u", (unsigned)id);
    api(bd, false, "/api/nota", q, nullptr, &e, doc, dw);
    if (e != 200 || strcmp(doc["x"] | "", "Corre muchísimo")) return mal(d, n, "ver: %d", e);
    // Vacía, demasiado larga, mal formada, una que no existe.
    if (api(bd, true, "/api/nota", "", "{\"t\":\"  \",\"x\":\"\\n\"}", &e, doc, dw) != API_RESPONDER || e != 400)
        return mal(d, n, "acepta una nota vacía");
    char *largo = (char *)mem_reservar(4200);
    if (!largo) return mal(d, n, "sin memoria");
    memcpy(largo, "{\"x\":\"", 6);
    memset(largo + 6, 'a', 4001);
    memcpy(largo + 6 + 4001, "\"}", 3);
    ResultadoApi rl = api(bd, true, "/api/nota", "", largo, &e, doc, dw);
    mem_liberar(largo);
    if (rl != API_RESPONDER || e != 400) return mal(d, n, "acepta 4001 letras (%d)", e);
    if (api(bd, true, "/api/nota", "", "{\"t\":", &e, doc, dw) != API_RESPONDER || e != 400) return mal(d, n, "JSON roto: %d", e);
    if (api(bd, true, "/api/nota", "", "{\"id\":999,\"t\":\"x\"}", &e, doc, dw) != API_RESPONDER || e != 404)
        return mal(d, n, "cambia una que no existe");
    if (api(bd, false, "/api/nota", "id=999", nullptr, &e, doc, dw) != API_RESPONDER || e != 404) return mal(d, n, "ver inexistente");
    // Cambiar y borrar.
    char c[96];
    snprintf(c, sizeof(c), "{\"id\":%u,\"t\":\"Ñandú\",\"x\":\"Ave\",\"c\":9}", (unsigned)id);
    if (api(bd, true, "/api/nota", "", c, &e, doc, dw) != API_GUARDAR || e != 200) return mal(d, n, "cambiar: %d", e);
    web_olvidar(dw);
    int i = bd.indice_nota(id);
    if (i < 0 || strcmp(bd.notas[i].texto.c(), "Ave") || bd.notas[i].color != 0 || bd.notas.size() != 2)
        return mal(d, n, "el cambio no queda (o el color 9 se acepta)");
    snprintf(c, sizeof(c), "{\"id\":%u}", (unsigned)id);
    if (api(bd, true, "/api/nota/borrar", "", c, &e, doc, dw) != API_GUARDAR || e != 200 || bd.notas.size() != 1)
        return mal(d, n, "borrar: %d", e);
    web_olvidar(dw);
    if (api(bd, false, "/api/nada", "", nullptr, &e, doc, dw) != API_RESPONDER || e != 404) return mal(d, n, "ruta inexistente: %d", e);
    snprintf(d, n, "crear, lista (en orden y sin el texto), ver, cambiar, borrar y 6 errores");
    return true;
}

// --- 10. API: contraseñas ------------------------------------------------------------------------------------
static bool w_api_claves(char *d, size_t n)
{
    BaseDatos bd;
    DeshacerWeb dw;
    JsonDocument doc(&s_asig);
    int e = 0;
    const char *c1 = "{\"w\":\"https://www.google.com/login\",\"u\":\"ana@ejemplo.es\",\"p\":\"Cl@ve-Falsa-1\",\"o\":\"nota\"}";
    if (api(bd, true, "/api/clave", "", c1, &e, doc, dw) != API_GUARDAR || e != 200) return mal(d, n, "crear: %d", e);
    uint32_t id = doc["id"] | 0u;
    web_olvidar(dw);
    api(bd, true, "/api/clave", "", "{\"w\":\"google.com\",\"u\":\"luis\",\"p\":\"Otra-Falsa-2\"}", &e, doc, dw);
    web_olvidar(dw);
    // El mismo usuario en la misma web (aunque cambien la URL y las mayúsculas): no.
    if (api(bd, true, "/api/clave", "", "{\"w\":\"www.google.com\",\"u\":\"ANA@ejemplo.es\",\"p\":\"x\"}", &e, doc, dw) !=
            API_RESPONDER ||
        e != 409)
        return mal(d, n, "deja repetir el usuario (%d)", e);
    if (api(bd, true, "/api/clave", "", "{\"w\":\" \",\"u\":\"x\"}", &e, doc, dw) != API_RESPONDER || e != 400)
        return mal(d, n, "acepta sin web");
    if (api(bd, true, "/api/clave", "", "{\"w\":\"x.com\",\"u\":\" \",\"p\":\"\"}", &e, doc, dw) != API_RESPONDER || e != 400)
        return mal(d, n, "acepta sin usuario ni contraseña");
    // La lista: agrupada por web y SIN contraseñas.
    PeticionApi p = {false, "/api/claves", "", nullptr, 0, 0};
    RespuestaWeb r;
    web_api(bd, p, r, dw);
    bool con_clave = r.cuerpo && (strstr(r.cuerpo, "Cl@ve") || strstr(r.cuerpo, "Otra-Falsa") || strstr(r.cuerpo, "\"p\""));
    doc.clear();
    if (r.cuerpo) deserializeJson(doc, r.cuerpo, r.n);
    web_respuesta_soltar(r);
    if (con_clave) return mal(d, n, "¡la lista lleva contraseñas!");
    JsonArrayConst s = doc["sitios"];
    if (s.size() != 1 || strcmp(s[0]["s"] | "", "google.com") || s[0]["e"].size() != 2) return mal(d, n, "no agrupa por web");
    char q[24];
    snprintf(q, sizeof(q), "id=%u", (unsigned)id);
    api(bd, false, "/api/clave", q, nullptr, &e, doc, dw);
    if (e != 200 || strcmp(doc["p"] | "", "Cl@ve-Falsa-1") || strcmp(doc["o"] | "", "nota")) return mal(d, n, "ver: %d", e);
    // Cambiar la contraseña (el mismo usuario y la misma web, en su propia entrada: sí).
    char c[160];
    snprintf(c, sizeof(c), "{\"id\":%u,\"w\":\"google.com\",\"u\":\"ana@ejemplo.es\",\"p\":\"Nueva-Falsa-3\"}", (unsigned)id);
    if (api(bd, true, "/api/clave", "", c, &e, doc, dw) != API_GUARDAR || e != 200) return mal(d, n, "cambiar: %d", e);
    web_olvidar(dw);
    if (strcmp(bd.entradas[bd.indice_entrada(id)].clave.c(), "Nueva-Falsa-3")) return mal(d, n, "el cambio no queda");
    // (V3, 6.3) Cualquier cambio de contraseña, también desde la web, guarda la antigua.
    const Entrada &ec = bd.entradas[bd.indice_entrada(id)];
    if (ec.historial.size() != 1 || strcmp(ec.historial[0].clave.c(), "Cl@ve-Falsa-1"))
        return mal(d, n, "al cambiarla desde la web, la antigua no va a «Contraseñas antiguas»");
    snprintf(c, sizeof(c), "{\"id\":%u}", (unsigned)id);
    if (api(bd, true, "/api/clave/borrar", "", c, &e, doc, dw) != API_GUARDAR || bd.entradas.size() != 1)
        return mal(d, n, "borrar: %d", e);
    web_olvidar(dw);
    snprintf(d, n, "crear, sin repetir usuario, lista agrupada SIN contraseñas, ver, cambiar (la antigua, al historial) y borrar");
    return true;
}

// --- 11. Deshacer si la tarjeta no deja guardar ----------------------------------------------------------------
static bool w_deshacer(char *d, size_t n)
{
    BaseDatos bd;
    DeshacerWeb dw;
    JsonDocument doc(&s_asig);
    int e = 0;
    api(bd, true, "/api/nota", "", "{\"t\":\"Uno\"}", &e, doc, dw);
    uint32_t nota = doc["id"] | 0u;
    web_olvidar(dw);
    api(bd, true, "/api/clave", "", "{\"w\":\"a.com\",\"u\":\"u\",\"p\":\"Falsa-1\"}", &e, doc, dw);
    uint32_t ent = doc["id"] | 0u;
    web_olvidar(dw);
    if (!web_archivo_anadir(bd, "a.txt", 3, "0123456789abcdef", 1, dw)) return mal(d, n, "añadir archivo");
    uint32_t arch = bd.archivos.back().id;
    web_olvidar(dw);
    uint8_t antes[HASH_TAM], despues[HASH_TAM];
    if (!huella_bd(bd, antes)) return mal(d, n, "sin memoria");
    char c[200];
    struct {
        const char *ruta, *fmt;
        uint32_t id;
    } ops[] = {
        {"/api/nota", "{\"t\":\"Dos\"}", 0},
        {"/api/nota", "{\"id\":%u,\"t\":\"Cambiada\"}", nota},
        {"/api/nota/borrar", "{\"id\":%u}", nota},
        {"/api/clave", "{\"w\":\"b.com\",\"u\":\"v\",\"p\":\"Falsa-2\"}", 0},
        {"/api/clave", "{\"id\":%u,\"w\":\"a.com\",\"u\":\"u\",\"p\":\"Cambiada\"}", ent},
        {"/api/clave/borrar", "{\"id\":%u}", ent},
        {"/api/archivo/borrar", "{\"id\":%u}", arch},
        {"/api/csv", "name,url,username,password\nc,https://c.com,w,Falsa-3\n", 0},
    };
    for (auto &o : ops) {
        snprintf(c, sizeof(c), o.fmt, (unsigned)o.id);
        if (api(bd, true, o.ruta, "", c, &e, doc, dw) != API_GUARDAR) return mal(d, n, "%s no pide guardar (%d)", o.ruta, e);
        web_deshacer(bd, dw);   // la tarjeta «falla»
        if (!huella_bd(bd, despues)) return mal(d, n, "sin memoria");
        if (memcmp(antes, despues, HASH_TAM)) return mal(d, n, "deshacer %s no lo deja igual", o.ruta);
    }
    // Archivo nuevo.
    if (!web_archivo_anadir(bd, "b.md", 3, "fedcba9876543210", 1, dw)) return mal(d, n, "añadir archivo 2");
    web_deshacer(bd, dw);
    if (!huella_bd(bd, despues) || memcmp(antes, despues, HASH_TAM)) return mal(d, n, "deshacer un archivo nuevo");
    cripto_borrar(antes, sizeof(antes));
    cripto_borrar(despues, sizeof(despues));
    snprintf(d, n, "los 9 cambios posibles vuelven a dejar la base de datos idéntica (SHA-256)");
    return true;
}

// --- 12. Lector de CSV ----------------------------------------------------------------------------------------
static bool w_csv_lector(char *d, size_t n)
{
    // La marca BOM (EF BB BF) va como bytes sueltos: no es un texto de la pantalla (prueba_fuentes.py).
    static const char RESTO[] =
        "a,b,c\r\n"
        "\"uno, dos\",\"di \"\"hola\"\"\",\"línea 1\nlínea 2\"\r\n"
        "\n"
        "sin,comillas,\n"
        "x,,\"\"";
    char CSV[3 + sizeof(RESTO)];
    CSV[0] = (char)0xEF;
    CSV[1] = (char)0xBB;
    CSV[2] = (char)0xBF;
    memcpy(CSV + 3, RESTO, sizeof(RESTO));
    LectorCsv l(CSV, sizeof(CSV) - 1);
    if (!l.memoria()) return mal(d, n, "sin memoria");
    if (!l.fila() || l.campos() != 3 || strcmp(l.campo(0), "a")) return mal(d, n, "cabecera (¿la marca BOM?)");
    if (!l.fila() || l.campos() != 3 || strcmp(l.campo(0), "uno, dos") || strcmp(l.campo(1), "di \"hola\"") ||
        strcmp(l.campo(2), "línea 1\nlínea 2"))
        return mal(d, n, "comillas, comas o saltos de línea dentro de un campo");
    if (!l.fila() || l.campos() != 3 || strcmp(l.campo(1), "comillas") || l.campo(2)[0]) return mal(d, n, "línea en blanco o campo vacío al final");
    if (!l.fila() || l.campos() != 3 || strcmp(l.campo(0), "x") || l.campo(1)[0] || l.campo(2)[0]) return mal(d, n, "última fila sin salto");
    if (l.fila() || l.roto()) return mal(d, n, "lee de más");
    static const char ROTO[] = "a,b\n\"sin cerrar,x\n";
    LectorCsv r(ROTO, sizeof(ROTO) - 1);
    if (!r.fila() || r.fila() || !r.roto()) return mal(d, n, "no ve unas comillas sin cerrar");
    static const char FINAL[] = "a,b,";
    LectorCsv f(FINAL, sizeof(FINAL) - 1);
    if (!f.fila() || f.campos() != 3) return mal(d, n, "«a,b,» al final: %u campos", (unsigned)f.campos());
    snprintf(d, n, "BOM, \\r\\n, comillas con comas, \"\" y saltos de línea, filas vacías y archivo cortado");
    return true;
}

// --- 13. Importar el CSV de Google ------------------------------------------------------------------------------
static bool w_csv_importar(char *d, size_t n)
{
    BaseDatos bd;
    DeshacerWeb dw;
    JsonDocument doc(&s_asig);
    int e = 0;
    api(bd, true, "/api/clave", "", "{\"w\":\"google.com\",\"u\":\"ana\",\"p\":\"Igual-1\"}", &e, doc, dw);
    web_olvidar(dw);
    api(bd, true, "/api/clave", "", "{\"w\":\"banco.es\",\"u\":\"ana\",\"p\":\"Vieja-2\"}", &e, doc, dw);
    web_olvidar(dw);
    char largo[140];
    memset(largo, 'x', 121);
    largo[121] = 0;
    char csv[700];
    snprintf(csv, sizeof(csv),
             "username,password,url,name,note\n"                                // otro orden
             "ana,Igual-1,https://www.google.com/,google.com,\n"                 // repetida
             "ana,Nueva-3,https://banco.es/login,Mi banco,\n"                    // otra contraseña: no se toca
             "luis,\"Con,coma\",https://www.google.com/,google.com,\"nota\n2\"\n"// nueva, mismo sitio
             "LUIS,Otra,google.com,,\n"                                           // dentro del CSV: distinta
             ",,https://vacia.com,,\n"                                            // vacía
             "pepe,%s,https://larga.com,,\n"                                      // contraseña de 121: no
             "eva,Eva-4,https://tienda.es,Tienda,\n",                             // nueva
             largo);
    size_t antes = bd.entradas.size();
    if (api(bd, true, "/api/csv", "", csv, &e, doc, dw) != API_GUARDAR || e != 200) return mal(d, n, "importar: %d", e);
    web_olvidar(dw);
    if ((doc["filas"] | 0) != 7 || (doc["nuevas"] | 0) != 2 || (doc["repetidas"] | 0) != 1 || (doc["distintas"] | 0) != 2 ||
        (doc["vacias"] | 0) != 1 || (doc["largas"] | 0) != 1)
        return mal(d, n, "resumen: %d filas, %d nuevas, %d repetidas, %d distintas, %d vacías, %d largas",
                   doc["filas"] | 0, doc["nuevas"] | 0, doc["repetidas"] | 0, doc["distintas"] | 0, doc["vacias"] | 0,
                   doc["largas"] | 0);
    if (bd.entradas.size() != antes + 2 || doc["avisos"].size() != 3) return mal(d, n, "añade de más o faltan avisos");
    const Entrada &luis = bd.entradas[antes];
    if (strcmp(luis.clave.c(), "Con,coma") || strcmp(luis.nota.c(), "nota\n2") || !luis.nombre.vacio())
        return mal(d, n, "los campos de una fila no quedan bien");
    if (strcmp(bd.entradas[antes + 1].nombre.c(), "Tienda")) return mal(d, n, "el nombre no se guarda");
    if (strcmp(bd.entradas[1].clave.c(), "Vieja-2")) return mal(d, n, "¡ha pisado una contraseña que ya estaba!");
    // Otra vez el mismo: todo repetido, nada que guardar.
    if (api(bd, true, "/api/csv", "", csv, &e, doc, dw) != API_RESPONDER || (doc["nuevas"] | 1) != 0) return mal(d, n, "importa dos veces");
    // No es de Google o está cortado: no se toca nada.
    uint8_t h1[HASH_TAM], h2[HASH_TAM];
    huella_bd(bd, h1);
    if (api(bd, true, "/api/csv", "", "nombre,clave\na,b\n", &e, doc, dw) != API_RESPONDER || e != 400)
        return mal(d, n, "acepta un CSV que no es de Google");
    if (api(bd, true, "/api/csv", "", "name,url,username,password\nz,https://z.com,z,\"sin cerrar\n", &e, doc, dw) !=
            API_RESPONDER ||
        e != 400)
        return mal(d, n, "acepta un CSV cortado");
    huella_bd(bd, h2);
    if (memcmp(h1, h2, HASH_TAM)) return mal(d, n, "un CSV malo cambia la bóveda");
    // La cabecera de Firefox también vale (url, username y password).
    if (api(bd, true, "/api/csv", "", "\"url\",\"username\",\"password\",\"httpRealm\"\n\"https://f.org\",\"f\",\"F-5\",\"\"\n",
            &e, doc, dw) != API_GUARDAR ||
        (doc["nuevas"] | 0) != 1)
        return mal(d, n, "la cabecera de Firefox no vale");
    web_olvidar(dw);
    snprintf(d, n, "2 nuevas, 1 repetida, 2 con otra contraseña (sin tocar), 1 vacía y 1 demasiado larga");
    return true;
}

// --- 13 b. Dos grupos: «Mías» y «Google (CSV)» ----------------------------------
static int buscar_sitio(JsonArrayConst ss, int g, const char *sitio)
{
    for (size_t i = 0; i < ss.size(); i++)
        if ((ss[i]["g"] | 9) == g && !strcmp(ss[i]["s"] | "", sitio)) return (int)i;
    return -1;
}

static bool w_grupos(char *d, size_t n)
{
    BaseDatos bd;
    DeshacerWeb dw;
    JsonDocument doc(&s_asig);
    int e = 0;
    // Una escrita en la web es «mía».
    api(bd, true, "/api/clave", "", "{\"w\":\"google.com\",\"u\":\"ana\",\"p\":\"Mia-1\"}", &e, doc, dw);
    web_olvidar(dw);
    if (e != 200 || bd.entradas.size() != 1 || bd.entradas[0].origen != ORIGEN_MIA)
        return mal(d, n, "una contraseña nueva desde la web no es «mía»");
    // El CSV: lo nuevo, al grupo «Google»; la que ya está en «Mías» no se repite.
    static const char CSV1[] = "name,url,username,password\n"
                               "google.com,https://www.google.com/,ana,Mia-1\n"
                               "google.com,https://www.google.com/,luis,G-1\n"
                               "Tienda,https://tienda.es,eva,G-2\n";
    if (api(bd, true, "/api/csv", "", CSV1, &e, doc, dw) != API_GUARDAR || (doc["nuevas"] | 0) != 2 ||
        (doc["repetidas"] | 0) != 1)
        return mal(d, n, "importar: %d nuevas y %d repetidas (deben ser 2 y 1)", doc["nuevas"] | 0, doc["repetidas"] | 0);
    web_olvidar(dw);
    if (bd.entradas.size() != 3 || bd.entradas[0].origen != ORIGEN_MIA || bd.entradas[1].origen != ORIGEN_GOOGLE ||
        bd.entradas[2].origen != ORIGEN_GOOGLE)
        return mal(d, n, "lo importado no va a «Google», o lo que ya estaba en «Mías» se repite");
    // Otra vez el CSV, con cambios: solo se añade lo nuevo; la que cambió de contraseña no se toca (se avisa).
    static const char CSV2[] = "name,url,username,password\n"
                               "google.com,https://www.google.com/,ana,Mia-1\n"
                               "google.com,https://www.google.com/,luis,G-1-cambiada\n"
                               "Tienda,https://tienda.es,eva,G-2\n"
                               "Banco,https://banco.es,yo,G-3\n";
    if (api(bd, true, "/api/csv", "", CSV2, &e, doc, dw) != API_GUARDAR || (doc["nuevas"] | 0) != 1 ||
        (doc["repetidas"] | 0) != 2 || (doc["distintas"] | 0) != 1)
        return mal(d, n, "importar otra vez: %d nuevas, %d repetidas y %d cambiadas (deben ser 1, 2 y 1)",
                   doc["nuevas"] | 0, doc["repetidas"] | 0, doc["distintas"] | 0);
    web_olvidar(dw);
    if (bd.entradas.size() != 4 || strcmp(bd.entradas[1].clave.c(), "G-1") || bd.entradas[3].origen != ORIGEN_GOOGLE)
        return mal(d, n, "al importar otra vez, repite o pisa contraseñas");
    // La lista de la web: cada web en su grupo (google.com sale en los dos, cada vez con su usuario).
    api(bd, false, "/api/claves", "", nullptr, &e, doc, dw);
    JsonArrayConst ss = doc["sitios"];
    int gm = buscar_sitio(ss, ORIGEN_MIA, "google.com"), gg = buscar_sitio(ss, ORIGEN_GOOGLE, "google.com");
    if (e != 200 || (doc["mias"] | 0) != 1 || (doc["google"] | 0) != 3 || ss.size() != 4 || gm < 0 || gg < 0 ||
        ss[gm]["e"].size() != 1 || strcmp(ss[gm]["e"][0]["u"] | "", "ana") || ss[gg]["e"].size() != 1 ||
        strcmp(ss[gg]["e"][0]["u"] | "", "luis") || buscar_sitio(ss, ORIGEN_GOOGLE, "banco.es") < 0 ||
        buscar_sitio(ss, ORIGEN_MIA, "banco.es") >= 0)
        return mal(d, n, "la lista de la web no separa los dos grupos");
    // Editar una de Google desde la web: sigue en «Google»; con "mias":true pasa a «Mías».
    uint32_t id_eva = bd.entradas[2].id;
    char c[200], q[24];
    snprintf(c, sizeof(c), "{\"id\":%u,\"w\":\"tienda.es\",\"u\":\"eva\",\"p\":\"G-2b\"}", (unsigned)id_eva);
    api(bd, true, "/api/clave", "", c, &e, doc, dw);
    web_olvidar(dw);
    snprintf(q, sizeof(q), "id=%u", (unsigned)id_eva);
    api(bd, false, "/api/clave", q, nullptr, &e, doc, dw);
    if (e != 200 || (doc["g"] | 9) != ORIGEN_GOOGLE || strcmp(doc["p"] | "", "G-2b"))
        return mal(d, n, "al editarla, una de Google cambia de grupo");
    snprintf(c, sizeof(c), "{\"id\":%u,\"w\":\"tienda.es\",\"u\":\"eva\",\"p\":\"G-2b\",\"mias\":true}", (unsigned)id_eva);
    api(bd, true, "/api/clave", "", c, &e, doc, dw);
    web_olvidar(dw);
    if (e != 200 || bd.entradas[2].origen != ORIGEN_MIA) return mal(d, n, "«Pasar a Mis contraseñas» no funciona");
    // «Borrar todas las de Google» (en el T-Deck): quedan solo las mías; deshacer lo deja todo igual.
    uint8_t h1[HASH_TAM], h2[HASH_TAM];
    huella_bd(bd, h1);
    VectorSeguro<EntradaQuitada> quitadas;
    size_t k = bd_quitar_grupo(bd, ORIGEN_GOOGLE, quitadas);
    bool solo_mias = k == 2 && bd.entradas.size() == 2;
    for (const Entrada &x : bd.entradas) solo_mias = solo_mias && x.origen == ORIGEN_MIA;
    bd_devolver_grupo(bd, quitadas);
    huella_bd(bd, h2);
    if (!solo_mias) return mal(d, n, "«Borrar todas las de Google» toca las mías o deja alguna de Google");
    if (memcmp(h1, h2, HASH_TAM)) return mal(d, n, "deshacer el borrado no lo deja todo igual");
    snprintf(d, n, "lo importado va a «Google»; lo que ya está (también en «Mías») no se repite; al volver a importar, "
                   "solo lo nuevo; editar no cambia de grupo; «Pasar a Mis contraseñas»; borrar las de Google y deshacer");
    return true;
}

// --- 14. Archivos: subir, lista, borrar --------------------------------------------------------------------------
// «Sugerir contraseña» desde el navegador: la crea el T-Deck con las opciones
// que manda el navegador, que se recuerdan en la bóveda (sin guardar en la tarjeta por eso).
static bool w_generar(char *d, size_t n)
{
    BaseDatos bd;
    DeshacerWeb dw;
    JsonDocument doc(&s_asig);
    int e = 0;
    api(bd, false, "/api/generador", "", nullptr, &e, doc, dw);
    if (e != 200 || (doc["l"] | 0) != 20 || (doc["s"] | 9) != GEN_SIM_TODOS || strcmp(doc["todos"] | "", GEN_SIMBOLOS_TODOS) ||
        (doc["min"] | 0) != GEN_LARGO_MIN || (doc["max"] | 0) != GEN_LARGO_MAX)
        return mal(d, n, "las opciones de por defecto no llegan bien al navegador (%d)", e);
    // 16 caracteres, abc y 123, «- _», sin parecidos (sin l, o, 0 ni 1).
    char p1[GEN_SALIDA_MAX] = "";
    ResultadoApi res = api(bd, true, "/api/generar", "", "{\"l\":16,\"j\":6,\"s\":1,\"sp\":1}", &e, doc, dw);
    snprintf(p1, sizeof(p1), "%s", doc["p"] | "");
    if (res != API_RESPONDER || e != 200) return mal(d, n, "no genera (%d): %s", e, doc["error"] | "");
    if (strlen(p1) != 16 || strspn(p1, "abcdefghijkmnpqrstuvwxyz23456789-_") != 16 || !strpbrk(p1, "-_") ||
        !strpbrk(p1, "23456789") || !strpbrk(p1, "abcdefghijkmnpqrstuvwxyz"))
        return mal(d, n, "con 16, abc, 123, «- _» y sin parecidos sale una que no vale (%u caracteres)", (unsigned)strlen(p1));
    if (bd.gen.largo != 16 || bd.gen.juegos != (GEN_MINUS | GEN_CIFRAS) || bd.gen.simbolos != GEN_SIM_GUIONES ||
        !bd.gen.sin_parecidos)
        return mal(d, n, "las opciones del navegador no se recuerdan en la bóveda");
    api(bd, true, "/api/generar", "", "{\"l\":16,\"j\":6,\"s\":1,\"sp\":1}", &e, doc, dw);
    if (e != 200 || !strcmp(p1, doc["p"] | "")) return mal(d, n, "dos veces seguidas sale la misma");
    // «Los míos»: solo cuentan los signos; sin ninguno, avisa.
    api(bd, true, "/api/generar", "", "{\"j\":7,\"s\":3,\"m\":\"a!?b 1\",\"sp\":0}", &e, doc, dw);
    const char *p = doc["p"] | "";
    if (e != 200 || strcmp(doc["m"] | "", "!?") || strcmp(bd.gen.mios, "!?") ||
        strspn(p, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!?") != 16 || !strpbrk(p, "!?"))
        return mal(d, n, "con «Los míos» = «a!?b 1» no salen solo ! y ? (%d)", e);
    api(bd, true, "/api/generar", "", "{\"s\":3,\"m\":\"abc\"}", &e, doc, dw);
    if (e != 400 || !strstr(doc["error"] | "", "Los míos")) return mal(d, n, "«Los míos» sin signos válidos no avisa (%d)", e);
    api(bd, true, "/api/generar", "", "{no es json", &e, doc, dw);
    if (e != 400) return mal(d, n, "acepta datos rotos (%d)", e);
    // Valores raros: se arreglan (largo de 8 a 64, al menos letras o números).
    api(bd, true, "/api/generar", "", "{\"l\":500,\"j\":0,\"s\":2}", &e, doc, dw);
    p = doc["p"] | "";
    if (e != 200 || strlen(p) != GEN_LARGO_MAX || (doc["j"] | 0) != (GEN_MAYUS | GEN_MINUS | GEN_CIFRAS))
        return mal(d, n, "un largo de 500 (o sin letras ni números) no se arregla");
    cripto_borrar(p1, sizeof(p1));
    if (!bd.entradas.empty()) return mal(d, n, "¡generar ha guardado algo en las contraseñas!");
    snprintf(d, n, "16 con abc, 123 y - _ (sin parecidos), siempre distinta; «Los míos» = !?; se recuerdan las opciones");
    return true;
}

static bool w_archivos(char *d, size_t n)
{
    char nombre[BD_MAX_NOMBRE_ARCH * 4 + 1];
    const char *datos = nullptr, *err = "";
    size_t nd = 0;
    static const char BIEN[] = "Lista de la compra ñ.TXT\r\nleche\nhuevos\n";
    if (!web_subida_leer(BIEN, sizeof(BIEN) - 1, nombre, sizeof(nombre), &datos, &nd, &err) ||
        strcmp(nombre, "Lista de la compra ñ.TXT") || nd != 13 || strncmp(datos, "leche", 5))
        return mal(d, n, "no lee una subida buena (%s)", err);
    // UTF-8 roto a propósito (bytes sueltos: no es un texto de la pantalla, prueba_fuentes.py).
    static const char UTF8_ROTO[] = {'x', '.', 't', 'x', 't', '\n', (char)0xC3, '(', 0};
    struct {
        const char *cuerpo;
        size_t n;
    } malas[] = {
        {"sin salto", 9},       {"\nhola", 5},           {"a/b.txt\nx", 9},        {"virus.exe\nx", 11},
        {"..\nx", 4},           {"x.txt\na\0b", 9},      {UTF8_ROTO, 8},                {"x\x01.txt\nx", 8},
    };
    for (auto &m : malas)
        if (web_subida_leer(m.cuerpo, m.n, nombre, sizeof(nombre), &datos, &nd, &err)) return mal(d, n, "acepta una subida mala");
    // Más de 64 KB: no.
    size_t gran = WEB_ARCHIVO_MAX + 7;
    char *g = (char *)mem_reservar(gran + 1);
    if (!g) return mal(d, n, "sin memoria");
    memset(g, 'a', gran);
    memcpy(g, "a.txt\n", 6);
    g[gran] = 0;
    bool acepta = web_subida_leer(g, gran, nombre, sizeof(nombre), &datos, &nd, &err);
    g[WEB_ARCHIVO_MAX + 6] = 0;   // justo 64 KB: sí
    bool justo = web_subida_leer(g, WEB_ARCHIVO_MAX + 6, nombre, sizeof(nombre), &datos, &nd, &err);
    mem_liberar(g);
    if (acepta || !justo) return mal(d, n, "límite de 64 KB mal");
    // Índice: alta, lista en orden, borrar.
    BaseDatos bd;
    DeshacerWeb dw;
    if (!web_archivo_anadir(bd, "zeta.md", 10, "00000000000000aa", 5, dw) || !web_archivo_anadir(bd, "Árbol.txt", 20, "00000000000000bb", 6, dw))
        return mal(d, n, "no añade al índice");
    if (web_archivo_anadir(bd, "x.txt", 1, "00000000000000GG", 1, dw)) return mal(d, n, "acepta un id raro");
    web_olvidar(dw);
    JsonDocument doc(&s_asig);
    int e = 0;
    api(bd, false, "/api/archivos", "", nullptr, &e, doc, dw);
    JsonArrayConst a = doc["archivos"];
    if (e != 200 || a.size() != 2 || strcmp(a[0]["n"] | "", "Árbol.txt") || (a[0]["t"] | 0) != 20 || !a[0]["f"].isNull())
        return mal(d, n, "lista mal (orden, tamaño, o enseña el id de la tarjeta)");
    char c[40];
    snprintf(c, sizeof(c), "{\"id\":%u}", (unsigned)(a[1]["id"] | 0u));
    if (api(bd, true, "/api/archivo/borrar", "", c, &e, doc, dw) != API_GUARDAR || bd.archivos.size() != 1 ||
        strcmp(dw.arch.fid, "00000000000000aa"))
        return mal(d, n, "borrar: no dice qué archivo quitar de la tarjeta");
    web_olvidar(dw);
    // Para bajarlo: nombre con ñ y comillas.
    char disp[400];
    web_disposicion("Mi \"lista\" ñ.txt", disp, sizeof(disp));
    if (strcmp(disp, "attachment; filename=\"Mi _lista_ __.txt\"; filename*=UTF-8''Mi%20%22lista%22%20%C3%B1.txt"))
        return mal(d, n, "Content-Disposition: %s", disp);
    snprintf(d, n, "nombre, .txt/.md/.csv, 64 KB, UTF-8 sin ceros; índice en orden y sin el id de la tarjeta");
    return true;
}

// --- 14b. Grabaciones (0.7.8): la lista para la web ------------------------------------------------------------
static bool w_grabaciones(char *d, size_t n)
{
    BaseDatos bd;
    DeshacerWeb dw;
    const char *nombres[3] = {"Primera", "Grabando ahora", "Tercera «ñ»"};
    for (int i = 0; i < 3; i++) {
        GrabacionBd g;
        g.id = bd.nuevo_id();
        g.fecha = 1796000000u + (uint32_t)i;
        g.bytes = 32000u * (uint32_t)(i + 1);
        g.estado = i == 1 ? GRAB_GRABANDO : GRAB_LISTA;
        g.recuperada = i == 2;
        snprintf(g.fid, sizeof(g.fid), "00000000000000a%u", (unsigned)i);
        if (!g.nombre.poner(nombres[i], BD_MAX_NOMBRE_GRAB)) return mal(d, n, "sin memoria");
        bd.grabaciones.push_back(std::move(g));
    }
    JsonDocument doc(&s_asig);
    int e = 0;
    api(bd, false, "/api/grabaciones", "", nullptr, &e, doc, dw);
    JsonArrayConst a = doc["grabaciones"];
    if (e != 200 || a.size() != 2) return mal(d, n, "lista mal (%d, %u): ¿sale la que se está grabando?", e, (unsigned)a.size());
    if (strcmp(a[0]["n"] | "", "Tercera «ñ»") || (a[0]["ms"] | 0u) != 3000u || (a[0]["r"] | 0) != 1 ||
        strcmp(a[1]["n"] | "", "Primera") || (a[1]["ms"] | 0u) != 1000u || !a[1]["r"].isNull() || !a[0]["f"].isNull())
        return mal(d, n, "orden, duración, «recuperada» mal, o enseña el id de la tarjeta");
    char disp[400];
    web_disposicion("Reunión «ñ».wav", disp, sizeof(disp));
    if (!strstr(disp, ".wav\"") || !strstr(disp, "filename*=UTF-8''Reuni%C3%B3n"))
        return mal(d, n, "Content-Disposition del .wav: %s", disp);
    snprintf(d, n, "la más nueva primero, con su duración; sin las que se están grabando ni el id de la tarjeta");
    return true;
}

// --- 15. Base de datos versión 4 --------------------------------------------------------------------------------
static bool w_bd_v4(char *d, size_t n)
{
    BaseDatos bd;
    DeshacerWeb dw;
    if (!web_archivo_anadir(bd, "notas.md", 1234, "0123456789abcdef", 77, dw)) return mal(d, n, "añadir");
    web_olvidar(dw);
    if (!bd.web_clave.poner("TUlJQ2Rn", BD_MAX_WEB_B64) || !bd.web_cert.poner("TUlJQ2Jq", BD_MAX_WEB_B64))
        return mal(d, n, "sin memoria");
    // El modo de Transferir: http por defecto; https se guarda y vuelve.
    if (bd.web_https != 0) return mal(d, n, "una bóveda nueva no empieza en http");
    bd.web_https = 1;
    size_t m = 0;
    char *j = bd_a_json(bd, &m);
    if (!j) return mal(d, n, "sin memoria");
    BaseDatos b2;
    ResultadoBd r = bd_desde_json(b2, j, m);
    mem_liberar(j);
    if (r != BD_OK || b2.archivos.size() != 1 || strcmp(b2.archivos[0].fid, "0123456789abcdef") ||
        strcmp(b2.archivos[0].nombre.c(), "notas.md") || b2.archivos[0].tam != 1234 || strcmp(b2.web_cert.c(), "TUlJQ2Jq") ||
        strcmp(b2.web_clave.c(), "TUlJQ2Rn") || b2.web_https != 1)
        return mal(d, n, "ida y vuelta mal (%d)", (int)r);
    bd.web_https = 0;
    j = bd_a_json(bd, &m);
    if (!j) return mal(d, n, "sin memoria");
    bool con_wh = strstr(j, "\"wh\"") != nullptr;
    r = bd_desde_json(b2, j, m);
    mem_liberar(j);
    if (r != BD_OK || b2.web_https != 0 || con_wh) return mal(d, n, "volver a http no se guarda bien");
    // Un id raro o repetido se ignora; la versión 3 (sin archivos) se lee; una más nueva que la de ahora no se abre.
    static const char RARO[] =
        "{\"v\":4,\"arch\":[{\"id\":1,\"f\":\"../../x\",\"n\":\"a\"},{\"id\":2,\"f\":\"0123456789abcdef\",\"n\":\"b\"},"
        "{\"id\":3,\"f\":\"0123456789abcdef\",\"n\":\"c\"}],\"web\":{\"k\":\"<script>\",\"c\":\"QQ==\"}}";
    if (bd_desde_json(b2, RARO, sizeof(RARO) - 1) != BD_OK || b2.archivos.size() != 1 || strcmp(b2.archivos[0].nombre.c(), "b") ||
        !b2.web_clave.vacio())
        return mal(d, n, "acepta un id de archivo raro o repetido, o un certificado que no es base64");
    static const char V3[] = "{\"v\":3,\"notas\":[{\"id\":1,\"t\":\"x\"}]}";
    if (bd_desde_json(b2, V3, sizeof(V3) - 1) != BD_OK || b2.notas.size() != 1 || !b2.archivos.empty())
        return mal(d, n, "no lee la versión 3");
    char vn[24];
    snprintf(vn, sizeof(vn), "{\"v\":%d}", BD_VERSION + 1);
    if (bd_desde_json(b2, vn, strlen(vn)) != BD_VERSION_NUEVA) return mal(d, n, "abre una versión más nueva");
    if (b2.web_https != 0) return mal(d, n, "la versión 3 no empieza en http");
    snprintf(d, n, "versión %d: archivos, certificado y http/https de ida y vuelta; lee la 3; no abre la %d", BD_VERSION,
             BD_VERSION + 1);
    return true;
}


// --- Entrar: contraseña web o código QR (lo que manda la página) ---------------------------------------------
static bool w_entrar(char *d, size_t n)
{
    char c[WEB_CLAVE_NORM];
    uint8_t q[WEB_QR_TAM];
    bool v = false;
    static const char CUERPO1[] = "{\"clave\":\"CI2F m6e2-XTPP-ad7n\"}";
    if (web_entrar_leer(CUERPO1, sizeof(CUERPO1) - 1, c, q, &v) != ENT_CLAVE || !v || strcmp(c, "ci2fm6e2xtppad7n"))
        return mal(d, n, "no lee la contraseña web (con mayúsculas, espacios y guiones)");
    static const char CUERPO2[] = "{\"clave\":\"corta\"}";
    if (web_entrar_leer(CUERPO2, sizeof(CUERPO2) - 1, c, q, &v) != ENT_CLAVE || v || c[0])
        return mal(d, n, "da por buena una contraseña sin el formato (o deja algo escrito)");
    static const char CUERPO3[] = "{\"qr\":\"aaaqeayeaudaocajbifqydiob4\"}";
    if (web_entrar_leer(CUERPO3, sizeof(CUERPO3) - 1, c, q, &v) != ENT_QR || !v || q[0] != 0 || q[1] != 1 || q[15] != 15)
        return mal(d, n, "no lee el código del QR");
    static const char CUERPO4[] = "{\"qr\":\"aaaq\"}";
    if (web_entrar_leer(CUERPO4, sizeof(CUERPO4) - 1, c, q, &v) != ENT_QR || v) return mal(d, n, "acepta un código QR cortado");
    static const char *const MALOS[] = {"", "{", "[]", "{\"clave\":1}", "{\"clave\":\"a\",\"qr\":\"b\"}", "{\"otra\":\"x\"}"};
    for (const char *m : MALOS)
        if (web_entrar_leer(m, strlen(m), c, q, &v) != ENT_MAL) return mal(d, n, "no rechaza «%s»", m);
    JsonDocument doc(&s_asig);
    RespuestaWeb r;
    uint8_t tok[WEB_SESION_TAM];
    for (int i = 0; i < WEB_SESION_TAM; i++) tok[i] = (uint8_t)(0xA0 + i);
    if (!web_entrar_ok(r, tok) || r.estado != 200 || deserializeJson(doc, r.cuerpo, r.n) ||
        strcmp(doc["token"] | "", "a0a1a2a3a4a5a6a7a8a9aaabacadaeaf") || (doc["sesion_s"] | 0) != 300)
        return web_respuesta_soltar(r), mal(d, n, "respuesta al entrar mal: %.80s", r.cuerpo ? r.cuerpo : "(nada)");
    if (!web_entrar_mal(r, false, 2, 10) || r.estado != 401 || deserializeJson(doc, r.cuerpo, r.n) ||
        (doc["fallos"] | 0) != 2 || (doc["limite"] | 0) != 10 || !strstr(doc["error"] | "", "2 de 10"))
        return web_respuesta_soltar(r), mal(d, n, "respuesta a un fallo mal");
    if (!web_espera(r, 4200) || r.estado != 429 || deserializeJson(doc, r.cuerpo, r.n) || (doc["espera_s"] | 0) != 5)
        return web_respuesta_soltar(r), mal(d, n, "la espera de 4,2 s no sale como 5 s");
    if (!web_espera(r, 15u * 60u * 1000u) || deserializeJson(doc, r.cuerpo, r.n) || !strstr(doc["error"] | "", "15 min"))
        return web_respuesta_soltar(r), mal(d, n, "la espera de 15 min no sale en minutos");
    web_respuesta_soltar(r);
    snprintf(d, n, "contraseña y código QR leídos; 6 cuerpos raros rechazados; respuestas 200, 401 y 429");
    return true;
}

// --- La página: nada se queda en el navegador ----------------------------
static bool contiene(const uint8_t *b, size_t n, const char *x, size_t desde = 0, size_t *donde = nullptr)
{
    size_t k = strlen(x);
    for (size_t i = desde; i + k <= n; i++)
        if (!memcmp(b + i, x, k)) {
            if (donde) *donde = i;
            return true;
        }
    return false;
}

static bool w_pagina(char *d, size_t n)
{
    size_t nh = 0, nj = 0, nc = 0;
    const char *th = nullptr, *tj = nullptr, *tc = nullptr;
    const uint8_t *h = web_archivo_pagina("/", &nh, &th), *j = web_archivo_pagina("/app.js", &nj, &tj),
                  *c = web_archivo_pagina("/estilo.css", &nc, &tc);
    size_t nx = 0;
    const char *tx = nullptr;
    if (!h || !j || !c || !nh || !nj || !nc || strncmp(th, "text/html", 9) || strncmp(tj, "text/javascript", 15) ||
        strncmp(tc, "text/css", 8))
        return mal(d, n, "falta la página, su código o su estilo");
    if (web_archivo_pagina("/nada", &nx, &tx) || web_archivo_pagina("/api/notas", &nx, &tx))
        return mal(d, n, "sirve algo que no es de la página");
    // Cada campo (<input, <textarea, <select) con autocomplete="off".
    int campos = 0;
    static const char *const ETIQ[] = {"<input", "<textarea", "<select"};
    for (const char *e : ETIQ) {
        size_t i = 0, fin = 0;
        while (contiene(h, nh, e, i, &i)) {
            if (!contiene(h, nh, ">", i, &fin)) return mal(d, n, "etiqueta %s sin cerrar", e);
            size_t k = 0;
            if (!contiene(h, nh, "autocomplete=\"off\"", i, &k) || k > fin)
                return mal(d, n, "un %s sin autocomplete=\"off\" (posición %u)", e, (unsigned)i);
            campos++;
            i = fin;
        }
    }
    // Las contraseñas, en campos de tipo contraseña.
    static const char *const CLAVES[] = {"id=\"clave-web\" type=\"password\"", "id=\"clave-p\" type=\"password\"",
                                         "id=\"sug-p\" type=\"password\""};   // (la sugerida, también oculta)
    for (const char *x : CLAVES)
        if (!contiene(h, nh, x)) return mal(d, n, "falta %s", x);
    // Sin formularios (nada que el navegador quiera recordar), sin código ni estilos en línea.
    static const char *const PROHIBIDO_HTML[] = {"<form", " style=", " onclick=", " onload=", " oninput=",
                                                 " onchange=", " onsubmit=", "<script>", "javascript:"};
    for (const char *x : PROHIBIDO_HTML)
        if (contiene(h, nh, x)) return mal(d, n, "la página lleva «%s»", x);
    // El código no guarda nada en el navegador ni escribe HTML a mano.
    static const char *const PROHIBIDO_JS[] = {"localStorage", "sessionStorage", "document.cookie", "indexedDB",
                                               "innerHTML", "outerHTML", "insertAdjacentHTML", "eval(",
                                               "new Function", "document.write"};
    for (const char *x : PROHIBIDO_JS)
        if (contiene(j, nj, x)) return mal(d, n, "el código usa «%s»", x);
    if (!contiene(j, nj, "cache: \"no-store\"") || !contiene(j, nj, "credentials: \"omit\""))
        return mal(d, n, "las peticiones no van con no-store y sin credenciales");
    snprintf(d, n, "%d campos con autocompletado desactivado; 3 contraseñas ocultas; sin formularios, código en "
                   "línea ni almacenamiento (%u + %u + %u bytes)",
             campos, (unsigned)nh, (unsigned)nj, (unsigned)nc);
    return campos >= 10 ? true : mal(d, n, "solo %d campos: ¿ha cambiado la página?", campos);
}

const Prueba PRUEBAS_WEB[] = {
    {"Red, clave del Wi-Fi y contraseña web al azar", 0, w_claves},
    {"Código del QR de un solo uso", 0, w_token},
    {"Lo que llevan los dos códigos QR", 0, w_qr},
    {"Base64 (certificado guardado en la bóveda)", 0, w_base64},
    {"Identificación del navegador (Bearer)", 0, w_bearer},
    {"Sesión web: 5 min sin uso", 0, w_sesion},
    {"Punto de acceso: 10 min sin uso y 30 como mucho", 0, w_tiempos},
    {"Huella del certificado", 0, w_huella},
    {"Web: notas", 0, w_api_notas},
    {"Web: contraseñas (sin repetir usuario)", 0, w_api_claves},
    {"Web: deshacer si no se puede guardar", 0, w_deshacer},
    {"CSV: comillas, comas y saltos de línea", 0, w_csv_lector},
    {"CSV de Google: importar sin duplicados", 0, w_csv_importar},
    {"Contraseñas: grupos «Mías» y «Google (CSV)»", 0, w_grupos},
    {"Contraseñas: «Sugerir» (la crea el T-Deck)", 0, w_generar},
    {"Archivos de texto: subir, lista y borrar", 0, w_archivos},
    {"Base de datos versión 6", 0, w_bd_v4},
    {"Lista de grabaciones para la web", 0, w_grabaciones},
    {"Entrar: contraseña web o código QR", 0, w_entrar},
    {"La página no guarda nada en el navegador", 0, w_pagina},
};
const size_t N_PRUEBAS_WEB = sizeof(PRUEBAS_WEB) / sizeof(PRUEBAS_WEB[0]);
