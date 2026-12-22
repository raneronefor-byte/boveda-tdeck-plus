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
#include "textos.h"
#include "utilidades.h"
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
    if (strcmp(s, NO_T("Boveda-ABCDEF"))) return mal(d, n, TXT(NOMBRE_DE_LA_RED), s);
    // La clave del Wi-Fi: 5 palabras y un número, como «Fácil de recordar», y su QR cabe.
    for (int i = 0; i < 20; i++) {
        char q[WEB_QR_MAX];
        if (!gen_facil(w, sizeof(w)) || !gen_facil_valida(w) || strlen(w) > 63 ||
            !web_qr_wifi(NO_T("Boveda-ABCDEF"), w, q, sizeof(q)))
            return mal(d, n, TXT(CLAVE_DEL_WI_FI_MAL_FORMADA));
        cripto_borrar(q, sizeof(q));
    }
    cripto_borrar(w, sizeof(w));
    // La más larga posible (5 palabras de 9 letras) también cabe en el QR.
    {
        char q[WEB_QR_MAX];
        if (!web_qr_wifi(NO_T("Boveda-ABCDEF"), NO_T("Aaaaaaaaa.Bbbbbbbbb.Ccccccccc.Ddddddddd.Eeeeeeeee.99"), q, sizeof(q)))
            return mal(d, n, TXT(LA_CLAVE_MAS_LARGA_NO_CABE_QR));
    }
    const uint8_t a_c[WEB_CLAVE_AZAR] = {0x12, 0x34, 0x56, 0x78, 0x9a, 0xbc, 0xde, 0xf0, 0x0f, 0xed};
    web_clave_web(a_c, c);
    if (strcmp(c, "ci2f-m6e2-xtpp-ad7n")) return mal(d, n, TXT(CONTRASENA_WEB_MAL_FORMADA));
    // Escribirla en el navegador: mayúsculas, sin guiones, con espacios… da igual.
    const char *bien[] = {"ci2f-m6e2-xtpp-ad7n", NO_T("CI2FM6E2XTPPAD7N"), NO_T(" ci2f m6e2 xtpp ad7n "), "ci2f.m6e2.xtpp.ad7n"};
    for (const char *e : bien)
        if (!web_clave_normalizar(e, k) || strcmp(k, "ci2fm6e2xtppad7n")) return mal(d, n, TXT(NO_ACEPTA), e);
    // 0, 1 y 8 no existen en el alfabeto: valen por o, l y b.
    if (!web_clave_normalizar("0118-aaaa-aaaa-aaaa", k) || strcmp(k, "ollbaaaaaaaaaaaa")) return mal(d, n, TXT(N_0_1_8_NO_VALEN_POR_O_L_B));
    const char *malas[] = {"ci2f-m6e2-xtpp-ad7", "ci2f-m6e2-xtpp-ad7nn", NO_T("ci2f-m6e2-xtpp-ad7ñ"), "ci2f_m6e2_xtpp_ad7n", ""};
    for (const char *e : malas)
        if (web_clave_normalizar(e, k)) return mal(d, n, TXT(ACEPTA), e);
    snprintf(d, n, TXT(RED_WI_FI_WPA2_100_BITS_Y));
    return true;
}

// --- 2. Código del QR de un solo uso ------------------------------------------------------------------------
static bool w_token(char *d, size_t n)
{
    uint8_t t[WEB_QR_TAM], v[WEB_QR_TAM];
    char txt[WEB_QR_TXT];
    for (int i = 0; i < WEB_QR_TAM; i++) t[i] = (uint8_t)i;
    web_token_txt(t, txt);
    if (strcmp(txt, "aaaqeayeaudaocajbifqydiob4")) return mal(d, n, TXT(CODIGO_2), txt);
    memset(t, 0xFF, sizeof(t));
    web_token_txt(t, txt);
    if (strcmp(txt, "77777777777777777777777774")) return mal(d, n, TXT(CODIGO_TODO_UNOS), txt);
    for (int k = 0; k < 50; k++) {
        if (!trng_llenar(t, sizeof(t))) return mal(d, n, TXT(EL_GENERADOR_ALEATORIO_NO));
        web_token_txt(t, txt);
        if (!web_token_leer(txt, v) || memcmp(t, v, sizeof(t))) return mal(d, n, TXT(IDA_Y_VUELTA_MAL));
    }
    if (web_token_leer("77777777777777777777777777", v)) return mal(d, n, TXT(ACEPTA_BITS_DE_RELLENO));
    if (web_token_leer("aaaqeayeaudaocajbifqydiob", v) || web_token_leer("aaaqeayeaudaocajbifqydiob4a", v) ||
        web_token_leer("aaaqeayeaudaocajbifqydio04", v))
        return mal(d, n, TXT(ACEPTA_UN_CODIGO_MAL_ESCRITO));
    snprintf(d, n, TXT(N_128_BITS_EN_26_LETRAS_IDA_Y));
    return true;
}

// --- 3. Lo que llevan los dos QR ----------------------------------------------------------------------------
static bool w_qr(char *d, size_t n)
{
    char q[WEB_QR_MAX];
    if (!web_qr_wifi(NO_T("Boveda-ABCDEF"), "aebag-bafay-dqqci-kbmga", q, sizeof(q)) ||
        strcmp(q, NO_T("WIFI:T:WPA;S:Boveda-ABCDEF;P:aebag-bafay-dqqci-kbmga;;")))
        return mal(d, n, TXT(QR_DEL_WI_FI), q);
    if (!web_qr_wifi("a;b,c:d\"e\\f", "x;y", q, sizeof(q)) || strcmp(q, NO_T("WIFI:T:WPA;S:a\\;b\\,c\\:d\\\"e\\\\f;P:x\\;y;;")))
        return mal(d, n, TXT(QR_DEL_WI_FI_NO_ESCAPA));
    char pocas[20];
    if (web_qr_wifi(NO_T("Boveda-ABCDEF"), "aebag-bafay-dqqci-kbmga", pocas, sizeof(pocas))) return mal(d, n, TXT(NO_AVISA_SI_NO_CABE));
    if (!web_qr_pagina("aaaqeayeaudaocajbifqydiob4", true, q, sizeof(q)) ||
        strcmp(q, "https://192.168.4.1/#t=aaaqeayeaudaocajbifqydiob4"))
        return mal(d, n, TXT(QR_DE_LA_PAGINA_HTTPS), q);
    if (!web_qr_pagina("aaaqeayeaudaocajbifqydiob4", false, q, sizeof(q)) ||
        strcmp(q, "http://192.168.4.1/#t=aaaqeayeaudaocajbifqydiob4"))
        return mal(d, n, TXT(QR_DE_LA_PAGINA_HTTP), q);
    if (strcmp(web_direccion(false), "http://192.168.4.1") || strcmp(web_direccion(true), "https://192.168.4.1"))
        return mal(d, n, TXT(LA_DIRECCION_PARA_ESCRIBIR_A));
    snprintf(d, n, TXT(WI_FI_Y_PAGINA_CARACTERES_CON),
             (unsigned)strlen(NO_T("WIFI:T:WPA;S:Boveda-ABCDEF;P:aebag-bafay-dqqci-kbmga;;")), (unsigned)strlen(q));
    return true;
}

// --- 4. Base64 (RFC 4648 §10) --------------------------------------------------------------------------------
static bool w_base64(char *d, size_t n)
{
    static const char *const CLARO[] = {"", "f", "fo", "foo", "foob", "fooba", "foobar"};
    static const char *const B64[] = {"", NO_T("Zg=="), NO_T("Zm8="), NO_T("Zm9v"), NO_T("Zm9vYg=="), NO_T("Zm9vYmE="), NO_T("Zm9vYmFy")};
    char out[16];
    uint8_t vuelta[16];
    for (int i = 0; i < 7; i++) {
        size_t k = strlen(CLARO[i]), m = 0;
        if (!web_b64_codificar((const uint8_t *)CLARO[i], k, out, sizeof(out)) || strcmp(out, B64[i]))
            return mal(d, n, "«%s» -> «%s»", CLARO[i], out);
        if (!web_b64_decodificar(B64[i], vuelta, sizeof(vuelta), &m) || m != k || memcmp(vuelta, CLARO[i], k))
            return mal(d, n, TXT(NO_VUELVE), B64[i]);
    }
    const char *malas[] = {NO_T("Zg="), "Z===", NO_T("Zm9v!A=="), NO_T("Zg==Zg=="), NO_T("=Zm9")};
    for (const char *e : malas) {
        size_t m = 0;
        if (web_b64_decodificar(e, vuelta, sizeof(vuelta), &m)) return mal(d, n, TXT(ACEPTA), e);
    }
    uint8_t azar[500], azar2[500];
    char *b = (char *)mem_reservar(web_b64_tam(sizeof(azar)) + 1);
    if (!b) return mal(d, n, TXT(SIN_MEMORIA));
    bool ok = trng_llenar(azar, sizeof(azar));
    size_t m = 0;
    ok = ok && web_b64_codificar(azar, sizeof(azar), b, web_b64_tam(sizeof(azar)) + 1) &&
         web_b64_decodificar(b, azar2, sizeof(azar2), &m) && m == sizeof(azar) && !memcmp(azar, azar2, m);
    mem_liberar(b);
    if (!ok) return mal(d, n, TXT(N_500_BYTES_AL_AZAR_NO_VUELVEN));
    snprintf(d, n, TXT(LOS_7_VECTORES_DE_LA_RFC_4648_Y));
    return true;
}

