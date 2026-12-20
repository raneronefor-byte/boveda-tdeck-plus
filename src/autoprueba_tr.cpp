// autoprueba_tr.cpp — Pruebas de la lógica de «Teclado y ratón» (V6) con un ordenador de mentira. Las mismas en la
// Raspberry Pi (pruebas/prueba_teclado_raton.sh) y en el T-Deck (Diagnóstico → «Teclado y ratón» y «Probarlo
// todo»). Nunca escriben en un ordenador de verdad.
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "autoprueba.h"
#include "memoria.h"
#include "mentira_hid.h"
#include "teclado_raton.h"
#include "textos.h"

// --- El ordenador de mentira ----------------------------------------------------------------------------------
static MentiraHid *s_mh = nullptr;

static bool mh_conectado(void *) { return s_mh && s_mh->conectado; }

static bool mh_apuntar(const InformeHid &i)
{
    MentiraHid *m = s_mh;
    if (!m || !m->conectado) return false;
    m->total++;
    if (m->fallar_desde && m->total >= m->fallar_desde) return false;
    if (m->n < MH_MAX) m->inf[m->n++] = i;
    return true;
}

static bool mh_teclado(void *, uint8_t mod, uint8_t tecla)
{
    InformeHid i;
    memset(&i, 0, sizeof(i));
    i.mod = mod;
    i.tecla = tecla;
    return mh_apuntar(i);
}

static bool mh_raton(void *, uint8_t botones, int8_t dx, int8_t dy, int8_t rueda, int8_t lado)
{
    InformeHid i;
    memset(&i, 0, sizeof(i));
    i.raton = 1;
    i.botones = botones;
    i.dx = dx;
    i.dy = dy;
    i.rueda = rueda;
    i.lado = lado;
    return mh_apuntar(i);
}

// (En la flash: las funciones hablan con el de ahora, s_mh. En la RAM interna fija solo queda ese puntero.)
static const SalidaHid MH_SAL = {nullptr, mh_conectado, mh_teclado, mh_raton};

MentiraHid *mh_nueva()
{
    if (!s_mh) s_mh = (MentiraHid *)mem_reservar(sizeof(MentiraHid));
    if (!s_mh) return nullptr;
    memset(s_mh, 0, sizeof(MentiraHid));
    s_mh->conectado = true;
    return s_mh;
}

void mh_soltar()
{
    mem_liberar(s_mh);
    s_mh = nullptr;
}

MentiraHid *mh() { return s_mh; }
const SalidaHid &mh_salida() { return MH_SAL; }

void mh_vaciar()
{
    if (!s_mh) return;
    s_mh->n = 0;
    s_mh->total = 0;
    s_mh->fallar_desde = 0;
}

uint16_t mh_pulsadas(TeclaUsb *out, uint16_t max, uint16_t desde)
{
    uint16_t k = 0;
    uint8_t ult = 0;
    if (!s_mh) return 0;
    for (uint16_t i = desde; i < s_mh->n; i++) {
        const InformeHid &f = s_mh->inf[i];
        if (f.raton) continue;
        if (f.tecla && f.tecla != ult && k < max) out[k++] = TeclaUsb{f.mod, f.tecla};
        ult = f.tecla;
    }
    return k;
}

static bool ultimo(bool raton, InformeHid *out)
{
    if (!s_mh) return false;
    for (int i = (int)s_mh->n - 1; i >= 0; i--)
        if ((s_mh->inf[i].raton != 0) == raton) {
            *out = s_mh->inf[i];
            return true;
        }
    return false;
}
bool mh_ultimo_teclado(InformeHid *out) { return ultimo(false, out); }
bool mh_ultimo_raton(InformeHid *out) { return ultimo(true, out); }

bool mh_algo_pulsado()
{
    InformeHid t, r;
    if (mh_ultimo_teclado(&t) && (t.mod || t.tecla)) return true;
    if (mh_ultimo_raton(&r) && r.botones) return true;
    return false;
}

