// ui_ajustes.cpp — Configuración completa (Fase 6):
//   - Wi-Fi: redes autorizadas (guardadas cifradas en la bóveda), buscar redes, añadir a mano, probar
//     la conexión y «conectarse solo» o «preguntar antes».
//   - Hora y zona horaria: origen (GPS, Internet por NTP o Manual), zona, sincronizar ahora y poner la
//     hora a mano (se pierde al apagar).
//   - Tiempo: de dónde (la posición del GPS o un lugar guardado; a Open-Meteo solo va redondeada a
//     ~10 km) y «Actualizar ahora». Se actualiza solo al ver la pantalla principal si el dato tiene más
//     de 30 min.
//   - Seguridad: límite de fallos, intentos en la pregunta final, retraso máximo y bloqueo automático
//     (NVS); y, tras volver a escribir la contraseña actual (cuenta como intento, 5.2): cambiar la
//     contraseña (y el código de coacción con ella, 5.5), las preguntas, el código de coacción y un
//     código de recuperación nuevo (se enseña una vez y se comprueba tecleándolo).
// El Wi-Fi lo enciende y apaga net_esp.cpp; aquí solo se pide y se enseña el resultado.
// Nunca se enseña una contraseña fuera de su campo, y lo escrito se borra de la RAM al usarlo.
#include <Arduino.h>
#include <lvgl.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <utility>
#include "ajustes.h"
#include "auth.h"
#include "basedatos.h"
#include "copia_antes.h"
#include "crypto.h"
#include "entrada.h"
#include "errores.h"
#include "gps.h"
#include "iconos.h"
#include "idioma.h"
#include "memoria.h"
#include "net.h"
#include "registro.h"
#include "storage_seguro.h"
#include "textos.h"
#include "ui_interno.h"
#include "utf8.h"

LV_FONT_DECLARE(font_tiempo_40);

static const uint32_t MIN_MS = 60000u;
static const uint32_t TIEMPO_VIEJO_MS = 30 * MIN_MS;    // refrescar si tiene más de 30 min
static const uint32_t REINTENTO_MAL_MS = 10 * MIN_MS;   // tras un intento fallido (sin red cerca…)
static const uint32_t NTP_VIEJO_MS = 6 * 60 * MIN_MS;

// =====================================================================================================
// Piezas
// =====================================================================================================
static const char *txt(lv_obj_t *ta) { return lv_textarea_get_text(ta); }

static void pintar(lv_obj_t *l, lv_color_t col, const char *t)
{
    if (!l) return;
    lv_obj_set_style_text_color(l, col, 0);
    lv_label_set_text(l, t);
}

static void mensaje(lv_obj_t *l, lv_color_t col, const char *t)
{
    if (!l) return;
    pintar(l, col, t);
    if (t[0]) lv_obj_scroll_to_view_recursive(l, LV_ANIM_ON);
}

static lv_obj_t *seccion(lv_obj_t *c, const char *t) { return parrafo(c, T_NORMAL, C_TURQUESA, t); }