// --- 5. Authorization: Bearer -----------------------------------------------------------------------------
static bool w_bearer(char *d, size_t n)
{
    uint8_t t[WEB_SESION_TAM];
    if (!web_bearer(NO_T("Bearer 00112233445566778899aabbccddeeff"), t) || t[0] != 0x00 || t[15] != 0xFF)
        return mal(d, n, TXT(NO_LEE_UNA_CABECERA_BUENA));
    if (!web_bearer(NO_T("  bearer   00112233445566778899AABBCCDDEEFF "), t) || t[10] != 0xAA) return mal(d, n, TXT(NO_ADMITE_ESPACIOS));
    const char *malas[] = {NO_T("Bearer"), NO_T("Bearer 00112233445566778899aabbccddeef"), NO_T("Bearer 00112233445566778899aabbccddeeff00"),
                           NO_T("Basic 00112233445566778899aabbccddeeff"), NO_T("Bearer 00112233445566778899aabbccddeeff x"),
                           NO_T("Bearer00112233445566778899aabbccddeeff"), ""};
    for (const char *e : malas)
        if (web_bearer(e, t)) return mal(d, n, TXT(ACEPTA), e);
    snprintf(d, n, TXT(N_128_BITS_EN_HEXADECIMAL_NADA_DE));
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
        if (web_sesion_comprobar(s, t, t0) != SES_NINGUNA) return mal(d, n, TXT(SIN_ABRIR_NO_DA_NINGUNA));
        web_sesion_abrir(s, t, t0);
        if (web_sesion_comprobar(s, otro, t0 + 10) != SES_OTRA) return mal(d, n, TXT(ACEPTA_OTRO_CODIGO));
        if (web_sesion_comprobar(s, t, t0 + WEB_SESION_MS - 1) != SES_VALIDA) return mal(d, n, TXT(CADUCA_ANTES_DE_5_MIN));
        // El uso renueva los 5 min.
        uint32_t t1 = t0 + WEB_SESION_MS - 1;
        if (web_sesion_quedan_ms(s, t1) != WEB_SESION_MS) return mal(d, n, TXT(USARLA_NO_RENUEVA_LOS_5_MIN));
        if (web_sesion_comprobar(s, t, t1 + WEB_SESION_MS - 1) != SES_VALIDA) return mal(d, n, TXT(CADUCA_ANTES_RENOVADA));
        uint32_t t2 = t1 + WEB_SESION_MS - 1;
        if (web_sesion_comprobar(s, t, t2 + WEB_SESION_MS) != SES_CADUCADA) return mal(d, n, TXT(NO_CADUCA_A_LOS_5_MIN));
        if (s.abierta || web_sesion_comprobar(s, t, t2 + WEB_SESION_MS + 1) != SES_NINGUNA)
            return mal(d, n, TXT(TRAS_CADUCAR_SIGUE_ABIERTA));
        uint8_t cero[WEB_SESION_TAM] = {0};
        if (memcmp(s.token, cero, sizeof(cero))) return mal(d, n, TXT(EL_CODIGO_NO_SE_BORRA_AL_CADUCAR));
        web_sesion_abrir(s, t, t0);
        web_sesion_cerrar(s);
        if (web_sesion_comprobar(s, t, t0 + 1) != SES_NINGUNA) return mal(d, n, TXT(SALIR_NO_LA_CIERRA));
    }
    snprintf(d, n, TXT(N_5_MIN_SIN_USO_CADA_PETICION_LOS));
    return true;
}

// --- 7. Tiempos del punto de acceso ----------------------------------------------------------------------------
static bool w_tiempos(char *d, size_t n)
{
    const uint32_t bases[] = {5000u, 0xFFFFFFFFu - 100000u};
    for (uint32_t t0 : bases) {
        if (web_ap_apagar(t0, t0, t0 + WEB_AP_INACTIVO_MS - 1) != WA_SEGUIR) return mal(d, n, TXT(SE_APAGA_ANTES_DE_10_MIN));
        if (web_ap_apagar(t0, t0, t0 + WEB_AP_INACTIVO_MS) != WA_INACTIVO) return mal(d, n, TXT(NO_SE_APAGA_A_LOS_10_MIN_SIN_USO));
        // Usándolo cada 9 min, aguanta hasta los 30 min y ni uno más.
        uint32_t ult = t0 + WEB_AP_MAX_MS - 60000u;
        if (web_ap_apagar(t0, ult, t0 + WEB_AP_MAX_MS - 1) != WA_SEGUIR) return mal(d, n, TXT(SE_APAGA_ANTES_DE_30_MIN));
        if (web_ap_apagar(t0, ult, t0 + WEB_AP_MAX_MS) != WA_MAXIMO) return mal(d, n, TXT(PASA_DE_30_MIN));
        if (web_ap_quedan_ms(t0, t0, t0) != WEB_AP_INACTIVO_MS) return mal(d, n, TXT(TIEMPO_QUE_QUEDA_AL_EMPEZAR));
        if (web_ap_quedan_ms(t0, ult, t0 + WEB_AP_MAX_MS - 1000u) != 1000u) return mal(d, n, TXT(TIEMPO_QUE_QUEDA_AL_FINAL));
    }
    snprintf(d, n, TXT(N_10_MIN_SIN_USO_Y_30_MIN_COMO));
    return true;
}

// --- 8. Huella del certificado -------------------------------------------------------------------------------
static bool w_huella(char *d, size_t n)
{
    uint8_t h[32];
    for (int i = 0; i < 32; i++) h[i] = (uint8_t)(i * 7 + 0xA0);
    char t[WEB_HUELLA_TXT];
    web_huella_txt(h, t, 0);
    if (strlen(t) != 95 || strncmp(t, NO_T("A0:A7:AE:B5:"), 12) || strcmp(t + 93, "79")) return mal(d, n, "«%s»", t);
    web_huella_txt(h, t, 8);
    int saltos = 0;
    for (const char *p = t; *p; p++) saltos += *p == '\n';
    if (saltos != 3 || t[23] != '\n') return mal(d, n, TXT(EN_4_LINEAS_SALTOS), saltos);
    snprintf(d, n, TXT(SHA_256_EN_32_PARES_AB_CD_COMO));
    return true;
}