// --- Las pruebas ------------------------------------------------------------------------------------------------
namespace {

__attribute__((format(printf, 3, 4))) bool mal(char *d, size_t n, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(d, n, fmt, ap);
    va_end(ap);
    mh_soltar();
    return false;
}

bool empezar(TecladoRaton &t, DistUsb dist, char *d, size_t n)
{
    if (!mh_nueva()) {
        snprintf(d, n, "%s", TXT(TR_SIN_MEMORIA_PRUEBA));
        return false;
    }
    tr_reiniciar(t, dist, 1);
    return true;
}

// ¿Las teclas pulsadas desde 'desde' son las de 'esp'? (y al final, nada pulsado)
bool comprobar(const TeclaUsb *esp, uint16_t k, uint16_t desde, const char *que, char *d, size_t n)
{
    TeclaUsb p[64];
    uint16_t m = mh_pulsadas(p, 64, desde);
    if (m != k) return mal(d, n, TXT(TR_TECLAS_N_DEBIAN_SER), que, (unsigned)m, (unsigned)k);
    for (uint16_t i = 0; i < k; i++)
        if (p[i].mod != esp[i].mod || p[i].tecla != esp[i].tecla)
            return mal(d, n, TXT(TR_TECLA_ES_DEBIA_SER), que, (unsigned)i + 1, p[i].mod, p[i].tecla, esp[i].mod,
                       esp[i].tecla);
    if (mh_algo_pulsado()) return mal(d, n, TXT(TR_QUEDO_ALGO_PULSADO), que);
    return true;
}

// 1. Letras y signos: lo mismo que «Escribir por USB» (tu_teclas), con las dos distribuciones.
bool t_letras(char *d, size_t n)
{
    static const uint32_t CARS[] = {'a', 'Z', '5', ' ', '@', '?', 0xF1, 0xE1, 0xDC, 0xBF, 0x20AC, 0xBA, '~'};
    TecladoRaton t;
    for (int dist = 0; dist < 2; dist++) {
        if (!empezar(t, (DistUsb)dist, d, n)) return false;
        for (uint32_t cp : CARS) {
            TeclaUsb k[2];
            uint8_t nk = 0;
            bool sale = tu_teclas(cp, 0, (DistUsb)dist, k, &nk) != CAR_NO && nk > 0;
            uint16_t desde = mh()->n;
            ResTr r = tr_caracter(t, cp, mh_salida());
            if (!sale) {
                if (r != TR_NO_SALE || mh()->n != desde) return mal(d, n, TXT(TR_NO_SALE_Y_ENVIO), (unsigned)cp);
                continue;
            }
            char que[24];
            snprintf(que, sizeof(que), "U+%04X", (unsigned)cp);
            if (r != TR_OK) return mal(d, n, TXT(TR_NO_SE_ENVIO), que);
            if (!comprobar(k, nk, desde, que, d, n)) return false;
        }
    }
    mh_soltar();
    snprintf(d, n, "%s", TXT(TR_LETRAS_BIEN));
    return true;
}

// 2. Las teclas especiales, también Intro (aquí sí, si lo pulsa quien usa el T-Deck).
bool t_especiales(char *d, size_t n)
{
    static const uint8_t ESP[TT_N] = {0x28, 0x2A, 0x2B, 0x29, 0x4C, 0x50, 0x4F, 0x52, 0x51, 0x4A, 0x4D, 0x4B, 0x4E,
                                      0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F, 0x40, 0x41, 0x42, 0x43, 0x44, 0x45};
    TecladoRaton t;
    if (!empezar(t, DIST_ES, d, n)) return false;
    for (int k = 0; k < TT_N; k++) {
        uint16_t desde = mh()->n;
        if (tr_codigo((TeclaTr)k) != ESP[k]) return mal(d, n, TXT(TR_CODIGO_MAL), k, tr_codigo((TeclaTr)k), ESP[k]);
        if (tr_especial(t, (TeclaTr)k, mh_salida()) != TR_OK) return mal(d, n, TXT(TR_NO_SE_ENVIO), NO_T("TT"));
        TeclaUsb e = {0, ESP[k]};
        if (!comprobar(&e, 1, desde, NO_T("TT"), d, n)) return false;
    }
    mh_soltar();
    snprintf(d, n, TXT(TR_ESPECIALES_BIEN), (unsigned)TT_N);
    return true;
}

// 3. Ctrl, Alt, Mayús y Windows: para la siguiente tecla; otro toque los quita; Windows dos veces = Windows sola.
bool t_modificadores(char *d, size_t n)
{
    TecladoRaton t;
    if (!empezar(t, DIST_ES, d, n)) return false;
    const SalidaHid &s = mh_salida();
    // Ctrl + c, y la siguiente c ya sin Ctrl.
    tr_tocar_mod(t, TRM_CTRL, s);
    if (!tr_mod_activo(t, TRM_CTRL)) return mal(d, n, "%s", TXT(TR_CTRL_NO_SE_PUSO));
    tr_caracter(t, 'c', s);
    tr_caracter(t, 'c', s);
    TeclaUsb e1[2] = {{HIDM_CTRL, 0x06}, {0, 0x06}};
    if (!comprobar(e1, 2, 0, NO_T("Ctrl+C"), d, n)) return false;
    // Ctrl tocado dos veces: quitado (no se envía nada).
    mh_vaciar();
    tr_tocar_mod(t, TRM_CTRL, s);
    tr_tocar_mod(t, TRM_CTRL, s);
    if (t.mods || mh()->n) return mal(d, n, "%s", TXT(TR_CTRL_NO_SE_QUITO));
    // Ctrl + Alt + Supr.
    tr_tocar_mod(t, TRM_CTRL, s);
    tr_tocar_mod(t, TRM_ALT, s);
    tr_especial(t, TT_SUPR, s);
    TeclaUsb e2 = {HIDM_CTRL | HIDM_ALT, 0x4C};
    if (!comprobar(&e2, 1, 0, NO_T("Ctrl+Alt+Supr/Del"), d, n)) return false;
    // Mayús + á = Á (tecla muerta + Mayús+a), y Mayús + 1 = Mayús+1.
    mh_vaciar();
    tr_tocar_mod(t, TRM_MAYUS, s);
    tr_caracter(t, 0xE1, s);
    tr_tocar_mod(t, TRM_MAYUS, s);
    tr_caracter(t, '1', s);
    TeclaUsb e3[3] = {{0, 0x34}, {HIDM_MAYUS, 0x04}, {HIDM_MAYUS, 0x1E}};
    if (!comprobar(e3, 3, 0, NO_T("Mayús/Shift"), d, n)) return false;
    // Ctrl + ñ: una tecla (Ctrl+ñ); Ctrl + é (dos teclas): sin Ctrl, y Ctrl ya gastado.
    mh_vaciar();
    tr_tocar_mod(t, TRM_CTRL, s);
    tr_caracter(t, 0xE9, s);
    TeclaUsb e4[2] = {{0, 0x34}, {0, 0x08}};
    if (!comprobar(e4, 2, 0, NO_T("Ctrl+é"), d, n)) return false;
    if (t.mods) return mal(d, n, "%s", TXT(TR_CTRL_NO_SE_GASTO));
    // Windows dos veces: la tecla de Windows sola.
    mh_vaciar();
    tr_tocar_mod(t, TRM_WIN, s);
    if (mh()->n) return mal(d, n, "%s", TXT(TR_WIN_ENVIO_ANTES));
    tr_tocar_mod(t, TRM_WIN, s);
    InformeHid u;
    if (mh()->n < 2 || mh()->inf[0].mod != HIDM_WIN || mh()->inf[0].tecla != 0 || !mh_ultimo_teclado(&u) || u.mod ||
        t.mods)
        return mal(d, n, "%s", TXT(TR_WIN_SOLA_MAL));
    mh_soltar();
    snprintf(d, n, "%s", TXT(TR_MODIFICADORES_BIEN));
    return true;
}

// 4. Mover: con aceleración, según la velocidad, y partido en informes de ±127 como mucho.
bool t_mover(char *d, size_t n)
{
    for (uint8_t v = 0; v < 3; v++) {
        int32_t ant = 0;
        for (int32_t p = 1; p <= 12; p++) {
            int32_t px = tr_pixeles(p, v);
            if (px <= 0 || tr_pixeles(-p, v) != -px) return mal(d, n, TXT(TR_PIXELES_MAL), (int)p, (int)v);
            if (p > 1 && px * (p - 1) < ant * p) return mal(d, n, TXT(TR_SIN_ACELERACION), (int)p, (int)v);
            ant = px;
        }
        if (tr_pixeles(12, v) <= 12 * tr_pixeles(1, v)) return mal(d, n, TXT(TR_SIN_ACELERACION), 12, (int)v);
        if (v && tr_pixeles(4, v) <= tr_pixeles(4, v - 1)) return mal(d, n, TXT(TR_VELOCIDAD_MAL), (int)v);
    }
    TecladoRaton t;
    if (!empezar(t, DIST_ES, d, n)) return false;
    int32_t pulsos = 40;   // muchos de golpe: más de 127 píxeles
    int32_t esperado = tr_pixeles(pulsos, 1);
    if (tr_mover(t, pulsos, -pulsos, mh_salida()) != TR_OK) return mal(d, n, TXT(TR_NO_SE_ENVIO), "x/y");
    int32_t sx = 0, sy = 0;
    for (uint16_t i = 0; i < mh()->n; i++) {
        const InformeHid &f = mh()->inf[i];
        if (!f.raton || f.botones || f.rueda || f.lado) return mal(d, n, "%s", TXT(TR_INFORME_RATON_RARO));
        sx += f.dx;
        sy += f.dy;
    }
    if (sx != esperado || sy != -esperado || mh()->n < 2)
        return mal(d, n, TXT(TR_SUMA_MAL), (int)sx, (int)sy, (int)esperado, (int)esperado, (unsigned)mh()->n);
    mh_soltar();
    snprintf(d, n, TXT(TR_MOVER_BIEN), (int)tr_pixeles(1, 1), (int)tr_pixeles(5, 1));
    return true;
}

// 5. Clic, arrastrar, clic derecho y Ctrl+clic.
bool t_clic(char *d, size_t n)
{
    TecladoRaton t;
    if (!empezar(t, DIST_ES, d, n)) return false;
    const SalidaHid &s = mh_salida();
    InformeHid r;
    tr_boton(t, true, s);
    if (!mh_ultimo_raton(&r) || r.botones != HIDB_IZQ) return mal(d, n, "%s", TXT(TR_CLIC_MAL));
    tr_mover(t, 3, 0, s);   // arrastrar: se mueve con el botón pulsado
    if (!mh_ultimo_raton(&r) || r.botones != HIDB_IZQ || r.dx <= 0) return mal(d, n, "%s", TXT(TR_ARRASTRAR_MAL));
    tr_boton(t, false, s);
    if (!mh_ultimo_raton(&r) || r.botones) return mal(d, n, "%s", TXT(TR_CLIC_NO_SE_SOLTO));
    // Clic derecho: solo para un clic.
    tr_poner_clic_derecho(t, true);
    tr_boton(t, true, s);
    if (!mh_ultimo_raton(&r) || r.botones != HIDB_DER) return mal(d, n, "%s", TXT(TR_CLIC_DERECHO_MAL));
    tr_boton(t, false, s);
    tr_boton(t, true, s);
    if (!mh_ultimo_raton(&r) || r.botones != HIDB_IZQ) return mal(d, n, "%s", TXT(TR_CLIC_DERECHO_SIGUE));
    tr_boton(t, false, s);
    // Ctrl + clic: Ctrl pulsado durante el clic y suelto después.
    mh_vaciar();
    tr_tocar_mod(t, TRM_CTRL, s);
    tr_boton(t, true, s);
    tr_boton(t, false, s);
    const InformeHid *f = mh()->inf;
    if (mh()->n != 4 || f[0].raton || f[0].mod != HIDM_CTRL || !f[1].raton || f[1].botones != HIDB_IZQ ||
        !f[2].raton || f[2].botones || f[3].raton || f[3].mod || t.mods)
        return mal(d, n, "%s", TXT(TR_CTRL_CLIC_MAL));
    mh_soltar();
    snprintf(d, n, "%s", TXT(TR_CLIC_BIEN));
    return true;
}

// 6. Desplazar: la bola mueve la página (rueda y a los lados), sin mover la flecha.
bool t_desplazar(char *d, size_t n)
{
    TecladoRaton t;
    if (!empezar(t, DIST_ES, d, n)) return false;
    const SalidaHid &s = mh_salida();
    tr_poner_desplazar(t, true);
    int32_t paso = tr_pulsos_rueda(t.vel);
    tr_mover(t, 0, -2 * paso, s);   // la bola hacia arriba: dos pasos de rueda hacia arriba
    tr_mover(t, paso, 0, s);        // a la derecha: un paso a la derecha
    for (int i = 0; i < paso; i++) tr_mover(t, 0, 1, s);   // de uno en uno: los restos se suman
    int32_t rueda = 0, lado = 0;
    for (uint16_t i = 0; i < mh()->n; i++) {
        const InformeHid &f = mh()->inf[i];
        if (!f.raton || f.dx || f.dy) return mal(d, n, "%s", TXT(TR_DESPLAZAR_MOVIO));
        rueda += f.rueda;
        lado += f.lado;
    }
    if (rueda != 1 || lado != 1) return mal(d, n, TXT(TR_DESPLAZAR_MAL), (int)rueda, (int)lado);
    tr_poner_desplazar(t, false);
    mh_vaciar();
    tr_mover(t, 0, -2 * paso, s);
    InformeHid r;
    if (!mh_ultimo_raton(&r) || r.rueda || r.dy >= 0) return mal(d, n, "%s", TXT(TR_DESPLAZAR_NO_SE_QUITO));
    mh_soltar();
    snprintf(d, n, TXT(TR_DESPLAZAR_BIEN), (int)paso);
    return true;
}

// 7. Soltar todo; sin ordenador no se envía nada; si deja de responder, se intenta soltar.
bool t_soltar(char *d, size_t n)
{
    TecladoRaton t;
    if (!empezar(t, DIST_ES, d, n)) return false;
    const SalidaHid &s = mh_salida();
    tr_tocar_mod(t, TRM_CTRL, s);
    tr_poner_clic_derecho(t, true);
    tr_boton(t, true, s);   // (con Ctrl: Ctrl pulsado y el botón derecho abajo)
    if (!mh_algo_pulsado()) return mal(d, n, "%s", TXT(TR_NADA_PULSADO_ANTES));
    tr_soltar_todo(t, s);
    if (mh_algo_pulsado() || t.mods || t.botones || t.clic_derecho) return mal(d, n, "%s", TXT(TR_NO_SOLTO_TODO));
    // Sin ordenador: nada.
    mh()->conectado = false;
    mh_vaciar();
    if (tr_caracter(t, 'a', s) != TR_SIN_ORDENADOR || tr_especial(t, TT_INTRO, s) != TR_SIN_ORDENADOR ||
        tr_mover(t, 5, 5, s) != TR_SIN_ORDENADOR || mh()->total)
        return mal(d, n, "%s", TXT(TR_SIN_ORDENADOR_ENVIO));
    // Deja de recoger a mitad de una tecla: TR_FALLO.
    mh()->conectado = true;
    mh()->fallar_desde = 2;
    tr_tocar_mod(t, TRM_CTRL, s);
    if (tr_caracter(t, 'v', s) != TR_FALLO) return mal(d, n, "%s", TXT(TR_FALLO_NO_DICHO));
    mh_soltar();
    snprintf(d, n, "%s", TXT(TR_SOLTAR_BIEN));
    return true;
}

}  // namespace

const Prueba PRUEBAS_TR[] = {
    {TX_TR_P_LETRAS, 0, t_letras},
    {TX_TR_P_ESPECIALES, 0, t_especiales},
    {TX_TR_P_MODIFICADORES, 0, t_modificadores},
    {TX_TR_P_MOVER, 0, t_mover},
    {TX_TR_P_CLIC, 0, t_clic},
    {TX_TR_P_DESPLAZAR, 0, t_desplazar},
    {TX_TR_P_SOLTAR, 0, t_soltar},
};
const size_t N_PRUEBAS_TR = sizeof(PRUEBAS_TR) / sizeof(PRUEBAS_TR[0]);
