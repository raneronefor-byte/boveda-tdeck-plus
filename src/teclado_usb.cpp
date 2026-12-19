// teclado_usb.cpp — Ver teclado_usb.h. Sin Arduino ni LVGL (se prueba en la Raspberry Pi).
//
// De dónde salen las tablas (comprobado el 2026-12-12; pruebas/prueba_teclado_usb.sh lo vuelve a comprobar):
//  - Linux (la Raspberry): /usr/share/X11/xkb/symbols/es y latin(type4), y el Compose de en_US.UTF-8.
//  - Android: keyboard_layout_spanish.kcm y KeyCharacterMap.java de AOSP.
//  - Windows: la distribución «Español» (KBDSP).
// En inglés EE. UU. (sin teclas muertas: no vale «EE. UU. Internacional») todo el ASCII sale igual en los tres.
// En español hay cinco signos que no salen igual en los tres (CAR_DUDOSO, se avisa antes de escribir):
//  - «~» (AltGr+4): en Windows y Android es tecla muerta; en Linux, normal. Se pulsa sola si detrás va algo que
//    no se combina con ella (así sale bien en Windows y en Linux) y, si no, con un espacio detrás (en Linux sale
//    entonces un espacio de más). En Android, la tecla muerta + espacio da «˜» (U+02DC), no «~».
//  - «^» y «`» (tecla muerta + espacio): bien en Windows y Linux; en Android salen «ˆ» y «ˋ».
//  - «´» y «¨» (tecla muerta + espacio): bien en Windows y Android; en Linux salen «'» y «"».
// Las vocales con tilde, diéresis, acento grave o circunflejo (tecla muerta + vocal) salen bien en los tres.
#include <string.h>
#include "crypto.h"
#include "memoria.h"
#include "teclado_usb.h"
#include "textos.h"
#include "utf8.h"

static const uint8_t S = HIDM_MAYUS, AG = HIDM_ALTGR;

const char *tu_texto_prueba(DistUsb d)
{
    return d == DIST_US ? TXT(TEXTO_PRUEBA_USB_US) : TXT(TEXTO_PRUEBA_USB_ES);
}

// --- Inglés (EE. UU.): ASCII de 0x20 a 0x7E -----------------------------------------------------------------
static const TeclaUsb US[95] = {
    {0, 0x2C},                                                              // ' '
    {S, 0x1E}, {S, 0x34}, {S, 0x20}, {S, 0x21}, {S, 0x22}, {S, 0x24},       // ! " # $ % &
    {0, 0x34}, {S, 0x26}, {S, 0x27}, {S, 0x25}, {S, 0x2E},                  // ' ( ) * +
    {0, 0x36}, {0, 0x2D}, {0, 0x37}, {0, 0x38},                             // , - . /
    {0, 0x27}, {0, 0x1E}, {0, 0x1F}, {0, 0x20}, {0, 0x21},                  // 0 1 2 3 4
    {0, 0x22}, {0, 0x23}, {0, 0x24}, {0, 0x25}, {0, 0x26},                  // 5 6 7 8 9
    {S, 0x33}, {0, 0x33}, {S, 0x36}, {0, 0x2E}, {S, 0x37}, {S, 0x38},       // : ; < = > ?
    {S, 0x1F},                                                              // @
    {S, 0x04}, {S, 0x05}, {S, 0x06}, {S, 0x07}, {S, 0x08}, {S, 0x09}, {S, 0x0A}, {S, 0x0B}, {S, 0x0C},
    {S, 0x0D}, {S, 0x0E}, {S, 0x0F}, {S, 0x10}, {S, 0x11}, {S, 0x12}, {S, 0x13}, {S, 0x14}, {S, 0x15},
    {S, 0x16}, {S, 0x17}, {S, 0x18}, {S, 0x19}, {S, 0x1A}, {S, 0x1B}, {S, 0x1C}, {S, 0x1D},   // A-Z
    {0, 0x2F}, {0, 0x31}, {0, 0x30}, {S, 0x23}, {S, 0x2D}, {0, 0x35},       // [ \ ] ^ _ `
    {0, 0x04}, {0, 0x05}, {0, 0x06}, {0, 0x07}, {0, 0x08}, {0, 0x09}, {0, 0x0A}, {0, 0x0B}, {0, 0x0C},
    {0, 0x0D}, {0, 0x0E}, {0, 0x0F}, {0, 0x10}, {0, 0x11}, {0, 0x12}, {0, 0x13}, {0, 0x14}, {0, 0x15},
    {0, 0x16}, {0, 0x17}, {0, 0x18}, {0, 0x19}, {0, 0x1A}, {0, 0x1B}, {0, 0x1C}, {0, 0x1D},   // a-z
    {S, 0x2F}, {S, 0x31}, {S, 0x30}, {S, 0x35},                             // { | } ~
};

