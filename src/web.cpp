// web.cpp — Ver web.h.
#include <ArduinoJson.h>
#include <stdio.h>
#include <string.h>
#include <algorithm>
#include "crypto.h"
#include "memoria.h"
#include "textos.h"
#include "utf8.h"
#include "utilidades.h"   // el generador de contraseñas («Sugerir»)
#include "version.h"
#include "web.h"

// --- Memoria de ArduinoJson: la que se borra al liberarse (las respuestas llevan datos descifrados) ----
namespace {
class AsignadorSeguro : public ArduinoJson::Allocator {
public:
    void *allocate(size_t n) override { return mem_reservar(n); }
    void deallocate(void *p) override { mem_liberar(p); }
    void *reallocate(void *p, size_t n) override { return mem_redimensionar(p, n); }
};
AsignadorSeguro s_asig;
}   // namespace

// --- Base32 (RFC 4648) ------------------------------------------------------------------------------------
static const char B32[] = "abcdefghijklmnopqrstuvwxyz234567";

// 'nletras' grupos de 5 bits de 'b' (n bytes; si faltan bits, ceros al final).
static void b32(const uint8_t *b, size_t n, size_t nletras, char *out, bool mayus)
{
    uint32_t acum = 0;
    int bits = 0;
    size_t i = 0;
    for (size_t k = 0; k < nletras; k++) {
        if (bits < 5) {
            acum = (acum << 8) | (i < n ? b[i] : 0);
            i++;
            bits += 8;
        }
        uint8_t v = (uint8_t)((acum >> (bits - 5)) & 31u);
        bits -= 5;
        acum &= (1u << bits) - 1u;
        char c = B32[v];
        out[k] = (mayus && c >= 'a') ? (char)(c - 'a' + 'A') : c;
    }
}

static int b32_valor(char c)
{
    if (c >= 'a' && c <= 'z') return c - 'a';
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= '2' && c <= '7') return c - '2' + 26;
    return -1;
}

// Letras en grupos de 'g' separados por '-'.
static void agrupar(const char *letras, size_t n, size_t g, char *out)
{
    size_t k = 0;
    for (size_t i = 0; i < n; i++) {
        if (i && i % g == 0) out[k++] = '-';
        out[k++] = letras[i];
    }
    out[k] = 0;
}

void web_ssid(const uint8_t azar[WEB_SSID_AZAR], char out[WEB_SSID_TXT])
{
    memcpy(out, NO_T("Boveda-"), 7);
    b32(azar, WEB_SSID_AZAR, 6, out + 7, true);
    out[13] = 0;
}

void web_clave_web(const uint8_t azar[WEB_CLAVE_AZAR], char out[WEB_CLAVE_TXT])
{
    char l[16];
    b32(azar, WEB_CLAVE_AZAR, 16, l, false);
    agrupar(l, 16, 4, out);
    cripto_borrar(l, sizeof(l));
}

bool web_clave_normalizar(const char *e, char out[WEB_CLAVE_NORM])
{
    size_t k = 0;
    bool ok = e != nullptr;
    for (; ok && *e; e++) {
        char c = *e;
        if (c == '-' || c == ' ' || c == '.' || c == '\t') continue;
        if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
        if (c == '0') c = 'o';
        else if (c == '1') c = 'l';
        else if (c == '8') c = 'b';
        if (b32_valor(c) < 0 || k >= WEB_CLAVE_NORM - 1) {
            ok = false;
            break;
        }
        out[k++] = c;
    }
    ok = ok && k == WEB_CLAVE_NORM - 1;
    if (!ok) {
        cripto_borrar(out, WEB_CLAVE_NORM);
        return false;
    }
    out[k] = 0;
    return true;
}

void web_token_txt(const uint8_t token[WEB_QR_TAM], char out[WEB_QR_TXT])
{
    b32(token, WEB_QR_TAM, WEB_QR_TXT - 1, out, false);
    out[WEB_QR_TXT - 1] = 0;
}

bool web_token_leer(const char *txt, uint8_t token[WEB_QR_TAM])
{
    if (!txt || strlen(txt) != WEB_QR_TXT - 1) return false;
    uint32_t acum = 0;
    int bits = 0;
    size_t k = 0;
    for (size_t i = 0; i < WEB_QR_TXT - 1; i++) {
        int v = b32_valor(txt[i]);
        if (v < 0) return false;
        acum = (acum << 5) | (uint32_t)v;
        bits += 5;
        if (bits >= 8) {
            if (k < WEB_QR_TAM) token[k++] = (uint8_t)(acum >> (bits - 8));
            bits -= 8;
            acum &= (1u << bits) - 1u;
        }
    }
    return k == WEB_QR_TAM && acum == 0;   // (los 2 bits de relleno, a cero: una sola forma de escribirlo)
}

// --- Hexadecimal y huella ----------------------------------------------------------------------------------
void web_hex(const uint8_t *b, size_t n, char *out)
{
    static const char H[] = "0123456789abcdef";
    for (size_t i = 0; i < n; i++) {
        out[2 * i] = H[b[i] >> 4];
        out[2 * i + 1] = H[b[i] & 15];
    }
    out[2 * n] = 0;
}

