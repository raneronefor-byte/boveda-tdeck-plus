// prueba_teclado_usb.cpp — Se ejecuta en la Raspberry Pi, NO en el T-Deck.
// Prueba src/teclado_usb.cpp (escribir por USB como un teclado) con un ORDENADOR DE MENTIRA:
//  - las tablas de las dos distribuciones: qué se puede escribir, qué es dudoso, y que nunca sale Intro ni Tab;
//  - el plan (el Tab solo entre los dos textos), la «~» en español, la cuenta atrás, el Bloq Mayús, cancelar,
//    quitar el cable, la velocidad, y que lo ya escrito se borra de la RAM;
//  - el ritmo natural (V4): cada pausa entre teclas, de la normal al doble, que cambian y que no va mucho más lento;
//  - el generador «Fácil de recordar» y las listas de palabras: la española (2048, todas en el diccionario de la Pi)
//    y la inglesa (la de BIP-0039 tal cual, comprobada con el SHA-256 del archivo y con el diccionario inglés).
// Además deja en un archivo (el primer argumento) los informes USB de muchos textos: pruebas/oraculo_teclado_usb.py
// los «teclea» en la distribución de verdad de la Pi (xkbcommon) y en modelos de Windows y de Android, y comprueba
// qué sale en cada uno. Solo textos FALSOS. Uso: ./pruebas/prueba_teclado_usb.sh
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <random>
#include <set>
#include <string>
#include <sys/random.h>
#include <vector>
#include "../src/archivo_prueba.h"
#include "../src/crypto.h"
#include "../src/idioma.h"
#include "../src/teclado_usb.h"
#include "../src/memoria.h"
#include "../src/utf8.h"
#include "../src/utilidades.h"

static bool g_trng_falla = false;   // para probar el ritmo natural cuando el TRNG no responde

bool trng_llenar(void *buf, size_t n)
{
    if (g_trng_falla) {
        memset(buf, 0, n);
        return false;
    }
    uint8_t *p = (uint8_t *)buf;
    size_t hecho = 0;
    while (hecho < n) {
        ssize_t k = getrandom(p + hecho, n - hecho, 0);
        if (k <= 0) return false;
        hecho += (size_t)k;
    }
    return true;
}

uint32_t cripto_ms()
{
    timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint32_t)(ts.tv_sec * 1000 + ts.tv_nsec / 1000000);
}

namespace {
int s_total = 0, s_fallos = 0;

void comprobar(bool ok, const char *nombre, const std::string &detalle = "")
{
    s_total++;
    if (!ok) s_fallos++;
    printf("  %s %s%s%s\n", ok ? "OK  " : "MAL ", nombre, detalle.empty() ? "" : " — ", detalle.c_str());
}
void comprobar(bool ok, const std::string &nombre, const std::string &detalle = "")
{
    comprobar(ok, nombre.c_str(), detalle);
}

std::string cod(uint32_t cp)
{
    char b[4];
    uint8_t n = utf8_codificar(cp, b);
    return std::string(b, n);
}

std::vector<uint32_t> puntos(const char *s)
{
    std::vector<uint32_t> v;
    const uint8_t *u = (const uint8_t *)s;
    while (*u) {
        uint8_t k = utf8_secuencia((const char *)u);
        uint32_t cp = 0;
        if (k == 1) cp = u[0];
        else if (k == 2) cp = ((uint32_t)(u[0] & 0x1F) << 6) | (u[1] & 0x3F);
        else if (k == 3) cp = ((uint32_t)(u[0] & 0x0F) << 12) | ((uint32_t)(u[1] & 0x3F) << 6) | (u[2] & 0x3F);
        else if (k == 4)
            cp = ((uint32_t)(u[0] & 0x07) << 18) | ((uint32_t)(u[1] & 0x3F) << 12) | ((uint32_t)(u[2] & 0x3F) << 6) |
                 (u[3] & 0x3F);
        else {
            k = 1;
            cp = 0xFFFD;
        }
        v.push_back(cp);
        u += k;
    }
    return v;
}

std::string hex(const std::string &s)
{
    static const char *H = "0123456789abcdef";
    std::string r;
    for (unsigned char c : s) {
        r += H[c >> 4];
        r += H[c & 15];
    }
    return r.empty() ? "-" : r;
}

// Lo que se puede escribir en español, según la especificación.
const uint32_t ES_DIRECTOS[] = {0xF1, 0xD1, 0xE7, 0xC7, 0xA1, 0xBF, 0xBA, 0xAA, 0xB7, 0xAC, 0x20AC};   // ñÑçÇ¡¿ºª·¬€
const char ES_VOCALES[] = "áéíóúýÁÉÍÓÚÝàèìòùÀÈÌÒÙâêîôûÂÊÎÔÛäëïöüÄËÏÖÜ";
const char ES_DUDOSOS[] = "^`~´¨";

// Clase esperada de cada carácter: 0 = no se escribe, 1 = bien en los tres, 2 = dudoso. Y cuántas teclas.
int clase_es(uint32_t cp, int *teclas)
{
    static std::set<uint32_t> vocales, dudosos;
    if (vocales.empty()) {
        for (uint32_t c : puntos(ES_VOCALES)) vocales.insert(c);
        for (uint32_t c : puntos(ES_DUDOSOS)) dudosos.insert(c);
    }
    *teclas = 0;
    if (dudosos.count(cp)) {
        *teclas = (cp == '~') ? -1 : 2;   // (la «~» depende de lo que va detrás)
        return 2;
    }
    if (cp >= 0x20 && cp <= 0x7E) {
        *teclas = 1;
        return 1;
    }
    for (uint32_t c : ES_DIRECTOS)
        if (c == cp) {
            *teclas = 1;
            return 1;
        }
    if (vocales.count(cp)) {
        *teclas = 2;
        return 1;
    }
    return 0;
}

std::vector<uint32_t> escribibles(DistUsb d)
{
    std::vector<uint32_t> v;
    for (uint32_t cp = 0x20; cp <= 0x7E; cp++) v.push_back(cp);
    if (d == DIST_ES) {
        for (uint32_t c : ES_DIRECTOS) v.push_back(c);
        for (uint32_t c : puntos(ES_VOCALES)) v.push_back(c);
        v.push_back(0xB4);
        v.push_back(0xA8);
    }
    return v;
}

bool es_muerta_es(TeclaUsb t)
{
    return (t.mod == 0 && t.tecla == 0x2F) || (t.mod == HIDM_MAYUS && t.tecla == 0x2F) ||
           (t.mod == 0 && t.tecla == 0x34) || (t.mod == HIDM_MAYUS && t.tecla == 0x34) ||
           (t.mod == HIDM_ALTGR && t.tecla == 0x21);
}

// --- El ordenador de mentira ------------------------------------------------------------------------------------
struct Ordenador {
    bool conectado = true;
    int8_t led = -1;             // la luz del Bloq Mayús que dice: -1 no la dice, 0 apagada, 1 encendida
    bool hace_caso_bloq = true;  // false: su luz no cambia aunque se pulse Bloq Mayús
    uint32_t t = 0;              // su reloj (ms)
    std::vector<TeclaUsb> inf;   // los informes que le han llegado
    std::vector<uint32_t> t_inf; // y cuándo (su reloj)
    int fallar_en = -1;          // en el informe nº N deja de recogerlos (-1: nunca)
    int desconectar_tras = -1;   // tras N informes se quita el cable (-1: nunca)
    int envios_sin_cable = 0;    // intentos de enviar con el cable quitado
    uint8_t ultima = 0;
};

bool o_conectado(void *c) { return ((Ordenador *)c)->conectado; }
bool o_enviar(void *c, uint8_t mod, uint8_t tecla)
{
    Ordenador &o = *(Ordenador *)c;
    if (!o.conectado) {
        o.envios_sin_cable++;
        return false;
    }
    if (o.fallar_en >= 0 && (int)o.inf.size() >= o.fallar_en) return false;
    if (tecla == HIDT_BLOQ && o.ultima != HIDT_BLOQ && o.hace_caso_bloq && o.led >= 0) o.led = (int8_t)(o.led ^ 1);
    o.ultima = tecla;
    o.inf.push_back({mod, tecla});
    o.t_inf.push_back(o.t);
    o.t += 1;   // (cada informe tarda en salir)
    if (o.desconectar_tras >= 0 && (int)o.inf.size() >= o.desconectar_tras) o.conectado = false;
    return true;
}
int8_t o_bloq(void *c) { return ((Ordenador *)c)->led; }
void o_esperar(void *c, uint32_t ms) { ((Ordenador *)c)->t += ms; }
uint32_t o_ms(void *c) { return ((Ordenador *)c)->t; }

SalidaUsb salida(Ordenador &o) { return SalidaUsb{&o, o_conectado, o_enviar, o_bloq, o_esperar, o_ms}; }

// Escribe 'a' (y, con 'tab', Tab + 'b') en el ordenador de mentira hasta que acabe. 'antes' se llama en cada vuelta
// (para cancelar o mirar a mitad). Devuelve el estado final (ESC_PARADO si no llega a empezar).
static bool g_natural = false;   // escribir() empieza con el ritmo natural (solo en las pruebas del ritmo)

template <typename F>
EstadoEsc escribir(Ordenador &o, EscritorUsb &e, const char *a, const char *b, bool tab, DistUsb d, VelUsb v, F antes)
{
    PlanUsb p;
    if (!tu_planear(p, a, b, tab, d)) return ESC_PARADO;
    if (!tu_empezar(e, p, v, g_natural, o.t)) return ESC_PARADO;
    SalidaUsb s = salida(o);
    for (int vueltas = 0; tu_activo(e) && vueltas < 200000; vueltas++) {
        if (!antes(e, s)) break;
        tu_paso(e, s, o.t);
        o.t += 1;   // (una vuelta del bucle)
    }
    return e.estado;
}
EstadoEsc escribir(Ordenador &o, EscritorUsb &e, const char *a, const char *b, bool tab, DistUsb d,
                   VelUsb v = VEL_NORMAL)
{
    return escribir(o, e, a, b, tab, d, v, [](EscritorUsb &, const SalidaUsb &) { return true; });
}

// Las teclas pulsadas (sin modificadores sueltos ni sueltas) de una lista de informes.
std::vector<TeclaUsb> pulsadas(const std::vector<TeclaUsb> &inf)
{
    std::vector<TeclaUsb> r;
    for (const TeclaUsb &t : inf)
        if (t.tecla) r.push_back(t);
    return r;
}

std::string teclas_txt(const std::vector<TeclaUsb> &v)
{
    std::string r;
    char b[16];
    for (const TeclaUsb &t : v) {
        snprintf(b, sizeof(b), "%s%02X:%02X", r.empty() ? "" : " ", t.mod, t.tecla);
        r += b;
    }
    return r;
}

std::vector<TeclaUsb> plan_de(const char *a, const char *b, bool tab, DistUsb d, PlanUsb *info = nullptr)
{
    PlanUsb p;
    std::vector<TeclaUsb> r;
    if (tu_planear(p, a, b, tab, d)) r.assign(p.teclas, p.teclas + p.n);
    if (info) {
        info->n = p.n;
        info->caracteres = p.caracteres;
        info->dudosos = p.dudosos;
        info->imposibles = p.imposibles;
    }
    tu_soltar_plan(p);
    return r;
}

bool iguales(const std::vector<TeclaUsb> &a, const std::vector<TeclaUsb> &b)
{
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); i++)
        if (a[i].mod != b[i].mod || a[i].tecla != b[i].tecla) return false;
    return true;
}