// --- Español (España) ---------------------------------------------------------------------------------------
enum TipoEs : uint8_t {
    E_TECLA = 0,   // una tecla (con sus modificadores)
    E_MUERTA,      // tecla muerta + espacio (CAR_DUDOSO: ver arriba)
    E_TILDE,       // la «~» (ver arriba)
};
struct TeclaEs {
    uint8_t mod, tecla, tipo;
};
// Teclas muertas.
static const TeclaUsb M_GRAVE = {0, 0x2F}, M_CIRCUNFLEJO = {S, 0x2F}, M_AGUDO = {0, 0x34}, M_DIERESIS = {S, 0x34},
                      M_TILDE = {AG, 0x21};

static const TeclaEs ES[95] = {
    {0, 0x2C, 0},                                                                       // ' '
    {S, 0x1E, 0}, {S, 0x1F, 0}, {AG, 0x20, 0}, {S, 0x21, 0}, {S, 0x22, 0}, {S, 0x23, 0},   // ! " # $ % &
    {0, 0x2D, 0}, {S, 0x25, 0}, {S, 0x26, 0}, {S, 0x30, 0}, {0, 0x30, 0},              // ' ( ) * +
    {0, 0x36, 0}, {0, 0x38, 0}, {0, 0x37, 0}, {S, 0x24, 0},                            // , - . /
    {0, 0x27, 0}, {0, 0x1E, 0}, {0, 0x1F, 0}, {0, 0x20, 0}, {0, 0x21, 0},              // 0 1 2 3 4
    {0, 0x22, 0}, {0, 0x23, 0}, {0, 0x24, 0}, {0, 0x25, 0}, {0, 0x26, 0},              // 5 6 7 8 9
    {S, 0x37, 0}, {S, 0x36, 0}, {0, 0x64, 0}, {S, 0x27, 0}, {S, 0x64, 0}, {S, 0x2D, 0},   // : ; < = > ?
    {AG, 0x1F, 0},                                                                      // @
    {S, 0x04, 0}, {S, 0x05, 0}, {S, 0x06, 0}, {S, 0x07, 0}, {S, 0x08, 0}, {S, 0x09, 0}, {S, 0x0A, 0},
    {S, 0x0B, 0}, {S, 0x0C, 0}, {S, 0x0D, 0}, {S, 0x0E, 0}, {S, 0x0F, 0}, {S, 0x10, 0}, {S, 0x11, 0},
    {S, 0x12, 0}, {S, 0x13, 0}, {S, 0x14, 0}, {S, 0x15, 0}, {S, 0x16, 0}, {S, 0x17, 0}, {S, 0x18, 0},
    {S, 0x19, 0}, {S, 0x1A, 0}, {S, 0x1B, 0}, {S, 0x1C, 0}, {S, 0x1D, 0},              // A-Z
    {AG, 0x2F, 0}, {AG, 0x35, 0}, {AG, 0x30, 0},                                       // [ \ ]
    {S, 0x2F, E_MUERTA}, {S, 0x38, 0}, {0, 0x2F, E_MUERTA},                            // ^ _ `
    {0, 0x04, 0}, {0, 0x05, 0}, {0, 0x06, 0}, {0, 0x07, 0}, {0, 0x08, 0}, {0, 0x09, 0}, {0, 0x0A, 0},
    {0, 0x0B, 0}, {0, 0x0C, 0}, {0, 0x0D, 0}, {0, 0x0E, 0}, {0, 0x0F, 0}, {0, 0x10, 0}, {0, 0x11, 0},
    {0, 0x12, 0}, {0, 0x13, 0}, {0, 0x14, 0}, {0, 0x15, 0}, {0, 0x16, 0}, {0, 0x17, 0}, {0, 0x18, 0},
    {0, 0x19, 0}, {0, 0x1A, 0}, {0, 0x1B, 0}, {0, 0x1C, 0}, {0, 0x1D, 0},              // a-z
    {AG, 0x34, 0}, {AG, 0x1E, 0}, {AG, 0x31, 0}, {AG, 0x21, E_TILDE},                  // { | } ~
};

// Otros caracteres del español con su propia tecla (o tecla muerta + espacio).
struct OtroEs {
    uint16_t cp;
    uint8_t mod, tecla, tipo;
};
static const OtroEs ES_OTROS[] = {
    {0x00F1, 0, 0x33, 0},  {0x00D1, S, 0x33, 0},   // ñ Ñ
    {0x00E7, 0, 0x31, 0},  {0x00C7, S, 0x31, 0},   // ç Ç
    {0x00A1, 0, 0x2E, 0},  {0x00BF, S, 0x2E, 0},   // ¡ ¿
    {0x00BA, 0, 0x35, 0},  {0x00AA, S, 0x35, 0},   // º ª
    {0x00B7, S, 0x20, 0},  {0x00AC, AG, 0x23, 0},  // · ¬
    {0x20AC, AG, 0x08, 0},                         // €
    {0x00B4, 0, 0x34, E_MUERTA},                   // ´
    {0x00A8, S, 0x34, E_MUERTA},                   // ¨
};

