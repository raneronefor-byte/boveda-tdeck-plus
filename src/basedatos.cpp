// basedatos.cpp — Ver basedatos.h.
#include <ArduinoJson.h>
#include <stdio.h>
#include <string.h>
#include <algorithm>
#include "basedatos.h"
#include "crypto.h"
#include "memoria.h"
#include "textos.h"
#include "utf8.h"
#include "utilidades.h"   // cal_desde_fecha (fechas de las notas por día)

// --- Memoria de ArduinoJson: la misma que se borra al liberarse ------------------------------
namespace {
class AsignadorSeguro : public ArduinoJson::Allocator {
public:
    void *allocate(size_t n) override { return mem_reservar(n); }
    void deallocate(void *p) override { mem_liberar(p); }
    void *reallocate(void *p, size_t n) override { return mem_redimensionar(p, n); }
};
AsignadorSeguro s_asignador;
}

// --- Texto -------------------------------------------------------------------------------------
Texto &Texto::operator=(Texto &&o) noexcept
{
    if (this != &o) {
        liberar();
        p_ = o.p_;
        o.p_ = nullptr;
    }
    return *this;
}

void Texto::liberar()
{
    if (p_) mem_liberar(p_);   // lo borra antes de soltarlo
    p_ = nullptr;
}

bool Texto::poner(const char *s, size_t max_car)
{
    if (!s || !*s) {
        liberar();
        return true;
    }
    // Bytes de los primeros 'max_car' caracteres (un byte inválido cuenta como uno).
    size_t b = 0, c = 0;
    while (s[b] && c < max_car) {
        uint8_t k = utf8_secuencia(s + b);
        b += k ? k : 1;
        c++;
    }
    char *p = (char *)mem_reservar(b + 1);
    if (!p) return false;
    memcpy(p, s, b);
    p[b] = 0;
    utf8_sanear(p);   // lo que viene de la tarjeta: siempre UTF-8 válido
    liberar();
    p_ = p;
    return true;
}

// --- Contraseña pendiente e historial (versión 7) ------------------------------------
bool bd_copiar_entrada(Entrada &dst, const Entrada &src)
{
    dst.id = src.id;
    dst.mod = src.mod;
    dst.origen = src.origen;
    if (!dst.web.poner(src.web.c(), BD_MAX_WEB) || !dst.nombre.poner(src.nombre.c(), BD_MAX_NOMBRE) ||
        !dst.usuario.poner(src.usuario.c(), BD_MAX_USUARIO) || !dst.clave.poner(src.clave.c(), BD_MAX_CLAVE) ||
        !dst.nota.poner(src.nota.c(), BD_MAX_NOTA_CLAVE) || !dst.pendiente.poner(src.pendiente.c(), BD_MAX_CLAVE))
        return false;
    VectorSeguro<ClaveVieja> h;
    h.reserve(src.historial.size());
    for (const ClaveVieja &v : src.historial) {
        ClaveVieja c;
        c.fecha = v.fecha;
        if (!c.clave.poner(v.clave.c(), BD_MAX_CLAVE)) return false;
        h.push_back(std::move(c));
    }
    dst.historial.swap(h);   // (lo que hubiera se borra al soltarlo)
    return true;
}

bool bd_historial_anadir(Entrada &e, const char *clave, uint32_t fecha)
{
    if (!clave || !clave[0]) return true;
    ClaveVieja c;
    c.fecha = fecha;
    if (!c.clave.poner(clave, BD_MAX_CLAVE)) return false;
    for (size_t i = 0; i < e.historial.size(); i++) {
        if (strcmp(e.historial[i].clave.c(), c.clave.c()) == 0) {
            e.historial.erase(e.historial.begin() + (long)i);   // la repetida sale (se borra al soltarla)
            break;
        }
    }
    e.historial.insert(e.historial.begin(), std::move(c));
    while (e.historial.size() > BD_MAX_HISTORIAL) e.historial.pop_back();
    return true;
}

bool bd_heredar(Entrada &nueva, const Entrada &vieja, uint32_t ahora)
{
    Entrada t;   // (se copia aparte: si falta memoria, 'nueva' no queda a medias)
    if (!bd_copiar_entrada(t, vieja)) return false;
    if (!vieja.clave.vacio() && strcmp(vieja.clave.c(), nueva.clave.c()) != 0 &&
        !bd_historial_anadir(t, vieja.clave.c(), ahora))
        return false;
    if (!t.pendiente.vacio() && strcmp(t.pendiente.c(), nueva.clave.c()) == 0) t.pendiente.liberar();
    nueva.pendiente = std::move(t.pendiente);
    nueva.historial.swap(t.historial);
    return true;
}

bool bd_confirmar_pendiente(Entrada &e, uint32_t ahora)
{
    if (e.pendiente.vacio()) return false;
    Entrada t;
    if (!bd_copiar_entrada(t, e) || !bd_historial_anadir(t, e.clave.c(), ahora)) return false;
    e.historial.swap(t.historial);
    e.clave = std::move(e.pendiente);   // (la pendiente queda vacía)
    e.mod = ahora;
    return true;
}

// --- BaseDatos ---------------------------------------------------------------------------------
void BaseDatos::vaciar()
{
    VectorSeguro<Nota>().swap(notas);         // cada Texto se borra al destruirse
    VectorSeguro<Entrada>().swap(entradas);
    VectorSeguro<NotaDia>().swap(dias);
    VectorSeguro<Lugar>().swap(lugares);
    VectorSeguro<CuentaOtp>().swap(totp);
    VectorSeguro<OperacionCalc>().swap(calc);
    VectorSeguro<RedWifi>().swap(redes);
    VectorSeguro<ArchivoBd>().swap(archivos);
    VectorSeguro<GrabacionBd>().swap(grabaciones);
    grab_vol = 6;
    grab_sens = 1;
    web_clave.liberar();
    web_cert.liberar();
    wifi_preguntar = 0;
    web_https = 0;
    web_aprobar = 0;
    util_libre = 0;
    tiempo_lugar = 0;
    gen = OpcionesGen();
    siguiente = 1;
}