static lv_obj_t *columna(lv_obj_t *c)
{
    lv_obj_t *k = lv_obj_create(c);
    lv_obj_remove_style_all(k);
    lv_obj_set_size(k, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(k, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(k, 4, 0);
    lv_obj_set_style_pad_all(k, 2, 0);   // sitio para el marco de foco
    lv_obj_clear_flag(k, LV_OBJ_FLAG_SCROLLABLE);
    return k;
}

static lv_obj_t *fila_botones(lv_obj_t *c)
{
    lv_obj_t *f = lv_obj_create(c);
    lv_obj_remove_style_all(f);
    lv_obj_set_size(f, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(f, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(f, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(f, 4, 0);
    lv_obj_set_style_pad_column(f, 8, 0);
    lv_obj_set_style_pad_row(f, 6, 0);
    lv_obj_clear_flag(f, LV_OBJ_FLAG_SCROLLABLE);
    return f;
}

static lv_obj_t *boton(lv_obj_t *fila, lv_group_t *g, const char *t, lv_event_cb_t cb, void *dato = nullptr)
{
    lv_obj_t *b = boton_texto(fila, g, t, cb, dato);
    lv_obj_set_height(b, alto_fila() + 2);
    lv_obj_set_style_pad_hor(b, 10, 0);
    lv_obj_set_flex_grow(b, 1);
    return b;
}

static void texto_boton(lv_obj_t *b, const char *t)
{
    if (b) lv_label_set_text(lv_obj_get_child(b, 0), t);
}

static lv_obj_t *ruedecita(lv_obj_t *padre)
{
    lv_obj_t *g = lv_spinner_create(padre, 1000, 60);
    lv_obj_set_size(g, 30, 30);
    lv_obj_set_style_arc_width(g, 4, LV_PART_MAIN);
    lv_obj_set_style_arc_width(g, 4, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(g, C_TURQUESA, LV_PART_INDICATOR);
    lv_obj_clear_flag(g, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(g, LV_OBJ_FLAG_HIDDEN);
    return g;
}

static void ver(lv_obj_t *o, bool si)
{
    if (!o) return;
    if (si) lv_obj_clear_flag(o, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
}

static void activo(lv_obj_t *o, bool si)
{
    if (!o) return;
    if (si) lv_obj_clear_state(o, LV_STATE_DISABLED);
    else lv_obj_add_state(o, LV_STATE_DISABLED);
}

// Fila grande de lista: icono (de los símbolos de LVGL), título y segunda línea gris.
static lv_obj_t *fila(lv_obj_t *cont, lv_group_t *g, const char *ico, lv_color_t col, const char *titulo, const char *sub,
                      lv_event_cb_t cb, void *dato, lv_obj_t **tit_out = nullptr, lv_obj_t **sub_out = nullptr)
{
    lv_obj_t *b = lv_btn_create(cont);
    lv_obj_remove_style_all(b);
    lv_obj_set_size(b, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_style_min_height(b, alto_fila() + 6, 0);
    lv_obj_set_style_bg_color(b, C_TARJETA, 0);
    lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(b, 8, 0);
    lv_obj_set_style_pad_ver(b, 6, 0);
    lv_obj_set_style_pad_left(b, 8, 0);
    lv_obj_set_style_pad_right(b, 6, 0);
    lv_obj_set_style_pad_column(b, 10, 0);
    lv_obj_set_style_bg_color(b, C_TARJETA_F, LV_STATE_PRESSED);
    lv_obj_add_style(b, &st_fila_foco, LV_STATE_FOCUSED);
    lv_obj_add_style(b, &st_fila_foco, LV_STATE_FOCUS_KEY);
    lv_obj_set_flex_flow(b, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(b, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_t *i = lv_label_create(b);
    lv_obj_set_style_text_font(i, fuente(T_CAMPO), 0);
    lv_obj_set_style_text_color(i, col, 0);
    lv_obj_set_width(i, 28);
    lv_obj_set_style_text_align(i, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(i, ico ? ico : "");
    lv_obj_t *colu = lv_obj_create(b);
    lv_obj_remove_style_all(colu);
    lv_obj_set_height(colu, LV_SIZE_CONTENT);
    lv_obj_set_flex_grow(colu, 1);
    lv_obj_set_flex_flow(colu, LV_FLEX_FLOW_COLUMN);
    lv_obj_clear_flag(colu, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(colu, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *l = lv_label_create(colu);
    lv_obj_set_width(l, LV_PCT(100));
    lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(l, fuente(T_NORMAL), 0);
    lv_obj_set_style_text_color(l, C_TEXTO, 0);
    lv_label_set_text(l, titulo);
    if (tit_out) *tit_out = l;
    lv_obj_t *s = lv_label_create(colu);
    lv_obj_set_width(s, LV_PCT(100));
    lv_label_set_long_mode(s, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(s, fuente(T_PEQ), 0);
    lv_obj_set_style_text_color(s, C_TEXTO2, 0);
    lv_label_set_text(s, sub ? sub : "");
    ver(s, sub && sub[0]);
    if (sub_out) *sub_out = s;
    if (cb) lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, dato);
    if (g) lv_group_add_obj(g, b);
    return b;
}

static void poner_sub(lv_obj_t *s, const char *t)
{
    if (!s) return;
    lv_label_set_text(s, t);
    ver(s, t && t[0]);
}

// Un texto de fuera (nombres de redes vistas, preguntas de la tarjeta) se sanea antes de enseñarlo.
static void saneado(const char *in, char *out, size_t n)
{
    snprintf(out, n, "%s", in ? in : "");
    utf8_sanear(out);
}

// El foco en el orden de la pantalla: lo de arriba, la lista que se rehace y el botón Atrás al final.
static void grupo_en_orden(lv_group_t *g, lv_obj_t *const *antes, size_t na, lv_obj_t *lista, lv_obj_t *const *despues,
                           size_t nd, lv_obj_t *atras)
{
    lv_obj_t *foco = lv_group_get_focused(g);
    lv_group_remove_all_objs(g);
    for (size_t i = 0; i < na; i++)
        if (antes[i]) lv_group_add_obj(g, antes[i]);
    if (lista) {
        uint32_t n = lv_obj_get_child_cnt(lista);
        for (uint32_t i = 0; i < n; i++) {
            lv_obj_t *h = lv_obj_get_child(lista, i);
            if (lv_obj_has_flag(h, LV_OBJ_FLAG_CLICKABLE)) lv_group_add_obj(g, h);
        }
    }
    for (size_t i = 0; i < nd; i++)
        if (despues[i]) lv_group_add_obj(g, despues[i]);
    if (atras) lv_group_add_obj(g, atras);
    if (foco && lv_obj_is_valid(foco) && lv_obj_get_group(foco) == g) lv_group_focus_obj(foco);
}

static void hora_local_txt(int64_t unix_s, char *out, size_t n)
{
    time_t t = (time_t)unix_s;
    struct tm lt;
    localtime_r(&t, &lt);
    snprintf(out, n, "%d:%02d", lt.tm_hour, lt.tm_min);
}

static void con_coma(double v, int dec, char *out, size_t n)
{
    snprintf(out, n, "%.*f", dec, v);
    for (char *p = out; *p; p++)
        if (*p == '.') *p = idioma_coma_decimal();
}

// =====================================================================================================
// Diálogo («¿Guardar o descartar cambios?», «¿Borrar?», «¿Conectar?»)
// =====================================================================================================
struct DialogoAj {
    PantallaId pantalla;
    lv_obj_t *fondo, *texto, *btn[3];
    void (*accion[3])();
    bool abierto;
};
static DialogoAj D_RED, D_INICIO;
static DialogoAj *s_dlg = nullptr;
static lv_group_t *s_grp_dlg = nullptr;

static void dlg_cerrar(DialogoAj &d)
{
    if (!d.abierto) return;
    d.abierto = false;
    s_dlg = nullptr;
    lv_obj_add_flag(d.fondo, LV_OBJ_FLAG_HIDDEN);
    lv_group_remove_all_objs(s_grp_dlg);
    if (pantalla_actual() == d.pantalla) entrada_set_grupo(pantalla(d.pantalla).grp);
}

static void dlg_btn_cb(lv_event_t *e)
{
    int i = (int)(uintptr_t)lv_event_get_user_data(e);
    DialogoAj *d = s_dlg;
    if (!d || i < 0 || i > 2) return;
    void (*a)() = d->accion[i];
    dlg_cerrar(*d);
    if (a) a();
}

static void dlg_crear(DialogoAj &d, Pantalla &p, PantallaId id)
{
    if (!s_grp_dlg) {
        s_grp_dlg = lv_group_create();
        lv_group_set_wrap(s_grp_dlg, true);
    }
    d = DialogoAj();
    d.pantalla = id;
    d.fondo = lv_obj_create(p.scr);
    lv_obj_remove_style_all(d.fondo);
    lv_obj_set_size(d.fondo, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(d.fondo, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(d.fondo, LV_OPA_70, 0);
    lv_obj_add_flag(d.fondo, LV_OBJ_FLAG_CLICKABLE);   // los toques no pasan a lo de debajo
    lv_obj_clear_flag(d.fondo, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(d.fondo, LV_OBJ_FLAG_HIDDEN);
    lv_obj_t *t = lv_obj_create(d.fondo);
    lv_obj_remove_style_all(t);
    lv_obj_set_size(t, 296, LV_SIZE_CONTENT);
    lv_obj_center(t);
    lv_obj_set_style_bg_color(t, C_TARJETA, 0);
    lv_obj_set_style_bg_opa(t, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(t, 12, 0);
    lv_obj_set_style_border_width(t, 2, 0);
    lv_obj_set_style_border_color(t, C_AMBAR, 0);
    lv_obj_set_style_pad_all(t, 10, 0);
    lv_obj_set_style_pad_row(t, 8, 0);
    lv_obj_set_flex_flow(t, LV_FLEX_FLOW_COLUMN);
    lv_obj_clear_flag(t, LV_OBJ_FLAG_SCROLLABLE);
    d.texto = parrafo(t, T_NORMAL, C_TEXTO, "");
    for (int i = 0; i < 3; i++) {
        d.btn[i] = boton_texto(t, nullptr, "", dlg_btn_cb, (void *)(uintptr_t)i);
        lv_obj_set_width(d.btn[i], LV_PCT(100));
        lv_obj_set_height(d.btn[i], alto_fila() + 2);
    }
}

static void dlg_abrir(DialogoAj &d, const char *texto, const char *b0, void (*a0)(), const char *b1, void (*a1)(),
                      const char *b2, void (*a2)())
{
    const char *b[3] = {b0, b1, b2};
    void (*a[3])() = {a0, a1, a2};
    lv_label_set_text(d.texto, texto);
    lv_group_remove_all_objs(s_grp_dlg);
    for (int i = 0; i < 3; i++) {
        d.accion[i] = a[i];
        if (b[i]) {
            texto_boton(d.btn[i], b[i]);
            lv_obj_clear_flag(d.btn[i], LV_OBJ_FLAG_HIDDEN);
            lv_group_add_obj(s_grp_dlg, d.btn[i]);
        } else {
            lv_obj_add_flag(d.btn[i], LV_OBJ_FLAG_HIDDEN);
        }
    }
    lv_obj_clear_flag(d.fondo, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(d.fondo);
    entrada_set_grupo(s_grp_dlg);
    lv_group_focus_obj(d.btn[0]);
    d.abierto = true;
    s_dlg = &d;
}

// =====================================================================================================
// Guardar en la bóveda (redes y ajustes del Wi-Fi y del tiempo): el cambio se hace en la RAM y, si la
// tarjeta falla, se deshace (como en las Utilidades, ui_bd_guardar_util).
// =====================================================================================================
enum OpAj : uint8_t { OA_NADA = 0, OA_RED_NUEVA, OA_RED_CAMBIO, OA_RED_BORRA, OA_AJUSTE };
static OpAj s_op = OA_NADA;
static int s_op_idx = -1;
static uint32_t s_op_sig = 1;
static RedWifi s_op_red;              // lo que había (para deshacer)
static uint8_t s_op_preguntar = 0;
static uint32_t s_op_lugar = 0;
static bool s_guardando = false;
static lv_obj_t *s_op_info = nullptr;   // dónde se cuenta cómo fue
static PantallaId s_op_despues = P_N;   // a dónde ir si sale bien (P_N = quedarse)
static PantallaId s_op_desde = P_N;     // desde dónde se guardó (si ya no se está ahí, no se mueve)
static void (*s_op_tras)() = nullptr;   // qué refrescar si sale bien

static void olvidar_op()
{
    s_op = OA_NADA;
    s_op_idx = -1;
    s_op_red = RedWifi();   // (lo viejo se borra de la RAM)
}

static void deshacer_op()
{
    BaseDatos *bd = ui_bd_datos();
    if (bd) {
        switch (s_op) {
        case OA_RED_NUEVA: if (!bd->redes.empty()) bd->redes.pop_back(); break;
        case OA_RED_CAMBIO:
            if (s_op_idx >= 0 && s_op_idx < (int)bd->redes.size()) std::swap(bd->redes[s_op_idx], s_op_red);
            break;
        case OA_RED_BORRA:
            if (s_op_idx >= 0 && s_op_idx <= (int)bd->redes.size()) bd->redes.insert(bd->redes.begin() + s_op_idx, std::move(s_op_red));
            break;
        case OA_AJUSTE:
            bd->wifi_preguntar = s_op_preguntar;
            bd->tiempo_lugar = s_op_lugar;
            break;
        default: break;
        }
        bd->siguiente = s_op_sig;
    }
    olvidar_op();
}

static bool s_rd_descartar = false;   // (editor de red) se sale sin preguntar

static lv_obj_t *s_wf_estado, *s_ho_estado, *s_ti_estado, *s_bu_estado;   // (las pantallas, más abajo)

static void guardado_op(bool ok)
{
    s_guardando = false;
    PantallaId d = s_op_despues;
    s_op_despues = P_N;
    void (*tras)() = s_op_tras;
    s_op_tras = nullptr;
    if (!ok) {   // (ui_bd ya lo deshizo: deshacer_op)
        mensaje(s_op_info, C_ROJO, TXT(NO_SE_PUDO_GUARDAR_EN_LA_MICROSD));
        if (tras) tras();
        return;
    }
    OpAj op = s_op;
    olvidar_op();
    const char *t = op == OA_RED_BORRA ? TXT(BORRADA) : TXT(GUARDADO_CIFRADO_EN_LA_MICROSD);
    if (op != OA_AJUSTE) s_rd_descartar = true;   // el editor ya no tiene cambios pendientes
    if (tras) tras();
    if (d != P_N && pantalla_actual() == s_op_desde) {
        mostrar(d);
        mensaje(d == P_AJ_WIFI ? s_wf_estado : d == P_AJ_TIEMPO ? s_ti_estado : nullptr, C_VERDE, t);
    } else {
        mensaje(s_op_info, C_VERDE, t);
    }
}

// Antes de cambiar nada: ¿se puede guardar ahora?
static BaseDatos *preparar_op(lv_obj_t *info)
{
    if (s_guardando || ui_bd_ocupada()) {
        mensaje(info, C_AMBAR, TXT(GUARDANDO_LO_ANTERIOR_UN_MOMENTO));
        return nullptr;
    }
    BaseDatos *bd = ui_bd_datos();
    if (!bd) {
        mensaje(info, C_ROJO, ui_bd_por_que_no());
        return nullptr;
    }
    olvidar_op();
    s_op_sig = bd->siguiente;
    return bd;
}

static bool lanzar_guardado(lv_obj_t *info, PantallaId despues, void (*tras)())
{
    s_op_info = info;
    s_op_tras = tras;
    if (!ui_bd_guardar_util(deshacer_op, guardado_op)) {
        deshacer_op();
        mensaje(info, C_ROJO, TXT(NO_HAY_MEMORIA_PARA_GUARDAR_O_LA));
        return false;
    }
    s_guardando = true;
    s_op_despues = despues;
    s_op_desde = pantalla_actual();
    mensaje(info, C_TEXTO2, TXT(GUARDANDO_2));
    return true;
}

static bool guardar_ajuste_bd(uint8_t preguntar, uint32_t lugar, lv_obj_t *info, PantallaId despues, void (*tras)())
{
    BaseDatos *bd = preparar_op(info);
    if (!bd) return false;
    s_op = OA_AJUSTE;
    s_op_preguntar = bd->wifi_preguntar;
    s_op_lugar = bd->tiempo_lugar;
    bd->wifi_preguntar = preguntar;
    bd->tiempo_lugar = lugar;
    return lanzar_guardado(info, despues, tras);
}

// =====================================================================================================
// El Wi-Fi: pedir, recoger y aplicar (hora y tiempo)
// =====================================================================================================
enum Quien : uint8_t { Q_NADIE = 0, Q_AUTO, Q_TIEMPO, Q_HORA, Q_PROBAR, Q_BUSCAR };
static Quien s_quien = Q_NADIE;
static uint32_t s_net_num = 0;
static ResultadoNet *s_res = nullptr;   // en la PSRAM (lleva los nombres de las redes vistas)

struct DatoTiempo {
    bool hay;
    float temp;
    int codigo;
    uint32_t t_ms;     // millis() de cuando llegó
    int64_t hora;      // hora Unix de cuando llegó (0 si no había hora)
};
static DatoTiempo s_tiempo;
static char s_tiempo_motivo[64] = "";   // si no hay dato: por qué (sale en la pantalla principal; "" = «Sin datos»)
static bool s_hubo_intento = false, s_ult_ok = false;
static uint32_t s_t_intento = 0;
static char s_net_msg[200] = "";   // lo que pasó la última vez (para las pantallas de Configuración)
static lv_color_t s_net_color;

static void refrescar_buscar();
static void refrescar_tiempo();

// ¿Dónde mirar el tiempo? La posición del GPS de este arranque o un lugar guardado; redondeado a 1
// decimal (~10 km) ANTES de salir de aquí.
static bool posicion_tiempo(double *lat, double *lon, char *por_que, size_t n)
{
    BaseDatos *bd = ui_bd_datos();
    if (!bd) {
        snprintf(por_que, n, TXT(LA_BOVEDA_NO_ESTA_ABIERTA));
        return false;
    }
    double la = 0, lo = 0;
    if (bd->tiempo_lugar) {
        int i = bd->indice_lugar(bd->tiempo_lugar);
        if (i < 0) {
            snprintf(por_que, n, TXT(EL_LUGAR_ELEGIDO_YA_NO_EXISTE));
            return false;
        }
        la = bd->lugares[i].lat_e7 / 1e7;
        lo = bd->lugares[i].lon_e7 / 1e7;
    } else if (!gps_ultima_posicion(&la, &lo)) {
        snprintf(por_que, n, TXT(SIN_POSICION_DEL_GPS));
        return false;
    }
    *lat = net_decimas(la) / 10.0;
    *lon = net_decimas(lo) / 10.0;
    return true;
}

static bool hay_redes()
{
    BaseDatos *bd = ui_bd_datos();
    return bd && !bd->redes.empty();
}

// Lanza una operación del Wi-Fi. Las contraseñas de las redes se copian a la PSRAM solo un momento
// (net_lanzar hace su propia copia) y se borran enseguida.
static bool lanzar(Quien q, NetOp op, bool con_ntp, bool con_tiempo, char *por_que, size_t n)
{
    if (net_ocupado() || s_quien != Q_NADIE) {
        snprintf(por_que, n, TXT(EL_WI_FI_YA_ESTA_TRABAJANDO));
        return false;
    }
    BaseDatos *bd = ui_bd_datos();
    if (op == NETOP_CONECTAR && (!bd || bd->redes.empty())) {
        snprintf(por_que, n, TXT(NO_HAY_REDES_GUARDADAS));
        return false;
    }
    PeticionNet *p = (PeticionNet *)mem_reservar(sizeof(PeticionNet));
    if (!p) {
        snprintf(por_que, n, TXT(SIN_MEMORIA_PARA_EL_WI_FI));
        return false;
    }
    memset(p, 0, sizeof(*p));
    p->op = op;
    if (op == NETOP_CONECTAR) {
        for (const RedWifi &r : bd->redes) {
            if (p->n_redes >= NET_MAX_REDES) break;
            snprintf(p->ssid[p->n_redes], sizeof(p->ssid[0]), "%s", r.ssid.c());
            snprintf(p->clave[p->n_redes], sizeof(p->clave[0]), "%s", r.clave.c());
            p->n_redes++;
        }
        p->con_ntp = con_ntp;
        if (con_tiempo) {
            char m[64];
            p->con_tiempo = posicion_tiempo(&p->lat, &p->lon, m, sizeof(m));
        }
    }
    bool ok = net_lanzar(*p);
    mem_liberar(p);   // (se borra al soltarlo: lleva las contraseñas)
    if (!ok) {
        snprintf(por_que, n, TXT(NO_SE_PUDO_ENCENDER_EL_WI_FI_2));
        return false;
    }
    s_net_num = net_numero();
    s_quien = q;
    if (q == Q_AUTO || q == Q_TIEMPO || q == Q_PROBAR || q == Q_HORA) {
        s_hubo_intento = true;
        s_t_intento = millis();
    }
    return true;
}

static void anadir(char *b, size_t n, const char *t)
{
    size_t u = strlen(b);
    if (u < n) snprintf(b + u, n - u, "%s%s", u ? " " : "", t);
}

// Aplica lo que trajo el Wi-Fi: la hora (si el origen es NTP) y el tiempo. Y lo cuenta.
static void aplicar(const ResultadoNet &r, Quien q)
{
    char t[160];
    s_net_msg[0] = 0;
    s_net_color = C_VERDE;
    if (r.op == NETOP_BUSCAR) {
        if (!r.encendido) {
            snprintf(s_net_msg, sizeof(s_net_msg), "%s", r.msg[0] ? r.msg : TXT(NO_SE_PUDO_ENCENDER_EL_WI_FI));
            s_net_color = C_ROJO;
        } else {
            snprintf(s_net_msg, sizeof(s_net_msg), TXT(REDES_ENCONTRADAS_EL_WI_FI_YA), r.n_vistas);
        }
        return;
    }
    BaseDatos *bd = ui_bd_datos();
    if (!r.conectada) {
        snprintf(s_net_msg, sizeof(s_net_msg), "%s", r.msg[0] ? r.msg : TXT(NO_SE_PUDO_CONECTAR));
        s_net_color = C_AMBAR;
        snprintf(s_tiempo_motivo, sizeof(s_tiempo_motivo), "%s",
                 r.red < 0 ? (bd && bd->redes.empty() ? TXT(SIN_REDES_GUARDADAS) : TXT(SIN_RED_GUARDADA_CERCA)) : TXT(SIN_CONEXION));
        s_ult_ok = false;
        return;
    }
    char nombre[NET_SSID_MAX * 2 + 1] = "?";
    if (bd && r.red >= 0) {
        // (el nombre, de la bóveda: la petición ya se borró)
        int k = 0;
        for (const RedWifi &x : bd->redes)
            if (k++ == r.red) saneado(x.ssid.c(), nombre, sizeof(nombre));
    }
    snprintf(t, sizeof(t), TXT(CONECTADO_A_SENAL), nombre, net_senal(r.rssi));
    anadir(s_net_msg, sizeof(s_net_msg), t);
    if (r.ntp_ok) {
        int64_t ahora_ms = r.ntp_unix_ms + (int64_t)(millis() - r.ntp_millis);
        if (hora_origen() == HORA_NTP && hora_poner_ntp(ahora_ms)) anadir(s_net_msg, sizeof(s_net_msg), TXT(HORA_PUESTA_POR_INTERNET));
        else anadir(s_net_msg, sizeof(s_net_msg), TXT(HORA_DE_INTERNET_BIEN));
    } else if (q == Q_HORA || hora_origen() == HORA_NTP) {
        snprintf(t, sizeof(t), TXT(HORA_DE_INTERNET), ntp_texto(r.ntp_res));
        anadir(s_net_msg, sizeof(s_net_msg), t);
        s_net_color = C_AMBAR;
    }
    if (r.tiempo_ok) {
        s_tiempo.hay = true;
        s_tiempo.temp = r.temp;
        s_tiempo.codigo = r.codigo;
        s_tiempo.t_ms = millis();
        s_tiempo.hora = hora_valida() ? (int64_t)time(nullptr) : 0;
        char c[16];
        con_coma(r.temp, 1, c, sizeof(c));
        snprintf(t, sizeof(t), TXT(TIEMPO_C), c, net_texto_wmo(r.codigo));
        anadir(s_net_msg, sizeof(s_net_msg), t);
    } else if (r.msg[0]) {
        anadir(s_net_msg, sizeof(s_net_msg), r.msg);
        s_net_color = C_AMBAR;
        snprintf(s_tiempo_motivo, sizeof(s_tiempo_motivo), TXT(SIN_RESPUESTA_DEL_TIEMPO));
    }
    anadir(s_net_msg, sizeof(s_net_msg), TXT(WI_FI_APAGADO));
    s_ult_ok = r.tiempo_ok || r.ntp_ok;
}

// La pantalla principal se ve: si el tiempo tiene más de 30 min (o la hora es de Internet y
// toca), se actualiza solo, con una red autorizada cerca. Si así se eligió, se pregunta antes.
static bool s_preg_ntp = false, s_preg_tiempo = false;
static bool s_inicio_pendiente = false;   // se vio el menú con la bóveda aún abriéndose

static void permiso_si()
{
    char m[96];
    if (!lanzar(Q_AUTO, NETOP_CONECTAR, s_preg_ntp, s_preg_tiempo, m, sizeof(m))) snprintf(s_tiempo_motivo, sizeof(s_tiempo_motivo), TXT(WI_FI_OCUPADO));
}

static void permiso_no() { snprintf(s_tiempo_motivo, sizeof(s_tiempo_motivo), "%s", s_tiempo.hay ? "" : TXT(SIN_DATOS)); }

void ui_ajustes_inicio_visto()
{
    s_inicio_pendiente = false;
    if (!auth_sesion_abierta() || net_ocupado() || s_quien != Q_NADIE || D_INICIO.abierto) return;
    BaseDatos *bd = ui_bd_datos();
    if (!bd) {   // (justo tras entrar, la base de datos aún se lee: se mira en cuanto esté)
        s_inicio_pendiente = true;
        return;
    }
    if (bd->redes.empty()) {
        if (!s_tiempo.hay) snprintf(s_tiempo_motivo, sizeof(s_tiempo_motivo), TXT(SIN_REDES_WI_FI_GUARDADAS));
        return;
    }
    uint32_t ahora = millis();
    bool tiempo_viejo = !s_tiempo.hay || ahora - s_tiempo.t_ms > TIEMPO_VIEJO_MS;
    bool ntp = hora_origen() == HORA_NTP;
    bool ntp_falta = ntp && (hora_fuente() != FUENTE_NTP || hora_ms_desde_ajuste() > NTP_VIEJO_MS);
    if (!tiempo_viejo && !ntp_falta) return;
    if (s_hubo_intento && ahora - s_t_intento < (s_ult_ok ? TIEMPO_VIEJO_MS : REINTENTO_MAL_MS)) return;
    double la, lo;
    char m[64];
    bool con_tiempo = tiempo_viejo && posicion_tiempo(&la, &lo, m, sizeof(m));
    if (tiempo_viejo && !con_tiempo && !s_tiempo.hay) snprintf(s_tiempo_motivo, sizeof(s_tiempo_motivo), "%s", m);
    if (!con_tiempo && !ntp_falta) return;
    s_hubo_intento = true;
    s_t_intento = ahora;
    s_preg_ntp = ntp;
    s_preg_tiempo = con_tiempo;
    if (bd->wifi_preguntar) {
        const char *q = !con_tiempo ? TXT(ENCENDER_EL_WI_FI_UN_MOMENTO)
                        : ntp      ? TXT(ENCENDER_EL_WI_FI_UN_MOMENTO_2)
                                   : TXT(ENCENDER_EL_WI_FI_UN_MOMENTO_3);
        dlg_abrir(D_INICIO, q, TXT(SI_CONECTAR), permiso_si, TXT(AHORA_NO), permiso_no, nullptr,
                  nullptr);
        return;
    }
    permiso_si();
}

static void inicio_oculto() { dlg_cerrar(D_INICIO); }

void ui_ajustes_tiempo(TiempoInicio *t)
{
    memset(t, 0, sizeof(*t));
    bool trabajando = net_ocupado() && (s_quien == Q_AUTO || s_quien == Q_TIEMPO || s_quien == Q_PROBAR);
    if (s_tiempo.hay) {
        t->hay = true;
        t->ico = net_icono_wmo(s_tiempo.codigo);
        t->grados = (int)lroundf(s_tiempo.temp);
        if (trabajando) {
            snprintf(t->linea, sizeof(t->linea), TXT(ACTUALIZANDO));
        } else if (s_tiempo.hora) {
            char h[12];
            hora_local_txt(s_tiempo.hora, h, sizeof(h));
            snprintf(t->linea, sizeof(t->linea), "%s · %s", net_texto_wmo(s_tiempo.codigo), h);
        } else {
            snprintf(t->linea, sizeof(t->linea), "%s", net_texto_wmo(s_tiempo.codigo));
        }
    } else {
        snprintf(t->linea, sizeof(t->linea), "%s", trabajando ? TXT(ACTUALIZANDO) : s_tiempo_motivo[0] ? s_tiempo_motivo : TXT(SIN_DATOS));
    }
}

const char *ui_ajustes_sin_hora()
{
    switch (hora_origen()) {
    case HORA_NTP: return TXT(ESPERANDO_LA_HORA_DE_INTERNET);
    case HORA_MANUAL: return TXT(PON_LA_HORA_EN_CONFIGURACION);
    default: return TXT(ESPERANDO_LA_HORA_DEL_GPS);
    }
}

// =====================================================================================================
// Wi-Fi
// =====================================================================================================
static lv_obj_t *s_wf_lista, *s_wf_preg_tit, *s_wf_fijos[4], *s_wf_probar, *s_wf_atras, *s_wf_titulo_lista;
static PantallaId s_rd_volver = P_AJ_WIFI;
static void abrir_red(uint32_t id, const char *ssid_nuevo, PantallaId volver);

static void texto_preguntar()
{
    BaseDatos *bd = ui_bd_datos();
    lv_label_set_text(s_wf_preg_tit, bd && bd->wifi_preguntar ? TXT(CONECTARSE_PREGUNTANDO_ANTES) : TXT(CONECTARSE_SOLO_SIN_PREGUNTAR));
}

static void red_fila_cb(lv_event_t *e) { abrir_red((uint32_t)(uintptr_t)lv_event_get_user_data(e), nullptr, P_AJ_WIFI); }

static void rehacer_wifi()
{
    lv_obj_clean(s_wf_lista);
    BaseDatos *bd = ui_bd_datos();
    char t[80];
    snprintf(t, sizeof(t), TXT(REDES_GUARDADAS_DE), bd ? (unsigned)bd->redes.size() : 0u, (unsigned)BD_MAX_REDES);
    lv_label_set_text(s_wf_titulo_lista, t);
    if (bd) {
        for (const RedWifi &r : bd->redes) {
            char n[NET_SSID_MAX * 2 + 1];
            saneado(r.ssid.c(), n, sizeof(n));
            fila(s_wf_lista, nullptr, LV_SYMBOL_WIFI, C_TURQUESA, n, r.clave.vacio() ? TXT(ABIERTA_SIN_CONTRASENA) : TXT(CON_CONTRASENA),
                 red_fila_cb, (void *)(uintptr_t)r.id);
        }
    }
    if (!bd || bd->redes.empty()) parrafo(s_wf_lista, T_PEQ, C_TEXTO2, bd ? TXT(NINGUNA_TODAVIA_BUSCA_LAS_REDES) : ui_bd_por_que_no());
    texto_preguntar();
    lv_obj_t *despues[1] = {s_wf_probar};
    grupo_en_orden(pantalla(P_AJ_WIFI).grp, s_wf_fijos, 3, s_wf_lista, despues, 1, s_wf_atras);
}

static void wf_buscar_cb(lv_event_t *)
{
    mostrar(P_AJ_BUSCAR);
}

static void wf_anadir_cb(lv_event_t *) { abrir_red(0, "", P_AJ_WIFI); }

static void wf_preguntar_cb(lv_event_t *)
{
    BaseDatos *bd = ui_bd_datos();
    if (!bd) {
        mensaje(s_wf_estado, C_ROJO, ui_bd_por_que_no());
        return;
    }
    guardar_ajuste_bd(bd->wifi_preguntar ? 0 : 1, bd->tiempo_lugar, s_wf_estado, P_N, texto_preguntar);
    texto_preguntar();
}

static void wf_probar_cb(lv_event_t *)
{
    char m[96];
    bool ntp = true;   // (también para ver que hay Internet, aunque el origen de la hora no sea NTP)
    if (lanzar(Q_PROBAR, NETOP_CONECTAR, ntp, true, m, sizeof(m)))
        mensaje(s_wf_estado, C_TEXTO2, TXT(PROBANDO_EL_WI_FI_SE_ENCIENDE));
    else mensaje(s_wf_estado, C_AMBAR, m);
}

static void al_mostrar_wifi()
{
    rehacer_wifi();
    if (!(s_quien == Q_PROBAR && net_ocupado()) && !s_guardando) pintar(s_wf_estado, C_TEXTO2, "");
}

static void crear_wifi()
{
    Pantalla &p = nueva_pantalla(P_AJ_WIFI, P_AJUSTES);
    s_wf_atras = cabecera(p, LV_SYMBOL_WIFI, NO_T("Wi-Fi"), C_TURQUESA);
    lv_obj_t *c = cuerpo(p, false);
    parrafo(c, T_PEQ, C_TEXTO2,
            TXT(EL_WI_FI_ESTA_APAGADO_SE));
    lv_obj_t *k = columna(c);
    s_wf_fijos[0] = fila(k, p.grp, LV_SYMBOL_REFRESH, C_TURQUESA, TXT(BUSCAR_REDES_CERCANAS), TXT(PARA_ANADIR_UNA), wf_buscar_cb, nullptr);
    s_wf_fijos[1] = fila(k, p.grp, LV_SYMBOL_PLUS, C_TURQUESA, TXT(ANADIR_UNA_RED_A_MANO), TXT(SI_NO_APARECE_AL_BUSCAR_RED),
                         wf_anadir_cb, nullptr);
    s_wf_fijos[2] = fila(k, p.grp, LV_SYMBOL_BELL, C_AMBAR, "", TXT(TOCA_PARA_CAMBIARLO), wf_preguntar_cb, nullptr, &s_wf_preg_tit);
    s_wf_estado = parrafo(c, T_NORMAL, C_TEXTO2, "");
    s_wf_titulo_lista = seccion(c, "");
    s_wf_lista = columna(c);
    lv_obj_t *k2 = columna(c);
    s_wf_probar = fila(k2, p.grp, LV_SYMBOL_LOOP, C_VERDE, TXT(PROBAR_LA_CONEXION),
                       TXT(SE_CONECTA_A_LA_RED_GUARDADA_CON), wf_probar_cb, nullptr);
    lv_group_add_obj(p.grp, s_wf_atras);
    p.al_mostrar = al_mostrar_wifi;
}

// --- Redes cercanas -------------------------------------------------------------------------------------
static lv_obj_t *s_bu_lista, *s_bu_otra, *s_bu_atras, *s_bu_gira;
static uint8_t s_bu_n = 0;
static RedVista s_bu_vistas[NET_MAX_VISTAS];

static void bu_fila_cb(lv_event_t *e)
{
    int i = (int)(uintptr_t)lv_event_get_user_data(e);
    if (i < 0 || i >= s_bu_n) return;
    BaseDatos *bd = ui_bd_datos();
    int ya = bd ? bd->indice_red_ssid(s_bu_vistas[i].ssid) : -1;
    if (ya >= 0) abrir_red(bd->redes[ya].id, nullptr, P_AJ_BUSCAR);
    else abrir_red(0, s_bu_vistas[i].ssid, P_AJ_BUSCAR);
}

static void refrescar_buscar()
{
    lv_obj_clean(s_bu_lista);
    BaseDatos *bd = ui_bd_datos();
    for (int i = 0; i < s_bu_n; i++) {
        char n[NET_SSID_MAX * 2 + 1], sub[96];
        saneado(s_bu_vistas[i].ssid, n, sizeof(n));
        bool guardada = bd && bd->indice_red_ssid(s_bu_vistas[i].ssid) >= 0;
        snprintf(sub, sizeof(sub), TXT(SENAL), net_senal(s_bu_vistas[i].rssi),
                 s_bu_vistas[i].abierta ? TXT(ABIERTA) : TXT(CON_CONTRASENA_2), guardada ? TXT(YA_GUARDADA) : "");
        fila(s_bu_lista, nullptr, LV_SYMBOL_WIFI, guardada ? C_VERDE : C_TURQUESA, n, sub, bu_fila_cb, (void *)(uintptr_t)i);
    }
    lv_obj_t *antes[1] = {s_bu_otra};
    grupo_en_orden(pantalla(P_AJ_BUSCAR).grp, antes, 1, s_bu_lista, nullptr, 0, s_bu_atras);
}

static void empezar_busqueda()
{
    char m[96];
    if (lanzar(Q_BUSCAR, NETOP_BUSCAR, false, false, m, sizeof(m))) {
        mensaje(s_bu_estado, C_TEXTO2, TXT(BUSCANDO_REDES_EL_WI_FI_SE));
        ver(s_bu_gira, true);
        activo(s_bu_otra, false);
    } else {
        mensaje(s_bu_estado, C_AMBAR, m);
    }
}

static void bu_otra_cb(lv_event_t *) { empezar_busqueda(); }

static void al_mostrar_buscar()
{
    // Al venir de la lista de redes, se busca; al volver del editor, se deja lo que había.
    if (pantalla_anterior() == P_AJ_WIFI && !(s_quien == Q_BUSCAR && net_ocupado())) {
        s_bu_n = 0;
        refrescar_buscar();
        empezar_busqueda();
    } else {
        refrescar_buscar();
    }
}

static void crear_buscar()
{
    Pantalla &p = nueva_pantalla(P_AJ_BUSCAR, P_AJ_WIFI);
    s_bu_atras = cabecera(p, LV_SYMBOL_WIFI, TXT(REDES_CERCANAS), C_TURQUESA);
    lv_obj_t *c = cuerpo(p, false);
    lv_obj_t *f = fila_botones(c);
    s_bu_otra = boton(f, p.grp, TXT(BUSCAR_OTRA_VEZ), bu_otra_cb);
    s_bu_gira = ruedecita(f);
    s_bu_estado = parrafo(c, T_NORMAL, C_TEXTO2, "");
    parrafo(c, T_PEQ, C_TEXTO2, TXT(TOCA_UNA_RED_PARA_GUARDARLA_TE));
    s_bu_lista = columna(c);
    lv_group_add_obj(p.grp, s_bu_atras);
    p.al_mostrar = al_mostrar_buscar;
}

// --- Editor de una red ------------------------------------------------------------------------------------
static lv_obj_t *s_rd_ssid, *s_rd_clave, *s_rd_info, *s_rd_guardar, *s_rd_borrar, *s_rd_cab;
static uint32_t s_rd_id = 0;   // 0 = nueva
static Texto s_rd_orig[2];      // lo que había al abrir (para saber si hay cambios)
static PantallaId s_rd_destino = P_AJ_WIFI;

static void abrir_red(uint32_t id, const char *ssid_nuevo, PantallaId volver)
{
    BaseDatos *bd = ui_bd_datos();
    if (!bd) {
        mensaje(s_wf_estado, C_ROJO, ui_bd_por_que_no());
        return;
    }
    int i = id ? bd->indice_red(id) : -1;
    s_rd_id = i >= 0 ? id : 0;
    s_rd_volver = volver;
    pantalla(P_AJ_RED).padre = volver;
    const char *ss = i >= 0 ? bd->redes[i].ssid.c() : (ssid_nuevo ? ssid_nuevo : "");
    const char *k = i >= 0 ? bd->redes[i].clave.c() : "";
    poner_en_campo(s_rd_ssid, ss);
    poner_en_campo(s_rd_clave, k);
    s_rd_orig[0].poner(txt(s_rd_ssid), BD_MAX_SSID);
    s_rd_orig[1].poner(txt(s_rd_clave), BD_MAX_CLAVE_WIFI);
    lv_label_set_text(s_rd_cab, i >= 0 ? TXT(RED_GUARDADA) : TXT(RED_NUEVA));
    ver(s_rd_borrar, i >= 0);
    s_rd_descartar = false;
    pintar(s_rd_info, C_TEXTO2, "");
    mostrar(P_AJ_RED);
    lv_group_focus_obj(ss[0] && i < 0 ? s_rd_clave : s_rd_ssid);
}

static bool rd_hay_cambios()
{
    return strcmp(txt(s_rd_ssid), s_rd_orig[0].c()) != 0 || strcmp(txt(s_rd_clave), s_rd_orig[1].c()) != 0;
}

static bool rd_guardar(PantallaId despues)
{
    BaseDatos *bd = preparar_op(s_rd_info);
    if (!bd) return false;
    const char *ss = txt(s_rd_ssid), *k = txt(s_rd_clave);
    ErrorRed e = net_validar_red(ss, k);
    if (e != RED_VALIDA) {
        mensaje(s_rd_info, C_ROJO, net_texto_error_red(e));
        return false;
    }
    int idx = s_rd_id ? bd->indice_red(s_rd_id) : -1;
    int dup = bd->indice_red_ssid(ss);
    if (dup >= 0 && dup != idx) {
        mensaje(s_rd_info, C_ROJO, TXT(YA_HAY_UNA_RED_GUARDADA_CON_ESE));
        return false;
    }
    if (idx < 0 && bd->redes.size() >= BD_MAX_REDES) {
        mensaje(s_rd_info, C_ROJO, TXT(YA_HAY_20_REDES_GUARDADAS_BORRA));
        return false;
    }
    RedWifi x;
    x.id = idx >= 0 ? bd->redes[idx].id : bd->nuevo_id();
    x.mod = ui_bd_ahora();
    if (!x.ssid.poner(ss, BD_MAX_SSID) || !x.clave.poner(k, BD_MAX_CLAVE_WIFI)) {
        bd->siguiente = s_op_sig;
        mensaje(s_rd_info, C_ROJO, TXT(SIN_MEMORIA_NO_SE_HA_GUARDADO));
        return false;
    }
    if (idx >= 0) {
        s_op = OA_RED_CAMBIO;
        s_op_idx = idx;
        s_op_red = std::move(bd->redes[idx]);
        bd->redes[idx] = std::move(x);
    } else {
        s_op = OA_RED_NUEVA;
        bd->redes.push_back(std::move(x));
    }
    return lanzar_guardado(s_rd_info, despues, nullptr);
}

static void rd_guardar_cb(lv_event_t *) { rd_guardar(P_AJ_WIFI); }

static void rd_borrar_si()
{
    BaseDatos *bd = preparar_op(s_rd_info);
    if (!bd) return;
    int idx = bd->indice_red(s_rd_id);
    if (idx < 0) return;
    s_op = OA_RED_BORRA;
    s_op_idx = idx;
    s_op_red = std::move(bd->redes[idx]);
    bd->redes.erase(bd->redes.begin() + idx);
    lanzar_guardado(s_rd_info, P_AJ_WIFI, nullptr);
}

static void rd_borrar_cb(lv_event_t *)
{
    dlg_abrir(D_RED, TXT(BORRAR_ESTA_RED_EL_T_DECK_YA_NO), TXT(BORRAR_4), rd_borrar_si,
              NO_T(LV_SYMBOL_CLOSE "  No"), nullptr, nullptr, nullptr);
}

static void rd_dlg_guardar() { rd_guardar(s_rd_destino); }
static void rd_dlg_descartar()
{
    s_rd_descartar = true;
    mostrar(s_rd_destino);
}

static bool rd_puede_salir(PantallaId destino)
{
    if (s_rd_descartar || s_guardando || !rd_hay_cambios()) return true;
    if (D_RED.abierto) {   // Atrás con el diálogo abierto = seguir editando
        dlg_cerrar(D_RED);
        return false;
    }
    s_rd_destino = destino;
    dlg_abrir(D_RED, TXT(GUARDAR_O_DESCARTAR_CAMBIOS), TXT(GUARDAR), rd_dlg_guardar, TXT(DESCARTAR_2),
              rd_dlg_descartar, TXT(SEGUIR_EDITANDO), nullptr);
    return false;
}

static void al_ocultar_red()
{
    dlg_cerrar(D_RED);
    borrar_campo(s_rd_clave);   // la contraseña fuera de la RAM al salir
    borrar_campo(s_rd_ssid);
    s_rd_orig[0].liberar();
    s_rd_orig[1].liberar();
}

static void crear_red()
{
    Pantalla &p = nueva_pantalla(P_AJ_RED, P_AJ_WIFI);
    lv_obj_t *atras = cabecera(p, LV_SYMBOL_WIFI, TXT(RED_NUEVA), C_TURQUESA, &s_rd_cab);
    lv_obj_t *c = cuerpo(p, true);
    parrafo(c, T_NORMAL, C_TURQUESA, TXT(NOMBRE_DE_LA_RED_SSID));
    s_rd_ssid = crear_campo(c, p.grp, false, TXT(NOMBRE_EXACTO_MAYUSCULAS), NET_SSID_MAX);
    parrafo(c, T_NORMAL, C_TURQUESA, TXT(CONTRASENA_DEL_WI_FI));
    s_rd_clave = crear_campo(c, p.grp, true, TXT(VACIA_SI_LA_RED_ES_ABIERTA), NET_CLAVE_MAX);
    parrafo(c, T_PEQ, C_TEXTO2, TXT(SE_GUARDA_CIFRADA_EN_LA_BOVEDA));
    lv_obj_t *f = fila_botones(c);
    s_rd_guardar = boton(f, p.grp, TXT(GUARDAR), rd_guardar_cb);
    s_rd_borrar = boton(f, p.grp, TXT(BORRAR_4), rd_borrar_cb);
    s_rd_info = parrafo(c, T_NORMAL, C_TEXTO2, "");
    lv_group_add_obj(p.grp, atras);
    dlg_crear(D_RED, p, P_AJ_RED);
    p.puede_salir = rd_puede_salir;
    p.al_ocultar = al_ocultar_red;
}

// =====================================================================================================
// Hora y zona horaria
// =====================================================================================================
static lv_obj_t *s_ho_ahora, *s_ho_origen_tit, *s_ho_origen_sub, *s_ho_zona_sub, *s_ho_ntp, *s_ho_manual;

static const char *ayuda_origen(OrigenHora o)
{
    switch (o) {
    case HORA_NTP: return TXT(POR_INTERNET_NTP_CON_UNA_RED);
    case HORA_MANUAL: return TXT(LA_PONES_TU_SE_PIERDE_AL_APAGAR);
    default: return TXT(LA_DA_EL_GPS_AL_VER_LOS);
    }
}

static void refrescar_hora()
{
    char t[160];
    if (hora_valida()) {
        time_t a = time(nullptr);
        struct tm lt;
        localtime_r(&a, &lt);
        char f[64];
        idioma_fecha(f, sizeof(f), FECHA_SEMANA_ANYO_SIN_COMA, lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday, lt.tm_wday);
        snprintf(t, sizeof(t), TXT(PUESTA_POR), lt.tm_hour, lt.tm_min, lt.tm_sec, f,
                 hora_texto_fuente(hora_fuente()));
    } else {
        snprintf(t, sizeof(t), TXT(SIN_HORA_TODAVIA), ui_ajustes_sin_hora());
    }
    if (strcmp(lv_label_get_text(s_ho_ahora), t) != 0) lv_label_set_text(s_ho_ahora, t);
}

static void refrescar_hora_opciones()
{
    OrigenHora o = hora_origen();
    char t[64];
    snprintf(t, sizeof(t), TXT(ORIGEN), hora_texto_origen(o));
    lv_label_set_text(s_ho_origen_tit, t);
    poner_sub(s_ho_origen_sub, ayuda_origen(o));
    int z = zona_indice(ajustes_zona_horaria());
    poner_sub(s_ho_zona_sub, z >= 0 ? texto_de(ZONAS[z].nombre) : TXT(OTRA));
    ver(s_ho_ntp, o == HORA_NTP);
    ver(s_ho_manual, o == HORA_MANUAL);
    refrescar_hora();
}

static void ho_origen_cb(lv_event_t *)
{
    OrigenHora o = (OrigenHora)((hora_origen() + 1) % HORA_N);
    if (!ajustes_set_origen_hora((uint8_t)o)) {
        mensaje(s_ho_estado, C_ROJO, TXT(NO_SE_PUDO_GUARDAR_EL_AJUSTE_NVS));
        return;
    }
    hora_set_origen(o);
    pintar(s_ho_estado, C_TEXTO2, "");
    refrescar_hora_opciones();
}

static void ho_zona_cb(lv_event_t *) { mostrar(P_AJ_ZONA); }
static void ho_manual_cb(lv_event_t *) { mostrar(P_AJ_FECHA); }

static void ho_ntp_cb(lv_event_t *)
{
    char m[96];
    if (lanzar(Q_HORA, NETOP_CONECTAR, true, false, m, sizeof(m)))
        mensaje(s_ho_estado, C_TEXTO2, TXT(PIDIENDO_LA_HORA_POR_INTERNET_EL));
    else mensaje(s_ho_estado, C_AMBAR, m);
}

static void al_mostrar_hora()
{
    refrescar_hora_opciones();
    if (!(s_quien == Q_HORA && net_ocupado())) pintar(s_ho_estado, C_TEXTO2, "");
}

static void crear_hora()
{
    Pantalla &p = nueva_pantalla(P_AJ_HORA, P_AJUSTES);
    lv_obj_t *atras = cabecera(p, LV_SYMBOL_BELL, TXT(HORA_Y_ZONA_HORARIA), C_AMBAR);
    lv_obj_t *c = cuerpo(p, false);
    s_ho_ahora = parrafo(c, T_NORMAL, C_TEXTO, "");
    lv_obj_t *k = columna(c);
    fila(k, p.grp, LV_SYMBOL_GPS, C_AMBAR, "", "", ho_origen_cb, nullptr, &s_ho_origen_tit, &s_ho_origen_sub);
    fila(k, p.grp, LV_SYMBOL_HOME, C_AMBAR, TXT(ZONA_HORARIA), "", ho_zona_cb, nullptr, nullptr, &s_ho_zona_sub);
    s_ho_ntp = fila(k, p.grp, LV_SYMBOL_REFRESH, C_TURQUESA, TXT(PONER_LA_HORA_POR_INTERNET_AHORA), TXT(CON_UNA_RED_GUARDADA_CERCANA),
                    ho_ntp_cb, nullptr);
    s_ho_manual = fila(k, p.grp, LV_SYMBOL_EDIT, C_TURQUESA, TXT(PONER_LA_HORA_A_MANO), TXT(DIA_MES_ANO_HORA_Y_MINUTOS),
                       ho_manual_cb, nullptr);
    s_ho_estado = parrafo(c, T_NORMAL, C_TEXTO2, "");
    parrafo(c, T_PEQ, C_TEXTO2,
            TXT(TOCA_ORIGEN_PARA_CAMBIARLO_SOLO));
    lv_group_add_obj(p.grp, atras);
    p.al_mostrar = al_mostrar_hora;
}

// --- Zona horaria -----------------------------------------------------------------------------------------
static lv_obj_t *s_zo_fila[16];

static void zo_cb(lv_event_t *e)
{
    int i = (int)(uintptr_t)lv_event_get_user_data(e);
    if (i < 0 || (size_t)i >= N_ZONAS) return;
    if (!ajustes_set_zona_horaria(ZONAS[i].posix)) {
        mensaje(s_ho_estado, C_ROJO, TXT(NO_SE_PUDO_GUARDAR_LA_ZONA_NVS));
    } else {
        hora_set_zona(ZONAS[i].posix);
        pintar(s_ho_estado, C_VERDE, TXT(ZONA_HORARIA_CAMBIADA));
    }
    mostrar(P_AJ_HORA);
}

static void al_mostrar_zona()
{
    int z = zona_indice(ajustes_zona_horaria());
    for (size_t i = 0; i < N_ZONAS && i < 16; i++) {
        lv_obj_t *ico = lv_obj_get_child(s_zo_fila[i], 0);
        lv_label_set_text(ico, (int)i == z ? LV_SYMBOL_OK : "");
    }
    if (z >= 0 && z < 16) lv_group_focus_obj(s_zo_fila[z]);
}

static void crear_zona()
{
    Pantalla &p = nueva_pantalla(P_AJ_ZONA, P_AJ_HORA);
    lv_obj_t *atras = cabecera(p, LV_SYMBOL_HOME, TXT(ZONA_HORARIA), C_AMBAR);
    lv_obj_t *c = cuerpo(p, false);
    lv_obj_t *k = columna(c);
    for (size_t i = 0; i < N_ZONAS && i < 16; i++)
        s_zo_fila[i] = fila(k, p.grp, "", C_VERDE, texto_de(ZONAS[i].nombre), nullptr, zo_cb, (void *)(uintptr_t)i);
    parrafo(c, T_PEQ, C_TEXTO2, TXT(EL_CAMBIO_DE_HORA_DE_VERANO_E));
    lv_group_add_obj(p.grp, atras);
    p.al_mostrar = al_mostrar_zona;
}

// --- Hora a mano ------------------------------------------------------------------------------------------
enum CampoFecha : uint8_t { FE_DIA, FE_MES, FE_ANIO, FE_HORA, FE_MIN, FE_N };
static int s_fe[FE_N];
static lv_obj_t *s_fe_val[FE_N], *s_fe_info;

static void fe_pintar()
{
    int dm = dias_del_mes(s_fe[FE_ANIO], s_fe[FE_MES]);
    if (s_fe[FE_DIA] > dm) s_fe[FE_DIA] = dm;
    for (int i = 0; i < FE_N; i++) {
        char t[8];
        snprintf(t, sizeof(t), i == FE_HORA || i == FE_MIN ? "%02d" : "%d", s_fe[i]);
        lv_label_set_text(s_fe_val[i], t);
    }
}

static bool s_fe_largo = false;   // la pulsación en curso ya repitió (al soltar no cuenta otra vez)

static void fe_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_PRESSED) {
        s_fe_largo = false;
        return;
    }
    if (code == LV_EVENT_LONG_PRESSED_REPEAT) s_fe_largo = true;
    else if (s_fe_largo) {   // (LV_EVENT_CLICKED al soltar tras repetir)
        s_fe_largo = false;
        return;
    }
    int v = (int)(uintptr_t)lv_event_get_user_data(e);
    int i = v / 2, d = (v % 2) ? 1 : -1;
    if (i < 0 || i >= FE_N) return;
    static const int MIN[FE_N] = {1, 1, 2025, 0, 0}, MAX[FE_N] = {31, 12, 2037, 23, 59};
    int max = i == FE_DIA ? dias_del_mes(s_fe[FE_ANIO], s_fe[FE_MES]) : MAX[i];
    int x = s_fe[i] + d;
    if (x > max) x = MIN[i];
    if (x < MIN[i]) x = max;
    s_fe[i] = x;
    fe_pintar();
}

static void fe_guardar_cb(lv_event_t *)
{
    int64_t u = 0;
    if (!hora_local_a_utc(s_fe[FE_ANIO], s_fe[FE_MES], s_fe[FE_DIA], s_fe[FE_HORA], s_fe[FE_MIN], &u)) {
        mensaje(s_fe_info, C_ROJO, TXT(ESA_FECHA_U_HORA_NO_EXISTE));
        return;
    }
    if (!hora_poner_manual(u)) {
        mensaje(s_fe_info, C_ROJO, TXT(EL_ORIGEN_DE_LA_HORA_YA_NO_ES));
        return;
    }
    pintar(s_ho_estado, C_VERDE, TXT(HORA_PUESTA_A_MANO_2));
    mostrar(P_AJ_HORA);
}

static void al_mostrar_fecha()
{
    time_t a = time(nullptr);
    struct tm lt;
    localtime_r(&a, &lt);
    if (hora_valida() && lt.tm_year + 1900 >= 2025 && lt.tm_year + 1900 <= 2037) {
        s_fe[FE_DIA] = lt.tm_mday;
        s_fe[FE_MES] = lt.tm_mon + 1;
        s_fe[FE_ANIO] = lt.tm_year + 1900;
        s_fe[FE_HORA] = lt.tm_hour;
        s_fe[FE_MIN] = lt.tm_min;
    } else {
        s_fe[FE_DIA] = 1;
        s_fe[FE_MES] = 1;
        s_fe[FE_ANIO] = 2027;
        s_fe[FE_HORA] = 12;
        s_fe[FE_MIN] = 0;
    }
    fe_pintar();
    pintar(s_fe_info, C_TEXTO2, "");
}

static void crear_fecha()
{
    Pantalla &p = nueva_pantalla(P_AJ_FECHA, P_AJ_HORA);
    lv_obj_t *atras = cabecera(p, LV_SYMBOL_EDIT, TXT(HORA_A_MANO), C_AMBAR);
    lv_obj_t *c = cuerpo(p, false);
    const char *NOMBRE[FE_N] = {TXT(DIA), TXT(MES), TXT(ANO), TXT(HORA), TXT(MINUTOS)};
    for (int i = 0; i < FE_N; i++) {
        lv_obj_t *f = fila_botones(c);
        lv_obj_set_flex_flow(f, LV_FLEX_FLOW_ROW);
        lv_obj_t *l = lv_label_create(f);
        lv_obj_set_style_text_font(l, fuente(T_NORMAL), 0);
        lv_obj_set_style_text_color(l, C_TEXTO2, 0);
        lv_obj_set_width(l, 80);
        lv_label_set_text(l, NOMBRE[i]);
        lv_obj_t *m = boton_texto(f, p.grp, LV_SYMBOL_MINUS, fe_cb, (void *)(uintptr_t)(i * 2));
        lv_obj_add_event_cb(m, fe_cb, LV_EVENT_LONG_PRESSED_REPEAT, (void *)(uintptr_t)(i * 2));
        lv_obj_add_event_cb(m, fe_cb, LV_EVENT_PRESSED, (void *)(uintptr_t)(i * 2));
        s_fe_val[i] = lv_label_create(f);
        lv_obj_set_style_text_font(s_fe_val[i], fuente(T_CAMPO), 0);
        lv_obj_set_width(s_fe_val[i], 64);
        lv_obj_set_style_text_align(s_fe_val[i], LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_t *mas = boton_texto(f, p.grp, LV_SYMBOL_PLUS, fe_cb, (void *)(uintptr_t)(i * 2 + 1));
        lv_obj_add_event_cb(mas, fe_cb, LV_EVENT_LONG_PRESSED_REPEAT, (void *)(uintptr_t)(i * 2 + 1));
        lv_obj_add_event_cb(mas, fe_cb, LV_EVENT_PRESSED, (void *)(uintptr_t)(i * 2 + 1));
    }
    lv_obj_t *f = fila_botones(c);
    boton(f, p.grp, TXT(PONER_ESTA_HORA), fe_guardar_cb);
    s_fe_info = parrafo(c, T_NORMAL, C_TEXTO2, "");
    parrafo(c, T_PEQ, C_TEXTO2, TXT(HORA_DE_LA_ZONA_ELEGIDA_SE));
    lv_group_add_obj(p.grp, atras);
    p.al_mostrar = al_mostrar_fecha;
}

// =====================================================================================================
// Tiempo
// =====================================================================================================
static lv_obj_t *s_ti_ico, *s_ti_dato, *s_ti_lugar_sub;

static void refrescar_tiempo()
{
    char t[160];
    if (s_tiempo.hay) {
        char c[16], h[12] = "";
        con_coma(s_tiempo.temp, 1, c, sizeof(c));
        uint32_t min = (millis() - s_tiempo.t_ms) / MIN_MS;
        if (s_tiempo.hora) hora_local_txt(s_tiempo.hora, h, sizeof(h));
        if (s_tiempo.hora)
            snprintf(t, sizeof(t), TXT(C_ACTUALIZADO_A_LAS_HACE_MIN), c, net_texto_wmo(s_tiempo.codigo), h,
                     (unsigned long)min);
        else snprintf(t, sizeof(t), TXT(C_ACTUALIZADO_HACE_MIN), c, net_texto_wmo(s_tiempo.codigo), (unsigned long)min);
        IconoTiempo i = net_icono_wmo(s_tiempo.codigo);
        lv_label_set_text(s_ti_ico, i == TIEMPO_SOL ? ICO_SOL : i == TIEMPO_LLUVIA ? ICO_LLUVIA : ICO_SOLNUBE);
        lv_obj_set_style_text_color(s_ti_ico, i == TIEMPO_SOL ? C_AMBAR : i == TIEMPO_LLUVIA ? C_TURQUESA : C_TEXTO, 0);
    } else {
        snprintf(t, sizeof(t), TXT(SIN_DATOS_TODAVIA), s_tiempo_motivo[0] ? s_tiempo_motivo : TXT(SIN_ACTUALIZAR));
        lv_label_set_text(s_ti_ico, ICO_SOLNUBE);
        lv_obj_set_style_text_color(s_ti_ico, C_TEXTO2, 0);
    }
    if (strcmp(lv_label_get_text(s_ti_dato), t) != 0) lv_label_set_text(s_ti_dato, t);
    BaseDatos *bd = ui_bd_datos();
    char l[96];
    snprintf(l, sizeof(l), "%s", TXT(POSICION_DEL_GPS_REDONDEADA_A_10));
    if (bd && bd->tiempo_lugar) {
        int i = bd->indice_lugar(bd->tiempo_lugar);
        if (i >= 0) {
            char n[BD_MAX_NOMBRE_UT * 4 + 1];
            saneado(bd->lugares[i].nombre.c(), n, sizeof(n));
            snprintf(l, sizeof(l), TXT(LUGAR_GUARDADO), n);
        }
    }
    if (strcmp(lv_label_get_text(s_ti_lugar_sub), l) != 0) poner_sub(s_ti_lugar_sub, l);
}

static void ti_lugar_cb(lv_event_t *) { mostrar(P_AJ_TIEMPO_LUGAR); }

static void ti_actualizar_cb(lv_event_t *)
{
    char m[96];
    double la, lo;
    if (!posicion_tiempo(&la, &lo, m, sizeof(m))) {
        char t[160];
        snprintf(t, sizeof(t), TXT(ELIGE_UN_LUGAR_GUARDADO_O_ESPERA), m);
        mensaje(s_ti_estado, C_AMBAR, t);
        return;
    }
    if (lanzar(Q_TIEMPO, NETOP_CONECTAR, hora_origen() == HORA_NTP, true, m, sizeof(m)))
        mensaje(s_ti_estado, C_TEXTO2, TXT(ACTUALIZANDO_EL_WI_FI_SE));
    else mensaje(s_ti_estado, C_AMBAR, m);
}

static void al_mostrar_tiempo()
{
    refrescar_tiempo();
    if (!(s_quien == Q_TIEMPO && net_ocupado()) && !s_guardando) pintar(s_ti_estado, C_TEXTO2, "");
}

static void crear_tiempo()
{
    Pantalla &p = nueva_pantalla(P_AJ_TIEMPO, P_AJUSTES);
    lv_obj_t *atras = cabecera(p, LV_SYMBOL_IMAGE, TXT(TIEMPO), C_AMBAR);
    lv_obj_t *c = cuerpo(p, false);
    lv_obj_t *f = fila_botones(c);
    lv_obj_set_flex_flow(f, LV_FLEX_FLOW_ROW);
    s_ti_ico = lv_label_create(f);
    lv_obj_set_style_text_font(s_ti_ico, &font_tiempo_40, 0);
    lv_label_set_text(s_ti_ico, ICO_SOLNUBE);
    s_ti_dato = lv_label_create(f);
    lv_obj_set_flex_grow(s_ti_dato, 1);
    lv_label_set_long_mode(s_ti_dato, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(s_ti_dato, fuente(T_NORMAL), 0);
    lv_label_set_text(s_ti_dato, "");
    lv_obj_t *k = columna(c);
    fila(k, p.grp, LV_SYMBOL_GPS, C_AMBAR, TXT(DONDE), "", ti_lugar_cb, nullptr, nullptr, &s_ti_lugar_sub);
    fila(k, p.grp, LV_SYMBOL_REFRESH, C_TURQUESA, TXT(ACTUALIZAR_AHORA), TXT(CON_UNA_RED_GUARDADA_CERCANA), ti_actualizar_cb, nullptr);
    s_ti_estado = parrafo(c, T_NORMAL, C_TEXTO2, "");
    parrafo(c, T_PEQ, C_TEXTO2,
            TXT(DATOS_DE_OPEN_METEO_SIN_CUENTA));
    lv_group_add_obj(p.grp, atras);
    p.al_mostrar = al_mostrar_tiempo;
}

// --- Lugar del tiempo ---------------------------------------------------------------------------------------
static lv_obj_t *s_tl_lista, *s_tl_atras, *s_tl_info;

static void tl_cb(lv_event_t *e)
{
    uint32_t id = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    BaseDatos *bd = ui_bd_datos();
    if (!bd) return;
    if (bd->tiempo_lugar == id) {
        mostrar(P_AJ_TIEMPO);
        return;
    }
    s_tiempo.hay = false;   // el dato era de otro sitio
    s_hubo_intento = false;
    guardar_ajuste_bd(bd->wifi_preguntar, id, s_tl_info, P_AJ_TIEMPO, nullptr);
}

static void al_mostrar_tiempo_lugar()
{
    lv_obj_clean(s_tl_lista);
    BaseDatos *bd = ui_bd_datos();
    uint32_t actual = bd ? bd->tiempo_lugar : 0;
    fila(s_tl_lista, nullptr, actual == 0 ? LV_SYMBOL_OK : LV_SYMBOL_GPS, C_VERDE, TXT(POSICION_DEL_GPS), TXT(DONDE_ESTES_REDONDEADA_A_10_KM),
         tl_cb, (void *)(uintptr_t)0);
    if (bd) {
        for (const Lugar &x : bd->lugares) {
            char n[BD_MAX_NOMBRE_UT * 4 + 1];
            saneado(x.nombre.c(), n, sizeof(n));
            fila(s_tl_lista, nullptr, actual == x.id ? LV_SYMBOL_OK : "", C_VERDE, n[0] ? n : TXT(SIN_NOMBRE), nullptr, tl_cb,
                 (void *)(uintptr_t)x.id);
        }
    }
    pintar(s_tl_info, C_TEXTO2, bd && !bd->lugares.empty() ? "" : TXT(PUEDES_GUARDAR_LUGARES_EN));
    grupo_en_orden(pantalla(P_AJ_TIEMPO_LUGAR).grp, nullptr, 0, s_tl_lista, nullptr, 0, s_tl_atras);
}

static void crear_tiempo_lugar()
{
    Pantalla &p = nueva_pantalla(P_AJ_TIEMPO_LUGAR, P_AJ_TIEMPO);
    s_tl_atras = cabecera(p, LV_SYMBOL_GPS, TXT(TIEMPO_DE_DONDE), C_AMBAR);
    lv_obj_t *c = cuerpo(p, false);
    s_tl_lista = columna(c);
    s_tl_info = parrafo(c, T_PEQ, C_TEXTO2, "");
    lv_group_add_obj(p.grp, s_tl_atras);
    p.al_mostrar = al_mostrar_tiempo_lugar;
}

// =====================================================================================================
// Seguridad
// =====================================================================================================
enum AccionSeg : uint8_t { AS_NADA = 0, AS_CONTRASENA, AS_PREGUNTAS, AS_COACCION, AS_CODIGO };
static AccionSeg s_accion = AS_NADA;
static bool s_permiso = false;           // la contraseña actual se acaba de comprobar
static char s_seg_msg[128] = "";
static lv_color_t s_seg_color;
static lv_obj_t *s_se_tit[5], *s_se_info;   // (el 5.º: «Utilidades sin bloqueo», V7)

// Trabajos de la tarea de fondo (PBKDF2): en la PSRAM y borrados al terminar.
enum PedidoSeg : uint8_t { PS_NADA = 0, PS_COMPROBAR, PS_ACTUALIZAR };
static PedidoSeg s_ps_pedido = PS_NADA, s_ps_marcha = PS_NADA;
static uint32_t s_ps_ticket = 0;
static TrabajoComprobar *s_tc = nullptr;
static TrabajoActualizar *s_ta = nullptr;
static uint32_t s_ps_err = 0;
static uint32_t s_espera_hasta = 0;   // retraso tras un fallo (5.2)

static void soltar_trabajos()
{
    if (s_tc) {
        mem_liberar(s_tc);   // (se borra al soltarlo)
        s_tc = nullptr;
    }
    if (s_ta) {
        mem_liberar(s_ta);
        s_ta = nullptr;
    }
}

static void texto_opciones_seg()
{
    const AuthConfig &c = auth_config();
    char t[96];
    snprintf(t, sizeof(t), TXT(FALLOS_ANTES_DE_LA_PREGUNTA), c.limite_fallos);
    lv_label_set_text(s_se_tit[0], t);
    snprintf(t, sizeof(t), TXT(RESPUESTAS_QUE_SE_PUEDEN_FALLAR), c.intentos_pregunta);
    lv_label_set_text(s_se_tit[1], t);
    snprintf(t, sizeof(t), TXT(ESPERA_MAXIMA_ENTRE_INTENTOS_MIN), c.retraso_max_s / 60);
    lv_label_set_text(s_se_tit[2], t);
    snprintf(t, sizeof(t), TXT(BLOQUEO_AUTOMATICO_MIN_SIN), c.bloqueo_s / 60);
    lv_label_set_text(s_se_tit[3], t);
    lv_label_set_text(s_se_tit[4], ui_bd_util_libre() ? TXT(SB_OPCION_SI) : TXT(SB_OPCION_NO));
}

// «Utilidades sin bloqueo» (V7): se guarda cifrada en la bóveda.
static void util_libre_guardada(bool ok)
{
    texto_opciones_seg();
    if (!ok) mensaje(s_se_info, C_ROJO, TXT(NO_SE_PUDO_GUARDAR_EN_LA_MICROSD));
    else mensaje(s_se_info, ui_bd_util_libre() ? C_AMBAR : C_TEXTO2,
                 ui_bd_util_libre() ? TXT(SB_ENCENDIDA_AVISO) : TXT(SB_APAGADA));
}

template <class T> static T siguiente_opc(const T *opc, size_t n, T actual)
{
    for (size_t i = 0; i < n; i++)
        if (opc[i] == actual) return opc[(i + 1) % n];
    return opc[0];
}

static void se_opcion_cb(lv_event_t *e)
{
    int i = (int)(uintptr_t)lv_event_get_user_data(e);
    if (i == 4) {
        if (s_guardando || ui_bd_ocupada()) mensaje(s_se_info, C_AMBAR, TXT(GUARDANDO_LO_ANTERIOR_UN_MOMENTO));
        else if (!ui_bd_datos()) mensaje(s_se_info, C_ROJO, ui_bd_por_que_no());
        else if (!ui_bd_poner_util_libre(!ui_bd_util_libre(), util_libre_guardada))
            mensaje(s_se_info, C_ROJO, TXT(NO_HAY_MEMORIA_PARA_GUARDAR_O_LA));
        else mensaje(s_se_info, C_TEXTO2, TXT(GUARDANDO_2));
        return;
    }
    AuthConfig c = auth_config();
    switch (i) {
    case 0: c.limite_fallos = siguiente_opc(AUTH_OPC_LIMITE, AUTH_N_OPC_LIMITE, c.limite_fallos); break;
    case 1: c.intentos_pregunta = siguiente_opc(AUTH_OPC_INTENTOS, AUTH_N_OPC_INTENTOS, c.intentos_pregunta); break;
    case 2: c.retraso_max_s = siguiente_opc(AUTH_OPC_RETRASO, AUTH_N_OPC_RETRASO, c.retraso_max_s); break;
    case 3: c.bloqueo_s = siguiente_opc(AUTH_OPC_BLOQUEO, AUTH_N_OPC_BLOQUEO, c.bloqueo_s); break;
    default: return;
    }
    if (!auth_set_config(c)) mensaje(s_se_info, C_ROJO, TXT(NO_SE_PUDO_GUARDAR_EL_AJUSTE_NVS_2));
    else pintar(s_se_info, C_TEXTO2, "");
    texto_opciones_seg();
}

static lv_obj_t *s_co_tit, *s_co_campo, *s_co_btn, *s_co_gira, *s_co_estado;

// --- (V9, 7.1) La copia de antes de cambiar de formato -----------------------------------------------------------
// Sin RAM interna nueva: su estado va en la PSRAM y se encuentra por el user_data de s_se_info.
struct AntesUi {
    DialogoAj dlg;
    lv_obj_t *cont, *info, *botones;
    AntesInfo ai;
    bool hay;
    AccionSeg pendiente;   // la acción que espera a que se acepte el aviso (cambiar la contraseña o el código)
    char msg[360];
};
static AntesUi *antes_ui() { return s_se_info ? (AntesUi *)lv_obj_get_user_data(s_se_info) : nullptr; }

// La versión a la que se vuelve: la que escribió los datos (V8 y siguientes la apuntan en formato.txt) o, si no se
// sabe, la explicación.
static void antes_version_txt(const AntesInfo &i, char *out, size_t n)
{
    if (i.firmware[0]) snprintf(out, n, NO_T("v%s"), i.firmware);
    else snprintf(out, n, "%s", TXT(ANTES_VERSION_SIN_APUNTAR));
}

static void antes_pintar()
{
    AntesUi *u = antes_ui();
    if (!u) return;
    u->hay = antes_hay(CARPETA_SEGURA, &u->ai);
    ver(u->botones, u->hay);
    if (!u->hay) {
        lv_label_set_text(u->info, TXT(ANTES_NO_HAY_COPIA));
        return;
    }
    char v[96];
    antes_version_txt(u->ai, v, sizeof(v));
    snprintf(u->msg, sizeof(u->msg), TXT(ANTES_HAY_COPIA), v);
    lv_label_set_text(u->info, u->msg);
}

static void antes_dlg_cerrar()
{
    AntesUi *u = antes_ui();
    if (u) dlg_cerrar(u->dlg);
}

static void antes_ocupado(char *out, size_t n)
{
    out[0] = 0;
    if (s_guardando || ui_bd_ocupada()) snprintf(out, n, "%s", TXT(GUARDANDO_LO_ANTERIOR_UN_MOMENTO));
    else if (ui_grab_ocupada()) snprintf(out, n, "%s", TXT(ANTES_GRABADORA_OCUPADA));
    else if (ui_transferir_activo()) snprintf(out, n, "%s", TXT(ANTES_TRANSFERIR_ENCENDIDO));
}

static void antes_bloquear() { ui_auth_bloquear(TXT(ANTES_LISTA_BLOQUEO)); }

static void antes_volver_si()
{
    AntesUi *u = antes_ui();
    if (!u) return;
    char t[96];
    antes_ocupado(t, sizeof(t));
    if (t[0]) {
        mensaje(s_se_info, C_AMBAR, t);
        return;
    }
    char v[96];
    antes_version_txt(u->ai, v, sizeof(v));
    if (!antes_restaurar(CARPETA_SEGURA)) {
        registro_error_grave(TXT(ANTES_E_VOLVER), err_ultimo());
        mensaje(s_se_info, C_ROJO, TXT(ANTES_E_VOLVER));
        antes_pintar();
        return;
    }
    // Ya está: nada más se guarda con esta versión (se bloquea al aceptar; al entrar otra vez, convertiría otra vez).
    snprintf(u->msg, sizeof(u->msg), TXT(ANTES_VUELTA_LISTA), v);
    dlg_abrir(u->dlg, u->msg, TXT(ANTES_ACEPTAR_BLOQUEAR), antes_bloquear, nullptr, nullptr, nullptr, nullptr);
}

static void antes_volver_cb(lv_event_t *)
{
    AntesUi *u = antes_ui();
    if (!u || !u->hay) return;
    char v[96];
    antes_version_txt(u->ai, v, sizeof(v));
    snprintf(u->msg, sizeof(u->msg), TXT(ANTES_VOLVER_PREGUNTA), v);
    dlg_abrir(u->dlg, u->msg, TXT(ANTES_VOLVER_SI), antes_volver_si, NO_T(LV_SYMBOL_CLOSE "  No"), nullptr, nullptr,
              nullptr);
}

static void antes_borrar_si()
{
    char t[96];
    antes_ocupado(t, sizeof(t));
    if (t[0]) {
        mensaje(s_se_info, C_AMBAR, t);
        return;
    }
    bool ok = antes_borrar(CARPETA_SEGURA);
    antes_pintar();
    if (ok) mensaje(s_se_info, C_TEXTO2, TXT(ANTES_BORRADA));
    else mensaje(s_se_info, C_ROJO, TXT(ANTES_E_BORRAR));
}

static void antes_borrar_cb(lv_event_t *)
{
    AntesUi *u = antes_ui();
    if (!u || !u->hay) return;
    dlg_abrir(u->dlg, TXT(ANTES_BORRAR_PREGUNTA), TXT(BORRAR_4), antes_borrar_si, NO_T(LV_SYMBOL_CLOSE "  No"),
              nullptr, nullptr, nullptr);
}

static void ir_a_comprobar(AccionSeg a)
{
    s_accion = a;
    s_permiso = false;
    mostrar(P_AJ_COMPROBAR);
}

static void antes_aviso_seguir()
{
    AntesUi *u = antes_ui();
    if (u) ir_a_comprobar(u->pendiente);
}

static void se_accion_cb(lv_event_t *e)
{
    AccionSeg a = (AccionSeg)(uintptr_t)lv_event_get_user_data(e);
    // Cambiar la contraseña o el código de recuperación borra la copia de antes (lleva la DEK envuelta con los de
    // entonces): se avisa antes.
    AntesUi *u = antes_ui();
    if (u && (a == AS_CONTRASENA || a == AS_CODIGO) && antes_hay(CARPETA_SEGURA, nullptr)) {
        u->pendiente = a;
        dlg_abrir(u->dlg, TXT(ANTES_AVISO_CAMBIO), TXT(ANTES_SEGUIR), antes_aviso_seguir, NO_T(LV_SYMBOL_CLOSE "  No"),
                  nullptr, nullptr, nullptr);
        return;
    }
    ir_a_comprobar(a);
}

static bool seguridad_puede_salir(PantallaId)
{
    AntesUi *u = antes_ui();
    if (u && u->dlg.abierto) {   // Atrás con la pregunta abierta = cerrarla
        antes_dlg_cerrar();
        return false;
    }
    return true;
}

static void borrar_codigo_nuevo();

static void al_mostrar_seguridad()
{
    // Al volver aquí, lo de una acción a medias se olvida (también el código nuevo sin guardar).
    s_permiso = false;
    borrar_codigo_nuevo();
    texto_opciones_seg();
    antes_pintar();
    if (s_seg_msg[0]) {
        mensaje(s_se_info, s_seg_color, s_seg_msg);
        s_seg_msg[0] = 0;
    } else {
        pintar(s_se_info, C_TEXTO2, "");
    }
}

static void crear_seguridad()
{
    Pantalla &p = nueva_pantalla(P_AJ_SEGURIDAD, P_AJUSTES);
    lv_obj_t *atras = cabecera(p, LV_SYMBOL_EYE_CLOSE, TXT(SEGURIDAD), C_ROJO);
    lv_obj_t *c = cuerpo(p, false);
    parrafo(c, T_PEQ, C_TEXTO2, TXT(TOCA_UNA_OPCION_PARA_CAMBIARLA));
    lv_obj_t *k = columna(c);
    const char *SUB[5] = {
        TXT(DESPUES_UNA_PREGUNTA_DE),
        TXT(EN_ESA_PREGUNTA_FINAL),
        TXT(TRAS_CADA_FALLO_HAY_QUE_ESPERAR),
        TXT(SIN_TOCAR_NADA_SE_CIERRA_Y),
        TXT(SB_OPCION_EXPLICACION),
    };
    for (int i = 0; i < 5; i++)
        fila(k, p.grp, i == 4 ? LV_SYMBOL_LIST : i == 3 ? LV_SYMBOL_EYE_CLOSE : LV_SYMBOL_WARNING, i == 4 ? C_VERDE : C_AMBAR,
             "", SUB[i], se_opcion_cb, (void *)(uintptr_t)i, &s_se_tit[i]);
    s_se_info = parrafo(c, T_NORMAL, C_TEXTO2, "");
    seccion(c, TXT(CAMBIOS_QUE_PIDEN_TU_CONTRASENA));
    lv_obj_t *k2 = columna(c);
    fila(k2, p.grp, LV_SYMBOL_EDIT, C_TURQUESA, TXT(CAMBIAR_LA_CONTRASENA_MAESTRA), TXT(Y_EL_CODIGO_DE_COACCION_O), se_accion_cb,
         (void *)(uintptr_t)AS_CONTRASENA);
    fila(k2, p.grp, LV_SYMBOL_LIST, C_TURQUESA, TXT(PREGUNTAS_DE_SEGURIDAD), TXT(DE_1_A_3_CON_SUS_RESPUESTAS), se_accion_cb,
         (void *)(uintptr_t)AS_PREGUNTAS);
    fila(k2, p.grp, LV_SYMBOL_WARNING, C_AMBAR, TXT(CODIGO_DE_COACCION), TXT(PONERLO_CAMBIARLO_O_QUITARLO), se_accion_cb,
         (void *)(uintptr_t)AS_COACCION);
    fila(k2, p.grp, LV_SYMBOL_REFRESH, C_VIOLETA, TXT(CODIGO_DE_RECUPERACION_NUEVO), TXT(EL_DE_PAPEL_EL_ANTERIOR_DEJA_DE),
         se_accion_cb, (void *)(uintptr_t)AS_CODIGO);
    parrafo(c, T_PEQ, C_TEXTO2,
            TXT(ANTES_DE_ESTOS_CAMBIOS_SE_VUELVE));
    // (V9, 7.1) La copia de antes de cambiar de formato: los botones solo si la hay; si no, por qué no la hay.
    AntesUi *u = (AntesUi *)mem_reservar(sizeof(AntesUi));
    if (u) {
        u->cont = columna(c);
        seccion(u->cont, TXT(ANTES_TITULO));
        u->info = parrafo(u->cont, T_PEQ, C_TEXTO2, "");
        lv_obj_t *k3 = columna(u->cont);
        u->botones = k3;
        fila(k3, p.grp, LV_SYMBOL_LOOP, C_AMBAR, TXT(ANTES_VOLVER_BOTON), TXT(ANTES_VOLVER_SUB), antes_volver_cb,
             nullptr);
        fila(k3, p.grp, LV_SYMBOL_TRASH, C_ROJO, TXT(ANTES_BORRAR_BOTON), TXT(ANTES_BORRAR_SUB), antes_borrar_cb,
             nullptr);
        dlg_crear(u->dlg, p, P_AJ_SEGURIDAD);
        lv_obj_set_user_data(s_se_info, u);
        ver(k3, false);
    }
    lv_group_add_obj(p.grp, atras);
    p.al_mostrar = al_mostrar_seguridad;
    p.puede_salir = seguridad_puede_salir;
}

// --- Comprobar la contraseña actual ---------------------------------------------------------------------------
static const char *nombre_accion(AccionSeg a)
{
    switch (a) {
    case AS_CONTRASENA: return TXT(CAMBIAR_LA_CONTRASENA_2);
    case AS_PREGUNTAS: return TXT(CAMBIAR_LAS_PREGUNTAS);
    case AS_COACCION: return TXT(CAMBIAR_EL_CODIGO_DE_COACCION);
    case AS_CODIGO: return TXT(CREAR_UN_CODIGO_DE_RECUPERACION);
    default: return TXT(SEGUIR);
    }
}

static void co_ocupado(bool si)
{
    activo(s_co_btn, !si);
    ver(s_co_gira, si);
}

static void duracion_txt(uint32_t ms, char *b, size_t n)
{
    uint32_t s = (ms + 999) / 1000;
    if (s >= 60) snprintf(b, n, NO_T("%lu min %02lu s"), (unsigned long)(s / 60), (unsigned long)(s % 60));
    else snprintf(b, n, "%lu s", (unsigned long)s);
}

static void co_enviar()
{
    if (s_ps_pedido != PS_NADA || s_ps_marcha != PS_NADA) return;
    if ((int32_t)(s_espera_hasta - millis()) > 0) return;
    const char *t = txt(s_co_campo);
    if (!t[0]) {
        mensaje(s_co_estado, C_AMBAR, TXT(ESCRIBE_TU_CONTRASENA_ACTUAL));
        return;
    }
    if (strlen(t) >= AUTH_TXT_MAX) {
        mensaje(s_co_estado, C_ROJO, TXT(DEMASIADO_LARGA));
        return;
    }
    if (!s_tc) s_tc = (TrabajoComprobar *)mem_reservar(sizeof(TrabajoComprobar));
    if (!s_tc) {
        mensaje(s_co_estado, C_ROJO, TXT(SIN_MEMORIA_2));
        return;
    }
    // 5.2: el intento se cuenta y se guarda en la NVS ANTES de comprobarlo.
    if (!auth_contar_intento()) {
        registro_error_grave(TXT(NO_SE_PUDO_GUARDAR_EL_CONTADOR_5), err_ultimo());
        mensaje(s_co_estado, C_ROJO, TXT(NO_SE_PUDO_GUARDAR_EL_CONTADOR_3));
        return;
    }
    snprintf(s_tc->entrada, sizeof(s_tc->entrada), "%s", t);
    s_tc->ok = false;
    borrar_campo(s_co_campo);
    co_ocupado(true);
    pintar(s_co_estado, C_TEXTO2, TXT(COMPROBANDO));
    s_ps_pedido = PS_COMPROBAR;
}

static void co_btn_cb(lv_event_t *) { co_enviar(); }
static void co_listo_cb(lv_event_t *) { co_enviar(); }

static PantallaId pantalla_accion(AccionSeg a)
{
    switch (a) {
    case AS_CONTRASENA: return P_AJ_CONTRASENA;
    case AS_PREGUNTAS: return P_AJ_PREGUNTAS;
    case AS_COACCION: return P_AJ_COACCION;
    case AS_CODIGO: return P_AJ_CODIGO;
    default: return P_AJ_SEGURIDAD;
    }
}

static void comprobado(bool ok)
{
    co_ocupado(false);
    bool aqui = pantalla_actual() == P_AJ_COMPROBAR;
    if (ok) {
        auth_intento_correcto();   // contador a 0 (5.2)
        if (!aqui) return;          // se salió mientras tanto: no se da permiso para nada
        s_permiso = true;
        pintar(s_co_estado, C_TEXTO2, "");
        mostrar(pantalla_accion(s_accion));
        return;
    }
    if (auth_limite_superado()) {
        // 5.4: se cierra la sesión y, al bloquearse, sale la pregunta de seguridad.
        ui_auth_bloquear(TXT(DEMASIADOS_FALLOS_CONTESTA_LA));
        return;
    }
    s_espera_hasta = millis() + auth_retraso_ms(auth_contadores().fallos);
    char t[128];
    snprintf(t, sizeof(t), TXT(CONTRASENA_INCORRECTA_FALLOS_DE), (unsigned)auth_contadores().fallos,
             (unsigned)auth_config().limite_fallos);
    mensaje(s_co_estado, C_ROJO, t);
    lv_group_focus_obj(s_co_campo);
}

static void al_mostrar_comprobar()
{
    char t[128];
    snprintf(t, sizeof(t), TXT(PARA_ESCRIBE_TU_CONTRASENA), nombre_accion(s_accion));
    lv_label_set_text(s_co_tit, t);
    if (s_ps_marcha == PS_NADA && s_ps_pedido == PS_NADA) {
        co_ocupado(false);
        pintar(s_co_estado, C_TEXTO2, "");
    }
    lv_group_focus_obj(s_co_campo);
}

static void al_ocultar_comprobar() { borrar_campo(s_co_campo); }

static void crear_comprobar()
{
    Pantalla &p = nueva_pantalla(P_AJ_COMPROBAR, P_AJ_SEGURIDAD);
    lv_obj_t *atras = cabecera(p, LV_SYMBOL_EYE_CLOSE, TXT(TU_CONTRASENA), C_ROJO);
    lv_obj_t *c = cuerpo(p, true);
    s_co_tit = parrafo(c, T_NORMAL, C_TEXTO, "");
    s_co_campo = crear_campo(c, p.grp, true, TXT(CONTRASENA_ACTUAL), AUTH_MAX_CONTRASENA);
    lv_obj_add_event_cb(s_co_campo, co_listo_cb, LV_EVENT_READY, nullptr);
    lv_obj_t *f = fila_botones(c);
    s_co_btn = boton(f, p.grp, TXT(CONTINUAR), co_btn_cb);
    s_co_gira = ruedecita(f);
    s_co_estado = parrafo(c, T_NORMAL, C_TEXTO2, "");
    parrafo(c, T_PEQ, C_TEXTO2, TXT(CUENTA_COMO_UN_INTENTO_IGUAL_QUE));
    lv_group_add_obj(p.grp, atras);
    p.al_mostrar = al_mostrar_comprobar;
    p.al_ocultar = al_ocultar_comprobar;
}

// --- Lanzar el cambio (contraseña, preguntas, coacción o código) ---------------------------------------------
static lv_obj_t *s_ac_estado_actual = nullptr, *s_ac_btn_actual = nullptr, *s_ac_gira_actual = nullptr;

static TrabajoActualizar *nuevo_actualizar(lv_obj_t *estado)
{
    if (!s_permiso || !auth_dek()) {
        mensaje(estado, C_ROJO, TXT(VUELVE_A_SEGURIDAD_Y_EMPIEZA));
        return nullptr;
    }
    if (s_ps_pedido != PS_NADA || s_ps_marcha != PS_NADA) return nullptr;
    if (!s_ta) s_ta = (TrabajoActualizar *)mem_reservar(sizeof(TrabajoActualizar));
    if (!s_ta) {
        mensaje(estado, C_ROJO, TXT(SIN_MEMORIA_2));
        return nullptr;
    }
    auth_actualizar_borrar(s_ta);
    memcpy(s_ta->dek, auth_dek(), CLAVE_TAM);
    return s_ta;
}

static void lanzar_actualizar(lv_obj_t *estado, lv_obj_t *btn, lv_obj_t *gira, const char *txt_espera)
{
    s_ac_estado_actual = estado;
    s_ac_btn_actual = btn;
    s_ac_gira_actual = gira;
    activo(btn, false);
    ver(gira, true);
    mensaje(estado, C_TEXTO2, txt_espera);
    s_ps_pedido = PS_ACTUALIZAR;
}

static void actualizado()
{
    activo(s_ac_btn_actual, true);
    ver(s_ac_gira_actual, false);
    bool ok = s_ta && s_ta->ok;
    bool es_clave = s_ta && s_ta->coaccion_es_clave;
    if (s_ta) auth_actualizar_borrar(s_ta);
    if (ok) {
        const char *HECHO[] = {"", TXT(CONTRASENA_CAMBIADA_LA_PROXIMA),
                                      TXT(PREGUNTAS_DE_SEGURIDAD_GUARDADAS), TXT(CODIGO_DE_COACCION_GUARDADO),
                                      TXT(CODIGO_DE_RECUPERACION_NUEVO_2)};
        if (s_accion == AS_PREGUNTAS) auth_reiniciar_contadores();   // la pregunta del control se volverá a elegir
        snprintf(s_seg_msg, sizeof(s_seg_msg), "%s", HECHO[s_accion <= AS_CODIGO ? s_accion : 0]);
        s_seg_color = C_VERDE;
        s_permiso = false;
        borrar_codigo_nuevo();
        PantallaId a = pantalla_actual();
        if (a == pantalla_accion(s_accion) || a == P_AJ_CODIGO_OK) mostrar(P_AJ_SEGURIDAD);
        return;
    }
    if (es_clave) {
        mensaje(s_ac_estado_actual, C_ROJO, TXT(ESE_CODIGO_DE_COACCION_ABRE_LA));
        return;
    }
    registro_error_grave(TXT(NO_SE_PUDO_GUARDAR_LA_CABECERA), s_ps_err);
    mensaje(s_ac_estado_actual, C_ROJO, TXT(NO_SE_PUDO_GUARDAR_EN_LA_MICROSD_6));
}

static const char *error_clave(ErrorClave e)
{
    switch (e) {
    case CLAVE_CORTA: return TXT(TIENE_QUE_TENER_AL_MENOS_12_2);
    case CLAVE_LARGA: return TXT(ES_DEMASIADO_LARGA_64_CARACTERES_2);
    case CLAVE_NO_COINCIDEN: return TXT(LAS_DOS_NO_COINCIDEN_VUELVE_A_2);
    default: return "";
    }
}

// --- Contraseña nueva (y coacción, 5.5) ---------------------------------------------------------------------
static lv_obj_t *s_cn_campo[4], *s_cn_btn, *s_cn_gira, *s_cn_estado;

static void cn_enviar()
{
    const char *a = txt(s_cn_campo[0]), *b = txt(s_cn_campo[1]), *c = txt(s_cn_campo[2]), *d = txt(s_cn_campo[3]);
    char t[160];
    ErrorClave e = auth_validar_nueva(a, b);
    if (e != CLAVE_VALIDA) {
        snprintf(t, sizeof(t), TXT(CONTRASENA_NUEVA_2), error_clave(e));
        mensaje(s_cn_estado, C_ROJO, t);
        return;
    }
    bool hay = c[0] || d[0];
    if (hay) {
        e = auth_validar_nueva(c, d);
        if (e != CLAVE_VALIDA) {
            snprintf(t, sizeof(t), TXT(CODIGO_DE_COACCION_2), error_clave(e));
            mensaje(s_cn_estado, C_ROJO, t);
            return;
        }
        if (strcmp(a, c) == 0) {
            mensaje(s_cn_estado, C_ROJO, TXT(EL_CODIGO_DE_COACCION_NO_PUEDE_2));
            return;
        }
    }
    TrabajoActualizar *u = nuevo_actualizar(s_cn_estado);
    if (!u) return;
    u->con_contrasena = true;
    u->con_coaccion = true;   // 5.5: al cambiar la contraseña se pide de nuevo (o se quita)
    snprintf(u->contrasena, sizeof(u->contrasena), "%s", a);
    snprintf(u->coaccion, sizeof(u->coaccion), "%s", hay ? c : "");
    for (lv_obj_t *x : s_cn_campo) borrar_campo(x);
    lanzar_actualizar(s_cn_estado, s_cn_btn, s_cn_gira, TXT(GUARDANDO_LA_CONTRASENA_NUEVA_2));
}

static void cn_btn_cb(lv_event_t *) { cn_enviar(); }

static void cn_listo_cb(lv_event_t *e)
{
    lv_obj_t *ta = lv_event_get_target(e);
    for (int i = 0; i < 3; i++)
        if (ta == s_cn_campo[i]) {
            lv_group_focus_obj(s_cn_campo[i + 1]);
            return;
        }
    cn_enviar();
}

static void al_mostrar_cn()
{
    if (s_ps_marcha == PS_NADA && s_ps_pedido == PS_NADA) pintar(s_cn_estado, C_TEXTO2, "");
    lv_group_focus_obj(s_cn_campo[0]);
}

static void al_ocultar_cn()
{
    for (lv_obj_t *x : s_cn_campo) borrar_campo(x);
}

static void crear_contrasena()
{
    Pantalla &p = nueva_pantalla(P_AJ_CONTRASENA, P_AJ_SEGURIDAD);
    lv_obj_t *atras = cabecera(p, LV_SYMBOL_EDIT, TXT(CONTRASENA_NUEVA), C_TURQUESA);
    lv_obj_t *c = cuerpo(p, true);
    parrafo(c, T_PEQ, C_TEXTO2, TXT(MINIMO_12_CARACTERES_LO_MAS_2));
    s_cn_campo[0] = crear_campo(c, p.grp, true, TXT(CONTRASENA_NUEVA), AUTH_MAX_CONTRASENA);
    s_cn_campo[1] = crear_campo(c, p.grp, true, TXT(REPITELA), AUTH_MAX_CONTRASENA);
    parrafo(c, T_PEQ, C_TEXTO2,
            TXT(CODIGO_DE_COACCION_AL_CAMBIAR_LA_2));
    s_cn_campo[2] = crear_campo(c, p.grp, true, TXT(CODIGO_DE_COACCION_OPCIONAL), AUTH_MAX_CONTRASENA);
    s_cn_campo[3] = crear_campo(c, p.grp, true, TXT(REPITELO), AUTH_MAX_CONTRASENA);
    for (lv_obj_t *x : s_cn_campo) lv_obj_add_event_cb(x, cn_listo_cb, LV_EVENT_READY, nullptr);
    lv_obj_t *f = fila_botones(c);
    s_cn_btn = boton(f, p.grp, TXT(GUARDAR), cn_btn_cb);
    s_cn_gira = ruedecita(f);
    s_cn_estado = parrafo(c, T_NORMAL, C_TEXTO2, "");
    lv_group_add_obj(p.grp, atras);
    p.al_mostrar = al_mostrar_cn;
    p.al_ocultar = al_ocultar_cn;
}

// --- Preguntas de seguridad -----------------------------------------------------------------------------------
static lv_obj_t *s_pr_campo[6], *s_pr_min, *s_pr_btn, *s_pr_gira, *s_pr_estado;
static bool s_pr_minusculas = false;

static void pr_texto_min()
{
    texto_boton(s_pr_min, s_pr_minusculas ? TXT(MAYUSCULAS_DAN_IGUAL) : TXT(MAYUSCULAS_CUENTAN));
}

static void pr_min_cb(lv_event_t *)
{
    s_pr_minusculas = !s_pr_minusculas;
    pr_texto_min();
}

static bool solo_espacios(const char *s)
{
    for (; *s; s++)
        if (*s != ' ') return false;
    return true;
}

static void pr_enviar()
{
    TrabajoActualizar *u = nuevo_actualizar(s_pr_estado);
    if (!u) return;
    DatosPreguntas &d = u->preg;
    memset(&d, 0, sizeof(d));
    d.minusculas = s_pr_minusculas;
    char t[160];
    for (uint8_t i = 0; i < CAB_MAX_PREGUNTAS; i++) {
        const char *q = txt(s_pr_campo[2 * i]), *r = txt(s_pr_campo[2 * i + 1]);
        bool hay_q = !solo_espacios(q), hay_r = !solo_espacios(r);
        const char *falta = nullptr;
        if (!hay_q && !hay_r) {
            if (i == 0) falta = TXT(LA_PREGUNTA_1_ES_OBLIGATORIA_CON);
            else continue;
        } else if (!hay_q || !hay_r) {
            snprintf(t, sizeof(t), TXT(PREGUNTA_FALTA), i + 1, hay_q ? TXT(LA_RESPUESTA) : TXT(LA_PREGUNTA));
            falta = t;
        } else if (!auth_normalizar_respuesta(q, false, d.texto[d.num], CAB_TXT_PREGUNTA)) {
            snprintf(t, sizeof(t), TXT(LA_PREGUNTA_ES_DEMASIADO_LARGA), i + 1);
            falta = t;
        } else if (!auth_normalizar_respuesta(r, d.minusculas, d.respuesta[d.num], AUTH_RESP_MAX)) {
            snprintf(t, sizeof(t), TXT(LA_RESPUESTA_ES_DEMASIADO_LARGA), i + 1);
            falta = t;
        }
        if (falta) {
            auth_actualizar_borrar(u);
            mensaje(s_pr_estado, C_ROJO, falta);
            return;
        }
        d.num++;
    }
    u->con_preguntas = true;
    for (int i = 1; i < 6; i += 2) borrar_campo(s_pr_campo[i]);   // las respuestas fuera de los campos
    lanzar_actualizar(s_pr_estado, s_pr_btn, s_pr_gira, TXT(GUARDANDO_LAS_PREGUNTAS_UNOS));
}

static void pr_btn_cb(lv_event_t *) { pr_enviar(); }

static void pr_listo_cb(lv_event_t *e)
{
    lv_obj_t *ta = lv_event_get_target(e);
    for (int i = 0; i < 5; i++)
        if (ta == s_pr_campo[i]) {
            lv_group_focus_obj(s_pr_campo[i + 1]);
            return;
        }
    pr_enviar();
}

static void al_mostrar_pr()
{
    // Las preguntas de ahora (de la cabecera, saneadas); las respuestas hay que escribirlas otra vez.
    const CabeceraClaves &cab = auth_cabecera();
    for (uint8_t i = 0; i < CAB_MAX_PREGUNTAS; i++) {
        char q[CAB_TXT_PREGUNTA];
        saneado(i < cab.num_preguntas ? cab.pregunta[i].texto : "", q, sizeof(q));
        poner_en_campo(s_pr_campo[2 * i], q);
        borrar_campo(s_pr_campo[2 * i + 1]);
    }
    s_pr_minusculas = (cab.opciones & CAB_OPC_MINUSCULAS) != 0;
    pr_texto_min();
    if (s_ps_marcha == PS_NADA && s_ps_pedido == PS_NADA) pintar(s_pr_estado, C_TEXTO2, "");
    lv_group_focus_obj(s_pr_campo[1]);
}

static void al_ocultar_pr()
{
    for (lv_obj_t *x : s_pr_campo) borrar_campo(x);
}

static void crear_preguntas()
{
    Pantalla &p = nueva_pantalla(P_AJ_PREGUNTAS, P_AJ_SEGURIDAD);
    lv_obj_t *atras = cabecera(p, LV_SYMBOL_LIST, TXT(PREGUNTAS_DE_SEGURIDAD), C_TURQUESA);
    lv_obj_t *c = cuerpo(p, true);
    parrafo(c, T_PEQ, C_TEXTO2,
            TXT(NO_ABREN_LA_BOVEDA_SIRVEN_PARA_2));
    const char *NUM[3] = {TXT(PREGUNTA_1_OBLIGATORIA), TXT(PREGUNTA_2_OPCIONAL), TXT(PREGUNTA_3_OPCIONAL)};
    for (int i = 0; i < 3; i++) {
        parrafo(c, T_NORMAL, C_TURQUESA, NUM[i]);
        s_pr_campo[2 * i] = crear_campo(c, p.grp, false, TXT(PREGUNTA), AUTH_MAX_PREGUNTA);
        s_pr_campo[2 * i + 1] = crear_campo(c, p.grp, false, TXT(RESPUESTA), AUTH_MAX_RESPUESTA);
    }
    for (lv_obj_t *x : s_pr_campo) lv_obj_add_event_cb(x, pr_listo_cb, LV_EVENT_READY, nullptr);
    parrafo(c, T_PEQ, C_TEXTO2, TXT(EN_LAS_RESPUESTAS_LEON_Y_LEON));
    lv_obj_t *fm = fila_botones(c);
    s_pr_min = boton(fm, p.grp, "", pr_min_cb);
    lv_obj_t *f = fila_botones(c);
    s_pr_btn = boton(f, p.grp, TXT(GUARDAR), pr_btn_cb);
    s_pr_gira = ruedecita(f);
    s_pr_estado = parrafo(c, T_NORMAL, C_TEXTO2, "");
    lv_group_add_obj(p.grp, atras);
    p.al_mostrar = al_mostrar_pr;
    p.al_ocultar = al_ocultar_pr;
}

// --- Código de coacción ---------------------------------------------------------------------------------------
static lv_obj_t *s_cc_campo[2], *s_cc_btn, *s_cc_quitar, *s_cc_gira, *s_cc_estado;

static void cc_enviar(bool quitar)
{
    const char *a = txt(s_cc_campo[0]), *b = txt(s_cc_campo[1]);
    if (!quitar) {
        ErrorClave e = auth_validar_nueva(a, b);
        if (e != CLAVE_VALIDA) {
            char t[160];
            snprintf(t, sizeof(t), TXT(CODIGO_DE_COACCION_2), error_clave(e));
            mensaje(s_cc_estado, C_ROJO, t);
            return;
        }
    }
    TrabajoActualizar *u = nuevo_actualizar(s_cc_estado);
    if (!u) return;
    u->con_coaccion = true;
    snprintf(u->coaccion, sizeof(u->coaccion), "%s", quitar ? "" : a);
    for (lv_obj_t *x : s_cc_campo) borrar_campo(x);
    lanzar_actualizar(s_cc_estado, quitar ? s_cc_quitar : s_cc_btn, s_cc_gira, quitar ? TXT(QUITANDO) : TXT(GUARDANDO_UNOS_SEGUNDOS));
}

static void cc_btn_cb(lv_event_t *) { cc_enviar(false); }
static void cc_quitar_cb(lv_event_t *) { cc_enviar(true); }

static void cc_listo_cb(lv_event_t *e)
{
    if (lv_event_get_target(e) == s_cc_campo[0]) lv_group_focus_obj(s_cc_campo[1]);
    else cc_enviar(false);
}

static void al_mostrar_cc()
{
    if (s_ps_marcha == PS_NADA && s_ps_pedido == PS_NADA) pintar(s_cc_estado, C_TEXTO2, "");
    lv_group_focus_obj(s_cc_campo[0]);
}

static void al_ocultar_cc()
{
    for (lv_obj_t *x : s_cc_campo) borrar_campo(x);
}

static void crear_coaccion()
{
    Pantalla &p = nueva_pantalla(P_AJ_COACCION, P_AJ_SEGURIDAD);
    lv_obj_t *atras = cabecera(p, LV_SYMBOL_WARNING, TXT(CODIGO_DE_COACCION), C_AMBAR);
    lv_obj_t *c = cuerpo(p, true);
    parrafo(c, T_PEQ, C_TEXTO2,
            TXT(SI_ALGUIEN_TE_OBLIGA_A_ABRIR_LA));
    s_cc_campo[0] = crear_campo(c, p.grp, true, TXT(CODIGO_DE_COACCION), AUTH_MAX_CONTRASENA);
    s_cc_campo[1] = crear_campo(c, p.grp, true, TXT(REPITELO), AUTH_MAX_CONTRASENA);
    for (lv_obj_t *x : s_cc_campo) lv_obj_add_event_cb(x, cc_listo_cb, LV_EVENT_READY, nullptr);
    lv_obj_t *f = fila_botones(c);
    s_cc_btn = boton(f, p.grp, TXT(GUARDAR), cc_btn_cb);
    s_cc_quitar = boton(f, p.grp, TXT(QUITAR_EL_CODIGO), cc_quitar_cb);
    s_cc_gira = ruedecita(f);
    s_cc_estado = parrafo(c, T_NORMAL, C_TEXTO2, "");
    lv_group_add_obj(p.grp, atras);
    p.al_mostrar = al_mostrar_cc;
    p.al_ocultar = al_ocultar_cc;
}

// --- Código de recuperación nuevo (5.3): se enseña UNA vez y se comprueba tecleándolo -----------------------
static char s_codigo[CODIGO_REC_TXT] = "";
static lv_obj_t *s_cg_lbl, *s_cg_info, *s_cg_btn;
static lv_obj_t *s_ck_campo, *s_ck_btn, *s_ck_gira, *s_ck_estado;

static void borrar_codigo_nuevo()
{
    cripto_borrar(s_codigo, sizeof(s_codigo));
    if (s_cg_lbl) {
        char *t = lv_label_get_text(s_cg_lbl);
        if (t) cripto_borrar(t, strlen(t));
        lv_label_set_text(s_cg_lbl, "");
    }
}

static void al_mostrar_codigo()
{
    if (!s_permiso) {
        lv_label_set_text(s_cg_lbl, "");
        pintar(s_cg_info, C_ROJO, TXT(VUELVE_A_SEGURIDAD_Y_EMPIEZA_2));
        activo(s_cg_btn, false);
        return;
    }
    if (!s_codigo[0] && !codigo_rec_generar(s_codigo)) {
        cripto_borrar(s_codigo, sizeof(s_codigo));
        lv_label_set_text(s_cg_lbl, "");
        pintar(s_cg_info, C_ROJO,
               cripto_wifi_encendido() ? TXT(EL_WI_FI_ESTA_ENCENDIDO_UNOS)
                                       : TXT(NO_SE_PUDO_GENERAR_EL_CODIGO));
        activo(s_cg_btn, false);
        return;
    }
    // "ABCDE-FGHIJ-KLMNO-PQRST-UVWXY" -> en 3 líneas, de dos en dos grupos.
    char t[40];
    snprintf(t, sizeof(t), "%.11s\n%.11s\n%.5s", s_codigo, s_codigo + 12, s_codigo + 24);
    lv_label_set_text(s_cg_lbl, t);
    cripto_borrar(t, sizeof(t));
    pintar(s_cg_info, C_AMBAR, TXT(APUNTALO_AHORA_EN_PAPEL_HASTA));
    activo(s_cg_btn, true);
    lv_group_focus_obj(s_cg_btn);
}

static void cg_btn_cb(lv_event_t *)
{
    borrar_campo(s_ck_campo);
    pintar(s_ck_estado, C_TEXTO2, "");
    mostrar(P_AJ_CODIGO_OK);
}

static void crear_codigo()
{
    Pantalla &p = nueva_pantalla(P_AJ_CODIGO, P_AJ_SEGURIDAD);
    lv_obj_t *atras = cabecera(p, LV_SYMBOL_REFRESH, TXT(CODIGO_DE_RECUPERACION), C_VIOLETA);
    lv_obj_t *c = cuerpo(p, false);
    parrafo(c, T_PEQ, C_TEXTO2,
            TXT(TU_CODIGO_DE_RECUPERACION_NUEVO));
    s_cg_lbl = lv_label_create(c);
    lv_obj_set_style_text_font(s_cg_lbl, &font_es_22, 0);
    lv_obj_set_style_text_color(s_cg_lbl, C_TEXTO, 0);
    lv_obj_set_style_text_letter_space(s_cg_lbl, 2, 0);
    lv_obj_set_style_text_line_space(s_cg_lbl, 6, 0);
    lv_obj_set_style_pad_ver(s_cg_lbl, 6, 0);
    lv_label_set_text(s_cg_lbl, "");
    s_cg_info = parrafo(c, T_NORMAL, C_AMBAR, "");
    lv_obj_t *f = fila_botones(c);
    s_cg_btn = boton(f, p.grp, TXT(YA_LO_HE_APUNTADO), cg_btn_cb);
    lv_group_add_obj(p.grp, atras);
    p.al_mostrar = al_mostrar_codigo;
}

static void ck_enviar()
{
    char a[CODIGO_REC_NORM], b[CODIGO_REC_NORM];
    bool igual = s_codigo[0] && codigo_rec_normalizar(s_codigo, a) && codigo_rec_normalizar(txt(s_ck_campo), b) &&
                 cripto_iguales(a, b, CODIGO_REC_NORM);
    cripto_borrar(a, sizeof(a));
    cripto_borrar(b, sizeof(b));
    if (!igual) {
        mensaje(s_ck_estado, C_ROJO, TXT(NO_COINCIDE_VUELVE_ATRAS_PARA));
        return;
    }
    TrabajoActualizar *u = nuevo_actualizar(s_ck_estado);
    if (!u) return;
    u->con_codigo = true;
    snprintf(u->codigo, sizeof(u->codigo), "%s", s_codigo);
    borrar_campo(s_ck_campo);
    lanzar_actualizar(s_ck_estado, s_ck_btn, s_ck_gira, TXT(GUARDANDO_EL_CODIGO_NUEVO_UNOS));
}

static void ck_btn_cb(lv_event_t *) { ck_enviar(); }
static void ck_listo_cb(lv_event_t *) { ck_enviar(); }

static void al_mostrar_ck() { lv_group_focus_obj(s_ck_campo); }
static void al_ocultar_ck() { borrar_campo(s_ck_campo); }

static void crear_codigo_ok()
{
    Pantalla &p = nueva_pantalla(P_AJ_CODIGO_OK, P_AJ_CODIGO);
    lv_obj_t *atras = cabecera(p, LV_SYMBOL_REFRESH, TXT(COMPROBAR_EL_CODIGO), C_VIOLETA);
    lv_obj_t *c = cuerpo(p, true);
    parrafo(c, T_PEQ, C_TEXTO2,
            TXT(ESCRIBE_EL_CODIGO_QUE_ACABAS_DE));
    s_ck_campo = crear_campo(c, p.grp, false, TXT(CODIGO_DE_RECUPERACION), AUTH_CODIGO_MAX);
    lv_obj_add_event_cb(s_ck_campo, ck_listo_cb, LV_EVENT_READY, nullptr);
    lv_obj_t *f = fila_botones(c);
    s_ck_btn = boton(f, p.grp, TXT(COMPROBAR_Y_GUARDAR), ck_btn_cb);
    s_ck_gira = ruedecita(f);
    s_ck_estado = parrafo(c, T_NORMAL, C_TEXTO2, "");
    lv_group_add_obj(p.grp, atras);
    p.al_mostrar = al_mostrar_ck;
    p.al_ocultar = al_ocultar_ck;
}

// =====================================================================================================
// Lo que ve el resto
// =====================================================================================================
void crear_pantallas_ajustes()
{
    s_dlg = nullptr;
    crear_wifi();
    crear_buscar();
    crear_red();
    crear_hora();
    crear_zona();
    crear_fecha();
    crear_tiempo();
    crear_tiempo_lugar();
    crear_seguridad();
    crear_comprobar();
    crear_contrasena();
    crear_preguntas();
    crear_coaccion();
    crear_codigo();
    crear_codigo_ok();
    // La pregunta «¿Encender el Wi-Fi?» sale encima de la pantalla principal; si se sale de ella sin
    // contestar, es «Ahora no».
    dlg_crear(D_INICIO, pantalla(P_INICIO), P_INICIO);
    pantalla(P_INICIO).al_ocultar = inicio_oculto;
}

void ui_ajustes_cerrar()
{
    // Al bloquear: el Wi-Fi termina lo antes posible y se apaga; lo de las pantallas, fuera de la RAM.
    net_cancelar();
    s_quien = Q_NADIE;
    s_permiso = false;
    s_accion = AS_NADA;
    borrar_codigo_nuevo();
    s_ps_pedido = PS_NADA;
    if (s_ps_marcha == PS_NADA) soltar_trabajos();
    s_tiempo = DatoTiempo();   // (dice dónde estabas, más o menos)
    snprintf(s_tiempo_motivo, sizeof(s_tiempo_motivo), TXT(SIN_DATOS));
    s_hubo_intento = false;
    s_net_msg[0] = 0;
    s_bu_n = 0;
    memset(s_bu_vistas, 0, sizeof(s_bu_vistas));
    s_inicio_pendiente = false;
    s_rd_orig[0].liberar();
    s_rd_orig[1].liberar();
    olvidar_op();
}

bool ui_ajustes_listo_para_bloquear() { return !s_guardando && s_ps_marcha == PS_NADA; }

void ui_ajustes_loop()
{
    // 1) Trabajos de Seguridad en la tarea de fondo (PBKDF2).
    if (s_ps_marcha != PS_NADA && cripto_terminado(s_ps_ticket)) {
        PedidoSeg p = s_ps_marcha;
        s_ps_marcha = PS_NADA;
        if (!auth_sesion_abierta()) {
            soltar_trabajos();   // se bloqueó mientras tanto
        } else if (p == PS_COMPROBAR) {
            bool ok = s_tc && s_tc->ok;
            if (s_tc) cripto_borrar(s_tc, sizeof(*s_tc));
            comprobado(ok);
        } else {
            actualizado();
        }
    }
    if (s_ps_pedido != PS_NADA && s_ps_marcha == PS_NADA && !cripto_ocupado()) {
        PedidoSeg p = s_ps_pedido;
        s_ps_err = err_ultimo();
        uint32_t n = p == PS_COMPROBAR ? cripto_lanzar_n(auth_trabajo_comprobar, s_tc) : cripto_lanzar_n(auth_trabajo_actualizar, s_ta);
        if (n) {
            s_ps_ticket = n;
            s_ps_marcha = p;
            s_ps_pedido = PS_NADA;
        }
    }

    // 2) El Wi-Fi ha terminado.
    if (s_quien != Q_NADIE) {
        if (!s_res) s_res = (ResultadoNet *)mem_datos(sizeof(ResultadoNet));
        if (s_res && net_resultado(s_net_num, s_res)) {
            Quien q = s_quien;
            s_quien = Q_NADIE;
            if (auth_sesion_abierta()) {
                aplicar(*s_res, q);
                if (q == Q_BUSCAR) {
                    s_bu_n = s_res->n_vistas;
                    memcpy(s_bu_vistas, s_res->vistas, sizeof(s_bu_vistas));
                    ver(s_bu_gira, false);
                    activo(s_bu_otra, true);
                    pintar(s_bu_estado, s_net_color, s_net_msg);
                    if (pantalla_actual() == P_AJ_BUSCAR) refrescar_buscar();
                } else {
                    lv_obj_t *dest = q == Q_PROBAR ? s_wf_estado : q == Q_HORA ? s_ho_estado : q == Q_TIEMPO ? s_ti_estado : nullptr;
                    if (dest) mensaje(dest, s_net_color, s_net_msg);
                    if (pantalla_actual() == P_AJ_TIEMPO) refrescar_tiempo();
                }
            }
            memset(s_res, 0, sizeof(*s_res));
        } else if (!net_ocupado() && s_net_num != net_numero()) {
            s_quien = Q_NADIE;   // (otra operación, p. ej. de una prueba, ocupó el Wi-Fi)
        }
    }

    // 3) El menú principal se vio con la bóveda aún abriéndose: en cuanto esté, ¿toca el tiempo?
    if (s_inicio_pendiente) {
        if (pantalla_actual() != P_INICIO) s_inicio_pendiente = false;
        else if (ui_bd_datos()) ui_ajustes_inicio_visto();
    }

    // 4) Fuera de Seguridad (p. ej. con Salir), el permiso y el código nuevo sin guardar se olvidan.
    if ((s_permiso || s_codigo[0]) && s_ps_marcha == PS_NADA && s_ps_pedido == PS_NADA) {
        PantallaId a = pantalla_actual();
        if (a < P_AJ_SEGURIDAD || a > P_AJ_CODIGO_OK) {
            s_permiso = false;
            borrar_codigo_nuevo();
        }
    }

    // 5) Refrescos de las pantallas que enseñan la hora o el tiempo.
    static uint32_t t_ref = 0;
    uint32_t ahora = millis();
    if (ahora - t_ref >= 500) {
        t_ref = ahora;
        PantallaId a = pantalla_actual();
        if (a == P_AJ_HORA) refrescar_hora();
        else if (a == P_AJ_TIEMPO) refrescar_tiempo();
        else if (a == P_AJ_COMPROBAR && s_ps_marcha == PS_NADA && s_ps_pedido == PS_NADA) {
            int32_t quedan = (int32_t)(s_espera_hasta - ahora);
            if (quedan > 0) {
                char d[24], t[96];
                duracion_txt((uint32_t)quedan, d, sizeof(d));
                snprintf(t, sizeof(t), TXT(ESPERA_PARA_VOLVER_A_INTENTARLO_2), d);
                pintar(s_co_estado, C_AMBAR, t);
                activo(s_co_btn, false);
            } else if (lv_obj_has_state(s_co_btn, LV_STATE_DISABLED)) {
                activo(s_co_btn, true);
                pintar(s_co_estado, C_TEXTO2, "");
            }
        }
    }
}