// Vocales que se escriben con una tecla muerta + la vocal (salen bien en los tres sistemas).
struct VocalEs {
    uint16_t cp;
    TeclaUsb muerta;
    char vocal;   // en minúscula; mayúscula = con Mayús
    bool mayus;
};
static const VocalEs ES_VOCALES[] = {
    {0x00E1, M_AGUDO, 'a', false}, {0x00E9, M_AGUDO, 'e', false}, {0x00ED, M_AGUDO, 'i', false},
    {0x00F3, M_AGUDO, 'o', false}, {0x00FA, M_AGUDO, 'u', false}, {0x00FD, M_AGUDO, 'y', false},
    {0x00C1, M_AGUDO, 'a', true},  {0x00C9, M_AGUDO, 'e', true},  {0x00CD, M_AGUDO, 'i', true},
    {0x00D3, M_AGUDO, 'o', true},  {0x00DA, M_AGUDO, 'u', true},  {0x00DD, M_AGUDO, 'y', true},
    {0x00E0, M_GRAVE, 'a', false}, {0x00E8, M_GRAVE, 'e', false}, {0x00EC, M_GRAVE, 'i', false},
    {0x00F2, M_GRAVE, 'o', false}, {0x00F9, M_GRAVE, 'u', false},
    {0x00C0, M_GRAVE, 'a', true},  {0x00C8, M_GRAVE, 'e', true},  {0x00CC, M_GRAVE, 'i', true},
    {0x00D2, M_GRAVE, 'o', true},  {0x00D9, M_GRAVE, 'u', true},
    {0x00E2, M_CIRCUNFLEJO, 'a', false}, {0x00EA, M_CIRCUNFLEJO, 'e', false}, {0x00EE, M_CIRCUNFLEJO, 'i', false},
    {0x00F4, M_CIRCUNFLEJO, 'o', false}, {0x00FB, M_CIRCUNFLEJO, 'u', false},
    {0x00C2, M_CIRCUNFLEJO, 'a', true},  {0x00CA, M_CIRCUNFLEJO, 'e', true},  {0x00CE, M_CIRCUNFLEJO, 'i', true},
    {0x00D4, M_CIRCUNFLEJO, 'o', true},  {0x00DB, M_CIRCUNFLEJO, 'u', true},
    {0x00E4, M_DIERESIS, 'a', false}, {0x00EB, M_DIERESIS, 'e', false}, {0x00EF, M_DIERESIS, 'i', false},
    {0x00F6, M_DIERESIS, 'o', false}, {0x00FC, M_DIERESIS, 'u', false},
    {0x00C4, M_DIERESIS, 'a', true},  {0x00CB, M_DIERESIS, 'e', true},  {0x00CF, M_DIERESIS, 'i', true},
    {0x00D6, M_DIERESIS, 'o', true},  {0x00DC, M_DIERESIS, 'u', true},
};

static bool es_muerta(TeclaUsb t)
{
    const TeclaUsb m[5] = {M_GRAVE, M_CIRCUNFLEJO, M_AGUDO, M_DIERESIS, M_TILDE};
    for (const TeclaUsb &k : m)
        if (k.mod == t.mod && k.tecla == t.tecla) return true;
    return false;
}

// ¿La «~» necesita un espacio detrás? Sí al final (o antes del Tab), antes de un espacio, de una letra con la que
// Windows la combina (ã õ ñ) o de algo que empieza con otra tecla muerta (Windows se comería la «~» o la otra).
static bool tilde_con_espacio(uint32_t sig)
{
    if (sig == 0 || sig == '\t' || sig == '\n' || sig == ' ') return true;
    if (sig < 0x80 && strchr("aonAON", (int)sig)) return true;
    TeclaUsb t[2];
    uint8_t n = 0;
    return tu_teclas(sig, 0, DIST_ES, t, &n) != CAR_NO && n > 0 && es_muerta(t[0]);
}

ResCar tu_teclas(uint32_t cp, uint32_t sig, DistUsb d, TeclaUsb out[2], uint8_t *n)
{
    *n = 0;
    if (d == DIST_US) {
        if (cp < 0x20 || cp > 0x7E) return CAR_NO;
        out[0] = US[cp - 0x20];
        *n = 1;
        return CAR_OK;
    }
    if (d != DIST_ES) return CAR_NO;
    uint8_t tipo = 0xFF, mod = 0, tecla = 0;
    if (cp >= 0x20 && cp <= 0x7E) {
        const TeclaEs &k = ES[cp - 0x20];
        tipo = k.tipo;
        mod = k.mod;
        tecla = k.tecla;
    } else {
        for (const OtroEs &k : ES_OTROS) {
            if (k.cp != cp) continue;
            tipo = k.tipo;
            mod = k.mod;
            tecla = k.tecla;
            break;
        }
    }
    switch (tipo) {
    case E_TECLA:
        out[0] = {mod, tecla};
        *n = 1;
        return CAR_OK;
    case E_MUERTA:
        out[0] = {mod, tecla};
        out[1] = {0, HIDT_ESPACIO};
        *n = 2;
        return CAR_DUDOSO;
    case E_TILDE:
        out[0] = M_TILDE;
        *n = 1;
        if (tilde_con_espacio(sig)) out[(*n)++] = {0, HIDT_ESPACIO};
        return CAR_DUDOSO;
    default:
        break;
    }
    for (const VocalEs &v : ES_VOCALES) {
        if (v.cp != cp) continue;
        out[0] = v.muerta;
        out[1] = {v.mayus ? S : (uint8_t)0, (uint8_t)(0x04 + (v.vocal - 'a'))};
        *n = 2;
        return CAR_OK;
    }
    return CAR_NO;
}