static int hex_valor(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

bool web_hex_leer(const char *txt, uint8_t *b, size_t n)
{
    if (!txt || strlen(txt) != 2 * n) return false;
    for (size_t i = 0; i < n; i++) {
        int a = hex_valor(txt[2 * i]), c = hex_valor(txt[2 * i + 1]);
        if (a < 0 || c < 0) return false;
        b[i] = (uint8_t)(a << 4 | c);
    }
    return true;
}

void web_huella_txt(const uint8_t h[32], char out[WEB_HUELLA_TXT], uint8_t por_linea)
{
    static const char H[] = NO_T("0123456789ABCDEF");
    size_t k = 0;
    for (size_t i = 0; i < 32; i++) {
        if (i) out[k++] = (por_linea && i % por_linea == 0) ? '\n' : ':';
        out[k++] = H[h[i] >> 4];
        out[k++] = H[h[i] & 15];
    }
    out[k] = 0;
}

// --- Códigos QR ---------------------------------------------------------------------------------------------
static bool anadir(char *out, size_t n, size_t &k, const char *s, bool escapar)
{
    for (; *s; s++) {
        bool esp = escapar && strchr("\\;,:\"", *s) != nullptr;
        if (k + (esp ? 2 : 1) >= n) return false;
        if (esp) out[k++] = '\\';
        out[k++] = *s;
    }
    out[k] = 0;
    return true;
}

bool web_qr_wifi(const char *ssid, const char *clave, char *out, size_t n)
{
    size_t k = 0;
    if (!out || n == 0) return false;
    out[0] = 0;
    bool ok = anadir(out, n, k, NO_T("WIFI:T:WPA;S:"), false) && anadir(out, n, k, ssid, true) &&
              anadir(out, n, k, ";P:", false) && anadir(out, n, k, clave, true) && anadir(out, n, k, ";;", false);
    if (!ok) cripto_borrar(out, n);
    return ok;
}

const char *web_direccion(bool https) { return https ? "https://" WEB_IP : "http://" WEB_IP; }

bool web_qr_pagina(const char token_txt[WEB_QR_TXT], bool https, char *out, size_t n)
{
    int k = snprintf(out, n, "%s/#t=%s", web_direccion(https), token_txt);
    if (k < 0 || (size_t)k >= n) {
        cripto_borrar(out, n);
        return false;
    }
    return true;
}

// --- Base64 -------------------------------------------------------------------------------------------------
static const char B64[] = NO_T("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/");

size_t web_b64_tam(size_t n) { return (n + 2) / 3 * 4; }

bool web_b64_codificar(const uint8_t *in, size_t n, char *out, size_t max)
{
    if (web_b64_tam(n) + 1 > max) return false;
    size_t k = 0;
    for (size_t i = 0; i < n; i += 3) {
        uint32_t v = (uint32_t)in[i] << 16 | (i + 1 < n ? (uint32_t)in[i + 1] << 8 : 0) | (i + 2 < n ? in[i + 2] : 0);
        out[k++] = B64[v >> 18 & 63];
        out[k++] = B64[v >> 12 & 63];
        out[k++] = i + 1 < n ? B64[v >> 6 & 63] : '=';
        out[k++] = i + 2 < n ? B64[v & 63] : '=';
    }
    out[k] = 0;
    return true;
}

static int b64_valor(char c)
{
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return -1;
}

bool web_b64_decodificar(const char *in, uint8_t *out, size_t max, size_t *n)
{
    *n = 0;
    size_t len = in ? strlen(in) : 0;
    if (len % 4) return false;
    size_t k = 0;
    for (size_t i = 0; i < len; i += 4) {
        int v[4];
        int relleno = 0;
        for (int j = 0; j < 4; j++) {
            char c = in[i + j];
            if (c == '=' && i + 4 == len && j >= 2) {
                v[j] = 0;
                relleno++;
            } else {
                if (relleno) return false;   // "=" en medio
                v[j] = b64_valor(c);
                if (v[j] < 0) return false;
            }
        }
        uint32_t x = (uint32_t)v[0] << 18 | (uint32_t)v[1] << 12 | (uint32_t)v[2] << 6 | (uint32_t)v[3];
        size_t sale = 3 - (size_t)relleno;
        if (k + sale > max) return false;
        out[k++] = (uint8_t)(x >> 16);
        if (sale > 1) out[k++] = (uint8_t)(x >> 8);
        if (sale > 2) out[k++] = (uint8_t)x;
    }
    *n = k;
    return true;
}

// --- Authorization --------------------------------------------------------------------------------------------
bool web_bearer(const char *c, uint8_t token[WEB_SESION_TAM])
{
    if (!c) return false;
    while (*c == ' ') c++;
    static const char B[] = "bearer";
    for (size_t i = 0; i < 6; i++) {
        char x = c[i];
        if (x >= 'A' && x <= 'Z') x = (char)(x - 'A' + 'a');
        if (x != B[i]) return false;
    }
    c += 6;
    if (*c != ' ') return false;
    while (*c == ' ') c++;
    char hex[WEB_SESION_TXT];
    size_t k = 0;
    while (*c && *c != ' ' && k < sizeof(hex) - 1) hex[k++] = *c++;
    hex[k] = 0;
    while (*c == ' ') c++;
    bool ok = *c == 0 && web_hex_leer(hex, token, WEB_SESION_TAM);
    cripto_borrar(hex, sizeof(hex));
    return ok;
}

// --- Sesión y tiempos -----------------------------------------------------------------------------------------
void web_sesion_abrir(SesionWeb &s, const uint8_t token[WEB_SESION_TAM], uint32_t ahora_ms)
{
    memcpy(s.token, token, WEB_SESION_TAM);
    s.ult_uso = ahora_ms;
    s.abierta = true;
}

void web_sesion_cerrar(SesionWeb &s)
{
    cripto_borrar(s.token, sizeof(s.token));
    s.abierta = false;
    s.ult_uso = 0;
}

EstadoSesion web_sesion_comprobar(SesionWeb &s, const uint8_t token[WEB_SESION_TAM], uint32_t ahora_ms)
{
    if (!s.abierta) return SES_NINGUNA;
    if (ahora_ms - s.ult_uso >= WEB_SESION_MS) {
        web_sesion_cerrar(s);
        return SES_CADUCADA;
    }
    if (!cripto_iguales(s.token, token, WEB_SESION_TAM)) return SES_OTRA;
    s.ult_uso = ahora_ms;
    return SES_VALIDA;
}

uint32_t web_sesion_quedan_ms(const SesionWeb &s, uint32_t ahora_ms)
{
    if (!s.abierta) return 0;
    uint32_t pasado = ahora_ms - s.ult_uso;
    return pasado >= WEB_SESION_MS ? 0 : WEB_SESION_MS - pasado;
}

MotivoApagado web_ap_apagar(uint32_t inicio_ms, uint32_t ult_uso_ms, uint32_t ahora_ms)
{
    if (ahora_ms - inicio_ms >= WEB_AP_MAX_MS) return WA_MAXIMO;
    if (ahora_ms - ult_uso_ms >= WEB_AP_INACTIVO_MS) return WA_INACTIVO;
    return WA_SEGUIR;
}

uint32_t web_ap_quedan_ms(uint32_t inicio_ms, uint32_t ult_uso_ms, uint32_t ahora_ms)
{
    uint32_t a = ahora_ms - inicio_ms, b = ahora_ms - ult_uso_ms;
    uint32_t qa = a >= WEB_AP_MAX_MS ? 0 : WEB_AP_MAX_MS - a;
    uint32_t qb = b >= WEB_AP_INACTIVO_MS ? 0 : WEB_AP_INACTIVO_MS - b;
    return qa < qb ? qa : qb;
}

// --- Respuestas ---------------------------------------------------------------------------------------------
void web_respuesta_soltar(RespuestaWeb &r)
{
    mem_liberar(r.cuerpo);   // (se borra al soltarlo)
    r.cuerpo = nullptr;
    r.n = 0;
}

static bool responder(RespuestaWeb &r, int estado, JsonDocument &doc)
{
    web_respuesta_soltar(r);
    r.estado = 503;   // si no hay memoria, quien envía manda un texto fijo
    if (doc.overflowed()) return false;
    size_t len = measureJson(doc);
    char *b = (char *)mem_reservar(len + 1);
    if (!b) return false;
    if (serializeJson(doc, b, len + 1) != len) {
        mem_liberar(b);
        return false;
    }
    r.estado = estado;
    r.cuerpo = b;
    r.n = len;
    return true;
}

bool web_error(RespuestaWeb &r, int estado, const char *msg)
{
    JsonDocument doc(&s_asig);
    doc["error"] = msg;
    responder(r, estado, doc);
    return false;
}

bool web_ok(RespuestaWeb &r, uint32_t id)
{
    JsonDocument doc(&s_asig);
    doc["ok"] = true;
    if (id) doc["id"] = id;
    return responder(r, 200, doc);
}

// --- Deshacer -----------------------------------------------------------------------------------------------
void web_olvidar(DeshacerWeb &d)
{
    d.op = OW_NADA;
    d.idx = 0;
    d.nota = Nota();     // (los Texto viejos se borran al soltarlos)
    d.ent = Entrada();
    d.arch = ArchivoBd();
}

void web_deshacer(BaseDatos &bd, DeshacerWeb &d)
{
    switch (d.op) {
    case OW_NOTA_NUEVA:
        if (bd.notas.size() > d.idx) bd.notas.pop_back();
        break;
    case OW_NOTA_CAMBIO:
        if (d.idx < bd.notas.size()) bd.notas[d.idx] = std::move(d.nota);
        break;
    case OW_NOTA_BORRADA:
        if (d.idx <= bd.notas.size()) bd.notas.insert(bd.notas.begin() + (long)d.idx, std::move(d.nota));
        break;
    case OW_ENT_NUEVA:
        if (bd.entradas.size() > d.idx) bd.entradas.pop_back();
        break;
    case OW_ENT_CAMBIO:
        if (d.idx < bd.entradas.size()) bd.entradas[d.idx] = std::move(d.ent);
        break;
    case OW_ENT_BORRADA:
        if (d.idx <= bd.entradas.size()) bd.entradas.insert(bd.entradas.begin() + (long)d.idx, std::move(d.ent));
        break;
    case OW_CSV:
        csv_deshacer(bd, d.idx, d.siguiente);
        break;
    case OW_ARCH_NUEVO:
        if (bd.archivos.size() > d.idx) bd.archivos.pop_back();
        break;
    case OW_ARCH_BORRADO:
        if (d.idx <= bd.archivos.size()) bd.archivos.insert(bd.archivos.begin() + (long)d.idx, std::move(d.arch));
        break;
    default:
        break;
    }
    if (d.op != OW_NADA) bd.siguiente = d.siguiente;
    web_olvidar(d);
}

// --- La API ---------------------------------------------------------------------------------------------------
uint32_t web_query_id(const char *q)
{
    if (!q) return 0;
    while (*q) {
        if (q[0] == 'i' && q[1] == 'd' && q[2] == '=') {
            uint64_t v = 0;
            const char *p = q + 3;
            if (*p < '0' || *p > '9') return 0;
            for (; *p >= '0' && *p <= '9'; p++) {
                v = v * 10 + (uint64_t)(*p - '0');
                if (v > 0xFFFFFFFFull) return 0;
            }
            return (*p == 0 || *p == '&') ? (uint32_t)v : 0;
        }
        const char *amp = strchr(q, '&');
        if (!amp) break;
        q = amp + 1;
    }
    return 0;
}

static bool en_blanco(const char *s)
{
    for (; s && *s; s++)
        if (*s != ' ' && *s != '\n' && *s != '\r' && *s != '\t') return false;
    return true;
}

static bool leer_json(const PeticionApi &p, JsonDocument &doc)
{
    if (!p.cuerpo || p.n == 0 || p.n > WEB_JSON_MAX) return false;
    return !deserializeJson(doc, p.cuerpo, p.n) && doc.is<JsonObjectConst>();
}

// Copia saneada que deja ver si se pasa de 'max' caracteres (se piden max + 1).
static bool poner_largo(Texto &t, const char *s, size_t max, bool *largo)
{
    if (!t.poner(s, max + 1)) return false;
    *largo = utf8_longitud(t.c()) > max;
    return true;
}

static ResultadoApi api_estado(const BaseDatos &bd, RespuestaWeb &r)
{
    JsonDocument doc(&s_asig);
    doc["notas"] = bd.notas.size();
    doc["claves"] = bd.entradas.size();
    doc["archivos"] = bd.archivos.size();
    doc["grabaciones"] = bd.grabaciones.size();
    doc["version"] = BOVEDA_VERSION;
    doc["sesion_s"] = WEB_SESION_MS / 1000u;
    doc["max_archivo"] = WEB_ARCHIVO_MAX;
    doc["max_csv"] = WEB_CSV_MAX;
    responder(r, 200, doc);
    return API_RESPONDER;
}

static ResultadoApi api_notas(const BaseDatos &bd, RespuestaWeb &r)
{
    VectorSeguro<uint16_t> idx;
    bd_lista_notas(bd, "", idx);
    JsonDocument doc(&s_asig);
    JsonArray a = doc["notas"].to<JsonArray>();
    char t[BD_MAX_TITULO * 4 + 8];
    for (uint16_t i : idx) {
        const Nota &x = bd.notas[i];
        bd_titulo_nota(x, t, sizeof(t));
        JsonObject o = a.add<JsonObject>();
        o["id"] = x.id;
        o["t"] = (char *)t;   // (se copia)
        o["c"] = x.color;
        if (x.mod) o["m"] = x.mod;
    }
    cripto_borrar(t, sizeof(t));
    responder(r, 200, doc);
    return API_RESPONDER;
}

static ResultadoApi api_nota(const BaseDatos &bd, const PeticionApi &p, RespuestaWeb &r)
{
    int i = bd.indice_nota(web_query_id(p.query));
    if (i < 0) return web_error(r, 404, TXT(ESA_NOTA_YA_NO_EXISTE)), API_RESPONDER;
    const Nota &x = bd.notas[i];
    JsonDocument doc(&s_asig);
    doc["id"] = x.id;
    doc["t"] = x.titulo.c();
    doc["x"] = x.texto.c();
    doc["c"] = x.color;
    if (x.mod) doc["m"] = x.mod;
    responder(r, 200, doc);
    return API_RESPONDER;
}

static ResultadoApi api_guardar_nota(BaseDatos &bd, const PeticionApi &p, RespuestaWeb &r, DeshacerWeb &d)
{
    JsonDocument in(&s_asig);
    if (!leer_json(p, in)) return web_error(r, 400, TXT(LOS_DATOS_LLEGARON_MAL_VUELVE_A)), API_RESPONDER;
    uint32_t id = in["id"] | 0u;
    int c = in["c"] | 0;
    Nota n;
    n.color = (c >= 0 && c < BD_COLORES) ? (uint8_t)c : 0;
    n.mod = p.ahora_unix;
    bool largo_t = false, largo_x = false;
    if (!poner_largo(n.titulo, in["t"] | "", BD_MAX_TITULO, &largo_t) ||
        !poner_largo(n.texto, in["x"] | "", BD_MAX_TEXTO, &largo_x))
        return web_error(r, 503, TXT(NO_HAY_MEMORIA_PARA_GUARDAR)), API_RESPONDER;
    if (en_blanco(n.titulo.c()) && en_blanco(n.texto.c()))
        return web_error(r, 400, TXT(LA_NOTA_ESTA_VACIA_ESCRIBE_ALGO)), API_RESPONDER;
    if (largo_t) return web_error(r, 400, TXT(EL_TITULO_ES_DEMASIADO_LARGO_80)), API_RESPONDER;
    if (largo_x) return web_error(r, 400, TXT(EL_TEXTO_ES_DEMASIADO_LARGO_4000)), API_RESPONDER;
    d.siguiente = bd.siguiente;
    if (id) {
        int i = bd.indice_nota(id);
        if (i < 0) return web_error(r, 404, TXT(ESA_NOTA_YA_NO_EXISTE)), API_RESPONDER;
        n.id = id;
        d.op = OW_NOTA_CAMBIO;
        d.idx = (size_t)i;
        d.nota = std::move(bd.notas[i]);
        bd.notas[i] = std::move(n);
    } else {
        if (bd.notas.size() >= BD_MAX_NOTAS) return web_error(r, 400, TXT(NO_CABEN_MAS_NOTAS)), API_RESPONDER;
        id = n.id = bd.nuevo_id();
        d.op = OW_NOTA_NUEVA;
        d.idx = bd.notas.size();
        bd.notas.push_back(std::move(n));
    }
    if (!web_ok(r, id)) {
        web_deshacer(bd, d);
        return API_RESPONDER;
    }
    return API_GUARDAR;
}

static ResultadoApi api_borrar_nota(BaseDatos &bd, const PeticionApi &p, RespuestaWeb &r, DeshacerWeb &d)
{
    JsonDocument in(&s_asig);
    if (!leer_json(p, in)) return web_error(r, 400, TXT(LOS_DATOS_LLEGARON_MAL_VUELVE_A)), API_RESPONDER;
    int i = bd.indice_nota(in["id"] | 0u);
    if (i < 0) return web_error(r, 404, TXT(ESA_NOTA_YA_NO_EXISTE)), API_RESPONDER;
    d.siguiente = bd.siguiente;
    d.op = OW_NOTA_BORRADA;
    d.idx = (size_t)i;
    d.nota = std::move(bd.notas[i]);
    bd.notas.erase(bd.notas.begin() + i);
    if (!web_ok(r)) {
        web_deshacer(bd, d);
        return API_RESPONDER;
    }
    return API_GUARDAR;
}

// La lista, por grupos: primero las webs de «Mías» y luego las de «Google
// (CSV)», cada una con "g" (0 o 1). Una web puede salir en los dos grupos, cada vez con sus usuarios.
static ResultadoApi api_claves(const BaseDatos &bd, RespuestaWeb &r)
{
    JsonDocument doc(&s_asig);
    JsonArray a = doc["sitios"].to<JsonArray>();
    doc["mias"] = bd_contar_entradas(bd, ORIGEN_MIA);
    doc["google"] = bd_contar_entradas(bd, ORIGEN_GOOGLE);
    for (uint8_t g = ORIGEN_MIA; g <= ORIGEN_GOOGLE; g++) {
        VectorSeguro<uint16_t> orden;
        VectorSeguro<Sitio> sitios;
        bd_lista_sitios(bd, "", orden, sitios, g);
        for (const Sitio &s : sitios) {
            JsonObject o = a.add<JsonObject>();
            o["n"] = (char *)s.nombre;   // (se copian: la lista de sitios se borra antes de enviar)
            o["s"] = (char *)s.sitio;
            o["g"] = g;
            JsonArray e = o["e"].to<JsonArray>();
            for (uint16_t k = s.primero; k < s.primero + s.n && k < orden.size(); k++) {
                const Entrada &x = bd.entradas[orden[k]];
                JsonObject eo = e.add<JsonObject>();
                eo["id"] = x.id;
                eo["u"] = x.usuario.c();
                eo["w"] = x.web.c();
                if (!x.nombre.vacio()) eo["n"] = x.nombre.c();
            }
        }
        bd_borrar_sitios(sitios);
    }
    responder(r, 200, doc);   // (nunca lleva contraseñas: solo al abrir una)
    return API_RESPONDER;
}

static ResultadoApi api_clave(const BaseDatos &bd, const PeticionApi &p, RespuestaWeb &r)
{
    int i = bd.indice_entrada(web_query_id(p.query));
    if (i < 0) return web_error(r, 404, TXT(ESA_CONTRASENA_YA_NO_EXISTE)), API_RESPONDER;
    const Entrada &x = bd.entradas[i];
    JsonDocument doc(&s_asig);
    doc["id"] = x.id;
    doc["w"] = x.web.c();
    doc["n"] = x.nombre.c();
    doc["u"] = x.usuario.c();
    doc["p"] = x.clave.c();
    doc["o"] = x.nota.c();
    doc["g"] = x.origen;
    if (x.mod) doc["m"] = x.mod;
    responder(r, 200, doc);
    return API_RESPONDER;
}

static ResultadoApi api_guardar_clave(BaseDatos &bd, const PeticionApi &p, RespuestaWeb &r, DeshacerWeb &d)
{
    JsonDocument in(&s_asig);
    if (!leer_json(p, in)) return web_error(r, 400, TXT(LOS_DATOS_LLEGARON_MAL_VUELVE_A)), API_RESPONDER;
    uint32_t id = in["id"] | 0u;
    Entrada n;
    n.mod = p.ahora_unix;
    bool lw = false, ln = false, lu = false, lp = false, lo = false;
    if (!poner_largo(n.web, in["w"] | "", BD_MAX_WEB, &lw) || !poner_largo(n.nombre, in["n"] | "", BD_MAX_NOMBRE, &ln) ||
        !poner_largo(n.usuario, in["u"] | "", BD_MAX_USUARIO, &lu) ||
        !poner_largo(n.clave, in["p"] | "", BD_MAX_CLAVE, &lp) || !poner_largo(n.nota, in["o"] | "", BD_MAX_NOTA_CLAVE, &lo))
        return web_error(r, 503, TXT(NO_HAY_MEMORIA_PARA_GUARDAR)), API_RESPONDER;
    if (en_blanco(n.web.c())) return web_error(r, 400, TXT(ESCRIBE_LA_WEB_O_UN_NOMBRE_P_EJ)), API_RESPONDER;
    if (en_blanco(n.usuario.c()) && n.clave.vacio())
        return web_error(r, 400, TXT(ESCRIBE_EL_USUARIO_O_LA)), API_RESPONDER;
    if (lw) return web_error(r, 400, TXT(LA_WEB_ES_DEMASIADO_LARGA_200)), API_RESPONDER;
    if (ln) return web_error(r, 400, TXT(EL_NOMBRE_ES_DEMASIADO_LARGO_60)), API_RESPONDER;
    if (lu) return web_error(r, 400, TXT(EL_USUARIO_ES_DEMASIADO_LARGO)), API_RESPONDER;
    if (lp) return web_error(r, 400, TXT(LA_CONTRASENA_ES_DEMASIADO_LARGA)), API_RESPONDER;
    if (lo) return web_error(r, 400, TXT(LA_NOTA_ES_DEMASIADO_LARGA_500)), API_RESPONDER;
    if (bd_duplicada(bd, n.web.c(), n.usuario.c(), id))
        return web_error(r, 409, TXT(YA_HAY_UNA_CONTRASENA_DE_ESE)), API_RESPONDER;
    d.siguiente = bd.siguiente;
    if (id) {
        int i = bd.indice_entrada(id);
        if (i < 0) return web_error(r, 404, TXT(ESA_CONTRASENA_YA_NO_EXISTE)), API_RESPONDER;
        // La pendiente y el historial no se editan en la web: pasan a la nueva (copiados de verdad: la vieja
        // queda entera para deshacer), y si la contraseña cambió, la antigua va al historial.
        if (!bd_heredar(n, bd.entradas[i], p.ahora_unix)) return web_error(r, 503, TXT(NO_HAY_MEMORIA_PARA_GUARDAR)), API_RESPONDER;
        n.id = id;
        // Sigue en su grupo; «Pasar a Mis contraseñas» manda "mias":true (al revés no se puede: el grupo
        // «Google» solo se llena con el CSV).
        n.origen = (in["mias"] | false) ? (uint8_t)ORIGEN_MIA : bd.entradas[i].origen;
        d.op = OW_ENT_CAMBIO;
        d.idx = (size_t)i;
        d.ent = std::move(bd.entradas[i]);
        bd.entradas[i] = std::move(n);
    } else {
        if (bd.entradas.size() >= BD_MAX_ENTRADAS) return web_error(r, 400, TXT(NO_CABEN_MAS_CONTRASENAS)), API_RESPONDER;
        id = n.id = bd.nuevo_id();
        d.op = OW_ENT_NUEVA;
        d.idx = bd.entradas.size();
        bd.entradas.push_back(std::move(n));
    }
    if (!web_ok(r, id)) {
        web_deshacer(bd, d);
        return API_RESPONDER;
    }
    return API_GUARDAR;
}

// «Sugerir contraseña» desde el navegador: la crea el T-Deck con el azar del
// propio T-Deck (con Transferir encendido, el generador sembrado con el TRNG, 7.6) y con las opciones de la
// bóveda, las mismas que en el T-Deck. Las opciones que manda el navegador se recuerdan: se guardan con lo
// siguiente que se guarde.
static void opciones_json(const OpcionesGen &o, JsonDocument &doc)
{
    doc["l"] = o.largo;
    doc["j"] = o.juegos;
    doc["s"] = o.simbolos;
    doc["m"] = (char *)o.mios;   // (char *: se copia)
    doc["sp"] = o.sin_parecidos;
}

static ResultadoApi api_generador(const BaseDatos &bd, RespuestaWeb &r)
{
    JsonDocument doc(&s_asig);
    opciones_json(bd.gen, doc);
    doc["todos"] = GEN_SIMBOLOS_TODOS;
    doc["min"] = GEN_LARGO_MIN;
    doc["max"] = GEN_LARGO_MAX;
    responder(r, 200, doc);
    return API_RESPONDER;
}

static ResultadoApi api_generar(BaseDatos &bd, const PeticionApi &p, RespuestaWeb &r)
{
    JsonDocument in(&s_asig);
    if (!leer_json(p, in)) return web_error(r, 400, TXT(LOS_DATOS_LLEGARON_MAL_VUELVE_A)), API_RESPONDER;
    OpcionesGen o = bd.gen;
    auto u8 = [](int v) { return (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v); };   // (luego se arreglan)
    o.largo = u8(in["l"] | (int)o.largo);
    o.juegos = u8(in["j"] | (int)o.juegos);
    o.simbolos = u8(in["s"] | (int)o.simbolos);
    snprintf(o.mios, sizeof(o.mios), "%s", in["m"] | (const char *)o.mios);
    o.sin_parecidos = u8(in["sp"] | (int)o.sin_parecidos);
    gen_opciones_arreglar(o);
    bd.gen.largo = o.largo;   // (el modo —contraseña, frase o fácil de recordar— y lo de la frase, como estaban: en la
                              // web solo hay contraseñas)
    bd.gen.juegos = o.juegos;
    bd.gen.simbolos = o.simbolos;
    memcpy(bd.gen.mios, o.mios, sizeof(o.mios));
    bd.gen.sin_parecidos = o.sin_parecidos;
    o.frase = 0;
    const char *problema = gen_opciones_problema(o);
    if (problema) return web_error(r, 400, problema), API_RESPONDER;
    char c[GEN_SALIDA_MAX];
    bool ok = gen_con_opciones(c, sizeof(c), o);
    azar_borrar();
    if (!ok) {
        cripto_borrar(c, sizeof(c));
        return web_error(r, 503, TXT(NO_SE_PUDO_GENERAR_EL_GENERADOR)), API_RESPONDER;
    }
    double bits = gen_bits_opciones(o);
    JsonDocument doc(&s_asig);
    doc["p"] = (char *)c;   // (se copia; 'c' se borra enseguida)
    doc["bits"] = (int)bits;
    doc["fuerza"] = gen_fuerza(bits);
    opciones_json(o, doc);   // (los «míos» ya limpios)
    responder(r, 200, doc);
    cripto_borrar(c, sizeof(c));
    return API_RESPONDER;
}

static ResultadoApi api_borrar_clave(BaseDatos &bd, const PeticionApi &p, RespuestaWeb &r, DeshacerWeb &d)
{
    JsonDocument in(&s_asig);
    if (!leer_json(p, in)) return web_error(r, 400, TXT(LOS_DATOS_LLEGARON_MAL_VUELVE_A)), API_RESPONDER;
    int i = bd.indice_entrada(in["id"] | 0u);
    if (i < 0) return web_error(r, 404, TXT(ESA_CONTRASENA_YA_NO_EXISTE)), API_RESPONDER;
    d.siguiente = bd.siguiente;
    d.op = OW_ENT_BORRADA;
    d.idx = (size_t)i;
    d.ent = std::move(bd.entradas[i]);
    bd.entradas.erase(bd.entradas.begin() + i);
    if (!web_ok(r)) {
        web_deshacer(bd, d);
        return API_RESPONDER;
    }
    return API_GUARDAR;
}

static ResultadoApi api_archivos(const BaseDatos &bd, RespuestaWeb &r)
{
    VectorSeguro<uint16_t> idx;
    idx.reserve(bd.archivos.size());
    for (size_t i = 0; i < bd.archivos.size(); i++) idx.push_back((uint16_t)i);
    char ka[BD_MAX_NOMBRE_ARCH * 4 + 8], kb[BD_MAX_NOMBRE_ARCH * 4 + 8];
    std::sort(idx.begin(), idx.end(), [&](uint16_t a, uint16_t b) {
        bd_clave_orden(bd.archivos[a].nombre.c(), ka, sizeof(ka));
        bd_clave_orden(bd.archivos[b].nombre.c(), kb, sizeof(kb));
        int c = strcmp(ka, kb);
        return c ? c < 0 : bd.archivos[a].id < bd.archivos[b].id;
    });
    JsonDocument doc(&s_asig);
    JsonArray a = doc["archivos"].to<JsonArray>();
    for (uint16_t i : idx) {
        const ArchivoBd &x = bd.archivos[i];
        JsonObject o = a.add<JsonObject>();
        o["id"] = x.id;
        o["n"] = x.nombre.c();
        o["t"] = x.tam;
        if (x.mod) o["m"] = x.mod;
    }
    responder(r, 200, doc);
    return API_RESPONDER;
}

// Grabaciones de voz (0.7.8): la más nueva primero. Las que se están grabando (o esperan a
// cerrarse tras un corte de luz) no salen: aún no se pueden escuchar. El audio se pide aparte, por trozos
// (/api/grabacion?id=N, en ui_transferir.cpp: .wav descifrado bloque a bloque).
static ResultadoApi api_grabaciones(const BaseDatos &bd, RespuestaWeb &r)
{
    JsonDocument doc(&s_asig);
    JsonArray a = doc["grabaciones"].to<JsonArray>();
    for (size_t i = bd.grabaciones.size(); i-- > 0;) {
        const GrabacionBd &x = bd.grabaciones[i];
        if (x.estado != GRAB_LISTA) continue;
        JsonObject o = a.add<JsonObject>();
        o["id"] = x.id;
        o["n"] = x.nombre.c();
        if (x.fecha) o["m"] = x.fecha;
        o["ms"] = (uint32_t)((uint64_t)x.bytes * 1000u / 32000u);
        o["b"] = x.bytes;
        if (x.recuperada) o["r"] = 1;
    }
    responder(r, 200, doc);
    return API_RESPONDER;
}

static ResultadoApi api_borrar_archivo(BaseDatos &bd, const PeticionApi &p, RespuestaWeb &r, DeshacerWeb &d)
{
    JsonDocument in(&s_asig);
    if (!leer_json(p, in)) return web_error(r, 400, TXT(LOS_DATOS_LLEGARON_MAL_VUELVE_A)), API_RESPONDER;
    int i = bd.indice_archivo(in["id"] | 0u);
    if (i < 0) return web_error(r, 404, TXT(ESE_ARCHIVO_YA_NO_EXISTE)), API_RESPONDER;
    d.siguiente = bd.siguiente;
    d.op = OW_ARCH_BORRADO;
    d.idx = (size_t)i;
    d.arch = std::move(bd.archivos[i]);
    bd.archivos.erase(bd.archivos.begin() + i);
    if (!web_ok(r)) {
        web_deshacer(bd, d);
        return API_RESPONDER;
    }
    return API_GUARDAR;
}

static ResultadoApi api_csv(BaseDatos &bd, const PeticionApi &p, RespuestaWeb &r, DeshacerWeb &d)
{
    if (!p.cuerpo || p.n == 0) return web_error(r, 400, TXT(EL_ARCHIVO_ESTA_VACIO)), API_RESPONDER;
    if (p.n > WEB_CSV_MAX) return web_error(r, 413, TXT(EL_ARCHIVO_ES_DEMASIADO_GRANDE)), API_RESPONDER;
    ResumenCsv rs;
    VectorSeguro<AvisoCsv> av;
    size_t n_antes = bd.entradas.size();
    uint32_t sig = bd.siguiente;
    if (!csv_importar(bd, p.cuerpo, p.n, p.ahora_unix, &rs, &av))
        return web_error(r, 503, TXT(NO_HAY_MEMORIA_PARA_IMPORTARLO)), API_RESPONDER;
    if (rs.roto)
        return web_error(r, 400, TXT(EL_ARCHIVO_ESTA_CORTADO_UNAS)),
               API_RESPONDER;
    if (!rs.es_google)
        return web_error(r, 400, TXT(NO_PARECE_EL_ARCHIVO_DE)),
               API_RESPONDER;
    JsonDocument doc(&s_asig);
    doc["filas"] = rs.filas;
    doc["nuevas"] = rs.nuevas;
    doc["repetidas"] = rs.repetidas;
    doc["distintas"] = rs.distintas;
    doc["vacias"] = rs.vacias;
    doc["largas"] = rs.largas;
    doc["sin_sitio"] = rs.sin_sitio;
    JsonArray a = doc["avisos"].to<JsonArray>();
    for (const AvisoCsv &x : av) {
        JsonObject o = a.add<JsonObject>();
        o["w"] = x.web.c();
        o["u"] = x.usuario.c();
        if (x.larga) o["larga"] = true;
    }
    bool ok = responder(r, 200, doc);
    if (rs.nuevas == 0) return API_RESPONDER;   // nada nuevo: no hay que guardar
    d.op = OW_CSV;
    d.idx = n_antes;
    d.siguiente = sig;
    if (!ok) {
        web_deshacer(bd, d);
        return API_RESPONDER;
    }
    return API_GUARDAR;
}

ResultadoApi web_api(BaseDatos &bd, const PeticionApi &p, RespuestaWeb &r, DeshacerWeb &d)
{
    web_olvidar(d);
    const char *ru = p.ruta ? p.ruta : "";
    if (!p.post) {
        if (!strcmp(ru, "/api/estado")) return api_estado(bd, r);
        if (!strcmp(ru, "/api/notas")) return api_notas(bd, r);
        if (!strcmp(ru, "/api/nota")) return api_nota(bd, p, r);
        if (!strcmp(ru, "/api/claves")) return api_claves(bd, r);
        if (!strcmp(ru, "/api/clave")) return api_clave(bd, p, r);
        if (!strcmp(ru, "/api/archivos")) return api_archivos(bd, r);
        if (!strcmp(ru, "/api/grabaciones")) return api_grabaciones(bd, r);
        if (!strcmp(ru, "/api/generador")) return api_generador(bd, r);
    } else {
        if (!strcmp(ru, "/api/nota")) return api_guardar_nota(bd, p, r, d);
        if (!strcmp(ru, "/api/nota/borrar")) return api_borrar_nota(bd, p, r, d);
        if (!strcmp(ru, "/api/clave")) return api_guardar_clave(bd, p, r, d);
        if (!strcmp(ru, "/api/clave/borrar")) return api_borrar_clave(bd, p, r, d);
        if (!strcmp(ru, "/api/archivo/borrar")) return api_borrar_archivo(bd, p, r, d);
        if (!strcmp(ru, "/api/csv")) return api_csv(bd, p, r, d);
        if (!strcmp(ru, "/api/generar")) return api_generar(bd, p, r);
    }
    web_error(r, 404, TXT(NO_EXISTE));
    return API_RESPONDER;
}

// --- Archivos -----------------------------------------------------------------------------------------------
static bool termina_en(const char *s, const char *ext)
{
    size_t a = strlen(s), b = strlen(ext);
    if (a <= b) return false;
    for (size_t i = 0; i < b; i++) {
        char c = s[a - b + i];
        if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
        if (c != ext[i]) return false;
    }
    return true;
}

bool web_subida_leer(const char *cuerpo, size_t n, char *nombre, size_t n_nombre, const char **datos, size_t *n_datos,
                     const char **error)
{
    *datos = nullptr;
    *n_datos = 0;
    if (n_nombre) nombre[0] = 0;
    const char *nl = cuerpo ? (const char *)memchr(cuerpo, '\n', n < 400 ? n : 400) : nullptr;
    if (!nl) {
        *error = TXT(FALTA_EL_NOMBRE_DEL_ARCHIVO);
        return false;
    }
    size_t ln = (size_t)(nl - cuerpo);
    if (ln && cuerpo[ln - 1] == '\r') ln--;
    if (ln == 0 || ln >= n_nombre) {
        *error = TXT(EL_NOMBRE_DEL_ARCHIVO_NO_VALE_80);
        return false;
    }
    memcpy(nombre, cuerpo, ln);
    nombre[ln] = 0;
    bool raro = !utf8_valido(nombre) || !strcmp(nombre, ".") || !strcmp(nombre, "..") || nombre[0] == ' ';
    for (size_t i = 0; i < ln && !raro; i++) {
        uint8_t c = (uint8_t)nombre[i];
        raro = c < 0x20 || c == 0x7F || c == '/' || c == '\\';
    }
    if (raro || utf8_longitud(nombre) > BD_MAX_NOMBRE_ARCH) {
        nombre[0] = 0;
        *error = TXT(EL_NOMBRE_DEL_ARCHIVO_NO_VALE_80_2);
        return false;
    }
    if (!termina_en(nombre, ".txt") && !termina_en(nombre, ".md") && !termina_en(nombre, ".csv")) {
        nombre[0] = 0;
        *error = TXT(SOLO_SE_PUEDEN_SUBIR_ARCHIVOS_DE);
        return false;
    }
    const char *d = nl + 1;
    size_t nd = n - (size_t)(d - cuerpo);
    if (nd > WEB_ARCHIVO_MAX) {
        *error = TXT(EL_ARCHIVO_PASA_DE_64_KB);
        return false;
    }
    // (quien llama deja un 0 tras el cuerpo: cuerpo[n] == 0)
    if (memchr(d, 0, nd) || !utf8_valido(d)) {
        *error = TXT(NO_ES_UN_ARCHIVO_DE_TEXTO_EN_UTF);
        return false;
    }
    *datos = d;
    *n_datos = nd;
    return true;
}

bool web_archivo_anadir(BaseDatos &bd, const char *nombre, uint32_t tam, const char *fid, uint32_t ahora_unix,
                        DeshacerWeb &d)
{
    web_olvidar(d);
    if (bd.archivos.size() >= BD_MAX_ARCHIVOS || !bd_fid_valido(fid)) return false;
    ArchivoBd a;
    if (!a.nombre.poner(nombre, BD_MAX_NOMBRE_ARCH)) return false;
    d.siguiente = bd.siguiente;
    d.idx = bd.archivos.size();
    d.op = OW_ARCH_NUEVO;
    a.id = bd.nuevo_id();
    a.mod = ahora_unix;
    a.tam = tam;
    memcpy(a.fid, fid, BD_ARCH_FID + 1);
    bd.archivos.push_back(std::move(a));
    return true;
}

void web_disposicion(const char *nombre, char *out, size_t n)
{
    static const char H[] = NO_T("0123456789ABCDEF");
    size_t k = 0;
    auto pon = [&](char c) {
        if (k + 1 < n) out[k++] = c;
    };
    for (const char *s = NO_T("attachment; filename=\""); *s; s++) pon(*s);
    for (const char *s = nombre; *s; s++) {
        uint8_t c = (uint8_t)*s;
        pon((c < 0x20 || c >= 0x7F || c == '"' || c == '\\') ? '_' : (char)c);
    }
    for (const char *s = NO_T("\"; filename*=UTF-8''"); *s; s++) pon(*s);
    for (const char *s = nombre; *s; s++) {
        uint8_t c = (uint8_t)*s;
        bool libre = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' ||
                     c == '.' || c == '_' || c == '~';
        if (libre) {
            pon((char)c);
        } else if (k + 3 < n) {
            pon('%');
            pon(H[c >> 4]);
            pon(H[c & 15]);
        }
    }
    if (n) out[k < n ? k : n - 1] = 0;
}

// --- Entrar -------------------------------------------------------------------------------------------------
TipoEntrar web_entrar_leer(const char *cuerpo, size_t n, char clave[WEB_CLAVE_NORM], uint8_t qr[WEB_QR_TAM],
                           bool *valido)
{
    memset(clave, 0, WEB_CLAVE_NORM);
    memset(qr, 0, WEB_QR_TAM);
    *valido = false;
    if (!cuerpo || !n || n > 1024) return ENT_MAL;
    JsonDocument doc(&s_asig);   // (lo copiado se borra al soltarlo: lleva la contraseña)
    if (deserializeJson(doc, cuerpo, n) || !doc.is<JsonObjectConst>()) return ENT_MAL;
    JsonVariantConst c = doc["clave"], q = doc["qr"];
    if (c.is<const char *>() && q.isNull()) {
        *valido = web_clave_normalizar(c.as<const char *>(), clave);
        if (!*valido) memset(clave, 0, WEB_CLAVE_NORM);
        return ENT_CLAVE;
    }
    if (q.is<const char *>() && c.isNull()) {
        *valido = web_token_leer(q.as<const char *>(), qr);
        if (!*valido) memset(qr, 0, WEB_QR_TAM);
        return ENT_QR;
    }
    return ENT_MAL;
}

bool web_entrar_ok(RespuestaWeb &r, const uint8_t token[WEB_SESION_TAM])
{
    char t[WEB_SESION_TXT];
    web_hex(token, WEB_SESION_TAM, t);
    JsonDocument doc(&s_asig);
    doc["token"] = (const char *)t;   // (se copia: el documento se borra al soltarlo)
    doc["sesion_s"] = WEB_SESION_MS / 1000u;
    bool ok = responder(r, 200, doc);
    cripto_borrar(t, sizeof(t));
    return ok;
}

bool web_entrar_mal(RespuestaWeb &r, bool qr, uint16_t fallos, uint16_t limite)
{
    char m[160];
    snprintf(m, sizeof(m), TXT(FALLOS_DE),
             qr ? TXT(EL_CODIGO_QR_NO_VALE_YA_SE_USO_O)
                : TXT(CONTRASENA_WEB_INCORRECTA),
             (unsigned)fallos, (unsigned)limite);
    JsonDocument doc(&s_asig);
    doc["error"] = (const char *)m;
    doc["fallos"] = fallos;
    doc["limite"] = limite;
    return responder(r, 401, doc);
}

bool web_espera(RespuestaWeb &r, uint32_t ms)
{
    uint32_t s = (ms + 999u) / 1000u;
    if (s == 0) s = 1;
    char m[96];
    if (s < 120) snprintf(m, sizeof(m), TXT(ESPERA_S_PARA_VOLVER_A), (unsigned)s);
    else snprintf(m, sizeof(m), TXT(ESPERA_MIN_PARA_VOLVER_A), (unsigned)((s + 59u) / 60u));
    JsonDocument doc(&s_asig);
    doc["error"] = (const char *)m;
    doc["espera_s"] = s;
    return responder(r, 429, doc);
}

// --- Entrar aprobando en el T-Deck --------------------------------------------------------------------------------
static bool pasado(uint32_t desde, uint32_t ahora, uint32_t ms) { return (uint32_t)(ahora - desde) >= ms; }

ResPedir web_apr_pedir(Aprobacion &a, const uint8_t azar[WEB_APR_AZAR], uint32_t ahora, uint32_t *espera_ms)
{
    if (espera_ms) *espera_ms = 0;
    if (a.bloqueo_hasta) {
        if ((int32_t)(a.bloqueo_hasta - ahora) > 0) {
            if (espera_ms) *espera_ms = a.bloqueo_hasta - ahora;
            return PEDIR_BLOQUEADO;
        }
        a.bloqueo_hasta = 0;
        a.rechazos = 0;
    }
    if (web_apr_pendiente(a, ahora)) return PEDIR_OCUPADO;
    memcpy(a.id, azar, WEB_SESION_TAM);
    uint32_t v = (uint32_t)azar[WEB_SESION_TAM] | (uint32_t)azar[WEB_SESION_TAM + 1] << 8 |
                 (uint32_t)azar[WEB_SESION_TAM + 2] << 16 | (uint32_t)azar[WEB_SESION_TAM + 3] << 24;
    a.numero = (uint16_t)(v % 10000u);
    a.desde_ms = ahora;
    a.estado = APR_ESPERA;
    return PEDIR_OK;
}

static void apr_soltar(Aprobacion &a)
{
    cripto_borrar(a.id, sizeof(a.id));
    a.numero = 0;
    a.estado = APR_NINGUNA;
}

bool web_apr_pendiente(Aprobacion &a, uint32_t ahora)
{
    if (a.estado != APR_NINGUNA && pasado(a.desde_ms, ahora, WEB_APR_CADUCA_MS)) apr_soltar(a);
    return a.estado == APR_ESPERA;
}

bool web_apr_responder(Aprobacion &a, bool si, uint32_t ahora)
{
    if (!web_apr_pendiente(a, ahora)) return false;
    if (si) {
        a.estado = APR_APROBADA;
        a.rechazos = 0;
    } else {
        a.estado = APR_RECHAZADA;
        if (++a.rechazos >= WEB_APR_MAX_RECHAZOS) a.bloqueo_hasta = (ahora + WEB_APR_BLOQUEO_MS) | 1u;
    }
    return true;
}

EstadoApr web_apr_consultar(Aprobacion &a, const uint8_t id[WEB_SESION_TAM], uint32_t ahora)
{
    web_apr_pendiente(a, ahora);   // (olvida la caducada)
    if (a.estado == APR_NINGUNA || !cripto_iguales(id, a.id, WEB_SESION_TAM)) return APR_NINGUNA;
    EstadoApr e = a.estado;
    if (e != APR_ESPERA) apr_soltar(a);   // de un solo uso
    return e;
}

void web_apr_olvidar(Aprobacion &a)
{
    apr_soltar(a);
    a.rechazos = 0;
    a.bloqueo_hasta = 0;
}

bool web_apr_leer(const char *cuerpo, size_t n, uint8_t id[WEB_SESION_TAM])
{
    memset(id, 0, WEB_SESION_TAM);
    if (!cuerpo || !n || n > 256) return false;
    JsonDocument doc(&s_asig);
    if (deserializeJson(doc, cuerpo, n) || !doc.is<JsonObjectConst>()) return false;
    JsonVariantConst p = doc["pide"];
    return p.is<const char *>() && web_hex_leer(p.as<const char *>(), id, WEB_SESION_TAM);
}

bool web_apr_respuesta_pedir(RespuestaWeb &r, const Aprobacion &a)
{
    char t[WEB_SESION_TXT], num[8];
    web_hex(a.id, WEB_SESION_TAM, t);
    snprintf(num, sizeof(num), "%04u", (unsigned)a.numero);
    JsonDocument doc(&s_asig);
    doc["pide"] = (const char *)t;
    doc["numero"] = (const char *)num;
    doc["caduca_s"] = WEB_APR_CADUCA_MS / 1000u;
    bool ok = responder(r, 200, doc);
    cripto_borrar(t, sizeof(t));
    return ok;
}

bool web_apr_respuesta_espera(RespuestaWeb &r)
{
    JsonDocument doc(&s_asig);
    doc["espera"] = true;
    return responder(r, 200, doc);
}

bool web_respuesta_modo(RespuestaWeb &r, bool aprobar)
{
    JsonDocument doc(&s_asig);
    doc["aprobar"] = aprobar;
    return responder(r, 200, doc);
}

// ============================================================================================================
// Respuesta DHCP directa
// ============================================================================================================
static uint32_t suma16(const uint8_t *p, size_t n, uint32_t s)
{
    for (size_t i = 0; i < n; i += 2) s += ((uint32_t)p[i] << 8) | (i + 1 < n ? p[i + 1] : 0u);
    return s;
}

static uint16_t suma_final(uint32_t s)
{
    while (s >> 16) s = (s & 0xFFFF) + (s >> 16);
    return (uint16_t)~s;
}

static void poner16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)v;
}