// --- 9. API: notas ----------------------------------------------------------------------------------------------
static bool w_api_notas(char *d, size_t n)
{
    BaseDatos bd;
    DeshacerWeb dw;
    JsonDocument doc(&s_asig);
    int e = 0;
    if (api(bd, true, "/api/nota", "", NO_T("{\"t\":\"Ñandú\",\"x\":\"Corre muchísimo\",\"c\":2}"), &e, doc, dw) != API_GUARDAR ||
        e != 200 || !(doc["ok"] | false))
        return mal(d, n, TXT(CREAR), e);
    uint32_t id = doc["id"] | 0u;
    web_olvidar(dw);
    api(bd, true, "/api/nota", "", NO_T("{\"t\":\"árbol\",\"x\":\"Regar\"}"), &e, doc, dw);
    web_olvidar(dw);
    if (api(bd, false, "/api/notas", "", nullptr, &e, doc, dw) != API_RESPONDER || e != 200) return mal(d, n, TXT(LISTA), e);
    JsonArrayConst l = doc["notas"];
    if (l.size() != 2 || strcmp(l[0]["t"] | "", NO_T("árbol")) || strcmp(l[1]["t"] | "", NO_T("Ñandú")) || (l[1]["c"] | 0) != 2)
        return mal(d, n, TXT(LISTA_MAL_ORDEN_O_COLORES));
    if (!l[0]["x"].isNull()) return mal(d, n, TXT(LA_LISTA_LLEVA_EL_TEXTO_ENTERO));
    char q[24];
    snprintf(q, sizeof(q), "id=%u", (unsigned)id);
    api(bd, false, "/api/nota", q, nullptr, &e, doc, dw);
    if (e != 200 || strcmp(doc["x"] | "", NO_T("Corre muchísimo"))) return mal(d, n, TXT(VER), e);
    // Vacía, demasiado larga, mal formada, una que no existe.
    if (api(bd, true, "/api/nota", "", NO_T("{\"t\":\"  \",\"x\":\"\\n\"}"), &e, doc, dw) != API_RESPONDER || e != 400)
        return mal(d, n, TXT(ACEPTA_UNA_NOTA_VACIA));
    char *largo = (char *)mem_reservar(4200);
    if (!largo) return mal(d, n, TXT(SIN_MEMORIA));
    memcpy(largo, "{\"x\":\"", 6);
    memset(largo + 6, 'a', 4001);
    memcpy(largo + 6 + 4001, "\"}", 3);
    ResultadoApi rl = api(bd, true, "/api/nota", "", largo, &e, doc, dw);
    mem_liberar(largo);
    if (rl != API_RESPONDER || e != 400) return mal(d, n, TXT(ACEPTA_4001_LETRAS), e);
    if (api(bd, true, "/api/nota", "", "{\"t\":", &e, doc, dw) != API_RESPONDER || e != 400) return mal(d, n, TXT(JSON_ROTO), e);
    if (api(bd, true, "/api/nota", "", "{\"id\":999,\"t\":\"x\"}", &e, doc, dw) != API_RESPONDER || e != 404)
        return mal(d, n, TXT(CAMBIA_UNA_QUE_NO_EXISTE));
    if (api(bd, false, "/api/nota", "id=999", nullptr, &e, doc, dw) != API_RESPONDER || e != 404) return mal(d, n, TXT(VER_INEXISTENTE));
    // Cambiar y borrar.
    char c[96];
    snprintf(c, sizeof(c), NO_T("{\"id\":%u,\"t\":\"Ñandú\",\"x\":\"Ave\",\"c\":9}"), (unsigned)id);
    if (api(bd, true, "/api/nota", "", c, &e, doc, dw) != API_GUARDAR || e != 200) return mal(d, n, TXT(CAMBIAR), e);
    web_olvidar(dw);
    int i = bd.indice_nota(id);
    if (i < 0 || strcmp(bd.notas[i].texto.c(), NO_T("Ave")) || bd.notas[i].color != 0 || bd.notas.size() != 2)
        return mal(d, n, TXT(EL_CAMBIO_NO_QUEDA_O_EL_COLOR_9));
    snprintf(c, sizeof(c), "{\"id\":%u}", (unsigned)id);
    if (api(bd, true, "/api/nota/borrar", "", c, &e, doc, dw) != API_GUARDAR || e != 200 || bd.notas.size() != 1)
        return mal(d, n, TXT(BORRAR_2), e);
    web_olvidar(dw);
    if (api(bd, false, "/api/nada", "", nullptr, &e, doc, dw) != API_RESPONDER || e != 404) return mal(d, n, TXT(RUTA_INEXISTENTE), e);
    snprintf(d, n, TXT(CREAR_LISTA_EN_ORDEN_Y_SIN_EL));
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
    if (api(bd, true, "/api/clave", "", c1, &e, doc, dw) != API_GUARDAR || e != 200) return mal(d, n, TXT(CREAR), e);
    uint32_t id = doc["id"] | 0u;
    web_olvidar(dw);
    api(bd, true, "/api/clave", "", "{\"w\":\"google.com\",\"u\":\"luis\",\"p\":\"Otra-Falsa-2\"}", &e, doc, dw);
    web_olvidar(dw);
    // El mismo usuario en la misma web (aunque cambien la URL y las mayúsculas): no.
    if (api(bd, true, "/api/clave", "", "{\"w\":\"www.google.com\",\"u\":\"ANA@ejemplo.es\",\"p\":\"x\"}", &e, doc, dw) !=
            API_RESPONDER ||
        e != 409)
        return mal(d, n, TXT(DEJA_REPETIR_EL_USUARIO), e);
    if (api(bd, true, "/api/clave", "", NO_T("{\"w\":\" \",\"u\":\"x\"}"), &e, doc, dw) != API_RESPONDER || e != 400)
        return mal(d, n, TXT(ACEPTA_SIN_WEB));
    if (api(bd, true, "/api/clave", "", NO_T("{\"w\":\"x.com\",\"u\":\" \",\"p\":\"\"}"), &e, doc, dw) != API_RESPONDER || e != 400)
        return mal(d, n, TXT(ACEPTA_SIN_USUARIO_NI_CONTRASENA));
    // La lista: agrupada por web y SIN contraseñas.
    PeticionApi p = {false, "/api/claves", "", nullptr, 0, 0};
    RespuestaWeb r;
    web_api(bd, p, r, dw);
    bool con_clave = r.cuerpo && (strstr(r.cuerpo, NO_T("Cl@ve")) || strstr(r.cuerpo, NO_T("Otra-Falsa")) || strstr(r.cuerpo, "\"p\""));
    doc.clear();
    if (r.cuerpo) deserializeJson(doc, r.cuerpo, r.n);
    web_respuesta_soltar(r);
    if (con_clave) return mal(d, n, TXT(LA_LISTA_LLEVA_CONTRASENAS));
    JsonArrayConst s = doc["sitios"];
    if (s.size() != 1 || strcmp(s[0]["s"] | "", "google.com") || s[0]["e"].size() != 2) return mal(d, n, TXT(NO_AGRUPA_POR_WEB));
    char q[24];
    snprintf(q, sizeof(q), "id=%u", (unsigned)id);
    api(bd, false, "/api/clave", q, nullptr, &e, doc, dw);
    if (e != 200 || strcmp(doc["p"] | "", NO_T("Cl@ve-Falsa-1")) || strcmp(doc["o"] | "", "nota")) return mal(d, n, TXT(VER), e);
    // Cambiar la contraseña (el mismo usuario y la misma web, en su propia entrada: sí).
    char c[160];
    snprintf(c, sizeof(c), "{\"id\":%u,\"w\":\"google.com\",\"u\":\"ana@ejemplo.es\",\"p\":\"Nueva-Falsa-3\"}", (unsigned)id);
    if (api(bd, true, "/api/clave", "", c, &e, doc, dw) != API_GUARDAR || e != 200) return mal(d, n, TXT(CAMBIAR), e);
    web_olvidar(dw);
    if (strcmp(bd.entradas[bd.indice_entrada(id)].clave.c(), NO_T("Nueva-Falsa-3"))) return mal(d, n, TXT(EL_CAMBIO_NO_QUEDA));
    // (V3, 6.3) Cualquier cambio de contraseña, también desde la web, guarda la antigua.
    const Entrada &ec = bd.entradas[bd.indice_entrada(id)];
    if (ec.historial.size() != 1 || strcmp(ec.historial[0].clave.c(), NO_T("Cl@ve-Falsa-1")))
        return mal(d, n, TXT(AL_CAMBIARLA_DESDE_LA_WEB_LA));
    snprintf(c, sizeof(c), "{\"id\":%u}", (unsigned)id);
    if (api(bd, true, "/api/clave/borrar", "", c, &e, doc, dw) != API_GUARDAR || bd.entradas.size() != 1)
        return mal(d, n, TXT(BORRAR_2), e);
    web_olvidar(dw);
    snprintf(d, n, TXT(CREAR_SIN_REPETIR_USUARIO_LISTA));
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
    if (!web_archivo_anadir(bd, "a.txt", 3, "0123456789abcdef", 1, dw)) return mal(d, n, TXT(ANADIR_ARCHIVO));
    uint32_t arch = bd.archivos.back().id;
    web_olvidar(dw);
    uint8_t antes[HASH_TAM], despues[HASH_TAM];
    if (!huella_bd(bd, antes)) return mal(d, n, TXT(SIN_MEMORIA));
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
        if (api(bd, true, o.ruta, "", c, &e, doc, dw) != API_GUARDAR) return mal(d, n, TXT(NO_PIDE_GUARDAR), o.ruta, e);
        web_deshacer(bd, dw);   // la tarjeta «falla»
        if (!huella_bd(bd, despues)) return mal(d, n, TXT(SIN_MEMORIA));
        if (memcmp(antes, despues, HASH_TAM)) return mal(d, n, TXT(DESHACER_NO_LO_DEJA_IGUAL), o.ruta);
    }
    // Archivo nuevo.
    if (!web_archivo_anadir(bd, "b.md", 3, "fedcba9876543210", 1, dw)) return mal(d, n, TXT(ANADIR_ARCHIVO_2));
    web_deshacer(bd, dw);
    if (!huella_bd(bd, despues) || memcmp(antes, despues, HASH_TAM)) return mal(d, n, TXT(DESHACER_UN_ARCHIVO_NUEVO));
    cripto_borrar(antes, sizeof(antes));
    cripto_borrar(despues, sizeof(despues));
    snprintf(d, n, TXT(LOS_9_CAMBIOS_POSIBLES_VUELVEN_A));
    return true;
}