// --- 1. Tablas --------------------------------------------------------------------------------------------------
void tablas()
{
    printf("Tablas de las distribuciones\n");
    // Inglés (EE. UU.): todo el ASCII visible (y el espacio), una tecla cada uno; nada más.
    int mal_us = 0;
    uint32_t ej = 0;
    for (uint32_t cp = 0; cp <= 0x10FFFF; cp++) {
        if (cp >= 0xD800 && cp <= 0xDFFF) continue;
        TeclaUsb t[2];
        uint8_t n = 9;
        ResCar r = tu_teclas(cp, 0, DIST_US, t, &n);
        bool bien = (cp >= 0x20 && cp <= 0x7E) ? (r == CAR_OK && n == 1) : (r == CAR_NO && n == 0);
        if (!bien && !mal_us++) ej = cp;
    }
    char b[160];
    snprintf(b, sizeof(b), "%d mal (el primero, U+%04X)", mal_us, (unsigned)ej);
    comprobar(!mal_us, "Inglés (EE. UU.): todo el ASCII visible y nada más (ni ñ, ni tildes, ni €)", mal_us ? b : "");

    // Español: lo que dice la especificación, con sus dudosos, y nada más.
    int mal_es = 0;
    for (uint32_t cp = 0; cp <= 0x10FFFF; cp++) {
        if (cp >= 0xD800 && cp <= 0xDFFF) continue;
        TeclaUsb t[2];
        uint8_t n = 9;
        ResCar r = tu_teclas(cp, 'x', DIST_ES, t, &n);
        int teclas;
        int c = clase_es(cp, &teclas);
        bool bien;
        if (c == 0) bien = (r == CAR_NO && n == 0);
        else if (c == 1) bien = (r == CAR_OK && n == teclas);
        else bien = (r == CAR_DUDOSO && (teclas < 0 || n == teclas));
        if (bien && teclas == 2 && !es_muerta_es(t[0])) bien = false;   // (las de 2: tecla muerta + algo)
        if (!bien && !mal_es++) ej = cp;
    }
    snprintf(b, sizeof(b), "%d mal (el primero, U+%04X)", mal_es, (unsigned)ej);
    comprobar(!mal_es,
              "Español: ASCII, ñ Ñ ç Ç ¡ ¿ º ª · ¬ €, las vocales con tilde, diéresis, grave o circunflejo, y "
              "dudosos solo ~ ^ ` ´ ¨",
              mal_es ? b : "");

    // Nunca Intro, Tab ni «nada»; solo Mayús y AltGr como modificadores.
    int raras = 0;
    for (int d = 0; d < 2; d++)
        for (uint32_t cp = 0; cp <= 0x10FFFF; cp++) {
            if (cp >= 0xD800 && cp <= 0xDFFF) continue;
            for (uint32_t sig : {0u, (uint32_t)'x', (uint32_t)'a', (uint32_t)'\t'}) {
                TeclaUsb t[2];
                uint8_t n = 0;
                tu_teclas(cp, sig, (DistUsb)d, t, &n);
                for (uint8_t i = 0; i < n; i++) {
                    uint8_t k = t[i].tecla, m = t[i].mod;
                    if (!k || k == HIDT_INTRO || k == HIDT_INTRO_N || k == HIDT_TAB || k == HIDT_BLOQ) raras++;
                    if (m != 0 && m != HIDM_MAYUS && m != HIDM_ALTGR) raras++;
                }
            }
        }
    comprobar(!raras, "Ningún carácter pulsa Intro, Tab ni Bloq Mayús; solo Mayús y AltGr como modificadores",
              raras ? std::to_string(raras) + " teclas raras" : "");

    // Dos caracteres distintos nunca dan las mismas teclas (pillaría una errata en las tablas).
    for (int d = 0; d < 2; d++) {
        std::set<std::string> vistas;
        int repes = 0;
        std::string cual;
        for (uint32_t cp : escribibles((DistUsb)d)) {
            TeclaUsb t[2];
            uint8_t n = 0;
            tu_teclas(cp, 'x', (DistUsb)d, t, &n);
            std::string k = teclas_txt(std::vector<TeclaUsb>(t, t + n));
            if (!vistas.insert(k).second) {
                repes++;
                cual = cod(cp);
            }
        }
        comprobar(!repes, d ? "Inglés: cada carácter con sus propias teclas" : "Español: cada carácter con sus propias teclas",
                  repes ? "repetido: " + cual : "");
    }
}

