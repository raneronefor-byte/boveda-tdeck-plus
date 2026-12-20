// teclado_raton.cpp — Ver teclado_raton.h. Sin Arduino ni LVGL (se prueba en la Raspberry Pi).
#include "teclado_raton.h"

static const uint8_t CODIGO[TT_N] = {
    0x28, 0x2A, 0x2B, 0x29, 0x4C,   // Intro, Retroceso, Tab, Esc, Supr
    0x50, 0x4F, 0x52, 0x51,         // ← → ↑ ↓
    0x4A, 0x4D, 0x4B, 0x4E,         // Inicio, Fin, Re Pág, Av Pág
    0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F, 0x40, 0x41, 0x42, 0x43, 0x44, 0x45,   // F1 a F12
};
static const uint8_t MOD_HID[TRM_N] = {HIDM_CTRL, HIDM_ALT, HIDM_MAYUS, HIDM_WIN};

uint8_t tr_codigo(TeclaTr t) { return t < TT_N ? CODIGO[t] : 0; }

void tr_reiniciar(TecladoRaton &t, DistUsb d, uint8_t vel)
{
    t = TecladoRaton();
    t.dist = d;
    t.vel = vel > 2 ? 2 : vel;
}

uint8_t tr_mods_hid(const TecladoRaton &t)
{
    uint8_t m = 0;
    for (int i = 0; i < TRM_N; i++)
        if (t.mods & (1 << i)) m |= MOD_HID[i];
    return m;
}

bool tr_mod_activo(const TecladoRaton &t, ModTr m) { return m < TRM_N && (t.mods & (1 << m)); }

// Algo falló a mitad: se intenta dejarlo todo suelto (por si el ordenador sí recogió la tecla pulsada).
static ResTr fallo(TecladoRaton &t, const SalidaHid &s)
{
    s.teclado(s.ctx, 0, 0);
    s.raton(s.ctx, 0, 0, 0, 0, 0);
    t.botones = 0;
    t.mods_clic = 0;
    return TR_FALLO;
}

// Pulsa y suelta una tecla con sus modificadores: [mod] → [mod+tecla] → [mod] → [nada]. Todo seguido: nunca se
// queda pulsada (el ordenador la repetiría).
static bool pulsar(const SalidaHid &s, uint8_t mod, uint8_t tecla)
{
    bool ok = true;
    if (mod) ok = s.teclado(s.ctx, mod, 0);
    if (ok) ok = s.teclado(s.ctx, mod, tecla);
    if (ok && mod) ok = s.teclado(s.ctx, mod, 0);
    bool suelta = false;   // soltar siempre, aunque algo haya fallado (hasta 3 intentos)
    for (int i = 0; i < 3 && !suelta; i++) suelta = s.teclado(s.ctx, 0, 0);
    return ok && suelta;
}

ResTr tr_tocar_mod(TecladoRaton &t, ModTr m, const SalidaHid &s)
{
    if (m >= TRM_N) return TR_OK;
    uint8_t bit = (uint8_t)(1 << m);
    if (!(t.mods & bit)) {
        t.mods |= bit;
        return TR_OK;
    }
    t.mods &= (uint8_t)~bit;
    if (m != TRM_WIN) return TR_OK;
    // Windows dos veces: la tecla de Windows sola (abre el menú Inicio).
    if (!s.conectado(s.ctx)) return TR_SIN_ORDENADOR;
    bool ok = s.teclado(s.ctx, HIDM_WIN, 0);
    bool suelta = false;
    for (int i = 0; i < 3 && !suelta; i++) suelta = s.teclado(s.ctx, 0, 0);
    return (ok && suelta) ? TR_OK : fallo(t, s);
}

// La mayúscula de una letra (también las de Latin-1: á → Á, ñ → Ñ), o 0 si no es una minúscula.
static uint32_t mayuscula(uint32_t cp)
{
    if (cp >= 'a' && cp <= 'z') return cp - 32;
    if (cp >= 0xE0 && cp <= 0xFE && cp != 0xF7) return cp - 32;
    return 0;
}

ResTr tr_caracter(TecladoRaton &t, uint32_t cp, const SalidaHid &s)
{
    if (!s.conectado(s.ctx)) return TR_SIN_ORDENADOR;
    uint8_t mods = tr_mods_hid(t);
    // Mayús de la pantalla con una letra: la letra en mayúscula (así sale también con tilde: Á, Ñ).
    if (mods & HIDM_MAYUS) {
        uint32_t m = mayuscula(cp);
        if (m) {
            cp = m;
            mods &= (uint8_t)~HIDM_MAYUS;
        }
    }
    TeclaUsb k[2];
    uint8_t n = 0;
    if (tu_teclas(cp, 0, t.dist, k, &n) == CAR_NO || n == 0) return TR_NO_SALE;
    t.mods = 0;   // (se gastan con esta tecla)
    // Con una sola tecla, los modificadores de la pantalla van con ella (Ctrl+C); con dos (tecla muerta + letra, o
    // + espacio) no tendría sentido: se escribe el carácter tal cual.
    if (n == 1) return pulsar(s, (uint8_t)(k[0].mod | mods), k[0].tecla) ? TR_OK : fallo(t, s);
    for (uint8_t i = 0; i < n; i++)
        if (!pulsar(s, k[i].mod, k[i].tecla)) return fallo(t, s);
    return TR_OK;
}