// --- 12. Lector de CSV ----------------------------------------------------------------------------------------
static bool w_csv_lector(char *d, size_t n)
{
    // La marca BOM (EF BB BF) va como bytes sueltos: no es un texto de la pantalla (prueba_fuentes.py).
    static const char RESTO[] = NO_T(
        "a,b,c\r\n"
        "\"uno, dos\",\"di \"\"hola\"\"\",\"línea 1\nlínea 2\"\r\n"
        "\n"
        "sin,comillas,\n"
        "x,,\"\"");
    char CSV[3 + sizeof(RESTO)];
    CSV[0] = (char)0xEF;
    CSV[1] = (char)0xBB;
    CSV[2] = (char)0xBF;
    memcpy(CSV + 3, RESTO, sizeof(RESTO));
    LectorCsv l(CSV, sizeof(CSV) - 1);
    if (!l.memoria()) return mal(d, n, TXT(SIN_MEMORIA));
    if (!l.fila() || l.campos() != 3 || strcmp(l.campo(0), "a")) return mal(d, n, TXT(CABECERA_LA_MARCA_BOM));
    if (!l.fila() || l.campos() != 3 || strcmp(l.campo(0), NO_T("uno, dos")) || strcmp(l.campo(1), NO_T("di \"hola\"")) ||
        strcmp(l.campo(2), NO_T("línea 1\nlínea 2")))
        return mal(d, n, TXT(COMILLAS_COMAS_O_SALTOS_DE_LINEA));
    if (!l.fila() || l.campos() != 3 || strcmp(l.campo(1), "comillas") || l.campo(2)[0]) return mal(d, n, TXT(LINEA_EN_BLANCO_O_CAMPO_VACIO_AL));
    if (!l.fila() || l.campos() != 3 || strcmp(l.campo(0), "x") || l.campo(1)[0] || l.campo(2)[0]) return mal(d, n, TXT(ULTIMA_FILA_SIN_SALTO));
    if (l.fila() || l.roto()) return mal(d, n, TXT(LEE_DE_MAS));
    static const char ROTO[] = NO_T("a,b\n\"sin cerrar,x\n");
    LectorCsv r(ROTO, sizeof(ROTO) - 1);
    if (!r.fila() || r.fila() || !r.roto()) return mal(d, n, TXT(NO_VE_UNAS_COMILLAS_SIN_CERRAR));
    static const char FINAL[] = "a,b,";
    LectorCsv f(FINAL, sizeof(FINAL) - 1);
    if (!f.fila() || f.campos() != 3) return mal(d, n, TXT(A_B_AL_FINAL_CAMPOS), (unsigned)f.campos());
    snprintf(d, n, TXT(BOM_R_N_COMILLAS_CON_COMAS_Y));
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
             NO_T("username,password,url,name,note\n"                                // otro orden
             "ana,Igual-1,https://www.google.com/,google.com,\n"                 // repetida
             "ana,Nueva-3,https://banco.es/login,Mi banco,\n"                    // otra contraseña: no se toca
             "luis,\"Con,coma\",https://www.google.com/,google.com,\"nota\n2\"\n"// nueva, mismo sitio
             "LUIS,Otra,google.com,,\n"                                           // dentro del CSV: distinta
             ",,https://vacia.com,,\n"                                            // vacía
             "pepe,%s,https://larga.com,,\n"                                      // contraseña de 121: no
             "eva,Eva-4,https://tienda.es,Tienda,\n"),                             // nueva
             largo);
    size_t antes = bd.entradas.size();
    if (api(bd, true, "/api/csv", "", csv, &e, doc, dw) != API_GUARDAR || e != 200) return mal(d, n, TXT(IMPORTAR), e);
    web_olvidar(dw);
    if ((doc["filas"] | 0) != 7 || (doc["nuevas"] | 0) != 2 || (doc["repetidas"] | 0) != 1 || (doc["distintas"] | 0) != 2 ||
        (doc["vacias"] | 0) != 1 || (doc["largas"] | 0) != 1)
        return mal(d, n, TXT(RESUMEN_FILAS_NUEVAS_REPETIDAS),
                   doc["filas"] | 0, doc["nuevas"] | 0, doc["repetidas"] | 0, doc["distintas"] | 0, doc["vacias"] | 0,
                   doc["largas"] | 0);
    if (bd.entradas.size() != antes + 2 || doc["avisos"].size() != 3) return mal(d, n, TXT(ANADE_DE_MAS_O_FALTAN_AVISOS));
    const Entrada &luis = bd.entradas[antes];
    if (strcmp(luis.clave.c(), NO_T("Con,coma")) || strcmp(luis.nota.c(), "nota\n2") || !luis.nombre.vacio())
        return mal(d, n, TXT(LOS_CAMPOS_DE_UNA_FILA_NO_QUEDAN));
    if (strcmp(bd.entradas[antes + 1].nombre.c(), NO_T("Tienda"))) return mal(d, n, TXT(EL_NOMBRE_NO_SE_GUARDA));
    if (strcmp(bd.entradas[1].clave.c(), NO_T("Vieja-2"))) return mal(d, n, TXT(HA_PISADO_UNA_CONTRASENA_QUE_YA));
    // Otra vez el mismo: todo repetido, nada que guardar.
    if (api(bd, true, "/api/csv", "", csv, &e, doc, dw) != API_RESPONDER || (doc["nuevas"] | 1) != 0) return mal(d, n, TXT(IMPORTA_DOS_VECES));
    // No es de Google o está cortado: no se toca nada.
    uint8_t h1[HASH_TAM], h2[HASH_TAM];
    huella_bd(bd, h1);
    if (api(bd, true, "/api/csv", "", "nombre,clave\na,b\n", &e, doc, dw) != API_RESPONDER || e != 400)
        return mal(d, n, TXT(ACEPTA_UN_CSV_QUE_NO_ES_DE));
    if (api(bd, true, "/api/csv", "", NO_T("name,url,username,password\nz,https://z.com,z,\"sin cerrar\n"), &e, doc, dw) !=
            API_RESPONDER ||
        e != 400)
        return mal(d, n, TXT(ACEPTA_UN_CSV_CORTADO));
    huella_bd(bd, h2);
    if (memcmp(h1, h2, HASH_TAM)) return mal(d, n, TXT(UN_CSV_MALO_CAMBIA_LA_BOVEDA));
    // La cabecera de Firefox también vale (url, username y password).
    if (api(bd, true, "/api/csv", "", "\"url\",\"username\",\"password\",\"httpRealm\"\n\"https://f.org\",\"f\",\"F-5\",\"\"\n",
            &e, doc, dw) != API_GUARDAR ||
        (doc["nuevas"] | 0) != 1)
        return mal(d, n, TXT(LA_CABECERA_DE_FIREFOX_NO_VALE));
    web_olvidar(dw);
    snprintf(d, n, TXT(N_2_NUEVAS_1_REPETIDA_2_CON_OTRA));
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
        return mal(d, n, TXT(UNA_CONTRASENA_NUEVA_DESDE_LA));
    // El CSV: lo nuevo, al grupo «Google»; la que ya está en «Mías» no se repite.
    static const char CSV1[] = "name,url,username,password\n"
                               "google.com,https://www.google.com/,ana,Mia-1\n"
                               "google.com,https://www.google.com/,luis,G-1\n"
                               "Tienda,https://tienda.es,eva,G-2\n";
    if (api(bd, true, "/api/csv", "", CSV1, &e, doc, dw) != API_GUARDAR || (doc["nuevas"] | 0) != 2 ||
        (doc["repetidas"] | 0) != 1)
        return mal(d, n, TXT(IMPORTAR_NUEVAS_Y_REPETIDAS), doc["nuevas"] | 0, doc["repetidas"] | 0);
    web_olvidar(dw);
    if (bd.entradas.size() != 3 || bd.entradas[0].origen != ORIGEN_MIA || bd.entradas[1].origen != ORIGEN_GOOGLE ||
        bd.entradas[2].origen != ORIGEN_GOOGLE)
        return mal(d, n, TXT(LO_IMPORTADO_NO_VA_A_GOOGLE_O_LO));
    // Otra vez el CSV, con cambios: solo se añade lo nuevo; la que cambió de contraseña no se toca (se avisa).
    static const char CSV2[] = "name,url,username,password\n"
                               "google.com,https://www.google.com/,ana,Mia-1\n"
                               "google.com,https://www.google.com/,luis,G-1-cambiada\n"
                               "Tienda,https://tienda.es,eva,G-2\n"
                               "Banco,https://banco.es,yo,G-3\n";
    if (api(bd, true, "/api/csv", "", CSV2, &e, doc, dw) != API_GUARDAR || (doc["nuevas"] | 0) != 1 ||
        (doc["repetidas"] | 0) != 2 || (doc["distintas"] | 0) != 1)
        return mal(d, n, TXT(IMPORTAR_OTRA_VEZ_NUEVAS),
                   doc["nuevas"] | 0, doc["repetidas"] | 0, doc["distintas"] | 0);
    web_olvidar(dw);
    if (bd.entradas.size() != 4 || strcmp(bd.entradas[1].clave.c(), "G-1") || bd.entradas[3].origen != ORIGEN_GOOGLE)
        return mal(d, n, TXT(AL_IMPORTAR_OTRA_VEZ_REPITE_O));
    // La lista de la web: cada web en su grupo (google.com sale en los dos, cada vez con su usuario).
    api(bd, false, "/api/claves", "", nullptr, &e, doc, dw);
    JsonArrayConst ss = doc["sitios"];
    int gm = buscar_sitio(ss, ORIGEN_MIA, "google.com"), gg = buscar_sitio(ss, ORIGEN_GOOGLE, "google.com");
    if (e != 200 || (doc["mias"] | 0) != 1 || (doc["google"] | 0) != 3 || ss.size() != 4 || gm < 0 || gg < 0 ||
        ss[gm]["e"].size() != 1 || strcmp(ss[gm]["e"][0]["u"] | "", "ana") || ss[gg]["e"].size() != 1 ||
        strcmp(ss[gg]["e"][0]["u"] | "", "luis") || buscar_sitio(ss, ORIGEN_GOOGLE, "banco.es") < 0 ||
        buscar_sitio(ss, ORIGEN_MIA, "banco.es") >= 0)
        return mal(d, n, TXT(LA_LISTA_DE_LA_WEB_NO_SEPARA_LOS));
    // Editar una de Google desde la web: sigue en «Google»; con "mias":true pasa a «Mías».
    uint32_t id_eva = bd.entradas[2].id;
    char c[200], q[24];
    snprintf(c, sizeof(c), "{\"id\":%u,\"w\":\"tienda.es\",\"u\":\"eva\",\"p\":\"G-2b\"}", (unsigned)id_eva);
    api(bd, true, "/api/clave", "", c, &e, doc, dw);
    web_olvidar(dw);
    snprintf(q, sizeof(q), "id=%u", (unsigned)id_eva);
    api(bd, false, "/api/clave", q, nullptr, &e, doc, dw);
    if (e != 200 || (doc["g"] | 9) != ORIGEN_GOOGLE || strcmp(doc["p"] | "", NO_T("G-2b")))
        return mal(d, n, TXT(AL_EDITARLA_UNA_DE_GOOGLE_CAMBIA));
    snprintf(c, sizeof(c), "{\"id\":%u,\"w\":\"tienda.es\",\"u\":\"eva\",\"p\":\"G-2b\",\"mias\":true}", (unsigned)id_eva);
    api(bd, true, "/api/clave", "", c, &e, doc, dw);
    web_olvidar(dw);
    if (e != 200 || bd.entradas[2].origen != ORIGEN_MIA) return mal(d, n, TXT(PASAR_A_MIS_CONTRASENAS_NO));
    // «Borrar todas las de Google» (en el T-Deck): quedan solo las mías; deshacer lo deja todo igual.
    uint8_t h1[HASH_TAM], h2[HASH_TAM];
    huella_bd(bd, h1);
    VectorSeguro<EntradaQuitada> quitadas;
    size_t k = bd_quitar_grupo(bd, ORIGEN_GOOGLE, quitadas);
    bool solo_mias = k == 2 && bd.entradas.size() == 2;
    for (const Entrada &x : bd.entradas) solo_mias = solo_mias && x.origen == ORIGEN_MIA;
    bd_devolver_grupo(bd, quitadas);
    huella_bd(bd, h2);
    if (!solo_mias) return mal(d, n, TXT(BORRAR_TODAS_LAS_DE_GOOGLE_TOCA));
    if (memcmp(h1, h2, HASH_TAM)) return mal(d, n, TXT(DESHACER_EL_BORRADO_NO_LO_DEJA));
    snprintf(d, n, TXT(IMPORTA_A_GOOGLE_SIN_REPETIR));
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
        return mal(d, n, TXT(LAS_OPCIONES_DE_POR_DEFECTO_NO), e);
    // 16 caracteres, abc y 123, «- _», sin parecidos (sin l, o, 0 ni 1).
    char p1[GEN_SALIDA_MAX] = "";
    ResultadoApi res = api(bd, true, "/api/generar", "", "{\"l\":16,\"j\":6,\"s\":1,\"sp\":1}", &e, doc, dw);
    snprintf(p1, sizeof(p1), "%s", doc["p"] | "");
    if (res != API_RESPONDER || e != 200) return mal(d, n, TXT(NO_GENERA), e, doc["error"] | "");
    if (strlen(p1) != 16 || strspn(p1, "abcdefghijkmnpqrstuvwxyz23456789-_") != 16 || !strpbrk(p1, "-_") ||
        !strpbrk(p1, "23456789") || !strpbrk(p1, "abcdefghijkmnpqrstuvwxyz"))
        return mal(d, n, TXT(CON_16_ABC_123_Y_SIN_PARECIDOS), (unsigned)strlen(p1));
    if (bd.gen.largo != 16 || bd.gen.juegos != (GEN_MINUS | GEN_CIFRAS) || bd.gen.simbolos != GEN_SIM_GUIONES ||
        !bd.gen.sin_parecidos)
        return mal(d, n, TXT(LAS_OPCIONES_DEL_NAVEGADOR_NO_SE));
    api(bd, true, "/api/generar", "", "{\"l\":16,\"j\":6,\"s\":1,\"sp\":1}", &e, doc, dw);
    if (e != 200 || !strcmp(p1, doc["p"] | "")) return mal(d, n, TXT(DOS_VECES_SEGUIDAS_SALE_LA_MISMA));
    // «Los míos»: solo cuentan los signos; sin ninguno, avisa.
    api(bd, true, "/api/generar", "", NO_T("{\"j\":7,\"s\":3,\"m\":\"a!?b 1\",\"sp\":0}"), &e, doc, dw);
    const char *p = doc["p"] | "";
    if (e != 200 || strcmp(doc["m"] | "", "!?") || strcmp(bd.gen.mios, "!?") ||
        strspn(p, NO_T("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!?")) != 16 || !strpbrk(p, "!?"))
        return mal(d, n, TXT(CON_LOS_MIOS_A_B_1_NO_SALEN_SOLO), e);
    api(bd, true, "/api/generar", "", "{\"s\":3,\"m\":\"abc\"}", &e, doc, dw);
    if (e != 400 || !strstr(doc["error"] | "", TXT(LOS_MIOS))) return mal(d, n, TXT(LOS_MIOS_SIN_SIGNOS_VALIDOS_NO), e);
    api(bd, true, "/api/generar", "", NO_T("{no es json"), &e, doc, dw);
    if (e != 400) return mal(d, n, TXT(ACEPTA_DATOS_ROTOS), e);
    // Valores raros: se arreglan (largo de 8 a 64, al menos letras o números).
    api(bd, true, "/api/generar", "", "{\"l\":500,\"j\":0,\"s\":2}", &e, doc, dw);
    p = doc["p"] | "";
    if (e != 200 || strlen(p) != GEN_LARGO_MAX || (doc["j"] | 0) != (GEN_MAYUS | GEN_MINUS | GEN_CIFRAS))
        return mal(d, n, TXT(UN_LARGO_DE_500_O_SIN_LETRAS_NI));
    cripto_borrar(p1, sizeof(p1));
    if (!bd.entradas.empty()) return mal(d, n, TXT(GENERAR_HA_GUARDADO_ALGO_EN_LAS));
    snprintf(d, n, TXT(N_16_CON_ABC_123_Y_SIN_PARECIDOS));
    return true;
}