// --- 2. El plan -------------------------------------------------------------------------------------------------
void plan()
{
    printf("El plan (las teclas de lo que se va a escribir)\n");
    PlanUsb i;
    std::vector<TeclaUsb> v = plan_de("usuario", "clave", true, DIST_ES, &i);
    int tabs = 0, pos = -1;
    for (size_t k = 0; k < v.size(); k++)
        if (v[k].tecla == HIDT_TAB) {
            tabs++;
            if (pos < 0) pos = (int)k;
        }
    comprobar(v.size() == 13 && tabs == 1 && pos == 7 && i.caracteres == 12,
              "Usuario + Tab + contraseña: un solo Tab, justo entre los dos", teclas_txt(v));
    v = plan_de("usuario", "clave", false, DIST_ES);
    tabs = 0;
    for (const TeclaUsb &t : v) tabs += t.tecla == HIDT_TAB;
    comprobar(v.size() == 7 && !tabs, "Solo el usuario: sin Tab (y sin lo que va detrás)");
    PlanUsb p;
    comprobar(!tu_planear(p, "", nullptr, false, DIST_ES) && !p.teclas, "Nada que escribir: no hay plan");
    std::string largo(TU_MAX_CAR + 1, 'a');
    bool no_largo = !tu_planear(p, largo.c_str(), nullptr, false, DIST_ES) && !p.teclas;
    largo.pop_back();
    bool si_justo = tu_planear(p, largo.c_str(), nullptr, false, DIST_ES) && p.n == TU_MAX_CAR;
    tu_soltar_plan(p);
    comprobar(no_largo && si_justo, "Hasta 300 caracteres; uno más, no");
    plan_de("Contraseña", nullptr, false, DIST_US, &i);
    comprobar(i.imposibles == 1, "La ñ en inglés: el plan dice que no se puede");
    tu_planear(p, "Contraseña", nullptr, false, DIST_US);
    EscritorUsb e;
    bool no_empieza = !tu_empezar(e, p, VEL_NORMAL, false, 0) && !p.teclas && e.estado == ESC_PARADO;
    comprobar(no_empieza, "Con algo imposible no empieza a escribir nada (y suelta el plan)");
    plan_de("a~b^c`d´e¨f", nullptr, false, DIST_ES, &i);
    comprobar(i.dudosos == 5 && !i.imposibles, "Los cinco dudosos se cuentan (para avisar antes)",
              std::to_string(i.dudosos));
    plan_de("Caballo.Puerta.Nube.Lento.Mar.27", nullptr, false, DIST_ES, &i);
    PlanUsb i2;
    plan_de("Caballo.Puerta.Nube.Lento.Mar.27", nullptr, false, DIST_US, &i2);
    comprobar(!i.dudosos && !i.imposibles && !i2.dudosos && !i2.imposibles,
              "Una «Fácil de recordar» sale igual en español y en inglés (sin avisos)");
    for (Idioma idi : {IDIOMA_ES, IDIOMA_EN}) {
        idioma_poner(idi);
        plan_de(tu_texto_prueba(DIST_ES), nullptr, false, DIST_ES, &i);
        plan_de(tu_texto_prueba(DIST_US), nullptr, false, DIST_US, &i2);
        comprobar(!i.dudosos && !i.imposibles && !i2.dudosos && !i2.imposibles,
                  idi == IDIOMA_ES ? "Los textos de «Escribir un texto de prueba» se escriben enteros y sin dudosos (español)"
                                   : "Los textos de «Escribir un texto de prueba» se escriben enteros y sin dudosos (inglés)");
    }
    idioma_poner(IDIOMA_ES);
    comprobar(strcmp(tu_texto_prueba(DIST_ES), tu_texto_prueba(DIST_US)) != 0 &&
                  strncmp(tu_texto_prueba(DIST_ES), "Prueba de la B\xC3\xB3veda: ", 22) == 0,
              "El texto de prueba de cada distribución es el suyo");
}

// --- 3. La «~» en español ----------------------------------------------------------------------------------------
void tilde()
{
    printf("La «~» en español (tecla muerta en Windows y Android, normal en Linux)\n");
    const TeclaUsb T = {HIDM_ALTGR, 0x21}, SP = {0, HIDT_ESPACIO}, X = {0, 0x1B}, A = {0, 0x04}, E = {0, 0x08},
                   AG = {0, 0x34}, NM = {HIDM_MAYUS, 0x11}, TAB = {0, HIDT_TAB}, B = {0, 0x05}, C = {0, 0x06};
    struct Caso {
        const char *a, *b;
        bool tab;
        std::vector<TeclaUsb> esperado;
        const char *por_que;
    } casos[] = {
        {"~", nullptr, false, {T, SP}, "sola, al final: con espacio"},
        {"~x", nullptr, false, {T, X}, "antes de una letra que no se combina: sin espacio"},
        {"~e", nullptr, false, {T, E}, "antes de la e (Windows no hace «ẽ»): sin espacio"},
        {"~a", nullptr, false, {T, SP, A}, "antes de la a (Windows haría «ã»): con espacio"},
        {"~N", nullptr, false, {T, SP, NM}, "antes de la N (Windows haría «Ñ»): con espacio"},
        {"~ ", nullptr, false, {T, SP, SP}, "antes de un espacio: con espacio"},
        {"~~", nullptr, false, {T, SP, T, SP}, "dos seguidas: cada una con su espacio"},
        {"~á", nullptr, false, {T, SP, AG, A}, "antes de otra tecla muerta: con espacio"},
        {"ab~", "c", true, {A, B, T, SP, TAB, C}, "antes del Tab: con espacio"},
    };
    for (const Caso &c : casos) {
        std::vector<TeclaUsb> v = plan_de(c.a, c.b, c.tab, DIST_ES);
        std::string n = std::string("«") + c.a + (c.tab ? "» Tab «" + std::string(c.b) : "") + "»: " + c.por_que;
        comprobar(iguales(v, c.esperado), n.c_str(), iguales(v, c.esperado) ? "" : teclas_txt(v));
    }
}

