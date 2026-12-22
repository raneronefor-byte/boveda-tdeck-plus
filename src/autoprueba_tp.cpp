// autoprueba_tp.cpp — Pruebas del teclado en pantalla: que cada
// tecla escriba el carácter correcto (también ñ y tildes), que Retroceso borre el carácter entero, las capas, Intro,
// ✓ y cerrar sin perder lo escrito, sin «burbuja» en las contraseñas, y que funcione en TODOS los campos del
// programa (cada uno con su icono, y al abrir el teclado sube por encima de él y al cerrarlo todo vuelve a su sitio).
// Se escribe en campos de PRUEBA, en una pantalla de prueba que no se ve y se borra al terminar: los campos de verdad
// solo se abren y se cierran, sin tocar lo que tienen escrito.
// Se ejecutan en Diagnóstico (y «Probarlo todo») y también en la Raspberry Pi, con LVGL de verdad
// (pruebas/prueba_teclado_pantalla.sh).
#include <lvgl.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "autoprueba.h"
#include "borde.h"
#include "entrada.h"
#include "textos.h"
#include "ui_interno.h"
#include "utf8.h"

namespace {

__attribute__((format(printf, 3, 4))) bool mal(char *d, size_t n, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(d, n, fmt, ap);
    va_end(ap);
    return false;
}

// --- La pantalla de prueba (no se muestra): un cuerpo con scroll como el de las pantallas de verdad, un hueco
// alto arriba (así los campos quedan donde los taparía el teclado) y tres campos hechos con crear_campo.
struct Banco {
    lv_obj_t *scr = nullptr, *c = nullptr, *hueco = nullptr, *una = nullptr, *pwd = nullptr, *varias = nullptr;
    lv_group_t *g = nullptr;
};

bool banco_crear(Banco &b)
{
    tp_cerrar();
    b.scr = lv_obj_create(nullptr);
    b.g = lv_group_create();
    b.c = lv_obj_create(b.scr);
    lv_obj_remove_style_all(b.c);
    lv_obj_set_size(b.c, 320, 200);
    lv_obj_set_pos(b.c, 0, 40);
    lv_obj_set_flex_flow(b.c, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_hor(b.c, 10, 0);
    lv_obj_set_style_pad_top(b.c, 6, 0);
    lv_obj_set_style_pad_bottom(b.c, 12, 0);
    lv_obj_set_style_pad_row(b.c, 6, 0);
    lv_obj_set_scroll_dir(b.c, LV_DIR_VER);
    b.hueco = lv_obj_create(b.c);
    lv_obj_remove_style_all(b.hueco);
    lv_obj_set_size(b.hueco, LV_PCT(100), 120);
    b.una = crear_campo(b.c, b.g, false, TXT(PRUEBA), 0);
    b.pwd = crear_campo(b.c, b.g, true, TXT(CONTRASENA_DE_PRUEBA), 0);
    b.varias = crear_campo(b.c, b.g, false, TXT(NOTA_DE_PRUEBA), 0, 112);
    lv_obj_update_layout(b.scr);
    return b.una && b.pwd && b.varias && tp_teclado();
}

void banco_borrar(Banco &b)
{
    tp_cerrar();
    if (b.una) borrar_campo(b.una);
    if (b.pwd) borrar_campo(b.pwd);
    if (b.varias) borrar_campo(b.varias);
    if (b.g) lv_group_del(b.g);   // primero el grupo (sus objetos aún existen), luego la pantalla
    if (b.scr) lv_obj_del(b.scr);
    b = Banco();
}

uint16_t n_teclas()
{
    lv_obj_t *kb = tp_teclado();
    return kb ? ((lv_btnmatrix_t *)kb)->btn_cnt : 0;
}

const char *texto_tecla(uint16_t id) { return lv_btnmatrix_get_btn_text(tp_teclado(), id); }

// ¿Es una tecla que escribe (no ⌫ ↵ ✓ X < > ni de cambiar de capa)?
bool escribe(const char *t)
{
    const char *const NO[] = {"1#", NO_T("ABC"), "abc", NO_T("ñá"), TXT(BLOQ_MAYUS), LV_SYMBOL_BACKSPACE, LV_SYMBOL_NEW_LINE,
                              LV_SYMBOL_OK, LV_SYMBOL_CLOSE, LV_SYMBOL_LEFT, LV_SYMBOL_RIGHT};
    for (const char *x : NO)
        if (!strcmp(t, x)) return false;
    return true;
}

// Como tocar la tecla 't' de la capa en la que está el teclado: el mismo evento que manda LVGL al soltar el dedo.
bool tocar(const char *t)
{
    for (uint16_t i = 0; i < n_teclas(); i++) {
        const char *x = texto_tecla(i);
        if (x && !strcmp(x, t)) {
            uint32_t id = i;
            lv_event_send(tp_teclado(), LV_EVENT_VALUE_CHANGED, &id);
            return true;
        }
    }
    return false;
}

// Tocar una tecla de otra capa (y quedarse en ella).
bool tocar_en(uint8_t capa, const char *t)
{
    tp_poner_capa(capa);
    return tocar(t);
}

const char *texto(lv_obj_t *ta) { return lv_textarea_get_text(ta); }

bool capa_tiene(uint8_t capa, const char *t)
{
    tp_poner_capa(capa);
    for (uint16_t i = 0; i < n_teclas(); i++)
        if (!strcmp(texto_tecla(i), t)) return true;
    return false;
}

// El nombre de una capa, en el idioma elegido.
const char *nombre_capa(uint8_t c)
{
    return c == TP_MIN ? TXT(MINUSCULAS) : c == TP_MAY ? TXT(MAYUSCULAS) : c == TP_SIM ? "1#" : NO_T("ñá");
}

// ============================================================================================================
bool t_forma(char *d, size_t n)
{
    lv_obj_t *kb = tp_teclado();
    if (!kb) return mal(d, n, TXT(NO_HAY_TECLADO_EN_PANTALLA));
    lv_obj_update_layout(kb);
    lv_area_t a;
    lv_obj_get_coords(kb, &a);
    if (a.x1 != 0 || a.x2 != 319 || a.y1 != TP_ARRIBA || a.y2 != 239)
        return mal(d, n, TXT(NO_OCUPA_LA_MITAD_DE_ABAJO), a.x1, a.y1, a.x2, a.y2);
    // Las cuatro capas, una a una.
    static const char *const MIN[] = {"1#", "q", "w", "e", "r", "t", "y", "u", "i", "o", "p", NO_T("ABC"), "a", "s", "d",
                                      "f", "g", "h", "j", "k", "l", "ñ", "_", "-", "z", "x", "c", "v", "b", "n", "m",
                                      ".", ",", ":", " "};
    static const char *const MAY[] = {"abc", "Q", "P", "A", "L", "Ñ", "Z", "M", "_", "-", ".", ",", ":"};
    static const char *const SIM[] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "abc", "+", "&", "/", "*",
                                      "=", "%", "!", "?", "#", "<", ">", "\\", "@", "$", "(", ")", "{", "}", "[",
                                      "]", ";", "\"", "'"};
    const char *const ENE[] = {"á", "é", "í", "ó", "ú", "ü", "Á", "É", "Í", "Ó", "Ú", "Ü",
                               "ñ", "Ñ", "¿", "¡", "€", "°", TXT(BLOQ_MAYUS)};   // sin static: Bloq Mayús, según el idioma
    static const char *const TODAS[] = {LV_SYMBOL_BACKSPACE, LV_SYMBOL_CLOSE, LV_SYMBOL_LEFT, " ", LV_SYMBOL_RIGHT,
                                        LV_SYMBOL_OK};
    struct { uint8_t capa; const char *const *t; size_t n; } L[] = {
        {TP_MIN, MIN, sizeof(MIN) / sizeof(MIN[0])}, {TP_MAY, MAY, sizeof(MAY) / sizeof(MAY[0])},
        {TP_SIM, SIM, sizeof(SIM) / sizeof(SIM[0])}, {TP_ENE, ENE, sizeof(ENE) / sizeof(ENE[0])}};
    unsigned total = 0;
    for (auto &l : L) {
        for (size_t i = 0; i < l.n; i++)
            if (!capa_tiene(l.capa, l.t[i])) return mal(d, n, TXT(FALTA_EN_LA_CAPA), l.t[i], nombre_capa(l.capa));
        for (const char *t : TODAS)
            if (!capa_tiene(l.capa, t)) return mal(d, n, TXT(FALTA_UNA_TECLA_DE_ACCION_EN_LA), nombre_capa(l.capa));
        total += n_teclas();
    }
    if (!capa_tiene(TP_MIN, NO_T("ñá")) || !capa_tiene(TP_MAY, NO_T("ñá")) || !capa_tiene(TP_SIM, NO_T("ñá")))
        return mal(d, n, TXT(FALTA_LA_TECLA_NA_PARA_IR_A_LAS));
    // ↵ en las letras y en «ñá» (en la de números no: así es el teclado de LVGL).
    if (!capa_tiene(TP_MIN, LV_SYMBOL_NEW_LINE) || !capa_tiene(TP_MAY, LV_SYMBOL_NEW_LINE) ||
        !capa_tiene(TP_ENE, LV_SYMBOL_NEW_LINE))
        return mal(d, n, TXT(FALTA_LA_TECLA));
    tp_poner_capa(TP_MIN);
    snprintf(d, n, TXT(LA_MITAD_DE_ABAJO_320_X_4_CAPAS), TP_ALTO, total);
    return true;
}

bool t_escribir(char *d, size_t n)
{
    Banco b;
    if (!banco_crear(b)) return banco_borrar(b), mal(d, n, TXT(NO_SE_PUDO_PREPARAR_LA_PRUEBA));
    tp_abrir(b.una);
    unsigned k = 0;
    bool ok = true;
    for (uint8_t c = 0; c < TP_CAPAS && ok; c++) {
        tp_poner_capa(c);
        for (uint16_t i = 0; i < n_teclas() && ok; i++) {
            const char *t = texto_tecla(i);
            if (!escribe(t)) continue;
            poner_en_campo(b.una, "");
            uint32_t id = i;
            lv_event_send(tp_teclado(), LV_EVENT_VALUE_CHANGED, &id);
            if (strcmp(texto(b.una), t) || !utf8_valido(texto(b.una))) {
                mal(d, n, TXT(LA_TECLA_CAPA_ESCRIBE), t, nombre_capa(c), texto(b.una));
                ok = false;
            }
            if (tp_capa() != c) {
                mal(d, n, TXT(TRAS_EL_TECLADO_CAMBIO_DE_CAPA), t);
                ok = false;
            }
            k++;
        }
    }
    if (ok && !tp_abierto()) ok = mal(d, n, TXT(ESCRIBIR_CERRO_EL_TECLADO));
    banco_borrar(b);
    if (!ok) return false;
    snprintf(d, n, TXT(TECLAS_CADA_UNA_ESCRIBE_LO_QUE), k);
    return true;
}

bool t_borrar(char *d, size_t n)
{
    Banco b;
    if (!banco_crear(b)) return banco_borrar(b), mal(d, n, TXT(NO_SE_PUDO_PREPARAR_LA_PRUEBA));
    tp_abrir(b.una);
    bool ok = false;
    do {
        // «añÁ€¿»: letras de 1, 2, 2, 3 y 2 bytes, de tres capas.
        if (!tocar_en(TP_MIN, "a") || !tocar("ñ") || !tocar_en(TP_ENE, "Á") || !tocar("€") || !tocar("¿")) {
            mal(d, n, TXT(NO_SE_ENCONTRO_UNA_TECLA));
            break;
        }
        if (strcmp(texto(b.una), NO_T("añÁ€¿"))) {
            mal(d, n, TXT(SE_ESCRIBIO_EN_VEZ_DE_ANA), texto(b.una));
            break;
        }
        static const char *const QUEDA[] = {NO_T("añÁ€"), NO_T("añÁ"), NO_T("añ"), "a", ""};
        bool bien = true;
        for (const char *q : QUEDA) {
            tocar(LV_SYMBOL_BACKSPACE);
            if (strcmp(texto(b.una), q) || !utf8_valido(texto(b.una))) {
                mal(d, n, TXT(RETROCESO_DEJO_DEBIA_QUEDAR), texto(b.una), q);
                bien = false;
                break;
            }
        }
        if (!bien) break;
        tocar(LV_SYMBOL_BACKSPACE);   // con el campo vacío: nada (no es «Atrás»)
        if (texto(b.una)[0] || !tp_abierto()) {
            mal(d, n, TXT(RETROCESO_CON_EL_CAMPO_VACIO));
            break;
        }
        // Flechas: «ab», < , ñ → «añb»; > y Retroceso → «añ».
        tocar_en(TP_MIN, "a");
        tocar("b");
        tocar(LV_SYMBOL_LEFT);
        tocar("ñ");
        if (strcmp(texto(b.una), NO_T("añb"))) {
            mal(d, n, TXT(CON_SE_ESCRIBIO_EN_VEZ_DE_ANB), texto(b.una));
            break;
        }
        tocar(LV_SYMBOL_RIGHT);
        tocar(LV_SYMBOL_BACKSPACE);
        if (strcmp(texto(b.una), NO_T("añ"))) {
            mal(d, n, TXT(CON_Y_RETROCESO_QUEDO_EN_VEZ_DE), texto(b.una));
            break;
        }
        ok = true;
    } while (false);
    banco_borrar(b);
    if (!ok) return false;
    snprintf(d, n, TXT(ANA_Y_5_VECES_RETROCESO_CADA_VEZ));
    return true;
}

bool t_capas(char *d, size_t n)
{
    Banco b;
    if (!banco_crear(b)) return banco_borrar(b), mal(d, n, TXT(NO_SE_PUDO_PREPARAR_LA_PRUEBA));
    EstadoMod antes = entrada_estado_mod(MOD_MAYUS);
    entrada_set_estado_mod(MOD_MAYUS, MOD_LIBRE);
    tp_abrir(b.una);
    bool ok = false;
    do {
        if (tp_capa() != TP_MIN) { mal(d, n, TXT(NO_EMPIEZA_EN_MINUSCULAS)); break; }
        tocar(NO_T("ABC"));
        if (tp_capa() != TP_MAY) { mal(d, n, TXT(ABC_NO_LLEVA_A_LAS_MAYUSCULAS)); break; }
        tocar("1#");
        if (tp_capa() != TP_SIM) { mal(d, n, TXT(N_1_NO_LLEVA_A_LOS_NUMEROS)); break; }
        tocar("abc");
        if (tp_capa() != TP_MIN) { mal(d, n, TXT(ABC_NO_VUELVE_A_LAS_MINUSCULAS)); break; }
        tocar(NO_T("ñá"));
        if (tp_capa() != TP_ENE) { mal(d, n, TXT(NA_NO_LLEVA_A_LAS_TILDES)); break; }
        tocar(TXT(BLOQ_MAYUS));
        if (entrada_estado_mod(MOD_MAYUS) != MOD_FIJO) { mal(d, n, TXT(BLOQ_MAYUS_NO_FIJA_LAS)); break; }
        tocar("abc");
        if (tp_capa() != TP_MAY) { mal(d, n, TXT(CON_BLOQ_MAYUS_ABC_NO_VUELVE_A)); break; }
        tocar("abc");
        if (tp_capa() != TP_MIN || entrada_estado_mod(MOD_MAYUS) != MOD_LIBRE) {
            mal(d, n, TXT(ABC_EN_MAYUSCULAS_NO_QUITA_EL));
            break;
        }
        // El Bloq Mayús del teclado físico (doble toque de Mayús) también cambia la capa.
        entrada_set_estado_mod(MOD_MAYUS, MOD_FIJO);
        tp_sincronizar_mayus();
        if (tp_capa() != TP_MAY) { mal(d, n, TXT(EL_BLOQ_MAYUS_DEL_TECLADO_FISICO)); break; }
        entrada_set_estado_mod(MOD_MAYUS, MOD_LIBRE);
        tp_sincronizar_mayus();
        if (tp_capa() != TP_MIN) { mal(d, n, TXT(AL_QUITARLO_NO_VUELVEN_LAS)); break; }
        tocar(NO_T("ABC"));
        tocar("Ñ");
        if (strcmp(texto(b.una), "Ñ")) { mal(d, n, TXT(LA_N_DE_LAS_MAYUSCULAS_ESCRIBE), texto(b.una)); break; }
        ok = true;
    } while (false);
    entrada_set_estado_mod(MOD_MAYUS, antes);   // (como estaba)
    banco_borrar(b);
    if (!ok) return false;
    snprintf(d, n, TXT(ABC_1_ABC_Y_NA_CAMBIAN_DE_CAPA));
    return true;
}

int s_listos = 0;
void listo_cb(lv_event_t *) { s_listos++; }

bool t_intro(char *d, size_t n)
{
    Banco b;
    if (!banco_crear(b)) return banco_borrar(b), mal(d, n, TXT(NO_SE_PUDO_PREPARAR_LA_PRUEBA));
    lv_obj_add_event_cb(b.una, listo_cb, LV_EVENT_READY, nullptr);
    s_listos = 0;
    bool ok = false;
    do {
        tp_abrir(b.una);
        tocar_en(TP_MIN, "x");
        tocar(LV_SYMBOL_NEW_LINE);
        if (s_listos != 1 || strcmp(texto(b.una), "x")) { mal(d, n, TXT(INTRO_EN_UNA_LINEA_NO_ACEPTA)); break; }
        tocar(LV_SYMBOL_OK);
        if (s_listos != 2) { mal(d, n, TXT(EN_UNA_LINEA_NO_ACEPTA)); break; }
        // Varias líneas: ↵ = salto de línea; ✓ = ya está (se cierra y lo escrito se queda).
        tp_abrir(b.varias);
        if (tp_destino() != b.varias) { mal(d, n, TXT(NO_PASA_AL_OTRO_CAMPO)); break; }
        tocar_en(TP_MIN, "a");
        tocar(LV_SYMBOL_NEW_LINE);
        tocar("b");
        if (strcmp(texto(b.varias), "a\nb")) { mal(d, n, TXT(EN_UNA_NOTA_NO_HACE_UN_SALTO_DE)); break; }
        tocar(LV_SYMBOL_OK);
        if (tp_abierto() || strcmp(texto(b.varias), "a\nb")) { mal(d, n, TXT(EN_UNA_NOTA_NO_CIERRA_O_PIERDE)); break; }
        // La X, Alt+C, Atrás y deslizar hacia abajo lo cierran sin perder nada; la bola, además, va al menú.
        tp_abrir(b.una);
        tocar(LV_SYMBOL_CLOSE);
        if (tp_abierto() || strcmp(texto(b.una), "x")) { mal(d, n, TXT(LA_X_NO_CIERRA_O_PIERDE_LO)); break; }
        struct { uint8_t a; bool atendida; const char *nombre; } A[] = {
            {ACC_SALIR, true, NO_T("Alt+C")}, {ACC_ATRAS, true, TXT(ATRAS)}, {ACC_BAJAR_TECLADO, true, TXT(DESLIZAR_HACIA_ABAJO)},
            {ACC_INICIO, false, TXT(LA_PULSACION_LARGA_DE_LA_BOLA)}};
        bool bien = true;
        for (auto &x : A) {
            tp_abrir(b.una);
            bool r = tp_atender(x.a);
            if (r != x.atendida || tp_abierto() || strcmp(texto(b.una), "x")) {
                mal(d, n, TXT(NO_LO_CIERRA_BIEN), x.nombre);
                bien = false;
                break;
            }
        }
        if (!bien) break;
        if (tp_atender(ACC_SALIR)) { mal(d, n, TXT(CERRADO_SE_COME_ALT_C_NO_SALDRIA)); break; }
        // Tocar fuera lo cierra; tocar el teclado, el propio campo o su icono, no.
        tp_abrir(b.una);
        lv_area_t ca;
        lv_obj_get_coords(b.una, &ca);
        lv_point_t en_teclado = {160, 200}, en_campo = {(lv_coord_t)((ca.x1 + ca.x2) / 2), (lv_coord_t)((ca.y1 + ca.y2) / 2)};
        lv_point_t fuera = {160, 20};   // (donde va la cabecera)
        if (tp_toque_cierra(en_teclado) || tp_toque_cierra(en_campo)) { mal(d, n, TXT(TOCAR_EL_TECLADO_O_EL_CAMPO_LO)); break; }
        lv_obj_t *ico = tp_icono_de(b.una);
        if (ico) {
            lv_area_t ia;
            lv_obj_get_coords(ico, &ia);
            lv_point_t en_icono = {(lv_coord_t)((ia.x1 + ia.x2) / 2), (lv_coord_t)((ia.y1 + ia.y2) / 2)};
            if (tp_toque_cierra(en_icono)) { mal(d, n, TXT(TOCAR_EL_ICONO_LO_CIERRA_EL)); break; }
        }
        if (!tp_toque_cierra(fuera)) { mal(d, n, TXT(TOCAR_FUERA_NO_LO_CIERRA)); break; }
        tp_cerrar();
        // Un cuerpo desplazado MÁS ALLÁ de su final (como queda tras borrarse un mensaje largo de abajo; así falló
        // «Contraseña (editar)» en la v0.7.3): al cerrar el teclado, todo vuelve exactamente a donde estaba.
        lv_obj_set_height(b.hueco, 500);
        lv_obj_update_layout(b.c);
        lv_obj_scroll_to_y(b.c, LV_COORD_MAX, LV_ANIM_OFF);
        lv_obj_set_height(b.hueco, 120);
        lv_obj_update_layout(b.c);
        lv_coord_t y0 = lv_obj_get_scroll_y(b.c);
        if (lv_obj_get_scroll_bottom(b.c) >= 0) { mal(d, n, TXT(NO_SE_PUDO_DESPLAZAR_LA_PANTALLA)); break; }
        tp_abrir(b.varias);
        tp_cerrar();
        lv_obj_update_layout(b.c);
        if (lv_obj_get_scroll_y(b.c) != y0) {
            mal(d, n, TXT(CON_LA_PANTALLA_DESPLAZADA_MAS),
                lv_obj_get_scroll_y(b.c), y0);
            break;
        }
        ok = true;
    } while (false);
    banco_borrar(b);
    if (!ok) return false;
    snprintf(d, n, TXT(Y_ACEPTAN_EN_UNA_NOTA_SALTO_Y));
    return true;
}

bool burbujas(unsigned *con)
{
    *con = 0;
    for (uint16_t i = 0; i < n_teclas(); i++)
        if (lv_btnmatrix_has_btn_ctrl(tp_teclado(), i, LV_BTNMATRIX_CTRL_POPOVER)) (*con)++;
    return *con > 0;
}

bool t_contrasena(char *d, size_t n)
{
    Banco b;
    if (!banco_crear(b)) return banco_borrar(b), mal(d, n, TXT(NO_SE_PUDO_PREPARAR_LA_PRUEBA));
    bool ok = false;
    unsigned k = 0;
    do {
        tp_abrir(b.pwd);
        for (uint8_t c = 0; c < TP_CAPAS; c++) {
            tp_poner_capa(c);
            if (burbujas(&k)) break;
        }
        if (k) { mal(d, n, TXT(EN_UNA_CONTRASENA_TECLAS_LLEVAN), k); break; }
        tocar_en(TP_ENE, "ñ");
        if (strcmp(texto(b.pwd), "ñ")) { mal(d, n, TXT(EN_LA_CONTRASENA_NO_ESCRIBE)); break; }
        tp_abrir(b.una);
        tp_poner_capa(TP_MIN);
        if (!burbujas(&k)) { mal(d, n, TXT(EN_UN_CAMPO_NORMAL_NO_HAY)); break; }
        if (lv_btnmatrix_has_btn_ctrl(tp_teclado(), 0, LV_BTNMATRIX_CTRL_POPOVER)) { mal(d, n, TXT(N_1_LLEVA_BURBUJA)); break; }
        tp_abrir(b.pwd);
        if (burbujas(&k)) { mal(d, n, TXT(AL_VOLVER_A_LA_CONTRASENA_VUELVE)); break; }
        ok = true;
    } while (false);
    banco_borrar(b);
    if (!ok) return false;
    snprintf(d, n, TXT(EN_LAS_CONTRASENAS_NINGUNA_TECLA));
    return true;
}

bool t_ver(char *d, size_t n)
{
    Banco b;
    if (!banco_crear(b)) return banco_borrar(b), mal(d, n, TXT(NO_SE_PUDO_PREPARAR_LA_PRUEBA));
    lv_obj_add_event_cb(b.pwd, listo_cb, LV_EVENT_READY, nullptr);
    static const char LARGA[] = NO_T("Falsa.Prueba.Caballo.Puerta.Nube.Lento.Mar.Rio.Sol.Luna.27");
    poner_en_campo(b.pwd, LARGA);
    lv_obj_update_layout(b.scr);
    lv_coord_t alto_oculta = lv_obj_get_height(b.pwd);
    s_listos = 0;
    bool ok = false;
    do {
        if (!lv_obj_has_flag(b.pwd, FLAG_CONTRASENA)) { mal(d, n, TXT(EL_CAMPO_NO_ESTA_MARCADO_COMO)); break; }
        campo_ver_contrasena(b.pwd, true);
        lv_obj_update_layout(b.scr);
        if (lv_textarea_get_password_mode(b.pwd) || lv_textarea_get_one_line(b.pwd) ||
            lv_obj_get_height(b.pwd) <= alto_oculta) { mal(d, n, TXT(A_LA_VISTA_NO_SE_VE_ENTERA_EN)); break; }
        uint32_t k = LV_KEY_ENTER;
        lv_event_send(b.pwd, LV_EVENT_KEY, &k);
        tp_abrir(b.pwd);
        tocar(LV_SYMBOL_NEW_LINE);
        tocar(LV_SYMBOL_OK);
        if (s_listos != 3 || strcmp(texto(b.pwd), LARGA)) { mal(d, n, TXT(A_LA_VISTA_INTRO_NO_ACEPTA_O), s_listos); break; }
        campo_ver_contrasena(b.pwd, false);
        if (!lv_textarea_get_password_mode(b.pwd) || !lv_textarea_get_one_line(b.pwd) || strcmp(texto(b.pwd), LARGA)) {
            mal(d, n, TXT(AL_OCULTARLA_NO_VUELVE_A_UNA));
            break;
        }
        ok = true;
    } while (false);
    banco_borrar(b);
    if (!ok) return false;
    snprintf(d, n, TXT(A_LA_VISTA_LA_CONTRASENA_SE_VE));
    return true;
}

bool t_soltar(char *d, size_t n)
{
    lv_obj_t *kb = tp_teclado();
    if (!kb) return mal(d, n, TXT(NO_HAY_TECLADO));
    unsigned k = 0;
    for (uint8_t c = 0; c < TP_CAPAS; c++) {
        tp_poner_capa(c);
        for (uint16_t i = 0; i < n_teclas(); i++) {
            const char *t = texto_tecla(i);
            if (!lv_btnmatrix_has_btn_ctrl(kb, i, LV_BTNMATRIX_CTRL_CLICK_TRIG))
                return mal(d, n, TXT(ACTUA_AL_TOCAR_NO_AL_SOLTAR), t);
            bool repite = !lv_btnmatrix_has_btn_ctrl(kb, i, LV_BTNMATRIX_CTRL_NO_REPEAT);
            bool debe = !strcmp(t, LV_SYMBOL_BACKSPACE) || !strcmp(t, LV_SYMBOL_LEFT) || !strcmp(t, LV_SYMBOL_RIGHT);
            if (repite != debe) return mal(d, n, TXT(AL_MANTENERLA), t, repite ? TXT(SE_REPITE) : TXT(NO_SE_REPITE));
            k++;
        }
    }
    tp_poner_capa(TP_MIN);
    snprintf(d, n, TXT(TECLAS_TODAS_AL_SOLTAR_EL_DEDO), k);
    return true;
}

bool t_letras(char *d, size_t n)
{
    unsigned k = 0;
    lv_obj_t *kb = tp_teclado();
    if (!kb) return mal(d, n, TXT(NO_HAY_TECLADO));
    lv_obj_update_layout(kb);
    for (uint8_t c = 0; c < TP_CAPAS; c++) {
        tp_poner_capa(c);
        for (uint16_t i = 0; i < n_teclas(); i++) {
            const char *t = texto_tecla(i);
            const lv_area_t &ta = ((lv_btnmatrix_t *)kb)->button_areas[i];
            for (int burbuja = 0; burbuja < 2; burbuja++) {
                const lv_font_t *f = tp_fuente_tecla(t, burbuja != 0, lv_area_get_width(&ta));
                lv_point_t tam;
                lv_txt_get_size(&tam, t, f, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
                if (tam.x > lv_area_get_width(&ta) || (!burbuja && tam.y > lv_area_get_height(&ta)))
                    return mal(d, n, TXT(CAPA_NO_CABE_EN_SU_TECLA_X_EN_X), t, nombre_capa(c),
                               tam.x, tam.y, lv_area_get_width(&ta), lv_area_get_height(&ta));
                uint32_t j = 0;
                while (t[j]) {
                    uint32_t cp = _lv_txt_encoded_next(t, &j);
                    lv_font_glyph_dsc_t g;
                    if (!lv_font_get_glyph_dsc(f, &g, cp, 0) || (cp != ' ' && (g.box_w == 0 || g.box_h == 0)))
                        return mal(d, n, TXT(CAPA_SIN_DIBUJO_EN_SU_LETRA), t, nombre_capa(c));
                    k++;
                }
            }
        }
    }
    tp_poner_capa(TP_MIN);
    snprintf(d, n, TXT(LETRAS_Y_SIMBOLOS_DE_LAS_4_CAPAS), k);
    return true;
}

// --- Todos los campos del programa ------------------------------------------------------------------------
bool oculto(lv_obj_t *o)
{
    for (; o; o = lv_obj_get_parent(o))
        if (lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN)) return true;
    return false;
}

struct Recuento {
    unsigned campos, ocultos, pantallas, solo_leer;
    char *d;
    size_t n;
    bool ok;
};

lv_obj_t *con_scroll(lv_obj_t *o)
{
    for (lv_obj_t *p = lv_obj_get_parent(o); p && lv_obj_get_parent(p); p = lv_obj_get_parent(p))
        if (lv_obj_has_flag(p, LV_OBJ_FLAG_SCROLLABLE) && (lv_obj_get_scroll_dir(p) & LV_DIR_VER)) return p;
    return nullptr;
}

void probar_campo(lv_obj_t *ta, PantallaId id, Recuento &r)
{
    r.campos++;
    const char *pn = nombre_pantalla(id);
    if (!lv_obj_has_flag(ta, FLAG_CAMPO)) {
        r.ok = mal(r.d, r.n, TXT(UN_CAMPO_NO_ESTA_HECHO_CON_CREAR), pn);
        return;
    }
    if (lv_obj_has_flag(ta, FLAG_SOLO_LEER)) {   // (V3: la contraseña pendiente y las antiguas) sin teclado
        if (tp_icono_de(ta)) r.ok = mal(r.d, r.n, TXT(UN_CAMPO_DE_SOLO_LECTURA_CON_EL), pn);
        r.solo_leer++;
        return;
    }
    if (ajustes_acc().teclado_pantalla && !tp_icono_de(ta)) {
        r.ok = mal(r.d, r.n, TXT(UN_CAMPO_SIN_EL_ICONO_DEL), pn);
        return;
    }
    if (oculto(ta)) {   // (en un trozo de la pantalla que ahora no se ve: solo el icono)
        r.ocultos++;
        return;
    }
    lv_obj_t *sc = con_scroll(ta);
    lv_coord_t pad = sc ? lv_obj_get_style_pad_bottom(sc, LV_PART_MAIN) : 0, y = sc ? lv_obj_get_scroll_y(sc) : 0;
    lv_coord_t alto = lv_obj_get_style_height(ta, LV_PART_MAIN);
    tp_abrir(ta);
    lv_obj_update_layout(ta);
    lv_area_t a, v = {0, 0, 0, 0};
    lv_obj_get_coords(lv_obj_get_parent(ta), &a);
    if (sc) lv_obj_get_coords(sc, &v);
    bool abierto = tp_destino() == ta && !lv_obj_has_flag(tp_teclado(), LV_OBJ_FLAG_HIDDEN);
    bool burbuja_bien = true;
    if (lv_obj_has_flag(ta, FLAG_CONTRASENA)) {
        for (uint16_t i = 0; i < n_teclas(); i++)
            if (lv_btnmatrix_has_btn_ctrl(tp_teclado(), i, LV_BTNMATRIX_CTRL_POPOVER)) burbuja_bien = false;
    }
    tp_cerrar();
    lv_obj_update_layout(ta);
    if (!abierto) {
        r.ok = mal(r.d, r.n, TXT(EL_TECLADO_NO_SE_ABRE_EN_UN), pn);
    } else if (!sc) {
        r.ok = mal(r.d, r.n, TXT(UN_CAMPO_SIN_COLUMNA_CON_SCROLL), pn);
    } else if (a.y2 > TP_ARRIBA || a.y1 < v.y1) {
        r.ok = mal(r.d, r.n, TXT(EL_CAMPO_QUEDA_EN_Y_DEBE_VERSE), pn, a.y1, a.y2, v.y1, TP_ARRIBA);
    } else if (!burbuja_bien) {
        r.ok = mal(r.d, r.n, TXT(UNA_CONTRASENA_CON_BURBUJA), pn);
    } else if (lv_obj_get_style_pad_bottom(sc, LV_PART_MAIN) != pad || lv_obj_get_scroll_y(sc) != y ||
               lv_obj_get_style_height(ta, LV_PART_MAIN) != alto || tp_abierto()) {
        r.ok = mal(r.d, r.n, TXT(AL_CERRARLO_LA_PANTALLA_NO), pn);
    }
}

void recorrer(lv_obj_t *o, PantallaId id, Recuento &r)
{
    if (!r.ok) return;
    if (lv_obj_check_type(o, &lv_textarea_class)) {
        probar_campo(o, id, r);
        return;
    }
    for (uint32_t i = 0; i < lv_obj_get_child_cnt(o) && r.ok; i++) recorrer(lv_obj_get_child(o, (int32_t)i), id, r);
}

bool t_todos(char *d, size_t n)
{
    tp_cerrar();
    Recuento r = {0, 0, 0, 0, d, n, true};
    for (int i = 0; i < P_N && r.ok; i++) {
        lv_obj_t *scr = pantalla((PantallaId)i).scr;
        if (!scr) continue;
        unsigned antes = r.campos;
        recorrer(scr, (PantallaId)i, r);
        if (r.campos > antes) r.pantallas++;
    }
    tp_cerrar();
    if (!r.ok) return false;
    if (r.campos < 3) return mal(d, n, TXT(SOLO_SE_ENCONTRARON_CAMPOS), r.campos);
    snprintf(d, n, TXT(CAMPOS_EN_PANTALLAS_EN_EL),
             r.campos, r.pantallas,
             ajustes_acc().teclado_pantalla ? TXT(TODOS_CON_SU_ICONO) : TXT(SIN_ICONO_APAGADO_EN),
             r.campos - r.ocultos - r.solo_leer, r.ocultos, r.solo_leer);
    return true;
}

// --- Desplazar en los bordes con la flecha de la bola (V9), en una pantalla de prueba que no se ve ---------------
lv_obj_t *filas_prueba(lv_obj_t *padre, int cuantas)
{
    for (int i = 0; i < cuantas; i++) {
        lv_obj_t *f = lv_obj_create(padre);
        lv_obj_remove_style_all(f);
        lv_obj_set_size(f, LV_PCT(100), 30);
    }
    return padre;
}

lv_obj_t *columna_prueba(lv_obj_t *padre, lv_coord_t x, lv_coord_t y, lv_coord_t w, lv_coord_t h)
{
    lv_obj_t *c = lv_obj_create(padre);
    lv_obj_remove_style_all(c);
    lv_obj_set_pos(c, x, y);
    lv_obj_set_size(c, w, h);
    lv_obj_set_flex_flow(c, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_scroll_dir(c, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(c, LV_SCROLLBAR_MODE_OFF);
    return c;
}

// Lleva la flecha a (x, y) durante 'ms', con una lectura cada 30 ms; devuelve los píxeles desplazados.
int32_t flecha_quieta(BordeEstado &e, lv_obj_t *scr, lv_coord_t x, lv_coord_t y, uint32_t &t, uint32_t ms)
{
    int32_t total = 0;
    for (uint32_t fin = t + ms; t < fin; t += 30) total += borde_paso(e, true, x, y, t, scr);
    return total;
}

bool t_borde_en(char *d, size_t n, lv_obj_t *scr)
{
    // Una lista de 40 filas (1200 px) en 200 px, desde y = 40; dentro, cerca del principio, otra de 10 filas en 100 px
    // y 280 de ancho (la flecha en x = 310 queda fuera de ella).
    lv_obj_t *fuera = filas_prueba(columna_prueba(scr, 0, 40, 320, 200), 2);
    lv_obj_t *dentro = filas_prueba(columna_prueba(fuera, 0, 0, 280, 100), 10);
    filas_prueba(fuera, 38);
    lv_obj_update_layout(scr);
    BordeEstado e;
    borde_reiniciar(e);
    uint32_t t = 1000;
    const lv_coord_t X = 310, ABAJO = 40 + 200 - 5, ARRIBA = 40 + 5;
    // a) Arriba del todo: hacia arriba no hay nada que desplazar.
    if (flecha_quieta(e, scr, X, ARRIBA, t, 1500)) return mal(d, n, TXT(BORDE_P_ARRIBA));
    // b) Abajo: los primeros 0,4 s nada; después, despacio y cada vez más rápido.
    if (flecha_quieta(e, scr, X, ABAJO, t, 390)) return mal(d, n, TXT(BORDE_P_ESPERA));
    int32_t primero = flecha_quieta(e, scr, X, ABAJO, t, 500);
    flecha_quieta(e, scr, X, ABAJO, t, 1500);
    int32_t luego = flecha_quieta(e, scr, X, ABAJO, t, 500);
    if (primero <= 0 || luego < 3 * primero) return mal(d, n, TXT(BORDE_P_ACELERA), (int)primero, (int)luego);
    // c) Al apartar la flecha, para.
    lv_coord_t y0 = lv_obj_get_scroll_y(fuera);
    if (flecha_quieta(e, scr, X, 140, t, 1000) || lv_obj_get_scroll_y(fuera) != y0)
        return mal(d, n, TXT(BORDE_P_APARTAR));
    // d) Hasta el final, y allí para.
    flecha_quieta(e, scr, X, ABAJO, t, 8000);
    if (lv_obj_get_scroll_bottom(fuera) > 0 || flecha_quieta(e, scr, X, ABAJO, t, 500))
        return mal(d, n, TXT(BORDE_P_FINAL));
    // e) Apagado: nada.
    lv_obj_scroll_to_y(fuera, 0, LV_ANIM_OFF);
    lv_obj_update_layout(scr);
    borde_reiniciar(e);
    for (uint32_t fin = t + 1500; t < fin; t += 30)
        if (borde_paso(e, false, X, ABAJO, t, scr)) return mal(d, n, TXT(BORDE_P_APAGADO));
    // f) Uno dentro de otro: se mueve el de dentro (con la flecha en su borde de abajo) y el de fuera no.
    lv_area_t a;
    lv_obj_get_coords(dentro, &a);
    y0 = lv_obj_get_scroll_y(fuera);
    flecha_quieta(e, scr, 10, (lv_coord_t)(a.y2 - 4), t, 1500);
    if (lv_obj_get_scroll_y(dentro) <= 0 || lv_obj_get_scroll_y(fuera) != y0) return mal(d, n, TXT(BORDE_P_DENTRO));
    // g) Arriba, con la lista a mitad: la franja de arriba es más ancha (la flecha a 25 px del borde sube).
    lv_obj_scroll_to_y(fuera, 600, LV_ANIM_OFF);
    lv_obj_update_layout(scr);
    borde_reiniciar(e);
    y0 = lv_obj_get_scroll_y(fuera);
    flecha_quieta(e, scr, X, 40 + 25, t, 1500);
    if (lv_obj_get_scroll_y(fuera) >= y0) return mal(d, n, TXT(BORDE_P_ARRIBA_ANCHA));
    // ...y nunca con la flecha sobre la barra (y de 0 a 39), tampoco en el borde de la pantalla: ahí está «Atrás».
    static const uint8_t SOBRE_LA_BARRA[] = {0, 1, 2, 10, 20, 30, 39};
    for (int y : SOBRE_LA_BARRA) {
        borde_reiniciar(e);
        y0 = lv_obj_get_scroll_y(fuera);
        if (flecha_quieta(e, scr, X, (lv_coord_t)y, t, 1500) || lv_obj_get_scroll_y(fuera) != y0)
            return mal(d, n, TXT(BORDE_P_BARRA), y);
    }
    snprintf(d, n, TXT(BORDE_P_BIEN), (int)primero, (int)luego);
    return true;
}

bool t_borde(char *d, size_t n)
{
    entrada_prueba_borde(true);   // (la flecha de verdad no mueve nada mientras tanto)
    lv_obj_t *scr = lv_obj_create(nullptr);
    bool ok = t_borde_en(d, n, scr);
    lv_obj_del(scr);
    entrada_prueba_borde(false);
    return ok;
}

}  // namespace

const Prueba PRUEBAS_TP[] = {
    {TX_EL_TECLADO_LA_MITAD_DE_ABAJO_Y, PR_CRITICA, t_forma},
    {TX_CADA_TECLA_ESCRIBE_LO_QUE_ENSENA, 0, t_escribir},
    {TX_RETROCESO_BORRA_LA_LETRA_ENTERA, 0, t_borrar},
    {TX_CAPAS_ABC_ABC_1_NA_Y_BLOQ_MAYUS, 0, t_capas},
    {TX_INTRO_Y_CERRAR_LO_ESCRITO_SE, 0, t_intro},
    {TX_CONTRASENAS_SIN_BURBUJA, 0, t_contrasena},
    {TX_CONTRASENA_A_LA_VISTA_ENTERA, 0, t_ver},
    {TX_LAS_TECLAS_ACTUAN_AL_SOLTAR_EL, 0, t_soltar},
    {TX_LETRAS_DE_LAS_TECLAS_CON_DIBUJO, 0, t_letras},
    {TX_AVISOS_MAYUS_ALT_Y_SYM_TOCARLOS, 0, ui_prueba_avisos},
    {TX_BORDE_P_NOMBRE, 0, t_borde},
    {TX_TODOS_LOS_CAMPOS_ICONO_ABRIR, 0, t_todos},   // (la última: la Pi la repite sin icono)
};
const size_t N_PRUEBAS_TP = sizeof(PRUEBAS_TP) / sizeof(PRUEBAS_TP[0]);