// --- El plan --------------------------------------------------------------------------------------------------
// Código Unicode del carácter que empieza en 's' (k = sus bytes; 0 si ahí hay un byte inválido o el final).
static uint32_t descodificar(const char *s, uint8_t *k)
{
    *k = utf8_secuencia(s);
    const uint8_t *u = (const uint8_t *)s;
    switch (*k) {
    case 1: return u[0];
    case 2: return ((uint32_t)(u[0] & 0x1F) << 6) | (u[1] & 0x3F);
    case 3: return ((uint32_t)(u[0] & 0x0F) << 12) | ((uint32_t)(u[1] & 0x3F) << 6) | (u[2] & 0x3F);
    case 4:
        return ((uint32_t)(u[0] & 0x07) << 18) | ((uint32_t)(u[1] & 0x3F) << 12) | ((uint32_t)(u[2] & 0x3F) << 6) |
               (u[3] & 0x3F);
    default: return 0;
    }
}

// Añade al plan las teclas de 'txt'; 'fin' = lo que va detrás de su último carácter (0 o '\t').
static void planear_texto(PlanUsb &p, const char *txt, uint32_t fin, DistUsb d)
{
    const char *s = txt ? txt : "";
    while (*s) {
        uint8_t k;
        uint32_t cp = descodificar(s, &k);
        if (!k) {   // byte inválido (no debería pasar: los textos se sanean al cargarlos)
            p.imposibles++;
            p.caracteres++;
            s++;
            continue;
        }
        uint8_t k2;
        uint32_t sig = s[k] ? descodificar(s + k, &k2) : fin;
        TeclaUsb t[2];
        uint8_t n = 0;
        ResCar r = tu_teclas(cp, sig, d, t, &n);
        p.caracteres++;
        if (r == CAR_NO) p.imposibles++;
        if (r == CAR_DUDOSO) p.dudosos++;
        for (uint8_t i = 0; i < n; i++) p.teclas[p.n++] = t[i];
        cripto_borrar(t, sizeof(t));
        s += k;
    }
}

bool tu_planear(PlanUsb &p, const char *a, const char *b, bool tab, DistUsb d)
{
    tu_soltar_plan(p);
    size_t ca = utf8_longitud(a ? a : ""), cb = tab ? utf8_longitud(b ? b : "") : 0;
    // (utf8_longitud cuenta caracteres de un texto válido; con bytes sueltos inválidos, cada uno cuenta como uno
    // al planear: se reserva por bytes para ir sobre seguro.)
    size_t ba = strlen(a ? a : ""), bb = tab ? strlen(b ? b : "") : 0;
    if (ca + cb == 0 && !tab) return false;
    if (ca + cb > TU_MAX_CAR || ba + bb > 4 * TU_MAX_CAR) return false;
    size_t max = 2 * (ba + bb) + 1;   // 2 teclas por carácter como mucho, y el Tab
    p.teclas = (TeclaUsb *)mem_reservar(max * sizeof(TeclaUsb));
    if (!p.teclas) return false;
    planear_texto(p, a, tab ? '\t' : 0, d);
    if (tab) {
        p.teclas[p.n++] = {0, HIDT_TAB};   // el único Tab: entre los dos textos
        planear_texto(p, b, 0, d);
    }
    if (p.n == 0) {
        tu_soltar_plan(p);
        return false;
    }
    return true;
}

void tu_soltar_plan(PlanUsb &p)
{
    if (p.teclas) mem_liberar(p.teclas);   // (se borra antes de soltarlo)
    p = PlanUsb();
}

// --- El escritor ------------------------------------------------------------------------------------------------
uint32_t tu_pausa_tecla(VelUsb v) { return v == VEL_LENTA ? 30 : 10; }
uint32_t tu_pausa_entre(VelUsb v) { return v == VEL_LENTA ? 60 : 20; }

// La pausa hasta la siguiente tecla. Con el ritmo natural, al azar (repartida por igual) de la normal al doble:
// nunca más corta que sin ritmo (así el ordenador no se come teclas) y, de media, la mitad más.
static uint32_t pausa_entre(EscritorUsb &e)
{
    uint32_t b = tu_pausa_entre(e.vel);
    if (!e.natural) return b;
    uint32_t x = e.azar ? e.azar : 0x9E3779B9u;   // xorshift32 (nunca puede valer 0)
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    e.azar = x;
    return b + x % (b + 1);
}