// --- 4. El escritor con el ordenador de mentira ------------------------------------------------------------------
void escritor()
{
    printf("El escritor (con un ordenador de mentira)\n");
    {   // Cuenta atrás: 3, 2, 1 y nada antes de los 3 s.
        Ordenador o;
        EscritorUsb e;
        PlanUsb p;
        tu_planear(p, "abc", nullptr, false, DIST_ES);
        tu_empezar(e, p, VEL_NORMAL, false, 1000);
        SalidaUsb s = salida(o);
        bool bien = tu_segundos(e, 1000) == 3 && tu_segundos(e, 1999) == 3 && tu_segundos(e, 2000) == 2 &&
                    tu_segundos(e, 3000) == 1 && tu_segundos(e, 3999) == 1;
        for (uint32_t t = 1000; t < 4000; t += 7) tu_paso(e, s, t);
        bien = bien && o.inf.empty() && e.estado == ESC_CUENTA;
        tu_paso(e, s, 4000);
        tu_paso(e, s, 4001);
        bien = bien && !o.inf.empty();
        tu_cancelar(e, s);
        comprobar(bien, "Cuenta atrás de 3 s (3, 2, 1) y no escribe nada antes");
    }
    {   // Cada tecla: [Mayús] → [Mayús+tecla] → [Mayús] → [nada]; al final, nada pulsado.
        Ordenador o;
        EscritorUsb e;
        EstadoEsc r = escribir(o, e, "aB", nullptr, false, DIST_ES);
        std::vector<TeclaUsb> esp = {{0, 0x04}, {0, 0}, {HIDM_MAYUS, 0}, {HIDM_MAYUS, 0x05}, {HIDM_MAYUS, 0}, {0, 0}};
        comprobar(r == ESC_HECHO && iguales(o.inf, esp) && !e.plan.teclas,
                  "Cada tecla se pulsa y se suelta entera (con su Mayús) y al final no queda nada pulsado",
                  teclas_txt(o.inf));
    }
    {   // Usuario + Tab + contraseña: un Tab, en su sitio; nunca Intro.
        Ordenador o;
        EscritorUsb e;
        const char *u = "usuario@correo-falso.es", *c = "Cl@ve-Falsa_1~ñ";
        EstadoEsc r = escribir(o, e, u, c, true, DIST_ES);
        std::vector<TeclaUsb> k = pulsadas(o.inf), pu = plan_de(u, nullptr, false, DIST_ES),
                              pt = plan_de(u, c, true, DIST_ES);
        int tabs = 0, intros = 0, pos = -1;
        for (size_t i = 0; i < k.size(); i++) {
            if (k[i].tecla == HIDT_TAB && tabs++ == 0) pos = (int)i;
            if (k[i].tecla == HIDT_INTRO || k[i].tecla == HIDT_INTRO_N) intros++;
        }
        comprobar(r == ESC_HECHO && tabs == 1 && pos == (int)pu.size() && !intros && iguales(k, pt),
                  "Usuario + Tab + contraseña: pulsa justo su plan, un Tab entre los dos y ningún Intro");
    }
    {   // El Bloq Mayús del ordenador: se quita antes y se vuelve a poner después.
        Ordenador o;
        o.led = 1;
        EscritorUsb e;
        EstadoEsc r = escribir(o, e, "Falsa1", nullptr, false, DIST_ES);
        std::vector<TeclaUsb> k = pulsadas(o.inf), pt = plan_de("Falsa1", nullptr, false, DIST_ES);
        bool bien = r == ESC_HECHO && k.size() == pt.size() + 2 && k.front().tecla == HIDT_BLOQ &&
                    k.back().tecla == HIDT_BLOQ && o.led == 1 &&
                    iguales(std::vector<TeclaUsb>(k.begin() + 1, k.end() - 1), pt);
        comprobar(bien, "Con el Bloq Mayús puesto: lo quita, escribe y lo vuelve a poner", teclas_txt(k));
    }
    {   // Si su luz no se apaga: no escribe nada (y lo deja como estaba).
        Ordenador o;
        o.led = 1;
        o.hace_caso_bloq = false;
        EscritorUsb e;
        EstadoEsc r = escribir(o, e, "Falsa1", nullptr, false, DIST_ES);
        std::vector<TeclaUsb> k = pulsadas(o.inf);
        bool solo_bloq = true;
        for (const TeclaUsb &t : k) solo_bloq = solo_bloq && t.tecla == HIDT_BLOQ;
        comprobar(r == ESC_FALLO_BLOQ && solo_bloq && k.size() == 2 && !e.plan.teclas && o.inf.back().tecla == 0,
                  "Si el Bloq Mayús no se quita: no escribe ni una letra", teclas_txt(k));
    }
    {   // Sin saber su luz: escribe sin tocar el Bloq Mayús.
        Ordenador o;
        EscritorUsb e;
        escribir(o, e, "Falsa1", nullptr, false, DIST_ES);
        bool sin_bloq = true;
        for (const TeclaUsb &t : o.inf) sin_bloq = sin_bloq && t.tecla != HIDT_BLOQ;
        comprobar(sin_bloq, "Si el ordenador no dice su Bloq Mayús, no lo toca");
    }
    {   // Cancelar a mitad (una tecla, la bola, un toque o el bloqueo).
        Ordenador o;
        EscritorUsb e;
        size_t al_cancelar = 0;
        EstadoEsc r = escribir(o, e, "abcdefghijklmnopqrst", nullptr, false, DIST_ES, VEL_NORMAL,
                               [&](EscritorUsb &w, const SalidaUsb &s) {
                                   if (w.escritas == 5) {
                                       tu_cancelar(w, s);
                                       al_cancelar = o.inf.size();
                                       return false;
                                   }
                                   return true;
                               });
        SalidaUsb s = salida(o);
        for (int k = 0; k < 100; k++) tu_paso(e, s, o.t += 50);
        comprobar(r == ESC_CANCELADO && e.escritas == 5 && !e.plan.teclas && o.inf.size() == al_cancelar &&
                      o.inf.back().tecla == 0 && o.inf.back().mod == 0,
                  "Cancelar a mitad: para al momento, suelta todo, borra el plan y no escribe nada más");
    }
    {   // Cancelar con el Bloq Mayús quitado: lo vuelve a poner.
        Ordenador o;
        o.led = 1;
        EscritorUsb e;
        EstadoEsc r = escribir(o, e, "abcdefghij", nullptr, false, DIST_ES, VEL_NORMAL,
                               [&](EscritorUsb &w, const SalidaUsb &s) {
                                   if (w.escritas == 3) {
                                       tu_cancelar(w, s);
                                       return false;
                                   }
                                   return true;
                               });
        comprobar(r == ESC_CANCELADO && o.led == 1, "Cancelar con el Bloq Mayús quitado: lo vuelve a poner");
    }
    {   // Quitar el cable a mitad.
        Ordenador o;
        o.desconectar_tras = 9;
        EscritorUsb e;
        EstadoEsc r = escribir(o, e, "AbcdefghijklmnopQ", nullptr, false, DIST_ES);
        SalidaUsb s = salida(o);
        int antes = o.envios_sin_cable;
        for (int k = 0; k < 100; k++) tu_paso(e, s, o.t += 50);
        comprobar(r == ESC_DESCONECTADO && !e.plan.teclas && antes <= 4 && o.envios_sin_cable == antes,
                  "Quitar el cable a mitad: para, dice «desconectado» y borra el plan",
                  std::to_string(antes) + " intentos sin cable");
    }
    {   // El ordenador deja de recoger teclas.
        Ordenador o;
        o.fallar_en = 6;
        EscritorUsb e;
        EstadoEsc r = escribir(o, e, "abcdefghij", nullptr, false, DIST_ES);
        comprobar(r == ESC_FALLO_ENVIO && !e.plan.teclas, "Si el ordenador deja de recoger teclas: para y borra el plan");
    }
    {   // Lo ya escrito se borra de la RAM mientras escribe.
        Ordenador o;
        EscritorUsb e;
        bool bien = true, mirado = false;
        escribir(o, e, "Clave-Falsa-123", nullptr, false, DIST_ES, VEL_NORMAL, [&](EscritorUsb &w, const SalidaUsb &) {
            if (w.estado == ESC_ESCRIBIENDO && w.i == 6 && !mirado) {
                mirado = true;
                for (uint16_t k = 0; k < w.plan.n; k++) {
                    bool cero = !w.plan.teclas[k].tecla && !w.plan.teclas[k].mod;
                    if ((k < w.i) != cero) bien = false;
                }
            }
            return true;
        });
        comprobar(mirado && bien && !e.plan.teclas, "Cada tecla escrita se borra del plan al momento (y el plan, al acabar)");
    }
    {   // Mientras escribe, no empieza otra.
        Ordenador o;
        EscritorUsb e;
        PlanUsb p1, p2;
        tu_planear(p1, "uno", nullptr, false, DIST_ES);
        tu_planear(p2, "dos", nullptr, false, DIST_ES);
        tu_empezar(e, p1, VEL_NORMAL, false, 0);
        bool no = !tu_empezar(e, p2, VEL_NORMAL, false, 0) && !p2.teclas && tu_activo(e);
        SalidaUsb s = salida(o);
        tu_cancelar(e, s);
        comprobar(no, "Mientras escribe (o cuenta) no empieza otra cosa");
    }
    {   // Velocidad: normal y lenta.
        const char *txt = "abcdefghijklmnopqrstABCDEFGHIJ";
        double vel[2];
        for (int v = 0; v < 2; v++) {
            Ordenador o;
            EscritorUsb e;
            uint32_t t0 = 0;
            escribir(o, e, txt, nullptr, false, DIST_ES, (VelUsb)v, [&](EscritorUsb &w, const SalidaUsb &) {
                if (w.estado == ESC_ESCRIBIENDO && !t0) t0 = o.t;
                return true;
            });
            vel[v] = 30.0 * 1000.0 / (double)(o.t - t0);
        }
        char d[120];
        snprintf(d, sizeof(d), "normal: %.0f letras/s; lenta: %.0f letras/s", vel[0], vel[1]);
        comprobar(vel[0] >= 12 && vel[0] <= 40 && vel[1] >= 4 && vel[1] <= 15 && vel[0] >= 2.5 * vel[1],
                  "Velocidad: la lenta va al menos 2,5 veces más despacio", d);
    }
}

// --- 4b. Ritmo natural ----------------------------------------------------------------------------------------------
struct Ritmo {
    std::vector<uint32_t> pausas;   // de pulsar una tecla a pulsar la siguiente (ms del ordenador de mentira)
    std::vector<TeclaUsb> teclas;   // lo pulsado
    uint32_t total = 0;             // de la primera tecla a la última
    bool hecho = false;
};

// Escribe 'letras' letras sin modificadores (a-z) con o sin ritmo natural, en tandas de 250 (cada escritura
// admite TU_MAX_CAR caracteres como mucho), y junta las pausas de todas.
static Ritmo ritmo_de(VelUsb v, bool natural, int letras)
{
    Ritmo r;
    r.hecho = true;
    for (int hechas = 0; hechas < letras && r.hecho; hechas += 250) {
        std::string txt;
        for (int i = hechas; i < letras && i < hechas + 250; i++) txt += (char)('a' + i % 26);
        Ordenador o;
        EscritorUsb e;
        g_natural = natural;
        r.hecho = escribir(o, e, txt.c_str(), nullptr, false, DIST_US, v) == ESC_HECHO;
        g_natural = false;
        std::vector<uint32_t> t;
        for (size_t i = 0; i < o.inf.size(); i++)
            if (o.inf[i].tecla) {
                t.push_back(o.t_inf[i]);
                r.teclas.push_back(o.inf[i]);
            }
        for (size_t i = 1; i < t.size(); i++) r.pausas.push_back(t[i] - t[i - 1]);
        if (t.size() > 1) r.total += t.back() - t.front();
    }
    return r;
}