static bool w_archivos(char *d, size_t n)
{
    char nombre[BD_MAX_NOMBRE_ARCH * 4 + 1];
    const char *datos = nullptr, *err = "";
    size_t nd = 0;
    static const char BIEN[] = NO_T("Lista de la compra ñ.TXT\r\nleche\nhuevos\n");
    if (!web_subida_leer(BIEN, sizeof(BIEN) - 1, nombre, sizeof(nombre), &datos, &nd, &err) ||
        strcmp(nombre, NO_T("Lista de la compra ñ.TXT")) || nd != 13 || strncmp(datos, "leche", 5))
        return mal(d, n, TXT(NO_LEE_UNA_SUBIDA_BUENA), err);
    // UTF-8 roto a propósito (bytes sueltos: no es un texto de la pantalla, prueba_fuentes.py).
    static const char UTF8_ROTO[] = {'x', '.', 't', 'x', 't', '\n', (char)0xC3, '(', 0};
    struct {
        const char *cuerpo;
        size_t n;
    } malas[] = {
        {NO_T("sin salto"), 9},       {"\nhola", 5},           {"a/b.txt\nx", 9},        {"virus.exe\nx", 11},
        {"..\nx", 4},           {"x.txt\na\0b", 9},      {UTF8_ROTO, 8},                {"x\x01.txt\nx", 8},
    };
    for (auto &m : malas)
        if (web_subida_leer(m.cuerpo, m.n, nombre, sizeof(nombre), &datos, &nd, &err)) return mal(d, n, TXT(ACEPTA_UNA_SUBIDA_MALA));
    // Más de 64 KB: no.
    size_t gran = WEB_ARCHIVO_MAX + 7;
    char *g = (char *)mem_reservar(gran + 1);
    if (!g) return mal(d, n, TXT(SIN_MEMORIA));
    memset(g, 'a', gran);
    memcpy(g, "a.txt\n", 6);
    g[gran] = 0;
    bool acepta = web_subida_leer(g, gran, nombre, sizeof(nombre), &datos, &nd, &err);
    g[WEB_ARCHIVO_MAX + 6] = 0;   // justo 64 KB: sí
    bool justo = web_subida_leer(g, WEB_ARCHIVO_MAX + 6, nombre, sizeof(nombre), &datos, &nd, &err);
    mem_liberar(g);
    if (acepta || !justo) return mal(d, n, TXT(LIMITE_DE_64_KB_MAL));
    // Índice: alta, lista en orden, borrar.
    BaseDatos bd;
    DeshacerWeb dw;
    if (!web_archivo_anadir(bd, "zeta.md", 10, "00000000000000aa", 5, dw) || !web_archivo_anadir(bd, NO_T("Árbol.txt"), 20, "00000000000000bb", 6, dw))
        return mal(d, n, TXT(NO_ANADE_AL_INDICE));
    if (web_archivo_anadir(bd, "x.txt", 1, NO_T("00000000000000GG"), 1, dw)) return mal(d, n, TXT(ACEPTA_UN_ID_RARO));
    web_olvidar(dw);
    JsonDocument doc(&s_asig);
    int e = 0;
    api(bd, false, "/api/archivos", "", nullptr, &e, doc, dw);
    JsonArrayConst a = doc["archivos"];
    if (e != 200 || a.size() != 2 || strcmp(a[0]["n"] | "", NO_T("Árbol.txt")) || (a[0]["t"] | 0) != 20 || !a[0]["f"].isNull())
        return mal(d, n, TXT(LISTA_MAL_ORDEN_TAMANO_O_ENSENA));
    char c[40];
    snprintf(c, sizeof(c), "{\"id\":%u}", (unsigned)(a[1]["id"] | 0u));
    if (api(bd, true, "/api/archivo/borrar", "", c, &e, doc, dw) != API_GUARDAR || bd.archivos.size() != 1 ||
        strcmp(dw.arch.fid, "00000000000000aa"))
        return mal(d, n, TXT(BORRAR_NO_DICE_QUE_ARCHIVO));
    web_olvidar(dw);
    // Para bajarlo: nombre con ñ y comillas.
    char disp[400];
    web_disposicion(NO_T("Mi \"lista\" ñ.txt"), disp, sizeof(disp));
    if (strcmp(disp, NO_T("attachment; filename=\"Mi _lista_ __.txt\"; filename*=UTF-8''Mi%20%22lista%22%20%C3%B1.txt")))
        return mal(d, n, TXT(CONTENT_DISPOSITION), disp);
    snprintf(d, n, TXT(NOMBRE_TXT_MD_CSV_64_KB_UTF_8));
    return true;
}