// Pulsa y suelta una tecla con sus modificadores: [mod] → [mod+tecla] → [mod] → [nada]. Todo seguido (con pausas
// cortas), para que una tecla nunca se quede pulsada mientras el T-Deck hace otra cosa (el ordenador la
// repetiría). Nunca Intro.
static bool pulsar(const SalidaUsb &s, TeclaUsb t, VelUsb v)
{
    uint32_t d = tu_pausa_tecla(v);
    if (t.mod == TU_INTRO_TXT && t.tecla == HIDT_INTRO) {   // el salto de línea de un .txt (6.5): solo este Intro
        bool ok = s.enviar(s.ctx, TU_INTRO_TXT, HIDT_INTRO);
        if (ok) s.esperar(s.ctx, d);
        bool suelta = false;
        for (int i = 0; i < 3 && !suelta; i++) suelta = s.enviar(s.ctx, 0, 0);
        return ok && suelta;
    }
    if (t.tecla == 0 || t.tecla == HIDT_INTRO || t.tecla == HIDT_INTRO_N || t.mod == TU_INTRO_TXT) return false;
    bool ok = true;
    if (t.mod) {
        ok = s.enviar(s.ctx, t.mod, 0);
        if (ok) s.esperar(s.ctx, d);
    }
    if (ok) {
        ok = s.enviar(s.ctx, t.mod, t.tecla);
        if (ok) s.esperar(s.ctx, d);
    }
    if (ok && t.mod) {
        ok = s.enviar(s.ctx, t.mod, 0);
        if (ok) s.esperar(s.ctx, d);
    }
    bool suelta = false;   // soltar todo siempre, aunque algo haya fallado (hasta 3 intentos)
    for (int i = 0; i < 3 && !suelta; i++) suelta = s.enviar(s.ctx, 0, 0);
    return ok && suelta;
}

static void terminar(EscritorUsb &e, const SalidaUsb &s, EstadoEsc fin)
{
    if (fin != ESC_DESCONECTADO && s.conectado(s.ctx)) {
        s.enviar(s.ctx, 0, 0);   // nada pulsado
        if (e.bloq_quitado) pulsar(s, {0, HIDT_BLOQ}, e.vel);   // su Bloq Mayús, como estaba
    }
    e.bloq_quitado = false;
    tu_soltar_plan(e.plan);
    e.i = 0;
    e.azar = 0;
    e.estado = fin;
}

// Falló un envío: si es porque se quitó el cable (o el ordenador se durmió), se dice eso.
static EstadoEsc motivo_fallo(const SalidaUsb &s) { return s.conectado(s.ctx) ? ESC_FALLO_ENVIO : ESC_DESCONECTADO; }

bool tu_empezar(EscritorUsb &e, PlanUsb &p, VelUsb v, bool natural, uint32_t ahora)
{
    if (tu_activo(e) || p.n == 0 || p.imposibles) {
        tu_soltar_plan(p);
        return false;
    }
    tu_soltar_plan(e.plan);
    e.plan = p;
    p = PlanUsb();   // (el plan es ahora del escritor)
    e.i = 0;
    e.escritas = 0;
    e.vel = v;
    e.natural = natural;
    e.azar = 0;
    if (natural && (!trng_llenar(&e.azar, sizeof(e.azar)) || !e.azar))
        e.azar = (ahora * 2654435761u) | 1;   // (el TRNG no respondió: con el reloj; no es un secreto)
    e.bloq_quitado = false;
    e.t0 = ahora;
    e.t_sig = ahora;
    e.estado = ESC_CUENTA;
    return true;
}

EstadoEsc tu_paso(EscritorUsb &e, const SalidaUsb &s, uint32_t ahora)
{
    if (!tu_activo(e)) return e.estado;
    if (!s.conectado(s.ctx)) {
        terminar(e, s, ESC_DESCONECTADO);
        return e.estado;
    }
    switch (e.estado) {
    case ESC_CUENTA:
        if ((int32_t)(ahora - e.t0) < (int32_t)TU_CUENTA_MS) break;   // (con signo: 'ahora' puede venir algo atrasado)
        if (s.bloq_mayus(s.ctx) == 1) {   // el ordenador tiene puesto el Bloq Mayús: se quita (y luego se pone)
            if (!pulsar(s, {0, HIDT_BLOQ}, e.vel)) {
                terminar(e, s, motivo_fallo(s));
                break;
            }
            e.bloq_quitado = true;   // (desde ya: si se para antes de ver su luz apagada, se vuelve a pulsar)
            e.estado = ESC_BLOQ_QUITAR;
            e.t0 = s.ms(s.ctx);
        } else {
            e.estado = ESC_ESCRIBIENDO;
            e.t_sig = ahora;
        }
        break;
    case ESC_BLOQ_QUITAR:
        if (s.bloq_mayus(s.ctx) == 0) {
            e.estado = ESC_ESCRIBIENDO;
            e.t_sig = ahora + pausa_entre(e);
        } else if ((int32_t)(ahora - e.t0) > 1000) {
            terminar(e, s, ESC_FALLO_BLOQ);   // (no se ha escrito nada)
        }
        break;
    case ESC_ESCRIBIENDO:
        if ((int32_t)(ahora - e.t_sig) < 0) break;
        if (e.i < e.plan.n) {
            if (!pulsar(s, e.plan.teclas[e.i], e.vel)) {
                terminar(e, s, motivo_fallo(s));
                break;
            }
            e.plan.teclas[e.i] = {0, 0};   // ya escrita: fuera de la RAM
            e.i++;
            if (e.escritas < 0xFFFF) e.escritas++;   // (solo dice si se escribió algo: con un .txt no se desborda)
            e.t_sig = s.ms(s.ctx) + pausa_entre(e);
            if (e.i < e.plan.n) break;
        }
        // Todo escrito.
        tu_soltar_plan(e.plan);
        e.i = 0;
        if (e.bloq_quitado) {
            e.bloq_quitado = false;
            if (!pulsar(s, {0, HIDT_BLOQ}, e.vel)) {
                terminar(e, s, motivo_fallo(s));
                break;
            }
            e.estado = ESC_BLOQ_PONER;
            e.t0 = s.ms(s.ctx);
        } else {
            e.estado = ESC_HECHO;
        }
        break;
    case ESC_BLOQ_PONER:
        if (s.bloq_mayus(s.ctx) != 0 || (int32_t)(ahora - e.t0) > 1000) e.estado = ESC_HECHO;
        break;
    default:
        break;
    }
    return e.estado;
}