void ritmo()
{
    printf("Ritmo natural (la pausa entre teclas cambia al azar)\n");
    for (VelUsb v : {VEL_NORMAL, VEL_LENTA}) {
        std::string nv = v == VEL_LENTA ? " (lenta)" : " (normal)";
        uint32_t b = tu_pausa_entre(v);
        Ritmo sin = ritmo_de(v, false, 1000), con = ritmo_de(v, true, 1000);
        bool iguales_sin = sin.hecho && sin.pausas.size() == 996;   // (4 tandas de 250: 4 x 249)
        for (uint32_t p : sin.pausas) iguales_sin = iguales_sin && p == sin.pausas[0];
        comprobar(iguales_sin, "Sin ritmo natural" + nv + ": todas las pausas iguales",
                  sin.pausas.empty() ? "no escribió" : std::to_string(sin.pausas[0]) + " ms de tecla a tecla");
        if (!iguales_sin || !con.hecho || con.pausas.size() != sin.pausas.size()) {
            comprobar(false, "Con ritmo natural" + nv + ": escribe", "no terminó");
            continue;
        }
        // De tecla a tecla, sin ritmo: lo que tarda en pulsarse y soltarse + b. Con ritmo: + de b a 2b.
        uint32_t g0 = sin.pausas[0];
        uint32_t mn = UINT32_MAX, mx = 0;
        double suma = 0;
        std::set<uint32_t> distintas;
        for (uint32_t g : con.pausas) {
            uint32_t p = g + b - g0;   // la pausa entre teclas
            mn = std::min(mn, p);
            mx = std::max(mx, p);
            suma += p;
            distintas.insert(p);
        }
        double media = suma / con.pausas.size();
        char d[160];
        snprintf(d, sizeof(d), "de %u a %u ms (sin ritmo, %u); media %.1f ms; %zu distintas", mn, mx, b, media,
                 distintas.size());
        comprobar(mn >= b && mx <= 2 * b, "Con ritmo natural" + nv + ": cada pausa, de la normal al doble", d);
        comprobar(media >= 1.4 * b && media <= 1.6 * b, "Con ritmo natural" + nv + ": de media, la mitad más", d);
        if (v == VEL_NORMAL)
            comprobar(distintas.size() == b + 1, "Con ritmo natural (normal): salen todas las pausas posibles", d);
        comprobar(con.teclas.size() == sin.teclas.size() &&
                      std::equal(con.teclas.begin(), con.teclas.end(), sin.teclas.begin(),
                                 [](const TeclaUsb &x, const TeclaUsb &y) { return x.mod == y.mod && x.tecla == y.tecla; }),
                  "Con ritmo natural" + nv + ": escribe exactamente lo mismo");
        double r = (double)con.total / sin.total;
        snprintf(d, sizeof(d), "%.2f veces lo que tarda sin ritmo", r);
        comprobar(r <= 1.5, "Con ritmo natural" + nv + ": no va mucho más lento", d);
    }
    // Cada escritura, con pausas nuevas (el generador se siembra con el TRNG al empezar).
    Ritmo a = ritmo_de(VEL_NORMAL, true, 60), a2 = ritmo_de(VEL_NORMAL, true, 60);
    comprobar(a.hecho && a2.hecho && a.pausas != a2.pausas, "Dos escrituras seguidas no repiten las mismas pausas");
    // Si el TRNG no responde, el generador se siembra con el reloj: las pausas siguen cambiando.
    g_trng_falla = true;
    Ritmo f = ritmo_de(VEL_NORMAL, true, 200);
    g_trng_falla = false;
    std::set<uint32_t> df(f.pausas.begin(), f.pausas.end());
    uint32_t g0 = tu_pausa_tecla(VEL_NORMAL) + 2 + tu_pausa_entre(VEL_NORMAL);
    bool dentro = !f.pausas.empty();
    for (uint32_t g : f.pausas) dentro = dentro && g >= g0 && g <= g0 + tu_pausa_entre(VEL_NORMAL);
    comprobar(f.hecho && df.size() >= 8 && dentro, "Sin TRNG, el ritmo natural sigue cambiando (sembrado con el reloj)",
              std::to_string(df.size()) + " pausas distintas");
}

// --- 5. «Fácil de recordar» y las listas de palabras ------------------------------------------------------------
// Genera 3000 en el idioma de ahora y comprueba la forma, que todas las palabras son de la lista de ese idioma y
// que se escriben igual con los dos teclados.
static void facil_generadas(const char *const *lista, uint16_t np, const char *ejemplo)
{
    int mal_forma = 0, mal_teclas = 0, de_otra = 0;
    bool cero_delante = false;
    std::set<std::string> vistas, de_lista(lista, lista + np);
    for (int k = 0; k < 3000; k++) {
        char c[80];
        if (!gen_facil(c, sizeof(c))) {
            mal_forma++;
            continue;
        }
        vistas.insert(c);
        size_t n = strlen(c);
        if (n >= 3 && c[n - 2] == '0') cero_delante = true;
        int puntos_ = 0;
        for (const char *q = c; *q; q++) puntos_ += *q == '.';
        if (!gen_facil_valida(c) || puntos_ != 5 || n < 5 * 4 + 2 || n > 5 * 10 + 2) mal_forma++;
        // Cada palabra (en minúsculas) tiene que estar en la lista del idioma de ahora.
        std::string s = c;
        size_t p = 0;
        for (int i = 0; i < 5; i++) {
            size_t q = s.find('.', p);
            if (q == std::string::npos) break;
            std::string w = s.substr(p, q - p);
            for (char &x : w) x = (char)tolower((unsigned char)x);
            if (!de_lista.count(w)) de_otra++;
            p = q + 1;
        }
        PlanUsb i1, i2;
        plan_de(c, nullptr, false, DIST_ES, &i1);
        plan_de(c, nullptr, false, DIST_US, &i2);
        if (i1.dudosos || i1.imposibles || i2.dudosos || i2.imposibles) mal_teclas++;
    }
    comprobar(!mal_forma && vistas.size() == 3000, std::string("3000 generadas: todas como ") + ejemplo + " y distintas");
    comprobar(!de_otra, "Todas las palabras son de la lista de este idioma",
              de_otra ? std::to_string(de_otra) + " palabras de fuera" : "");
    comprobar(!mal_teclas, "Todas se escriben igual con teclado español o inglés, sin avisos");
    comprobar(cero_delante, "El número va de 00 a 99 (siempre 2 cifras)");
}

