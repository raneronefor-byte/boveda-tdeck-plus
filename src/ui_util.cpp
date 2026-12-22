// ui_util.cpp — Pantallas de las Utilidades (Fase 5): calculadora, calendario,
// GPS y lugares, generador, códigos TOTP, cronómetro y temporizador, sol, estado del equipo
// (con la linterna) y dados y moneda. La lógica está en utilidades.cpp (probada en la Pi) y lo
// del aparato en utilidades_esp.cpp.
// Lo que se guarda (notas por día, lugares, cuentas TOTP) va en la misma base de datos cifrada
// que las notas (ui_bd_guardar_util: escritura atómica y 3 copias). Las contraseñas generadas y
// los secretos TOTP solo van en campos de contraseña (con ojo), nunca en etiquetas.
// Al final están las pruebas automáticas del aparato (Diagnóstico → «Utilidades»).
#include <Arduino.h>
#include <esp_heap_caps.h>
#include <lvgl.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <algorithm>
#include <new>
#include "bateria.h"
#include "auth.h"
#include "autoprueba.h"
#include "basedatos.h"
#include "board.h"
#include "crypto.h"
#include "diag.h"
#include "entrada.h"
#include "gps.h"
#include "iconos.h"
#include "idioma.h"
#include "memoria.h"
#include "storage.h"
#include "sin_bloqueo.h"
#include "textos.h"
#include "ui_interno.h"
#include "utf8.h"
#include "utilidades.h"
#include "version.h"

LV_FONT_DECLARE(font_es_22);
LV_FONT_DECLARE(font_reloj_56);
LV_FONT_DECLARE(font_iconos_26);

// =====================================================================================================
// Piezas comunes
// =====================================================================================================
static lv_style_t st_marcado;   // botones que se marcan (opciones activas)
static bool s_estilos = false;

// En las pruebas automáticas no se cambia de pantalla (se queda la de Diagnóstico).
static void ir(PantallaId id)
{
    if (!ui_bd_en_prueba()) mostrar(id);
}

// --- «Utilidades sin bloqueo» (V7) ---------------------------------------------------------------------------
// Con la bóveda cerrada por detrás se sigue en Utilidades sin contraseña. Lo de aquí va en la PSRAM (se reserva la
// primera vez; aquí solo queda el puntero) y sobrevive a que se rehagan las pantallas:
//  - el historial de la calculadora de mientras está cerrada (solo en memoria: se borra al salir de ella);
//  - la contraseña que había en el Generador al cerrarse, oculta (verla, escribirla o guardarla pide la contraseña).
enum : uint8_t { GO_NADA = 0, GO_OCULTA, GO_GUARDAR };   // GO_GUARDAR: al entrar, al editor de una contraseña nueva
struct UtCerrada {
    VectorSeguro<OperacionCalc> calc;
    char gen[GEN_SALIDA_MAX];
    uint8_t gen_estado;
    bool gen_escrita;   // se escribió por USB y no se guardó
    // (Diagnóstico: la de verdad, apartada mientras dura la prueba; vuelve al terminar)
    char aparte[GEN_SALIDA_MAX];
    uint8_t aparte_estado;
    bool aparte_escrita;
};
static UtCerrada *s_uc = nullptr;

static UtCerrada *uc()
{
    if (!s_uc) {
        void *m = mem_reservar(sizeof(UtCerrada));   // (a cero)
        if (m) s_uc = new (m) UtCerrada();
    }
    return s_uc;
}

static bool cerrada() { return ui_auth_cerrada_detras(); }

// Con la bóveda cerrada por detrás, lo que necesita lo guardado pide la contraseña (y luego se vuelve a 'volver').
// true = se ha pedido (quien llama no sigue). En Diagnóstico (simulando) no se cambia de pantalla.
static bool pide_clave(PantallaId volver)
{
    if (!cerrada() || auth_sesion_abierta()) return false;
    ui_auth_pedir_contrasena(volver);
    return true;
}

static bool en_blanco(const char *s)
{
    for (; s && *s; s++)
        if (*s != ' ' && *s != '\n' && *s != '\t' && *s != '\r') return false;
    return true;
}

static const char *txt(lv_obj_t *ta) { return lv_textarea_get_text(ta); }