uint32_t BaseDatos::nuevo_id()
{
    if (siguiente == 0) siguiente = 1;
    return siguiente++;
}

int BaseDatos::indice_nota(uint32_t id) const
{
    for (size_t i = 0; i < notas.size(); i++)
        if (notas[i].id == id) return (int)i;
    return -1;
}

int BaseDatos::indice_entrada(uint32_t id) const
{
    for (size_t i = 0; i < entradas.size(); i++)
        if (entradas[i].id == id) return (int)i;
    return -1;
}

int BaseDatos::indice_dia(uint32_t fecha) const
{
    for (size_t i = 0; i < dias.size(); i++)
        if (dias[i].fecha == fecha) return (int)i;
    return -1;
}

int BaseDatos::indice_lugar(uint32_t id) const
{
    for (size_t i = 0; i < lugares.size(); i++)
        if (lugares[i].id == id) return (int)i;
    return -1;
}

int BaseDatos::indice_totp(uint32_t id) const
{
    for (size_t i = 0; i < totp.size(); i++)
        if (totp[i].id == id) return (int)i;
    return -1;
}

int BaseDatos::indice_red(uint32_t id) const
{
    for (size_t i = 0; i < redes.size(); i++)
        if (redes[i].id == id) return (int)i;
    return -1;
}

int BaseDatos::indice_red_ssid(const char *ssid) const
{
    if (!ssid) return -1;
    for (size_t i = 0; i < redes.size(); i++)
        if (strcmp(redes[i].ssid.c(), ssid) == 0) return (int)i;
    return -1;
}

int BaseDatos::indice_grabacion(uint32_t id) const
{
    for (size_t i = 0; i < grabaciones.size(); i++)
        if (grabaciones[i].id == id) return (int)i;
    return -1;
}

int BaseDatos::indice_archivo(uint32_t id) const
{
    for (size_t i = 0; i < archivos.size(); i++)
        if (archivos[i].id == id) return (int)i;
    return -1;
}