void facil()
{
    printf("«Fácil de recordar» y las listas de palabras\n");
    std::set<std::string> lista;
    int malas = 0;
    std::string mala;
    for (uint16_t i = 0; i < N_PALABRAS_ES; i++) {
        std::string w = PALABRAS_ES[i];
        bool bien = w.size() >= 3 && w.size() <= 9;
        for (char c : w) bien = bien && c >= 'a' && c <= 'z';
        if (!bien && !malas++) mala = w;
        lista.insert(w);
    }
    comprobar(N_PALABRAS_ES == 2048 && lista.size() == 2048 && !malas,
              "2048 palabras distintas, de 3 a 9 letras, solo a-z (sin tildes ni ñ)",
              malas ? "mala: " + mala : std::to_string(lista.size()) + " distintas");
    FILE *f = fopen("/usr/share/dict/spanish", "r");
    if (!f) {
        comprobar(false, "Todas están en el diccionario de la Pi",
                  "falta /usr/share/dict/spanish (instálalo con: sudo apt install wspanish)");
    } else {
        std::set<std::string> dic;
        char l[256];
        while (fgets(l, sizeof(l), f)) {
            l[strcspn(l, "\r\n")] = 0;
            dic.insert(l);
        }
        fclose(f);
        int faltan = 0;
        std::string cual;
        for (const std::string &w : lista)
            if (!dic.count(w) && !faltan++) cual = w;
        comprobar(!faltan, "Todas están, tal cual, en el diccionario de la Pi (wspanish)",
                  faltan ? std::to_string(faltan) + " no están (p. ej. «" + cual + "»)" : "");
    }
    double bits = GEN_FACIL_PALABRAS * log2((double)N_PALABRAS_ES) + log2(100.0);
    char d[80];
    snprintf(d, sizeof(d), "%.1f bits", bits);
    comprobar(bits >= 60.0 && fabs(gen_bits_frase(GEN_FACIL_PALABRAS, true) - bits) < 1e-9,
              "5 palabras + 2 cifras: al menos 60 bits", d);
    idioma_poner(IDIOMA_ES);
    facil_generadas(PALABRAS_ES, N_PALABRAS_ES, "Caballo.Puerta.Nube.Lento.Mar.27");

    // La lista inglesa: la de BIP-0039 (licencia MIT), tal cual.
    std::set<std::string> en;
    malas = 0;
    bool orden = true;
    for (uint16_t i = 0; i < N_PALABRAS_EN; i++) {
        std::string w = PALABRAS_EN[i];
        bool bien = w.size() >= 3 && w.size() <= 8;
        for (char c : w) bien = bien && c >= 'a' && c <= 'z';
        if (!bien && !malas++) mala = w;
        if (i && strcmp(PALABRAS_EN[i - 1], PALABRAS_EN[i]) >= 0) orden = false;
        en.insert(w);
    }
    comprobar(N_PALABRAS_EN == 2048 && en.size() == 2048 && !malas && orden,
              "Inglés: 2048 palabras distintas, de 3 a 8 letras, solo a-z, en orden",
              malas ? "mala: " + mala : std::to_string(en.size()) + " distintas");
    std::string archivo;   // la lista como el archivo english.txt de BIP-0039: una palabra por línea
    for (uint16_t i = 0; i < N_PALABRAS_EN; i++) archivo += std::string(PALABRAS_EN[i]) + "\n";
    uint8_t h[HASH_TAM];
    char hx[2 * HASH_TAM + 1] = "";
    if (sha256(archivo.data(), archivo.size(), h))
        for (int i = 0; i < HASH_TAM; i++) snprintf(hx + 2 * i, 3, "%02x", h[i]);
    comprobar(!strcmp(hx, "2f5eed53a4727b4bf8880d8f3f199efc90e58503646d9ff8eff3a2ed3b24dbda"),
              "Inglés: es la lista de BIP-0039 tal cual (SHA-256 del archivo)", hx);
    std::set<std::string> dic_en;
    FILE *fe = fopen("/usr/share/dict/american-english", "r");
    if (!fe) {
        comprobar(false, "Inglés: todas están en el diccionario de la Pi",
                  "falta /usr/share/dict/american-english (está en el paquete wamerican)");
    } else {
        char l[256];
        while (fgets(l, sizeof(l), fe)) {
            l[strcspn(l, "\r\n")] = 0;
            dic_en.insert(l);
        }
        fclose(fe);
        // En el diccionario, los meses, «dutch», «latin» y «olympic» van con mayúscula; «satoshi» no está.
        const std::set<std::string> aparte = {"april", "december", "dutch", "february", "latin", "october", "olympic"};
        int faltan = 0;
        std::string cual;
        for (const std::string &w : en) {
            std::string m = w;
            m[0] = (char)toupper((unsigned char)m[0]);
            bool esta = dic_en.count(w) || (aparte.count(w) && dic_en.count(m)) || w == "satoshi";
            if (!esta && !faltan++) cual = w;
        }
        comprobar(!faltan, "Inglés: todas están en el diccionario de la Pi (wamerican), salvo «satoshi»",
                  faltan ? std::to_string(faltan) + " no están (p. ej. «" + cual + "»)" : "");
    }
    idioma_poner(IDIOMA_EN);
    double bits_en = GEN_FACIL_PALABRAS * log2((double)N_PALABRAS_EN) + log2(100.0);
    snprintf(d, sizeof(d), "%.1f bits", bits_en);
    comprobar(bits_en >= 60.0 && fabs(gen_bits_frase(GEN_FACIL_PALABRAS, true) - bits_en) < 1e-9,
              "Inglés: 5 palabras + 2 cifras, al menos 60 bits", d);
    facil_generadas(PALABRAS_EN, N_PALABRAS_EN, "Horse.Door.Cloud.Slow.Sea.27");
    idioma_poner(IDIOMA_ES);

    comprobar(!gen_facil_valida("Caballo.Puerta.Nube.Lento.27") && !gen_facil_valida("caballo.Puerta.Nube.Lento.Mar.27") &&
                  !gen_facil_valida("Caballo.Puerta.Nube.Lento.Mar.2") && !gen_facil_valida("Caballo.Puerta.Nube.Lento.Mar.27.") &&
                  !gen_facil_valida("Xqzwv.Puerta.Nube.Lento.Mar.27") && !gen_facil_valida("Caballo.Door.Nube.Slow.Mar.27"),
              "La comprobación rechaza las que no son así (4 palabras, minúscula, 1 cifra, punto final, palabra rara, "
              "palabras de las dos listas mezcladas)");
    comprobar(gen_facil_valida("Horse.Door.Cloud.Slow.Sea.27") && gen_facil_valida("Caballo.Puerta.Nube.Lento.Mar.27"),
              "Da por buenas las de las dos listas (en cualquier idioma)");
}

// --- 6. Informes para el oráculo (Linux de verdad, modelos de Windows y Android) ---------------------------------
void caso(FILE *f, int &n, DistUsb d, int8_t led, const std::string &a, const std::string *b)
{
    Ordenador o;
    o.led = led;
    EscritorUsb e;
    PlanUsb info;
    plan_de(a.c_str(), b ? b->c_str() : nullptr, b != nullptr, d, &info);
    if (info.imposibles) return;
    EstadoEsc r = escribir(o, e, a.c_str(), b ? b->c_str() : nullptr, b != nullptr, d);
    fprintf(f, "CASO %s %d %s %d %s %u\n", d == DIST_US ? "us" : "es", led, hex(a).c_str(), b ? 1 : 0,
            b ? hex(*b).c_str() : "-", (unsigned)info.dudosos);
    for (const TeclaUsb &t : o.inf) fprintf(f, "I %02x %02x\n", t.mod, t.tecla);
    fprintf(f, "FIN %d\n", (int)r);
    n++;
}

int informes(const char *ruta)
{
    FILE *f = fopen(ruta, "w");
    if (!f) return -1;
    int n = 0;
    std::mt19937 azar(20261212);   // (siempre los mismos textos)
    for (int d = 0; d < 2; d++) {
        DistUsb dist = (DistUsb)d;
        std::vector<uint32_t> todos = escribibles(dist);
        for (uint32_t c : todos) {   // cada carácter: solo, antes de x, antes de a, después de x y con Tab detrás
            std::string s = cod(c), t = "x";
            caso(f, n, dist, -1, s, nullptr);
            caso(f, n, dist, -1, s + "x", nullptr);
            caso(f, n, dist, -1, s + "a", nullptr);
            caso(f, n, dist, -1, "x" + s, nullptr);
            caso(f, n, dist, -1, s, &t);
        }
        // Cada pareja de caracteres (así salen todas las combinaciones de teclas muertas).
        for (uint32_t c1 : todos)
            for (uint32_t c2 : todos) caso(f, n, dist, -1, cod(c1) + cod(c2), nullptr);
        static const char *const FIJOS[] = {
            "Caballo.Puerta.Nube.Lento.Mar.27", "Contraseña", "Pingüino", "¿Qué tal? ¡Bien!", "a~b", "~~", "~á",
            "^^", "`a", "´e", "¨u", "ñ~n", "~ ", "Ñandú Über", "Cl@ve-Falsa_1", "€100 ¬nada", "\\[]{}|#@",
            "Mañana, 15:30; ¿vale?", "~e~i~u~y~v", "^a`e´i¨o", "", nullptr};
        for (int k = 0; FIJOS[k]; k++) {
            if (!FIJOS[k][0]) continue;
            caso(f, n, dist, -1, FIJOS[k], nullptr);
            caso(f, n, dist, 1, FIJOS[k], nullptr);   // con el Bloq Mayús del ordenador puesto
        }
        for (Idioma idi : {IDIOMA_ES, IDIOMA_EN}) {   // el texto de prueba, en los dos idiomas
            idioma_poner(idi);
            caso(f, n, dist, -1, tu_texto_prueba(dist), nullptr);
            caso(f, n, dist, 1, tu_texto_prueba(dist), nullptr);
        }
        idioma_poner(IDIOMA_ES);
        for (int k = 0; k < 400; k++) {   // textos al azar, con y sin Tab, con y sin Bloq Mayús
            std::string a, b;
            int la = 1 + (int)(azar() % 30), lb = (int)(azar() % 30);
            for (int j = 0; j < la; j++) a += cod(todos[azar() % todos.size()]);
            for (int j = 0; j < lb; j++) b += cod(todos[azar() % todos.size()]);
            int8_t led = (int8_t)((int)(azar() % 3) - 1);
            caso(f, n, dist, led, a, (k % 2) ? &b : nullptr);
        }
        for (int k = 0; k < 50; k++) {   // contraseñas «Fácil de recordar»
            char c[80];
            if (gen_facil(c, sizeof(c))) caso(f, n, dist, (int8_t)(k % 2), c, nullptr);
        }
    }
    fclose(f);
    return n;
}
}   // namespace