bool web_dhcp_marco(uint8_t *marco, size_t n, const uint8_t mac_ap[6], const uint8_t ip_ap[4])
{
    static const uint8_t MARCA[4] = {0x63, 0x82, 0x53, 0x63};
    const uint8_t *m = marco + DHCP_CABECERAS;
    // op = 2 (respuesta), Ethernet, 6 bytes de dirección (chaddr, en el 28) y la marca de DHCP en el 236.
    if (n < 240 || n > 1400 || m[0] != 2 || m[1] != 1 || m[2] != 6 || memcmp(m + 236, MARCA, 4)) return false;
    if (m[28] & 1) return false;   // (una dirección de grupo no es de un aparato)
    memcpy(marco, m + 28, 6);
    memcpy(marco + 6, mac_ap, 6);
    poner16(marco + 12, 0x0800);
    uint8_t *ip = marco + 14, *udp = marco + 34;
    memset(ip, 0, 28);
    ip[0] = 0x45;
    poner16(ip + 2, (uint16_t)(28 + n));
    ip[8] = 64;
    ip[9] = 17;
    memcpy(ip + 12, ip_ap, 4);
    memset(ip + 16, 0xFF, 4);   // (en la IP, 255.255.255.255: el aparato aún no tiene la suya)
    poner16(ip + 10, suma_final(suma16(ip, 20, 0)));
    poner16(udp, 67);
    poner16(udp + 2, 68);
    poner16(udp + 4, (uint16_t)(8 + n));
    uint16_t c = suma_final(suma16(udp, 8 + n, suma16(ip + 12, 8, 17u + 8u + (uint32_t)n)));
    poner16(udp + 6, c ? c : 0xFFFF);
    return true;
}