void tu_cancelar(EscritorUsb &e, const SalidaUsb &s, EstadoEsc motivo)
{
    if (!tu_activo(e)) {
        tu_soltar_plan(e.plan);
        return;
    }
    terminar(e, s, motivo);
}

uint8_t tu_segundos(const EscritorUsb &e, uint32_t ahora)
{
    if (e.estado != ESC_CUENTA) return 0;
    int32_t pasado = (int32_t)(ahora - e.t0);
    if (pasado < 0) pasado = 0;
    if (pasado >= (int32_t)TU_CUENTA_MS) return 0;
    return (uint8_t)((TU_CUENTA_MS - pasado + 999) / 1000);
}

// --- Escribir un .txt (6.5) -----------------------------------------------------------------------------------
// El siguiente carácter desde 'i' (bytes): su código y cuántos bytes ocupa (0 = byte inválido; cuenta como uno).
static uint32_t car_en(const char *t, size_t n, size_t i, uint8_t *k)
{
    if (i >= n) {
        *k = 0;
        return 0;
    }
    // (descodificar() lee hasta el 0 final: el texto lo lleva siempre detrás de sus 'n' bytes)
    return descodificar(t + i, k);
}

// El que va detrás de 'i' para decidir la «~» (los '\r' se saltan; un salto de línea o el final = 0).
static uint32_t sig_en(const char *t, size_t n, size_t i)
{
    while (i < n && t[i] == '\r') i++;
    if (i >= n || t[i] == '\n') return 0;
    uint8_t k;
    uint32_t c = car_en(t, n, i, &k);
    return k ? c : 0;
}

// --- «Escribir con parecidos» (un .txt) -----------------------------------------------------------------------
// Para cada carácter, hasta dos parecidos, por orden: se usa el primero que sale entero con la distribución sin
// avisar (nunca uno dudoso: ~ ^ ` ´ ¨). En la flash.
struct ParecidoCar {
    uint16_t cp;
    const char *a, *b;
};
static const ParecidoCar PARECIDOS[] = {
    {0x00B0, "\xC2\xBA", "o"},       // grados → ordinal masculino (como escribe mucha gente), o una «o»
    {0x2103, NO_T("\xC2\xBA" "C"), "C"},   // grados Celsius
    {0x2109, NO_T("\xC2\xBA" "F"), "F"},   // grados Fahrenheit
    {0x00BA, "o", nullptr},          {0x00AA, "a", nullptr},
    {0x2018, "'", nullptr},          {0x2019, "'", nullptr},  {0x201A, "'", nullptr},  {0x201B, "'", nullptr},
    {0x2032, "'", nullptr},          {0x00B4, "'", nullptr},
    {0x201C, "\"", nullptr},         {0x201D, "\"", nullptr}, {0x201E, "\"", nullptr}, {0x201F, "\"", nullptr},
    {0x2033, "\"", nullptr},         {0x00AB, "\"", nullptr}, {0x00BB, "\"", nullptr},
    {0x2010, "-", nullptr},          {0x2011, "-", nullptr},  {0x2012, "-", nullptr},  {0x2013, "-", nullptr},
    {0x2014, "-", nullptr},          {0x2015, "-", nullptr},  {0x2212, "-", nullptr},
    {0x2026, "...", nullptr},        {0x2022, "*", nullptr},  {0x00B7, "*", nullptr},
    {0x00A0, " ", nullptr},          {0x2007, " ", nullptr},  {0x2009, " ", nullptr},  {0x202F, " ", nullptr},
    {0x00D7, "x", nullptr},          {0x00F7, "/", nullptr},  {0x00B1, "+-", nullptr},
    {0x2264, "<=", nullptr},         {0x2265, ">=", nullptr}, {0x2260, "!=", nullptr},
    {0x2192, "->", nullptr},         {0x2190, "<-", nullptr}, {0x2194, "<->", nullptr}, {0x21D2, "=>", nullptr},
    {0x00BD, "1/2", nullptr},        {0x00BC, "1/4", nullptr}, {0x00BE, "3/4", nullptr},
    {0x00B9, "1", nullptr},          {0x00B2, "2", nullptr},  {0x00B3, "3", nullptr},
    {0x20AC, NO_T("EUR"), nullptr},        {0x00A3, NO_T("GBP"), nullptr}, {0x00A2, "c", nullptr},  {0x00B5, "u", nullptr},
    {0x2122, NO_T("(TM)"), nullptr},       {0x00A9, NO_T("(C)"), nullptr}, {0x00AE, NO_T("(R)"), nullptr},
};
// Letras latinas con tilde, diéresis… (U+00C0 a U+00FF) → sin ella (para el inglés EE. UU.). nullptr = sin parecido.
static const char *const LATIN1[64] = {
    "A", "A", "A", "A", "A", "A", NO_T("AE"), "C", "E", "E", "E", "E", "I", "I", "I", "I",          // C0-CF
    "D", "N", "O", "O", "O", "O", "O", nullptr, "O", "U", "U", "U", "U", "Y", NO_T("TH"), "ss",     // D0-DF
    "a", "a", "a", "a", "a", "a", NO_T("ae"), "c", "e", "e", "e", "e", "i", "i", "i", "i",          // E0-EF
    "d", "n", "o", "o", "o", "o", "o", nullptr, "o", "u", "u", "u", "u", "y", NO_T("th"), "y",      // F0-FF
};