bool bd_fid_valido(const char *fid)
{
    if (!fid) return false;
    size_t i = 0;
    for (; fid[i]; i++) {
        char c = fid[i];
        if (i >= BD_ARCH_FID || !((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    }
    return i == BD_ARCH_FID;
}

// ¿Solo letras de base64 (lo que se guarda del certificado)?
static bool es_base64(const char *s)
{
    for (; *s; s++) {
        char c = *s;
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '+' || c == '/' ||
              c == '='))
            return false;
    }
    return true;
}

bool bd_anadir_calc_en(VectorSeguro<OperacionCalc> &v, const char *expr, const char *res)
{
    if (!expr || !res || !expr[0] || !res[0]) return false;
    OperacionCalc x;
    if (!x.expr.poner(expr, BD_MAX_EXPR) || !x.res.poner(res, BD_MAX_RESULTADO)) return false;
    if (v.size() >= BD_MAX_CALC) v.erase(v.begin(), v.begin() + (v.size() - BD_MAX_CALC + 1));
    v.push_back(std::move(x));
    return true;
}

bool bd_anadir_calc(BaseDatos &bd, const char *expr, const char *res) { return bd_anadir_calc_en(bd.calc, expr, res); }

// Ids 0 o repetidos (no debería pasar: el archivo va autenticado) -> ids nuevos.
static void arreglar_ids(BaseDatos &bd)
{
    VectorSeguro<uint32_t *> ids;
    ids.reserve(bd.notas.size() + bd.entradas.size() + bd.dias.size() + bd.lugares.size() + bd.totp.size() +
                bd.redes.size() + bd.archivos.size() + bd.grabaciones.size());
    uint32_t max = 0;
    for (Nota &x : bd.notas) ids.push_back(&x.id);
    for (Entrada &x : bd.entradas) ids.push_back(&x.id);
    for (NotaDia &x : bd.dias) ids.push_back(&x.id);
    for (Lugar &x : bd.lugares) ids.push_back(&x.id);
    for (CuentaOtp &x : bd.totp) ids.push_back(&x.id);
    for (RedWifi &x : bd.redes) ids.push_back(&x.id);
    for (ArchivoBd &x : bd.archivos) ids.push_back(&x.id);
    for (GrabacionBd &x : bd.grabaciones) ids.push_back(&x.id);
    for (uint32_t *p : ids) max = std::max(max, *p);
    std::stable_sort(ids.begin(), ids.end(), [](uint32_t *a, uint32_t *b) { return *a < *b; });
    // Ordenados por id, los repetidos quedan juntos: el primero conserva el suyo.
    uint32_t anterior = 0;
    bool hay = false;
    for (uint32_t *p : ids) {
        uint32_t v = *p;
        if (v == 0 || (hay && v == anterior)) {
            *p = ++max;
            continue;
        }
        anterior = v;
        hay = true;
    }
    if (bd.siguiente <= max) bd.siguiente = max + 1;
}

ResultadoBd bd_desde_json(BaseDatos &bd, const char *json, size_t n)
{
    bd.vaciar();
    JsonDocument doc(&s_asignador);
    DeserializationError e = deserializeJson(doc, json, n);
    if (e) return e == DeserializationError::NoMemory ? BD_SIN_MEMORIA : BD_JSON_MAL;
    JsonObjectConst raiz = doc.as<JsonObjectConst>();
    if (raiz.isNull()) return BD_JSON_MAL;
    int v = raiz["v"] | 0;
    if (v < 1) return BD_JSON_MAL;
    if (v > BD_VERSION) return BD_VERSION_NUEVA;
    JsonArrayConst notas = raiz["notas"], claves = raiz["claves"];
    // (versión 1: no hay estas cuatro; quedan vacías)
    JsonArrayConst dias = raiz["dias"], lugares = raiz["lugares"], totp = raiz["totp"], calc = raiz["calc"];
    // (versiones 1 y 2: no hay redes ni ajustes; quedan los de por defecto)
    JsonArrayConst redes = raiz["redes"];
    JsonObjectConst aj = raiz["aj"];
    // (versiones 1 a 3: no hay archivos ni certificado)
    JsonArrayConst arch = raiz["arch"];
    JsonObjectConst web = raiz["web"];
    // (versiones 1 a 5: no hay grabaciones)
    JsonArrayConst grab = raiz["grab"];
    if (notas.size() > BD_MAX_NOTAS || claves.size() > BD_MAX_ENTRADAS || dias.size() > BD_MAX_DIAS ||
        lugares.size() > BD_MAX_LUGARES || totp.size() > BD_MAX_TOTP || redes.size() > BD_MAX_REDES ||
        arch.size() > BD_MAX_ARCHIVOS || grab.size() > BD_MAX_GRABACIONES)
        return BD_DEMASIADOS;

    bd.notas.reserve(notas.size());
    for (JsonObjectConst o : notas) {
        Nota x;
        x.id = o["id"] | 0u;
        x.mod = o["m"] | 0u;
        int c = o["c"] | 0;
        x.color = (c >= 0 && c < BD_COLORES) ? (uint8_t)c : 0;
        if (!x.titulo.poner(o["t"] | "", BD_MAX_TITULO) || !x.texto.poner(o["x"] | "", BD_MAX_TEXTO)) {
            bd.vaciar();
            return BD_SIN_MEMORIA;
        }
        bd.notas.push_back(std::move(x));
    }
    bd.entradas.reserve(claves.size());
    for (JsonObjectConst o : claves) {
        Entrada x;
        x.id = o["id"] | 0u;
        x.mod = o["m"] | 0u;
        // Grupo (versión 5): "g":1 = del CSV de Google. Las de antes, todas a Google.
        x.origen = (v < 5 || (int)(o["g"] | 0) == 1) ? ORIGEN_GOOGLE : ORIGEN_MIA;
        if (!x.web.poner(o["w"] | "", BD_MAX_WEB) || !x.nombre.poner(o["n"] | "", BD_MAX_NOMBRE) ||
            !x.usuario.poner(o["u"] | "", BD_MAX_USUARIO) || !x.clave.poner(o["p"] | "", BD_MAX_CLAVE) ||
            !x.nota.poner(o["o"] | "", BD_MAX_NOTA_CLAVE) || !x.pendiente.poner(o["pp"] | "", BD_MAX_CLAVE)) {
            bd.vaciar();
            return BD_SIN_MEMORIA;
        }
        // Historial (versión 7): la más reciente primero; las vacías se saltan y, si hubiera más, se quedan
        // las BD_MAX_HISTORIAL primeras.
        JsonArrayConst h = o["h"];
        for (JsonObjectConst hv : h) {
            if (x.historial.size() >= BD_MAX_HISTORIAL) break;
            const char *k = hv["p"] | "";
            if (!k[0]) continue;
            ClaveVieja c;
            c.fecha = hv["f"] | 0u;
            if (!c.clave.poner(k, BD_MAX_CLAVE)) {
                bd.vaciar();
                return BD_SIN_MEMORIA;
            }
            x.historial.push_back(std::move(c));
        }
        bd.entradas.push_back(std::move(x));
    }
    bd.dias.reserve(dias.size());
    for (JsonObjectConst o : dias) {
        NotaDia x;
        x.id = o["id"] | 0u;
        x.fecha = o["f"] | 0u;
        x.mod = o["m"] | 0u;
        int y, m, d;
        if (!cal_desde_fecha(x.fecha, &y, &m, &d) || bd.indice_dia(x.fecha) >= 0) continue;   // fecha mala o repetida
        if (!x.texto.poner(o["x"] | "", BD_MAX_TEXTO_DIA)) {
            bd.vaciar();
            return BD_SIN_MEMORIA;
        }
        bd.dias.push_back(std::move(x));
    }
    bd.lugares.reserve(lugares.size());
    for (JsonObjectConst o : lugares) {
        Lugar x;
        x.id = o["id"] | 0u;
        x.mod = o["m"] | 0u;
        x.lat_e7 = o["la"] | 0;
        x.lon_e7 = o["lo"] | 0;
        if (x.lat_e7 < -900000000 || x.lat_e7 > 900000000 || x.lon_e7 < -1800000000 || x.lon_e7 > 1800000000) continue;
        if (!x.nombre.poner(o["n"] | "", BD_MAX_NOMBRE_UT)) {
            bd.vaciar();
            return BD_SIN_MEMORIA;
        }
        bd.lugares.push_back(std::move(x));
    }
    bd.totp.reserve(totp.size());
    for (JsonObjectConst o : totp) {
        CuentaOtp x;
        x.id = o["id"] | 0u;
        x.mod = o["m"] | 0u;
        int dg = o["d"] | 6, pe = o["p"] | 30, al = o["a"] | 0;
        x.digitos = (dg >= 6 && dg <= 8) ? (uint8_t)dg : 6;
        x.periodo = (pe >= 10 && pe <= 120) ? (uint8_t)pe : 30;
        x.alg = (al >= 0 && al <= 2) ? (uint8_t)al : 0;
        if (!x.nombre.poner(o["n"] | "", BD_MAX_NOMBRE_UT) || !x.secreto.poner(o["s"] | "", BD_MAX_SECRETO)) {
            bd.vaciar();
            return BD_SIN_MEMORIA;
        }
        bd.totp.push_back(std::move(x));
    }
    // Historial de la calculadora: si hubiera más de BD_MAX_CALC, se quedan las más nuevas.
    size_t saltar = calc.size() > BD_MAX_CALC ? calc.size() - BD_MAX_CALC : 0;
    bd.calc.reserve(calc.size() - saltar);
    for (JsonObjectConst o : calc) {
        if (saltar) {
            saltar--;
            continue;
        }
        OperacionCalc x;
        const char *e = o["e"] | "", *r = o["r"] | "";
        if (!e[0] || !r[0]) continue;   // línea vacía: no vale
        if (!x.expr.poner(e, BD_MAX_EXPR) || !x.res.poner(r, BD_MAX_RESULTADO)) {
            bd.vaciar();
            return BD_SIN_MEMORIA;
        }
        bd.calc.push_back(std::move(x));
    }
    bd.redes.reserve(redes.size());
    for (JsonObjectConst o : redes) {
        RedWifi x;
        x.id = o["id"] | 0u;
        x.mod = o["m"] | 0u;
        const char *ss = o["s"] | "", *k = o["k"] | "";
        // Nombre de 1 a 32 bytes y contraseña de 64 como mucho (si no, el Wi-Fi no la admitiría).
        if (!ss[0] || strlen(ss) > BD_MAX_SSID || strlen(k) > BD_MAX_CLAVE_WIFI || bd.indice_red_ssid(ss) >= 0) continue;
        if (!x.ssid.poner(ss, BD_MAX_SSID) || !x.clave.poner(k, BD_MAX_CLAVE_WIFI)) {
            bd.vaciar();
            return BD_SIN_MEMORIA;
        }
        bd.redes.push_back(std::move(x));
    }
    bd.archivos.reserve(arch.size());
    for (JsonObjectConst o : arch) {
        ArchivoBd x;
        x.id = o["id"] | 0u;
        x.mod = o["m"] | 0u;
        x.tam = o["t"] | 0u;
        const char *f = o["f"] | "";
        bool repetido = false;
        for (const ArchivoBd &y : bd.archivos) repetido = repetido || strcmp(y.fid, f) == 0;
        if (!bd_fid_valido(f) || repetido) continue;   // sin su archivo no sirve de nada
        memcpy(x.fid, f, BD_ARCH_FID + 1);
        if (!x.nombre.poner(o["n"] | "", BD_MAX_NOMBRE_ARCH)) {
            bd.vaciar();
            return BD_SIN_MEMORIA;
        }
        bd.archivos.push_back(std::move(x));
    }
    bd.grabaciones.reserve(grab.size());
    for (JsonObjectConst o : grab) {
        GrabacionBd x;
        x.id = o["id"] | 0u;
        x.fecha = o["m"] | 0u;
        x.bytes = o["b"] | 0u;
        x.estado = (int)(o["e"] | 0) == GRAB_GRABANDO ? GRAB_GRABANDO : GRAB_LISTA;
        x.recuperada = (int)(o["r"] | 0) ? 1 : 0;
        uint32_t nv = o["p"] | 0u;   // (v0.7.10, opcional: las de antes no lo llevan)
        x.nivel = nv > 32767u ? 32767u : (uint16_t)nv;
        const char *f = o["f"] | "";
        bool repetido = false;
        for (const GrabacionBd &y : bd.grabaciones) repetido = repetido || strcmp(y.fid, f) == 0;
        if (!bd_fid_valido(f) || repetido) continue;   // sin su archivo no sirve de nada
        memcpy(x.fid, f, BD_ARCH_FID + 1);
        if (!x.nombre.poner(o["n"] | "", BD_MAX_NOMBRE_GRAB)) {
            bd.vaciar();
            return BD_SIN_MEMORIA;
        }
        bd.grabaciones.push_back(std::move(x));
    }
    const char *wk = web["k"] | "", *wc = web["c"] | "";
    if (es_base64(wk) && es_base64(wc) && strlen(wk) <= BD_MAX_WEB_B64 && strlen(wc) <= BD_MAX_WEB_B64) {
        if (!bd.web_clave.poner(wk, BD_MAX_WEB_B64) || !bd.web_cert.poner(wc, BD_MAX_WEB_B64)) {
            bd.vaciar();
            return BD_SIN_MEMORIA;
        }
    }
    int wp = aj["wp"] | 0;
    bd.wifi_preguntar = wp ? 1 : 0;
    int wh = aj["wh"] | 0;
    bd.web_https = wh ? 1 : 0;
    int wa = aj["wa"] | 0;
    bd.web_aprobar = wa ? 1 : 0;
    int ul = aj["ul"] | 0;   // (V7, opcional)
    bd.util_libre = ul ? 1 : 0;
    bd.tiempo_lugar = aj["tl"] | 0u;
    int gv = aj["gv"] | 6, gs = aj["gs"] | 1;
    bd.grab_vol = (uint8_t)(gv < 0 ? 0 : gv > 10 ? 10 : gv);
    bd.grab_sens = (uint8_t)(gs < 0 || gs > 2 ? 1 : gs);
    JsonObjectConst ge = raiz["gen"];   // (opcional: sin él, las opciones de por defecto)
    if (!ge.isNull()) {
        OpcionesGen &g = bd.gen;
        auto u8 = [](int v) { return (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v); };   // (luego se arreglan)
        g.frase = u8(ge["f"] | (int)g.frase);
        g.largo = u8(ge["l"] | (int)g.largo);
        g.juegos = u8(ge["j"] | (int)g.juegos);
        g.simbolos = u8(ge["s"] | (int)g.simbolos);
        snprintf(g.mios, sizeof(g.mios), "%s", ge["m"] | (const char *)g.mios);
        g.sin_parecidos = u8(ge["sp"] | (int)g.sin_parecidos);
        g.palabras = u8(ge["p"] | (int)g.palabras);
        const char *sep = ge["sep"] | "-";
        g.sep = sep[0] ? sep[0] : '-';
        g.mayus = u8(ge["my"] | (int)g.mayus);
        g.numero = u8(ge["nu"] | (int)g.numero);
        gen_opciones_arreglar(g);
    }
    bd.siguiente = raiz["sig"] | 1u;
    arreglar_ids(bd);
    if (bd.tiempo_lugar && bd.indice_lugar(bd.tiempo_lugar) < 0) bd.tiempo_lugar = 0;   // el lugar ya no está
    return BD_OK;
}

char *bd_a_json(const BaseDatos &bd, size_t *n)
{
    *n = 0;
    JsonDocument doc(&s_asignador);
    doc["v"] = BD_VERSION;
    doc["sig"] = bd.siguiente;
    JsonArray an = doc["notas"].to<JsonArray>();
    for (const Nota &x : bd.notas) {
        JsonObject o = an.add<JsonObject>();
        o["id"] = x.id;
        if (x.mod) o["m"] = x.mod;
        if (x.color) o["c"] = x.color;
        if (!x.titulo.vacio()) o["t"] = x.titulo.c();
        if (!x.texto.vacio()) o["x"] = x.texto.c();
    }
    JsonArray ac = doc["claves"].to<JsonArray>();
    for (const Entrada &x : bd.entradas) {
        JsonObject o = ac.add<JsonObject>();
        o["id"] = x.id;
        if (x.mod) o["m"] = x.mod;
        if (x.origen == ORIGEN_GOOGLE) o["g"] = 1;
        if (!x.web.vacio()) o["w"] = x.web.c();
        if (!x.nombre.vacio()) o["n"] = x.nombre.c();
        if (!x.usuario.vacio()) o["u"] = x.usuario.c();
        if (!x.clave.vacio()) o["p"] = x.clave.c();
        if (!x.nota.vacio()) o["o"] = x.nota.c();
        if (!x.pendiente.vacio()) o["pp"] = x.pendiente.c();
        if (!x.historial.empty()) {
            JsonArray h = o["h"].to<JsonArray>();
            for (const ClaveVieja &v : x.historial) {
                JsonObject hv = h.add<JsonObject>();
                hv["p"] = v.clave.c();
                if (v.fecha) hv["f"] = v.fecha;
            }
        }
    }
    JsonArray ad = doc["dias"].to<JsonArray>();
    for (const NotaDia &x : bd.dias) {
        JsonObject o = ad.add<JsonObject>();
        o["id"] = x.id;
        o["f"] = x.fecha;
        if (x.mod) o["m"] = x.mod;
        if (!x.texto.vacio()) o["x"] = x.texto.c();
    }
    JsonArray al = doc["lugares"].to<JsonArray>();
    for (const Lugar &x : bd.lugares) {
        JsonObject o = al.add<JsonObject>();
        o["id"] = x.id;
        if (x.mod) o["m"] = x.mod;
        o["la"] = x.lat_e7;
        o["lo"] = x.lon_e7;
        if (!x.nombre.vacio()) o["n"] = x.nombre.c();
    }
    JsonArray at = doc["totp"].to<JsonArray>();
    for (const CuentaOtp &x : bd.totp) {
        JsonObject o = at.add<JsonObject>();
        o["id"] = x.id;
        if (x.mod) o["m"] = x.mod;
        if (x.digitos != 6) o["d"] = x.digitos;
        if (x.periodo != 30) o["p"] = x.periodo;
        if (x.alg) o["a"] = x.alg;
        if (!x.nombre.vacio()) o["n"] = x.nombre.c();
        if (!x.secreto.vacio()) o["s"] = x.secreto.c();
    }
    JsonArray ak = doc["calc"].to<JsonArray>();
    for (const OperacionCalc &x : bd.calc) {
        JsonObject o = ak.add<JsonObject>();
        o["e"] = x.expr.c();
        o["r"] = x.res.c();
    }
    JsonArray ar = doc["redes"].to<JsonArray>();
    for (const RedWifi &x : bd.redes) {
        JsonObject o = ar.add<JsonObject>();
        o["id"] = x.id;
        if (x.mod) o["m"] = x.mod;
        o["s"] = x.ssid.c();
        if (!x.clave.vacio()) o["k"] = x.clave.c();
    }
    JsonObject aj = doc["aj"].to<JsonObject>();
    aj["wp"] = bd.wifi_preguntar ? 1 : 0;
    if (bd.tiempo_lugar) aj["tl"] = bd.tiempo_lugar;
    if (bd.web_https) aj["wh"] = 1;   // (sin él: http, lo de por defecto)
    if (bd.web_aprobar) aj["wa"] = 1;   // (sin él: con contraseña, lo de por defecto)
    if (bd.util_libre) aj["ul"] = 1;    // (sin él: «Utilidades sin bloqueo» apagada)
    aj["gv"] = bd.grab_vol;
    aj["gs"] = bd.grab_sens;
    JsonObject ge = doc["gen"].to<JsonObject>();
    const OpcionesGen &g = bd.gen;
    char sep[2] = {g.sep, 0};
    ge["f"] = g.frase;
    ge["l"] = g.largo;
    ge["j"] = g.juegos;
    ge["s"] = g.simbolos;
    ge["m"] = (char *)g.mios;   // (char *: se copia)
    ge["sp"] = g.sin_parecidos;
    ge["p"] = g.palabras;
    ge["sep"] = (char *)sep;
    ge["my"] = g.mayus;
    ge["nu"] = g.numero;
    JsonArray aa = doc["arch"].to<JsonArray>();
    for (const ArchivoBd &x : bd.archivos) {
        JsonObject o = aa.add<JsonObject>();
        o["id"] = x.id;
        if (x.mod) o["m"] = x.mod;
        o["t"] = x.tam;
        o["f"] = x.fid;
        o["n"] = x.nombre.c();
    }
    JsonArray ag = doc["grab"].to<JsonArray>();
    for (const GrabacionBd &x : bd.grabaciones) {
        JsonObject o = ag.add<JsonObject>();
        o["id"] = x.id;
        if (x.fecha) o["m"] = x.fecha;
        o["b"] = x.bytes;
        if (x.estado == GRAB_GRABANDO) o["e"] = 1;
        if (x.recuperada) o["r"] = 1;
        if (x.nivel) o["p"] = x.nivel;
        o["f"] = x.fid;
        o["n"] = x.nombre.c();
    }
    if (!bd.web_clave.vacio() && !bd.web_cert.vacio()) {
        JsonObject w = doc["web"].to<JsonObject>();
        w["k"] = bd.web_clave.c();
        w["c"] = bd.web_cert.c();
    }
    if (doc.overflowed()) return nullptr;
    size_t len = measureJson(doc);
    char *buf = (char *)mem_reservar(len + 1);
    if (!buf) return nullptr;
    if (serializeJson(doc, buf, len + 1) != len) {
        mem_liberar(buf);
        return nullptr;
    }
    *n = len;
    return buf;
}

// --- Orden y búsqueda -----------------------------------------------------------------------------
// Pliega 's' en 'out': minúsculas y sin tildes. Con 'orden', la ñ es "n~" (va después de
// todas las palabras con n) y se saltan los signos del principio; sin él, la ñ es "n".
static void plegar(const char *s, char *out, size_t n, bool orden)
{
    if (!n) return;
    size_t u = 0;
    const unsigned char *p = (const unsigned char *)(s ? s : "");
    bool inicio = true;
    while (*p) {
        unsigned char c = p[0];
        char a = 0, b = 0;                 // salida (hasta 2 letras)
        const unsigned char *copia = nullptr;
        size_t usa = 1, ncopia = 0;
        if (c < 0x80) {
            a = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
        } else if (c == 0xC3 && (p[1] & 0xC0) == 0x80) {
            usa = 2;
            unsigned char d = p[1];
            if (d != 0x97 && d != 0x9F) d |= 0x20;   // mayúscula -> minúscula (× y ß aparte)
            switch (d) {
            case 0xA0: case 0xA1: case 0xA2: case 0xA3: case 0xA4: case 0xA5: case 0xA6: a = 'a'; break;
            case 0xA7: a = 'c'; break;
            case 0xA8: case 0xA9: case 0xAA: case 0xAB: a = 'e'; break;
            case 0xAC: case 0xAD: case 0xAE: case 0xAF: a = 'i'; break;
            case 0xB0: a = 'd'; break;
            case 0xB1: a = 'n'; b = orden ? '~' : 0; break;   // ñ
            case 0xB2: case 0xB3: case 0xB4: case 0xB5: case 0xB6: case 0xB8: a = 'o'; break;
            case 0xB9: case 0xBA: case 0xBB: case 0xBC: a = 'u'; break;
            case 0xBD: case 0xBF: a = 'y'; break;
            case 0xBE: a = 't'; break;
            case 0x9F: a = 's'; break;
            default: copia = p; ncopia = 2; break;            // × ÷
            }
        } else if (c == 0xC2 && (p[1] == 0xBF || p[1] == 0xA1)) {
            usa = 2;                                           // ¿ ¡ no cuentan
        } else {
            uint8_t k = utf8_secuencia((const char *)p);
            usa = k ? k : 1;
            copia = p;
            ncopia = usa;
        }
        p += usa;
        if (orden && inicio) {
            bool letra = (a >= 'a' && a <= 'z') || (a >= '0' && a <= '9') || (copia && copia[0] >= 0x80);
            if (!letra) continue;
            inicio = false;
        }
        if (copia) {
            if (u + ncopia >= n) break;
            memcpy(out + u, copia, ncopia);
            u += ncopia;
        } else if (a) {
            if (u + 1 >= n) break;
            out[u++] = a;
            if (b) {
                if (u + 1 >= n) break;
                out[u++] = b;
            }
        }
    }
    out[u] = 0;
}

void bd_clave_orden(const char *s, char *out, size_t n) { plegar(s, out, n, true); }

void bd_plegar(const char *s, char *out, size_t n) { plegar(s, out, n, false); }

bool bd_contiene(const char *texto, const char *buscado)
{
    // Un búfer que crece y se borra tras cada uso (aquí pasan notas descifradas).
    static char *tmp = nullptr;
    static size_t cap = 0;
    if (!buscado || !buscado[0]) return true;
    if (!texto || !texto[0]) return false;
    size_t n = strlen(texto) + 1;   // plegado nunca es más largo que el original
    if (n > cap) {
        char *q = (char *)mem_redimensionar(tmp, n);
        if (!q) return false;
        tmp = q;
        cap = n;
    }
    plegar(texto, tmp, n, false);
    bool r = strstr(tmp, buscado) != nullptr;
    cripto_borrar(tmp, strlen(tmp));
    return r;
}

// Copia como mucho n-1 bytes sin cortar un carácter UTF-8 por la mitad.
static void copiar_utf8(const char *s, size_t lim_bytes, char *out, size_t n)
{
    size_t u = 0;
    while (*s && u < lim_bytes) {
        uint8_t k = utf8_secuencia(s);
        if (!k) k = 1;
        if (u + k >= n) break;
        memcpy(out + u, s, k);
        u += k;
        s += k;
    }
    out[u] = 0;
}

void bd_sitio(const char *web, char *out, size_t n)
{
    char t[BD_MAX_WEB * 4 + 1];
    size_t u = 0;
    for (const char *p = web ? web : ""; *p && u + 1 < sizeof(t); p++)
        t[u++] = (*p >= 'A' && *p <= 'Z') ? (char)(*p + 32) : *p;
    t[u] = 0;
    char *s = t;
    while (*s == ' ') s++;
    char *e = strstr(s, "://");
    if (e) s = e + 3;
    char *barra = strpbrk(s, "/?#");
    char *arroba = strchr(s, '@');
    if (arroba && (!barra || arroba < barra)) s = arroba + 1;   // usuario@ (p. ej. android://…@paquete)
    if (!strncmp(s, "www.", 4)) s += 4;
    char *fin = strpbrk(s, "/?#:");
    if (fin) *fin = 0;
    size_t l = strlen(s);
    while (l && (s[l - 1] == ' ' || s[l - 1] == '.')) s[--l] = 0;
    if (!*s) {
        // Nada que parezca una web (p. ej. "Banco"): el texto entero.
        s = t;
        while (*s == ' ') s++;
        l = strlen(s);
        while (l && s[l - 1] == ' ') s[--l] = 0;
    }
    copiar_utf8(s, (size_t)-1, out, n);
    cripto_borrar(t, sizeof(t));
}

void bd_titulo_nota(const Nota &x, char *out, size_t n)
{
    const char *t = x.titulo.c();
    while (*t == ' ') t++;
    if (*t) {
        copiar_utf8(t, (size_t)-1, out, n);
        return;
    }
    const char *s = x.texto.c();
    while (*s == ' ' || *s == '\n') s++;
    if (*s) {
        const char *fin = strchr(s, '\n');
        size_t lim = fin ? (size_t)(fin - s) : strlen(s);
        copiar_utf8(s, lim, out, n < 121 ? n : 121);   // ~40 caracteres
        return;
    }
    snprintf(out, n, TXT(SIN_TITULO));
}

void bd_lista_notas(const BaseDatos &bd, const char *buscado, VectorSeguro<uint16_t> &out)
{
    struct Clave {
        char clave[48];
        uint32_t id;
        uint16_t i;
    };
    out.clear();
    size_t n = bd.notas.size();
    if (!n) return;
    Clave *k = (Clave *)mem_reservar(n * sizeof(Clave));
    if (!k) return;
    char titulo[BD_MAX_TITULO * 4 + 1];
    size_t m = 0;
    for (size_t i = 0; i < n; i++) {
        const Nota &x = bd.notas[i];
        if (buscado && buscado[0] && !bd_contiene(x.titulo.c(), buscado) && !bd_contiene(x.texto.c(), buscado))
            continue;
        bd_titulo_nota(x, titulo, sizeof(titulo));
        bd_clave_orden(titulo, k[m].clave, sizeof(k[m].clave));
        k[m].id = x.id;
        k[m].i = (uint16_t)i;
        m++;
    }
    std::sort(k, k + m, [](const Clave &a, const Clave &b) {
        int c = strcmp(a.clave, b.clave);
        return c ? c < 0 : a.id < b.id;
    });
    out.reserve(m);
    for (size_t j = 0; j < m; j++) out.push_back(k[j].i);
    cripto_borrar(titulo, sizeof(titulo));
    mem_liberar(k);
}

void bd_lista_sitios(const BaseDatos &bd, const char *buscado, VectorSeguro<uint16_t> &orden,
                     VectorSeguro<Sitio> &sitios, int origen)
{
    struct Clave {
        char sitio[BD_SITIO_MAX];
        char usuario[40];
        uint32_t id;
        uint16_t i;
    };
    orden.clear();
    bd_borrar_sitios(sitios);
    size_t n = bd_contar_entradas(bd, origen);   // solo las del grupo
    if (!n) return;
    Clave *k = (Clave *)mem_reservar(n * sizeof(Clave));
    if (!k) return;
    for (size_t i = 0, m = 0; i < bd.entradas.size() && m < n; i++) {
        if (origen != BD_TODAS && bd.entradas[i].origen != origen) continue;
        bd_sitio(bd.entradas[i].web.c(), k[m].sitio, sizeof(k[m].sitio));
        bd_clave_orden(bd.entradas[i].usuario.c(), k[m].usuario, sizeof(k[m].usuario));
        k[m].id = bd.entradas[i].id;
        k[m].i = (uint16_t)i;
        m++;
    }
    std::sort(k, k + n, [](const Clave &a, const Clave &b) {
        int c = strcmp(a.sitio, b.sitio);
        if (c) return c < 0;
        c = strcmp(a.usuario, b.usuario);
        return c ? c < 0 : a.id < b.id;
    });
    orden.reserve(n);
    for (size_t j = 0; j < n; j++) orden.push_back(k[j].i);

    // Se reserva justo lo que hace falta: si la lista creciera, la copia vieja (con
    // nombres de webs) quedaría en la RAM sin borrar.
    size_t grupos = 1;
    for (size_t j = 1; j < n; j++)
        if (strcmp(k[j].sitio, k[j - 1].sitio) != 0) grupos++;
    sitios.reserve(grupos);
    for (size_t j = 0; j < n;) {
        size_t f = j + 1;
        while (f < n && strcmp(k[f].sitio, k[j].sitio) == 0) f++;
        Sitio s;
        memset(&s, 0, sizeof(s));
        s.primero = (uint16_t)j;
        s.n = (uint16_t)(f - j);
        snprintf(s.sitio, sizeof(s.sitio), "%s", k[j].sitio);
        const char *nombre = nullptr;
        for (size_t q = j; q < f && !nombre; q++)
            if (!bd.entradas[k[q].i].nombre.vacio()) nombre = bd.entradas[k[q].i].nombre.c();
        copiar_utf8(nombre ? nombre : s.sitio, (size_t)-1, s.nombre, sizeof(s.nombre));
        bd_clave_orden(s.nombre, s.clave, sizeof(s.clave));
        bool ok = !buscado || !buscado[0] || bd_contiene(s.nombre, buscado) || bd_contiene(s.sitio, buscado);
        for (size_t q = j; q < f && !ok; q++) {
            const Entrada &x = bd.entradas[k[q].i];
            ok = bd_contiene(x.web.c(), buscado) || bd_contiene(x.usuario.c(), buscado) ||
                 bd_contiene(x.nombre.c(), buscado) || bd_contiene(x.nota.c(), buscado);
        }
        if (ok) sitios.push_back(s);
        cripto_borrar(&s, sizeof(s));
        j = f;
    }
    std::sort(sitios.begin(), sitios.end(), [](const Sitio &a, const Sitio &b) {
        int c = strcmp(a.clave, b.clave);
        return c ? c < 0 : strcmp(a.sitio, b.sitio) < 0;
    });
    mem_liberar(k);
}

size_t bd_contar_entradas(const BaseDatos &bd, int origen)
{
    if (origen == BD_TODAS) return bd.entradas.size();
    size_t k = 0;
    for (const Entrada &x : bd.entradas) k += x.origen == origen;
    return k;
}

bool bd_sitio_tiene(const BaseDatos &bd, const char *sitio, int origen)
{
    char s[BD_SITIO_MAX];
    for (const Entrada &x : bd.entradas) {
        if (origen != BD_TODAS && x.origen != origen) continue;
        bd_sitio(x.web.c(), s, sizeof(s));
        if (!strcmp(s, sitio)) return true;
    }
    return false;
}

size_t bd_quitar_grupo(BaseDatos &bd, uint8_t origen, VectorSeguro<EntradaQuitada> &quitadas)
{
    quitadas.clear();
    size_t k = bd_contar_entradas(bd, origen);
    if (!k) return 0;
    VectorSeguro<Entrada> quedan;
    quedan.reserve(bd.entradas.size() - k);
    quitadas.reserve(k);
    for (size_t i = 0; i < bd.entradas.size(); i++) {
        Entrada &x = bd.entradas[i];
        if (x.origen == origen) {
            quitadas.emplace_back();
            quitadas.back().idx = (uint32_t)i;
            quitadas.back().e = std::move(x);
        } else {
            quedan.push_back(std::move(x));
        }
    }
    bd.entradas.swap(quedan);   // (las de 'quedan' ya están vacías: sus textos se movieron)
    return k;
}

void bd_devolver_grupo(BaseDatos &bd, VectorSeguro<EntradaQuitada> &quitadas)
{
    if (quitadas.empty()) return;
    const size_t total = bd.entradas.size() + quitadas.size();
    VectorSeguro<Entrada> todas;
    todas.reserve(total);
    size_t a = 0, q = 0;
    for (size_t i = 0; i < total; i++) {
        if (q < quitadas.size() && (quitadas[q].idx == i || a >= bd.entradas.size()))
            todas.push_back(std::move(quitadas[q++].e));
        else
            todas.push_back(std::move(bd.entradas[a++]));
    }
    bd.entradas.swap(todas);
    quitadas.clear();
}

bool bd_duplicada(const BaseDatos &bd, const char *web, const char *usuario, uint32_t salvo_id)
{
    char s1[BD_SITIO_MAX], s2[BD_SITIO_MAX], u1[BD_MAX_USUARIO * 4 + 1], u2[BD_MAX_USUARIO * 4 + 1];
    bd_sitio(web, s1, sizeof(s1));
    bd_plegar(usuario, u1, sizeof(u1));
    bool dup = false;
    for (const Entrada &x : bd.entradas) {
        if (x.id == salvo_id) continue;
        bd_sitio(x.web.c(), s2, sizeof(s2));
        if (strcmp(s1, s2) != 0) continue;
        bd_plegar(x.usuario.c(), u2, sizeof(u2));
        if (strcmp(u1, u2) == 0) {
            dup = true;
            break;
        }
    }
    cripto_borrar(u1, sizeof(u1));
    cripto_borrar(u2, sizeof(u2));
    return dup;
}

void bd_borrar_sitios(VectorSeguro<Sitio> &sitios)
{
    if (!sitios.empty()) cripto_borrar(sitios.data(), sitios.size() * sizeof(Sitio));
    sitios.clear();
}