// --- Escribir un .txt: Intro solo en los saltos de línea, y el plan por trozos --------------------
static std::string leer_archivo(const char *ruta)
{
    FILE *f = fopen(ruta, "rb");
    std::string t;
    if (!f) return t;
    char b[4096];
    size_t k;
    while ((k = fread(b, 1, sizeof(b), f)) > 0) t.append(b, k);
    fclose(f);
    return t;
}

// Las teclas que se pulsaron (informes con tecla), en orden.
static std::vector<TeclaUsb> pulsadas(const Ordenador &o)
{
    std::vector<TeclaUsb> v;
    for (const TeclaUsb &r : o.inf)
        if (r.tecla) v.push_back(r);
    return v;
}

// Lo que debería pulsar: cada línea, como una contraseña (tu_planear, ya comprobado con el oráculo), y entre
// ellas el Intro marcado. 'ok' = false si alguna línea no se puede planear.
static std::vector<TeclaUsb> esperadas_txt(const std::string &t, DistUsb d, bool *ok)
{
    std::vector<TeclaUsb> v;
    *ok = true;
    std::string linea;
    auto volcar = [&](bool intro) {
        if (!linea.empty()) {
            PlanUsb p;
            if (!tu_planear(p, linea.c_str(), nullptr, false, d) || p.imposibles) *ok = false;
            for (uint16_t i = 0; i < p.n; i++) v.push_back(p.teclas[i]);
            tu_soltar_plan(p);
        }
        if (intro) v.push_back({TU_INTRO_TXT, HIDT_INTRO});
        linea.clear();
    };
    for (char c : t) {
        if (c == '\r') continue;
        if (c == '\n') volcar(true);
        else linea += c;
    }
    volcar(false);
    return v;
}

static EstadoEsc escribir_txt(Ordenador &o, EscritorUsb &e, const std::string &t, DistUsb d, uint32_t *rellenos,
                              int cancelar_tras = -1, bool parecidos = false)
{
    size_t pos = 0;
    PlanUsb p;
    *rellenos = 0;
    if (!tu_planear_txt(p, t.c_str(), t.size(), &pos, d, parecidos)) return ESC_PARADO;
    if (!tu_empezar(e, p, VEL_NORMAL, false, o.t)) return ESC_PARADO;
    SalidaUsb s = salida(o);
    for (long vueltas = 0; tu_activo(e) && vueltas < 20000000; vueltas++) {
        if (cancelar_tras >= 0 && (int)o.inf.size() >= cancelar_tras) {
            tu_cancelar(e, s);
            break;
        }
        if (tu_rellenar_txt(e, t.c_str(), t.size(), &pos, d, parecidos)) (*rellenos)++;
        tu_paso(e, s, o.t);
        o.t += 1;
    }
    return e.estado;
}

static bool mismas(const std::vector<TeclaUsb> &a, const std::vector<TeclaUsb> &b)
{
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); i++)
        if (a[i].mod != b[i].mod || a[i].tecla != b[i].tecla) return false;
    return true;
}