// --- 14b. Grabaciones (0.7.8): la lista para la web ------------------------------------------------------------
static bool w_grabaciones(char *d, size_t n)
{
    BaseDatos bd;
    DeshacerWeb dw;
    const char *nombres[3] = {NO_T("Primera"), NO_T("Grabando ahora"), NO_T("Tercera «ñ»")};
    for (int i = 0; i < 3; i++) {
        GrabacionBd g;
        g.id = bd.nuevo_id();
        g.fecha = 1796000000u + (uint32_t)i;
        g.bytes = 32000u * (uint32_t)(i + 1);
        g.estado = i == 1 ? GRAB_GRABANDO : GRAB_LISTA;
        g.recuperada = i == 2;
        snprintf(g.fid, sizeof(g.fid), "00000000000000a%u", (unsigned)i);
        if (!g.nombre.poner(nombres[i], BD_MAX_NOMBRE_GRAB)) return mal(d, n, TXT(SIN_MEMORIA));
        bd.grabaciones.push_back(std::move(g));
    }
    JsonDocument doc(&s_asig);
    int e = 0;
    api(bd, false, "/api/grabaciones", "", nullptr, &e, doc, dw);
    JsonArrayConst a = doc["grabaciones"];
    if (e != 200 || a.size() != 2) return mal(d, n, TXT(LISTA_MAL_SALE_LA_QUE_SE_ESTA), e, (unsigned)a.size());
    if (strcmp(a[0]["n"] | "", NO_T("Tercera «ñ»")) || (a[0]["ms"] | 0u) != 3000u || (a[0]["r"] | 0) != 1 ||
        strcmp(a[1]["n"] | "", NO_T("Primera")) || (a[1]["ms"] | 0u) != 1000u || !a[1]["r"].isNull() || !a[0]["f"].isNull())
        return mal(d, n, TXT(ORDEN_DURACION_RECUPERADA_MAL_O));
    char disp[400];
    web_disposicion(NO_T("Reunión «ñ».wav"), disp, sizeof(disp));
    if (!strstr(disp, ".wav\"") || !strstr(disp, "filename*=UTF-8''Reuni%C3%B3n"))
        return mal(d, n, TXT(CONTENT_DISPOSITION_DEL_WAV), disp);
    snprintf(d, n, TXT(LA_MAS_NUEVA_PRIMERO_CON_SU));
    return true;
}

// --- 15. Base de datos versión 4 --------------------------------------------------------------------------------
static bool w_bd_v4(char *d, size_t n)
{
    BaseDatos bd;
    DeshacerWeb dw;
    if (!web_archivo_anadir(bd, "notas.md", 1234, "0123456789abcdef", 77, dw)) return mal(d, n, TXT(ANADIR));
    web_olvidar(dw);
    if (!bd.web_clave.poner(NO_T("TUlJQ2Rn"), BD_MAX_WEB_B64) || !bd.web_cert.poner(NO_T("TUlJQ2Jq"), BD_MAX_WEB_B64))
        return mal(d, n, TXT(SIN_MEMORIA));
    // El modo de Transferir: http por defecto; https se guarda y vuelve.
    if (bd.web_https != 0) return mal(d, n, TXT(UNA_BOVEDA_NUEVA_NO_EMPIEZA_EN));
    bd.web_https = 1;
    size_t m = 0;
    char *j = bd_a_json(bd, &m);
    if (!j) return mal(d, n, TXT(SIN_MEMORIA));
    BaseDatos b2;
    ResultadoBd r = bd_desde_json(b2, j, m);
    mem_liberar(j);
    if (r != BD_OK || b2.archivos.size() != 1 || strcmp(b2.archivos[0].fid, "0123456789abcdef") ||
        strcmp(b2.archivos[0].nombre.c(), "notas.md") || b2.archivos[0].tam != 1234 || strcmp(b2.web_cert.c(), NO_T("TUlJQ2Jq")) ||
        strcmp(b2.web_clave.c(), NO_T("TUlJQ2Rn")) || b2.web_https != 1)
        return mal(d, n, TXT(IDA_Y_VUELTA_MAL_2), (int)r);
    bd.web_https = 0;
    j = bd_a_json(bd, &m);
    if (!j) return mal(d, n, TXT(SIN_MEMORIA));
    bool con_wh = strstr(j, "\"wh\"") != nullptr;
    r = bd_desde_json(b2, j, m);
    mem_liberar(j);
    if (r != BD_OK || b2.web_https != 0 || con_wh) return mal(d, n, TXT(VOLVER_A_HTTP_NO_SE_GUARDA_BIEN));
    // Un id raro o repetido se ignora; la versión 3 (sin archivos) se lee; una más nueva que la de ahora no se abre.
    static const char RARO[] =
        "{\"v\":4,\"arch\":[{\"id\":1,\"f\":\"../../x\",\"n\":\"a\"},{\"id\":2,\"f\":\"0123456789abcdef\",\"n\":\"b\"},"
        "{\"id\":3,\"f\":\"0123456789abcdef\",\"n\":\"c\"}],\"web\":{\"k\":\"<script>\",\"c\":\"QQ==\"}}";
    if (bd_desde_json(b2, RARO, sizeof(RARO) - 1) != BD_OK || b2.archivos.size() != 1 || strcmp(b2.archivos[0].nombre.c(), "b") ||
        !b2.web_clave.vacio())
        return mal(d, n, TXT(ACEPTA_UN_ID_DE_ARCHIVO_RARO_O));
    static const char V3[] = "{\"v\":3,\"notas\":[{\"id\":1,\"t\":\"x\"}]}";
    if (bd_desde_json(b2, V3, sizeof(V3) - 1) != BD_OK || b2.notas.size() != 1 || !b2.archivos.empty())
        return mal(d, n, TXT(NO_LEE_LA_VERSION_3));
    char vn[24];
    snprintf(vn, sizeof(vn), "{\"v\":%d}", BD_VERSION + 1);
    if (bd_desde_json(b2, vn, strlen(vn)) != BD_VERSION_NUEVA) return mal(d, n, TXT(ABRE_UNA_VERSION_MAS_NUEVA));
    if (b2.web_https != 0) return mal(d, n, TXT(LA_VERSION_3_NO_EMPIEZA_EN_HTTP));
    snprintf(d, n, TXT(VERSION_ARCHIVOS_CERTIFICADO_Y), BD_VERSION,
             BD_VERSION + 1);
    return true;
}