static lv_obj_t *fila_botones(lv_obj_t *c)
{
    lv_obj_t *f = lv_obj_create(c);
    lv_obj_remove_style_all(f);
    lv_obj_set_size(f, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(f, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(f, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(f, 4, 0);   // sitio para el marco de foco
    lv_obj_set_style_pad_column(f, 6, 0);
    lv_obj_set_style_pad_row(f, 6, 0);
    lv_obj_clear_flag(f, LV_OBJ_FLAG_SCROLLABLE);
    return f;
}

// Botón para los pulgares; 'crece' = se reparte el ancho de la fila con los demás.
static lv_obj_t *boton(lv_obj_t *fila, lv_group_t *g, const char *t, lv_event_cb_t cb, void *dato, bool crece = true)
{
    lv_obj_t *b = boton_texto(fila, g, t, cb, dato);
    lv_obj_set_height(b, alto_fila() + 2);
    lv_obj_set_style_pad_hor(b, 8, 0);
    if (crece) lv_obj_set_flex_grow(b, 1);
    return b;
}

static void texto_boton(lv_obj_t *b, const char *t)
{
    if (b) lv_label_set_text(lv_obj_get_child(b, 0), t);
}

static void marcable(lv_obj_t *b, bool marcado)
{
    lv_obj_add_flag(b, LV_OBJ_FLAG_CHECKABLE);
    lv_obj_add_style(b, &st_marcado, LV_STATE_CHECKED);
    if (marcado) lv_obj_add_state(b, LV_STATE_CHECKED);
    else lv_obj_clear_state(b, LV_STATE_CHECKED);
}

static lv_obj_t *grande(lv_obj_t *c, const lv_font_t *f, lv_color_t col, const char *t)
{
    lv_obj_t *l = lv_label_create(c);
    lv_obj_set_width(l, LV_PCT(100));
    lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(l, f, 0);
    lv_obj_set_style_text_color(l, col, 0);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(l, t);
    return l;
}

static lv_obj_t *seccion(lv_obj_t *c, const char *t) { return parrafo(c, T_NORMAL, C_TURQUESA, t); }

static void pintar(lv_obj_t *l, lv_color_t col, const char *t)
{
    lv_obj_set_style_text_color(l, col, 0);
    lv_label_set_text(l, t);
}

// Fila grande de lista: icono o barra de color, título y segunda línea gris. Devuelve el botón;
// '*sub_out' (opcional) recibe la etiqueta gris para cambiarla después.
static lv_obj_t *fila(lv_obj_t *cont, lv_group_t *g, const char *ico, lv_color_t col, const char *titulo,
                      const char *sub, lv_event_cb_t cb, void *dato, lv_obj_t **sub_out = nullptr,
                      lv_obj_t **titulo_out = nullptr)
{
    lv_obj_t *b = lv_btn_create(cont);
    lv_obj_remove_style_all(b);
    lv_obj_set_size(b, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_style_min_height(b, alto_fila() + 8, 0);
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
    if (ico) {
        lv_obj_t *i = lv_label_create(b);
        lv_obj_set_style_text_font(i, &font_iconos_26, 0);
        lv_obj_set_style_text_color(i, col, 0);
        lv_obj_set_width(i, 32);
        lv_obj_set_style_text_align(i, LV_TEXT_ALIGN_CENTER, 0);
        lv_label_set_text(i, ico);
    } else {
        lv_obj_t *c = lv_obj_create(b);
        lv_obj_remove_style_all(c);
        lv_obj_set_size(c, 6, 30);
        lv_obj_set_style_radius(c, 3, 0);
        lv_obj_set_style_bg_color(c, col, 0);
        lv_obj_set_style_bg_opa(c, LV_OPA_COVER, 0);
        lv_obj_clear_flag(c, LV_OBJ_FLAG_CLICKABLE);
    }
    lv_obj_t *colu = lv_obj_create(b);
    lv_obj_remove_style_all(colu);
    lv_obj_set_height(colu, LV_SIZE_CONTENT);
    lv_obj_set_flex_grow(colu, 1);
    lv_obj_set_flex_flow(colu, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(colu, 2, 0);
    lv_obj_clear_flag(colu, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(colu, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *l = lv_label_create(colu);
    lv_obj_set_width(l, LV_PCT(100));
    lv_label_set_long_mode(l, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(l, fuente(T_NORMAL), 0);
    lv_obj_set_style_text_color(l, C_TEXTO, 0);
    lv_label_set_text(l, titulo);
    if (titulo_out) *titulo_out = l;
    lv_obj_t *s = lv_label_create(colu);
    lv_obj_set_width(s, LV_PCT(100));
    lv_label_set_long_mode(s, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(s, fuente(T_PEQ), 0);
    lv_obj_set_style_text_color(s, C_TEXTO2, 0);
    lv_label_set_text(s, sub ? sub : "");
    if (!sub || !sub[0]) lv_obj_add_flag(s, LV_OBJ_FLAG_HIDDEN);
    if (sub_out) *sub_out = s;
    if (cb) lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, dato);
    lv_group_add_obj(g, b);
    return b;
}

static lv_obj_t *contenedor(lv_obj_t *c)
{
    lv_obj_t *k = lv_obj_create(c);
    lv_obj_remove_style_all(k);
    lv_obj_set_size(k, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(k, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(k, 6, 0);
    lv_obj_clear_flag(k, LV_OBJ_FLAG_SCROLLABLE);
    return k;
}

// Número con el separador decimal del idioma (coma en español, punto en inglés) y 'dec' decimales.
static void con_coma(double v, int dec, char *out, size_t n)
{
    snprintf(out, n, "%.*f", dec, v);
    for (char *s = out; *s; s++)
        if (*s == '.') *s = idioma_coma_decimal();
}

// Un número de las pruebas (escrito con coma, como en español) con el separador decimal del idioma.
static const char *con_sep(const char *s, char *b, size_t n)
{
    snprintf(b, n, "%s", s);
    for (char *q = b; *q; q++)
        if (*q == ',') *q = idioma_coma_decimal();
    return b;
}

// Fecha de hoy (local) si la hora es válida; si no, la de esta versión (para tener un mes que enseñar).
static bool hoy(int *y, int *m, int *d)
{
    if (hora_valida()) {
        time_t t = time(nullptr);
        struct tm lt;
        localtime_r(&t, &lt);
        *y = lt.tm_year + 1900;
        *m = lt.tm_mon + 1;
        *d = lt.tm_mday;
        return true;
    }
    *y = BOVEDA_FECHA_A;
    *m = BOVEDA_FECHA_M;
    *d = BOVEDA_FECHA_D;
    return false;
}

// «sábado, 5 de diciembre de 2026» · «Saturday, December 5, 2026»
static void texto_fecha_larga(int y, int m, int d, char *out, size_t n)
{
    idioma_fecha(out, n, FECHA_SEMANA_ANYO, y, m, d, (cal_dia_semana(y, m, d) + 1) % 7);   // 0 = lunes → 0 = domingo
}

// Hora local "8:05" de un instante dado en minutos UTC desde la medianoche UTC de esa fecha.
static void hora_local_de(int y, int m, int d, double minutos_utc, char *out, size_t n)
{
    // días desde 1970 (sin depender de la zona horaria)
    int yy = y, mm = m, dd = d;
    long dias = 0;
    {
        int a = yy - (mm <= 2);
        long era = (a >= 0 ? a : a - 399) / 400;
        long yoe = a - era * 400;
        long doy = (153 * (mm + (mm > 2 ? -3 : 9)) + 2) / 5 + dd - 1;
        long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
        dias = era * 146097 + doe - 719468;
    }
    time_t t = (time_t)(dias * 86400L + (long)lround(minutos_utc * 60.0));
    struct tm lt;
    localtime_r(&t, &lt);
    snprintf(out, n, "%d:%02d", lt.tm_hour, lt.tm_min);
}

// =====================================================================================================
// Diálogo «¿Guardar o descartar cambios?» y «¿Borrar?» (uno por editor)
// =====================================================================================================
struct DialogoUt {
    PantallaId pantalla;
    lv_obj_t *fondo, *texto, *btn[3];
    void (*accion[3])();
    bool abierto;
};
static DialogoUt D_DIA, D_LUGAR, D_CUENTA, D_CALC;
static DialogoUt *s_dlg = nullptr;   // el abierto
static lv_group_t *s_grp_dlg = nullptr;

static void dlg_cerrar(DialogoUt &d)
{
    if (!d.abierto) return;
    d.abierto = false;
    s_dlg = nullptr;
    lv_obj_add_flag(d.fondo, LV_OBJ_FLAG_HIDDEN);
    lv_group_remove_all_objs(s_grp_dlg);
    if (!ui_bd_en_prueba()) entrada_set_grupo(pantalla(d.pantalla).grp);
}

static void dlg_btn_cb(lv_event_t *e)
{
    int i = (int)(uintptr_t)lv_event_get_user_data(e);
    DialogoUt *d = s_dlg;
    if (!d || i < 0 || i > 2) return;
    void (*a)() = d->accion[i];
    dlg_cerrar(*d);
    if (a) a();
}

static void dlg_crear(DialogoUt &d, Pantalla &p, PantallaId id)
{
    d.pantalla = id;
    d.abierto = false;
    d.fondo = lv_obj_create(p.scr);
    lv_obj_remove_style_all(d.fondo);
    lv_obj_set_size(d.fondo, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(d.fondo, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(d.fondo, LV_OPA_70, 0);
    lv_obj_add_flag(d.fondo, LV_OBJ_FLAG_HIDDEN);
    lv_obj_t *t = lv_obj_create(d.fondo);
    lv_obj_remove_style_all(t);
    lv_obj_set_size(t, 296, LV_SIZE_CONTENT);
    lv_obj_center(t);
    lv_obj_set_style_bg_color(t, C_TARJETA, 0);
    lv_obj_set_style_bg_opa(t, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(t, 12, 0);
    lv_obj_set_style_pad_all(t, 10, 0);
    lv_obj_set_style_pad_row(t, 8, 0);
    lv_obj_set_flex_flow(t, LV_FLEX_FLOW_COLUMN);
    d.texto = parrafo(t, T_NORMAL, C_TEXTO, "");
    for (int i = 0; i < 3; i++) {
        d.btn[i] = boton_texto(t, nullptr, "", dlg_btn_cb, (void *)(uintptr_t)i);
        lv_obj_set_width(d.btn[i], LV_PCT(100));
        lv_obj_set_height(d.btn[i], alto_fila() + 2);
    }
}

static void dlg_abrir(DialogoUt &d, const char *texto, const char *b0, void (*a0)(), const char *b1, void (*a1)(),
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
    if (!ui_bd_en_prueba()) entrada_set_grupo(s_grp_dlg);
    lv_group_focus_obj(d.btn[0]);
    d.abierto = true;
    s_dlg = &d;
}

// =====================================================================================================
// Editores con guardado (nota del día, lugar, cuenta TOTP): deshacer si la tarjeta falla
// =====================================================================================================
enum EditorUt : uint8_t { EU_NINGUNO = 0, EU_DIA, EU_LUGAR, EU_CUENTA };
enum OpUt : uint8_t { OU_NADA = 0, OU_NUEVO, OU_CAMBIO, OU_BORRA };

static EditorUt s_eu = EU_NINGUNO;      // qué editor tiene algo cargado
static uint32_t s_eu_id = 0;            // día: su fecha; lugar y cuenta: su id (0 = nuevo)
static PantallaId s_eu_despues = P_N;   // a dónde ir tras guardar (P_N = quedarse)
static PantallaId s_eu_destino = P_N;   // a dónde se iba cuando salió el diálogo
static bool s_eu_descartar = false, s_eu_autoguardado = false, s_guardando = false;
static Texto s_orig[3];                 // lo que había al abrir (para saber si hay cambios)
static uint8_t s_orig_op[3];            // opciones de la cuenta al abrir

static OpUt s_ou = OU_NADA;
static EditorUt s_ou_tipo = EU_NINGUNO;
static int s_ou_idx = -1;
static uint32_t s_ou_sig = 1;
static NotaDia s_ou_dia;
static Lugar s_ou_lugar;
static CuentaOtp s_ou_cuenta;

static lv_obj_t *s_dia_campo, *s_dia_titulo, *s_dia_info, *s_dia_guardar, *s_dia_borrar;
static lv_obj_t *s_lu_nombre, *s_lu_lat, *s_lu_lon, *s_lu_info, *s_lu_guardar, *s_lu_borrar, *s_lu_cab;
static lv_obj_t *s_cu_nombre, *s_cu_secreto, *s_cu_info, *s_cu_guardar, *s_cu_borrar, *s_cu_dig, *s_cu_per, *s_cu_alg,
    *s_cu_cab;
static uint8_t s_cu_d = 6, s_cu_p = 30, s_cu_a = 0;

static void olvidar_ut()
{
    s_ou = OU_NADA;
    s_ou_idx = -1;
    s_ou_dia = NotaDia();
    s_ou_lugar = Lugar();
    s_ou_cuenta = CuentaOtp();
}

template <class T> static void deshacer_en(VectorSeguro<T> &v, T &viejo)
{
    switch (s_ou) {
    case OU_NUEVO: if (!v.empty()) v.pop_back(); break;
    case OU_CAMBIO: if (s_ou_idx >= 0 && s_ou_idx < (int)v.size()) std::swap(v[s_ou_idx], viejo); break;
    case OU_BORRA: if (s_ou_idx >= 0 && s_ou_idx <= (int)v.size()) v.insert(v.begin() + s_ou_idx, std::move(viejo)); break;
    default: break;
    }
}

static void deshacer_ut()
{
    BaseDatos *bd = ui_bd_datos();
    if (bd && s_ou != OU_NADA) {
        if (s_ou_tipo == EU_DIA) deshacer_en(bd->dias, s_ou_dia);
        else if (s_ou_tipo == EU_LUGAR) deshacer_en(bd->lugares, s_ou_lugar);
        else if (s_ou_tipo == EU_CUENTA) deshacer_en(bd->totp, s_ou_cuenta);
        bd->siguiente = s_ou_sig;
    }
    olvidar_ut();
}

static lv_obj_t *info_editor()
{
    return s_eu == EU_DIA ? s_dia_info : s_eu == EU_LUGAR ? s_lu_info : s_eu == EU_CUENTA ? s_cu_info : nullptr;
}

static void editor_ocupado(bool si)
{
    lv_obj_t *b[6] = {s_dia_guardar, s_dia_borrar, s_lu_guardar, s_lu_borrar, s_cu_guardar, s_cu_borrar};
    for (lv_obj_t *x : b) {
        if (!x) continue;
        if (si) lv_obj_add_state(x, LV_STATE_DISABLED);
        else lv_obj_clear_state(x, LV_STATE_DISABLED);
    }
}

static void mensaje(lv_obj_t *l, lv_color_t col, const char *t)
{
    if (!l) return;
    pintar(l, col, t);
    if (t[0]) lv_obj_scroll_to_view_recursive(l, LV_ANIM_ON);
}

static void recordar_original();   // (cada editor, más abajo)
static void refrescar_tras_guardar();

static void guardado_ut(bool ok)
{
    s_guardando = false;
    editor_ocupado(false);
    lv_obj_t *info = info_editor();
    if (!ok) {
        mensaje(info, C_ROJO, TXT(NO_SE_PUDO_GUARDAR_EN_LA_MICROSD_7));
        s_eu_despues = P_N;
        return;
    }
    OpUt op = s_ou;
    olvidar_ut();
    if (op == OU_BORRA) s_eu_descartar = true;   // ya no hay nada que editar
    else recordar_original();                    // lo guardado pasa a ser lo «original»
    mensaje(info, C_VERDE, op == OU_BORRA ? TXT(BORRADO) : TXT(GUARDADO_CIFRADO_EN_LA_MICROSD));
    refrescar_tras_guardar();
    PantallaId d = s_eu_despues;
    s_eu_despues = P_N;
    if (d != P_N) ir(d);
}

// Lanza el guardado (el cambio ya está hecho en la RAM y apuntado para deshacerlo).
static bool lanzar_guardado(PantallaId despues)
{
    lv_obj_t *info = info_editor();
    if (!ui_bd_guardar_util(deshacer_ut, guardado_ut)) {
        deshacer_ut();
        mensaje(info, C_ROJO, TXT(NO_HAY_MEMORIA_PARA_GUARDAR_O_LA));
        return false;
    }
    s_guardando = true;
    s_eu_despues = despues;
    editor_ocupado(true);
    mensaje(info, C_TEXTO2, TXT(GUARDANDO_2));
    return true;
}

static bool preparar_cambio(lv_obj_t *info)
{
    if (s_guardando || ui_bd_ocupada()) {
        mensaje(info, C_AMBAR, TXT(GUARDANDO_LO_ANTERIOR_UN_MOMENTO));
        return false;
    }
    if (!ui_bd_datos()) {
        mensaje(info, C_ROJO, ui_bd_por_que_no());
        return false;
    }
    olvidar_ut();
    s_ou_sig = ui_bd_datos()->siguiente;
    return true;
}

// Aplica en 'v' un cambio que se puede deshacer: nuevo (idx < 0), cambio o borrado (borrar = true).
template <class T> static void aplicar_en(VectorSeguro<T> &v, int idx, T &&nuevo, bool borrar, EditorUt tipo, T &guardado)
{
    s_ou_tipo = tipo;
    if (borrar) {
        s_ou = OU_BORRA;
        s_ou_idx = idx;
        guardado = std::move(v[idx]);
        v.erase(v.begin() + idx);
    } else if (idx < 0) {
        s_ou = OU_NUEVO;
        v.push_back(std::move(nuevo));
    } else {
        s_ou = OU_CAMBIO;
        s_ou_idx = idx;
        guardado = std::move(v[idx]);
        v[idx] = std::move(nuevo);
    }
}

// --- Salir de un editor -----------------------------------------------------------------------------------
static bool hay_cambios();
static bool guardar_editor(PantallaId despues);

static void dlg_guardar() { guardar_editor(s_eu_destino); }
static void dlg_descartar()
{
    s_eu_descartar = true;
    ir(s_eu_destino);
}

static bool puede_salir_editor(PantallaId destino)
{
    if (s_eu_descartar || s_guardando || !hay_cambios()) return true;
    DialogoUt &d = s_eu == EU_DIA ? D_DIA : s_eu == EU_LUGAR ? D_LUGAR : D_CUENTA;
    if (d.abierto) {   // Atrás con el diálogo abierto = seguir editando
        dlg_cerrar(d);
        return false;
    }
    s_eu_destino = destino;
    dlg_abrir(d, TXT(GUARDAR_O_DESCARTAR_CAMBIOS), TXT(GUARDAR), dlg_guardar, TXT(DESCARTAR_2),
              dlg_descartar, TXT(SEGUIR_EDITANDO), nullptr);
    return false;
}

static void al_ocultar_editor()
{
    // Al salir (guardado o descartado), lo escrito se borra de la RAM.
    if (s_eu_descartar || !hay_cambios()) {
        lv_obj_t *c[6] = {s_dia_campo, s_lu_nombre, s_lu_lat, s_lu_lon, s_cu_nombre, s_cu_secreto};
        for (lv_obj_t *t : c)
            if (t) borrar_campo(t);
        for (Texto &o : s_orig) o.liberar();
        s_eu = EU_NINGUNO;
        s_eu_id = 0;
        s_eu_descartar = false;
    }
}

// =====================================================================================================
// Lista de utilidades
// =====================================================================================================
static void ir_cb(lv_event_t *e) { ir((PantallaId)(uintptr_t)lv_event_get_user_data(e)); }

static void crear_lista()
{
    Pantalla &p = nueva_pantalla(P_UTILIDADES, P_INICIO);
    lv_obj_t *atras = cabecera(p, ICO_UTIL, TXT(UTILIDADES), C_VERDE);
    lv_obj_t *c = cuerpo(p, false);
    // Los textos, como IdTexto: la tabla va entera en la flash y, al cambiar de idioma, sale en el nuevo.
    struct Item { const char *ico; uint32_t col; IdTexto titulo, sub; PantallaId id; };
    static const Item I[] = {
        {ICO_CALC, 0x42A5F5, TX_CALCULADORA, TX_NORMAL_Y_CIENTIFICA_CON, P_UT_CALC},
        {ICO_CAL, 0xEF5350, TX_CALENDARIO, TX_FESTIVOS_DE_ESPANA_Y_NOTAS_POR, P_UT_CAL},
        {ICO_MAPA, 0x66BB6A, TX_GPS_Y_LUGARES, TX_POSICION_ALTITUD_VELOCIDAD_Y, P_UT_GPS},
        {ICO_VARITA, 0xB388FF, TX_GENERADOR, TX_CONTRASENAS_Y_FRASES_AL_AZAR, P_UT_GEN},
        {ICO_ESCUDO, 0x26C6DA, TX_CODIGOS_DE_VERIFICACION, TX_DOS_PASOS_TOTP_CON_LA_HORA_DEL, P_UT_TOTP},
        {ICO_CRONO, 0xFFB300, TX_CRONOMETRO_Y_TEMPORIZADOR, TX_CON_AVISO_EN_PANTALLA_Y_SONIDO, P_UT_CRONO},
        {ICO_SOL, 0xFFCA28, TX_SALIDA_Y_PUESTA_DE_SOL, TX_SEGUN_EL_GPS_O_UN_LUGAR_GUARDADO, P_UT_SOL},
        {ICO_BATERIA, 0x90A4AE, TX_ESTADO_Y_LINTERNA, TX_BATERIA_MICROSD_Y_LINTERNA, P_UT_EQUIPO},
        {ICO_DADOS, 0xF06292, TX_DADOS_Y_MONEDA, TX_AL_AZAR_DE_VERDAD_TRNG, P_UT_AZAR},
        {"\xEF\x84\xB0", 0xEF5350, TX_GRABADORA_DE_VOZ, TX_GRABA_Y_ESCUCHA_CIFRADA_EN_LA, P_UT_GRAB},
        {ICO_TECLADO, 0x26C6DA, TX_TECLADO_Y_RATON, TX_EL_T_DECK_COMO_TECLADO_Y_RATON, P_UT_TR},
    };
    for (const Item &it : I)
        fila(c, p.grp, it.ico, lv_color_hex(it.col), texto_de(it.titulo), texto_de(it.sub), ir_cb,
             (void *)(uintptr_t)it.id);
    lv_group_add_obj(p.grp, atras);
}

// =====================================================================================================
// 1. Calculadora
// =====================================================================================================
// El historial va en la base de datos cifrada (BaseDatos::calc):
// no se borra al bloquear ni al reiniciar, solo con «Borrar historial» (con confirmación). Se guarda
// tras cada «=» en segundo plano (si se hacen varias seguidas, van juntas en el mismo guardado). Si
// la tarjeta falla, lo hecho sigue en la pantalla, se avisa y se vuelve a intentar en la siguiente
// operación, al salir de la calculadora y antes de bloquear.
static lv_obj_t *s_ca_campo, *s_ca_res, *s_ca_sci, *s_ca_hist, *s_ca_aviso, *s_ca_btn_sci, *s_ca_btn_ang;
static bool s_ca_grados = true, s_ca_ver_sci = false;
static char s_ca_ans[32] = "";
static bool s_ca_sin_guardar = false;   // el historial de la RAM tiene algo que aún no está en la tarjeta
static bool s_ca_guardando = false;     // guardándolo ahora
static bool s_ca_fallo = false;         // falló: se espera a otra operación (sin machacar la tarjeta)
static bool s_ca_autoguardado = false;  // ya se intentó antes de bloquear
static bool s_ca_aviso_error = false;   // el aviso es de un fallo (se quita al guardar bien)

static bool s_apartado_ut = false;     // pruebas de las Utilidades en marcha (más abajo)

static const char K_C[] = "C", K_DEL[] = NO_T("DEL"), K_IGUAL[] = "=", K_SCI[] = NO_T("SCI"),
                  K_ANG[] = NO_T("ANG"), K_ANS[] = NO_T("ANS");

static void calc_aviso(lv_color_t col, const char *t, bool error = false)
{
    s_ca_aviso_error = error;
    if (!s_ca_aviso) return;
    pintar(s_ca_aviso, col, t);
    if (t[0]) lv_obj_clear_flag(s_ca_aviso, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(s_ca_aviso, LV_OBJ_FLAG_HIDDEN);
}

// El historial que se ve: el de la bóveda o, con ella cerrada por detrás (V7), el de memoria.
static VectorSeguro<OperacionCalc> *calc_lista()
{
    BaseDatos *bd = ui_bd_datos();
    if (bd) return &bd->calc;
    return (cerrada() && uc()) ? &s_uc->calc : nullptr;
}

static void calc_olvidar_memoria()
{
    if (s_uc) VectorSeguro<OperacionCalc>().swap(s_uc->calc);   // cada texto se borra de la RAM al soltarse
}

static void calc_pintar_hist()
{
    if (!s_ca_hist) return;
    lv_obj_clean(s_ca_hist);
    VectorSeguro<OperacionCalc> *v = calc_lista();
    if (!v) {
        parrafo(s_ca_hist, T_PEQ, C_TEXTO2, ui_bd_por_que_no());
        return;
    }
    if (!ui_bd_datos()) parrafo(s_ca_hist, T_PEQ, C_AMBAR, TXT(SB_CALC_SOLO_MEMORIA));
    if (v->empty()) {
        parrafo(s_ca_hist, T_PEQ, C_TEXTO2, TXT(VACIO_LOS_RESULTADOS_SALEN_AQUI));
        return;
    }
    for (size_t i = v->size(); i-- > 0;) {   // la más nueva arriba
        char t[BD_MAX_EXPR * 4 + BD_MAX_RESULTADO + 8];
        snprintf(t, sizeof(t), "%s = %s", (*v)[i].expr.c(), (*v)[i].res.c());
        parrafo(s_ca_hist, T_NORMAL, C_TEXTO, t);
    }
}

static void calc_guardado_cb(bool ok)
{
    s_ca_guardando = false;
    if (ok) {
        if (s_ca_aviso_error && !s_ca_sin_guardar) calc_aviso(C_TEXTO2, "");
        return;
    }
    s_ca_sin_guardar = true;
    s_ca_fallo = true;
    calc_aviso(C_ROJO, TXT(NO_SE_PUDO_GUARDAR_EL_HISTORIAL),
               true);
}

// Lanza el guardado del historial si hace falta y se puede (si no, ui_util_loop lo vuelve a mirar).
static void calc_intentar_guardar()
{
    if (!s_ca_sin_guardar || s_ca_guardando || s_ca_fallo) return;
    if (!ui_bd_datos() || ui_bd_ocupada()) return;
    if (ui_bd_en_prueba() && !s_apartado_ut) return;   // en mitad de las pruebas de Notas: después
    if (!ui_bd_guardar_util(nullptr, calc_guardado_cb)) {   // (sin «deshacer»: lo hecho sigue en la pantalla)
        s_ca_fallo = true;
        calc_aviso(C_ROJO, TXT(NO_HAY_MEMORIA_PARA_GUARDAR_EL), true);
        return;
    }
    s_ca_guardando = true;
    s_ca_sin_guardar = false;
}

static void calc_pedir_guardar()
{
    s_ca_sin_guardar = true;
    s_ca_fallo = false;
    calc_intentar_guardar();
}

static bool calc_igual()
{
    const char *e = txt(s_ca_campo);
    double r = 0;
    char err[80];
    if (!calc_evaluar(e, s_ca_grados, &r, err, sizeof(err))) {
        char t[110];
        snprintf(t, sizeof(t), LV_SYMBOL_WARNING " %s", err);
        pintar(s_ca_res, C_ROJO, t);
        return false;
    }
    char res[32];
    calc_formatear(r, res, sizeof(res));
    char t[48];
    snprintf(t, sizeof(t), "= %s", res);
    pintar(s_ca_res, C_TEXTO, t);
    snprintf(s_ca_ans, sizeof(s_ca_ans), "%s", res);
    BaseDatos *bd = ui_bd_datos();
    VectorSeguro<OperacionCalc> *mem = (!bd && cerrada() && uc()) ? &s_uc->calc : nullptr;
    if (mem) {
        // Bóveda cerrada por detrás (V7): al historial de memoria, que nunca se guarda.
        bool repetida = !mem->empty() && !strcmp(mem->back().expr.c(), e) && !strcmp(mem->back().res.c(), res);
        if (!repetida && !bd_anadir_calc_en(*mem, e, res)) calc_aviso(C_ROJO, TXT(NO_HAY_MEMORIA_PARA_EL_HISTORIAL), true);
    } else if (!bd) {
        calc_aviso(C_AMBAR, TXT(ESTA_OPERACION_NO_VA_AL));
    } else if (!bd->calc.empty() && !strcmp(bd->calc.back().expr.c(), e) && !strcmp(bd->calc.back().res.c(), res)) {
        // la misma operación otra vez (p. ej. Intro dos veces): no se repite
    } else if (!bd_anadir_calc(*bd, e, res)) {
        calc_aviso(C_ROJO, TXT(NO_HAY_MEMORIA_PARA_EL_HISTORIAL), true);
    } else {
        calc_pedir_guardar();
    }
    calc_pintar_hist();
    return true;
}

static void calc_limpiar()
{
    lv_textarea_set_text(s_ca_campo, "");
    lv_label_set_text(s_ca_res, "");
}

static void calc_ans()
{
    if (s_ca_ans[0]) lv_textarea_add_text(s_ca_campo, s_ca_ans);
}

static void calc_cambiar_angulo()
{
    s_ca_grados = !s_ca_grados;
    texto_boton(s_ca_btn_ang, s_ca_grados ? TXT(GRADOS) : TXT(RADIANES));
}

static void calc_tecla_cb(lv_event_t *ev)
{
    const char *k = (const char *)lv_event_get_user_data(ev);
    if (k == K_C) {
        calc_limpiar();
    } else if (k == K_DEL) {
        lv_textarea_del_char(s_ca_campo);
    } else if (k == K_IGUAL) {
        calc_igual();
    } else if (k == K_SCI) {
        s_ca_ver_sci = !s_ca_ver_sci;
        if (s_ca_ver_sci) lv_obj_clear_flag(s_ca_sci, LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(s_ca_sci, LV_OBJ_FLAG_HIDDEN);
        texto_boton(s_ca_btn_sci, s_ca_ver_sci ? TXT(CIENTIFICA) : TXT(CIENTIFICA_2));
    } else if (k == K_ANG) {
        calc_cambiar_angulo();
    } else if (k == K_ANS) {
        calc_ans();
    } else {
        lv_textarea_add_text(s_ca_campo, k);
    }
}

static void calc_listo_cb(lv_event_t *e)
{
    (void)e;
    calc_igual();
}

// --- Atajos del teclado físico -----------------------------------------
// Las cifras y los signos se escriben con Sym, como siempre (un toque, o dos para dejarlo fijo). Sin
// Sym, cada letra es una operación (con Mayús delante, su «otra» versión). Intro = «=» y Retroceso =
// borrar, como en cualquier campo. Los botones de la pantalla no pasan por aquí: siguen igual.
static const char *ayuda_atajos()
{
    return TXT(S_R_M_D_P_POTENCIA_C_BORRA_TODO);
}

// Letra que llega del teclado (LVGL recibe las no ASCII como sus bytes UTF-8 empaquetados: é = C3 A9
// -> 0xA9C3). Las vocales con tilde y la ñ (de una pulsación larga sin querer) cuentan como su letra.
static uint32_t calc_letra(uint32_t k)
{
    if ((k >= 'a' && k <= 'z') || (k >= 'A' && k <= 'Z')) return k;
    if ((k & 0xFFFF0000u) || (k & 0xFF) != 0xC3) return 0;
    switch (0xC0 | ((k >> 8) & 0x3F)) {
    case 0xE1: return 'a';  case 0xC1: return 'A';
    case 0xE9: return 'e';  case 0xC9: return 'E';
    case 0xED: return 'i';  case 0xCD: return 'I';
    case 0xF3: return 'o';  case 0xD3: return 'O';
    case 0xFA: return 'u';  case 0xDA: return 'U';
    case 0xF1: return 'n';  case 0xD1: return 'N';
    default: return 0;
    }
}

// Hace lo de una letra. false si esa letra no tiene atajo (entonces no se escribe nada).
static bool calc_atajo(uint32_t c)
{
    bool may = c >= 'A' && c <= 'Z';
    switch (may ? c + 32 : c) {
    case 's': lv_textarea_add_text(s_ca_campo, "+"); break;
    case 'r': lv_textarea_add_text(s_ca_campo, "-"); break;
    case 'm': lv_textarea_add_text(s_ca_campo, "\xC3\x97"); break;
    case 'd': lv_textarea_add_text(s_ca_campo, "\xC3\xB7"); break;
    case 'p': lv_textarea_add_text(s_ca_campo, "%"); break;
    case 'e': lv_textarea_add_text(s_ca_campo, may ? "e" : "^"); break;
    case 'c': calc_limpiar(); break;
    case 'n': lv_textarea_add_text(s_ca_campo, may ? "asin(" : "sin("); break;
    case 'o': lv_textarea_add_text(s_ca_campo, may ? "acos(" : "cos("); break;
    case 't': lv_textarea_add_text(s_ca_campo, may ? "atan(" : "tan("); break;
    case 'l': lv_textarea_add_text(s_ca_campo, may ? "ln(" : "log("); break;
    case 'x': lv_textarea_add_text(s_ca_campo, "exp("); break;
    case 'v': lv_textarea_add_text(s_ca_campo, "\xE2\x88\x9A"); break;
    case 'q': lv_textarea_add_text(s_ca_campo, "^2"); break;
    case 'f': lv_textarea_add_text(s_ca_campo, "!"); break;
    case 'i': lv_textarea_add_text(s_ca_campo, "\xCF\x80"); break;
    case 'a': calc_ans(); break;
    case 'g': calc_cambiar_angulo(); break;
    default: return false;
    }
    return true;
}

// Llega antes que al campo (LV_EVENT_PREPROCESS): las letras no se escriben, son atajos.
static void calc_tecla_fisica_cb(lv_event_t *e)
{
    const uint32_t *k = (const uint32_t *)lv_event_get_param(e);
    uint32_t c = k ? calc_letra(*k) : 0;
    if (!c) return;   // cifras y signos (con Sym), Intro, Retroceso, flechas: como siempre
    lv_event_stop_processing(e);
    calc_atajo(c);
}

// --- Borrar el historial (con confirmación) -----------------------------------------------------------------
static void calc_borrar_si()
{
    BaseDatos *bd = ui_bd_datos();
    if (!bd) {
        calc_aviso(C_ROJO, ui_bd_por_que_no(), true);
        return;
    }
    VectorSeguro<OperacionCalc>().swap(bd->calc);   // cada texto se borra de la RAM al soltarse
    calc_pintar_hist();
    calc_aviso(C_VERDE, TXT(HISTORIAL_BORRADO));
    calc_pedir_guardar();
}

static void calc_borrar_hist_cb(lv_event_t *e)
{
    (void)e;
    if (pide_clave(P_UT_CALC)) return;   // (V7) el historial guardado pide la contraseña
    BaseDatos *bd = ui_bd_datos();
    if (!bd) {
        calc_aviso(C_ROJO, ui_bd_por_que_no(), true);
        return;
    }
    if (bd->calc.empty()) {
        calc_aviso(C_TEXTO2, TXT(EL_HISTORIAL_YA_ESTA_VACIO));
        return;
    }
    dlg_abrir(D_CALC, TXT(BORRAR_TODO_EL_HISTORIAL_DE_LA), TXT(BORRAR_4),
              calc_borrar_si, TXT(CANCELAR_2), nullptr, nullptr, nullptr);
}

static bool calc_puede_salir(PantallaId destino)
{
    (void)destino;
    if (D_CALC.abierto) {   // Atrás con la pregunta abierta = no borrar
        dlg_cerrar(D_CALC);
        return false;
    }
    return true;
}

static void al_mostrar_calc()
{
    calc_pintar_hist();
    VectorSeguro<OperacionCalc> *v = calc_lista();
    if (!s_ca_ans[0] && v && !v->empty()) snprintf(s_ca_ans, sizeof(s_ca_ans), "%s", v->back().res.c());
}

static void al_ocultar_calc()
{
    // (V7) Lo calculado con la bóveda cerrada por detrás se borra al salir de la calculadora: nunca se guarda.
    if (s_uc && !s_uc->calc.empty()) {
        calc_olvidar_memoria();
        if (!ui_bd_datos()) cripto_borrar(s_ca_ans, sizeof(s_ca_ans));
    }
    if (s_ca_sin_guardar) {   // falló antes: se reintenta al salir
        s_ca_fallo = false;
        calc_intentar_guardar();
    }
}

static void filas_teclas(lv_obj_t *c, lv_group_t *g, const char *const *teclas, const char *const *etiquetas, int n)
{
    lv_obj_t *f = nullptr;
    for (int i = 0; i < n; i++) {
        if (i % 4 == 0) f = fila_botones(c);
        lv_obj_t *b = boton(f, g, etiquetas[i], calc_tecla_cb, (void *)teclas[i]);
        lv_obj_set_width(b, 60);
        if (teclas[i] == K_IGUAL) lv_obj_set_style_bg_color(b, lv_color_hex(0x00838F), 0);
    }
}

static void crear_calc()
{
    Pantalla &p = nueva_pantalla(P_UT_CALC, P_UTILIDADES);
    lv_obj_t *atras = cabecera(p, ICO_CALC, TXT(CALCULADORA), lv_color_hex(0x42A5F5));
    lv_obj_t *c = cuerpo(p, true);
    s_ca_campo = crear_campo(c, p.grp, false, TXT(CIFRAS_CON_SYM_S_R_M_D), BD_MAX_EXPR);
    lv_obj_add_event_cb(s_ca_campo, calc_listo_cb, LV_EVENT_READY, nullptr);
    lv_obj_add_event_cb(s_ca_campo, calc_tecla_fisica_cb, (lv_event_code_t)(LV_EVENT_KEY | LV_EVENT_PREPROCESS), nullptr);
    s_ca_res = grande(c, &font_es_22, C_TEXTO, "");
    lv_obj_set_style_text_align(s_ca_res, LV_TEXT_ALIGN_RIGHT, 0);
    const char *tecla_sep = idioma_coma_decimal() == '.' ? "." : ",";   // la tecla de los decimales, la del idioma
    const char *const T[] = {K_C, K_DEL, "(", ")", "7", "8", "9", "\xC3\xB7", "4", "5", "6", "\xC3\x97",
                             "1", "2", "3", "-", "0", tecla_sep, "%", "+"};
    const char *const E[] = {"C", LV_SYMBOL_BACKSPACE, "(", ")", "7", "8", "9", "\xC3\xB7", "4", "5", "6",
                             "\xC3\x97", "1", "2", "3", "\xE2\x88\x92", "0", tecla_sep, "%", "+"};
    filas_teclas(c, p.grp, T, E, 20);
    lv_obj_t *f = fila_botones(c);
    s_ca_btn_sci = boton(f, p.grp, s_ca_ver_sci ? TXT(CIENTIFICA) : TXT(CIENTIFICA_2), calc_tecla_cb,
                         (void *)K_SCI);
    lv_obj_t *ig = boton(f, p.grp, "=", calc_tecla_cb, (void *)K_IGUAL);
    lv_obj_set_style_bg_color(ig, lv_color_hex(0x00838F), 0);
    s_ca_sci = contenedor(c);
    static const char *const TS[] = {"sin(", "cos(", "tan(", "\xE2\x88\x9A", "asin(", "acos(", "atan(", "^",
                                     "log(", "ln(", "\xCF\x80", "e", "^2", "!", K_ANS, "exp("};
    static const char *const ES[] = {"sin", "cos", "tan", "\xE2\x88\x9A", "asin", "acos", "atan", "x^y",
                                     "log", "ln", "\xCF\x80", "e", "x\xC2\xB2", "n!", NO_T("Ans"), "exp"};
    filas_teclas(s_ca_sci, p.grp, TS, ES, 16);
    lv_obj_t *fa = fila_botones(s_ca_sci);
    s_ca_btn_ang = boton(fa, p.grp, s_ca_grados ? TXT(GRADOS) : TXT(RADIANES), calc_tecla_cb, (void *)K_ANG);
    if (!s_ca_ver_sci) lv_obj_add_flag(s_ca_sci, LV_OBJ_FLAG_HIDDEN);
    seccion(c, TXT(ATAJOS_DEL_TECLADO));
    parrafo(c, T_PEQ, C_TEXTO2, ayuda_atajos());
    seccion(c, TXT(HISTORIAL_CIFRADO_EN_LA_BOVEDA));
    s_ca_aviso = parrafo(c, T_PEQ, C_TEXTO2, "");
    lv_obj_add_flag(s_ca_aviso, LV_OBJ_FLAG_HIDDEN);
    s_ca_hist = contenedor(c);
    calc_pintar_hist();
    lv_obj_t *fb = fila_botones(c);
    boton(fb, p.grp, TXT(BORRAR_HISTORIAL), calc_borrar_hist_cb, nullptr);
    lv_group_add_obj(p.grp, atras);
    p.al_mostrar = al_mostrar_calc;
    p.al_ocultar = al_ocultar_calc;
    p.puede_salir = calc_puede_salir;
    dlg_crear(D_CALC, p, P_UT_CALC);
}

// =====================================================================================================
// 2. Calendario y nota del día
// =====================================================================================================
static int s_cal_y = 0, s_cal_m = 0, s_cal_sel = 1;   // mes que se ve y día elegido
static lv_obj_t *s_cal_titulo, *s_cal_dia[42], *s_cal_info, *s_cal_nota_btn;
static uint8_t s_cal_num[42];      // día de cada casilla (0 = vacía)
static bool s_cal_festivo[42], s_cal_con_nota[42];

static void cal_pintar_info()
{
    if (!s_cal_info) return;
    char t[400], f[64];
    texto_fecha_larga(s_cal_y, s_cal_m, s_cal_sel, f, sizeof(f));
    const char *fe = cal_festivo(s_cal_y, s_cal_m, s_cal_sel);
    size_t u = snprintf(t, sizeof(t), "%s", f);
    if (fe && u < sizeof(t)) u += snprintf(t + u, sizeof(t) - u, TXT(FIESTA_NACIONAL), fe);
    BaseDatos *bd = ui_bd_datos();
    int i = bd ? bd->indice_dia(cal_fecha(s_cal_y, s_cal_m, s_cal_sel)) : -1;
    if (i >= 0 && u < sizeof(t)) {
        char prim[120];
        const char *x = bd->dias[i].texto.c();
        size_t k = 0;
        while (x[k] && x[k] != '\n' && k + 1 < sizeof(prim)) {
            prim[k] = x[k];
            k++;
        }
        while (k && ((uint8_t)prim[k] & 0xC0) == 0x80) k--;   // sin cortar una letra UTF-8
        prim[k] = 0;
        u += snprintf(t + u, sizeof(t) - u, TXT(NOTA_2), prim, x[k] ? "…" : "");
    }
    if (!bd && u < sizeof(t)) snprintf(t + u, sizeof(t) - u, "\n%s", ui_bd_por_que_no());
    lv_label_set_text(s_cal_info, t);
    texto_boton(s_cal_nota_btn, i >= 0 ? TXT(VER_O_CAMBIAR_LA_NOTA) : TXT(ESCRIBIR_UNA_NOTA));
}

static void cal_mostrar_mes(int y, int m)
{
    s_cal_y = y;
    s_cal_m = m;
    if (s_cal_sel > cal_dias_mes(y, m)) s_cal_sel = cal_dias_mes(y, m);
    char t[40];
    idioma_fecha(t, sizeof(t), FECHA_MES_ANYO, y, m, 1);   // «diciembre de 2026» · «December 2026»
    if (t[0] >= 'a' && t[0] <= 'z') t[0] = (char)(t[0] - 'a' + 'A');
    lv_label_set_text(s_cal_titulo, t);
    int ty = 0, tm = 0, td = 0;
    bool hay_hoy = hoy(&ty, &tm, &td);
    int primero = cal_dia_semana(y, m, 1), dias = cal_dias_mes(y, m);
    BaseDatos *bd = ui_bd_datos();
    for (int k = 0; k < 42; k++) {
        lv_obj_t *b = s_cal_dia[k];
        int d = k - primero + 1;
        if (d < 1 || d > dias) {
            s_cal_num[k] = 0;
            lv_obj_add_flag(b, LV_OBJ_FLAG_HIDDEN);
            continue;
        }
        lv_obj_clear_flag(b, LV_OBJ_FLAG_HIDDEN);
        s_cal_num[k] = (uint8_t)d;
        char n[4];
        snprintf(n, sizeof(n), "%d", d);
        texto_boton(b, n);
        s_cal_festivo[k] = cal_festivo(y, m, d) != nullptr;
        s_cal_con_nota[k] = bd && bd->indice_dia(cal_fecha(y, m, d)) >= 0;
        bool domingo = (k % 7) == 6;
        lv_obj_set_style_text_color(b, (s_cal_festivo[k] || domingo) ? C_ROJO : C_TEXTO, 0);
        lv_obj_set_style_border_side(b, LV_BORDER_SIDE_BOTTOM, 0);
        lv_obj_set_style_border_width(b, s_cal_con_nota[k] ? 3 : 0, 0);
        lv_obj_set_style_border_color(b, C_AMBAR, 0);
        bool es_hoy = hay_hoy && y == ty && m == tm && d == td;
        lv_obj_set_style_bg_color(b, es_hoy ? lv_color_hex(0x00838F) : (s_cal_festivo[k] ? lv_color_hex(0x3A2023) : C_TARJETA), 0);
    }
    cal_pintar_info();
}

static void cal_dia_cb(lv_event_t *e)
{
    int k = (int)(uintptr_t)lv_event_get_user_data(e);
    if (k < 0 || k >= 42 || !s_cal_num[k]) return;
    s_cal_sel = s_cal_num[k];
    cal_pintar_info();
}

static void abrir_dia(uint32_t fecha);
static void cal_nota_cb(lv_event_t *e)
{
    (void)e;
    if (pide_clave(P_UT_CAL)) return;   // (V7) las notas de los días piden la contraseña
    abrir_dia(cal_fecha(s_cal_y, s_cal_m, s_cal_sel));
}

static void cal_mover_cb(lv_event_t *e)
{
    int k = (int)(intptr_t)lv_event_get_user_data(e);
    int y = s_cal_y, m = s_cal_m;
    if (k == 0) {
        int d;
        hoy(&y, &m, &d);
        s_cal_sel = d;
    } else {
        m += k;
        if (m < 1) { m = 12; y--; }
        if (m > 12) { m = 1; y++; }
    }
    cal_mostrar_mes(y, m);
}

static void al_mostrar_cal()
{
    if (!s_cal_y) {
        int d;
        hoy(&s_cal_y, &s_cal_m, &d);
        s_cal_sel = d;
    }
    cal_mostrar_mes(s_cal_y, s_cal_m);
}

static void crear_cal()
{
    Pantalla &p = nueva_pantalla(P_UT_CAL, P_UTILIDADES);
    lv_obj_t *atras = cabecera(p, ICO_CAL, TXT(CALENDARIO), lv_color_hex(0xEF5350));
    lv_obj_t *c = cuerpo(p, false);
    lv_obj_t *f = fila_botones(c);
    boton(f, p.grp, LV_SYMBOL_LEFT, cal_mover_cb, (void *)(intptr_t)-1, false);
    s_cal_titulo = lv_label_create(f);
    lv_obj_set_flex_grow(s_cal_titulo, 1);
    lv_obj_set_style_text_font(s_cal_titulo, fuente(T_NORMAL), 0);
    lv_obj_set_style_text_align(s_cal_titulo, LV_TEXT_ALIGN_CENTER, 0);
    boton(f, p.grp, LV_SYMBOL_RIGHT, cal_mover_cb, (void *)(intptr_t)1, false);
    boton(f, p.grp, TXT(HOY), cal_mover_cb, (void *)(intptr_t)0, false);
    // Cabecera de los días y la rejilla (7 columnas; lunes primero, como en España)
    lv_obj_t *r = lv_obj_create(c);
    lv_obj_remove_style_all(r);
    lv_obj_set_size(r, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_style_pad_all(r, 3, 0);
    lv_obj_set_style_pad_column(r, 3, 0);
    lv_obj_set_style_pad_row(r, 3, 0);
    lv_obj_clear_flag(r, LV_OBJ_FLAG_SCROLLABLE);
    for (int i = 0; i < 7; i++) {
        lv_obj_t *l = lv_label_create(r);
        lv_obj_set_width(l, 38);
        lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_text_font(l, fuente(T_PEQ), 0);
        lv_obj_set_style_text_color(l, i == 6 ? C_ROJO : C_TEXTO2, 0);
        lv_label_set_text(l, idioma_dia_letra(i));   // L M X J V S D · M T W T F S S
    }
    for (int k = 0; k < 42; k++) {
        lv_obj_t *b = boton_texto(r, p.grp, "", cal_dia_cb, (void *)(uintptr_t)k);
        lv_obj_set_size(b, 38, alto_fila() - 10);
        lv_obj_set_style_pad_all(b, 0, 0);
        lv_obj_set_style_radius(b, 6, 0);
        lv_obj_add_event_cb(b, cal_dia_cb, LV_EVENT_FOCUSED, (void *)(uintptr_t)k);   // con la bola: elegir al pasar
        s_cal_dia[k] = b;
    }
    s_cal_info = parrafo(c, T_NORMAL, C_TEXTO, "");
    lv_obj_t *fb = fila_botones(c);
    s_cal_nota_btn = boton(fb, p.grp, TXT(ESCRIBIR_UNA_NOTA), cal_nota_cb, nullptr);
    parrafo(c, T_PEQ, C_TEXTO2, TXT(EN_ROJO_DOMINGOS_Y_FIESTAS));
    lv_group_add_obj(p.grp, atras);
    p.al_mostrar = al_mostrar_cal;
}

// --- Nota del día --------------------------------------------------------------------------------------------
static void abrir_dia(uint32_t fecha)
{
    BaseDatos *bd = ui_bd_datos();
    if (!bd || s_guardando) {
        if (s_cal_info) pintar(s_cal_info, C_ROJO, ui_bd_por_que_no());
        return;
    }
    int y, m, d;
    if (!cal_desde_fecha(fecha, &y, &m, &d)) return;
    s_eu = EU_DIA;
    s_eu_id = fecha;
    s_eu_descartar = s_eu_autoguardado = false;
    int i = bd->indice_dia(fecha);
    poner_en_campo(s_dia_campo, i >= 0 ? bd->dias[i].texto.c() : "");
    s_orig[0].poner(i >= 0 ? bd->dias[i].texto.c() : "", BD_MAX_TEXTO_DIA);
    char t[80];
    idioma_fecha(t, sizeof(t), FECHA_LARGA_ANYO, y, m, d);   // «8 de diciembre de 2026» · «December 8, 2026»
    lv_label_set_text(s_dia_titulo, t);
    const char *fe = cal_festivo(y, m, d);
    char inf[120];
    snprintf(inf, sizeof(inf), "%s%s", fe ? TXT(FIESTA_NACIONAL_2) : "", fe ? fe : "");
    mensaje(s_dia_info, C_TEXTO2, inf);
    if (i >= 0) lv_obj_clear_state(s_dia_borrar, LV_STATE_DISABLED);
    else lv_obj_add_state(s_dia_borrar, LV_STATE_DISABLED);
    ir(P_UT_DIA);
}

static bool guardar_dia(PantallaId despues)
{
    if (!preparar_cambio(s_dia_info)) return false;
    BaseDatos *bd = ui_bd_datos();
    int i = bd->indice_dia(s_eu_id);
    const char *x = txt(s_dia_campo);
    if (en_blanco(x)) {   // una nota vacía no se guarda: si había, se borra
        if (i < 0) {
            s_eu_descartar = true;
            ir(despues != P_N ? despues : P_UT_CAL);
            return true;
        }
        aplicar_en(bd->dias, i, NotaDia(), true, EU_DIA, s_ou_dia);
        return lanzar_guardado(despues);
    }
    NotaDia n;
    n.id = i >= 0 ? bd->dias[i].id : bd->nuevo_id();
    n.fecha = s_eu_id;
    n.mod = ui_bd_ahora();
    if (!n.texto.poner(x, BD_MAX_TEXTO_DIA)) {
        mensaje(s_dia_info, C_ROJO, TXT(NO_HAY_MEMORIA_NO_HA_CAMBIADO));
        bd->siguiente = s_ou_sig;
        return false;
    }
    aplicar_en(bd->dias, i, std::move(n), false, EU_DIA, s_ou_dia);
    return lanzar_guardado(despues);
}

static void dia_guardar_cb(lv_event_t *e)
{
    (void)e;
    guardar_dia(P_N);
}

static void dia_borrar_si()
{
    if (!preparar_cambio(s_dia_info)) return;
    BaseDatos *bd = ui_bd_datos();
    int i = bd->indice_dia(s_eu_id);
    if (i < 0) return;
    aplicar_en(bd->dias, i, NotaDia(), true, EU_DIA, s_ou_dia);
    lanzar_guardado(P_UT_CAL);
}

static void dia_borrar_cb(lv_event_t *e)
{
    (void)e;
    dlg_abrir(D_DIA, TXT(BORRAR_LA_NOTA_DE_ESTE_DIA), TXT(BORRAR_4), dia_borrar_si, TXT(CANCELAR_2), nullptr, nullptr,
              nullptr);
}

static void crear_dia()
{
    Pantalla &p = nueva_pantalla(P_UT_DIA, P_UT_CAL);
    lv_obj_t *atras = cabecera(p, ICO_CAL, TXT(NOTA_DEL_DIA), lv_color_hex(0xEF5350), &s_dia_titulo);
    lv_obj_t *c = cuerpo(p, true);
    s_dia_campo = crear_campo(c, p.grp, false, TXT(ESCRIBE_LA_NOTA_DE_ESTE_DIA), BD_MAX_TEXTO_DIA, 110);
    lv_obj_t *f = fila_botones(c);
    s_dia_guardar = boton(f, p.grp, TXT(GUARDAR), dia_guardar_cb, nullptr);
    s_dia_borrar = boton(f, p.grp, TXT(BORRAR_4), dia_borrar_cb, nullptr);
    s_dia_info = parrafo(c, T_PEQ, C_TEXTO2, "");
    lv_group_add_obj(p.grp, atras);
    p.puede_salir = puede_salir_editor;
    p.al_ocultar = al_ocultar_editor;
    dlg_crear(D_DIA, p, P_UT_DIA);
}

// =====================================================================================================
// 3. GPS y lugares
// =====================================================================================================
static lv_obj_t *s_gps_estado, *s_gps_coord, *s_gps_datos, *s_gps_lista, *s_gps_aqui;
struct FilaLugar {
    lv_obj_t *sub;
    uint32_t id;
};
static VectorSeguro<FilaLugar> s_filas_lugar;

static void texto_lugar(const Lugar &x, const PosicionGps &p, char *out, size_t n)
{
    double la = x.lat_e7 / 1e7, lo = x.lon_e7 / 1e7;
    if (p.valida) {
        char dist[24];
        double r = geo_rumbo(p.lat, p.lon, la, lo);
        geo_texto_distancia(geo_distancia_m(p.lat, p.lon, la, lo), dist, sizeof(dist));
        snprintf(out, n, TXT(HACIA_EL), dist, geo_cardinal(r), (int)lround(r) % 360);
    } else {
        geo_texto_coord(la, lo, out, n);
    }
}

static void abrir_lugar(uint32_t id, bool aqui);
static void lugar_fila_cb(lv_event_t *e)
{
    if (pide_clave(P_UT_GPS)) return;   // (V7) los lugares piden la contraseña
    abrir_lugar((uint32_t)(uintptr_t)lv_event_get_user_data(e), false);
}

static void gps_pintar_lista()
{
    lv_obj_clean(s_gps_lista);
    s_filas_lugar.clear();
    BaseDatos *bd = ui_bd_datos();
    if (!bd) {
        parrafo(s_gps_lista, T_PEQ, C_ROJO, ui_bd_por_que_no());
        return;
    }
    if (bd->lugares.empty()) {
        parrafo(s_gps_lista, T_PEQ, C_TEXTO2, TXT(AUN_NO_HAY_LUGARES_GUARDAR_AQUI));
        return;
    }
    PosicionGps p;
    gps_posicion(&p);
    // Orden: el más cercano primero (con posición) o por nombre (sin ella).
    VectorSeguro<uint16_t> orden;
    for (size_t i = 0; i < bd->lugares.size(); i++) orden.push_back((uint16_t)i);
    const BaseDatos *b = bd;
    std::sort(orden.begin(), orden.end(), [b, &p](uint16_t x, uint16_t y) {
        const Lugar &a = b->lugares[x], &c = b->lugares[y];
        if (p.valida)
            return geo_distancia_m(p.lat, p.lon, a.lat_e7 / 1e7, a.lon_e7 / 1e7) <
                   geo_distancia_m(p.lat, p.lon, c.lat_e7 / 1e7, c.lon_e7 / 1e7);
        char k1[64], k2[64];
        bd_clave_orden(a.nombre.c(), k1, sizeof(k1));
        bd_clave_orden(c.nombre.c(), k2, sizeof(k2));
        return strcmp(k1, k2) < 0;
    });
    Pantalla &pa = pantalla(P_UT_GPS);
    for (uint16_t k : orden) {
        const Lugar &x = bd->lugares[k];
        char s[80];
        texto_lugar(x, p, s, sizeof(s));
        FilaLugar fl;
        fila(s_gps_lista, pa.grp, nullptr, C_VERDE, x.nombre.c(), s, lugar_fila_cb, (void *)(uintptr_t)x.id, &fl.sub);
        fl.id = x.id;
        s_filas_lugar.push_back(fl);
    }
    // el botón Atrás, siempre el último del grupo
    lv_obj_t *atras = lv_obj_get_child(lv_obj_get_child(pa.scr, 0), 0);
    if (atras) {
        lv_group_remove_obj(atras);
        lv_group_add_obj(pa.grp, atras);
    }
}

static void gps_refrescar(bool lista_entera)
{
    PosicionGps p;
    gps_posicion(&p);
    char t[160];
    GpsEstado e = gps_estado();
    const char *est = e == GPS_DETECTANDO ? TXT(BUSCANDO_EL_MODULO) : e == GPS_NO_ENCONTRADO ? TXT(NO_SE_ENCUENTRA_EL_MODULO)
                    : p.valida ? TXT(CON_POSICION) : TXT(SIN_POSICION_MEJOR_AL_AIRE_LIBRE);
    char hd[16] = "";
    if (p.valida && p.hdop > 0) con_coma(p.hdop, 1, hd, sizeof(hd));
    snprintf(t, sizeof(t), TXT(GPS_SATELITES_2), est, gps_satelites(), hd[0] ? TXT(PRECISION) : "", hd);
    pintar(s_gps_estado, p.valida ? C_VERDE : C_AMBAR, t);
    if (p.valida) {
        geo_texto_coord(p.lat, p.lon, t, sizeof(t));
        lv_label_set_text(s_gps_coord, t);
        char alt[24] = "—", vel[24], rum[40] = "";
        if (p.hay_altitud) snprintf(alt, sizeof(alt), "%d m", (int)lround(p.altitud_m));
        con_coma(p.velocidad_kmh, 1, vel, sizeof(vel));
        if (p.hay_rumbo) snprintf(rum, sizeof(rum), TXT(RUMBO), (int)lround(p.rumbo) % 360, geo_cardinal(p.rumbo));
        snprintf(t, sizeof(t), TXT(ALTITUD_VELOCIDAD_KM_H), alt, vel, rum);
        lv_label_set_text(s_gps_datos, t);
        lv_obj_clear_state(s_gps_aqui, LV_STATE_DISABLED);
    } else {
        lv_label_set_text(s_gps_coord, "—");
        lv_label_set_text(s_gps_datos, TXT(SIN_POSICION_TODAVIA_TARDA_DE_1));
        lv_obj_add_state(s_gps_aqui, LV_STATE_DISABLED);
    }
    if (lista_entera) {
        gps_pintar_lista();
        return;
    }
    BaseDatos *bd = ui_bd_datos();   // solo las distancias (sin rehacer la lista ni mover el foco)
    for (const FilaLugar &fl : s_filas_lugar) {
        int i = bd ? bd->indice_lugar(fl.id) : -1;
        if (i < 0) continue;
        texto_lugar(bd->lugares[i], p, t, sizeof(t));
        lv_label_set_text(fl.sub, t);
    }
}

static void al_mostrar_gps() { gps_refrescar(true); }

static void gps_aqui_cb(lv_event_t *e)
{
    (void)e;
    if (pide_clave(P_UT_GPS)) return;
    abrir_lugar(0, true);
}

static void gps_nuevo_cb(lv_event_t *e)
{
    (void)e;
    if (pide_clave(P_UT_GPS)) return;
    abrir_lugar(0, false);
}

static void crear_gps()
{
    Pantalla &p = nueva_pantalla(P_UT_GPS, P_UTILIDADES);
    lv_obj_t *atras = cabecera(p, ICO_MAPA, TXT(GPS_Y_LUGARES), C_VERDE);
    lv_obj_t *c = cuerpo(p, false);
    s_gps_estado = parrafo(c, T_PEQ, C_AMBAR, "");
    s_gps_coord = grande(c, &font_es_22, C_TEXTO, "—");
    s_gps_datos = parrafo(c, T_NORMAL, C_TEXTO2, "");
    lv_obj_t *f = fila_botones(c);
    s_gps_aqui = boton(f, p.grp, TXT(GUARDAR_AQUI), gps_aqui_cb, nullptr);
    boton(f, p.grp, TXT(LUGAR_NUEVO), gps_nuevo_cb, nullptr);
    seccion(c, TXT(LUGARES_GUARDADOS_CIFRADOS));
    s_gps_lista = contenedor(c);
    lv_group_add_obj(p.grp, atras);
    p.al_mostrar = al_mostrar_gps;
}

// --- Editor de lugar -----------------------------------------------------------------------------------------
static void texto_coord_campo(double v, char *out, size_t n)
{
    con_coma(v, 6, out, n);
}

static void abrir_lugar(uint32_t id, bool aqui)
{
    BaseDatos *bd = ui_bd_datos();
    if (!bd || s_guardando) return;
    int i = id ? bd->indice_lugar(id) : -1;
    if (id && i < 0) return;
    s_eu = EU_LUGAR;
    s_eu_id = id;
    s_eu_descartar = s_eu_autoguardado = false;
    char la[24] = "", lo[24] = "";
    if (i >= 0) {
        texto_coord_campo(bd->lugares[i].lat_e7 / 1e7, la, sizeof(la));
        texto_coord_campo(bd->lugares[i].lon_e7 / 1e7, lo, sizeof(lo));
    }
    poner_en_campo(s_lu_nombre, i >= 0 ? bd->lugares[i].nombre.c() : "");
    poner_en_campo(s_lu_lat, la);
    poner_en_campo(s_lu_lon, lo);
    s_orig[0].poner(txt(s_lu_nombre), BD_MAX_NOMBRE_UT);
    s_orig[1].poner(la, 24);
    s_orig[2].poner(lo, 24);
    lv_label_set_text(s_lu_cab, i >= 0 ? TXT(LUGAR) : TXT(LUGAR_NUEVO_2));
    mensaje(s_lu_info, C_TEXTO2, TXT(COORDENADAS_EN_GRADOS_40_4168_Y));
    if (i >= 0) lv_obj_clear_state(s_lu_borrar, LV_STATE_DISABLED);
    else lv_obj_add_state(s_lu_borrar, LV_STATE_DISABLED);
    if (aqui) {   // con la posición del GPS (lo «original» sigue vacío: hay cambios que guardar)
        PosicionGps p;
        gps_posicion(&p);
        if (p.valida) {
            texto_coord_campo(p.lat, la, sizeof(la));
            texto_coord_campo(p.lon, lo, sizeof(lo));
            poner_en_campo(s_lu_lat, la);
            poner_en_campo(s_lu_lon, lo);
            mensaje(s_lu_info, C_TEXTO2, TXT(CON_TU_POSICION_DEL_GPS_PONLE_UN));
        }
    }
    ir(P_UT_LUGAR);
}

static void lugar_mi_posicion_cb(lv_event_t *e)
{
    (void)e;
    PosicionGps p;
    gps_posicion(&p);
    if (!p.valida) {
        mensaje(s_lu_info, C_AMBAR, TXT(EL_GPS_AUN_NO_TIENE_POSICION));
        return;
    }
    char la[24], lo[24];
    texto_coord_campo(p.lat, la, sizeof(la));
    texto_coord_campo(p.lon, lo, sizeof(lo));
    poner_en_campo(s_lu_lat, la);
    poner_en_campo(s_lu_lon, lo);
    mensaje(s_lu_info, C_TEXTO2, TXT(PUESTA_TU_POSICION_DEL_GPS));
}

static bool guardar_lugar(PantallaId despues)
{
    double la, lo;
    if (en_blanco(txt(s_lu_nombre))) {
        mensaje(s_lu_info, C_AMBAR, TXT(FALTA_EL_NOMBRE_DEL_LUGAR));
        return false;
    }
    if (!geo_leer(txt(s_lu_lat), true, &la) || !geo_leer(txt(s_lu_lon), false, &lo)) {
        mensaje(s_lu_info, C_AMBAR, TXT(LAS_COORDENADAS_NO_VALEN_LATITUD));
        return false;
    }
    if (!preparar_cambio(s_lu_info)) return false;
    BaseDatos *bd = ui_bd_datos();
    int i = s_eu_id ? bd->indice_lugar(s_eu_id) : -1;
    if (i < 0 && bd->lugares.size() >= BD_MAX_LUGARES) {
        mensaje(s_lu_info, C_ROJO, TXT(YA_HAY_300_LUGARES_BORRA_ALGUNO));
        return false;
    }
    Lugar x;
    x.id = i >= 0 ? bd->lugares[i].id : bd->nuevo_id();
    x.mod = ui_bd_ahora();
    x.lat_e7 = (int32_t)lround(la * 1e7);
    x.lon_e7 = (int32_t)lround(lo * 1e7);
    if (!x.nombre.poner(txt(s_lu_nombre), BD_MAX_NOMBRE_UT)) {
        bd->siguiente = s_ou_sig;
        mensaje(s_lu_info, C_ROJO, TXT(NO_HAY_MEMORIA_NO_HA_CAMBIADO));
        return false;
    }
    if (i < 0) s_eu_id = x.id;
    aplicar_en(bd->lugares, i, std::move(x), false, EU_LUGAR, s_ou_lugar);
    return lanzar_guardado(despues);
}

static void lugar_guardar_cb(lv_event_t *e)
{
    (void)e;
    guardar_lugar(P_N);
}

static void lugar_borrar_si()
{
    if (!preparar_cambio(s_lu_info)) return;
    BaseDatos *bd = ui_bd_datos();
    int i = bd->indice_lugar(s_eu_id);
    if (i < 0) return;
    aplicar_en(bd->lugares, i, Lugar(), true, EU_LUGAR, s_ou_lugar);
    lanzar_guardado(P_UT_GPS);
}

static void lugar_borrar_cb(lv_event_t *e)
{
    (void)e;
    dlg_abrir(D_LUGAR, TXT(BORRAR_ESTE_LUGAR), TXT(BORRAR_4), lugar_borrar_si, TXT(CANCELAR_2), nullptr, nullptr,
              nullptr);
}

static void crear_lugar()
{
    Pantalla &p = nueva_pantalla(P_UT_LUGAR, P_UT_GPS);
    lv_obj_t *atras = cabecera(p, ICO_MAPA, TXT(LUGAR), C_VERDE, &s_lu_cab);
    lv_obj_t *c = cuerpo(p, true);
    s_lu_nombre = crear_campo(c, p.grp, false, TXT(NOMBRE_P_EJ_CASA), BD_MAX_NOMBRE_UT);
    s_lu_lat = crear_campo(c, p.grp, false, TXT(LATITUD_40_4168), 20);
    s_lu_lon = crear_campo(c, p.grp, false, TXT(LONGITUD_3_7038), 20);
    lv_obj_t *f = fila_botones(c);
    boton(f, p.grp, TXT(USAR_MI_POSICION), lugar_mi_posicion_cb, nullptr);
    lv_obj_t *f2 = fila_botones(c);
    s_lu_guardar = boton(f2, p.grp, TXT(GUARDAR), lugar_guardar_cb, nullptr);
    s_lu_borrar = boton(f2, p.grp, TXT(BORRAR_4), lugar_borrar_cb, nullptr);
    s_lu_info = parrafo(c, T_PEQ, C_TEXTO2, "");
    lv_group_add_obj(p.grp, atras);
    p.puede_salir = puede_salir_editor;
    p.al_ocultar = al_ocultar_editor;
    dlg_crear(D_LUGAR, p, P_UT_LUGAR);
}

// Marca o desmarca un botón ya «marcable» (sin volver a añadirle el estilo).
static void marcar(lv_obj_t *b, bool m)
{
    if (m) lv_obj_add_state(b, LV_STATE_CHECKED);
    else lv_obj_clear_state(b, LV_STATE_CHECKED);
}

// =====================================================================================================
// 4. Generador de contraseñas y frases. El mismo panel sale en Utilidades → Generador y en «Sugerir» del
// editor de contraseñas (ui_bd.cpp). Las opciones son las de la bóveda
// (BaseDatos::gen): las mismas en los dos sitios y en la web de Transferir. Se guardan cifradas con lo
// siguiente que se guarde (al salir del Generador, si cambiaron; en «Sugerir», con la contraseña).
// =====================================================================================================
struct PanelGen {
    // En otra pantalla («Sugerir» del editor o «Otro tipo» de «Cambiar la contraseña», V3): contraseña o fácil de
    // recordar (sin frases); lo generado arriba, con «Otra» y «Usar esta».
    bool sugerir = false;
    lv_obj_t *modo[3] = {};   // GEN_MODO_CLAVE, GEN_MODO_FRASE (solo en Utilidades) y GEN_MODO_FACIL
    lv_obj_t *op_clave = nullptr, *op_frase = nullptr, *op_facil = nullptr, *largo_l = nullptr, *pal_l = nullptr;
    lv_obj_t *sep_b = nullptr, *juego[3] = {}, *sim[4] = {}, *mios = nullptr, *sin_par = nullptr, *mayus = nullptr;
    lv_obj_t *num = nullptr, *campo = nullptr, *info = nullptr, *usar = nullptr;
    void (*usar_cb)(const char *clave) = nullptr;   // «Usar esta»
};
static PanelGen s_pg[3];               // 0 = Utilidades → Generador; SUG_EDITOR y SUG_CAMBIO (ui_interno.h)
static OpcionesGen s_gen_suelta;       // (si la bóveda no está lista; tras el login siempre lo está)
static OpcionesGen s_gen_al_entrar;    // las de al entrar al Generador: si cambian, se guardan al salir
static bool s_gen_al_gestor = false;   // «Guardar como contraseña nueva»: las opciones se guardan con la contraseña
static const char *gen_info() { return TXT(DEL_GENERADOR_ALEATORIO_DE); }

static OpcionesGen &opg()
{
    BaseDatos *b = ui_bd_datos();
    return b ? b->gen : s_gen_suelta;
}

static PanelGen &panel_de(lv_event_t *e)
{
    lv_obj_t *scr = lv_obj_get_screen(lv_event_get_target(e));
    for (uint8_t k = SUG_EDITOR; k <= SUG_CAMBIO; k++)
        if (s_pg[k].campo && lv_obj_get_screen(s_pg[k].campo) == scr) return s_pg[k];
    return s_pg[0];
}

static PanelGen *panel_sug(uint8_t cual) { return (cual == SUG_EDITOR || cual == SUG_CAMBIO) ? &s_pg[cual] : nullptr; }

// El modo de un panel: en los de otra pantalla no hay frases (con «Frase» elegida en Utilidades, sale una contraseña).
static uint8_t modo_de(const PanelGen &g, const OpcionesGen &o)
{
    return (g.sugerir && o.frase == GEN_MODO_FRASE) ? (uint8_t)GEN_MODO_CLAVE : o.frase;
}

static void ver(lv_obj_t *o, bool si)
{
    if (!o) return;
    if (si) lv_obj_clear_flag(o, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
}

// Pone «Los míos» en su campo, desde una copia. El campo tiene límite de largo, así que LVGL mete
// el texto letra a letra y, tras cada una, gen_mios_cb reescribe opg().mios con lo que lleva el
// campo: si se leyera de opg().mios, se cortaría en el primer signo («-_.!» → «-»).
static void mios_al_campo(lv_obj_t *ta)
{
    char copia[sizeof(OpcionesGen::mios)];
    strlcpy(copia, opg().mios, sizeof(copia));
    poner_en_campo(ta, copia);
}

static void gen_pintar_opciones(PanelGen &g)
{
    if (!g.campo) return;
    const OpcionesGen &o = opg();
    uint8_t modo = modo_de(g, o);
    char t[48];
    snprintf(t, sizeof(t), TXT(LARGO_CARACTERES), o.largo);
    lv_label_set_text(g.largo_l, t);
    for (int i = 0; i < 3; i++) marcar(g.juego[i], (o.juegos >> i) & 1);
    for (int i = 0; i < 4; i++) marcar(g.sim[i], o.simbolos == i);
    ver(lv_obj_get_parent(g.mios), o.simbolos == GEN_SIM_MIOS);
    marcar(g.sin_par, o.sin_parecidos);
    for (int i = 0; i < 3; i++)
        if (g.modo[i]) marcar(g.modo[i], modo == i);
    ver(g.op_clave, modo == GEN_MODO_CLAVE);
    ver(g.op_facil, modo == GEN_MODO_FACIL);
    if (g.sugerir) return;
    snprintf(t, sizeof(t), TXT(PALABRAS), o.palabras);
    lv_label_set_text(g.pal_l, t);
    snprintf(t, sizeof(t), TXT(SEPARADOR), o.sep == ' ' ? TXT(ESPACIO_2) : o.sep == '-' ? "-" : o.sep == '.' ? "." : "_");
    texto_boton(g.sep_b, t);
    marcar(g.mayus, o.mayus);
    marcar(g.num, o.numero);
    ver(g.op_frase, modo == GEN_MODO_FRASE);
}

// Por qué no hay números al azar: con el Wi-Fi encendido (unos segundos, para el tiempo o la hora) el
// TRNG no se usa; si no, es que no responde. (Con Transferir encendido sí hay: el generador
// sembrado antes de encender la radio, 7.6.)
static const char *sin_azar(const char *si_no)
{
    return cripto_wifi_encendido() ? TXT(EL_WI_FI_ESTA_ENCENDIDO_UNOS_2)
                                   : si_no;
}

static bool gen_generar(PanelGen &g)
{
    OpcionesGen o = opg();
    o.frase = modo_de(g, o);
    const char *problema = gen_opciones_problema(o);
    if (problema) {
        borrar_campo(g.campo);
        pintar(g.info, C_AMBAR, problema);
        return false;
    }
    char c[GEN_SALIDA_MAX];
    bool ok = gen_con_opciones(c, sizeof(c), o);
    azar_borrar();
    if (!ok) {
        cripto_borrar(c, sizeof(c));
        borrar_campo(g.campo);
        pintar(g.info, C_ROJO, sin_azar(TXT(NO_SE_PUDO_GENERAR_EL_GENERADOR_2)));
        return false;
    }
    poner_en_campo(g.campo, c);   // campo de contraseña: oculta; el ojo la enseña
    cripto_borrar(c, sizeof(c));
    double bits = gen_bits_opciones(o);
    char t[160];
    snprintf(t, sizeof(t), TXT(UNOS_BITS_DE_AZAR_TOCA_EL_OJO), (int)bits, gen_fuerza(bits));
    pintar(g.info, bits >= 60 ? C_VERDE : bits >= 45 ? C_AMBAR : C_ROJO, t);
    return true;
}

// Tras cambiar una opción: en «Sugerir» sale otra al momento (lo generado se ve arriba).
static void gen_cambio(PanelGen &g)
{
    gen_pintar_opciones(g);
    if (g.sugerir) gen_generar(g);
}

static void gen_modo_cb(lv_event_t *e)
{
    opg().frase = (uint8_t)(uintptr_t)lv_event_get_user_data(e);   // GEN_MODO_CLAVE, _FRASE o _FACIL
    gen_cambio(panel_de(e));
}

static void gen_mas_cb(lv_event_t *e)
{
    OpcionesGen &o = opg();
    int k = (int)(intptr_t)lv_event_get_user_data(e);   // ±1 o ±4 caracteres; ±100 = ±1 palabra
    if (k == 100 || k == -100) o.palabras = (uint8_t)std::min(GEN_PALABRAS_MAX, std::max(GEN_PALABRAS_MIN, o.palabras + k / 100));
    else o.largo = (uint8_t)std::min(GEN_LARGO_MAX, std::max(GEN_LARGO_MIN, o.largo + k));
    gen_cambio(panel_de(e));
}

static void gen_juego_cb(lv_event_t *e)
{
    OpcionesGen &o = opg();
    uint8_t j = (uint8_t)(uintptr_t)lv_event_get_user_data(e);
    if (lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED)) o.juegos |= j;
    else if (o.juegos & ~j & 7) o.juegos &= (uint8_t)~j;   // (al menos letras o números: si no, se queda)
    gen_cambio(panel_de(e));
}

static void gen_sim_cb(lv_event_t *e)
{
    PanelGen &g = panel_de(e);
    OpcionesGen &o = opg();
    o.simbolos = (uint8_t)(uintptr_t)lv_event_get_user_data(e);
    if (o.simbolos == GEN_SIM_MIOS) mios_al_campo(g.mios);
    gen_pintar_opciones(g);
    if (o.simbolos == GEN_SIM_MIOS && !o.mios[0]) {
        lv_group_focus_obj(g.mios);   // a escribirlos
        pintar(g.info, C_AMBAR, gen_opciones_problema(o));
        return;
    }
    if (g.sugerir) gen_generar(g);
}

// «Los míos»: lo escrito vale al momento (solo los signos; letras, cifras y espacios no cuentan).
static void gen_mios_cb(lv_event_t *e)
{
    gen_simbolos_limpiar(lv_textarea_get_text(lv_event_get_target(e)), opg().mios, sizeof(opg().mios));
}

static void gen_mios_listo_cb(lv_event_t *e)   // Intro: se ve lo que vale y sale otra
{
    PanelGen &g = panel_de(e);
    mios_al_campo(g.mios);
    gen_generar(g);
}

static void gen_conmutar_cb(lv_event_t *e)
{
    PanelGen &g = panel_de(e);
    OpcionesGen &o = opg();
    lv_obj_t *b = lv_event_get_target(e);
    uint8_t v = lv_obj_has_state(b, LV_STATE_CHECKED) ? 1 : 0;
    if (b == g.sin_par) o.sin_parecidos = v;
    else if (b == g.mayus) o.mayus = v;
    else if (b == g.num) o.numero = v;
    gen_cambio(g);
}

static void gen_sep_cb(lv_event_t *e)
{
    OpcionesGen &o = opg();
    o.sep = o.sep == '-' ? ' ' : o.sep == ' ' ? '.' : o.sep == '.' ? '_' : '-';
    gen_cambio(panel_de(e));
}

// --- Escribir por USB lo generado (V4) ----------------------------------------------------------------------
// Como en las contraseñas guardadas (ui_usb.cpp: cuenta atrás, sin Intro, cualquier tecla cancela). Se puede
// repetir (p. ej. para el campo de repetir la contraseña): siempre lo que hay en el campo. Si se escribió y no se
// ha guardado, al salir del Generador (o al generar otra) se pregunta si guardarla, para no perderla.
// Todo en la PSRAM (se reserva al crear la pantalla): aquí solo queda el puntero (sin RAM interna nueva).
struct GenUsb {
    DialogoUt dlg;            // «Guardar / Descartar / Seguir aquí»
    lv_obj_t *btn;            // «Escribir por USB»
    PantallaId destino;       // a dónde se iba al salir
    bool escrita;             // se escribió por USB lo que hay en el campo y aún no se ha guardado
    bool generar;             // la pregunta salió al pulsar «Generar» (no al salir)
    lv_obj_t *ver_oculta;     // (V7) «Ver la de antes»: con la bóveda cerrada por detrás y una contraseña oculta
};
static GenUsb *s_gu = nullptr;
#define D_GEN (s_gu->dlg)
#define s_gen_usb (s_gu->btn)
#define s_gen_escrita (s_gu->escrita)
#define s_gen_destino (s_gu->destino)
#define s_gen_generar (s_gu->generar)

// --- La contraseña oculta (V7) --------------------------------------------------------------------------------
static bool gen_hay_oculta() { return s_uc && s_uc->gen_estado != GO_NADA; }

static void gen_olvidar_oculta()
{
    if (!s_uc) return;
    cripto_borrar(s_uc->gen, sizeof(s_uc->gen));
    s_uc->gen_estado = GO_NADA;
    s_uc->gen_escrita = false;
}

// «Ver la de antes» y su aviso: solo con la bóveda cerrada y una contraseña oculta.
static void gen_pintar_oculta()
{
    bool hay = gen_hay_oculta() && cerrada();
    if (s_gu && s_gu->ver_oculta) {
        if (hay) lv_obj_clear_flag(s_gu->ver_oculta, LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(s_gu->ver_oculta, LV_OBJ_FLAG_HIDDEN);
    }
    if (hay && s_pg[0].info) pintar(s_pg[0].info, C_AMBAR, TXT(SB_GEN_OCULTA));
}

static void gen_ver_oculta_cb(lv_event_t *e)
{
    (void)e;
    if (!pide_clave(P_UT_GEN)) gen_pintar_oculta();
}

// Aparta lo que hay en el campo (para guardarlo tras escribir la contraseña) y la pide.
static void gen_apartar_y_pedir(bool escrita)
{
    PanelGen &g = s_pg[0];
    if (!uc()) return;
    if (!gen_hay_oculta()) {
        strlcpy(s_uc->gen, txt(g.campo), sizeof(s_uc->gen));
        s_uc->gen_escrita = escrita;
    }
    s_uc->gen_estado = GO_GUARDAR;
    if (s_gu) s_gen_escrita = false;   // (queda apartada: ya no se pregunta al salir)
    borrar_campo(g.campo);
    if (!pide_clave(P_UT_GEN)) gen_pintar_oculta();
}

static void gen_usb_fin(ResUsb r, const char *t)
{
    if (r == RU_HECHO && s_gu) s_gen_escrita = true;
    pintar(s_pg[0].info, r == RU_HECHO ? C_VERDE : r == RU_CANCELADO ? C_AMBAR : C_ROJO, t);
}

static void gen_usb_cb(lv_event_t *e)
{
    (void)e;
    PanelGen &g = s_pg[0];
    if (!s_gu || ui_usb_activo()) return;
    if (en_blanco(txt(g.campo)) && gen_hay_oculta()) {   // (V7) escribir la de antes pide la contraseña
        if (!pide_clave(P_UT_GEN)) gen_pintar_oculta();
        return;
    }
    if (en_blanco(txt(g.campo))) {
        pintar(g.info, C_AMBAR, TXT(PRIMERO_PULSA_GENERAR));
        return;
    }
    ui_usb_escribir(txt(g.campo), nullptr, TXT(ESCRIBIR_POR_USB), gen_usb_fin);   // (se copia al empezar)
}

static void gen_guardar_cb(lv_event_t *e);
static void gen_dlg_guardar() { gen_guardar_cb(nullptr); }
static void gen_dlg_descartar()
{
    s_gen_escrita = false;
    if (s_gen_generar) gen_generar(s_pg[0]);
    else ir(s_gen_destino);
}

static void gen_preguntar(bool generar, PantallaId destino)
{
    s_gen_generar = generar;
    s_gen_destino = destino;
    dlg_abrir(D_GEN, TXT(LA_ESCRIBISTE_POR_USB_Y_NO_ESTA), TXT(GUARDAR), gen_dlg_guardar, TXT(DESCARTAR_2),
              gen_dlg_descartar, TXT(SEGUIR_EN_EL_GENERADOR), nullptr);
}

static bool gen_puede_salir(PantallaId destino)
{
    if (!s_gu) return true;
    if (D_GEN.abierto) {   // Atrás con la pregunta abierta = seguir en el Generador
        dlg_cerrar(D_GEN);
        return false;
    }
    if (!s_gen_escrita || (!auth_sesion_abierta() && !cerrada()) || en_blanco(txt(s_pg[0].campo))) return true;
    gen_preguntar(false, destino);
    return false;
}

static void gen_oculta_guardar() { gen_apartar_y_pedir(false); }
static void gen_oculta_descartar()
{
    gen_olvidar_oculta();
    gen_pintar_oculta();
    gen_generar(s_pg[0]);
}

static void gen_cb(lv_event_t *e)
{
    PanelGen &g = panel_de(e);
    if (&g == &s_pg[0] && s_gu && s_gen_escrita && !en_blanco(txt(g.campo))) return gen_preguntar(true, P_UT_GEN);
    if (&g == &s_pg[0] && gen_hay_oculta()) {
        // (V7) Generar otra deja atrás la oculta. Si se escribió por USB y no se guardó, antes se pregunta.
        if (s_gu && s_uc->gen_escrita) {
            dlg_abrir(D_GEN, TXT(SB_GEN_OCULTA_ESCRITA), TXT(GUARDAR), gen_oculta_guardar, TXT(DESCARTAR_2),
                      gen_oculta_descartar, TXT(SEGUIR_EN_EL_GENERADOR), nullptr);
            return;
        }
        gen_olvidar_oculta();
        gen_pintar_oculta();
    }
    gen_generar(g);
}

static void gen_guardar_cb(lv_event_t *e)
{
    (void)e;
    PanelGen &g = s_pg[0];
    if (cerrada() && !auth_sesion_abierta()) {
        // (V7) Con la bóveda cerrada por detrás, guardar pide la contraseña; al entrar, se abre el editor con ella.
        if (en_blanco(txt(g.campo)) && !gen_hay_oculta()) {
            pintar(g.info, C_AMBAR, TXT(PRIMERO_PULSA_GENERAR));
            return;
        }
        gen_apartar_y_pedir(s_gu && s_gen_escrita);
        return;
    }
    if (en_blanco(txt(g.campo))) {
        pintar(g.info, C_AMBAR, TXT(PRIMERO_PULSA_GENERAR));
        return;
    }
    s_gen_al_gestor = true;   // (las opciones se guardan con la contraseña)
    bool escrita = s_gu && s_gen_escrita;
    if (s_gu) s_gen_escrita = false;   // (va al editor de la contraseña nueva: ya no se pregunta al salir)
    if (!ui_bd_nueva_cuenta_con_clave(txt(g.campo), P_UT_GEN)) {
        if (s_gu) s_gen_escrita = escrita;
        s_gen_al_gestor = false;
        pintar(g.info, C_ROJO, ui_bd_por_que_no());
    }
}

// (V7) Con la bóveda abierta otra vez: la oculta vuelve al campo (oculta, con el ojo) o, si se iba a guardar, al
// editor de una contraseña nueva. Hace falta lo guardado (las opciones y el editor): si aún se está abriendo, se
// vuelve a intentar al terminar (ui_bd la repinta). true = hecho.
static bool gen_recuperar_oculta()
{
    if (!gen_hay_oculta() || cerrada() || !ui_bd_datos() || !s_pg[0].campo) return false;
    PanelGen &g = s_pg[0];
    uint8_t estado = s_uc->gen_estado;
    poner_en_campo(g.campo, s_uc->gen);
    if (s_gu) s_gen_escrita = s_uc->gen_escrita;
    gen_olvidar_oculta();
    gen_pintar_oculta();
    if (estado == GO_GUARDAR) gen_guardar_cb(nullptr);
    else pintar(g.info, C_TEXTO2, TXT(SB_GEN_RECUPERADA));
    return true;
}

static void gen_usar_cb(lv_event_t *e)
{
    PanelGen &g = panel_de(e);
    if (!g.sugerir) return;
    if (en_blanco(txt(g.campo)) && !gen_generar(g)) return;
    if (g.usar_cb) g.usar_cb(txt(g.campo));
}

// Las opciones de la contraseña (las mismas en los dos paneles) y, en Utilidades, las de la frase.
static void gen_opciones_crear(PanelGen &g, lv_obj_t *c, lv_group_t *grp)
{
    g.op_clave = contenedor(c);
    g.largo_l = parrafo(g.op_clave, T_NORMAL, C_TEXTO, "");
    lv_obj_t *fl = fila_botones(g.op_clave);
    boton(fl, grp, "-4", gen_mas_cb, (void *)(intptr_t)-4);
    boton(fl, grp, "-1", gen_mas_cb, (void *)(intptr_t)-1);
    boton(fl, grp, "+1", gen_mas_cb, (void *)(intptr_t)1);
    boton(fl, grp, "+4", gen_mas_cb, (void *)(intptr_t)4);
    lv_obj_t *fj = fila_botones(g.op_clave);
    static const char *const JUEGO[3] = {NO_T("ABC"), "abc", "123"};
    for (int i = 0; i < 3; i++) {
        g.juego[i] = boton(fj, grp, JUEGO[i], gen_juego_cb, (void *)(uintptr_t)(1u << i));
        marcable(g.juego[i], false);
    }
    parrafo(g.op_clave, T_NORMAL, C_TEXTO, TXT(SIMBOLOS));
    lv_obj_t *fs = fila_botones(g.op_clave);
    const char *const SIM[4] = {TXT(NINGUNO), "- _", TXT(TODOS), TXT(LOS_MIOS)};
    for (int i = 0; i < 4; i++) {
        g.sim[i] = boton(fs, grp, SIM[i], gen_sim_cb, (void *)(uintptr_t)i);
        marcable(g.sim[i], false);
    }
    g.mios = crear_campo(g.op_clave, grp, false, TXT(TUS_SIMBOLOS_P_EJ), GEN_MIOS_MAX);
    lv_obj_add_event_cb(g.mios, gen_mios_cb, LV_EVENT_VALUE_CHANGED, nullptr);
    lv_obj_add_event_cb(g.mios, gen_mios_listo_cb, LV_EVENT_READY, nullptr);
    parrafo(g.op_clave, T_PEQ, C_TEXTO2, TXT(TODOS_2));
    lv_obj_t *fp = fila_botones(g.op_clave);
    g.sin_par = boton(fp, grp, TXT(SIN_PARECIDOS_0_O_1_L_I), gen_conmutar_cb, nullptr);
    marcable(g.sin_par, false);
    // «Fácil de recordar» (V3): sin opciones; siempre igual.
    g.op_facil = contenedor(c);
    parrafo(g.op_facil, T_PEQ, C_TEXTO2,
            TXT(N_5_PALABRAS_EN_ESPANOL_SIN_TILDES));
    if (g.sugerir) return;
    g.op_frase = contenedor(c);
    g.pal_l = parrafo(g.op_frase, T_NORMAL, C_TEXTO, "");
    lv_obj_t *fw = fila_botones(g.op_frase);
    boton(fw, grp, TXT(N_1_PALABRA), gen_mas_cb, (void *)(intptr_t)-100);
    boton(fw, grp, TXT(N_1_PALABRA_2), gen_mas_cb, (void *)(intptr_t)100);
    lv_obj_t *fsep = fila_botones(g.op_frase);
    g.sep_b = boton(fsep, grp, "", gen_sep_cb, nullptr);
    lv_obj_t *fm = fila_botones(g.op_frase);
    g.mayus = boton(fm, grp, TXT(MAYUSCULAS_2), gen_conmutar_cb, nullptr);
    marcable(g.mayus, false);
    g.num = boton(fm, grp, TXT(CON_NUMERO), gen_conmutar_cb, nullptr);
    marcable(g.num, false);
    parrafo(g.op_frase, T_PEQ, C_TEXTO2, TXT(PALABRAS_SIN_TILDES_NI_N_SE));
}

static void al_mostrar_gen()
{
    s_gen_al_entrar = opg();
    mios_al_campo(s_pg[0].mios);
    gen_pintar_opciones(s_pg[0]);
    if (!gen_recuperar_oculta()) gen_pintar_oculta();   // (V7)
}

static void al_ocultar_gen()
{
    if (s_gu) {
        s_gen_escrita = false;
        if (D_GEN.abierto) dlg_cerrar(D_GEN);
    }
    borrar_campo(s_pg[0].campo);   // lo generado, fuera de la pantalla y de la RAM
    pintar(s_pg[0].info, C_TEXTO2, gen_info());
    bool al_gestor = s_gen_al_gestor;
    s_gen_al_gestor = false;
    // Si cambiaron las opciones, se guardan (cifradas, en la bóveda). Con «Guardar como contraseña nueva» se guardan
    // con la contraseña; si ahora no se puede (está guardando otra cosa), con lo siguiente que se guarde.
    if (!al_gestor && !ui_bd_en_prueba() && !gen_opciones_iguales(opg(), s_gen_al_entrar)) ui_bd_guardar_util(nullptr, nullptr);
}

static void crear_gen()
{
    Pantalla &p = nueva_pantalla(P_UT_GEN, P_UTILIDADES);
    lv_obj_t *atras = cabecera(p, ICO_VARITA, TXT(GENERADOR), C_VIOLETA);
    lv_obj_t *c = cuerpo(p, true);
    PanelGen &g = s_pg[0];
    g = PanelGen();
    lv_obj_t *f = fila_botones(c);
    g.modo[GEN_MODO_CLAVE] = boton(f, p.grp, TXT(CONTRASENA), gen_modo_cb, (void *)(uintptr_t)GEN_MODO_CLAVE);
    g.modo[GEN_MODO_FRASE] = boton(f, p.grp, TXT(FRASE), gen_modo_cb, (void *)(uintptr_t)GEN_MODO_FRASE);
    g.modo[GEN_MODO_FACIL] = boton(f, p.grp, TXT(FACIL_DE_RECORDAR), gen_modo_cb, (void *)(uintptr_t)GEN_MODO_FACIL);
    for (lv_obj_t *b : g.modo) marcable(b, false);
    gen_opciones_crear(g, c, p.grp);
    // Generar y el resultado
    lv_obj_t *fg = fila_botones(c);
    lv_obj_t *bg = boton(fg, p.grp, TXT(GENERAR), gen_cb, nullptr);
    lv_obj_set_style_bg_color(bg, lv_color_hex(0x00838F), 0);
    g.campo = crear_campo(c, p.grp, true, TXT(PULSA_GENERAR), GEN_SALIDA_MAX - 1);
    g.info = parrafo(c, T_PEQ, C_TEXTO2, gen_info());
    lv_obj_t *fb = fila_botones(c);
    boton(fb, p.grp, TXT(GUARDAR_COMO_CONTRASENA_NUEVA), gen_guardar_cb, nullptr);
    if (!s_gu) s_gu = (GenUsb *)heap_caps_calloc(1, sizeof(GenUsb), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (s_gu) {   // (sin PSRAM, el Generador sigue, sin este botón)
        *s_gu = GenUsb();
        s_gen_destino = P_UTILIDADES;
        lv_obj_t *fu = fila_botones(c);
        s_gen_usb = boton(fu, p.grp, TXT(ESCRIBIR_POR_USB), gen_usb_cb, nullptr);
        ui_usb_boton(s_gen_usb);   // en gris sin ordenador, en color con él
        lv_obj_t *fo = fila_botones(c);   // (V7) solo con la bóveda cerrada por detrás y una contraseña oculta
        s_gu->ver_oculta = boton(fo, p.grp, TXT(SB_GEN_VER_LA_DE_ANTES), gen_ver_oculta_cb, nullptr);
        lv_obj_add_flag(s_gu->ver_oculta, LV_OBJ_FLAG_HIDDEN);
    }
    gen_pintar_opciones(g);
    lv_group_add_obj(p.grp, atras);
    p.al_mostrar = al_mostrar_gen;
    p.al_ocultar = al_ocultar_gen;
    p.puede_salir = gen_puede_salir;
    if (s_gu) dlg_crear(D_GEN, p, P_UT_GEN);
}

// --- «Sugerir» en el editor de contraseñas y «Otro tipo» en «Cambiar la contraseña» (ui_bd.cpp) ----------------
// Lo generado va arriba (se ve al abrir, con «Usar esta» enfocado) y las opciones debajo; cada cambio saca otra.
void ui_util_sugerir_crear(uint8_t cual, Pantalla &p, lv_obj_t *c, void (*usar)(const char *clave))
{
    PanelGen *pg = panel_sug(cual);
    if (!pg) return;
    PanelGen &g = *pg;
    g = PanelGen();
    g.sugerir = true;
    g.usar_cb = usar;
    g.campo = crear_campo(c, p.grp, true, "", GEN_SALIDA_MAX - 1);
    g.info = parrafo(c, T_PEQ, C_TEXTO2, gen_info());
    lv_obj_t *fb = fila_botones(c);
    lv_obj_t *otra = boton(fb, p.grp, TXT(OTRA_2), gen_cb, nullptr);
    lv_obj_set_style_bg_color(otra, lv_color_hex(0x00838F), 0);
    g.usar = boton(fb, p.grp, TXT(USAR_ESTA), gen_usar_cb, nullptr);
    lv_obj_t *fm = fila_botones(c);   // contraseña o fácil de recordar (V3)
    g.modo[GEN_MODO_CLAVE] = boton(fm, p.grp, TXT(CONTRASENA), gen_modo_cb, (void *)(uintptr_t)GEN_MODO_CLAVE);
    g.modo[GEN_MODO_FACIL] = boton(fm, p.grp, TXT(FACIL_DE_RECORDAR), gen_modo_cb, (void *)(uintptr_t)GEN_MODO_FACIL);
    marcable(g.modo[GEN_MODO_CLAVE], false);
    marcable(g.modo[GEN_MODO_FACIL], false);
    gen_opciones_crear(g, c, p.grp);
    gen_pintar_opciones(g);
}

bool ui_util_sugerir_abrir(uint8_t cual)
{
    PanelGen *g = panel_sug(cual);
    if (!g || !g->campo) return false;
    mios_al_campo(g->mios);
    gen_pintar_opciones(*g);
    bool ok = gen_generar(*g);
    lv_group_focus_obj(ok ? g->usar : g->campo);
    return ok;
}

void ui_util_sugerir_cerrar(uint8_t cual)
{
    PanelGen *g = panel_sug(cual);
    if (!g || !g->campo) return;
    borrar_campo(g->campo);   // lo generado (si no se usó), fuera de la RAM
    pintar(g->info, C_TEXTO2, gen_info());
}

// Para las pruebas de ui_bd (el editor y «Cambiar la contraseña»): lo que hay en el campo, «Usar esta» y los modos.
const char *ui_util_sugerir_clave(uint8_t cual)
{
    PanelGen *g = panel_sug(cual);
    return g && g->campo ? txt(g->campo) : "";
}
lv_obj_t *ui_util_sugerir_boton_usar(uint8_t cual)
{
    PanelGen *g = panel_sug(cual);
    return g ? g->usar : nullptr;
}
lv_obj_t *ui_util_sugerir_boton_modo(uint8_t cual, uint8_t modo)
{
    PanelGen *g = panel_sug(cual);
    return g && modo < 3 ? g->modo[modo] : nullptr;
}

// =====================================================================================================
// 5. Códigos de verificación (TOTP)
// =====================================================================================================
static bool s_sin_hora_prueba = false;   // las pruebas fuerzan «sin hora fiable»
static lv_obj_t *s_to_aviso, *s_to_lista;
struct FilaOtp {
    lv_obj_t *codigo;
    uint32_t id;
};
static VectorSeguro<FilaOtp> s_filas_otp;

static bool hora_ok_totp() { return hora_fiable() && !s_sin_hora_prueba; }

// Código de una cuenta en el instante t, con un espacio en medio ("123 456").
static bool codigo_cuenta(const CuentaOtp &c, uint64_t t, char *out, size_t n)
{
    uint8_t k[96];
    size_t nk = 0;
    uint32_t v = 0;
    bool ok = otp_base32(c.secreto.c(), k, sizeof(k), &nk) && nk >= 10 &&
              otp_totp(k, nk, t, c.periodo, c.digitos, (AlgOtp)c.alg, &v);
    cripto_borrar(k, sizeof(k));
    if (!ok) {
        snprintf(out, n, TXT(CLAVE_NO_VALIDA));
        return false;
    }
    char d[12];
    snprintf(d, sizeof(d), "%0*lu", (int)c.digitos, (unsigned long)v);
    int mitad = c.digitos / 2;
    snprintf(out, n, "%.*s %s", mitad, d, d + mitad);
    cripto_borrar(d, sizeof(d));
    return true;
}

static void totp_refrescar()
{
    BaseDatos *bd = ui_bd_datos();
    uint64_t t = (uint64_t)time(nullptr);
    for (const FilaOtp &f : s_filas_otp) {
        int i = bd ? bd->indice_totp(f.id) : -1;
        if (i < 0) continue;
        if (!hora_ok_totp()) {
            lv_label_set_text(f.codigo, "--- ---");
            continue;
        }
        const CuentaOtp &c = bd->totp[i];
        char cod[24], linea[48];
        codigo_cuenta(c, t, cod, sizeof(cod));
        unsigned quedan = (unsigned)(c.periodo - t % c.periodo);
        snprintf(linea, sizeof(linea), "%s   (%u s)", cod, quedan);
        lv_label_set_text(f.codigo, linea);
        cripto_borrar(cod, sizeof(cod));
        cripto_borrar(linea, sizeof(linea));
    }
}

static void abrir_cuenta_ut(uint32_t id);
static void totp_fila_cb(lv_event_t *e) { abrir_cuenta_ut((uint32_t)(uintptr_t)lv_event_get_user_data(e)); }

static void totp_pintar()
{
    lv_obj_clean(s_to_lista);
    s_filas_otp.clear();
    if (hora_ok_totp()) {
        pintar(s_to_aviso, C_TEXTO2, TXT(CON_LA_HORA_DEL_GPS_CADA_CODIGO));
    } else {
        pintar(s_to_aviso, C_AMBAR,
               TXT(SIN_HORA_FIABLE_NO_HAY_CODIGOS));
    }
    BaseDatos *bd = ui_bd_datos();
    if (!bd) {
        parrafo(s_to_lista, T_PEQ, C_ROJO, ui_bd_por_que_no());
        return;
    }
    if (bd->totp.empty())
        parrafo(s_to_lista, T_PEQ, C_TEXTO2, TXT(AUN_NO_HAY_CUENTAS_PULSA_CUENTA));
    Pantalla &pa = pantalla(P_UT_TOTP);
    for (const CuentaOtp &c : bd->totp) {
        FilaOtp fo;
        fila(s_to_lista, pa.grp, nullptr, C_TURQUESA, c.nombre.c(), "--- ---", totp_fila_cb, (void *)(uintptr_t)c.id,
             &fo.codigo);
        lv_obj_set_style_text_font(fo.codigo, &font_es_22, 0);
        lv_obj_set_style_text_color(fo.codigo, C_TEXTO, 0);
        fo.id = c.id;
        s_filas_otp.push_back(fo);
    }
    lv_obj_t *atras = lv_obj_get_child(lv_obj_get_child(pa.scr, 0), 0);   // el botón Atrás, el último
    if (atras) {
        lv_group_remove_obj(atras);
        lv_group_add_obj(pa.grp, atras);
    }
    totp_refrescar();
}

static void totp_nueva_cb(lv_event_t *e)
{
    (void)e;
    abrir_cuenta_ut(0);
}

static void crear_totp()
{
    Pantalla &p = nueva_pantalla(P_UT_TOTP, P_UTILIDADES);
    lv_obj_t *atras = cabecera(p, ICO_ESCUDO, TXT(CODIGOS_DE_VERIFICACION), C_TURQUESA);
    lv_obj_t *c = cuerpo(p, false);
    s_to_aviso = parrafo(c, T_PEQ, C_TEXTO2, "");
    lv_obj_t *f = fila_botones(c);
    boton(f, p.grp, TXT(CUENTA_NUEVA), totp_nueva_cb, nullptr);
    s_to_lista = contenedor(c);
    lv_group_add_obj(p.grp, atras);
    p.al_mostrar = totp_pintar;
}

// --- Editor de cuenta TOTP -----------------------------------------------------------------------------------
static void cuenta_pintar_opciones()
{
    char t[40];
    snprintf(t, sizeof(t), TXT(CIFRAS), (unsigned)s_cu_d);
    texto_boton(s_cu_dig, t);
    snprintf(t, sizeof(t), TXT(CADA_S), (unsigned)s_cu_p);
    texto_boton(s_cu_per, t);
    texto_boton(s_cu_alg, otp_nombre_alg((AlgOtp)s_cu_a));
}

static void cuenta_opcion_cb(lv_event_t *e)
{
    int k = (int)(intptr_t)lv_event_get_user_data(e);
    if (k == 0) s_cu_d = s_cu_d == 6 ? 8 : 6;
    else if (k == 1) s_cu_p = s_cu_p == 30 ? 60 : 30;
    else s_cu_a = (uint8_t)((s_cu_a + 1) % 3);
    cuenta_pintar_opciones();
}

static void abrir_cuenta_ut(uint32_t id)
{
    BaseDatos *bd = ui_bd_datos();
    if (!bd || s_guardando) return;
    int i = id ? bd->indice_totp(id) : -1;
    if (id && i < 0) return;
    s_eu = EU_CUENTA;
    s_eu_id = id;
    s_eu_descartar = s_eu_autoguardado = false;
    poner_en_campo(s_cu_nombre, i >= 0 ? bd->totp[i].nombre.c() : "");
    poner_en_campo(s_cu_secreto, i >= 0 ? bd->totp[i].secreto.c() : "");
    s_cu_d = i >= 0 ? bd->totp[i].digitos : 6;
    s_cu_p = i >= 0 ? bd->totp[i].periodo : 30;
    s_cu_a = i >= 0 ? bd->totp[i].alg : 0;
    s_orig[0].poner(txt(s_cu_nombre), BD_MAX_NOMBRE_UT);
    s_orig[1].poner(txt(s_cu_secreto), BD_MAX_SECRETO);
    s_orig_op[0] = s_cu_d;
    s_orig_op[1] = s_cu_p;
    s_orig_op[2] = s_cu_a;
    cuenta_pintar_opciones();
    lv_label_set_text(s_cu_cab, i >= 0 ? TXT(CUENTA) : TXT(CUENTA_NUEVA_2));
    mensaje(s_cu_info, C_TEXTO2,
            TXT(LA_CLAVE_LA_DA_LA_WEB_AL_ACTIVAR));
    if (i >= 0) lv_obj_clear_state(s_cu_borrar, LV_STATE_DISABLED);
    else lv_obj_add_state(s_cu_borrar, LV_STATE_DISABLED);
    ir(P_UT_TOTP_ED);
}

static bool guardar_cuenta(PantallaId despues)
{
    if (en_blanco(txt(s_cu_nombre))) {
        mensaje(s_cu_info, C_AMBAR, TXT(FALTA_EL_NOMBRE_DE_LA_CUENTA));
        return false;
    }
    if (!otp_secreto_valido(txt(s_cu_secreto))) {
        mensaje(s_cu_info, C_AMBAR, TXT(LA_CLAVE_NO_VALE_SOLO_LETRAS_A_Z));
        return false;
    }
    if (!preparar_cambio(s_cu_info)) return false;
    BaseDatos *bd = ui_bd_datos();
    int i = s_eu_id ? bd->indice_totp(s_eu_id) : -1;
    if (i < 0 && bd->totp.size() >= BD_MAX_TOTP) {
        mensaje(s_cu_info, C_ROJO, TXT(YA_HAY_100_CUENTAS_BORRA_ALGUNA));
        return false;
    }
    // La clave se guarda en mayúsculas, sin espacios ni guiones.
    char s[BD_MAX_SECRETO + 1];
    size_t u = 0;
    for (const char *q = txt(s_cu_secreto); *q && u < BD_MAX_SECRETO; q++) {
        if (*q == ' ' || *q == '-') continue;
        s[u++] = (*q >= 'a' && *q <= 'z') ? (char)(*q - 'a' + 'A') : *q;
    }
    s[u] = 0;
    CuentaOtp x;
    x.id = i >= 0 ? bd->totp[i].id : bd->nuevo_id();
    x.mod = ui_bd_ahora();
    x.digitos = s_cu_d;
    x.periodo = s_cu_p;
    x.alg = s_cu_a;
    bool ok = x.nombre.poner(txt(s_cu_nombre), BD_MAX_NOMBRE_UT) && x.secreto.poner(s, BD_MAX_SECRETO);
    cripto_borrar(s, sizeof(s));
    if (!ok) {
        bd->siguiente = s_ou_sig;
        mensaje(s_cu_info, C_ROJO, TXT(NO_HAY_MEMORIA_NO_HA_CAMBIADO));
        return false;
    }
    if (i < 0) s_eu_id = x.id;
    aplicar_en(bd->totp, i, std::move(x), false, EU_CUENTA, s_ou_cuenta);
    return lanzar_guardado(despues);
}

static void cuenta_guardar_cb(lv_event_t *e)
{
    (void)e;
    guardar_cuenta(P_N);
}

static void cuenta_borrar_si()
{
    if (!preparar_cambio(s_cu_info)) return;
    BaseDatos *bd = ui_bd_datos();
    int i = bd->indice_totp(s_eu_id);
    if (i < 0) return;
    aplicar_en(bd->totp, i, CuentaOtp(), true, EU_CUENTA, s_ou_cuenta);
    lanzar_guardado(P_UT_TOTP);
}

static void cuenta_borrar_cb(lv_event_t *e)
{
    (void)e;
    dlg_abrir(D_CUENTA, TXT(BORRAR_ESTA_CUENTA_SIN_SU_CLAVE), TXT(BORRAR_4),
              cuenta_borrar_si, TXT(CANCELAR_2), nullptr, nullptr, nullptr);
}

static void crear_cuenta_ut()
{
    Pantalla &p = nueva_pantalla(P_UT_TOTP_ED, P_UT_TOTP);
    lv_obj_t *atras = cabecera(p, ICO_ESCUDO, TXT(CUENTA), C_TURQUESA, &s_cu_cab);
    lv_obj_t *c = cuerpo(p, true);
    s_cu_nombre = crear_campo(c, p.grp, false, TXT(NOMBRE_P_EJ_CORREO), BD_MAX_NOMBRE_UT);
    s_cu_secreto = crear_campo(c, p.grp, true, TXT(CLAVE_LETRAS_Y_CIFRAS), BD_MAX_SECRETO);
    lv_obj_t *f = fila_botones(c);
    s_cu_dig = boton(f, p.grp, "", cuenta_opcion_cb, (void *)(intptr_t)0);
    s_cu_per = boton(f, p.grp, "", cuenta_opcion_cb, (void *)(intptr_t)1);
    s_cu_alg = boton(f, p.grp, "", cuenta_opcion_cb, (void *)(intptr_t)2);
    lv_obj_t *f2 = fila_botones(c);
    s_cu_guardar = boton(f2, p.grp, TXT(GUARDAR), cuenta_guardar_cb, nullptr);
    s_cu_borrar = boton(f2, p.grp, TXT(BORRAR_4), cuenta_borrar_cb, nullptr);
    s_cu_info = parrafo(c, T_PEQ, C_TEXTO2, "");
    cuenta_pintar_opciones();
    lv_group_add_obj(p.grp, atras);
    p.puede_salir = puede_salir_editor;
    p.al_ocultar = al_ocultar_editor;
    dlg_crear(D_CUENTA, p, P_UT_TOTP_ED);
}

// --- Lo común de los tres editores ----------------------------------------------------------------------------------
static bool hay_cambios()
{
    switch (s_eu) {
    case EU_DIA: return strcmp(txt(s_dia_campo), s_orig[0].c()) != 0;
    case EU_LUGAR:
        return strcmp(txt(s_lu_nombre), s_orig[0].c()) != 0 || strcmp(txt(s_lu_lat), s_orig[1].c()) != 0 ||
               strcmp(txt(s_lu_lon), s_orig[2].c()) != 0;
    case EU_CUENTA:
        return strcmp(txt(s_cu_nombre), s_orig[0].c()) != 0 || strcmp(txt(s_cu_secreto), s_orig[1].c()) != 0 ||
               s_cu_d != s_orig_op[0] || s_cu_p != s_orig_op[1] || s_cu_a != s_orig_op[2];
    default: return false;
    }
}

static void recordar_original()
{
    if (s_eu == EU_DIA) {
        s_orig[0].poner(txt(s_dia_campo), BD_MAX_TEXTO_DIA);
        lv_obj_clear_state(s_dia_borrar, LV_STATE_DISABLED);
    } else if (s_eu == EU_LUGAR) {
        s_orig[0].poner(txt(s_lu_nombre), BD_MAX_NOMBRE_UT);
        s_orig[1].poner(txt(s_lu_lat), 24);
        s_orig[2].poner(txt(s_lu_lon), 24);
        lv_obj_clear_state(s_lu_borrar, LV_STATE_DISABLED);
        lv_label_set_text(s_lu_cab, TXT(LUGAR));
    } else if (s_eu == EU_CUENTA) {
        s_orig[0].poner(txt(s_cu_nombre), BD_MAX_NOMBRE_UT);
        s_orig[1].poner(txt(s_cu_secreto), BD_MAX_SECRETO);
        s_orig_op[0] = s_cu_d;
        s_orig_op[1] = s_cu_p;
        s_orig_op[2] = s_cu_a;
        lv_obj_clear_state(s_cu_borrar, LV_STATE_DISABLED);
        lv_label_set_text(s_cu_cab, TXT(CUENTA));
    }
}

static void refrescar_tras_guardar()
{
    if (s_eu == EU_DIA && s_cal_y) cal_mostrar_mes(s_cal_y, s_cal_m);
}

static bool guardar_editor(PantallaId despues)
{
    if (s_eu == EU_DIA) return guardar_dia(despues);
    if (s_eu == EU_LUGAR) return guardar_lugar(despues);
    if (s_eu == EU_CUENTA) return guardar_cuenta(despues);
    return false;
}

// =====================================================================================================
// 6. Cronómetro y temporizador (el aviso sale encima de cualquier pantalla)
// =====================================================================================================
static Cronometro s_crono;
static Temporizador s_temp;
static lv_obj_t *s_cr_tiempo, *s_cr_dec, *s_cr_vueltas, *s_cr_btn, *s_te_tiempo, *s_te_btn;
static lv_obj_t *s_alarma = nullptr, *s_alarma_btn = nullptr;
static lv_group_t *s_grp_alarma = nullptr, *s_alarma_grp_antes = nullptr;
static PantallaId s_alarma_pant = P_N;
static uint32_t s_alarma_desde = 0;

static const Tono PITIDOS[] = {{1200, 140}, {0, 90}, {1200, 140}, {0, 90}, {1200, 140}, {0, 700}};
static const uint8_t N_PITIDOS = sizeof(PITIDOS) / sizeof(PITIDOS[0]);

static void crono_pintar()
{
    uint32_t ahora = millis();
    uint32_t ms = crono_ms(s_crono, ahora);
    char t[24];
    texto_tiempo(ms, false, t, sizeof(t));
    lv_label_set_text(s_cr_tiempo, t);
    snprintf(t, sizeof(t), "%c%lu", idioma_coma_decimal(), (unsigned long)(ms / 100 % 10));
    lv_label_set_text(s_cr_dec, ms >= 3600000 ? "" : t);
    texto_boton(s_cr_btn, s_crono.marcha ? TXT(PAUSAR) : TXT(INICIAR));
    uint32_t r = temp_restante(s_temp, ahora);
    texto_tiempo(r ? r + 999 : 0, false, t, sizeof(t));   // redondeo hacia arriba: «00:01» hasta el final
    lv_label_set_text(s_te_tiempo, t);
    lv_obj_set_style_text_color(s_te_tiempo, s_temp.sonando ? C_ROJO : s_temp.marcha ? C_AMBAR : C_TEXTO, 0);
    texto_boton(s_te_btn, s_temp.marcha ? TXT(PAUSAR) : TXT(INICIAR));
}

static void crono_pintar_vueltas()
{
    char t[420];
    size_t u = 0;
    t[0] = 0;
    for (uint8_t i = 0; i < s_crono.n_vueltas && u < sizeof(t); i++) {
        char a[16], b[16];
        texto_tiempo(s_crono.vuelta[i], true, a, sizeof(a));
        uint32_t parcial = s_crono.vuelta[i] - (i + 1 < s_crono.n_vueltas ? s_crono.vuelta[i + 1] : 0);
        texto_tiempo(parcial, true, b, sizeof(b));
        u += (size_t)snprintf(t + u, sizeof(t) - u, TXT(VUELTA), u ? "\n" : "",
                              (unsigned)(s_crono.n_vueltas - i), a, b);
    }
    lv_label_set_text(s_cr_vueltas, t);
}

static void crono_cb(lv_event_t *e)
{
    int k = (int)(intptr_t)lv_event_get_user_data(e);
    uint32_t ahora = millis();
    if (k == 0) {
        if (s_crono.marcha) crono_parar(s_crono, ahora);
        else crono_iniciar(s_crono, ahora);
    } else if (k == 1) {
        crono_vuelta(s_crono, ahora);
    } else {
        crono_reiniciar(s_crono);
    }
    crono_pintar();
    crono_pintar_vueltas();
}

static void temp_cb(lv_event_t *e)
{
    int k = (int)(intptr_t)lv_event_get_user_data(e);
    uint32_t ahora = millis();
    if (k == 0) {   // iniciar / pausar
        if (s_temp.marcha) temp_parar(s_temp, ahora);
        else temp_iniciar(s_temp, ahora);
    } else if (k == 1) {
        temp_reiniciar(s_temp);
    } else if (!s_temp.marcha) {   // ±segundos (en pausa)
        int64_t ms = (int64_t)s_temp.restante + (int64_t)k * 1000;
        if (ms < 0) ms = 0;
        if (ms > 99 * 60 * 1000) ms = 99 * 60 * 1000;
        temp_poner(s_temp, (uint32_t)ms);
    }
    crono_pintar();
}

static void temp_preset_cb(lv_event_t *e)
{
    if (s_temp.marcha) return;
    temp_poner(s_temp, (uint32_t)(uintptr_t)lv_event_get_user_data(e) * 60000u);
    crono_pintar();
}

static bool alarma_visible() { return s_alarma && !lv_obj_has_flag(s_alarma, LV_OBJ_FLAG_HIDDEN); }

static void alarma_parar()
{
    temp_callar(s_temp);
    sonido_parar();
    if (!alarma_visible()) return;
    lv_obj_add_flag(s_alarma, LV_OBJ_FLAG_HIDDEN);
    if (!ui_bd_en_prueba()) {
        // El foco vuelve a donde estaba (también a un diálogo abierto), salvo si se cambió de pantalla.
        PantallaId a = pantalla_actual();
        entrada_set_grupo(a == s_alarma_pant && s_alarma_grp_antes ? s_alarma_grp_antes : pantalla(a).grp);
    }
    s_alarma_grp_antes = nullptr;
    if (pantalla_actual() == P_UT_CRONO && s_te_tiempo) crono_pintar();
}

static void alarma_parar_cb(lv_event_t *e)
{
    (void)e;
    alarma_parar();
}

static void alarma_mostrar()
{
    if (!s_alarma) return;
    lv_obj_clear_flag(s_alarma, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(s_alarma);
    s_alarma_pant = pantalla_actual();
    if (!ui_bd_en_prueba()) {
        lv_group_t *g = entrada_grupo();
        if (g != s_grp_alarma) s_alarma_grp_antes = g;
        entrada_set_grupo(s_grp_alarma);
    }
    lv_group_focus_obj(s_alarma_btn);
    s_alarma_desde = millis();
    sonido_tocar(PITIDOS, N_PITIDOS, 3);
}

// En lv_layer_top: se ve en cualquier pantalla (también con la bóveda bloqueada) y sigue ahí
// cuando se rehacen las pantallas. Se crea una sola vez.
static void crear_alarma()
{
    if (s_alarma) return;
    s_grp_alarma = lv_group_create();
    s_alarma = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(s_alarma);
    lv_obj_set_size(s_alarma, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(s_alarma, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(s_alarma, LV_OPA_80, 0);
    lv_obj_add_flag(s_alarma, LV_OBJ_FLAG_CLICKABLE);   // los toques no pasan a la pantalla de debajo
    lv_obj_t *t = lv_obj_create(s_alarma);
    lv_obj_remove_style_all(t);
    lv_obj_set_size(t, 290, LV_SIZE_CONTENT);
    lv_obj_center(t);
    lv_obj_set_style_bg_color(t, lv_color_hex(0x3A2023), 0);
    lv_obj_set_style_bg_opa(t, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(t, C_ROJO, 0);
    lv_obj_set_style_border_width(t, 3, 0);
    lv_obj_set_style_radius(t, 14, 0);
    lv_obj_set_style_pad_all(t, 12, 0);
    lv_obj_set_style_pad_row(t, 10, 0);
    lv_obj_set_flex_flow(t, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(t, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_t *i = lv_label_create(t);
    lv_obj_set_style_text_font(i, &font_iconos_26, 0);
    lv_obj_set_style_text_color(i, C_ROJO, 0);
    lv_label_set_text(i, ICO_CRONO);
    lv_obj_t *l = lv_label_create(t);
    lv_obj_set_style_text_font(l, &font_es_22, 0);
    lv_obj_set_style_text_color(l, C_TEXTO, 0);
    lv_label_set_text(l, TXT(SE_ACABO_EL_TIEMPO));
    s_alarma_btn = boton_texto(t, s_grp_alarma, TXT(PARAR), alarma_parar_cb, nullptr);
    lv_obj_set_size(s_alarma_btn, LV_PCT(100), 50);
    lv_obj_set_style_text_font(lv_obj_get_child(s_alarma_btn, 0), &font_es_22, 0);
    lv_obj_add_flag(s_alarma, LV_OBJ_FLAG_HIDDEN);
}

static void crear_crono()
{
    Pantalla &p = nueva_pantalla(P_UT_CRONO, P_UTILIDADES);
    lv_obj_t *atras = cabecera(p, ICO_CRONO, TXT(CRONOMETRO_Y_TEMPORIZADOR), C_AMBAR);
    lv_obj_t *c = cuerpo(p, false);
    seccion(c, TXT(CRONOMETRO));
    lv_obj_t *r = lv_obj_create(c);
    lv_obj_remove_style_all(r);
    lv_obj_set_size(r, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(r, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
    lv_obj_clear_flag(r, LV_OBJ_FLAG_SCROLLABLE);
    s_cr_tiempo = lv_label_create(r);
    lv_obj_set_style_text_font(s_cr_tiempo, &font_reloj_56, 0);
    lv_obj_set_style_text_color(s_cr_tiempo, C_TEXTO, 0);
    s_cr_dec = lv_label_create(r);
    lv_obj_set_style_text_font(s_cr_dec, &font_es_22, 0);
    lv_obj_set_style_text_color(s_cr_dec, C_TEXTO2, 0);
    lv_obj_set_style_pad_bottom(s_cr_dec, 8, 0);
    lv_obj_t *f = fila_botones(c);
    s_cr_btn = boton(f, p.grp, "", crono_cb, (void *)(intptr_t)0);
    boton(f, p.grp, TXT(VUELTA_2), crono_cb, (void *)(intptr_t)1);
    boton(f, p.grp, TXT(A_CERO), crono_cb, (void *)(intptr_t)2);
    s_cr_vueltas = parrafo(c, T_PEQ, C_TEXTO2, "");
    seccion(c, TXT(TEMPORIZADOR));
    s_te_tiempo = grande(c, &font_reloj_56, C_TEXTO, "05:00");
    lv_obj_t *fp = fila_botones(c);
    static const uint8_t MIN[5] = {1, 3, 5, 10, 15};
    for (uint8_t m : MIN) {
        char t[12];
        snprintf(t, sizeof(t), NO_T("%u min"), (unsigned)m);
        boton(fp, p.grp, t, temp_preset_cb, (void *)(uintptr_t)m);
    }
    lv_obj_t *fa = fila_botones(c);
    boton(fa, p.grp, NO_T("-1 min"), temp_cb, (void *)(intptr_t)-60);
    boton(fa, p.grp, NO_T("+1 min"), temp_cb, (void *)(intptr_t)60);
    boton(fa, p.grp, "-10 s", temp_cb, (void *)(intptr_t)-10);
    boton(fa, p.grp, "+10 s", temp_cb, (void *)(intptr_t)10);
    lv_obj_t *fi = fila_botones(c);
    s_te_btn = boton(fi, p.grp, "", temp_cb, (void *)(intptr_t)0);
    boton(fi, p.grp, TXT(REINICIAR), temp_cb, (void *)(intptr_t)1);
    parrafo(c, T_PEQ, C_TEXTO2,
            TXT(EL_AVISO_SALE_AUNQUE_ESTES_EN));
    if (!s_temp.duracion && !s_temp.marcha && !s_temp.sonando) temp_poner(s_temp, 5 * 60000u);
    crono_pintar();
    crono_pintar_vueltas();
    lv_group_add_obj(p.grp, atras);
}

// =====================================================================================================
// 7. Salida y puesta de sol
// =====================================================================================================
static int s_so_y = 0, s_so_m = 0, s_so_d = 0;
static bool s_so_aprox = false;   // sin hora: la fecha es la de la compilación
static int s_so_lugar = -1;       // -1 = GPS; si no, índice del lugar guardado
static lv_obj_t *s_so_fecha, *s_so_origen, *s_so_res;

static void sol_pintar()
{
    char f[96], t[300], o[120];
    texto_fecha_larga(s_so_y, s_so_m, s_so_d, f, sizeof(f));
    if (s_so_aprox && strlen(f) + 32 < sizeof(f)) strcat(f, TXT(AUN_SIN_HORA));
    lv_label_set_text(s_so_fecha, f);
    double lat = 0, lon = 0;
    bool hay = false;
    BaseDatos *bd = ui_bd_datos();
    if (s_so_lugar >= 0 && bd && s_so_lugar < (int)bd->lugares.size()) {
        const Lugar &x = bd->lugares[s_so_lugar];
        lat = x.lat_e7 / 1e7;
        lon = x.lon_e7 / 1e7;
        hay = true;
        snprintf(o, sizeof(o), TXT(EN_2), x.nombre.c());
    } else {
        s_so_lugar = -1;
        PosicionGps p;
        gps_posicion(&p);
        if (p.valida) {
            lat = p.lat;
            lon = p.lon;
            hay = true;
            snprintf(o, sizeof(o), TXT(EN_TU_POSICION_DEL_GPS));
        } else if (gps_ultima_posicion(&lat, &lon)) {
            hay = true;
            snprintf(o, sizeof(o), TXT(EN_LA_ULTIMA_POSICION_DEL_GPS));
        } else {
            snprintf(o, sizeof(o), TXT(SIN_POSICION_ESPERA_AL_GPS_O));
        }
    }
    pintar(s_so_origen, hay ? C_TEXTO2 : C_AMBAR, o);
    if (!hay) {
        lv_label_set_text(s_so_res, "");
        return;
    }
    double s = 0, p = 0, md = 0;
    EstadoSol e = sol_horas(s_so_y, s_so_m, s_so_d, lat, lon, &s, &p, &md);
    char hs[12], hp[12], hm[12];
    hora_local_de(s_so_y, s_so_m, s_so_d, md, hm, sizeof(hm));
    if (e == SOL_NOCHE_POLAR) {
        snprintf(t, sizeof(t), TXT(NOCHE_POLAR_HOY_EL_SOL_NO_SALE), hm);
    } else if (e == SOL_MEDIANOCHE) {
        snprintf(t, sizeof(t), TXT(SOL_DE_MEDIANOCHE_HOY_NO_SE_PONE), hm);
    } else {
        hora_local_de(s_so_y, s_so_m, s_so_d, s, hs, sizeof(hs));
        hora_local_de(s_so_y, s_so_m, s_so_d, p, hp, sizeof(hp));
        int luz = (int)lround(p - s);
        snprintf(t, sizeof(t), TXT(SALIDA_PUESTA_MEDIODIA_LUZ_DEL), hs, hp, hm, luz / 60,
                 luz % 60);
    }
    lv_label_set_text(s_so_res, t);
}

static void sol_dia_cb(lv_event_t *e)
{
    int k = (int)(intptr_t)lv_event_get_user_data(e);
    if (k == 0) s_so_aprox = !hoy(&s_so_y, &s_so_m, &s_so_d);
    else cal_sumar_dias(&s_so_y, &s_so_m, &s_so_d, k);
    sol_pintar();
}

static void sol_lugar_cb(lv_event_t *e)
{
    (void)e;
    if (pide_clave(P_UT_SOL)) return;   // (V7) los lugares guardados piden la contraseña
    BaseDatos *bd = ui_bd_datos();
    int n = bd ? (int)bd->lugares.size() : 0;
    s_so_lugar = (s_so_lugar + 1 < n) ? s_so_lugar + 1 : -1;   // GPS -> lugar 1 -> lugar 2 … -> GPS
    sol_pintar();
}

static void al_mostrar_sol()
{
    if (!s_so_y) s_so_aprox = !hoy(&s_so_y, &s_so_m, &s_so_d);
    sol_pintar();
}

static void crear_sol()
{
    Pantalla &p = nueva_pantalla(P_UT_SOL, P_UTILIDADES);
    lv_obj_t *atras = cabecera(p, ICO_SOL, TXT(SALIDA_Y_PUESTA_DE_SOL), lv_color_hex(0xFFCA28));
    lv_obj_t *c = cuerpo(p, false);
    s_so_fecha = parrafo(c, T_NORMAL, C_TEXTO, "");
    lv_obj_t *f = fila_botones(c);
    boton(f, p.grp, TXT(DIA_2), sol_dia_cb, (void *)(intptr_t)-1);
    boton(f, p.grp, TXT(HOY), sol_dia_cb, (void *)(intptr_t)0);
    boton(f, p.grp, TXT(DIA_3), sol_dia_cb, (void *)(intptr_t)1);
    s_so_res = grande(c, &font_es_22, C_TEXTO, "");
    lv_obj_set_style_text_align(s_so_res, LV_TEXT_ALIGN_LEFT, 0);
    s_so_origen = parrafo(c, T_PEQ, C_TEXTO2, "");
    lv_obj_t *f2 = fila_botones(c);
    boton(f2, p.grp, TXT(OTRO_SITIO_GPS_O_LUGARES), sol_lugar_cb, nullptr);
    parrafo(c, T_PEQ, C_TEXTO2, TXT(HORA_DE_AQUI_ESPANA_CON_1_O_2));
    lv_group_add_obj(p.grp, atras);
    p.al_mostrar = al_mostrar_sol;
}

// =====================================================================================================
// 8. Estado del equipo y linterna
// =====================================================================================================
static lv_obj_t *s_eq_bat, *s_eq_sd, *s_eq_fw, *s_eq_mem;
static uint32_t s_eq_ult = 0;
static bool s_luz_antes = false;

static void equipo_pintar()
{
    char t[200];
    // (V9, 6.8) La misma medida que el indicador de arriba (filtrada, con su ajuste y su curva).
    const BatEstado *be = bateria_estado();
    if (be && be->cable) {
        snprintf(t, sizeof(t), TXT(BAT_ESTADO_CABLE));
    } else if (be && be->leido && be->pct >= 0) {
        char v[16];
        con_coma(be->mv / 1000.0, 2, v, sizeof(v));
        snprintf(t, sizeof(t), TXT(BATERIA_V), v, (int)be->pct, "");
    } else if (be) {
        snprintf(t, sizeof(t), TXT(BAT_ESTADO_MIDIENDO));
    } else {
        snprintf(t, sizeof(t), TXT(BATERIA_NO_SE_PUEDE_LEER));
    }
    lv_label_set_text(s_eq_bat, t);
    uint64_t total = 0, usado = 0;
    if (storage_sd_espacio(&total, &usado)) {
        char a[24], b[24], c[24];
        texto_tamano(total, a, sizeof(a));
        texto_tamano(usado, b, sizeof(b));
        texto_tamano(total - usado, c, sizeof(c));
        snprintf(t, sizeof(t), TXT(MICROSD_LIBRES_DE_USADOS), c, a, b);
    } else {
        snprintf(t, sizeof(t), TXT(MICROSD_NO_SE_PUEDE_LEER_ESTA));
    }
    lv_label_set_text(s_eq_sd, t);
    snprintf(t, sizeof(t), TXT(MEMORIA_LIBRE_RAM_INTERNA_KB),
             (unsigned long)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024),
             (unsigned long)(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024));
    lv_label_set_text(s_eq_mem, t);
    uint8_t elf[4];
    diag_elf_actual(elf);
    uint32_t s = millis() / 1000;
    snprintf(t, sizeof(t), TXT(BOVEDA_V_FASE_HUELLA_ENCENDIDO),
             BOVEDA_VERSION, BOVEDA_FASE, elf[0], elf[1], elf[2], elf[3], (unsigned long)(s / 3600),
             (unsigned long)(s / 60 % 60));
    lv_label_set_text(s_eq_fw, t);
    s_eq_ult = millis();
}

static void equipo_cb(lv_event_t *e)
{
    (void)e;
    equipo_pintar();
}

static void crear_equipo()
{
    Pantalla &p = nueva_pantalla(P_UT_EQUIPO, P_UTILIDADES);
    lv_obj_t *atras = cabecera(p, ICO_BATERIA, TXT(ESTADO_Y_LINTERNA), C_GRIS_AZUL);
    lv_obj_t *c = cuerpo(p, false);
    lv_obj_t *f = fila_botones(c);
    // Botón grande: la bombilla (fuente de iconos) y «Linterna» (la de iconos no trae letras).
    lv_obj_t *bl = boton(f, p.grp, ICO_BOMBILLA, ir_cb, (void *)(uintptr_t)P_UT_LINTERNA);
    lv_obj_set_height(bl, alto_fila() + 16);
    lv_obj_t *ico = lv_obj_get_child(bl, 0);
    lv_obj_set_style_text_font(ico, &font_iconos_26, 0);
    lv_obj_set_style_text_color(ico, lv_color_hex(0xFFEE58), 0);
    lv_obj_t *lt = lv_label_create(bl);
    lv_obj_set_style_text_font(lt, &font_es_22, 0);
    lv_label_set_text(lt, TXT(LINTERNA));
    lv_obj_set_flex_flow(bl, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(bl, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(bl, 12, 0);
    s_eq_bat = parrafo(c, T_NORMAL, C_TEXTO, "");
    s_eq_sd = parrafo(c, T_NORMAL, C_TEXTO, "");
    s_eq_mem = parrafo(c, T_PEQ, C_TEXTO2, "");
    s_eq_fw = parrafo(c, T_PEQ, C_TEXTO2, "");
    lv_obj_t *f2 = fila_botones(c);
    boton(f2, p.grp, TXT(ACTUALIZAR), equipo_cb, nullptr);
    boton(f2, p.grp, TXT(BAT_TITULO), ir_cb, (void *)(uintptr_t)P_BATERIA);   // (V9, 6.8)
    lv_group_add_obj(p.grp, atras);
    p.al_mostrar = equipo_pintar;
}

// Linterna: pantalla blanca con la luz al máximo y la luz del teclado. Un toque o Intro sale.
static void linterna_salir_cb(lv_event_t *e)
{
    (void)e;
    ir(P_UT_EQUIPO);
}

static void al_mostrar_linterna()
{
    s_luz_antes = entrada_luz_teclado_encendida();
    entrada_luz_teclado(true);
    board_set_brightness(16);
}

static void al_ocultar_linterna() { entrada_luz_teclado(s_luz_antes); }

static void crear_linterna()
{
    Pantalla &p = nueva_pantalla(P_UT_LINTERNA, P_UT_EQUIPO);
    lv_obj_set_style_bg_color(p.scr, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(p.scr, LV_OPA_COVER, 0);
    lv_obj_t *b = lv_btn_create(p.scr);
    lv_obj_remove_style_all(b);
    lv_obj_set_size(b, LV_PCT(100), LV_PCT(100));
    lv_obj_add_event_cb(b, linterna_salir_cb, LV_EVENT_CLICKED, nullptr);
    lv_obj_t *l = lv_label_create(b);
    lv_obj_set_style_text_font(l, fuente(T_PEQ), 0);
    lv_obj_set_style_text_color(l, lv_color_hex(0x9E9E9E), 0);
    lv_label_set_text(l, TXT(TOCA_LA_PANTALLA_O_PULSA_INTRO));
    lv_obj_align(l, LV_ALIGN_BOTTOM_MID, 0, -6);
    lv_group_add_obj(p.grp, b);
    p.al_mostrar = al_mostrar_linterna;
    p.al_ocultar = al_ocultar_linterna;
}

// =====================================================================================================
// 9. Dados y moneda
// =====================================================================================================
static int s_az_dados = 2, s_az_caras_i = 1;
static const uint32_t CARAS[7] = {4, 6, 8, 10, 12, 20, 100};
static lv_obj_t *s_az_conf, *s_az_btn_caras, *s_az_res, *s_az_suma, *s_az_hist;
static uint32_t s_az_ultima_suma = 0;
static char s_az_lineas[5][96];

static void azar_pintar_hist()
{
    char t[5 * 96 + 8];
    size_t u = 0;
    t[0] = 0;
    for (int i = 0; i < 5 && s_az_lineas[i][0] && u < sizeof(t); i++)
        u += (size_t)snprintf(t + u, sizeof(t) - u, "%s%s", i ? "\n" : "", s_az_lineas[i]);
    lv_label_set_text(s_az_hist, t);
}

static void azar_historial(const char *linea)
{
    memmove(s_az_lineas[1], s_az_lineas[0], sizeof(s_az_lineas[0]) * 4);
    snprintf(s_az_lineas[0], sizeof(s_az_lineas[0]), "%s", linea);
    azar_pintar_hist();
}

static void azar_pintar_conf()
{
    char t[40];
    if (s_az_dados == 1) snprintf(t, sizeof(t), "%s", TXT(N_1_DADO));
    else snprintf(t, sizeof(t), TXT(DADOS), s_az_dados);
    lv_label_set_text(s_az_conf, t);
    snprintf(t, sizeof(t), TXT(CARAS), (unsigned long)CARAS[s_az_caras_i]);
    texto_boton(s_az_btn_caras, t);
}

static void azar_conf_cb(lv_event_t *e)
{
    int k = (int)(intptr_t)lv_event_get_user_data(e);
    if (k == 0) s_az_caras_i = (s_az_caras_i + 1) % 7;
    else s_az_dados = std::min(6, std::max(1, s_az_dados + k));
    azar_pintar_conf();
}

static bool azar_tirar()
{
    char t[64] = "", h[96];
    uint32_t suma = 0;
    size_t u = 0;
    for (int i = 0; i < s_az_dados; i++) {
        uint32_t r = 0;
        if (!azar_dado(CARAS[s_az_caras_i], &r)) {
            azar_borrar();
            pintar(s_az_suma, C_ROJO, sin_azar(TXT(EL_GENERADOR_ALEATORIO_TRNG_NO)));
            return false;
        }
        suma += r;
        u += (size_t)snprintf(t + u, sizeof(t) - u, "%s%lu", i ? "  " : "", (unsigned long)r);
    }
    azar_borrar();
    bool cabe = CARAS[s_az_caras_i] < 100 || s_az_dados <= 3;   // 6 números de 3 cifras no caben en grande
    lv_obj_set_style_text_font(s_az_res, cabe ? &font_reloj_56 : &font_es_22, 0);
    lv_label_set_text(s_az_res, t);
    s_az_ultima_suma = suma;
    char s[32] = "";
    if (s_az_dados > 1) snprintf(s, sizeof(s), TXT(SUMA), (unsigned long)suma);
    pintar(s_az_suma, C_TEXTO2, s);
    if (s_az_dados > 1)
        snprintf(h, sizeof(h), TXT(D_SUMA), s_az_dados, (unsigned long)CARAS[s_az_caras_i], t,
                 (unsigned long)suma);
    else snprintf(h, sizeof(h), "1d%lu: %s", (unsigned long)CARAS[s_az_caras_i], t);
    azar_historial(h);
    return true;
}

static void azar_tirar_cb(lv_event_t *e)
{
    (void)e;
    azar_tirar();
}

static void azar_moneda_cb(lv_event_t *e)
{
    (void)e;
    bool cara = false;
    bool ok = azar_moneda(&cara);
    azar_borrar();
    if (!ok) {
        pintar(s_az_suma, C_ROJO, sin_azar(TXT(EL_GENERADOR_ALEATORIO_TRNG_NO)));
        return;
    }
    lv_obj_set_style_text_font(s_az_res, &font_es_22, 0);
    lv_label_set_text(s_az_res, cara ? TXT(CARA) : TXT(CRUZ));
    pintar(s_az_suma, C_TEXTO2, TXT(MONEDA));
    azar_historial(cara ? TXT(MONEDA_CARA) : TXT(MONEDA_CRUZ));
}

static void crear_azar()
{
    Pantalla &p = nueva_pantalla(P_UT_AZAR, P_UTILIDADES);
    lv_obj_t *atras = cabecera(p, ICO_DADOS, TXT(DADOS_Y_MONEDA), lv_color_hex(0xF06292));
    lv_obj_t *c = cuerpo(p, false);
    s_az_res = grande(c, &font_reloj_56, C_TEXTO, "-");
    s_az_suma = grande(c, fuente(T_NORMAL), C_TEXTO2, "");
    lv_obj_t *f = fila_botones(c);
    lv_obj_t *bt = boton(f, p.grp, TXT(TIRAR_DADOS), azar_tirar_cb, nullptr);
    lv_obj_set_style_bg_color(bt, lv_color_hex(0x00838F), 0);
    boton(f, p.grp, TXT(MONEDA), azar_moneda_cb, nullptr);
    s_az_conf = parrafo(c, T_NORMAL, C_TEXTO, "");
    lv_obj_t *f2 = fila_botones(c);
    boton(f2, p.grp, TXT(N_1_DADO_2), azar_conf_cb, (void *)(intptr_t)-1);
    boton(f2, p.grp, TXT(N_1_DADO_3), azar_conf_cb, (void *)(intptr_t)1);
    s_az_btn_caras = boton(f2, p.grp, "", azar_conf_cb, (void *)(intptr_t)0);
    seccion(c, TXT(ULTIMAS_TIRADAS));
    s_az_hist = parrafo(c, T_PEQ, C_TEXTO2, "");
    parrafo(c, T_PEQ, C_TEXTO2, TXT(DEL_GENERADOR_ALEATORIO_DE_2));
    azar_pintar_conf();
    azar_pintar_hist();
    lv_group_add_obj(p.grp, atras);
}

// =====================================================================================================
// Lo que llama ui.cpp
// =====================================================================================================
void crear_pantallas_util()
{
    if (!s_estilos) {
        lv_style_init(&st_marcado);
        lv_style_set_bg_color(&st_marcado, lv_color_hex(0x00838F));
        lv_style_set_text_color(&st_marcado, lv_color_white());
        s_estilos = true;
    }
    if (!s_grp_dlg) s_grp_dlg = lv_group_create();
    // Al rehacer las pantallas (bloqueo, letra grande) lo que se editaba se pierde.
    s_eu = EU_NINGUNO;
    s_eu_id = 0;
    s_eu_descartar = false;
    s_dlg = nullptr;
    for (Texto &o : s_orig) o.liberar();
    s_filas_lugar.clear();
    s_filas_otp.clear();
    crear_lista();
    crear_calc();
    crear_cal();
    crear_dia();
    crear_gps();
    crear_lugar();
    crear_gen();
    crear_totp();
    crear_cuenta_ut();
    crear_crono();
    crear_sol();
    crear_equipo();
    crear_linterna();
    crear_azar();
    crear_pantallas_grab();   // Grabadora de voz (ui_grabadora.cpp)
    crear_alarma();
}

void ui_util_loop()
{
    ui_grab_loop();   // Grabadora (ui_grabadora.cpp)
    sonido_loop();
    uint32_t ahora = millis();
    if (temp_comprobar(s_temp, ahora)) alarma_mostrar();
    if (s_temp.sonando && alarma_visible()) {
        // Los pitidos se repiten unos 40 s; el aviso sigue en pantalla hasta «Parar».
        if (!sonido_sonando() && ahora - s_alarma_desde < 40000) sonido_tocar(PITIDOS, N_PITIDOS, 3);
        // Si se cambió de pantalla (p. ej. el bloqueo automático), el aviso sigue delante y con el foco.
        if (pantalla_actual() != s_alarma_pant && !ui_bd_en_prueba()) {
            s_alarma_pant = pantalla_actual();
            s_alarma_grp_antes = nullptr;
            lv_obj_move_foreground(s_alarma);
            entrada_set_grupo(s_grp_alarma);
            lv_group_focus_obj(s_alarma_btn);
        }
    }
    if (s_ca_sin_guardar) calc_intentar_guardar();   // historial de la calculadora (si quedó algo)
    static uint32_t t100 = 0, t1000 = 0;
    PantallaId a = pantalla_actual();
    if (ahora - t100 >= 100) {
        t100 = ahora;
        if (a == P_UT_CRONO) crono_pintar();
    }
    if (ahora - t1000 >= 1000) {
        t1000 = ahora;
        if (a == P_UT_GPS) gps_refrescar(false);
        else if (a == P_UT_TOTP) totp_refrescar();
        else if (a == P_UT_EQUIPO && ahora - s_eq_ult >= 10000) equipo_pintar();
        else if (a == P_UT_SOL && s_so_lugar < 0) sol_pintar();
    }
}

bool ui_util_listo_para_bloquear()
{
    // La Grabadora, lo primero: para y guarda lo grabado hasta ahora (6.2.10).
    if (!ui_grab_listo_para_bloquear()) return false;
    if (s_guardando || s_ca_guardando) return false;
    // Lo que se estaba escribiendo se guarda antes de bloquear (una sola vez; si no vale o la
    // tarjeta falla, se bloquea igual y se pierde).
    if (s_eu != EU_NINGUNO && !s_eu_autoguardado && hay_cambios() && ui_bd_datos()) {
        s_eu_autoguardado = true;
        dlg_cerrar(s_eu == EU_DIA ? D_DIA : s_eu == EU_LUGAR ? D_LUGAR : D_CUENTA);
        if (guardar_editor(P_N)) return false;
    }
    // El historial de la calculadora que no se pudo guardar: un último intento (si falla, se pierde
    // lo que no llegó a la tarjeta; ya se avisó en la pantalla).
    if (s_ca_sin_guardar && !s_ca_autoguardado && ui_bd_datos()) {
        if (ui_bd_ocupada()) return false;
        s_ca_autoguardado = true;
        s_ca_fallo = false;
        calc_intentar_guardar();
        if (s_ca_guardando) return false;
    }
    return true;
}

// Cierra el editor que hubiera abierto, sin guardar, y borra lo escrito.
static void cerrar_editores_ut()
{
    dlg_cerrar(D_DIA);
    dlg_cerrar(D_LUGAR);
    dlg_cerrar(D_CUENTA);
    lv_obj_t *c[6] = {s_dia_campo, s_lu_nombre, s_lu_lat, s_lu_lon, s_cu_nombre, s_cu_secreto};
    for (lv_obj_t *t : c)
        if (t) borrar_campo(t);
    for (Texto &o : s_orig) o.liberar();
    s_eu = EU_NINGUNO;
    s_eu_id = 0;
    s_eu_descartar = false;
    s_eu_autoguardado = false;
}

void ui_util_al_cerrar_detras()
{
    // Las opciones del Generador siguen valiendo sin la bóveda (una copia, sin nada secreto).
    BaseDatos *bd = ui_bd_datos();
    if (bd) s_gen_suelta = bd->gen;
    // Lo que hubiera en el Generador se aparta, oculto: verlo, escribirlo o guardarlo pedirá la contraseña.
    PanelGen &g = s_pg[0];
    if (g.campo && lv_obj_is_valid(g.campo) && !en_blanco(txt(g.campo)) && uc()) {
        strlcpy(s_uc->gen, txt(g.campo), sizeof(s_uc->gen));
        s_uc->gen_estado = GO_OCULTA;
        s_uc->gen_escrita = s_gu && s_gen_escrita;
    }
    calc_olvidar_memoria();
}

void ui_util_olvidar_cerrada()
{
    gen_olvidar_oculta();
    calc_olvidar_memoria();
}

void ui_util_cerrar()
{
    // Al bloquear: fuera de la RAM lo de las utilidades (las pantallas se rehacen después).
    // El cronómetro y el temporizador siguen: no guardan nada de la bóveda.
    // El historial de la calculadora está en la base de datos (cifrado): sale de la RAM con ella y
    // vuelve al entrar. Aquí se quitan de la pantalla sus líneas y el «Ans».
    ui_grab_cerrar();
    cerrar_editores_ut();
    dlg_cerrar(D_CALC);
    if (s_ca_hist && lv_obj_is_valid(s_ca_hist)) lv_obj_clean(s_ca_hist);
    s_ca_sin_guardar = s_ca_guardando = s_ca_fallo = s_ca_autoguardado = false;
    cripto_borrar(s_ca_ans, sizeof(s_ca_ans));
    calc_olvidar_memoria();   // (V7) (la contraseña oculta del Generador no: ui_util_olvidar_cerrada)
    cripto_borrar(s_az_lineas, sizeof(s_az_lineas));
    if (s_ca_campo) borrar_campo(s_ca_campo);
    for (PanelGen &g : s_pg)
        if (g.campo && lv_obj_is_valid(g.campo)) borrar_campo(g.campo);   // (el de «Sugerir» es de otra pantalla)
    s_filas_lugar.clear();
    s_filas_otp.clear();
    olvidar_ut();
    s_guardando = false;
    s_so_lugar = -1;
    s_dlg = nullptr;
}

// =====================================================================================================
// Pruebas automáticas del aparato (Diagnóstico → «Utilidades» y «Probarlo todo»)
// Usan las pantallas de verdad (sin enseñarlas) sobre la bóveda de prueba de la Fase 4: otra
// carpeta y otra clave; tus datos se apartan en la RAM y vuelven intactos. Datos FALSOS.
// =====================================================================================================
// (Tu historial de la calculadora va en tu base de datos, que se aparta entera.)
static char s_ans_apartado[32];
static bool s_grados_apartado = true;
static bool s_ca_sin_guardar_apartado = false;   // tu historial tenía algo por guardar

__attribute__((format(printf, 3, 4))) static bool mal_ut(char *d, size_t n, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(d, n, fmt, ap);
    va_end(ap);
    return false;
}

static void restaurar_estado_prueba()
{
    cerrar_editores_ut();
    gps_simular(nullptr);
    s_sin_hora_prueba = false;
    if (s_ca_guardando) {   // el guardado de la prueba termina antes de devolver tus datos
        char tmp[8];
        ui_bd_prueba_esperar(tmp, sizeof(tmp));
    }
    dlg_cerrar(D_CALC);
    s_ca_sin_guardar = s_ca_sin_guardar_apartado;
    s_ca_sin_guardar_apartado = false;
    s_ca_guardando = s_ca_fallo = s_ca_autoguardado = false;
    calc_aviso(C_TEXTO2, "");
    if (s_ca_hist) lv_obj_clean(s_ca_hist);   // (se vuelve a pintar con tus datos al enseñarla)
    memcpy(s_ca_ans, s_ans_apartado, sizeof(s_ca_ans));
    cripto_borrar(s_ans_apartado, sizeof(s_ans_apartado));
    s_ca_grados = s_grados_apartado;
    if (s_ca_campo) {
        borrar_campo(s_ca_campo);
        lv_label_set_text(s_ca_res, "");
        texto_boton(s_ca_btn_ang, s_ca_grados ? TXT(GRADOS) : TXT(RADIANES));
    }
    if (s_pg[0].campo) {
        borrar_campo(s_pg[0].campo);
        pintar(s_pg[0].info, C_TEXTO2, gen_info());
        gen_pintar_opciones(s_pg[0]);   // (las opciones vuelven a ser las tuyas)
    }
    if (s_gps_lista) lv_obj_clean(s_gps_lista);
    if (s_to_lista) lv_obj_clean(s_to_lista);
    s_filas_lugar.clear();
    s_filas_otp.clear();
    s_cal_y = 0;   // el calendario vuelve a hoy
}

void ui_util_prueba_limpiar()
{
    if (s_apartado_ut) {
        restaurar_estado_prueba();
        s_apartado_ut = false;
    }
    ui_bd_prueba_limpiar();
    calc_pintar_hist();
}

static bool ut_preparar(char *d, size_t n)
{
    if (s_apartado_ut) ui_util_prueba_limpiar();   // restos de una prueba cortada
    cerrar_editores_ut();
    if (!ui_bd_prueba_preparar(d, n)) return false;
    // Tu historial va en tu base de datos (apartada); lo que tuviera por guardar se guarda al volver.
    s_ca_sin_guardar_apartado = s_ca_sin_guardar;
    s_ca_sin_guardar = s_ca_fallo = false;
    memcpy(s_ans_apartado, s_ca_ans, sizeof(s_ca_ans));
    s_ca_ans[0] = 0;
    s_grados_apartado = s_ca_grados;
    s_apartado_ut = true;
    return true;
}

static bool ut_devolver(char *d, size_t n)
{
    if (s_apartado_ut) {
        restaurar_estado_prueba();
        s_apartado_ut = false;
    }
    bool ok = ui_bd_prueba_devolver(d, n);
    calc_pintar_hist();   // tu historial otra vez
    return ok;
}

template <bool (*prueba)(char *, size_t)> static bool en_prueba_ut(char *d, size_t n)
{
    if (!ui_bd_en_prueba() || !s_apartado_ut)
        return mal_ut(d, n, TXT(LA_PRUEBA_SE_CORTO_SE_BLOQUEO_LA));
    return prueba(d, n);
}

// --- 1. Calculadora --------------------------------------------------------------------------------------------
// Espera a que el historial termine de guardarse en la tarjeta (de prueba).
static bool calc_esperar_guardado(char *d, size_t n)
{
    for (int i = 0; i < 6; i++) {
        if (!ui_bd_prueba_esperar(d, n)) return false;
        if (!s_ca_sin_guardar && !s_ca_guardando) return true;
        s_ca_fallo = false;
        calc_intentar_guardar();
    }
    return mal_ut(d, n, TXT(EL_HISTORIAL_NO_TERMINA_DE));
}

static bool ut_calc(char *d, size_t n)
{
    BaseDatos *bd = ui_bd_datos();
    if (!bd) return mal_ut(d, n, TXT(LA_BOVEDA_DE_PRUEBA_NO_ESTA_2));
    s_ca_grados = true;
    poner_en_campo(s_ca_campo, "2+3\xC3\x97" "4");
    if (!calc_igual() || strcmp(lv_label_get_text(s_ca_res), "= 14") != 0)
        return mal_ut(d, n, TXT(N_2_3_4_DA_EN_VEZ_DE_14), lv_label_get_text(s_ca_res));
    poner_en_campo(s_ca_campo, "1/0");
    if (calc_igual() || !strstr(lv_label_get_text(s_ca_res), TXT(DIVISION_POR_CERO)))
        return mal_ut(d, n, TXT(N_1_0_NO_AVISA_DE_LA_DIVISION_POR), lv_label_get_text(s_ca_res));
    char medio[8], igual_medio[12];   // 0,5 · 0.5 (el separador del idioma)
    con_sep("0,5", medio, sizeof(medio));
    snprintf(igual_medio, sizeof(igual_medio), "= %s", medio);
    poner_en_campo(s_ca_campo, "sin(30)");
    if (!calc_igual() || strcmp(lv_label_get_text(s_ca_res), igual_medio) != 0)
        return mal_ut(d, n, TXT(SIN_30_DA_EN_VEZ_DE), lv_label_get_text(s_ca_res), igual_medio);
    if (bd->calc.size() != 2 || strcmp(bd->calc[0].res.c(), "14") != 0 || strcmp(bd->calc[1].res.c(), medio) != 0)
        return mal_ut(d, n, TXT(EL_HISTORIAL_TIENE_LINEAS), (unsigned)bd->calc.size(), medio);
    calc_igual();   // Intro otra vez: la misma operación no se repite
    if (bd->calc.size() != 2) return mal_ut(d, n, TXT(REPETIR_REPITE_LA_LINEA_EN_EL));
    lv_textarea_set_text(s_ca_campo, "");
    lv_textarea_add_text(s_ca_campo, s_ca_ans);   // lo que hace la tecla «Ans»
    if (strcmp(txt(s_ca_campo), medio) != 0) return mal_ut(d, n, TXT(ANS_PONE_EN_VEZ_DE), txt(s_ca_campo), medio);
    if (!calc_esperar_guardado(d, n)) return false;
    snprintf(d, n, TXT(N_2_3_4_14_1_0_AVISA_SIN_30_0_5));
    return true;
}

// Teclas del teclado físico, por el mismo camino que las de verdad (LV_EVENT_KEY al campo). Las cifras
// llegan ya como cifras (en el T-Deck salen con Sym).
static void tecla_calc(uint32_t k) { lv_event_send(s_ca_campo, LV_EVENT_KEY, &k); }
static void teclas_calc(const char *s)
{
    for (; *s; s++) tecla_calc((uint8_t)*s);
}

// Escribe 'teclas' desde el campo vacío y comprueba lo escrito y (si 'res') el resultado con Intro.
static bool atajo_da(const char *teclas, const char *escrito, const char *res, char *d, size_t n)
{
    char esc[40], r[40];   // los números de la prueba, con el separador decimal del idioma
    escrito = con_sep(escrito, esc, sizeof(esc));
    if (res) res = con_sep(res, r, sizeof(r));
    tecla_calc('c');
    teclas_calc(teclas);
    if (strcmp(txt(s_ca_campo), escrito) != 0)
        return mal_ut(d, n, TXT(LAS_TECLAS_ESCRIBEN_EN_VEZ_DE), teclas, txt(s_ca_campo), escrito);
    if (!res) return true;
    tecla_calc(LV_KEY_ENTER);
    char esperado[40];
    snprintf(esperado, sizeof(esperado), "= %s", res);
    if (strcmp(lv_label_get_text(s_ca_res), esperado) != 0)
        return mal_ut(d, n, TXT(E_INTRO_DAN_EN_VEZ_DE), escrito, lv_label_get_text(s_ca_res), esperado);
    return true;
}

static bool ut_calc_atajos(char *d, size_t n)
{
    s_ca_grados = true;
    texto_boton(s_ca_btn_ang, TXT(GRADOS));
    // Las básicas: S + · R − · M × · D ÷ · P % · E potencia · C borra · Intro = · Retroceso borra
    if (!atajo_da("2s3m4", "2+3\xC3\x97" "4", "14", d, n)) return false;
    if (!atajo_da("9r4d2", "9-4\xC3\xB7" "2", "7", d, n)) return false;
    if (!atajo_da("2e10", "2^10", "1024", d, n)) return false;
    if (!atajo_da("50p", "50%", "0,5", d, n)) return false;
    tecla_calc('C');   // (con Mayús también)
    if (txt(s_ca_campo)[0] || lv_label_get_text(s_ca_res)[0]) return mal_ut(d, n, TXT(C_NO_LO_BORRA_TODO));
    teclas_calc("12");
    tecla_calc(LV_KEY_BACKSPACE);
    if (strcmp(txt(s_ca_campo), "1") != 0) return mal_ut(d, n, TXT(RETROCESO_NO_BORRA_LA_ULTIMA), txt(s_ca_campo));
    // Las científicas: N sin · O cos · T tan (Mayús: arco) · L log (Mayús: ln) · X exp · V √ · Q x² · F n!
    if (!atajo_da("n30)", "sin(30)", "0,5", d, n)) return false;
    if (!atajo_da("o60)", "cos(60)", "0,5", d, n)) return false;
    if (!atajo_da("t45)", "tan(45)", "1", d, n)) return false;
    if (!atajo_da("N1)", "asin(1)", "90", d, n)) return false;
    if (!atajo_da("O1)", "acos(1)", "0", d, n)) return false;
    if (!atajo_da("T1)", "atan(1)", "45", d, n)) return false;
    if (!atajo_da("l1000)", "log(1000)", "3", d, n)) return false;
    if (!atajo_da("L1)", "ln(1)", "0", d, n)) return false;
    if (!atajo_da("x0)", "exp(0)", "1", d, n)) return false;
    if (!atajo_da("v81", "\xE2\x88\x9A" "81", "9", d, n)) return false;
    if (!atajo_da("3q", "3^2", "9", d, n)) return false;
    if (!atajo_da("5f", "5!", "120", d, n)) return false;
    if (!atajo_da("2mi", "2\xC3\x97\xCF\x80", "6,283185307", d, n)) return false;   // I = π
    if (!atajo_da("E", "e", "2,718281828", d, n)) return false;                   // Mayús+E = e
    // A = Ans (el último resultado) y G = grados/radianes
    if (!atajo_da("a", "2,718281828", nullptr, d, n)) return false;
    tecla_calc('g');
    if (s_ca_grados) return mal_ut(d, n, TXT(G_NO_CAMBIA_A_RADIANES));
    tecla_calc('G');
    if (!s_ca_grados) return mal_ut(d, n, TXT(G_NO_VUELVE_A_GRADOS));
    // Letras sin atajo: no escriben nada. Una «é» de una pulsación larga cuenta como «e».
    if (!atajo_da("2bhjkuwyz", "2", nullptr, d, n)) return false;
    tecla_calc(utf8_empaquetar_lvgl(0xE9));   // é
    if (strcmp(txt(s_ca_campo), "2^") != 0) return mal_ut(d, n, TXT(LA_E_ESCRIBE_DEBERIA_SER_2), txt(s_ca_campo));
    // Los botones de la pantalla no cambian: «sin» escribe «sin(» y «e» es el número e.
    tecla_calc('c');
    static const char B_SIN[] = "sin(", B_E[] = "e";
    const char *const botones[2] = {B_SIN, B_E};
    for (const char *k : botones) {
        lv_obj_t *b = lv_btn_create(lv_layer_top());   // un botón cualquiera con el mismo aviso que los de verdad
        lv_obj_add_event_cb(b, calc_tecla_cb, LV_EVENT_CLICKED, (void *)k);
        lv_event_send(b, LV_EVENT_CLICKED, nullptr);
        lv_obj_del(b);
    }
    if (strcmp(txt(s_ca_campo), "sin(e") != 0)
        return mal_ut(d, n, TXT(LOS_BOTONES_SIN_Y_E_ESCRIBEN), txt(s_ca_campo));
    tecla_calc('c');
    if (!calc_esperar_guardado(d, n)) return false;
    snprintf(d, n, TXT(BASICAS_CIENTIFICAS_MAYUS_ANS));
    return true;
}

static bool ut_calc_historial(char *d, size_t n)
{
    BaseDatos *bd = ui_bd_datos();
    if (!bd) return mal_ut(d, n, TXT(LA_BOVEDA_DE_PRUEBA_NO_ESTA_2));
    VectorSeguro<OperacionCalc>().swap(bd->calc);   // empieza vacío
    poner_en_campo(s_ca_campo, "12345+1");
    calc_igual();
    poner_en_campo(s_ca_campo, "7\xC3\x97" "6");
    calc_igual();
    if (!calc_esperar_guardado(d, n)) return false;
    bool tiene = true;
    if (!ui_bd_prueba_archivo_tiene("12345+1", &tiene)) return mal_ut(d, n, TXT(NO_SE_PUDO_LEER_EL_ARCHIVO_DE_LA));
    if (tiene) return mal_ut(d, n, TXT(EL_HISTORIAL_SE_LEE_SIN_CIFRAR));
    // Reiniciar o bloquear vacían la RAM y se vuelve a leer de la tarjeta: se simula releyéndola.
    cripto_borrar(s_ca_ans, sizeof(s_ca_ans));
    if (!ui_bd_prueba_recargar(d, n)) return false;
    bd = ui_bd_datos();
    if (!bd || bd->calc.size() != 2 || strcmp(bd->calc[0].expr.c(), "12345+1") != 0 || strcmp(bd->calc[1].res.c(), "42") != 0)
        return mal_ut(d, n, TXT(TRAS_RELEER_LA_TARJETA_EL), bd ? (unsigned)bd->calc.size() : 0u);
    al_mostrar_calc();
    lv_obj_t *l0 = lv_obj_get_child(s_ca_hist, 0);
    if (lv_obj_get_child_cnt(s_ca_hist) != 2 || !l0 || strcmp(lv_label_get_text(l0), "7\xC3\x97" "6 = 42") != 0)
        return mal_ut(d, n, TXT(LA_PANTALLA_NO_ENSENA_EL));
    if (strcmp(s_ca_ans, "42") != 0) return mal_ut(d, n, TXT(TRAS_RELEER_ANS_NO_ES_EL_ULTIMO));
    // «Borrar historial»: pregunta; «Cancelar» y Atrás no borran.
    calc_borrar_hist_cb(nullptr);
    if (!D_CALC.abierto) return mal_ut(d, n, TXT(BORRAR_HISTORIAL_NO_PIDE));
    lv_event_send(D_CALC.btn[1], LV_EVENT_CLICKED, nullptr);   // «Cancelar»
    if (D_CALC.abierto || bd->calc.size() != 2) return mal_ut(d, n, TXT(CANCELAR_BORRA_EL_HISTORIAL_O_NO));
    calc_borrar_hist_cb(nullptr);
    if (calc_puede_salir(P_UTILIDADES) || D_CALC.abierto || bd->calc.size() != 2)
        return mal_ut(d, n, TXT(ATRAS_CON_LA_PREGUNTA_ABIERTA));
    calc_borrar_hist_cb(nullptr);
    lv_event_send(D_CALC.btn[0], LV_EVENT_CLICKED, nullptr);   // «Borrar»
    if (!bd->calc.empty() || lv_obj_get_child_cnt(s_ca_hist) != 1) return mal_ut(d, n, TXT(BORRAR_NO_VACIA_EL_HISTORIAL));
    if (!calc_esperar_guardado(d, n)) return false;
    if (!ui_bd_prueba_recargar(d, n)) return false;
    if (!ui_bd_datos() || !ui_bd_datos()->calc.empty()) return mal_ut(d, n, TXT(TRAS_BORRAR_Y_RELEER_LA_TARJETA));
    calc_aviso(C_TEXTO2, "");
    snprintf(d, n, TXT(CIFRADO_SIN_12345_1_LEGIBLE_EN));
    return true;
}

// --- 2. Calendario y nota del día -------------------------------------------------------------------------------
static bool ut_calendario(char *d, size_t n)
{
    cal_mostrar_mes(2026, 12);
    if (strcmp(lv_label_get_text(s_cal_titulo), TXT(DICIEMBRE_DE_2026)) != 0)
        return mal_ut(d, n, TXT(EL_TITULO_ES), lv_label_get_text(s_cal_titulo));
    // El 1 de diciembre de 2026 es martes: 2.ª casilla (lunes primero).
    if (s_cal_num[0] != 0 || s_cal_num[1] != 1) return mal_ut(d, n, TXT(EL_DIA_1_NO_CAE_EN_MARTES));
    int visibles = 0;
    for (int k = 0; k < 42; k++)
        if (s_cal_num[k]) visibles++;
    if (visibles != 31) return mal_ut(d, n, TXT(SALEN_DIAS_DEBERIAN_SER_31), visibles);
    // Festivos: 6 (Constitución), 8 (Inmaculada) y 25 (Navidad); el 7 no. Casilla = día.
    if (!s_cal_festivo[6] || !s_cal_festivo[8] || !s_cal_festivo[25] || s_cal_festivo[7])
        return mal_ut(d, n, TXT(LOS_FESTIVOS_DE_DICIEMBRE_NO));
    const char *seis = lv_label_get_text(lv_obj_get_child(s_cal_dia[6], 0));
    if (strcmp(seis, "6") != 0) return mal_ut(d, n, TXT(LA_CASILLA_DEL_DIA_6_DICE), seis);
    s_cal_sel = 8;
    cal_pintar_info();
    if (!strstr(lv_label_get_text(s_cal_info), TXT(INMACULADA_CONCEPCION))) return mal_ut(d, n, TXT(EL_8_NO_DICE_INMACULADA));
    if (!cal_festivo(2027, 3, 26)) return mal_ut(d, n, TXT(EL_VIERNES_SANTO_DE_2027_26_DE));
    snprintf(d, n, TXT(DICIEMBRE_DE_2026_EMPIEZA_EN));
    return true;
}

static bool ut_nota_dia(char *d, size_t n)
{
    const uint32_t F = 20261208;
    const char *NOTA = NO_T("Prueba: comprar turrón y castañas");
    abrir_dia(F);
    if (s_eu != EU_DIA || s_eu_id != F) return mal_ut(d, n, TXT(NO_SE_ABRE_EL_EDITOR_DEL_DIA));
    poner_en_campo(s_dia_campo, NOTA);
    // Salir con cambios: «¿Guardar o descartar cambios?»
    if (puede_salir_editor(P_UT_CAL) || !D_DIA.abierto) return mal_ut(d, n, TXT(ATRAS_CON_CAMBIOS_NO_PREGUNTA));
    dlg_cerrar(D_DIA);
    if (!guardar_dia(P_N)) return mal_ut(d, n, TXT(NO_EMPIEZA_A_GUARDAR), lv_label_get_text(s_dia_info));
    if (!ui_bd_prueba_esperar(d, n)) return false;
    BaseDatos *bd = ui_bd_datos();
    if (!bd || s_guardando) return mal_ut(d, n, TXT(NO_TERMINA_DE_GUARDAR));
    int i = bd->indice_dia(F);
    if (i < 0 || strcmp(bd->dias[i].texto.c(), NOTA) != 0) return mal_ut(d, n, TXT(LA_NOTA_NO_ESTA_EN_LA_BASE_DE));
    if (hay_cambios()) return mal_ut(d, n, TXT(TRAS_GUARDAR_SIGUE_DICIENDO_QUE));
    // Como tras un reinicio: se lee otra vez de la tarjeta (cifrada).
    if (!ui_bd_prueba_recargar(d, n)) return false;
    bd = ui_bd_datos();
    i = bd ? bd->indice_dia(F) : -1;
    if (i < 0 || strcmp(bd->dias[i].texto.c(), NOTA) != 0) return mal_ut(d, n, TXT(TRAS_RELEER_LA_TARJETA_LA_NOTA));
    cal_mostrar_mes(2026, 12);
    if (!s_cal_con_nota[8]) return mal_ut(d, n, TXT(EL_DIA_8_NO_SALE_MARCADO_CON));
    // Borrar (con su «¿Borrar?»).
    dia_borrar_cb(nullptr);
    if (!D_DIA.abierto) return mal_ut(d, n, TXT(BORRAR_NO_PIDE_CONFIRMACION));
    dlg_cerrar(D_DIA);
    dia_borrar_si();
    if (!ui_bd_prueba_esperar(d, n)) return false;
    if (ui_bd_datos()->indice_dia(F) >= 0) return mal_ut(d, n, TXT(LA_NOTA_NO_SE_BORRA));
    cerrar_editores_ut();
    snprintf(d, n, TXT(GUARDADA_CIFRADA_SIGUE_TRAS));
    return true;
}

static bool ut_bloqueo_dia(char *d, size_t n)
{
    const uint32_t F = 20261224;
    abrir_dia(F);
    poner_en_campo(s_dia_campo, NO_T("Prueba: escrito justo antes del bloqueo"));
    if (ui_util_listo_para_bloquear()) return mal_ut(d, n, TXT(DEJA_BLOQUEAR_SIN_GUARDAR_LO));
    if (!ui_bd_prueba_esperar(d, n)) return false;
    if (!ui_util_listo_para_bloquear()) return mal_ut(d, n, TXT(TRAS_GUARDAR_SIGUE_SIN_DEJAR));
    BaseDatos *bd = ui_bd_datos();
    if (!bd || bd->indice_dia(F) < 0) return mal_ut(d, n, TXT(LO_ESCRITO_NO_SE_GUARDO));
    cerrar_editores_ut();
    snprintf(d, n, TXT(LO_ESCRITO_SE_GUARDA_SOLO_ANTES));
    return true;
}

// --- 3. GPS y lugares (con un GPS de mentira en Madrid) ----------------------------------------------------------
static void gps_madrid()
{
    PosicionGps p;
    memset(&p, 0, sizeof(p));
    p.valida = true;
    p.lat = 40.4168;
    p.lon = -3.7038;
    p.hay_altitud = true;
    p.altitud_m = 657;
    p.hdop = 0.9;
    gps_simular(&p);
}

static bool ut_lugar(char *d, size_t n)
{
    gps_madrid();
    gps_refrescar(true);
    char c1[16], c2[16], c3[16];   // con el separador decimal del idioma
    if (!strstr(lv_label_get_text(s_gps_coord), con_sep("40,41680", c1, sizeof(c1))))
        return mal_ut(d, n, TXT(LAS_COORDENADAS_SALEN_COMO), lv_label_get_text(s_gps_coord));
    if (!strstr(lv_label_get_text(s_gps_datos), "657 m")) return mal_ut(d, n, TXT(NO_SALE_LA_ALTITUD_657_M));
    abrir_lugar(0, true);   // «Guardar aquí»
    if (s_eu != EU_LUGAR || strncmp(txt(s_lu_lat), con_sep("40,4168", c2, sizeof(c2)), 7) != 0 ||
        strncmp(txt(s_lu_lon), con_sep("-3,7038", c3, sizeof(c3)), 7) != 0)
        return mal_ut(d, n, TXT(GUARDAR_AQUI_NO_PONE_LA_POSICION), txt(s_lu_lat), txt(s_lu_lon));
    poner_en_campo(s_lu_nombre, NO_T("Barcelona (prueba)"));
    poner_en_campo(s_lu_lat, "41,3874");
    poner_en_campo(s_lu_lon, "2,1686");
    if (!guardar_lugar(P_N)) return mal_ut(d, n, TXT(NO_EMPIEZA_A_GUARDAR), lv_label_get_text(s_lu_info));
    if (!ui_bd_prueba_esperar(d, n)) return false;
    if (!ui_bd_prueba_recargar(d, n)) return false;
    BaseDatos *bd = ui_bd_datos();
    if (!bd || bd->lugares.size() != 1 || bd->lugares[0].lat_e7 != 413874000 || bd->lugares[0].lon_e7 != 21686000)
        return mal_ut(d, n, TXT(EL_LUGAR_NO_ESTA_BIEN_EN_LA_BASE));
    gps_refrescar(true);
    if (s_filas_lugar.size() != 1) return mal_ut(d, n, TXT(LA_LISTA_TIENE_LUGARES), (unsigned)s_filas_lugar.size());
    char visto[96];
    snprintf(visto, sizeof(visto), "%s", lv_label_get_text(s_filas_lugar[0].sub));
    if (!strstr(visto, NO_T("505 km")) || !strstr(visto, TXT(EL_E))) return mal_ut(d, n, TXT(DICE_DEBERIA_505_KM_HACIA_EL_E), visto);
    lugar_borrar_si();
    if (!ui_bd_prueba_esperar(d, n)) return false;
    if (!ui_bd_datos()->lugares.empty()) return mal_ut(d, n, TXT(EL_LUGAR_NO_SE_BORRA));
    cerrar_editores_ut();
    gps_simular(nullptr);
    snprintf(d, n, TXT(MADRID_BARCELONA_CIFRADO_RELEIDO), visto);
    return true;
}

// --- 5. Códigos de verificación ---------------------------------------------------------------------------------
static bool ut_totp(char *d, size_t n)
{
    // Clave de la RFC 6238 ("12345678901234567890" en base32): en t = 59 s el código es 287082.
    const char *CLAVE = NO_T("GEZDGNBVGY3TQOJQGEZDGNBVGY3TQOJQ");
    s_sin_hora_prueba = true;
    abrir_cuenta_ut(0);
    if (s_eu != EU_CUENTA) return mal_ut(d, n, TXT(NO_SE_ABRE_EL_EDITOR_DE_CUENTAS));
    if (!lv_textarea_get_password_mode(s_cu_secreto)) return mal_ut(d, n, TXT(LA_CLAVE_NO_VA_EN_UN_CAMPO));
    poner_en_campo(s_cu_nombre, NO_T("Cuenta de prueba (RFC)"));
    poner_en_campo(s_cu_secreto, NO_T("ABC1"));
    if (guardar_cuenta(P_N)) return mal_ut(d, n, TXT(ACEPTA_UNA_CLAVE_QUE_NO_VALE));
    poner_en_campo(s_cu_secreto, NO_T("gezd gnbv gy3t qojq gezd gnbv gy3t qojq"));   // con minúsculas y espacios
    if (!guardar_cuenta(P_N)) return mal_ut(d, n, TXT(NO_GUARDA), lv_label_get_text(s_cu_info));
    if (!ui_bd_prueba_esperar(d, n)) return false;
    if (!ui_bd_prueba_recargar(d, n)) return false;
    BaseDatos *bd = ui_bd_datos();
    if (!bd || bd->totp.size() != 1 || strcmp(bd->totp[0].secreto.c(), CLAVE) != 0)
        return mal_ut(d, n, TXT(LA_CUENTA_NO_ESTA_BIEN_GUARDADA));
    char cod[24];
    bool ok = codigo_cuenta(bd->totp[0], 59, cod, sizeof(cod)) && strcmp(cod, "287 082") == 0;
    cripto_borrar(cod, sizeof(cod));
    if (!ok) return mal_ut(d, n, TXT(EL_CODIGO_EN_T_59_S_NO_ES_287));
    // Sin hora fiable, la pantalla no da códigos.
    totp_pintar();
    if (s_filas_otp.size() != 1 || strcmp(lv_label_get_text(s_filas_otp[0].codigo), "--- ---") != 0 ||
        !strstr(lv_label_get_text(s_to_aviso), TXT(SIN_HORA_FIABLE)))
        return mal_ut(d, n, TXT(SIN_HORA_FIABLE_DEBERIA_SALIR_Y));
    // La clave nunca sale escrita en claro.
    if (strstr(lv_label_get_text(lv_textarea_get_label(s_cu_secreto)), NO_T("GEZD")) ||
        strstr(lv_label_get_text(lv_textarea_get_label(s_cu_secreto)), "gezd"))
        return mal_ut(d, n, TXT(LA_CLAVE_SE_VE_EN_CLARO_EN_LA));
    cuenta_borrar_si();
    if (!ui_bd_prueba_esperar(d, n)) return false;
    if (!ui_bd_datos()->totp.empty()) return mal_ut(d, n, TXT(LA_CUENTA_NO_SE_BORRA));
    cerrar_editores_ut();
    lv_obj_clean(s_to_lista);
    s_filas_otp.clear();
    s_sin_hora_prueba = false;
    snprintf(d, n, TXT(RFC_6238_287_082_CLAVE_OCULTA_Y));
    return true;
}

// --- 4b. Generador: escribir por USB (V4), con el ordenador de mentira (nunca el de verdad) -----------------------
static bool ut_gen_usb(char *d, size_t n)
{
    PanelGen &g = s_pg[0];
    char c[GEN_SALIDA_MAX];
    bool ok = true;
    unsigned k[2] = {0, 0};
    bool intro = false;
    if (!s_gu) return mal_ut(d, n, TXT(NO_HAY_MEMORIA_PSRAM_PARA_EL));
    s_gen_escrita = false;
    if (!ui_usb_prueba_mentira(true)) return mal_ut(d, n, TXT(NO_HAY_MEMORIA_PSRAM_PARA_EL));
    if (!gen_generar(g)) {
        ok = mal_ut(d, n, TXT(NO_GENERA_TRNG));
    } else {
        snprintf(c, sizeof(c), "%s", txt(g.campo));
        for (int vez = 0; vez < 2 && ok; vez++) {   // dos veces (la segunda, como para «repetir la contraseña»)
            if (vez && !ui_usb_prueba_mentira(true)) ok = mal_ut(d, n, TXT(NO_HAY_MEMORIA_PSRAM_PARA_EL));
            if (!ok) break;
            lv_event_send(s_gen_usb, LV_EVENT_CLICKED, nullptr);
            int pos = -1;
            uint8_t tabs = 0;
            bool in = false;
            if (ui_usb_activo() && ui_usb_prueba_terminar(15000)) k[vez] = ui_usb_prueba_recibido(&pos, &tabs, &in);
            intro = intro || in || tabs;
        }
        if (ok && (k[0] != strlen(c) || k[1] != strlen(c) || intro || strcmp(txt(g.campo), c)))
            ok = mal_ut(d, n, TXT(ESCRIBIR_POR_USB_TECLAS_EN_VEZ_DE), k[0], k[1], (unsigned)strlen(c));
        // Al salir, la pregunta: «Seguir aquí» la cierra y no sale; «Guardar» abre la contraseña nueva con ella.
        if (ok && (gen_puede_salir(P_UTILIDADES) || !D_GEN.abierto)) ok = mal_ut(d, n, TXT(AL_SALIR_NO_PREGUNTA_SI_GUARDARLA));
        if (ok) {
            lv_event_send(D_GEN.btn[2], LV_EVENT_CLICKED, nullptr);
            if (D_GEN.abierto || !s_gen_escrita) ok = mal_ut(d, n, TXT(SEGUIR_AQUI_NO_CIERRA_LA_PREGUNTA));
        }
        if (ok) {
            gen_puede_salir(P_UTILIDADES);
            lv_event_send(D_GEN.btn[0], LV_EVENT_CLICKED, nullptr);   // «Guardar»
            bool en_editor = ui_bd_prueba_campo_clave_es(c);
            ui_bd_prueba_cerrar_editor();
            if (!en_editor || s_gen_escrita) ok = mal_ut(d, n, TXT(GUARDAR_EN_LA_PREGUNTA_NO_ABRE_LA));
            else if (!gen_puede_salir(P_UTILIDADES) || D_GEN.abierto) ok = mal_ut(d, n, TXT(TRAS_GUARDARLA_SIGUE_PREGUNTANDO));
        }
        cripto_borrar(c, sizeof(c));
    }
    if (D_GEN.abierto) dlg_cerrar(D_GEN);
    s_gen_escrita = false;
    ui_usb_prueba_mentira(false);
    if (ok) snprintf(d, n, TXT(ESCRIBE_LA_MISMA_DOS_VECES_SIN), k[0]);
    return ok;
}

// --- 4. Generador ----------------------------------------------------------------------------------------------
static bool ut_generador(char *d, size_t n)
{
    PanelGen &g = s_pg[0];
    OpcionesGen &o = opg();   // (las de la bóveda de prueba)
    OpcionesGen antes = o;
    char c[GEN_SALIDA_MAX];
    c[0] = 0;
    bool ok = true;
    o = OpcionesGen();
    o.largo = 24;
    o.simbolos = GEN_SIM_TODOS;
    o.sin_parecidos = 1;
    gen_pintar_opciones(g);
    if (!gen_generar(g)) {
        ok = mal_ut(d, n, TXT(NO_GENERA_TRNG));
    } else {
        snprintf(c, sizeof(c), "%s", txt(g.campo));
        bool hay[4] = {false, false, false, false};
        for (const char *q = c; *q; q++) {
            if (*q >= 'A' && *q <= 'Z') hay[0] = true;
            else if (*q >= 'a' && *q <= 'z') hay[1] = true;
            else if (*q >= '0' && *q <= '9') hay[2] = true;
            else hay[3] = true;
        }
        if (strlen(c) != 24 || !hay[0] || !hay[1] || !hay[2] || !hay[3])
            ok = mal_ut(d, n, TXT(LA_CONTRASENA_NO_TIENE_24));
        else if (strpbrk(c, NO_T("0Oo1lI")))
            ok = mal_ut(d, n, TXT(CON_SIN_PARECIDOS_SALE_UN_0_O_O));
        else if (!lv_textarea_get_password_mode(g.campo))
            ok = mal_ut(d, n, TXT(LA_CONTRASENA_GENERADA_NO_SALE));
        // «Guardar como contraseña nueva»: abre el editor con ella ya puesta.
        else if (!ui_bd_nueva_cuenta_con_clave(c, P_UT_GEN) || !ui_bd_prueba_campo_clave_es(c))
            ok = mal_ut(d, n, TXT(GUARDAR_COMO_CONTRASENA_NUEVA_NO));
        ui_bd_prueba_cerrar_editor();
    }
    // Los botones de los símbolos: «- _» y «Los míos» (con lo que se escribe: solo cuentan los signos).
    if (ok) {
        o.sin_parecidos = 0;
        lv_event_send(g.sim[GEN_SIM_GUIONES], LV_EVENT_CLICKED, nullptr);
        if (o.simbolos != GEN_SIM_GUIONES || !lv_obj_has_state(g.sim[GEN_SIM_GUIONES], LV_STATE_CHECKED) ||
            lv_obj_has_state(g.sim[GEN_SIM_TODOS], LV_STATE_CHECKED))
            ok = mal_ut(d, n, TXT(EL_BOTON_NO_QUEDA_MARCADO_O));
        else if (!gen_generar(g) || strspn(txt(g.campo), NO_T("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_")) != 24 ||
                 !strpbrk(txt(g.campo), "-_"))
            ok = mal_ut(d, n, TXT(CON_SALE_OTRO_SIMBOLO_O_NINGUNO));
    }
    if (ok) {
        // Varios signos ya guardados: al abrir el panel y al elegir «Los míos» siguen enteros.
        snprintf(o.mios, sizeof(o.mios), "%s", "#%&*");
        mios_al_campo(g.mios);   // (lo que hace al abrirse)
        lv_event_send(g.sim[GEN_SIM_MIOS], LV_EVENT_CLICKED, nullptr);
        if (strcmp(o.mios, "#%&*") != 0 || strcmp(txt(g.mios), "#%&*") != 0)
            ok = mal_ut(d, n, TXT(LOS_MIOS_SE_CORTA_AL_ABRIR_EL), o.mios);
    }
    if (ok) {
        poner_en_campo(g.mios, NO_T("a!?b 1"));
        lv_event_send(g.mios, LV_EVENT_READY, nullptr);   // Intro: se queda con los signos y genera otra
        const char *k = txt(g.campo);
        if (lv_obj_has_flag(lv_obj_get_parent(g.mios), LV_OBJ_FLAG_HIDDEN))
            ok = mal_ut(d, n, TXT(CON_LOS_MIOS_NO_SALE_EL_CAMPO));
        else if (strcmp(txt(g.mios), "!?") != 0 || strcmp(o.mios, "!?") != 0)
            ok = mal_ut(d, n, TXT(A_B_1_EN_LOS_MIOS_NO_SE_QUEDA_EN), txt(g.mios));
        else if (strspn(k, NO_T("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!?")) != 24 || !strpbrk(k, "!?"))
            ok = mal_ut(d, n, TXT(CON_LOS_MIOS_SALE_OTRO_SIMBOLO_O));
        else {
            poner_en_campo(g.mios, "abc");
            if (gen_generar(g) || txt(g.campo)[0] || !strstr(lv_label_get_text(g.info), TXT(LOS_MIOS)))
                ok = mal_ut(d, n, TXT(LOS_MIOS_SIN_SIGNOS_VALIDOS_NO_2));
        }
    }
    if (ok) {
        o.frase = 1;
        o.palabras = 6;
        o.sep = '-';
        o.mayus = 0;
        o.numero = 0;
        if (!gen_generar(g)) {
            ok = mal_ut(d, n, TXT(NO_GENERA_LA_FRASE));
        } else {
            int guiones = 0;
            for (const char *q = txt(g.campo); *q; q++) guiones += *q == '-';
            if (guiones != 5) ok = mal_ut(d, n, TXT(LA_FRASE_NO_TIENE_6_PALABRAS), guiones);
        }
    }
    if (ok) {   // «Fácil de recordar» (V3): el botón, sus opciones y lo que sale
        lv_event_send(g.modo[GEN_MODO_FACIL], LV_EVENT_CLICKED, nullptr);
        if (o.frase != GEN_MODO_FACIL || !lv_obj_has_state(g.modo[GEN_MODO_FACIL], LV_STATE_CHECKED) ||
            lv_obj_has_flag(g.op_facil, LV_OBJ_FLAG_HIDDEN) || !lv_obj_has_flag(g.op_clave, LV_OBJ_FLAG_HIDDEN) ||
            !lv_obj_has_flag(g.op_frase, LV_OBJ_FLAG_HIDDEN))
            ok = mal_ut(d, n, TXT(EL_BOTON_FACIL_DE_RECORDAR_NO_LA));
        else if (!gen_generar(g) || !gen_facil_valida(txt(g.campo)))
            ok = mal_ut(d, n, TXT(FACIL_DE_RECORDAR_NO_SALE_COMO));
    }
    cripto_borrar(c, sizeof(c));
    borrar_campo(g.campo);
    o = antes;
    mios_al_campo(g.mios);
    gen_pintar_opciones(g);
    if (ok) snprintf(d, n, TXT(N_24_CARACTERES_DE_4_TIPOS_OCULTA));
    return ok;
}

// --- 9. Dados y moneda -----------------------------------------------------------------------------------------
static bool ut_dados(char *d, size_t n)
{
    int dados0 = s_az_dados, caras0 = s_az_caras_i;
    char lineas0[5][96];
    memcpy(lineas0, s_az_lineas, sizeof(lineas0));
    bool ok = true;
    s_az_dados = 3;
    s_az_caras_i = 1;   // dados de 6
    if (!azar_tirar() || s_az_ultima_suma < 3 || s_az_ultima_suma > 18)
        ok = mal_ut(d, n, TXT(N_3_DADOS_DE_6_DAN), (unsigned long)s_az_ultima_suma);
    // 600 tiradas de un dado de 6: cada cara ~100 veces (entre 60 y 140: fallar por azar es casi imposible).
    uint32_t cuenta[6] = {0, 0, 0, 0, 0, 0}, caras = 0;
    for (int i = 0; ok && i < 600; i++) {
        uint32_t r = 0;
        if (!azar_dado(6, &r) || r < 1 || r > 6) ok = mal_ut(d, n, TXT(UN_DADO_DA), (unsigned long)r);
        else cuenta[r - 1]++;
    }
    for (int i = 0; ok && i < 6; i++)
        if (cuenta[i] < 60 || cuenta[i] > 140)
            ok = mal_ut(d, n, TXT(LA_CARA_SALE_VECES_DE_600), i + 1, (unsigned long)cuenta[i]);
    for (int i = 0; ok && i < 400; i++) {
        bool c = false;
        if (!azar_moneda(&c)) ok = mal_ut(d, n, TXT(LA_MONEDA_NO_RESPONDE));
        caras += c ? 1 : 0;
    }
    if (ok && (caras < 150 || caras > 250)) ok = mal_ut(d, n, TXT(LA_MONEDA_SALE_CARA_DE_400_VECES), (unsigned long)caras);
    azar_borrar();
    s_az_dados = dados0;
    s_az_caras_i = caras0;
    memcpy(s_az_lineas, lineas0, sizeof(lineas0));
    azar_pintar_conf();
    azar_pintar_hist();
    lv_obj_set_style_text_font(s_az_res, &font_reloj_56, 0);
    lv_label_set_text(s_az_res, "-");
    lv_label_set_text(s_az_suma, "");
    if (ok)
        snprintf(d, n, TXT(N_600_TIRADAS_MONEDA_CARAS_DE_400), (unsigned long)cuenta[0],
                 (unsigned long)cuenta[1], (unsigned long)cuenta[2], (unsigned long)cuenta[3], (unsigned long)cuenta[4],
                 (unsigned long)cuenta[5], (unsigned long)caras);
    return ok;
}

// --- 6. Temporizador y altavoz ---------------------------------------------------------------------------------
static bool ut_temporizador(char *d, size_t n)
{
    Temporizador antes = s_temp;   // si tenías uno en marcha, sigue después
    bool ok = true;
    temp_poner(s_temp, 1000);
    uint32_t t0 = millis();
    temp_iniciar(s_temp, t0);
    uint32_t salto = 0;
    while (millis() - t0 < 2500) {
        if (temp_comprobar(s_temp, millis())) {
            salto = millis() - t0;
            alarma_mostrar();
            break;
        }
        vTaskDelay(pdMS_TO_TICKS(5));
    }
    if (!salto) ok = mal_ut(d, n, TXT(EL_TEMPORIZADOR_DE_1_S_NO_AVISA));
    else if (salto < 950 || salto > 1300) ok = mal_ut(d, n, TXT(AVISA_A_LOS_MS_DEBERIA_A_LOS), (unsigned long)salto);
    else if (!alarma_visible()) ok = mal_ut(d, n, TXT(NO_SALE_EL_AVISO_EN_LA_PANTALLA));
    else if (!sonido_instalado()) ok = mal_ut(d, n, TXT(EL_ALTAVOZ_NO_RESPONDE_I2S));
    for (uint32_t t = millis(); ok && millis() - t < 300;) {   // que suene un poco
        sonido_loop();
        vTaskDelay(pdMS_TO_TICKS(5));
    }
    alarma_parar();
    if (ok && (alarma_visible() || s_temp.sonando || sonido_instalado()))
        ok = mal_ut(d, n, TXT(PARAR_NO_QUITA_EL_AVISO_O_EL));
    alarma_parar();
    s_temp = antes;
    if (ok) snprintf(d, n, TXT(AVISA_A_LOS_MS_CON_PITIDOS_PARAR), (unsigned long)salto);
    return ok;
}

// Un pitido corto, midiendo la RAM interna libre antes, mientras suena y después.
static bool pitido_medido(size_t *antes, size_t *sonando, size_t *despues)
{
    static const Tono P[] = {{880, 150}};
    *antes = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    if (!sonido_tocar(P, 1, 1)) return false;
    *sonando = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    uint32_t t0 = millis();
    while (sonido_instalado() && millis() - t0 < 2000) {
        sonido_loop();
        vTaskDelay(pdMS_TO_TICKS(5));
    }
    *despues = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    return !sonido_instalado();
}

// El sonido usa la RAM interna solo mientras suena y la suelta al callar (excepción de la regla de memoria).
static bool ut_altavoz(char *d, size_t n)
{
    if (s_temp.sonando) alarma_parar();
    size_t a1, s1, d1, a2, s2, d2;
    if (!pitido_medido(&a1, &s1, &d1)) return mal_ut(d, n, TXT(EL_ALTAVOZ_NO_RESPONDE_O_NO_SE));
    if (!pitido_medido(&a2, &s2, &d2)) return mal_ut(d, n, TXT(EL_SEGUNDO_PITIDO_FALLA));
    // La primera vez el sistema puede reservar algo para siempre (poco); después, nada.
    long fija = (long)a1 - (long)d1, fuga = (long)a2 - (long)d2;
    if (fija > 1024) return mal_ut(d, n, TXT(TRAS_EL_PRIMER_PITIDO_FALTAN_B), fija);
    if (fuga > 128) return mal_ut(d, n, TXT(CADA_PITIDO_SE_QUEDA_B_DE_RAM), fuga);
    snprintf(d, n, TXT(MIENTRAS_SUENA_USA_B_DE_RAM_2),
             (long)a2 - (long)s2, (unsigned)d2);
    return true;
}

// --- 7. Sol (con un GPS de mentira en Madrid, el 5 de diciembre de 2026) ---------------------------------------
static bool ut_sol(char *d, size_t n)
{
    gps_madrid();
    int y0 = s_so_y, m0 = s_so_m, d0 = s_so_d, l0 = s_so_lugar;
    bool ap0 = s_so_aprox;
    s_so_y = 2026;
    s_so_m = 12;
    s_so_d = 5;
    s_so_lugar = -1;
    s_so_aprox = false;
    sol_pintar();
    char r[160];
    snprintf(r, sizeof(r), "%s", lv_label_get_text(s_so_res));
    s_so_y = y0;
    s_so_m = m0;
    s_so_d = d0;
    s_so_lugar = l0;
    s_so_aprox = ap0;
    gps_simular(nullptr);
    for (char *q = r; *q; q++)
        if (*q == '\n') *q = ' ';
    // (Con la zona de España, la de siempre hasta la Fase 6; con otra, solo que salga algo.)
    const char *tz = getenv(NO_T("TZ"));
    bool madrid = tz && !strcmp(tz, NO_T("CET-1CEST,M3.5.0,M10.5.0/3"));
    if (madrid ? (!strstr(r, TXT(SALIDA_8_22)) || !strstr(r, TXT(PUESTA_17_48))) : !strstr(r, TXT(SALIDA)))
        return mal_ut(d, n, TXT(EN_MADRID_EL_5_12_2026_SALE), r);
    snprintf(d, n, TXT(MADRID_5_12_2026), r);
    return true;
}

// --- 8. Batería y microSD ---------------------------------------------------------------------------------------
static bool ut_bateria(char *d, size_t n)
{
    uint32_t mv = 0;
    if (!bateria_leer_mv(&mv)) return mal_ut(d, n, TXT(LA_LECTURA_NO_TIENE_SENTIDO_MV), (unsigned long)mv);
    if (mv < 2500 || mv > 4700) return mal_ut(d, n, TXT(LA_BATERIA_MARCA_MV_FUERA_DE_2_5), (unsigned long)mv);
    // El ADC y el TRNG no van a la vez: después de leer, el TRNG sigue funcionando.
    uint8_t b[32];
    bool ok = trng_llenar(b, sizeof(b));
    cripto_borrar(b, sizeof(b));
    if (!ok) return mal_ut(d, n, TXT(TRAS_LEER_LA_BATERIA_EL_TRNG_NO));
    // (V9) Con el cerrojo del TRNG tomado, la batería espera: nunca leen a la vez.
    volatile uint32_t leida_ms = 0;   // (en la pila: se espera a que el trabajo acabe antes de salir)
    cripto_adc_tomar();
    uint32_t tk = cripto_lanzar_n([](void *a) {
        uint32_t c = 0;
        bateria_leer_crudo(&c);
        *(volatile uint32_t *)a = millis() | 1u;
    }, (void *)&leida_ms);
    if (!tk) {
        cripto_adc_soltar();
        return mal_ut(d, n, TXT(BAT_P_TAREA_OCUPADA));
    }
    delay(300);
    bool antes = leida_ms != 0;
    uint32_t suelto = millis();
    cripto_adc_soltar();
    while (!cripto_terminado(tk)) delay(10);   // (leer son unos milisegundos)
    if (antes || !leida_ms || leida_ms < suelto) return mal_ut(d, n, TXT(BAT_P_A_LA_VEZ_TRNG));
    char v[16];
    con_coma(mv / 1000.0, 2, v, sizeof(v));
    snprintf(d, n, TXT(V_EL_TRNG_SIGUE_BIEN_DESPUES), v, bateria_porcentaje(mv));
    return true;
}

static bool ut_sd(char *d, size_t n)
{
    uint64_t total = 0, usado = 0;
    if (!storage_sd_espacio(&total, &usado)) return mal_ut(d, n, TXT(NO_SE_PUEDE_LEER_EL_ESPACIO_DE));
    if (total < 64ull * 1024 * 1024 || total > 2048ull * 1024 * 1024 * 1024 || usado > total)
        return mal_ut(d, n, TXT(LOS_NUMEROS_NO_TIENEN_SENTIDO_DE), (unsigned long long)usado,
                      (unsigned long long)total);
    char a[24], b[24];
    texto_tamano(total, a, sizeof(a));
    texto_tamano(total - usado, b, sizeof(b));
    snprintf(d, n, TXT(EN_TOTAL_LIBRES), a, b);
    return true;
}

// =====================================================================================================
// «Utilidades sin bloqueo» en el aparato (V7, Diagnóstico → «Utilidades sin bloqueo» y «Probarlo todo»). Se simula la
// bóveda cerrada por detrás (las Utilidades no ven lo guardado) sin cerrar nada, sin cambiar de pantalla y sin
// escribir en la tarjeta. Datos FALSOS; el ordenador, siempre el de mentira.
// =====================================================================================================
static const char SB_FALSA[] = NO_T("Falsa.Prueba.Cerrada.42");

// Lo de verdad que pudiera haber (una contraseña oculta), apartado mientras dura la prueba.
static void sb_apartar()
{
    if (!uc() || s_uc->aparte_estado != GO_NADA || s_uc->gen_estado == GO_NADA) return;
    memcpy(s_uc->aparte, s_uc->gen, sizeof(s_uc->aparte));
    s_uc->aparte_estado = s_uc->gen_estado;
    s_uc->aparte_escrita = s_uc->gen_escrita;
    gen_olvidar_oculta();
}

void ui_util_sb_prueba_limpiar()
{
    ui_auth_prueba_cerrada(false);
    ui_usb_prueba_mentira(false);
    calc_olvidar_memoria();
    if (s_pg[0].campo) borrar_campo(s_pg[0].campo);
    if (s_gu) s_gen_escrita = false;
    gen_olvidar_oculta();
    if (s_uc && s_uc->aparte_estado != GO_NADA) {   // vuelve la de verdad
        memcpy(s_uc->gen, s_uc->aparte, sizeof(s_uc->gen));
        s_uc->gen_estado = s_uc->aparte_estado;
        s_uc->gen_escrita = s_uc->aparte_escrita;
        cripto_borrar(s_uc->aparte, sizeof(s_uc->aparte));
        s_uc->aparte_estado = GO_NADA;
        s_uc->aparte_escrita = false;
    }
    gen_pintar_oculta();
    entrada_tomar_accion();
}

// 1. Calculadora: con la bóveda cerrada, la cuenta va al historial de memoria (nunca a la bóveda) y se borra al salir.
static bool sb_calc(char *d, size_t n)
{
    if (!s_ca_campo || !uc()) return mal_ut(d, n, TXT(NO_HAY_MEMORIA_PSRAM_PARA_EL));
    BaseDatos *bd = ui_bd_datos();
    size_t antes = bd ? bd->calc.size() : 0;
    bool sin_guardar = s_ca_sin_guardar;
    char ans[sizeof(s_ca_ans)];
    memcpy(ans, s_ca_ans, sizeof(ans));
    ui_auth_prueba_cerrada(true);
    bool ok = true;
    if (ui_bd_datos()) ok = mal_ut(d, n, "%s", TXT(SB_P_VE_LA_BOVEDA));
    if (ok) {
        poner_en_campo(s_ca_campo, "40+2");
        calc_igual();
        if (s_uc->calc.size() != 1 || strcmp(s_uc->calc.back().res.c(), "42") || s_ca_sin_guardar != sin_guardar)
            ok = mal_ut(d, n, TXT(SB_P_CALC_NO_A_MEMORIA), (unsigned)s_uc->calc.size());
    }
    if (ok) {
        al_ocultar_calc();   // salir de la calculadora
        if (!s_uc->calc.empty()) ok = mal_ut(d, n, "%s", TXT(SB_P_CALC_NO_SE_BORRA));
    }
    ui_auth_prueba_cerrada(false);
    bd = ui_bd_datos();
    if (ok && (bd ? bd->calc.size() : 0) != antes) ok = mal_ut(d, n, "%s", TXT(SB_P_CALC_A_LA_BOVEDA));
    calc_limpiar();
    calc_olvidar_memoria();
    memcpy(s_ca_ans, ans, sizeof(ans));
    cripto_borrar(ans, sizeof(ans));
    calc_pintar_hist();
    if (ok) snprintf(d, n, "%s", TXT(SB_P_CALC_BIEN_EQUIPO));
    return ok;
}

// 2. Generador: la contraseña de antes queda oculta (fuera del campo) con la bóveda cerrada y vuelve, la misma, al
//    abrirla; «Ver la de antes» solo se ve mientras está cerrada.
static bool sb_gen_oculta(char *d, size_t n)
{
    PanelGen &g = s_pg[0];
    if (!g.campo || !s_gu || !uc()) return mal_ut(d, n, TXT(NO_HAY_MEMORIA_PSRAM_PARA_EL));
    sb_apartar();
    poner_en_campo(g.campo, SB_FALSA);
    s_gen_escrita = true;
    ui_auth_prueba_cerrada(true);
    ui_util_al_cerrar_detras();   // lo que se hace al cerrarse
    borrar_campo(g.campo);        // (y las pantallas se rehacen)
    s_gen_escrita = false;
    al_mostrar_gen();
    bool ok = true;
    bool boton = !lv_obj_has_flag(s_gu->ver_oculta, LV_OBJ_FLAG_HIDDEN);
    if (!en_blanco(txt(g.campo)) || !gen_hay_oculta() || !s_uc->gen_escrita || !boton)
        ok = mal_ut(d, n, "%s", TXT(SB_P_GEN_NO_OCULTA));
    ui_auth_prueba_cerrada(false);   // como al escribir la contraseña
    if (ok && !ui_bd_datos()) ok = mal_ut(d, n, "%s", ui_bd_por_que_no());
    if (ok) {
        al_mostrar_gen();
        boton = !lv_obj_has_flag(s_gu->ver_oculta, LV_OBJ_FLAG_HIDDEN);
        if (strcmp(txt(g.campo), SB_FALSA) || gen_hay_oculta() || !s_gen_escrita || boton)
            ok = mal_ut(d, n, "%s", TXT(SB_P_GEN_NO_VUELVE));
    }
    ui_util_sb_prueba_limpiar();
    if (ok) snprintf(d, n, "%s", TXT(SB_P_GEN_OCULTA_BIEN));
    return ok;
}

// 3. Generador: con la bóveda cerrada, se genera y se escribe por USB (al ordenador de mentira), sin Intro.
static bool sb_gen_usb(char *d, size_t n)
{
    PanelGen &g = s_pg[0];
    if (!g.campo || !s_gu || !uc()) return mal_ut(d, n, TXT(NO_HAY_MEMORIA_PSRAM_PARA_EL));
    sb_apartar();
    ui_auth_prueba_cerrada(true);
    bool ok = true;
    char c[GEN_SALIDA_MAX];
    c[0] = 0;
    if (!ui_usb_prueba_mentira(true)) ok = mal_ut(d, n, TXT(NO_HAY_MEMORIA_PSRAM_PARA_EL));
    else if (!gen_generar(g)) ok = mal_ut(d, n, "%s", TXT(NO_GENERA_TRNG));
    if (ok) {
        snprintf(c, sizeof(c), "%s", txt(g.campo));
        lv_event_send(s_gen_usb, LV_EVENT_CLICKED, nullptr);
        int pos = -1;
        uint8_t tabs = 0;
        bool intro = false;
        unsigned k = 0;
        if (ui_usb_activo() && ui_usb_prueba_terminar(15000)) k = ui_usb_prueba_recibido(&pos, &tabs, &intro);
        if (k != strlen(c) || intro || tabs) ok = mal_ut(d, n, TXT(SB_P_GEN_USB_MAL), k, (unsigned)strlen(c));
        else if (!s_gen_escrita || gen_puede_salir(P_UTILIDADES) || !D_GEN.abierto)
            ok = mal_ut(d, n, "%s", TXT(AL_SALIR_NO_PREGUNTA_SI_GUARDARLA));
        if (D_GEN.abierto) dlg_cerrar(D_GEN);
    }
    cripto_borrar(c, sizeof(c));
    ui_util_sb_prueba_limpiar();
    if (ok) snprintf(d, n, "%s", TXT(SB_P_GEN_USB_BIEN));
    return ok;
}

// 4. La pantalla de la contraseña: «Volver a Utilidades» y «Bloquear del todo», solo con la bóveda cerrada por detrás.
static bool sb_login(char *d, size_t n)
{
    bool v = true, b = true;
    if (!ui_auth_prueba_login(false, &v, &b) || v || b) return mal_ut(d, n, "%s", TXT(SB_P_LOGIN_SIN_CERRAR));
    if (!ui_auth_prueba_login(true, &v, &b) || !v || !b) return mal_ut(d, n, "%s", TXT(SB_P_LOGIN_CERRADA_MAL));
    snprintf(d, n, "%s", TXT(SB_P_LOGIN_BIEN));
    return true;
}

const Prueba PRUEBAS_SB_EQUIPO[] = {
    {TX_SB_P_E_CALC, 0, sb_calc},
    {TX_SB_P_E_GEN_OCULTA, 0, sb_gen_oculta},
    {TX_SB_P_E_GEN_USB, 0, sb_gen_usb},
    {TX_SB_P_E_LOGIN, 0, sb_login},
    {TX_SB_P_E_TR, 0, ui_tr_prueba_cerrar_detras},
};
const size_t N_PRUEBAS_SB_EQUIPO = sizeof(PRUEBAS_SB_EQUIPO) / sizeof(PRUEBAS_SB_EQUIPO[0]);

const Prueba PRUEBAS_UTIL_EQUIPO[] = {
    {TX_APARTAR_TUS_DATOS_Y_PREPARAR_LA, PR_CRITICA, ut_preparar},
    {TX_CALCULADORA_2_3_4_1_0_SIN_30, 0, en_prueba_ut<ut_calc>},
    {TX_CALCULADORA_ATAJOS_DEL_TECLADO, 0, en_prueba_ut<ut_calc_atajos>},
    {TX_CALCULADORA_HISTORIAL_CIFRADO, 0, en_prueba_ut<ut_calc_historial>},
    {TX_CALENDARIO_DICIEMBRE_DE_2026_Y, 0, en_prueba_ut<ut_calendario>},
    {TX_NOTA_DEL_DIA_GUARDAR_RELEER_Y, 0, en_prueba_ut<ut_nota_dia>},
    {TX_NOTA_DEL_DIA_BLOQUEO_A_MITAD_DE, 0, en_prueba_ut<ut_bloqueo_dia>},
    {TX_LUGAR_CON_GPS_DE_MENTIRA_505_KM, 0, en_prueba_ut<ut_lugar>},
    {TX_CODIGO_DE_VERIFICACION_RFC_6238, 0, en_prueba_ut<ut_totp>},
    {TX_GENERADOR_CONTRASENA_SIMBOLOS, 0, en_prueba_ut<ut_generador>},
    {TX_GENERADOR_ESCRIBIR_POR_USB_Y, 0, en_prueba_ut<ut_gen_usb>},
    {TX_DADOS_Y_MONEDA_SIN_TRAMPAS, 0, en_prueba_ut<ut_dados>},
    {TX_TEMPORIZADOR_DE_1_S_AVISO_Y, 0, en_prueba_ut<ut_temporizador>},
    {TX_ALTAVOZ_SUELTA_LA_RAM_INTERNA_AL, 0, en_prueba_ut<ut_altavoz>},
    {TX_SOL_MADRID_EL_5_DE_DICIEMBRE, 0, en_prueba_ut<ut_sol>},
    {TX_BATERIA_SIN_ESTORBAR_AL_TRNG, 0, en_prueba_ut<ut_bateria>},
    {TX_ESPACIO_DE_LA_MICROSD, 0, en_prueba_ut<ut_sd>},
    {TX_DEVOLVER_TUS_DATOS_Y_BORRAR_LA, PR_SIEMPRE, ut_devolver},
};
const size_t N_PRUEBAS_UTIL_EQUIPO = sizeof(PRUEBAS_UTIL_EQUIPO) / sizeof(PRUEBAS_UTIL_EQUIPO[0]);