// Las teclas de 's' (entero) con 'd', en 'out' (hasta 'max'); 0 si algo no sale, sale dudoso o no cabe.
static uint8_t teclas_parecido(const char *s, DistUsb d, TeclaUsb *out, uint8_t max)
{
    uint8_t m = 0;
    while (*s) {
        uint8_t k;
        uint32_t cp = descodificar(s, &k);
        TeclaUsb t[2];
        uint8_t j = 0;
        if (!k || tu_teclas(cp, 0, d, t, &j) != CAR_OK || m + j > max) {
            cripto_borrar(t, sizeof(t));
            return 0;
        }
        for (uint8_t x = 0; x < j; x++) out[m++] = t[x];
        cripto_borrar(t, sizeof(t));
        s += k;
    }
    return m;
}

#define TU_MAX_PARECIDO 12   // teclas de un parecido, como mucho («(TM)» con Mayús: 4…)

const char *tu_parecido(uint32_t cp, DistUsb d)
{
    TeclaUsb t[TU_MAX_PARECIDO];
    const char *r = nullptr;
    for (const ParecidoCar &p : PARECIDOS) {
        if (p.cp != cp) continue;
        if (teclas_parecido(p.a, d, t, TU_MAX_PARECIDO)) r = p.a;
        else if (p.b && teclas_parecido(p.b, d, t, TU_MAX_PARECIDO)) r = p.b;
        cripto_borrar(t, sizeof(t));
        return r;
    }
    if (cp >= 0xC0 && cp <= 0xFF && LATIN1[cp - 0xC0] && teclas_parecido(LATIN1[cp - 0xC0], d, t, TU_MAX_PARECIDO))
        r = LATIN1[cp - 0xC0];
    cripto_borrar(t, sizeof(t));
    return r;
}

void tu_txt_medir(const char *txt, size_t n, DistUsb d, InfoTxt &o, bool parecidos)
{
    o = InfoTxt();
    uint32_t linea = 1;
    for (size_t i = 0; txt && i < n;) {
        char c = txt[i];
        if (c == '\r') {
            i++;
            continue;
        }
        o.caracteres++;
        if (c == '\n') {
            o.lineas++;
            o.teclas++;
            linea++;
            i++;
            continue;
        }
        if (c == '\t') {   // la tecla Tab (6.5: el aviso ya pide un editor de texto)
            o.tabs++;
            o.teclas++;
            i++;
            continue;
        }
        uint8_t k;
        uint32_t cp = car_en(txt, n, i, &k);
        if (!k) {
            if (!o.imposibles++) {
                o.linea_imposible = linea;
                o.primer_imposible = 0xFFFD;
            }
            i++;
            continue;
        }
        TeclaUsb t[2];
        uint8_t m = 0;
        ResCar r = tu_teclas(cp, sig_en(txt, n, i + k), d, t, &m);
        cripto_borrar(t, sizeof(t));
        if (r == CAR_NO) {
            const char *alt = tu_parecido(cp, d);
            if (alt && !o.con_parecido++) o.primer_parecido = cp;
            if (alt && parecidos) {
                TeclaUsb tp[TU_MAX_PARECIDO];
                o.cambiados++;
                o.teclas += teclas_parecido(alt, d, tp, TU_MAX_PARECIDO);
                cripto_borrar(tp, sizeof(tp));
            } else if (!o.imposibles++) {
                o.linea_imposible = linea;
                o.primer_imposible = cp;
            }
        }
        if (r == CAR_DUDOSO) o.dudosos++;
        o.teclas += m;
        i += k;
    }
}