// --- Entrar: contraseña web o código QR (lo que manda la página) ---------------------------------------------
static bool w_entrar(char *d, size_t n)
{
    char c[WEB_CLAVE_NORM];
    uint8_t q[WEB_QR_TAM];
    bool v = false;
    static const char CUERPO1[] = NO_T("{\"clave\":\"CI2F m6e2-XTPP-ad7n\"}");
    if (web_entrar_leer(CUERPO1, sizeof(CUERPO1) - 1, c, q, &v) != ENT_CLAVE || !v || strcmp(c, "ci2fm6e2xtppad7n"))
        return mal(d, n, TXT(NO_LEE_LA_CONTRASENA_WEB_CON));
    static const char CUERPO2[] = "{\"clave\":\"corta\"}";
    if (web_entrar_leer(CUERPO2, sizeof(CUERPO2) - 1, c, q, &v) != ENT_CLAVE || v || c[0])
        return mal(d, n, TXT(DA_POR_BUENA_UNA_CONTRASENA_SIN));
    static const char CUERPO3[] = "{\"qr\":\"aaaqeayeaudaocajbifqydiob4\"}";
    if (web_entrar_leer(CUERPO3, sizeof(CUERPO3) - 1, c, q, &v) != ENT_QR || !v || q[0] != 0 || q[1] != 1 || q[15] != 15)
        return mal(d, n, TXT(NO_LEE_EL_CODIGO_DEL_QR));
    static const char CUERPO4[] = "{\"qr\":\"aaaq\"}";
    if (web_entrar_leer(CUERPO4, sizeof(CUERPO4) - 1, c, q, &v) != ENT_QR || v) return mal(d, n, TXT(ACEPTA_UN_CODIGO_QR_CORTADO));
    static const char *const MALOS[] = {"", "{", "[]", "{\"clave\":1}", "{\"clave\":\"a\",\"qr\":\"b\"}", "{\"otra\":\"x\"}"};
    for (const char *m : MALOS)
        if (web_entrar_leer(m, strlen(m), c, q, &v) != ENT_MAL) return mal(d, n, TXT(NO_RECHAZA), m);
    JsonDocument doc(&s_asig);
    RespuestaWeb r;
    uint8_t tok[WEB_SESION_TAM];
    for (int i = 0; i < WEB_SESION_TAM; i++) tok[i] = (uint8_t)(0xA0 + i);
    if (!web_entrar_ok(r, tok) || r.estado != 200 || deserializeJson(doc, r.cuerpo, r.n) ||
        strcmp(doc["token"] | "", "a0a1a2a3a4a5a6a7a8a9aaabacadaeaf") || (doc["sesion_s"] | 0) != 300)
        return web_respuesta_soltar(r), mal(d, n, TXT(RESPUESTA_AL_ENTRAR_MAL), r.cuerpo ? r.cuerpo : TXT(NADA));
    if (!web_entrar_mal(r, false, 2, 10) || r.estado != 401 || deserializeJson(doc, r.cuerpo, r.n) ||
        (doc["fallos"] | 0) != 2 || (doc["limite"] | 0) != 10 || !strstr(doc["error"] | "", TXT(N_2_DE_10)))
        return web_respuesta_soltar(r), mal(d, n, TXT(RESPUESTA_A_UN_FALLO_MAL));
    if (!web_espera(r, 4200) || r.estado != 429 || deserializeJson(doc, r.cuerpo, r.n) || (doc["espera_s"] | 0) != 5)
        return web_respuesta_soltar(r), mal(d, n, TXT(LA_ESPERA_DE_4_2_S_NO_SALE_COMO));
    if (!web_espera(r, 15u * 60u * 1000u) || deserializeJson(doc, r.cuerpo, r.n) || !strstr(doc["error"] | "", NO_T("15 min")))
        return web_respuesta_soltar(r), mal(d, n, TXT(LA_ESPERA_DE_15_MIN_NO_SALE_EN));
    web_respuesta_soltar(r);
    snprintf(d, n, TXT(CONTRASENA_Y_CODIGO_QR_LEIDOS_6));
    return true;
}

// --- Entrar aprobando en el T-Deck ----------------------------------------------------------
static bool w_aprobar(char *d, size_t n)
{
    Aprobacion a;
    uint8_t azar[WEB_APR_AZAR];
    for (int i = 0; i < WEB_APR_AZAR; i++) azar[i] = (uint8_t)i;   // número: 0x13121110 % 10000 = 1120
    uint32_t esp = 0, t = 1000;
    if (web_apr_pedir(a, azar, t, &esp) != PEDIR_OK || a.numero != 1120 || !web_apr_pendiente(a, t))
        return mal(d, n, TXT(APR_NO_CREA_LA_PETICION));
    if (web_apr_pedir(a, azar, t + 10, &esp) != PEDIR_OCUPADO) return mal(d, n, TXT(APR_DOS_PETICIONES_A_LA_VEZ));
    uint8_t otro[WEB_SESION_TAM];
    memcpy(otro, azar, sizeof(otro));
    otro[5] ^= 1;
    if (web_apr_consultar(a, otro, t + 20) != APR_NINGUNA) return mal(d, n, TXT(APR_OTRO_CODIGO_VE_LA_PETICION));
    if (web_apr_consultar(a, azar, t + 30) != APR_ESPERA) return mal(d, n, TXT(APR_NO_ESPERA_LA_RESPUESTA));
    JsonDocument doc(&s_asig);
    RespuestaWeb r;
    if (!web_apr_respuesta_pedir(r, a) || r.estado != 200 || deserializeJson(doc, r.cuerpo, r.n) ||
        strcmp(doc["pide"] | "", "000102030405060708090a0b0c0d0e0f") || strcmp(doc["numero"] | "", "1120") ||
        (doc["caduca_s"] | 0) != (int)(WEB_APR_CADUCA_MS / 1000u))
        return web_respuesta_soltar(r), mal(d, n, TXT(RESPUESTA_AL_ENTRAR_MAL), r.cuerpo ? r.cuerpo : TXT(NADA));
    web_respuesta_soltar(r);
    // «Sí»: el navegador lo sabe UNA vez.
    if (!web_apr_responder(a, true, t + 40) || web_apr_consultar(a, azar, t + 50) != APR_APROBADA ||
        web_apr_consultar(a, azar, t + 60) != APR_NINGUNA || web_apr_responder(a, true, t + 70))
        return mal(d, n, TXT(APR_EL_SI_VALE_MAS_DE_UNA_VEZ));
    // Caduca.
    t = 100000;
    if (web_apr_pedir(a, azar, t, &esp) != PEDIR_OK || !web_apr_pendiente(a, t + WEB_APR_CADUCA_MS - 1000) ||
        web_apr_pendiente(a, t + WEB_APR_CADUCA_MS + 1) || web_apr_responder(a, true, t + WEB_APR_CADUCA_MS + 2) ||
        web_apr_consultar(a, azar, t + WEB_APR_CADUCA_MS + 3) != APR_NINGUNA)
        return mal(d, n, TXT(APR_NO_CADUCA));
    // Un «Sí» pone a cero los «No» seguidos.
    t = 300000;
    for (int i = 0; i < 2 * WEB_APR_MAX_RECHAZOS; i++) {
        bool si = i == WEB_APR_MAX_RECHAZOS - 1;
        t += 100;
        if (web_apr_pedir(a, azar, t, &esp) != PEDIR_OK || !web_apr_responder(a, si, t + 1) ||
            web_apr_consultar(a, azar, t + 2) != (si ? APR_APROBADA : APR_RECHAZADA))
            return mal(d, n, TXT(APR_UN_SI_NO_PONE_A_CERO));
        if (i == 2 * WEB_APR_MAX_RECHAZOS - 2) break;   // (justo antes del que bloquearía)
    }
    // WEB_APR_MAX_RECHAZOS «No» seguidos: bloqueado WEB_APR_BLOQUEO_MS.
    web_apr_olvidar(a);
    t = 0xFFFFF000u;   // (también cuando millis() da la vuelta)
    for (int i = 0; i < WEB_APR_MAX_RECHAZOS; i++) {
        t += 100;
        if (web_apr_pedir(a, azar, t, &esp) != PEDIR_OK || !web_apr_responder(a, false, t + 1) ||
            web_apr_consultar(a, azar, t + 2) != APR_RECHAZADA)
            return mal(d, n, TXT(APR_EL_NO_NO_LLEGA));
    }
    t += 10;
    if (web_apr_pedir(a, azar, t, &esp) != PEDIR_BLOQUEADO || esp + 1000 < WEB_APR_BLOQUEO_MS || esp > WEB_APR_BLOQUEO_MS)
        return mal(d, n, TXT(APR_NO_SE_BLOQUEA), (unsigned)WEB_APR_MAX_RECHAZOS);
    if (web_apr_pedir(a, azar, t + WEB_APR_BLOQUEO_MS, &esp) != PEDIR_OK)
        return mal(d, n, TXT(APR_EL_BLOQUEO_NO_SE_ACABA));
    web_apr_olvidar(a);
    if (a.estado != APR_NINGUNA || a.numero || a.rechazos || a.bloqueo_hasta) return mal(d, n, TXT(APR_OLVIDAR_DEJA_ALGO));
    for (int i = 0; i < WEB_SESION_TAM; i++)
        if (a.id[i]) return mal(d, n, TXT(APR_OLVIDAR_DEJA_ALGO));
    // Lo que manda el navegador.
    uint8_t id[WEB_SESION_TAM];
    static const char BIEN[] = "{\"pide\":\"000102030405060708090a0b0c0d0e0f\"}";
    if (!web_apr_leer(BIEN, sizeof(BIEN) - 1, id) || memcmp(id, azar, WEB_SESION_TAM))
        return mal(d, n, TXT(APR_NO_LEE_EL_CODIGO));
    static const char *const MALOS[] = {"", "{", "[]", "{\"pide\":1}", "{\"pide\":\"0001\"}", "{\"otro\":\"x\"}"};
    for (const char *m : MALOS)
        if (web_apr_leer(m, strlen(m), id)) return mal(d, n, TXT(NO_RECHAZA), m);
    if (!web_respuesta_modo(r, true) || r.estado != 200 || deserializeJson(doc, r.cuerpo, r.n) || !(doc["aprobar"] | false))
        return web_respuesta_soltar(r), mal(d, n, TXT(RESPUESTA_AL_ENTRAR_MAL), r.cuerpo ? r.cuerpo : TXT(NADA));
    web_respuesta_soltar(r);
    snprintf(d, n, TXT(APR_TODO_BIEN), (unsigned)(WEB_APR_CADUCA_MS / 1000u), (unsigned)WEB_APR_MAX_RECHAZOS,
             (unsigned)(WEB_APR_BLOQUEO_MS / 60000u));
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
        return mal(d, n, TXT(FALTA_LA_PAGINA_SU_CODIGO_O_SU));
    if (web_archivo_pagina("/nada", &nx, &tx) || web_archivo_pagina("/api/notas", &nx, &tx))
        return mal(d, n, TXT(SIRVE_ALGO_QUE_NO_ES_DE_LA));
    // Cada campo (<input, <textarea, <select) con autocomplete="off".
    int campos = 0;
    static const char *const ETIQ[] = {"<input", "<textarea", "<select"};
    for (const char *e : ETIQ) {
        size_t i = 0, fin = 0;
        while (contiene(h, nh, e, i, &i)) {
            if (!contiene(h, nh, ">", i, &fin)) return mal(d, n, TXT(ETIQUETA_SIN_CERRAR), e);
            size_t k = 0;
            if (!contiene(h, nh, "autocomplete=\"off\"", i, &k) || k > fin)
                return mal(d, n, TXT(UN_SIN_AUTOCOMPLETE_OFF_POSICION), e, (unsigned)i);
            campos++;
            i = fin;
        }
    }
    // Las contraseñas, en campos de tipo contraseña.
    static const char *const CLAVES[] = {NO_T("id=\"clave-web\" type=\"password\""), NO_T("id=\"clave-p\" type=\"password\""),
                                         NO_T("id=\"sug-p\" type=\"password\"")};   // (la sugerida, también oculta)
    for (const char *x : CLAVES)
        if (!contiene(h, nh, x)) return mal(d, n, TXT(FALTA), x);
    // Sin formularios (nada que el navegador quiera recordar), sin código ni estilos en línea.
    static const char *const PROHIBIDO_HTML[] = {"<form", " style=", " onclick=", " onload=", " oninput=",
                                                 " onchange=", " onsubmit=", "<script>", "javascript:"};
    for (const char *x : PROHIBIDO_HTML)
        if (contiene(h, nh, x)) return mal(d, n, TXT(LA_PAGINA_LLEVA), x);
    // El código no guarda nada en el navegador ni escribe HTML a mano.
    static const char *const PROHIBIDO_JS[] = {"localStorage", "sessionStorage", "document.cookie", "indexedDB",
                                               "innerHTML", "outerHTML", "insertAdjacentHTML", "eval(",
                                               NO_T("new Function"), "document.write"};
    for (const char *x : PROHIBIDO_JS)
        if (contiene(j, nj, x)) return mal(d, n, TXT(EL_CODIGO_USA), x);
    if (!contiene(j, nj, NO_T("cache: \"no-store\"")) || !contiene(j, nj, NO_T("credentials: \"omit\"")))
        return mal(d, n, TXT(LAS_PETICIONES_NO_VAN_CON_NO));
    snprintf(d, n, TXT(CAMPOS_CON_AUTOCOMPLETADO),
             campos, (unsigned)nh, (unsigned)nj, (unsigned)nc);
    return campos >= 10 ? true : mal(d, n, TXT(SOLO_CAMPOS_HA_CAMBIADO_LA), campos);
}