ResTr tr_especial(TecladoRaton &t, TeclaTr k, const SalidaHid &s)
{
    if (k >= TT_N) return TR_OK;
    if (!s.conectado(s.ctx)) return TR_SIN_ORDENADOR;
    uint8_t mods = tr_mods_hid(t);
    t.mods = 0;
    return pulsar(s, mods, CODIGO[k]) ? TR_OK : fallo(t, s);
}

int32_t tr_pixeles(int32_t pulsos, uint8_t vel)
{
    static const int32_t BASE[3] = {2, 3, 4}, ACEL[3] = {1, 2, 3}, TOPE[3] = {12, 20, 30};
    if (vel > 2) vel = 2;
    int32_t a = pulsos < 0 ? -pulsos : pulsos;
    if (a > 1000) a = 1000;   // (nunca llegan tantos en una lectura: solo para no desbordar)
    int32_t extra = a * ACEL[vel];
    if (extra > TOPE[vel]) extra = TOPE[vel];
    int32_t px = a * (BASE[vel] + extra);
    return pulsos < 0 ? -px : px;
}

int32_t tr_pulsos_rueda(uint8_t vel)
{
    static const int32_t P[3] = {4, 3, 2};
    return P[vel > 2 ? 2 : vel];
}

static int8_t trozo(int32_t &v)
{
    int32_t c = v > 127 ? 127 : (v < -127 ? -127 : v);
    v -= c;
    return (int8_t)c;
}

ResTr tr_mover(TecladoRaton &t, int32_t dx, int32_t dy, const SalidaHid &s)
{
    if (!dx && !dy) return TR_OK;
    if (!s.conectado(s.ctx)) return TR_SIN_ORDENADOR;
    if (t.desplazar) {
        int32_t paso = tr_pulsos_rueda(t.vel);
        int32_t v = t.resto_v - dy, h = t.resto_h + dx;   // la bola hacia arriba = la página hacia arriba
        int32_t rueda = v / paso, lado = h / paso;
        t.resto_v = (int16_t)(v - rueda * paso);
        t.resto_h = (int16_t)(h - lado * paso);
        for (int i = 0; i < 64 && (rueda || lado); i++) {
            int8_t r = trozo(rueda), l = trozo(lado);
            if (!s.raton(s.ctx, t.botones, 0, 0, r, l)) return fallo(t, s);
        }
        return TR_OK;
    }
    int32_t x = tr_pixeles(dx, t.vel), y = tr_pixeles(dy, t.vel);
    for (int i = 0; i < 64 && (x || y); i++) {
        int8_t a = trozo(x), b = trozo(y);
        if (!s.raton(s.ctx, t.botones, a, b, 0, 0)) return fallo(t, s);
    }
    return TR_OK;
}

ResTr tr_boton(TecladoRaton &t, bool abajo, const SalidaHid &s)
{
    if (!s.conectado(s.ctx)) {
        t.botones = 0;
        t.mods_clic = 0;
        return TR_SIN_ORDENADOR;
    }
    if (abajo) {
        if (t.botones) return TR_OK;   // (ya estaba pulsado)
        uint8_t mods = tr_mods_hid(t);
        t.mods = 0;
        if (mods) {   // Ctrl+clic, Mayús+clic…: los modificadores, pulsados mientras dura el clic
            if (!s.teclado(s.ctx, mods, 0)) return fallo(t, s);
            t.mods_clic = mods;
        }
        t.botones = t.clic_derecho ? HIDB_DER : HIDB_IZQ;
        return s.raton(s.ctx, t.botones, 0, 0, 0, 0) ? TR_OK : fallo(t, s);
    }
    if (!t.botones) return TR_OK;
    t.botones = 0;
    t.clic_derecho = false;   // (solo vale para un clic)
    bool ok = s.raton(s.ctx, 0, 0, 0, 0, 0);
    if (t.mods_clic) {
        ok = s.teclado(s.ctx, 0, 0) && ok;
        t.mods_clic = 0;
    }
    return ok ? TR_OK : fallo(t, s);
}

void tr_poner_clic_derecho(TecladoRaton &t, bool si) { t.clic_derecho = si; }

void tr_poner_desplazar(TecladoRaton &t, bool si)
{
    t.desplazar = si;
    t.resto_v = t.resto_h = 0;
}

void tr_soltar_todo(TecladoRaton &t, const SalidaHid &s)
{
    if (s.conectado(s.ctx)) {
        for (int i = 0; i < 3 && !s.teclado(s.ctx, 0, 0); i++) {}
        for (int i = 0; i < 3 && !s.raton(s.ctx, 0, 0, 0, 0, 0); i++) {}
    }
    t.mods = 0;
    t.botones = 0;
    t.mods_clic = 0;
    t.clic_derecho = false;
    t.resto_v = t.resto_h = 0;
}