uint32_t tu_txt_ms(uint32_t teclas, VelUsb v, bool natural)
{
    // Cada tecla: pulsarla (una pausa corta, dos si lleva Mayús o AltGr: se cuenta 1,5) y la pausa hasta la
    // siguiente (con el ritmo natural, de media la mitad más).
    uint64_t t = (uint64_t)tu_pausa_tecla(v) * 3 / 2 + (natural ? tu_pausa_entre(v) * 3 / 2 : tu_pausa_entre(v));
    uint64_t ms = (uint64_t)teclas * t;
    return ms > 0xFFFFFFFFull ? 0xFFFFFFFFu : (uint32_t)ms;
}

// Añade a 'p' (con sitio para TU_TXT_TROZO teclas) caracteres desde '*pos' mientras quepan.
static uint32_t txt_anadir(PlanUsb &p, const char *txt, size_t n, size_t *pos, DistUsb d, bool parecidos)
{
    uint32_t antes = p.n;
    size_t i = *pos;
    while (i < n && p.n + 2 <= TU_TXT_TROZO) {
        char c = txt[i];
        if (c == '\r') {
            i++;
            continue;
        }
        if (c == '\n') {
            p.teclas[p.n++] = {TU_INTRO_TXT, HIDT_INTRO};
            p.caracteres++;
            i++;
            continue;
        }
        if (c == '\t') {
            p.teclas[p.n++] = {0, HIDT_TAB};
            p.caracteres++;
            i++;
            continue;
        }
        uint8_t k;
        uint32_t cp = car_en(txt, n, i, &k);
        // Lo que no sale (o un byte que no es UTF-8, que no debería llegar: el texto se sanea al cargarlo) se salta
        // sin pulsar nada: tu_txt_medir ya lo contó y se avisó antes («Escribir el resto»). No va a p.imposibles:
        // tu_empezar no empezaría (eso es para las contraseñas, que nunca se escriben a medias).
        if (!k) {
            i++;
            continue;
        }
        TeclaUsb t[2];
        uint8_t m = 0;
        ResCar r = tu_teclas(cp, sig_en(txt, n, i + k), d, t, &m);
        if (r == CAR_NO && parecidos) {   // «Escribir con parecidos»: el parecido, si tiene (si no, se salta)
            const char *alt = tu_parecido(cp, d);
            TeclaUsb tp[TU_MAX_PARECIDO];
            uint8_t mp = alt ? teclas_parecido(alt, d, tp, TU_MAX_PARECIDO) : 0;
            if (p.n + mp > TU_TXT_TROZO) {   // no cabe en este trozo: va en el siguiente
                cripto_borrar(tp, sizeof(tp));
                break;
            }
            for (uint8_t j = 0; j < mp; j++) p.teclas[p.n++] = tp[j];
            cripto_borrar(tp, sizeof(tp));
        }
        if (r == CAR_DUDOSO) p.dudosos++;
        for (uint8_t j = 0; j < m; j++) p.teclas[p.n++] = t[j];
        cripto_borrar(t, sizeof(t));
        p.caracteres++;
        i += k;
    }
    *pos = i;
    return p.n - antes;
}

bool tu_planear_txt(PlanUsb &p, const char *txt, size_t n, size_t *pos, DistUsb d, bool parecidos)
{
    tu_soltar_plan(p);
    if (!txt || !pos || *pos >= n) return false;
    p.teclas = (TeclaUsb *)mem_reservar(TU_TXT_TROZO * sizeof(TeclaUsb));
    if (!p.teclas) return false;
    memset(p.teclas, 0, TU_TXT_TROZO * sizeof(TeclaUsb));
    while (*pos < n && p.n == 0) txt_anadir(p, txt, n, pos, d, parecidos);   // (un trozo solo de '\r' no tiene teclas)
    if (p.n == 0) {
        tu_soltar_plan(p);
        return false;
    }
    return true;
}

uint32_t tu_rellenar_txt(EscritorUsb &e, const char *txt, size_t n, size_t *pos, DistUsb d, bool parecidos)
{
    if (!tu_activo(e) || !e.plan.teclas || !txt || !pos || *pos >= n) return 0;
    uint32_t quedan = e.plan.n > e.i ? e.plan.n - e.i : 0;
    if (quedan >= TU_TXT_TROZO / 4) return 0;
    // Las que faltan, al principio; el resto del búfer, a cero (las ya escritas ya lo estaban).
    memmove(e.plan.teclas, e.plan.teclas + e.i, quedan * sizeof(TeclaUsb));
    memset(e.plan.teclas + quedan, 0, (TU_TXT_TROZO - quedan) * sizeof(TeclaUsb));
    e.plan.n = (uint16_t)quedan;
    e.plan.caracteres = 0;
    e.i = 0;
    return txt_anadir(e.plan, txt, n, pos, d, parecidos);
}