// La respuesta DHCP directa: las cabeceras, comprobadas como lo haría quien la recibe.
static bool w_dhcp(char *d, size_t n)
{
    static const uint8_t MAC[6] = {0x02, 0x11, 0x22, 0x33, 0x44, 0x55}, IP[4] = {192, 168, 4, 1};
    static const uint8_t YO[6] = {0x02, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE};
    static const size_t TAMS[] = {240, 301, 548};   // (también uno impar)
    uint8_t *f = (uint8_t *)mem_reservar(DHCP_CABECERAS + 600);
    int paso = f ? 0 : 99;
    for (size_t t : TAMS) {
        if (paso) break;
        uint8_t *m = f + DHCP_CABECERAS;
        for (size_t i = 0; i < t; i++) m[i] = (uint8_t)(i * 7 + 3);
        m[0] = 2, m[1] = 1, m[2] = 6;
        memcpy(m + 28, YO, 6);
        m[236] = 0x63, m[237] = 0x82, m[238] = 0x53, m[239] = 0x63;
        if (!web_dhcp_marco(f, t, MAC, IP)) paso = 1;
        else if (memcmp(f, YO, 6) || memcmp(f + 6, MAC, 6) || f[12] != 8 || f[13] != 0) paso = 2;
        else if (f[14] != 0x45 || f[23] != 17 || (size_t)(f[16] * 256 + f[17]) != 28 + t || memcmp(f + 26, IP, 4)) paso = 3;
        else if (f[35] != 67 || f[37] != 68 || (size_t)(f[38] * 256 + f[39]) != 8 + t) paso = 4;
        if (paso) break;
        // Las sumas de comprobación: todo sumado, con la suma dentro, da 0xFFFF.
        uint32_t a = 0, b = 17 + 8 + (uint32_t)t;
        for (size_t i = 14; i < 34; i += 2) a += f[i] * 256u + f[i + 1];
        for (size_t i = 26; i < 34; i += 2) b += f[i] * 256u + f[i + 1];
        for (size_t i = 34; i < 42 + t; i += 2) b += f[i] * 256u + (i + 1 < 42 + t ? f[i + 1] : 0u);
        while (a >> 16) a = (a & 0xFFFF) + (a >> 16);
        while (b >> 16) b = (b & 0xFFFF) + (b >> 16);
        if (a != 0xFFFF || b != 0xFFFF) paso = 5;
        // Lo que no es una respuesta DHCP no se envía.
        m[0] = 1;
        if (!paso && web_dhcp_marco(f, t, MAC, IP)) paso = 6;
        m[0] = 2, m[239] = 0;
        if (!paso && web_dhcp_marco(f, t, MAC, IP)) paso = 7;
        m[239] = 0x63;
        if (!paso && web_dhcp_marco(f, 239, MAC, IP)) paso = 8;
    }
    mem_liberar(f);
    if (paso) return mal(d, n, TXT(WEB_P_DHCP_MAL), paso);
    snprintf(d, n, TXT(WEB_P_DHCP_BIEN));
    return true;
}

const Prueba PRUEBAS_WEB[] = {
    {TX_RED_CLAVE_DEL_WI_FI_Y_CONTRASENA, 0, w_claves},
    {TX_CODIGO_DEL_QR_DE_UN_SOLO_USO, 0, w_token},
    {TX_LO_QUE_LLEVAN_LOS_DOS_CODIGOS_QR, 0, w_qr},
    {TX_BASE64_CERTIFICADO_GUARDADO_EN, 0, w_base64},
    {TX_IDENTIFICACION_DEL_NAVEGADOR, 0, w_bearer},
    {TX_SESION_WEB_5_MIN_SIN_USO, 0, w_sesion},
    {TX_PUNTO_DE_ACCESO_10_MIN_SIN_USO_Y, 0, w_tiempos},
    {TX_HUELLA_DEL_CERTIFICADO, 0, w_huella},
    {TX_WEB_NOTAS, 0, w_api_notas},
    {TX_WEB_CONTRASENAS_SIN_REPETIR, 0, w_api_claves},
    {TX_WEB_DESHACER_SI_NO_SE_PUEDE, 0, w_deshacer},
    {TX_CSV_COMILLAS_COMAS_Y_SALTOS_DE, 0, w_csv_lector},
    {TX_CSV_DE_GOOGLE_IMPORTAR_SIN, 0, w_csv_importar},
    {TX_CONTRASENAS_GRUPOS_MIAS_Y_GOOGLE, 0, w_grupos},
    {TX_CONTRASENAS_SUGERIR_LA_CREA_EL_T, 0, w_generar},
    {TX_ARCHIVOS_DE_TEXTO_SUBIR_LISTA_Y, 0, w_archivos},
    {TX_BASE_DE_DATOS_VERSION_6, 0, w_bd_v4},
    {TX_LISTA_DE_GRABACIONES_PARA_LA_WEB, 0, w_grabaciones},
    {TX_ENTRAR_CONTRASENA_WEB_O_CODIGO, 0, w_entrar},
    {TX_ENTRAR_APROBANDO_EN_EL_TDECK, 0, w_aprobar},
    {TX_LA_PAGINA_NO_GUARDA_NADA_EN_EL, 0, w_pagina},
    {TX_WEB_P_DHCP_NOMBRE, 0, w_dhcp},
};
const size_t N_PRUEBAS_WEB = sizeof(PRUEBAS_WEB) / sizeof(PRUEBAS_WEB[0]);