void txt()
{
    printf("Escribir un .txt (V5): Intro solo en los saltos de línea\n");
    struct {
        const char *ruta;
        DistUsb d;
    } casos[] = {{"pruebas/escribir_txt/prueba_es.txt", DIST_ES}, {"pruebas/escribir_txt/prueba_us.txt", DIST_US}};
    for (auto &c : casos) {
        std::string t = leer_archivo(c.ruta);
        bool ok = false;
        std::vector<TeclaUsb> esp = esperadas_txt(t, c.d, &ok);
        InfoTxt inf;
        tu_txt_medir(t.c_str(), t.size(), c.d, inf);
        Ordenador o;
        EscritorUsb e;
        uint32_t rell = 0;
        EstadoEsc st = escribir_txt(o, e, t, c.d, &rell);
        std::vector<TeclaUsb> v = pulsadas(o);
        int intros = 0, malos = 0;
        for (const TeclaUsb &k : v) {
            if (k.tecla == HIDT_INTRO && k.mod == TU_INTRO_TXT) intros++;
            else if (k.tecla == HIDT_INTRO || k.tecla == HIDT_INTRO_N || k.mod == TU_INTRO_TXT) malos++;
        }
        comprobar(!t.empty() && ok && inf.imposibles == 0 && inf.dudosos == 0,
                  std::string("Archivo de prueba ") + c.ruta + ": todo se puede escribir, sin signos dudosos");
        comprobar(st == ESC_HECHO && mismas(v, esp) && inf.teclas == v.size(),
                  std::string("  escrito entero, tecla a tecla como las líneas (") + std::to_string(v.size()) +
                      " teclas)");
        comprobar(intros == (int)inf.lineas && intros == 12 && malos == 0,
                  "  un Intro (marcado) por cada salto de línea y ningún otro",
                  std::to_string(intros) + " de " + std::to_string(inf.lineas));
        comprobar(o.inf.empty() || (o.inf.back().mod == 0 && o.inf.back().tecla == 0), "  nada pulsado al final");
        if (c.d == DIST_ES) {   // con CRLF (Windows) sale lo mismo
            std::string crlf;
            for (char ch : t) {
                if (ch == '\n') crlf += '\r';
                crlf += ch;
            }
            Ordenador o2;
            EscritorUsb e2;
            EstadoEsc st2 = escribir_txt(o2, e2, crlf, c.d, &rell);
            comprobar(st2 == ESC_HECHO && mismas(pulsadas(o2), esp), "  guardado con CRLF (Windows): lo mismo");
        }
    }
    {   // Largo: muchos trozos, sin saltarse ni repetir nada.
        std::string t;
        for (int i = 1; i <= 400; i++) {
            char b[96];
            snprintf(b, sizeof(b), "Línea %03d: ñandú, cigüeña y ¿qué? ¡vale! 0123456789 %s\n", i,
                     i % 7 ? "abcdefghijklmnopqrstuvwxyz" : "");
            t += b;
        }
        bool ok = false;
        std::vector<TeclaUsb> esp = esperadas_txt(t, DIST_ES, &ok);
        Ordenador o;
        EscritorUsb e;
        uint32_t rell = 0;
        EstadoEsc st = escribir_txt(o, e, t, DIST_ES, &rell);
        comprobar(ok && st == ESC_HECHO && mismas(pulsadas(o), esp) && rell > 10,
                  "Texto largo (400 líneas): por trozos, sin saltarse ni repetir ninguna tecla",
                  std::to_string(esp.size()) + " teclas, " + std::to_string(rell) + " rellenos");
        Ordenador o3;
        EscritorUsb e3;
        EstadoEsc st3 = escribir_txt(o3, e3, t, DIST_ES, &rell, 3000);
        comprobar(st3 == ESC_CANCELADO && !e3.plan.teclas && o3.inf.back().tecla == 0,
                  "  cancelar a mitad: para, suelta las teclas y borra el plan");
    }
    {   // Tabuladores: la tecla Tab (6.5). Lo que no sale con la distribución: se dice cuál y dónde, y se salta.
        InfoTxt a, b, c;
        tu_txt_medir("uno\ndos\tx\n", 10, DIST_ES, a);
        tu_txt_medir("x\nmaña", 7, DIST_US, b);
        tu_txt_medir("a\r\nb\r\n", 6, DIST_ES, c);
        comprobar(a.imposibles == 0 && a.tabs == 1 && a.teclas == 10,
                  "Un Tab en un .txt: se escribe con la tecla Tab (y se cuenta para avisar)");
        comprobar(b.imposibles == 1 && b.linea_imposible == 2 && b.primer_imposible == 0xF1,
                  "Una ñ con inglés EE. UU.: dice cuál (U+00F1) y en qué línea");
        comprobar(c.lineas == 2 && c.caracteres == 4 && c.teclas == 4, "CRLF cuenta como un salto de línea");
        Ordenador o;
        EscritorUsb e;
        uint32_t rell = 0;
        std::string t = "dos\tx";
        EstadoEsc st = escribir_txt(o, e, t, DIST_ES, &rell);
        std::vector<TeclaUsb> v = pulsadas(o);
        bool tab = v.size() == 5 && v[3].tecla == HIDT_TAB && v[3].mod == 0;
        comprobar(st == ESC_HECHO && tab, "  y el Tab sale entre «dos» y «x»", teclas_txt(v));
        Ordenador o2;
        EscritorUsb e2;
        st = escribir_txt(o2, e2, "maña", DIST_US, &rell);
        std::vector<TeclaUsb> v2 = pulsadas(o2), esp;
        bool ok = false;
        esp = esperadas_txt("maa", DIST_US, &ok);
        comprobar(st == ESC_HECHO && ok && mismas(v2, esp), "Escribir el resto saltando la ñ (inglés EE. UU.): «maa»",
                  teclas_txt(v2));
        // «Escribir con parecidos»: lo que no sale, cambiado por un parecido que sí sale (nunca uno dudoso).
        {
            struct {
                uint32_t cp;
                DistUsb d;
                const char *debe;   // nullptr = sin parecido
            } const P[] = {
                {0x00B0, DIST_ES, "\xC2\xBA"}, {0x00B0, DIST_US, "o"},  {0x2103, DIST_ES, "\xC2\xBA" "C"},
                {0x2103, DIST_US, "C"},          {0x201C, DIST_US, "\""}, {0x2019, DIST_ES, "'"},
                {0x2014, DIST_ES, "-"},          {0x2026, DIST_US, "..."}, {0x00F1, DIST_US, "n"},
                {0x00C1, DIST_US, "A"},          {0x20AC, DIST_US, "EUR"}, {0x00A0, DIST_ES, " "},
                {0x4E2D, DIST_ES, nullptr},      {0x00BF, DIST_US, nullptr}, {0x1F600, DIST_US, nullptr},
            };
            bool bien = true;
            std::string mal;
            for (const auto &c : P) {
                const char *r = tu_parecido(c.cp, c.d);
                if (c.debe ? (!r || strcmp(r, c.debe)) : r != nullptr) {
                    bien = false;
                    char h[48];
                    snprintf(h, sizeof(h), "U+%04X (%s): %s; ", (unsigned)c.cp, c.d == DIST_US ? "en" : "es", r ? r : "-");
                    mal += h;
                }
            }
            comprobar(bien, "Parecidos: «°» → «º» (o «o»), «℃» → «ºC» (o «C»), comillas curvas → rectas, raya → guion, "
                            "«ñ» → «n» en inglés…; sin parecido, nada",
                      mal);
            // Ningún parecido de la tabla sale dudoso ni es imposible con la distribución para la que se da.
            bool limpios = true;
            for (uint32_t cp = 0x80; cp < 0x2200; cp++)
                for (int dd = 0; dd < 2; dd++) {
                    const char *r = tu_parecido(cp, (DistUsb)dd);
                    if (!r) continue;
                    PlanUsb q;
                    if (!tu_planear(q, r, nullptr, false, (DistUsb)dd) || q.imposibles || q.dudosos) limpios = false;
                    tu_soltar_plan(q);
                }
            comprobar(limpios, "Cada parecido sale entero y sin avisar con su distribución");
            const std::string raro = "N\xC2\xB0" "2 \xE2\x80\x9Chola\xE2\x80\x9D 20\xE2\x84\x83 \xE4\xB8\xAD\n";
            InfoTxt sin, con;
            tu_txt_medir(raro.c_str(), raro.size(), DIST_US, sin);
            tu_txt_medir(raro.c_str(), raro.size(), DIST_US, con, true);
            comprobar(sin.imposibles == 5 && sin.con_parecido == 4 && sin.primer_parecido == 0xB0 && !sin.cambiados &&
                          con.imposibles == 1 && con.cambiados == 4 && con.primer_imposible == 0x4E2D,
                      "Medir con parecidos: 4 de 5 tienen parecido; con ellos, solo queda el que no tiene",
                      std::to_string(sin.imposibles) + " " + std::to_string(sin.con_parecido) + " " +
                          std::to_string(con.imposibles) + " " + std::to_string(con.cambiados));
            Ordenador o4;
            EscritorUsb e4;
            st = escribir_txt(o4, e4, raro, DIST_US, &rell, -1, true);
            std::vector<TeclaUsb> v4 = pulsadas(o4);
            bool ok4 = false;
            std::vector<TeclaUsb> esp4 = esperadas_txt("No2 \"hola\" 20C \n", DIST_US, &ok4);
            comprobar(st == ESC_HECHO && ok4 && mismas(v4, esp4) && con.teclas == esp4.size(),
                      "Escribir con parecidos (inglés EE. UU.): «N°2 “hola” 20℃ 中» sale «No2 \"hola\" 20C »",
                      teclas_txt(v4));
            // Muchos parecidos seguidos (de varias teclas cada uno) pasan de un trozo al siguiente sin perder ninguno.
            std::string largo;
            for (int i = 0; i < 300; i++) largo += "\xE2\x84\xA2";   // ™ → (TM)
            Ordenador o5;
            EscritorUsb e5;
            st = escribir_txt(o5, e5, largo, DIST_ES, &rell, -1, true);
            bool ok5 = false;
            std::vector<TeclaUsb> uno = esperadas_txt("(TM)", DIST_ES, &ok5), esp5;
            for (int i = 0; i < 300; i++) esp5.insert(esp5.end(), uno.begin(), uno.end());
            comprobar(st == ESC_HECHO && ok5 && rell > 0 && mismas(pulsadas(o5), esp5),
                      "300 «™» con parecidos: «(TM)» entero en cada uno, también entre un trozo y el siguiente");
        }
        // El archivo de prueba español con inglés EE. UU.: cuántos no salen (las letras con tilde, la ñ, ¿¡€…).
        std::string es = leer_archivo("pruebas/escribir_txt/prueba_es.txt");
        comprobar(es == ARCHIVO_PRUEBA_ES, "El archivo de prueba de Diagnóstico (src/archivo_prueba.h) es prueba_es.txt");
        InfoTxt u;
        tu_txt_medir(es.c_str(), es.size(), DIST_US, u);
        comprobar(u.imposibles > 20 && u.primer_imposible >= 0x80,
                  "prueba_es.txt con inglés EE. UU.: no salen sus letras con tilde (" + std::to_string(u.imposibles) +
                      ", la primera U+" + [&] { char h[8]; snprintf(h, sizeof(h), "%04X", (unsigned)u.primer_imposible); return std::string(h); }() +
                      " en la línea " + std::to_string(u.linea_imposible) + ")");
    }
    {   // Las contraseñas siguen sin Intro: un salto de línea en una contraseña no se puede escribir.
        PlanUsb p;
        bool hay_intro = false;
        if (tu_planear(p, "a\nb", nullptr, false, DIST_ES))
            for (uint16_t i = 0; i < p.n; i++) hay_intro = hay_intro || p.teclas[i].tecla == HIDT_INTRO;
        comprobar(p.imposibles == 1 && !hay_intro, "Contraseñas: un salto de línea no se escribe (nunca Intro)");
        tu_soltar_plan(p);
    }
    {   // Un Intro sin la marca del .txt no sale nunca: el escritor para con un fallo.
        PlanUsb p;
        p.teclas = (TeclaUsb *)mem_reservar(2 * sizeof(TeclaUsb));
        p.teclas[0] = {0, 0x04};
        p.teclas[1] = {0, HIDT_INTRO};
        p.n = 2;
        p.caracteres = 2;
        Ordenador o;
        EscritorUsb e;
        tu_empezar(e, p, VEL_NORMAL, false, o.t);
        SalidaUsb s = salida(o);
        for (int k = 0; k < 100000 && tu_activo(e); k++) {
            tu_paso(e, s, o.t);
            o.t++;
        }
        bool intro = false;
        for (const TeclaUsb &r : o.inf) intro = intro || r.tecla == HIDT_INTRO;
        comprobar(e.estado == ESC_FALLO_ENVIO && !intro, "Un Intro sin la marca del .txt: no se envía y para");
    }
    comprobar(tu_txt_ms(1000, VEL_NORMAL, false) == 35000 && tu_txt_ms(1000, VEL_LENTA, true) == 135000,
              "Tiempo estimado: 1000 teclas = 35 s (normal) y 2 min 15 s (lenta, con ritmo natural)");
}

int main(int argc, char **argv)
{
    printf("Teclado USB (V3): el T-Deck escribe como un teclado\n");
    tablas();
    plan();
    tilde();
    escritor();
    ritmo();
    facil();
    txt();
    if (argc > 1) {
        int n = informes(argv[1]);
        comprobar(n > 0, "Informes USB para el oráculo (Linux de verdad, Windows y Android)",
                  n > 0 ? std::to_string(n) + " textos" : "no se pudo escribir el archivo");
    }
    printf("\n%s: %d pruebas, %d fallos\n", s_fallos ? "HAY FALLOS" : "TODO BIEN", s_total, s_fallos);
    return s_fallos ? 1 : 0;
}
