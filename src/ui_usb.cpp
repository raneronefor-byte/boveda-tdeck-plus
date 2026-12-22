// ui_usb.cpp — Escribir por USB como un teclado (V3 = 0.7.12).
//  - La capa de encima (lv_layer_top): el aviso de los signos dudosos (con el teclado español, «~ ^ ` ´ ¨» pueden
//    salir distintos según el ordenador), la cuenta atrás de 3 s y «Escribiendo…». Cualquier tecla, la bola,
//    tocar la pantalla, Atrás, bloquear o quitar el cable la cancelan. Nunca pulsa Intro.
//  - Los botones de escribir (en gris sin ordenador, en color con él) y el icono USB de la cabecera.
//  - Configuración → Teclado USB: distribución (español / inglés EE. UU.), velocidad (normal / lenta) y «Escribir
//    un texto de prueba» (un texto fijo: nunca datos de la bóveda). Se guarda en la NVS (clave «usb»).
//  - Diagnóstico → Teclado USB (y «Probarlo todo»): que el T-Deck solo se presenta como teclado y la escritura con
//    un «ordenador de mentira». Las pruebas nunca escriben en el ordenador de verdad.
// Lo que se va a escribir (el plan de teclas, teclado_usb.cpp) va en la PSRAM y se borra al acabar o al cancelar.
// Sin RAM interna nueva: aquí solo hay unos punteros; lo grande (el plan, el ordenador de mentira) va a la PSRAM.
#include <Arduino.h>
#include <esp_heap_caps.h>
#include <lvgl.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "ajustes.h"
#include "auth.h"
#include "autoprueba.h"
#include "crypto.h"
#include "diag.h"
#include "entrada.h"
#include "errores.h"
#include "iconos.h"
#include "memoria.h"
#include "soc/soc_memory_types.h"
#include "teclado_usb.h"
#include "textos.h"
#include "ui_interno.h"
#include "usb_hid_esp.h"
#include "utf8.h"

LV_FONT_DECLARE(font_reloj_56);
LV_FONT_DECLARE(font_iconos_26);

#define C_BOTON_USB lv_color_hex(0x00838F)    // turquesa oscuro: los botones de escribir, con ordenador
#define C_APAGADO   lv_color_hex(0x4A5568)    // el icono USB sin ordenador
static const uint32_t GRACIA_MS = 500;        // al empezar, la actividad no cuenta (soltar la tecla o el dedo)

enum ModoCapa : uint8_t { CAPA_CERRADA = 0, CAPA_PREGUNTA, CAPA_ESCRIBIENDO };

static const SalidaUsb *s_sal = nullptr;   // el «ordenador»: nullptr = el de verdad; las pruebas ponen uno de mentira
static EscritorUsb s_esc;
static PlanUsb s_plan;                      // preparado: espera «Escribir igual» (signos dudosos) o la cuenta atrás
static ModoCapa s_modo = CAPA_CERRADA;
static void (*s_fin)(ResUsb, const char *) = nullptr;
static uint32_t s_t_cuenta = 0;             // empezó la cuenta atrás
static uint32_t s_act = 0;                  // la última actividad vista (teclas, bola, toques)
static bool s_prueba_bloqueada = false;     // (pruebas) como si la bóveda estuviera bloqueada
static uint8_t s_pintado_seg = 0xFF;
static EstadoEsc s_pintado_est = ESC_PARADO;

static lv_obj_t *s_capa = nullptr, *s_cap_titulo, *s_cap_num, *s_cap_txt, *s_cap_si, *s_cap_no;
static lv_group_t *s_cap_grp = nullptr;
static lv_group_t *s_grp_antes = nullptr;   // el grupo del teclado antes de abrir la capa
static PantallaId s_pant_antes = P_INICIO;

#define MAX_BOTONES 24
static lv_obj_t *s_botones[MAX_BOTONES];
static uint8_t s_n_botones = 0;
static lv_obj_t *s_iconos[MAX_BOTONES / 2];
static uint8_t s_n_iconos = 0;
static int8_t s_pintado = -1;               // cómo se pintaron (1 = con ordenador; -1 = aún no)
static uint32_t s_t_pintar = 0;

static lv_obj_t *s_aj_estado = nullptr, *s_aj_dist, *s_aj_vel, *s_aj_info;

static const char *texto_dudoso()
{
    return TXT(LLEVA_UN_SIGNO_QUE_CON_EL);
}

// Textos fijos de «Escribir un texto de prueba» (nunca datos de la bóveda): tu_texto_prueba(), en teclado_usb.cpp
// (la prueba de la Pi comprueba que salen exactos en Windows, en Linux y en Android).
#define TXT_PRUEBA_ES tu_texto_prueba(DIST_ES)
#define TXT_PRUEBA_US tu_texto_prueba(DIST_US)

static const SalidaUsb &salida() { return s_sal ? *s_sal : usb_hid_salida(); }

// Escribir un .txt (6.5): el texto y por dónde va, en la PSRAM (sin RAM interna nueva). El puntero va en el dato
// de usuario de la capa (no se usaba); nullptr = se está escribiendo una contraseña (o nada).
struct TxtUsb {
    char *txt;            // copia del texto (PSRAM; se borra al soltarla)
    size_t n, pos;        // bytes, y el siguiente que se pasa al plan
    uint32_t teclas;      // las que hay que pulsar en total
    uint32_t planeadas;   // las que ya se han pasado al plan
    uint32_t lineas;
    uint32_t saltados;    // caracteres que no salen con la distribución: se saltan («Escribir el resto»)
    uint32_t cambiados;   // «Escribir con parecidos»: los que se cambian por uno parecido que sí sale
    bool parecidos;       // escribir con parecidos (si no, se saltan)
    uint32_t t_marca;     // la última vez que escribir contó como uso para el bloqueo automático
    DistUsb dist;
    uint8_t pct;          // el progreso pintado (255 = aún no)
};
static TxtUsb *txt_usb() { return s_capa ? (TxtUsb *)lv_obj_get_user_data(s_capa) : nullptr; }
static void txt_soltar()
{
    TxtUsb *x = txt_usb();
    if (!x) return;
    lv_obj_set_user_data(s_capa, nullptr);
    mem_liberar(x->txt);   // (se borra al soltarlo)
    mem_liberar(x);
}
// "12 min" o "40 s" (lo que tardará o lo que queda).
static void txt_duracion(uint32_t ms, char *b, size_t n)
{
    uint32_t s = (ms + 999u) / 1000u;
    if (s >= 90) snprintf(b, n, TXT(TIEMPO_UNOS_MIN), (unsigned)((s + 59u) / 60u));
    else snprintf(b, n, TXT(TIEMPO_UNOS_S), (unsigned)(s ? s : 1));
}

bool ui_usb_conectado()
{
    const SalidaUsb &s = salida();
    return s.conectado(s.ctx);
}

// Con la bóveda bloqueada no se escribe nada. Con ella cerrada por detrás (V7), sí: solo se puede estar en
// Utilidades, y lo único que escribe allí es el Generador (lo que se acaba de generar).
static bool bloqueada()
{
    if (s_prueba_bloqueada) return true;
    if (!auth_sesion_abierta() && ui_auth_cerrada_detras()) return false;
    return !auth_sesion_abierta() || auth_dek() == nullptr;
}

bool ui_usb_activo() { return s_modo != CAPA_CERRADA; }

// --- Botones e icono: en gris sin ordenador, en color con él -----------------------------------------------
static void pintar_boton(lv_obj_t *b, bool con)
{
    lv_obj_set_style_bg_color(b, con ? C_BOTON_USB : C_TARJETA, 0);
    lv_obj_t *l = lv_obj_get_child(b, 0);
    if (l) lv_obj_set_style_text_color(l, con ? C_TEXTO : C_TEXTO2, 0);
}

static void pintar_icono(lv_obj_t *i, bool con) { lv_obj_set_style_text_color(i, con ? C_TURQUESA : C_APAGADO, 0); }

static void pintar_estado_aj(bool con)
{
    if (!s_aj_estado) return;
    lv_obj_set_style_text_color(s_aj_estado, con ? C_VERDE : C_TEXTO2, 0);
    lv_label_set_text(s_aj_estado, con ? TXT(ORDENADOR_CONECTADO) : TXT(SIN_ORDENADOR_CONECTADO));
}

static void pintar_todo(bool con)
{
    s_pintado = con ? 1 : 0;
    for (uint8_t i = 0; i < s_n_botones; i++) pintar_boton(s_botones[i], con);
    for (uint8_t i = 0; i < s_n_iconos; i++) pintar_icono(s_iconos[i], con);
    pintar_estado_aj(con);
}

static void quitar_de(lv_obj_t **lista, uint8_t &n, lv_obj_t *o)
{
    for (uint8_t i = 0; i < n; i++) {
        if (lista[i] != o) continue;
        lista[i] = lista[--n];
        return;
    }
}

static void boton_borrado_cb(lv_event_t *e) { quitar_de(s_botones, s_n_botones, lv_event_get_target(e)); }
static void icono_borrado_cb(lv_event_t *e) { quitar_de(s_iconos, s_n_iconos, lv_event_get_target(e)); }

void ui_usb_boton(lv_obj_t *b)
{
    if (!b || s_n_botones >= MAX_BOTONES) return;
    s_botones[s_n_botones++] = b;
    lv_obj_add_event_cb(b, boton_borrado_cb, LV_EVENT_DELETE, nullptr);
    pintar_boton(b, s_pintado == 1);
}

void ui_usb_icono_cabecera(lv_obj_t *titulo)
{
    if (!titulo || s_n_iconos >= MAX_BOTONES / 2) return;
    lv_obj_set_width(titulo, lv_obj_get_style_width(titulo, LV_PART_MAIN) - 34);   // sitio para el icono
    lv_obj_t *i = lv_label_create(lv_obj_get_parent(titulo));
    lv_obj_set_style_text_font(i, &font_iconos_26, 0);
    lv_label_set_text(i, ICO_USB);
    lv_obj_align(i, LV_ALIGN_RIGHT_MID, -8 - ui_bateria_ancho(), 0);   // (V9) a la izquierda de la batería
    s_iconos[s_n_iconos++] = i;
    lv_obj_add_event_cb(i, icono_borrado_cb, LV_EVENT_DELETE, nullptr);
    pintar_icono(i, s_pintado == 1);
}

// --- La capa: aviso, cuenta atrás y «Escribiendo…» ------------------------------------------------------
// El texto va en una caja que se desplaza: s_cap_txt es su primer párrafo y la caja, su padre (sin otra variable
// fija: la RAM interna no crece). Los demás párrafos del aviso se crean al preguntar (en la memoria de LVGL, en la
// PSRAM) y se quitan al acabar.
static lv_obj_t *caja_aviso() { return lv_obj_get_parent(s_cap_txt); }
// «Atrás», arriba a la izquierda (primer hijo de la barra del título).
static lv_obj_t *boton_atras_capa() { return lv_obj_get_child(lv_obj_get_parent(s_cap_titulo), 0); }
// «Escribir con parecidos»: dentro de su marco, primer hijo del pie (el pie es el padre de la fila de botones).
static lv_obj_t *boton_parecidos()
{
    lv_obj_t *pie = lv_obj_get_parent(lv_obj_get_parent(s_cap_si));
    return lv_obj_get_child(lv_obj_get_child(pie, 0), 0);
}
static void mostrar_parecidos(bool si)
{
    lv_obj_t *fp = lv_obj_get_parent(boton_parecidos());
    if (si) lv_obj_clear_flag(fp, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(fp, LV_OBJ_FLAG_HIDDEN);
}

// Al llegar el foco a un párrafo, la caja lo lleva a la vista. Si no cabe entero, se ve desde su principio al bajar
// y desde su final al subir (LVGL haría lo contrario y se saltaría lo que aún no se ha leído); luego S/W y la bola
// lo recorren a trozos (entrada.cpp, desplazar_parrafo).
static void parrafo_a_la_vista(lv_obj_t *l)
{
    lv_obj_t *c = lv_obj_get_parent(l);
    lv_obj_update_layout(c);
    lv_area_t a, v;
    lv_obj_get_coords(l, &a);
    lv_obj_get_coords(c, &v);
    v.y1 += lv_obj_get_style_pad_top(c, LV_PART_MAIN);
    v.y2 -= lv_obj_get_style_pad_bottom(c, LV_PART_MAIN);
    if (lv_area_get_height(&a) <= lv_area_get_height(&v)) {
        lv_obj_scroll_to_view(l, LV_ANIM_OFF);
        return;
    }
    if (a.y1 > v.y1) lv_obj_scroll_by_bounded(c, 0, v.y1 - a.y1, LV_ANIM_OFF);        // viene de arriba
    else if (a.y2 < v.y2) lv_obj_scroll_by_bounded(c, 0, v.y2 - a.y2, LV_ANIM_OFF);   // viene de abajo
}

static void parrafo_foco_cb(lv_event_t *e) { parrafo_a_la_vista(lv_event_get_target(e)); }

// Cada párrafo del aviso: con su marco de foco y llevándose él solo a la vista (parrafo_a_la_vista).
static void preparar_parrafo(lv_obj_t *l)
{
    lv_obj_add_style(l, &st_fila_foco, LV_STATE_FOCUS_KEY);
    lv_obj_clear_flag(l, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
    lv_obj_add_event_cb(l, parrafo_foco_cb, LV_EVENT_FOCUSED, nullptr);
}

static void aviso_quitar_parrafos()
{
    lv_obj_t *c = caja_aviso();
    while (lv_obj_get_child_cnt(c) > 1) lv_obj_del(lv_obj_get_child(c, -1));
    mostrar_parecidos(false);
    lv_obj_set_style_text_align(s_cap_txt, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_scroll_to_y(c, 0, LV_ANIM_OFF);
}

// Con algún párrafo del aviso que lleve «s».
static bool aviso_tiene(const char *s)
{
    lv_obj_t *c = caja_aviso();
    for (uint32_t i = 0; i < lv_obj_get_child_cnt(c); i++)
        if (strstr(lv_label_get_text(lv_obj_get_child(c, (int32_t)i)), s)) return true;
    return false;
}

// La pregunta: un párrafo por cada línea de t (se cambia: cada «\n» pasa a 0). Los párrafos entran en el grupo
// antes que los botones: la bola y W/S los recorren y la caja se desplaza sola hasta el que tiene el foco. Los
// botones quedan siempre abajo, a la vista. El foco empieza en «Cancelar» y el texto, arriba del todo.
// En el grupo, por orden: «Atrás», los párrafos, «Escribir con parecidos» (si 'parecidos') y los dos de abajo.
static void capa_pregunta(char *t, bool parecidos = false)
{
    aviso_quitar_parrafos();
    s_modo = CAPA_PREGUNTA;
    lv_obj_add_flag(s_cap_num, LV_OBJ_FLAG_HIDDEN);
    lv_group_remove_all_objs(s_cap_grp);
    lv_group_add_obj(s_cap_grp, boton_atras_capa());
    lv_obj_t *c = caja_aviso();
    bool primero = true;
    for (char *p = t; p && *p;) {
        char *fin = strchr(p, '\n');
        if (fin) *fin = 0;
        if (*p) {
            lv_obj_t *l = s_cap_txt;
            if (primero) {
                lv_label_set_text(l, p);
                primero = false;
            } else {
                l = parrafo(c, T_NORMAL, C_TEXTO, p);
                preparar_parrafo(l);
            }
            lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_LEFT, 0);   // (párrafos largos: se leen mejor)
            lv_obj_set_style_pad_hor(l, 4, 0);
            lv_group_add_obj(s_cap_grp, l);
        }
        p = fin ? fin + 1 : nullptr;
    }
    if (primero) lv_label_set_text(s_cap_txt, "");
    if (parecidos) {
        mostrar_parecidos(true);
        lv_group_add_obj(s_cap_grp, boton_parecidos());
    }
    lv_obj_clear_flag(s_cap_si, LV_OBJ_FLAG_HIDDEN);
    lv_group_add_obj(s_cap_grp, s_cap_si);
    lv_group_add_obj(s_cap_grp, s_cap_no);
    lv_group_focus_obj(s_cap_no);   // («Escribir…» hay que elegirlo)
    lv_obj_update_layout(s_capa);
    lv_obj_scroll_to_y(c, 0, LV_ANIM_OFF);
}

static void capa_abrir()
{
    if (s_modo == CAPA_CERRADA) {
        tp_cerrar();   // el teclado en pantalla no puede quedar encima ni escribir debajo
        s_grp_antes = entrada_grupo();
        s_pant_antes = pantalla_actual();
    }
    lv_obj_clear_flag(s_capa, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(s_capa);   // encima de todo (también de los avisos Mayús/Alt/Sym)
    aviso_quitar_parrafos();
    entrada_set_grupo(s_cap_grp);     // las teclas van a la capa: nada se escribe en los campos de debajo
}

static void capa_cerrar()
{
    if (s_modo == CAPA_CERRADA) return;
    s_modo = CAPA_CERRADA;
    lv_obj_add_flag(s_capa, LV_OBJ_FLAG_HIDDEN);
    lv_group_remove_all_objs(s_cap_grp);
    aviso_quitar_parrafos();
    // El teclado vuelve a donde estaba (o a la pantalla de ahora, si cambió mientras tanto).
    if (entrada_grupo() == s_cap_grp)
        entrada_set_grupo(pantalla_actual() == s_pant_antes && s_grp_antes ? s_grp_antes : pantalla(pantalla_actual()).grp);
    s_grp_antes = nullptr;
}

static void capa_botones(bool pregunta)
{
    lv_group_remove_all_objs(s_cap_grp);
    if (pregunta) {
        lv_obj_clear_flag(s_cap_si, LV_OBJ_FLAG_HIDDEN);
        lv_group_add_obj(s_cap_grp, s_cap_si);
    } else {
        lv_obj_add_flag(s_cap_si, LV_OBJ_FLAG_HIDDEN);
    }
    lv_group_add_obj(s_cap_grp, s_cap_no);
    lv_group_focus_obj(s_cap_no);   // (en el aviso, «Cancelar» primero: «Escribir igual» hay que elegirlo)
}

static void pintar_capa_txt(TxtUsb *x, uint32_t ahora)
{
    if (s_esc.estado == ESC_CUENTA) {
        int32_t falta = (int32_t)(s_esc.t0 + TU_CUENTA_MS - ahora);   // (t0 se adelantó: la cuenta es de 5 s)
        uint8_t seg = falta <= 0 ? 1 : (uint8_t)((falta + 999) / 1000);
        if (seg == s_pintado_seg && s_esc.estado == s_pintado_est) return;
        s_pintado_seg = seg;
        s_pintado_est = s_esc.estado;
        char t[4], d[24], a[300];
        snprintf(t, sizeof(t), "%u", (unsigned)seg);
        lv_label_set_text(s_cap_num, t);
        lv_obj_clear_flag(s_cap_num, LV_OBJ_FLAG_HIDDEN);
        txt_duracion(tu_txt_ms(x->teclas, (VelUsb)ajustes_usb_vel(), ajustes_usb_natural()), d, sizeof(d));
        snprintf(a, sizeof(a), TXT(AVISO_EDITOR_TXT_TARDARA), d);
        lv_label_set_text(s_cap_txt, a);
        return;
    }
    uint32_t hechas = x->planeadas - (s_esc.plan.n > s_esc.i ? s_esc.plan.n - s_esc.i : 0);
    uint8_t pct = x->teclas ? (uint8_t)((uint64_t)hechas * 100 / x->teclas) : 100;
    if (pct > 100) pct = 100;
    if (pct == x->pct && s_esc.estado == s_pintado_est) return;
    x->pct = pct;
    s_pintado_est = s_esc.estado;
    lv_obj_add_flag(s_cap_num, LV_OBJ_FLAG_HIDDEN);
    if (s_esc.estado != ESC_ESCRIBIENDO) {
        lv_label_set_text(s_cap_txt, s_esc.estado == ESC_BLOQ_QUITAR ? TXT(QUITANDO_EL_BLOQ_MAYUS_DEL)
                                                                      : TXT(VOLVIENDO_A_PONER_EL_BLOQ_MAYUS));
        return;
    }
    char d[24], a[200];
    uint32_t quedan = x->teclas > hechas ? x->teclas - hechas : 0;
    txt_duracion(tu_txt_ms(quedan, (VelUsb)ajustes_usb_vel(), ajustes_usb_natural()), d, sizeof(d));
    snprintf(a, sizeof(a), TXT(ESCRIBIENDO_EL_ARCHIVO_PCT), (unsigned)pct, d);
    lv_label_set_text(s_cap_txt, a);
}

static void pintar_capa(uint32_t ahora)
{
    if (TxtUsb *x = txt_usb()) {
        pintar_capa_txt(x, ahora);
        return;
    }
    uint8_t seg = tu_segundos(s_esc, ahora);
    if (seg == s_pintado_seg && s_esc.estado == s_pintado_est) return;
    s_pintado_seg = seg;
    s_pintado_est = s_esc.estado;
    if (s_esc.estado == ESC_CUENTA) {
        char t[4];
        snprintf(t, sizeof(t), "%u", (unsigned)(seg ? seg : 1));
        lv_label_set_text(s_cap_num, t);
        lv_obj_clear_flag(s_cap_num, LV_OBJ_FLAG_HIDDEN);
        lv_label_set_text(s_cap_txt, TXT(PON_EL_CURSOR_EN_EL_CAMPO_DEL));
        return;
    }
    lv_obj_add_flag(s_cap_num, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(s_cap_txt, s_esc.estado == ESC_BLOQ_QUITAR ? TXT(QUITANDO_EL_BLOQ_MAYUS_DEL)
                                 : s_esc.estado == ESC_BLOQ_PONER ? TXT(VOLVIENDO_A_PONER_EL_BLOQ_MAYUS)
                                                                  : TXT(ESCRIBIENDO_NO_TOQUES_EL_T_DECK));
}

static void avisar(ResUsb r, const char *t)
{
    void (*f)(ResUsb, const char *) = s_fin;
    s_fin = nullptr;
    if (f) f(r, t);
}

// Fin de la escritura (o del aviso): todo fuera de la RAM, capa cerrada y el resultado a quien la pidió.
static void acabar(EstadoEsc st)
{
    bool parte = s_esc.escritas > 0;
    TxtUsb *x = txt_usb();
    uint32_t lineas = x ? x->lineas : 0, saltados = x ? x->saltados : 0, cambiados = x ? x->cambiados : 0;
    bool es_txt = x != nullptr;
    if (es_txt) entrada_marcar_actividad();   // al terminar, la cuenta del bloqueo automático empieza de nuevo
    txt_soltar();
    tu_soltar_plan(s_esc.plan);
    s_esc = EscritorUsb();
    tu_soltar_plan(s_plan);
    capa_cerrar();
    const char *resto = parte ? TXT(PUEDE_QUE_SE_HAYA_ESCRITO_UNA) : TXT(NO_SE_HA_ESCRITO_NADA);
    char t[320];
    ResUsb r = RU_FALLO;
    switch (st) {
    case ESC_HECHO:
        r = RU_HECHO;
        if (es_txt) {
            int k = lineas == 1 ? snprintf(t, sizeof(t), TXT(ESCRITO_EL_ARCHIVO_1_LINEA))
                                : snprintf(t, sizeof(t), TXT(ESCRITO_EL_ARCHIVO_N_LINEAS), (unsigned)lineas);
            if (saltados && k > 0 && (size_t)k + 1 < sizeof(t)) {
                t[k++] = ' ';
                if (saltados == 1) snprintf(t + k, sizeof(t) - k, TXT(TXT_SE_SALTO_1_CARACTER));
                else snprintf(t + k, sizeof(t) - k, TXT(TXT_SE_SALTARON_N_CARACTERES), (unsigned)saltados);
            }
            size_t u = strlen(t);
            if (cambiados && u + 2 < sizeof(t)) {
                t[u++] = ' ';
                if (cambiados == 1) snprintf(t + u, sizeof(t) - u, TXT(TXT_SE_CAMBIO_1_PARECIDO));
                else snprintf(t + u, sizeof(t) - u, TXT(TXT_SE_CAMBIARON_N_PARECIDOS), (unsigned)cambiados);
            }
        } else {
            snprintf(t, sizeof(t), TXT(ESCRITO_EL_T_DECK_NUNCA_PULSA));
        }
        break;
    case ESC_CANCELADO:
        r = RU_CANCELADO;
        snprintf(t, sizeof(t), TXT(CANCELADO_2), resto);
        break;
    case ESC_DESCONECTADO:
        snprintf(t, sizeof(t), TXT(SE_QUITO_EL_CABLE_USB_O_EL), resto);
        break;
    case ESC_FALLO_BLOQ:
        snprintf(t, sizeof(t), TXT(EL_ORDENADOR_NO_QUITO_SU_BLOQ));
        break;
    default:
        snprintf(t, sizeof(t), TXT(EL_ORDENADOR_DEJO_DE_RECOGER_LAS), resto);
        break;
    }
    avisar(r, t);
}

static void cancelar_avisando()
{
    if (s_modo == CAPA_CERRADA) return;
    if (tu_activo(s_esc)) tu_cancelar(s_esc, salida(), ESC_CANCELADO);
    acabar(ESC_CANCELADO);
}

static bool empezar_cuenta()
{
    uint32_t ahora = millis();
    if (!tu_empezar(s_esc, s_plan, (VelUsb)ajustes_usb_vel(), ajustes_usb_natural(), ahora)) {   // (si no, lo borra)
        acabar(ESC_FALLO_ENVIO);
        return false;
    }
    if (txt_usb()) s_esc.t0 = ahora + (TU_TXT_CUENTA_MS - TU_CUENTA_MS);   // un .txt: 5 s de cuenta atrás
    s_modo = CAPA_ESCRIBIENDO;
    s_t_cuenta = ahora;
    s_act = entrada_ultima_actividad();
    s_pintado_seg = 0xFF;
    s_pintado_est = ESC_PARADO;
    capa_botones(false);
    aviso_quitar_parrafos();   // (los del aviso: ahora, la cuenta atrás)
    pintar_capa(ahora);
    return true;
}

static void si_cb(lv_event_t *e)
{
    (void)e;
    if (s_modo == CAPA_PREGUNTA) empezar_cuenta();
}

static void no_cb(lv_event_t *e)
{
    (void)e;
    cancelar_avisando();
}

// «Escribir con parecidos» (un .txt): se vuelve a medir y a planear desde el principio, cambiando lo que no sale
// por un parecido que sí sale (lo que no tenga parecido, se salta igual).
static void parecidos_cb(lv_event_t *e)
{
    (void)e;
    TxtUsb *x = txt_usb();
    if (s_modo != CAPA_PREGUNTA || !x) return;
    InfoTxt inf;
    tu_txt_medir(x->txt, x->n, x->dist, inf, true);
    x->parecidos = true;
    x->pos = 0;
    x->teclas = inf.teclas;
    x->saltados = inf.imposibles;
    x->cambiados = inf.cambiados;
    if (!tu_planear_txt(s_plan, x->txt, x->n, &x->pos, x->dist, true)) {
        txt_soltar();
        capa_cerrar();
        avisar(RU_NO_EMPEZO, TXT(NO_HAY_MEMORIA_PARA_PREPARAR_LO));
        return;
    }
    x->planeadas = s_plan.n;
    empezar_cuenta();
}

bool ui_usb_escribir(const char *a, const char *tras_tab, const char *titulo, void (*fin)(ResUsb r, const char *txt))
{
    if (s_modo != CAPA_CERRADA || !s_capa) return false;   // (ya está escribiendo)
    s_fin = fin;
    if (!a) a = "";
    bool tab = tras_tab != nullptr;
    if (bloqueada()) return avisar(RU_NO_EMPEZO, TXT(LA_BOVEDA_ESTA_BLOQUEADA_NO_SE)), false;
    if (!ui_usb_conectado())
        return avisar(RU_NO_EMPEZO, TXT(NO_HAY_NINGUN_ORDENADOR)),
               false;
    size_t na = utf8_longitud(a), nb = tab ? utf8_longitud(tras_tab) : 0;
    if (na == 0 && !tab) return avisar(RU_NO_EMPEZO, TXT(NO_HAY_NADA_QUE_ESCRIBIR)), false;
    if (tab && na == 0) return avisar(RU_NO_EMPEZO, TXT(NO_HAY_USUARIO_USA_ESCRIBIR)), false;
    if (tab && nb == 0) return avisar(RU_NO_EMPEZO, TXT(NO_HAY_CONTRASENA_USA_ESCRIBIR)), false;
    if (na + nb + (tab ? 1 : 0) > TU_MAX_CAR)
        return avisar(RU_NO_EMPEZO, TXT(ES_DEMASIADO_LARGO_PARA)), false;
    DistUsb d = ajustes_usb_dist() == DIST_US ? DIST_US : DIST_ES;
    if (!tu_planear(s_plan, a, tras_tab, tab, d))
        return avisar(RU_NO_EMPEZO, TXT(NO_HAY_MEMORIA_PARA_PREPARAR_LO)), false;
    if (s_plan.imposibles) {
        tu_soltar_plan(s_plan);
        return avisar(RU_NO_EMPEZO, d == DIST_US
                                        ? TXT(NO_SE_PUEDE_ESCRIBIR_LLEVA)
                                        : TXT(NO_SE_PUEDE_ESCRIBIR_LLEVA_ALGUN)),
               false;
    }
    char t[80];
    snprintf(t, sizeof(t), LV_SYMBOL_USB "  %s", titulo ? titulo : TXT(ESCRIBIR));
    lv_label_set_text(s_cap_titulo, t);
    lv_label_set_text(lv_obj_get_child(s_cap_si, 0), TXT(ESCRIBIR_IGUAL));
    capa_abrir();
    if (s_plan.dudosos) {   // primero, el aviso (y se elige)
        char a[400];
        snprintf(a, sizeof(a), "%s", texto_dudoso());
        capa_pregunta(a);
        return true;
    }
    s_modo = CAPA_ESCRIBIENDO;   // (para que capa_cerrar sepa que está abierta si no puede empezar)
    return empezar_cuenta();
}

// El carácter que no sale, para el aviso. Con nombre, los que la letra de la pantalla no tiene y los que se
// confunden con otros (comillas curvas, rayas, espacios raros…). En la flash: la tabla guarda el IdTexto, nunca el
// texto (así sale en el idioma de ahora).
struct NombreCar {
    uint32_t cp;
    IdTexto id;
};
static const NombreCar NOMBRES_CAR[] = {
    {0x00A0, TX_CAR_ESPACIO_DURO},       {0x00AD, TX_CAR_GUION_INVISIBLE},    {0x200B, TX_CAR_ESPACIO_INVISIBLE},
    {0xFEFF, TX_CAR_BOM},                {0x2013, TX_CAR_SEMIRRAYA},          {0x2014, TX_CAR_RAYA},
    {0x2212, TX_CAR_MENOS},              {0x2018, TX_CAR_COMILLA_SIMPLE_ABRE}, {0x2019, TX_CAR_COMILLA_SIMPLE_CIERRA},
    {0x201C, TX_CAR_COMILLA_DOBLE_ABRE}, {0x201D, TX_CAR_COMILLA_DOBLE_CIERRA}, {0x201E, TX_CAR_COMILLA_BAJA},
    {0x00AB, TX_CAR_COMILLA_LATINA_ABRE}, {0x00BB, TX_CAR_COMILLA_LATINA_CIERRA}, {0x2026, TX_CAR_PUNTOS_SUSPENSIVOS},
    {0x2022, TX_CAR_VINETA},             {0x20AC, TX_CAR_EURO},               {0x00A3, TX_CAR_LIBRA},
    {0x00A5, TX_CAR_YEN},                {0x00A2, TX_CAR_CENTAVO},            {0x00B0, TX_CAR_GRADOS},
    {0x00BA, TX_CAR_ORDINAL_MASC},       {0x00AA, TX_CAR_ORDINAL_FEM},        {0x2103, TX_CAR_CELSIUS},
    {0x2109, TX_CAR_FAHRENHEIT},         {0x00A9, TX_CAR_COPYRIGHT},          {0x00AE, TX_CAR_REGISTRADA},
    {0x2122, TX_CAR_MARCA},              {0x00B1, TX_CAR_MAS_MENOS},          {0x00D7, TX_CAR_POR},
    {0x00F7, TX_CAR_ENTRE},              {0x00B2, TX_CAR_AL_CUADRADO},        {0x00B3, TX_CAR_AL_CUBO},
    {0x00BD, TX_CAR_UN_MEDIO},           {0x00BC, TX_CAR_UN_CUARTO},          {0x00BE, TX_CAR_TRES_CUARTOS},
    {0x00B5, TX_CAR_MICRO},              {0x00A7, TX_CAR_SECCION},            {0x00B6, TX_CAR_PARRAFO},
    {0x2030, TX_CAR_POR_MIL},            {0x2264, TX_CAR_MENOR_IGUAL},        {0x2265, TX_CAR_MAYOR_IGUAL},
    {0x2260, TX_CAR_DISTINTO},           {0x2248, TX_CAR_APROX},              {0x221E, TX_CAR_INFINITO},
    {0x221A, TX_CAR_RAIZ},               {0x03C0, TX_CAR_PI},                 {0x2190, TX_CAR_FLECHA_IZQ},
    {0x2192, TX_CAR_FLECHA_DER},         {0x2191, TX_CAR_FLECHA_ARRIBA},      {0x2193, TX_CAR_FLECHA_ABAJO},
    {0x2713, TX_CAR_VISTO},              {0x2714, TX_CAR_VISTO},              {0x2717, TX_CAR_ASPA},
    {0x2718, TX_CAR_ASPA},               {0x2605, TX_CAR_ESTRELLA},           {0x2606, TX_CAR_ESTRELLA},
    {0x2665, TX_CAR_CORAZON},            {0x2764, TX_CAR_CORAZON},
};

static const char *nombre_de(uint32_t cp)
{
    for (const NombreCar &nc : NOMBRES_CAR)
        if (nc.cp == cp) return texto_de(nc.id);
    return nullptr;
}

// «℃» (U+2103) si la letra de la pantalla lo tiene; si no, su nombre: grados Celsius (U+2103). Con los que se
// confunden, las dos cosas: «’», comilla simple curva de cierre (U+2019). Sin nombre conocido y sin letra, qué
// clase de carácter es (invisible, de control, un emoji…). Con 'corto' (el ejemplo de los parecidos), sin el código
// y, si se ve, sin el nombre: «°».
static void nombre_caracter(uint32_t cp, char *b, size_t n, bool corto = false)
{
    bool malo = cp == 0xFFFD || cp > 0x10FFFF;   // (un byte que no es UTF-8 llega como U+FFFD)
    bool control = cp < 0x20 || (cp >= 0x7F && cp < 0xA0);
    bool invisible = cp == 0x20 || cp == 0xA0 || cp == 0xAD || (cp >= 0x2000 && cp <= 0x200F) ||
                     (cp >= 0x2028 && cp <= 0x202F) || (cp >= 0x205F && cp <= 0x206F) || cp == 0xFEFF;
    const lv_font_t *f = s_cap_txt ? lv_obj_get_style_text_font(s_cap_txt, LV_PART_MAIN) : nullptr;
    lv_font_glyph_dsc_t g;
    char u[5] = {0};
    bool se_ve = !malo && !control && !invisible && f && lv_font_get_glyph_dsc(f, &g, cp, 0) && !g.is_placeholder &&
                 utf8_codificar(cp, u);
    const char *nom = malo ? TXT(CAR_BYTE_MALO) : nombre_de(cp);
    if (malo) {
        snprintf(b, n, "%s", nom);
    } else if (corto && se_ve) {
        snprintf(b, n, NO_T("«%s»"), u);
    } else if (corto && nom) {
        snprintf(b, n, "%s", nom);
    } else if (se_ve && nom) {
        snprintf(b, n, NO_T("«%s», %s (U+%04X)"), u, nom, (unsigned)cp);
    } else if (se_ve) {
        snprintf(b, n, NO_T("«%s» (U+%04X)"), u, (unsigned)cp);
    } else {
        if (!nom)
            nom = control     ? TXT(CAR_CONTROL)
                  : invisible ? TXT(CAR_INVISIBLE)
                  : ((cp >= 0x1F000 && cp <= 0x1FAFF) || (cp >= 0x2600 && cp <= 0x27BF)) ? TXT(CAR_EMOJI)
                                                                                         : TXT(CAR_SIN_LETRA);
        snprintf(b, n, NO_T("%s (U+%04X)"), nom, (unsigned)cp);
    }
}

bool ui_usb_escribir_txt(const char *txt, size_t n, const char *titulo, void (*fin)(ResUsb r, const char *txt))
{
    if (s_modo != CAPA_CERRADA || !s_capa) return false;   // (ya está escribiendo)
    s_fin = fin;
    if (bloqueada()) return avisar(RU_NO_EMPEZO, TXT(LA_BOVEDA_ESTA_BLOQUEADA_NO_SE)), false;
    if (!ui_usb_conectado()) return avisar(RU_NO_EMPEZO, TXT(NO_HAY_NINGUN_ORDENADOR)), false;
    DistUsb d = ajustes_usb_dist() == DIST_US ? DIST_US : DIST_ES;
    InfoTxt inf;
    tu_txt_medir(txt, txt ? n : 0, d, inf);
    if (!txt || !n || inf.teclas == 0) return avisar(RU_NO_EMPEZO, TXT(NO_HAY_NADA_QUE_ESCRIBIR)), false;
    char t[700];
    txt_soltar();
    TxtUsb *x = (TxtUsb *)mem_reservar(sizeof(TxtUsb));
    char *b = (char *)mem_reservar(n + 1);
    if (!x || !b) {
        mem_liberar(x);
        mem_liberar(b);
        err_apuntar(ERR_MEMORIA, TX_ESCRIBIR_UN_TXT_PSRAM, (int32_t)(n + 1), MALLOC_CAP_SPIRAM);
        return avisar(RU_NO_EMPEZO, TXT(NO_HAY_MEMORIA_PARA_PREPARAR_LO)), false;
    }
    memset(x, 0, sizeof(*x));
    memcpy(b, txt, n);
    b[n] = 0;
    x->txt = b;
    x->n = n;
    x->teclas = inf.teclas;
    x->lineas = inf.lineas;
    x->saltados = inf.imposibles;
    x->t_marca = millis();
    x->dist = d;
    x->pct = 255;
    lv_obj_set_user_data(s_capa, x);
    if (!tu_planear_txt(s_plan, x->txt, x->n, &x->pos, d)) {
        txt_soltar();
        return avisar(RU_NO_EMPEZO, TXT(NO_HAY_MEMORIA_PARA_PREPARAR_LO)), false;
    }
    x->planeadas = s_plan.n;
    snprintf(t, sizeof(t), LV_SYMBOL_USB "  %s", titulo ? titulo : TXT(ESCRIBIR));
    lv_label_set_text(s_cap_titulo, t);
    capa_abrir();
    uint32_t ms = tu_txt_ms(inf.teclas, (VelUsb)ajustes_usb_vel(), ajustes_usb_natural());
    // Se pregunta antes si tardará más de 5 minutos, si lleva signos dudosos o tabuladores, o si algún carácter no
    // sale con esta distribución (cuál y dónde; «Escribir el resto» se lo salta).
    if (ms > 5u * 60u * 1000u || inf.dudosos || inf.tabs || inf.imposibles) {
        size_t k = 0;
        auto poner = [&](int r) {
            if (r > 0) k = k + (size_t)r < sizeof(t) ? k + (size_t)r : sizeof(t) - 1;
        };
        if (inf.imposibles) {
            char car[96];
            nombre_caracter(inf.primer_imposible, car, sizeof(car));
            const char *dn = d == DIST_US ? TXT(INGLES_EE_UU) : TXT(ESPANOL_ESPANA);
            if (inf.imposibles == 1)
                poner(snprintf(t + k, sizeof(t) - k, TXT(TXT_NO_SALE_1_CARACTER), dn, car,
                               (unsigned)inf.linea_imposible));
            else
                poner(snprintf(t + k, sizeof(t) - k, TXT(TXT_NO_SALEN_N_CARACTERES), (unsigned)inf.imposibles, dn,
                               car, (unsigned)inf.linea_imposible));
            poner(snprintf(t + k, sizeof(t) - k, " %s\n",
                           inf.imposibles == 1 ? TXT(TXT_ESCRIBIR_EL_RESTO_1) : TXT(TXT_ESCRIBIR_EL_RESTO_N)));
            // «Escribir con parecidos», si alguno tiene un parecido que sí sale (con un ejemplo).
            if (inf.con_parecido) {
                const char *alt = tu_parecido(inf.primer_parecido, d);
                if (inf.imposibles == 1) {
                    poner(snprintf(t + k, sizeof(t) - k, TXT(TXT_PARECIDOS_ESE), alt));
                } else {
                    char ej[64];
                    nombre_caracter(inf.primer_parecido, ej, sizeof(ej), true);
                    if (inf.con_parecido == 1) poner(snprintf(t + k, sizeof(t) - k, TXT(TXT_PARECIDOS_1_DE_N), ej, alt));
                    else poner(snprintf(t + k, sizeof(t) - k, TXT(TXT_PARECIDOS_N), (unsigned)inf.con_parecido, ej, alt));
                }
                poner(snprintf(t + k, sizeof(t) - k, "\n"));
            }
            poner(snprintf(t + k, sizeof(t) - k, "%s\n", TXT(TXT_CAMBIAR_TECLADO)));
        }
        if (inf.tabs == 1) {
            poner(snprintf(t + k, sizeof(t) - k, "%s\n", TXT(TXT_LLEVA_1_TABULADOR)));
        } else if (inf.tabs) {
            poner(snprintf(t + k, sizeof(t) - k, TXT(TXT_LLEVA_N_TABULADORES), (unsigned)inf.tabs));
            poner(snprintf(t + k, sizeof(t) - k, "\n"));
        }
        char dur[24];
        txt_duracion(ms, dur, sizeof(dur));
        poner(snprintf(t + k, sizeof(t) - k, TXT(AVISO_EDITOR_TXT_TARDARA), dur));
        if (inf.dudosos) poner(snprintf(t + k, sizeof(t) - k, "\n%s", texto_dudoso()));
        lv_label_set_text(lv_obj_get_child(s_cap_si, 0), inf.imposibles ? TXT(ESCRIBIR_EL_RESTO) : TXT(ESCRIBIR));
        capa_pregunta(t, inf.con_parecido > 0);   // (un párrafo por línea)
        return true;
    }
    s_modo = CAPA_ESCRIBIENDO;   // (aviso y tiempo, durante la cuenta atrás de 5 s)
    return empezar_cuenta();
}

bool ui_usb_atender(uint8_t accion)
{
    if (s_modo == CAPA_CERRADA || accion == ACC_NINGUNA) return false;
    cancelar_avisando();   // Atrás, Salir, deslizar, la bola larga… = Cancelar
    return true;
}

void ui_usb_cancelar()
{
    if (tu_activo(s_esc)) tu_cancelar(s_esc, salida(), ESC_CANCELADO);
    tu_soltar_plan(s_esc.plan);
    s_esc = EscritorUsb();
    tu_soltar_plan(s_plan);
    txt_soltar();
    s_fin = nullptr;
    capa_cerrar();
}

void ui_usb_loop()
{
    uint32_t ahora = millis();
    if (s_pintado < 0 || ahora - s_t_pintar >= 300) {
        s_t_pintar = ahora;
        bool con = ui_usb_conectado();
        if ((int8_t)(con ? 1 : 0) != s_pintado) pintar_todo(con);
    }
    if (s_modo == CAPA_CERRADA) return;
    // Con la bóveda bloqueada no se escribe nada (al bloquear ya se para: ui_auth_bloquear → ui_usb_cancelar).
    if (bloqueada() || entrada_grupo() != s_cap_grp) {   // (o si otra pantalla se quedó con el teclado)
        cancelar_avisando();
        return;
    }
    if (s_modo == CAPA_PREGUNTA) {
        if (!ui_usb_conectado()) acabar(ESC_DESCONECTADO);
        return;
    }
    // Cualquier tecla, la bola o un toque cancelan (pasado un momento: soltar lo que la empezó no cuenta).
    uint32_t act = entrada_ultima_actividad();
    if (ahora - s_t_cuenta < GRACIA_MS) {
        s_act = act;
    } else if (act != s_act) {
        cancelar_avisando();
        return;
    }
    if (TxtUsb *x = txt_usb()) {
        x->planeadas += tu_rellenar_txt(s_esc, x->txt, x->n, &x->pos, x->dist, x->parecidos);
        // Escribir un .txt cuenta como uso (no se bloquea a medias por el bloqueo automático, 5.7). Cada segundo, y
        // justo después de mirar si se ha pulsado algo: s_act se pone al día para que no cuente como una tecla.
        if (ahora - x->t_marca >= 1000) {
            x->t_marca = ahora;
            entrada_marcar_actividad();
            s_act = entrada_ultima_actividad();
        }
    }
    EstadoEsc st = tu_paso(s_esc, salida(), ahora);
    if (tu_activo(s_esc)) {
        pintar_capa(millis());
        return;
    }
    acabar(st);
}

static void crear_capa()
{
    s_cap_grp = lv_group_create();
    lv_group_set_wrap(s_cap_grp, true);
    s_capa = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(s_capa);
    lv_obj_set_size(s_capa, 320, 240);
    lv_obj_set_pos(s_capa, 0, 0);
    lv_obj_set_style_bg_color(s_capa, C_FONDO, 0);
    lv_obj_set_style_bg_opa(s_capa, LV_OPA_COVER, 0);
    lv_obj_add_flag(s_capa, LV_OBJ_FLAG_CLICKABLE);   // los toques no pasan a lo de debajo
    // Arriba el título (y el número de la cuenta atrás), en medio el texto en su propia caja, que se desplaza, y
    // abajo los botones, siempre a la vista. (Antes se desplazaba toda la capa, centrada: con un aviso largo, lo de
    // arriba quedaba fuera sin poder llegar y los botones se iban con el texto.)
    lv_obj_set_flex_flow(s_capa, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(s_capa, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(s_capa, 8, 0);
    lv_obj_set_style_pad_row(s_capa, 6, 0);
    lv_obj_clear_flag(s_capa, LV_OBJ_FLAG_SCROLLABLE);
    // Arriba, como en las demás pantallas: «Atrás» (= Cancelar: vuelve a donde se estaba) y el título.
    lv_obj_t *barra = lv_obj_create(s_capa);   // (barra_capa(): es el padre de s_cap_titulo)
    lv_obj_remove_style_all(barra);
    lv_obj_set_size(barra, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(barra, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(barra, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(barra, 3, 0);   // sitio para el marco de foco
    lv_obj_set_style_pad_column(barra, 8, 0);
    lv_obj_clear_flag(barra, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *atras = boton_texto(barra, nullptr, TXT(ATRAS_2), no_cb);
    lv_obj_set_size(atras, LV_SIZE_CONTENT, alto_fila());
    lv_obj_set_style_pad_hor(atras, 10, 0);
    s_cap_titulo = parrafo(barra, T_NORMAL, C_TURQUESA, "");
    lv_obj_set_width(s_cap_titulo, 0);
    lv_obj_set_flex_grow(s_cap_titulo, 1);
    lv_label_set_long_mode(s_cap_titulo, LV_LABEL_LONG_DOT);
    s_cap_num = lv_label_create(s_capa);
    lv_obj_set_style_text_font(s_cap_num, &font_reloj_56, 0);
    lv_obj_set_style_text_color(s_cap_num, C_AMBAR, 0);
    lv_label_set_text(s_cap_num, "3");
    lv_obj_t *caja = lv_obj_create(s_capa);   // (se encuentra con caja_aviso(): es el padre de s_cap_txt)
    lv_obj_remove_style_all(caja);
    lv_obj_set_width(caja, LV_PCT(100));
    lv_obj_set_flex_grow(caja, 1);
    lv_obj_set_flex_flow(caja, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(caja, 4, 0);    // sitio para el marco de foco de cada párrafo
    lv_obj_set_style_pad_right(caja, 10, 0);   // y para la barra
    lv_obj_set_style_pad_row(caja, 8, 0);
    lv_obj_set_scroll_dir(caja, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(caja, LV_SCROLLBAR_MODE_AUTO);   // la barra dice que hay más texto
    lv_obj_set_style_bg_color(caja, C_TEXTO2, LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_opa(caja, LV_OPA_70, LV_PART_SCROLLBAR);
    lv_obj_set_style_width(caja, 5, LV_PART_SCROLLBAR);
    lv_obj_set_style_radius(caja, 2, LV_PART_SCROLLBAR);
    s_cap_txt = parrafo(caja, T_NORMAL, C_TEXTO, "");
    lv_obj_set_style_text_align(s_cap_txt, LV_TEXT_ALIGN_CENTER, 0);
    preparar_parrafo(s_cap_txt);
    // Abajo: «Escribir con parecidos» (a lo ancho, solo si sirve) y debajo «Escribir…» y «Cancelar».
    lv_obj_t *pie = lv_obj_create(s_capa);   // (boton_parecidos(): primer hijo del pie)
    lv_obj_remove_style_all(pie);
    lv_obj_set_size(pie, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(pie, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(pie, 2, 0);
    lv_obj_clear_flag(pie, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *fp = lv_obj_create(pie);
    lv_obj_remove_style_all(fp);
    lv_obj_set_size(fp, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_style_pad_all(fp, 4, 0);   // sitio para el marco de foco
    lv_obj_clear_flag(fp, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *bp = boton_texto(fp, nullptr, TXT(ESCRIBIR_CON_PARECIDOS), parecidos_cb);
    lv_obj_set_size(bp, LV_PCT(100), alto_fila() + 4);
    lv_obj_add_flag(fp, LV_OBJ_FLAG_HIDDEN);
    lv_obj_t *f = lv_obj_create(pie);
    lv_obj_remove_style_all(f);
    lv_obj_set_size(f, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(f, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(f, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(f, 4, 0);   // sitio para el marco de foco
    lv_obj_set_style_pad_column(f, 10, 0);
    lv_obj_clear_flag(f, LV_OBJ_FLAG_SCROLLABLE);
    s_cap_si = boton_texto(f, nullptr, TXT(ESCRIBIR_IGUAL), si_cb);
    s_cap_no = boton_texto(f, nullptr, TXT(CANCELAR), no_cb);
    lv_obj_t *bs[2] = {s_cap_si, s_cap_no};
    for (lv_obj_t *b : bs) {
        lv_obj_set_height(b, alto_fila() + 4);   // grandes, para los pulgares
        lv_obj_set_flex_grow(b, 1);
    }
    lv_obj_add_flag(s_capa, LV_OBJ_FLAG_HIDDEN);
}

// --- Configuración → Teclado USB ------------------------------------------------------------------------------
static void aj_mensaje(lv_color_t color, const char *t)
{
    lv_obj_set_style_text_color(s_aj_info, color, 0);
    lv_label_set_text(s_aj_info, t);
    if (t[0]) lv_obj_scroll_to_view_recursive(s_aj_info, LV_ANIM_ON);
}

// El botón del ritmo natural va justo detrás del de la velocidad (cada uno, dentro de su marco). Se busca así, sin
// guardarlo en otra variable fija: la RAM interna no crece.
static lv_obj_t *aj_boton_ritmo()
{
    if (!s_aj_vel) return nullptr;
    lv_obj_t *fv = lv_obj_get_parent(s_aj_vel);
    lv_obj_t *fr = lv_obj_get_child(lv_obj_get_parent(fv), (int32_t)lv_obj_get_index(fv) + 1);
    return fr ? lv_obj_get_child(fr, 0) : nullptr;
}

static void aj_pintar()
{
    char t[64];
    snprintf(t, sizeof(t), TXT(DISTRIBUCION), ajustes_usb_dist() == DIST_US ? TXT(INGLES_EE_UU) : TXT(ESPANOL_ESPANA));
    lv_label_set_text(lv_obj_get_child(s_aj_dist, 0), t);
    snprintf(t, sizeof(t), TXT(VELOCIDAD), ajustes_usb_vel() == VEL_LENTA ? TXT(LENTA) : TXT(NORMAL));
    lv_label_set_text(lv_obj_get_child(s_aj_vel, 0), t);
    lv_obj_t *br = aj_boton_ritmo();
    if (!br) return;
    snprintf(t, sizeof(t), TXT(RITMO_NATURAL), ajustes_usb_natural() ? TXT(SI) : TXT(NO_MINUSCULA));
    lv_label_set_text(lv_obj_get_child(br, 0), t);
}

static void aj_dist_cb(lv_event_t *e)
{
    (void)e;
    uint8_t d = ajustes_usb_dist() == DIST_US ? DIST_ES : DIST_US;
    bool ok = ajustes_set_usb(d, ajustes_usb_vel(), ajustes_usb_natural());
    aj_pintar();
    if (!ok) aj_mensaje(C_ROJO, TXT(NO_SE_PUDO_GUARDAR_EL_AJUSTE));
    else if (d == DIST_US)
        aj_mensaje(C_TEXTO2, TXT(INGLES_EE_UU_SOLO_LETRAS_SIN));
    else aj_mensaje(C_TEXTO2, TXT(ESPANOL_ESPANA_EL_ORDENADOR));
}

static void aj_vel_cb(lv_event_t *e)
{
    (void)e;
    uint8_t v = ajustes_usb_vel() == VEL_LENTA ? VEL_NORMAL : VEL_LENTA;
    bool ok = ajustes_set_usb(ajustes_usb_dist(), v, ajustes_usb_natural());
    aj_pintar();
    if (!ok) aj_mensaje(C_ROJO, TXT(NO_SE_PUDO_GUARDAR_EL_AJUSTE));
    else aj_mensaje(C_TEXTO2, v == VEL_LENTA ? TXT(LENTA_UNAS_8_LETRAS_POR_SEGUNDO)
                                             : TXT(NORMAL_UNAS_20_LETRAS_POR));
}

static void aj_ritmo_cb(lv_event_t *e)
{
    (void)e;
    bool nat = !ajustes_usb_natural();
    bool ok = ajustes_set_usb(ajustes_usb_dist(), ajustes_usb_vel(), nat);
    aj_pintar();
    if (!ok) aj_mensaje(C_ROJO, TXT(NO_SE_PUDO_GUARDAR_EL_AJUSTE));
    else aj_mensaje(C_TEXTO2, nat ? TXT(RITMO_NATURAL_EL_TIEMPO_ENTRE) : TXT(SIN_RITMO_NATURAL_LA_MISMA));
}

static void aj_fin(ResUsb r, const char *t)
{
    if (!s_aj_info) return;
    aj_mensaje(r == RU_HECHO ? C_VERDE : r == RU_CANCELADO ? C_AMBAR : C_ROJO, t);
}

static void aj_prueba_cb(lv_event_t *e)
{
    (void)e;
    ui_usb_escribir(ajustes_usb_dist() == DIST_US ? TXT_PRUEBA_US : TXT_PRUEBA_ES, nullptr, TXT(TEXTO_DE_PRUEBA), aj_fin);
}

static void aj_al_mostrar()
{
    aj_pintar();
    lv_label_set_text(s_aj_info, "");
    pintar_estado_aj(ui_usb_conectado());
}

static lv_obj_t *aj_boton(lv_obj_t *c, lv_group_t *g, const char *txt, lv_event_cb_t cb)
{
    lv_obj_t *f = lv_obj_create(c);
    lv_obj_remove_style_all(f);
    lv_obj_set_size(f, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_style_pad_all(f, 4, 0);   // sitio para el marco de foco
    lv_obj_clear_flag(f, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *b = boton_texto(f, g, txt, cb);
    lv_obj_set_size(b, LV_PCT(100), alto_fila() + 4);
    return b;
}

static void crear_ajustes_usb()
{
    Pantalla &p = nueva_pantalla(P_AJ_USB, P_AJUSTES);
    lv_obj_t *tit = nullptr;
    lv_obj_t *atras = cabecera(p, ICO_USB, TXT(TECLADO_USB), C_GRIS_AZUL, &tit);
    ui_usb_icono_cabecera(tit);
    lv_obj_t *c = cuerpo(p, false);
    s_aj_estado = parrafo(c, T_NORMAL, C_TEXTO2, "");
    parrafo(c, T_PEQ, C_TEXTO2,
            TXT(POR_EL_CABLE_USB_EL_T_DECK_ES_2));
    s_aj_dist = aj_boton(c, p.grp, "", aj_dist_cb);
    s_aj_vel = aj_boton(c, p.grp, "", aj_vel_cb);
    aj_boton(c, p.grp, "", aj_ritmo_cb);   // (justo detrás del de la velocidad: ver aj_boton_ritmo)
    lv_obj_t *bp = aj_boton(c, p.grp, TXT(ESCRIBIR_UN_TEXTO_DE_PRUEBA), aj_prueba_cb);
    ui_usb_boton(bp);
    s_aj_info = parrafo(c, T_PEQ, C_TEXTO2, "");
    parrafo(c, T_PEQ, C_TEXTO2,
            TXT(EL_ORDENADOR_TIENE_QUE_TENER_LA));
    parrafo(c, T_PEQ, C_TEXTO2,
            TXT(CON_EL_ESPANOL_CINCO_SIGNOS));
    parrafo(c, T_PEQ, C_TEXTO2,
            TXT(EL_BLOQ_MAYUS_DEL_ORDENADOR_SE));
    parrafo(c, T_PEQ, C_AMBAR,
            TXT(CONECTA_EL_CABLE_USB_SOLO_CUANDO));
    lv_group_add_obj(p.grp, atras);
    p.al_mostrar = aj_al_mostrar;
    aj_pintar();
}

void crear_pantallas_usb()
{
    // Al rehacer las pantallas (bloqueo, tamaño de letra) no puede quedar nada escribiendo.
    ui_usb_cancelar();
    if (s_capa) lv_obj_del(s_capa);
    if (s_cap_grp) lv_group_del(s_cap_grp);
    s_capa = nullptr;
    s_cap_grp = nullptr;
    crear_capa();
    crear_ajustes_usb();
}

// =====================================================================================================
// Pruebas automáticas (Diagnóstico → «Teclado USB» y «Probarlo todo»). Con un «ordenador de mentira» en la PSRAM:
// las pruebas nunca escriben en el ordenador de verdad. Solo textos FALSOS.
// =====================================================================================================
namespace {

struct Mentira {
    bool conectado;
    int8_t bloq;               // la luz de su Bloq Mayús (-1 = no la dice)
    bool bloq_cambia;          // al pulsar Bloq Mayús, la luz cambia (como un ordenador de verdad)
    bool intro;                // alguien pulsó Intro sin la marca del .txt (no debe pasar nunca)
    uint32_t intros_txt;       // los Intro de los saltos de línea de un .txt (6.5)
    uint32_t tabs;             // las veces que se pulsó Tab
    uint32_t teclas;           // todas las teclas pulsadas (puls solo apunta las 256 primeras)
    uint32_t reloj;            // ms de mentira: esperar() lo adelanta
    uint32_t informes;         // informes recibidos
    uint32_t fallar_desde;     // desde este informe, no los recoge (0 = siempre los recoge)
    uint32_t quitar_cable_en;  // tras este informe se «quita el cable» (0 = nunca)
    uint8_t ult_mod, ult_tecla;
    uint16_t n;                // pulsaciones apuntadas
    TeclaUsb puls[256];        // cada tecla nueva que se pulsa, con sus modificadores
    uint32_t t_puls[256];      // y cuándo (su reloj), para el ritmo natural
};

bool m_conectado(void *c) { return ((Mentira *)c)->conectado; }

bool m_enviar(void *c, uint8_t mod, uint8_t tecla)
{
    Mentira &m = *(Mentira *)c;
    if (!m.conectado) return false;
    m.informes++;
    if (m.fallar_desde && m.informes >= m.fallar_desde) return false;
    // Como el de verdad (usb_hid_esp.cpp): Intro solo con la marca del .txt, y se recibe sin ella.
    if (tecla == HIDT_INTRO && mod == TU_INTRO_TXT) {
        mod = 0;
        if (tecla != m.ult_tecla) m.intros_txt++;
    } else if (tecla == HIDT_INTRO || tecla == HIDT_INTRO_N || mod == TU_INTRO_TXT) {
        m.intro = true;
        return false;
    }
    if (tecla && tecla != m.ult_tecla) m.teclas++;
    if (tecla == HIDT_TAB && tecla != m.ult_tecla) m.tabs++;
    if (tecla && tecla != m.ult_tecla) {
        if (tecla == HIDT_BLOQ && m.bloq_cambia && m.bloq >= 0) m.bloq = m.bloq ? 0 : 1;
        if (m.n < sizeof(m.puls) / sizeof(m.puls[0])) {
            m.t_puls[m.n] = m.reloj;
            m.puls[m.n++] = TeclaUsb{mod, tecla};
        }
    }
    m.ult_mod = mod;
    m.ult_tecla = tecla;
    if (m.quitar_cable_en && m.informes >= m.quitar_cable_en) m.conectado = false;
    return true;
}

int8_t m_bloq(void *c) { return ((Mentira *)c)->bloq; }
void m_esperar(void *c, uint32_t ms) { ((Mentira *)c)->reloj += ms; }
uint32_t m_ms(void *c) { return ((Mentira *)c)->reloj; }

Mentira *s_m = nullptr;
SalidaUsb s_sal_m;

__attribute__((format(printf, 3, 4))) bool mal(char *d, size_t n, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(d, n, fmt, ap);
    va_end(ap);
    return false;
}

// Un ordenador de mentira nuevo (en la PSRAM, a cero), conectado y con el Bloq Mayús quitado.
Mentira *mentira_nueva()
{
    if (!s_m) s_m = (Mentira *)mem_reservar(sizeof(Mentira));
    if (!s_m) return nullptr;
    memset(s_m, 0, sizeof(Mentira));
    s_m->conectado = true;
    s_m->bloq_cambia = true;
    s_sal_m = SalidaUsb{s_m, m_conectado, m_enviar, m_bloq, m_esperar, m_ms};
    return s_m;
}

// Al acabar cada prueba: el ordenador de verdad otra vez y nada a medias.
void limpiar()
{
    ui_usb_cancelar();
    s_sal = nullptr;
    s_prueba_bloqueada = false;
    mem_liberar(s_m);
    s_m = nullptr;
}

// Escribe 'p' con el escritor y el ordenador de mentira, con su reloj (sin esperar de verdad). 'cancelar_en' > 0:
// se cancela tras esas teclas.
// 'natural': con el ritmo natural; entonces el reloj avanza de 1 en 1 ms (para medir cada pausa exacta).
EstadoEsc correr(Mentira &m, PlanUsb &p, VelUsb v, uint16_t cancelar_en = 0, EscritorUsb *fuera = nullptr,
                 bool natural = false, uint32_t paso_ms = 5)
{
    EscritorUsb e;
    if (!tu_empezar(e, p, v, natural, m.reloj)) return ESC_PARADO;
    for (int k = 0; k < 40000 && tu_activo(e); k++) {
        if (cancelar_en && e.escritas >= cancelar_en) {
            tu_cancelar(e, s_sal_m);
            break;
        }
        tu_paso(e, s_sal_m, m.reloj);
        m.reloj += paso_ms;
    }
    EstadoEsc st = e.estado;
    if (tu_activo(e)) tu_cancelar(e, s_sal_m);   // (si no terminó: suelta y borra)
    if (fuera) *fuera = e;
    return st;
}

bool iguales(const Mentira &m, const TeclaUsb *esperado, uint16_t n, char *d, size_t dn, const char *que)
{
    if (m.n != n) return mal(d, dn, TXT(TECLAS_PULSADAS_SE_ESPERABAN), que, (unsigned)m.n, (unsigned)n);
    for (uint16_t i = 0; i < n; i++)
        if (m.puls[i].mod != esperado[i].mod || m.puls[i].tecla != esperado[i].tecla)
            return mal(d, dn, TXT(LA_TECLA_ES_Y_DEBIA_SER), que, (unsigned)i + 1,
                       m.puls[i].mod, m.puls[i].tecla, esperado[i].mod, esperado[i].tecla);
    return true;
}

// 1. Lo que ve el ordenador: solo un teclado.
bool t_descriptor(char *d, size_t n)
{
    InfoUsb i;
    if (!usb_hid_info(&i)) return mal(d, n, TXT(EL_USB_NO_SE_ENCENDIO_AL));
    if (i.vid != 0x303A || i.pid != 0x4004) return mal(d, n, TXT(SE_PRESENTA_COMO_DEBE_SER_303A), i.vid, i.pid);
    if (i.clase != 0) return mal(d, n, TXT(CLASE_DEL_DISPOSITIVO_DEBE_SER), i.clase);
    if (i.interfaces != 1 || i.hid != 1)
        return mal(d, n, TXT(INTERFACES_DE_TECLADO_DEBE_SER_1), i.interfaces, i.hid);
    if (i.teclados != 1 || i.ratones != 1 || i.otras != 0)
        return mal(d, n, TXT(TECLADO_Y_RATON_DENTRO_MAL), i.teclados, i.ratones, i.otras);
    if (i.iad) return mal(d, n, TXT(LLEVA_UN_DESCRIPTOR_DE_VARIAS));
    if (i.serie_es_mac) return mal(d, n, TXT(EL_NUMERO_DE_SERIE_ES_LA_MAC_DEL));
    if (strcmp(i.serie, "0001") != 0) return mal(d, n, TXT(NUMERO_DE_SERIE_DEBE_SER_0001), i.serie);
    snprintf(d, n, TXT(N_303A_4004_VERSION_1_INTERFAZ),
             i.bcd >> 8, i.bcd & 0xFF, usb_hid_conectado() ? TXT(CONECTADO) : TXT(NINGUNO_AHORA));
    return true;
}

// 2. Nadie puede reiniciarlo ni ponerlo en modo descarga por el cable.
bool t_sin_serie(char *d, size_t n)
{
#if ARDUINO_USB_CDC_ON_BOOT || ARDUINO_USB_MSC_ON_BOOT || ARDUINO_USB_DFU_ON_BOOT || ARDUINO_USB_MODE
    return mal(d, n, TXT(COMPILADO_CON_PUERTO_SERIE));
#else
    InfoUsb i;
    usb_hid_info(&i);
    if (!i.phy_teclado)
        return mal(d, n, TXT(LOS_CABLES_USB_DEL_CHIP_SIGUEN));
    if (i.descarga_forzada) return mal(d, n, TXT(ESTA_PUESTO_EL_AVISO_DE_ARRANCAR));
    snprintf(d, n, TXT(COMPILADO_SIN_PUERTO_SERIE),
             diag_reinicio_por_usb() ? TXT(LO_PIDIO_UN_ORDENADOR_POR_USB)
                                     : TXT(NO_LO_PIDIO_UN_ORDENADOR_POR_USB));
    return true;
#endif
}

// 3. Escribe lo que debe, con las dos distribuciones (las teclas, en la Pi también contra Linux, Windows y Android).
bool t_escribir(char *d, size_t n)
{
    Mentira *m = mentira_nueva();
    if (!m) return mal(d, n, TXT(NO_HAY_MEMORIA_PSRAM));
    PlanUsb p;
    const uint8_t S = HIDM_MAYUS, AG = HIDM_ALTGR;
    // Español: A b 1 ñ @ á (la á: tilde muerta + a)
    static const TeclaUsb ES[] = {{S, 0x04}, {0, 0x05}, {0, 0x1E}, {0, 0x33}, {AG, 0x1F}, {0, 0x34}, {0, 0x04}};
    if (!tu_planear(p, NO_T("Ab1ñ@á"), nullptr, false, DIST_ES)) return limpiar(), mal(d, n, TXT(NO_SE_PUDO_PREPARAR_ESPANOL));
    if (correr(*m, p, VEL_NORMAL) != ESC_HECHO) return limpiar(), mal(d, n, TXT(NO_TERMINO_DE_ESCRIBIR_ESPANOL));
    if (!iguales(*m, ES, sizeof(ES) / sizeof(ES[0]), d, n, TXT(ESPANOL))) return limpiar(), false;
    if (m->ult_mod || m->ult_tecla || m->intro) return limpiar(), mal(d, n, TXT(SE_QUEDO_UNA_TECLA_PULSADA_O));
    // Inglés (EE. UU.): A @ z ;
    static const TeclaUsb US[] = {{S, 0x04}, {S, 0x1F}, {0, 0x1D}, {0, 0x33}};
    m = mentira_nueva();
    if (!tu_planear(p, NO_T("A@z;"), nullptr, false, DIST_US)) return limpiar(), mal(d, n, TXT(NO_SE_PUDO_PREPARAR_INGLES));
    if (correr(*m, p, VEL_LENTA) != ESC_HECHO) return limpiar(), mal(d, n, TXT(NO_TERMINO_DE_ESCRIBIR_INGLES));
    if (!iguales(*m, US, sizeof(US) / sizeof(US[0]), d, n, TXT(INGLES))) return limpiar(), false;
    uint32_t lenta = m->reloj;
    m = mentira_nueva();
    if (!tu_planear(p, NO_T("A@z;"), nullptr, false, DIST_US) || correr(*m, p, VEL_NORMAL) != ESC_HECHO)
        return limpiar(), mal(d, n, TXT(NO_TERMINO_DE_ESCRIBIR_INGLES_2));
    if (m->reloj >= lenta) return limpiar(), mal(d, n, TXT(LENTA_NO_ES_MAS_LENTA_QUE_NORMAL));
    limpiar();
    snprintf(d, n, TXT(AB1N_A_EN_ESPANOL_Y_A_Z_EN));
    return true;
}

// 4. Nunca Intro; el Tab solo entre el usuario y la contraseña.
bool t_intro_tab(char *d, size_t n)
{
    Mentira *m = mentira_nueva();
    if (!m) return mal(d, n, TXT(NO_HAY_MEMORIA_PSRAM));
    PlanUsb p;
    if (!tu_planear(p, "usuario", NO_T("Falsa.Clave"), true, DIST_ES)) return limpiar(), mal(d, n, TXT(NO_SE_PUDO_PREPARAR));
    if (correr(*m, p, VEL_NORMAL) != ESC_HECHO) return limpiar(), mal(d, n, TXT(NO_TERMINO_DE_ESCRIBIR));
    unsigned tabs = 0, pos = 0;
    for (uint16_t i = 0; i < m->n; i++)
        if (m->puls[i].tecla == HIDT_TAB) {
            tabs++;
            pos = i;
        }
    if (tabs != 1 || pos != 7) return limpiar(), mal(d, n, TXT(TAB_EN_LA_TECLA_DEBE_HABER_1), tabs, pos + 1);
    if (m->intro) return limpiar(), mal(d, n, TXT(PULSO_INTRO));
    const char *malos[] = {"a\nb", "a\rb", "a\tb"};
    for (const char *t : malos) {
        if (tu_planear(p, t, nullptr, false, DIST_ES) && !p.imposibles)
            return limpiar(), mal(d, n, TXT(UN_SALTO_DE_LINEA_O_UN_TAB));
        EscritorUsb e;
        if (tu_empezar(e, p, VEL_NORMAL, false, 0)) return limpiar(), mal(d, n, TXT(EMPIEZA_A_ESCRIBIR_UN_TEXTO_CON));
    }
    // Y el teclado de verdad tampoco deja pasar un Intro aunque se lo pidan (lo rechaza antes de mandar nada).
    const SalidaUsb &real = usb_hid_salida();
    if (real.enviar(real.ctx, 0, HIDT_INTRO) || real.enviar(real.ctx, 0, HIDT_INTRO_N))
        return limpiar(), mal(d, n, TXT(EL_TECLADO_USB_DE_VERDAD_ACEPTA));
    limpiar();
    snprintf(d, n, TXT(UN_SOLO_TAB_ENTRE_USUARIO_Y));
    return true;
}

// 5. Lo que no existe en la distribución: avisa y no escribe nada. Los signos dudosos se cuentan (para el aviso).
bool t_imposibles(char *d, size_t n)
{
    PlanUsb p;
    if (!tu_planear(p, NO_T("año"), nullptr, false, DIST_US) || p.imposibles != 1) return tu_soltar_plan(p), mal(d, n, TXT(LA_N_EN_INGLES_NO_SE_RECHAZA));
    EscritorUsb e;
    if (tu_empezar(e, p, VEL_NORMAL, false, 0)) return mal(d, n, TXT(EMPIEZA_A_ESCRIBIR_UNA_N_EN));
    if (!tu_planear(p, NO_T("Falsa~1"), nullptr, false, DIST_ES) || p.dudosos != 1 || p.imposibles)
        return tu_soltar_plan(p), mal(d, n, TXT(LA_EN_ESPANOL_NO_SALE_COMO));
    tu_soltar_plan(p);
    if (!tu_planear(p, NO_T("Caballo.Puerta.Nube.Lento.Mar.27"), nullptr, false, DIST_US) || p.dudosos || p.imposibles)
        return tu_soltar_plan(p), mal(d, n, TXT(UNA_FACIL_DE_RECORDAR_NO_SALE));
    tu_soltar_plan(p);
    if (!tu_planear(p, TXT_PRUEBA_ES, nullptr, false, DIST_ES) || p.dudosos || p.imposibles)
        return tu_soltar_plan(p), mal(d, n, TXT(EL_TEXTO_DE_PRUEBA_EN_ESPANOL_NO));
    tu_soltar_plan(p);
    if (!tu_planear(p, TXT_PRUEBA_US, nullptr, false, DIST_US) || p.dudosos || p.imposibles)
        return tu_soltar_plan(p), mal(d, n, TXT(EL_TEXTO_DE_PRUEBA_EN_INGLES_NO));
    tu_soltar_plan(p);
    snprintf(d, n, TXT(LA_N_EN_INGLES_NO_SE_ESCRIBE_LA));
    return true;
}

// 6. El Bloq Mayús del ordenador se quita antes y se vuelve a poner después.
bool t_bloq(char *d, size_t n)
{
    Mentira *m = mentira_nueva();
    if (!m) return mal(d, n, TXT(NO_HAY_MEMORIA_PSRAM));
    m->bloq = 1;
    PlanUsb p;
    if (!tu_planear(p, NO_T("Ab"), nullptr, false, DIST_ES) || correr(*m, p, VEL_NORMAL) != ESC_HECHO)
        return limpiar(), mal(d, n, TXT(NO_TERMINO_DE_ESCRIBIR));
    static const TeclaUsb ESP[] = {{0, HIDT_BLOQ}, {HIDM_MAYUS, 0x04}, {0, 0x05}, {0, HIDT_BLOQ}};
    if (!iguales(*m, ESP, 4, d, n, TXT(CON_BLOQ_MAYUS))) return limpiar(), false;
    if (m->bloq != 1) return limpiar(), mal(d, n, TXT(EL_BLOQ_MAYUS_DEL_ORDENADOR_NO));
    // Si el ordenador no lo quita (su luz no cambia), no se escribe nada.
    m = mentira_nueva();
    m->bloq = 1;
    m->bloq_cambia = false;
    if (!tu_planear(p, NO_T("Ab"), nullptr, false, DIST_ES) || correr(*m, p, VEL_NORMAL) != ESC_FALLO_BLOQ)
        return limpiar(), mal(d, n, TXT(CON_UN_BLOQ_MAYUS_QUE_NO_SE));
    for (uint16_t i = 0; i < m->n; i++)
        if (m->puls[i].tecla != HIDT_BLOQ) return limpiar(), mal(d, n, TXT(CON_UN_BLOQ_MAYUS_QUE_NO_SE_2));
    limpiar();
    snprintf(d, n, TXT(BLOQ_MAYUS_AB_BLOQ_MAYUS_Y_QUEDA));
    return true;
}

// 7. Cancelar, quitar el cable y un ordenador que deja de recoger teclas: para y suelta todo.
bool t_parar(char *d, size_t n)
{
    Mentira *m = mentira_nueva();
    if (!m) return mal(d, n, TXT(NO_HAY_MEMORIA_PSRAM));
    PlanUsb p;
    EscritorUsb e;
    if (!tu_planear(p, NO_T("Falsa123"), nullptr, false, DIST_ES)) return limpiar(), mal(d, n, TXT(NO_SE_PUDO_PREPARAR));
    if (correr(*m, p, VEL_NORMAL, 3, &e) != ESC_CANCELADO) return limpiar(), mal(d, n, TXT(CANCELAR_NO_PARA));
    if (m->n != 3 || m->ult_tecla || m->ult_mod || e.plan.teclas)
        return limpiar(), mal(d, n, TXT(AL_CANCELAR_TECLAS), (unsigned)m->n, e.plan.teclas ? TXT(EL_PLAN_SIGUE_EN_LA_RAM) : TXT(UNA_TECLA_PULSADA));
    m = mentira_nueva();
    m->quitar_cable_en = 6;
    if (!tu_planear(p, NO_T("Falsa123"), nullptr, false, DIST_ES)) return limpiar(), mal(d, n, TXT(NO_SE_PUDO_PREPARAR));
    if (correr(*m, p, VEL_NORMAL, 0, &e) != ESC_DESCONECTADO || e.plan.teclas)
        return limpiar(), mal(d, n, TXT(AL_QUITAR_EL_CABLE_NO_PARA_O_EL));
    uint32_t inf = m->informes;
    m = mentira_nueva();
    m->fallar_desde = 5;
    if (!tu_planear(p, NO_T("Falsa123"), nullptr, false, DIST_ES)) return limpiar(), mal(d, n, TXT(NO_SE_PUDO_PREPARAR));
    if (correr(*m, p, VEL_NORMAL, 0, &e) != ESC_FALLO_ENVIO || e.plan.teclas)
        return limpiar(), mal(d, n, TXT(SI_EL_ORDENADOR_NO_RECOGE_LAS));
    limpiar();
    snprintf(d, n, TXT(CANCELAR_PARA_TRAS_3_TECLAS_Y), (unsigned long)inf);
    return true;
}

void nada_cb(lv_event_t *e) { (void)e; }

ResUsb s_res = RU_NO_EMPEZO;
bool s_res_llego = false;
char s_res_txt[120];
void fin_prueba(ResUsb r, const char *t)
{
    s_res = r;
    s_res_llego = true;
    snprintf(s_res_txt, sizeof(s_res_txt), "%s", t ? t : "");
}

bool esperar_fin(uint32_t max_ms)
{
    uint32_t t0 = millis();
    while (ui_usb_activo() && millis() - t0 < max_ms) {
        ui_usb_loop();
        delay(2);
    }
    return !ui_usb_activo();
}

// 8. La pantalla: cuenta atrás de 3 s encima de todo; cualquier tecla, Atrás o un toque cancelan; al acabar, escrito.
bool t_capa(char *d, size_t n)
{
    Mentira *m = mentira_nueva();
    if (!m) return mal(d, n, TXT(NO_HAY_MEMORIA_PSRAM));
    s_sal = &s_sal_m;
    lv_group_t *antes = entrada_grupo();
    s_res_llego = false;
    if (!ui_usb_escribir(NO_T("Falsa"), nullptr, TXT(PRUEBA), fin_prueba)) return limpiar(), mal(d, n, TXT(NO_EMPIEZA), s_res_txt);
    if (lv_obj_has_flag(s_capa, LV_OBJ_FLAG_HIDDEN) || entrada_grupo() != s_cap_grp || tu_segundos(s_esc, millis()) != 3)
        return limpiar(), mal(d, n, TXT(NO_SALE_LA_CUENTA_ATRAS_3_ENCIMA));
    // Una tecla (pasado el primer medio segundo) cancela.
    delay(GRACIA_MS + 60);
    ui_usb_loop();
    if (!ui_usb_activo()) return limpiar(), mal(d, n, TXT(SE_CANCELA_SOLA_SIN_TOCAR_NADA));
    entrada_marcar_actividad();
    ui_usb_loop();
    if (ui_usb_activo() || !s_res_llego || s_res != RU_CANCELADO || m->n)
        return limpiar(), mal(d, n, TXT(UNA_TECLA_NO_LA_CANCELA_O));
    if (entrada_grupo() != antes || !lv_obj_has_flag(s_capa, LV_OBJ_FLAG_HIDDEN))
        return limpiar(), mal(d, n, TXT(AL_CANCELAR_EL_TECLADO_NO_VUELVE));
    // Atrás también.
    s_res_llego = false;
    if (!ui_usb_escribir(NO_T("Falsa"), nullptr, TXT(PRUEBA), fin_prueba) || !ui_usb_atender(ACC_ATRAS) || ui_usb_activo() ||
        s_res != RU_CANCELADO)
        return limpiar(), mal(d, n, TXT(ATRAS_NO_LA_CANCELA));
    // Entera: sin la cuenta atrás (se salta), escribe y avisa.
    s_res_llego = false;
    if (!ui_usb_escribir(NO_T("Falsa"), NO_T("Clave"), TXT(PRUEBA), fin_prueba)) return limpiar(), mal(d, n, TXT(NO_EMPIEZA), s_res_txt);
    s_esc.t0 -= TU_CUENTA_MS;   // (la prueba no espera los 3 s)
    s_t_cuenta -= TU_CUENTA_MS;
    s_act = entrada_ultima_actividad();
    if (!esperar_fin(5000) || !s_res_llego || s_res != RU_HECHO)
        return limpiar(), mal(d, n, TXT(NO_TERMINA_DE_ESCRIBIR), s_res_txt);
    if (m->n != 11 || m->intro) return limpiar(), mal(d, n, TXT(ESCRIBIO_TECLAS_DEBIAN_SER_11), (unsigned)m->n);
    // Con signos dudosos, primero el aviso; «Cancelar» (el botón con el foco) no escribe nada.
    m = mentira_nueva();
    s_res_llego = false;
    if (!ui_usb_escribir(NO_T("Falsa~"), nullptr, TXT(PRUEBA), fin_prueba) || s_modo != CAPA_PREGUNTA ||
        lv_group_get_focused(s_cap_grp) != s_cap_no)
        return limpiar(), mal(d, n, TXT(CON_NO_AVISA_ANTES_O_EL_FOCO_NO));
    lv_event_send(s_cap_no, LV_EVENT_CLICKED, nullptr);
    if (ui_usb_activo() || s_res != RU_CANCELADO || m->n) return limpiar(), mal(d, n, TXT(CANCELAR_DEL_AVISO_NO_CANCELA));
    limpiar();
    snprintf(d, n, TXT(CUENTA_ATRAS_DE_3_S_ENCIMA_DE));
    return true;
}

// 9. Con la bóveda bloqueada no se escribe nada; sin ordenador no empieza y los botones se ven en gris.
bool t_bloqueada(char *d, size_t n)
{
    Mentira *m = mentira_nueva();
    if (!m) return mal(d, n, TXT(NO_HAY_MEMORIA_PSRAM));
    s_sal = &s_sal_m;
    s_prueba_bloqueada = true;
    s_res_llego = false;
    if (ui_usb_escribir(NO_T("Falsa"), nullptr, TXT(PRUEBA), fin_prueba) || ui_usb_activo() || s_res != RU_NO_EMPEZO || m->n)
        return limpiar(), mal(d, n, TXT(CON_LA_BOVEDA_BLOQUEADA_EMPIEZA));
    // Bloquear en mitad de la cuenta atrás la para.
    s_prueba_bloqueada = false;
    if (!ui_usb_escribir(NO_T("Falsa"), nullptr, TXT(PRUEBA), fin_prueba)) return limpiar(), mal(d, n, TXT(NO_EMPIEZA), s_res_txt);
    s_prueba_bloqueada = true;
    ui_usb_loop();
    if (ui_usb_activo() || m->n) return limpiar(), mal(d, n, TXT(BLOQUEAR_EN_MITAD_DE_LA_CUENTA));
    s_prueba_bloqueada = false;
    // Sin ordenador: no empieza, y un botón de escribir se pinta en gris (y en color al conectar).
    m->conectado = false;
    s_res_llego = false;
    if (ui_usb_escribir(NO_T("Falsa"), nullptr, TXT(PRUEBA), fin_prueba) || s_res != RU_NO_EMPEZO)
        return limpiar(), mal(d, n, TXT(SIN_ORDENADOR_EMPIEZA_A_ESCRIBIR));
    lv_obj_t *b = boton_texto(pantalla(pantalla_actual()).scr, nullptr, TXT(PRUEBA), nada_cb);
    ui_usb_boton(b);
    pintar_todo(false);
    bool gris = lv_color_to32(lv_obj_get_style_text_color(lv_obj_get_child(b, 0), 0)) == lv_color_to32(C_TEXTO2);
    m->conectado = true;
    pintar_todo(true);
    bool color = lv_color_to32(lv_obj_get_style_bg_color(b, 0)) == lv_color_to32(C_BOTON_USB);
    uint8_t antes = s_n_botones;
    lv_obj_del(b);
    bool fuera = s_n_botones == antes - 1;
    s_sal = nullptr;
    pintar_todo(ui_usb_conectado());
    if (!gris || !color || !fuera) return limpiar(), mal(d, n, TXT(LOS_BOTONES_NO_SE_PINTAN_EN_GRIS));
    limpiar();
    snprintf(d, n, TXT(BLOQUEADA_NO_EMPIEZA_Y_BLOQUEAR));
    return true;
}

// 10. Lo que se escribe va a la PSRAM y se borra tecla a tecla; la RAM interna no cambia.
bool t_memoria(char *d, size_t n)
{
    Mentira *m = mentira_nueva();
    if (!m) return mal(d, n, TXT(NO_HAY_MEMORIA_PSRAM));
    size_t int0 = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    PlanUsb p;
    if (!tu_planear(p, NO_T("Falsa.Clave.De.Prueba"), nullptr, false, DIST_ES)) return limpiar(), mal(d, n, TXT(NO_SE_PUDO_PREPARAR));
    if (!esp_ptr_external_ram(p.teclas)) return tu_soltar_plan(p), limpiar(), mal(d, n, TXT(EL_PLAN_NO_ESTA_EN_LA_PSRAM));
    EscritorUsb e;
    if (!tu_empezar(e, p, VEL_NORMAL, false, m->reloj)) return limpiar(), mal(d, n, TXT(NO_EMPIEZA_2));
    m->reloj += TU_CUENTA_MS;
    while (tu_activo(e) && e.escritas < 4) {
        tu_paso(e, s_sal_m, m->reloj);
        m->reloj += 5;
    }
    bool borradas = e.plan.teclas && e.plan.teclas[0].tecla == 0 && e.plan.teclas[3].tecla == 0 && e.plan.teclas[4].tecla != 0;
    tu_cancelar(e, s_sal_m);
    size_t int1 = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    limpiar();
    if (!borradas) return mal(d, n, TXT(LAS_TECLAS_YA_ESCRITAS_NO_SE));
    if (e.plan.teclas) return mal(d, n, TXT(AL_ACABAR_EL_PLAN_SIGUE_EN_LA));
    long dif = (long)int0 - (long)int1;
    if (dif > 256) return mal(d, n, TXT(LA_RAM_INTERNA_LIBRE_BAJO_BYTES), dif);
    snprintf(d, n, TXT(EL_PLAN_VA_EN_LA_PSRAM_CADA),
             -dif);
    return true;
}

// 11. Los ajustes (distribución y velocidad) se guardan en la NVS y vuelven como estaban.
bool t_ajustes(char *d, size_t n)
{
    uint8_t d0 = ajustes_usb_dist(), v0 = ajustes_usb_vel();
    bool r0 = ajustes_usb_natural();
    bool ok = ajustes_set_usb(DIST_US, VEL_LENTA, false) && ajustes_usb_dist() == DIST_US &&
              ajustes_usb_vel() == VEL_LENTA && !ajustes_usb_natural() &&
              ajustes_set_usb(DIST_ES, VEL_NORMAL, true) && ajustes_usb_dist() == DIST_ES &&
              ajustes_usb_vel() == VEL_NORMAL && ajustes_usb_natural();
    // Cambiar el idioma (Configuración → Idioma) no toca el teclado USB: solo lo elige el asistente inicial y
    // Configuración → Teclado USB. Se cambia al otro idioma y se vuelve (solo en la NVS: las pantallas no cambian).
    const AjusteIdioma i0 = ajustes_idioma();
    bool idioma_ok = true;
    if (ok && (i0 == AJ_IDIOMA_ES || i0 == AJ_IDIOMA_EN)) {
        bool cambio = ajustes_set_idioma(i0 == AJ_IDIOMA_EN ? AJ_IDIOMA_ES : AJ_IDIOMA_EN);
        bool igual = ajustes_usb_dist() == DIST_ES && ajustes_usb_vel() == VEL_NORMAL && ajustes_usb_natural();
        idioma_ok = ajustes_set_idioma(i0) && ajustes_idioma() == i0 && cambio && igual && ajustes_usb_dist() == DIST_ES;
    }
    bool vuelta = ajustes_set_usb(d0, v0, r0) && ajustes_usb_dist() == d0 && ajustes_usb_vel() == v0 &&
                  ajustes_usb_natural() == r0;
    if (!ok) return mal(d, n, TXT(LA_DISTRIBUCION_O_LA_VELOCIDAD));
    if (!idioma_ok) return mal(d, n, TXT(USB_EL_IDIOMA_CAMBIA_EL_TECLADO));
    if (!vuelta) return mal(d, n, TXT(NO_SE_PUDIERON_DEJAR_COMO));
    snprintf(d, n, TXT(SE_GUARDAN_EN_LA_NVS_CLAVE_USB_Y), d0 == DIST_US ? TXT(INGLES) : TXT(ESPANOL),
             v0 == VEL_LENTA ? TXT(LENTA) : TXT(NORMAL), r0 ? TXT(SI) : TXT(NO_MINUSCULA));
    return true;
}

// 12. Ritmo natural: la pausa entre teclas va al azar de la normal al doble; sin él, siempre la misma.
// Pausas entre las letras (sin modificadores) de una escritura en el ordenador de mentira, con el reloj de 1 en 1.
static bool pausas_ritmo(bool natural, uint32_t *mn, uint32_t *mx, uint32_t *suma, uint32_t *distintas,
                         uint16_t *cuantas)
{
    Mentira *m = mentira_nueva();
    if (!m) return false;
    PlanUsb p;
    // 104 letras sin Mayús ni AltGr: cada pausa = lo que tarda la tecla + la pausa hasta la siguiente.
    if (!tu_planear(p, NO_T("abcdefghijklmnopqrstuvwxyzabcdefghijklmnopqrstuvwxyzabcdefghijklmnopqrstuvwxyzabcdefghijklmnopqrstuvwxyz"),
                    nullptr, false, DIST_US))
        return false;
    if (correr(*m, p, VEL_NORMAL, 0, nullptr, natural, 1) != ESC_HECHO || m->n < 100) return false;
    uint32_t pt = tu_pausa_tecla(VEL_NORMAL);
    bool vista[256] = {false};
    *mn = UINT32_MAX;
    *mx = *suma = *distintas = 0;
    *cuantas = (uint16_t)(m->n - 1);
    for (uint16_t i = 1; i < m->n; i++) {
        uint32_t g = m->t_puls[i] - m->t_puls[i - 1];
        g = g > pt ? g - pt : 0;   // (solo la pausa entre teclas)
        *mn = g < *mn ? g : *mn;
        *mx = g > *mx ? g : *mx;
        *suma += g;
        if (g < 256 && !vista[g]) {
            vista[g] = true;
            (*distintas)++;
        }
    }
    return true;
}

bool t_ritmo(char *d, size_t n)
{
    uint32_t b = tu_pausa_entre(VEL_NORMAL);
    uint32_t mn, mx, suma, dist;
    uint16_t k;
    if (!pausas_ritmo(false, &mn, &mx, &suma, &dist, &k)) return limpiar(), mal(d, n, TXT(NO_TERMINO_DE_ESCRIBIR_INGLES));
    limpiar();
    if (mn != b || mx != b) return mal(d, n, TXT(SIN_RITMO_NATURAL_LAS_PAUSAS_NO), (unsigned)mn, (unsigned)mx);
    if (!pausas_ritmo(true, &mn, &mx, &suma, &dist, &k)) return limpiar(), mal(d, n, TXT(NO_TERMINO_DE_ESCRIBIR_INGLES));
    limpiar();
    if (mn < b || mx > 2 * b)
        return mal(d, n, TXT(CON_RITMO_NATURAL_UNA_PAUSA_SE), (unsigned)(mn < b ? mn : mx), (unsigned)b, (unsigned)(2 * b));
    if (dist < 8) return mal(d, n, TXT(CON_RITMO_NATURAL_LAS_PAUSAS_CASI), (unsigned)dist);
    // De media, la mitad más (1,5 veces); con 103 pausas, entre 1,3 y 1,7 veces salvo una mala suerte de 1 entre
    // millones.
    uint32_t media = (suma + k / 2) / k;
    if (media * 10 < b * 13 || media * 10 > b * 17)
        return mal(d, n, TXT(CON_RITMO_NATURAL_LA_MEDIA), (unsigned)media, (unsigned)(b * 13 / 10), (unsigned)(b * 17 / 10));
    snprintf(d, n, TXT(PAUSAS_DE_A_MS_MEDIA_SIN_RITMO), (unsigned)mn, (unsigned)mx, (unsigned)media, (unsigned)b,
             (unsigned)dist);
    return true;
}

// 13. Escribir un .txt (6.5): cada salto de línea, un Intro (solo aquí); aviso del editor y cuenta atrás de 5 s;
// el plan se rellena por trozos; cualquier tecla y bloquear lo paran; más de 5 minutos, se pregunta antes; un Tab
// no se escribe. Textos FALSOS.
bool t_txt(char *d, size_t n)
{
    Mentira *m = mentira_nueva();
    if (!m) return mal(d, n, TXT(NO_HAY_MEMORIA_PSRAM));
    s_sal = &s_sal_m;
    DistUsb dist = ajustes_usb_dist() == DIST_US ? DIST_US : DIST_ES;
    // Corto: tres líneas (una con CRLF). Antes, la cuenta atrás de 5 s con el aviso del editor.
    const char *corto = NO_T("Linea 1 falsa\nLinea 2\r\nFin.");
    InfoTxt inf;
    tu_txt_medir(corto, strlen(corto), dist, inf);
    s_res_llego = false;
    if (!ui_usb_escribir_txt(corto, strlen(corto), TXT(PRUEBA), fin_prueba) || s_modo != CAPA_ESCRIBIENDO)
        return limpiar(), mal(d, n, TXT(NO_EMPIEZA), s_res_txt);
    if (lv_obj_has_flag(s_capa, LV_OBJ_FLAG_HIDDEN) || strcmp(lv_label_get_text(s_cap_num), "5") != 0)
        return limpiar(), mal(d, n, TXT(TXT_NO_SALE_LA_CUENTA_ATRAS_5));
    s_esc.t0 -= TU_TXT_CUENTA_MS;   // (la prueba no espera los 5 s)
    s_t_cuenta -= TU_TXT_CUENTA_MS;
    s_act = entrada_ultima_actividad();
    if (!esperar_fin(5000) || !s_res_llego || s_res != RU_HECHO)
        return limpiar(), mal(d, n, TXT(NO_TERMINA_DE_ESCRIBIR), s_res_txt);
    if (m->intro || m->intros_txt != 2 || m->teclas != inf.teclas)
        return limpiar(), mal(d, n, TXT(TXT_TECLAS_E_INTRO_MAL), (unsigned)m->teclas, (unsigned)inf.teclas,
                              (unsigned)m->intros_txt);
    if (txt_usb()) return limpiar(), mal(d, n, TXT(TXT_LA_COPIA_SIGUE_EN_LA_PSRAM));
    // Largo (más que un trozo del plan): se rellena mientras escribe y llega entero.
    const unsigned LINEAS = 110;
    char *largo = (char *)mem_reservar(LINEAS * 16 + 1);
    if (!largo) return limpiar(), mal(d, n, TXT(NO_HAY_MEMORIA_PSRAM));
    size_t k = 0;
    for (unsigned i = 1; i <= LINEAS; i++) k += snprintf(largo + k, 17, NO_T("Linea %03u falsa\n"), i);
    tu_txt_medir(largo, k, dist, inf);
    m = mentira_nueva();
    s_res_llego = false;
    bool ok = inf.teclas > TU_TXT_TROZO && ui_usb_escribir_txt(largo, k, TXT(PRUEBA), fin_prueba);
    if (ok) {
        s_esc.t0 -= TU_TXT_CUENTA_MS;
        s_t_cuenta -= TU_TXT_CUENTA_MS;
        s_act = entrada_ultima_actividad();
        ok = esperar_fin(20000) && s_res_llego && s_res == RU_HECHO;
    }
    if (!ok) return mem_liberar(largo), limpiar(), mal(d, n, TXT(NO_TERMINA_DE_ESCRIBIR), s_res_txt);
    if (m->intro || m->intros_txt != LINEAS || m->teclas != inf.teclas)
        return mem_liberar(largo), limpiar(), mal(d, n, TXT(TXT_TECLAS_E_INTRO_MAL), (unsigned)m->teclas,
                                                   (unsigned)inf.teclas, (unsigned)m->intros_txt);
    uint32_t teclas_largo = inf.teclas;
    // Una tecla lo para a medias.
    m = mentira_nueva();
    s_res_llego = false;
    ok = ui_usb_escribir_txt(largo, k, TXT(PRUEBA), fin_prueba);
    if (ok) {
        s_esc.t0 -= TU_TXT_CUENTA_MS;
        s_t_cuenta -= TU_TXT_CUENTA_MS;
        s_act = entrada_ultima_actividad();
        for (int i = 0; i < 400 && ui_usb_activo() && m->teclas < 30; i++) {
            ui_usb_loop();
            delay(2);
        }
        entrada_marcar_actividad();
        ui_usb_loop();
    }
    uint32_t hasta = m->teclas;
    if (!ok || ui_usb_activo() || s_res != RU_CANCELADO || hasta < 30 || hasta >= teclas_largo || txt_usb())
        return mem_liberar(largo), limpiar(), mal(d, n, TXT(TXT_UNA_TECLA_NO_LO_PARA));
    // Bloquear lo para.
    m = mentira_nueva();
    ok = ui_usb_escribir_txt(largo, k, TXT(PRUEBA), fin_prueba);
    mem_liberar(largo);
    if (ok) {
        s_esc.t0 -= TU_TXT_CUENTA_MS;
        s_t_cuenta -= TU_TXT_CUENTA_MS;
        s_act = entrada_ultima_actividad();
        for (int i = 0; i < 400 && ui_usb_activo() && m->teclas < 10; i++) {
            ui_usb_loop();
            delay(2);
        }
        s_prueba_bloqueada = true;
        ui_usb_loop();
    }
    hasta = m->teclas;
    for (int i = 0; i < 20; i++) ui_usb_loop();
    s_prueba_bloqueada = false;
    if (!ok || ui_usb_activo() || m->teclas != hasta || hasta >= teclas_largo || txt_usb())
        return limpiar(), mal(d, n, TXT(TXT_BLOQUEAR_NO_LO_PARA));
    // Más de 5 minutos: primero pregunta (el foco en «Cancelar») y «Cancelar» no escribe nada.
    const size_t GRANDE = 24000;
    char *g = (char *)mem_reservar(GRANDE + 1);
    if (!g) return limpiar(), mal(d, n, TXT(NO_HAY_MEMORIA_PSRAM));
    for (size_t i = 0; i < GRANDE; i++) g[i] = (i % 61 == 60) ? '\n' : 'a';
    g[GRANDE] = 0;
    tu_txt_medir(g, GRANDE, dist, inf);
    uint32_t ms = tu_txt_ms(inf.teclas, (VelUsb)ajustes_usb_vel(), ajustes_usb_natural());
    m = mentira_nueva();
    s_res_llego = false;
    ok = ms > 5u * 60u * 1000u && ui_usb_escribir_txt(g, GRANDE, TXT(PRUEBA), fin_prueba) &&
         s_modo == CAPA_PREGUNTA && lv_group_get_focused(s_cap_grp) == s_cap_no;
    mem_liberar(g);
    if (!ok) return limpiar(), mal(d, n, TXT(TXT_MAS_DE_5_MIN_NO_PREGUNTA));
    lv_event_send(s_cap_no, LV_EVENT_CLICKED, nullptr);
    if (ui_usb_activo() || s_res != RU_CANCELADO || m->teclas || txt_usb())
        return limpiar(), mal(d, n, TXT(CANCELAR_DEL_AVISO_NO_CANCELA));
    // Un Tab: avisa antes (el foco en «Cancelar») y, con «Escribir», sale con la tecla Tab.
    const char *tab = NO_T("Linea 1\nLinea\t2\n");
    tu_txt_medir(tab, strlen(tab), dist, inf);
    m = mentira_nueva();
    s_res_llego = false;
    ok = ui_usb_escribir_txt(tab, strlen(tab), TXT(PRUEBA), fin_prueba) && s_modo == CAPA_PREGUNTA &&
         lv_group_get_focused(s_cap_grp) == s_cap_no && aviso_tiene(TXT(TXT_LLEVA_1_TABULADOR));
    if (ok) {
        lv_event_send(s_cap_si, LV_EVENT_CLICKED, nullptr);
        s_esc.t0 -= TU_TXT_CUENTA_MS;
        s_t_cuenta -= TU_TXT_CUENTA_MS;
        s_act = entrada_ultima_actividad();
        ok = esperar_fin(5000) && s_res_llego && s_res == RU_HECHO;
    }
    if (!ok || m->intro || m->tabs != 1 || m->teclas != inf.teclas || m->intros_txt != 2)
        return limpiar(), mal(d, n, TXT(TXT_EL_TAB_NO_AVISA_O_NO_SALE), (unsigned)m->tabs, (unsigned)m->teclas,
                              (unsigned)inf.teclas);
    // Un carácter que no sale con ninguna de las dos distribuciones («→»): dice cuál, en qué línea y en singular; el
    // foco en «Cancelar»; «Escribir el resto» escribe todo menos él y lo dice al acabar.
    const char *raro = NO_T("Linea 1\nA\xE2\x86\x92" "B\n");
    tu_txt_medir(raro, strlen(raro), dist, inf);
    m = mentira_nueva();
    s_res_llego = false;
    ok = inf.imposibles == 1 && ui_usb_escribir_txt(raro, strlen(raro), TXT(PRUEBA), fin_prueba) &&
         s_modo == CAPA_PREGUNTA && lv_group_get_focused(s_cap_grp) == s_cap_no;
    if (ok) {
        const char *a = lv_label_get_text(s_cap_txt);
        ok = strstr(a, NO_T("U+2192")) && strstr(a, TXT(CAR_FLECHA_DER)) && aviso_tiene(TXT(TXT_ESCRIBIR_EL_RESTO_1)) &&
             aviso_tiene(TXT(TXT_CAMBIAR_TECLADO)) &&
             !strcmp(lv_label_get_text(lv_obj_get_child(s_cap_si, 0)), TXT(ESCRIBIR_EL_RESTO));
        char esp[200];
        snprintf(esp, sizeof(esp), TXT(TXT_NO_SALE_1_CARACTER), dist == DIST_US ? TXT(INGLES_EE_UU) : TXT(ESPANOL_ESPANA),
                 NO_T(""), 2u);
        // (lo de después del carácter: «, en la línea 2.»)
        const char *cola = strrchr(esp, ',');
        ok = ok && cola && strstr(a, cola);
    }
    if (ok) {
        lv_event_send(s_cap_si, LV_EVENT_CLICKED, nullptr);
        s_esc.t0 -= TU_TXT_CUENTA_MS;
        s_t_cuenta -= TU_TXT_CUENTA_MS;
        s_act = entrada_ultima_actividad();
        ok = esperar_fin(5000) && s_res_llego && s_res == RU_HECHO && strstr(s_res_txt, TXT(TXT_SE_SALTO_1_CARACTER));
    }
    if (!ok || m->intro || m->teclas != inf.teclas || m->intros_txt != 2)
        return limpiar(), mal(d, n, TXT(TXT_EL_CARACTER_QUE_NO_SALE_MAL), (unsigned)m->teclas, (unsigned)inf.teclas);
    // Dos que no salen: en plural; «Cancelar» no escribe nada.
    const char *raros = NO_T("A\xE2\x86\x92" "B\xE2\x86\x92");
    m = mentira_nueva();
    s_res_llego = false;
    ok = ui_usb_escribir_txt(raros, strlen(raros), TXT(PRUEBA), fin_prueba) && s_modo == CAPA_PREGUNTA &&
         aviso_tiene(TXT(TXT_ESCRIBIR_EL_RESTO_N));
    if (ok) lv_event_send(s_cap_no, LV_EVENT_CLICKED, nullptr);
    if (!ok || ui_usb_activo() || s_res != RU_CANCELADO || m->teclas)
        return limpiar(), mal(d, n, TXT(TXT_EL_CARACTER_QUE_NO_SALE_MAL), (unsigned)m->teclas, 0u);
    // El nombre del carácter: «ñ» con su código (la pantalla la tiene); uno con nombre, siempre con él; sin letra ni
    // nombre, qué clase de carácter es; un byte que no es UTF-8, dicho así.
    {
        struct {
            uint32_t cp;
            const char *debe;
        } const CASOS[] = {
            {0x00F1, NO_T("«\xC3\xB1» (U+00F1)")}, {0x2103, TXT(CAR_CELSIUS)}, {0x2019, TXT(CAR_COMILLA_SIMPLE_CIERRA)},
            {0x00A0, TXT(CAR_ESPACIO_DURO)},       {0x4E2D, TXT(CAR_SIN_LETRA)}, {0x1F600, TXT(CAR_EMOJI)},
            {0x0007, TXT(CAR_CONTROL)},            {0xFFFD, TXT(CAR_BYTE_MALO)},
        };
        for (const auto &c : CASOS) {
            char b[96], cod[12];
            nombre_caracter(c.cp, b, sizeof(b));
            snprintf(cod, sizeof(cod), NO_T("U+%04X"), (unsigned)c.cp);
            if (!strstr(b, c.debe) || (c.cp != 0xFFFD && !strstr(b, cod)))
                return limpiar(), mal(d, n, TXT(TXT_NOMBRE_CARACTER_MAL), (unsigned)c.cp);
        }
    }
    // Un aviso largo (un carácter que no sale, un Tab y, con el teclado español, un signo dudoso): un párrafo por
    // idea, todos en el grupo antes de los botones (la bola y W/S los recorren); el primero, arriba del todo; cada
    // uno se puede llevar a la vista dentro de su caja, y los botones quedan siempre abajo, en la pantalla y sin
    // taparlos.
    // («℃» se hace aquí con su número: la letra de la pantalla no lo tiene a propósito, para probar su nombre.)
    char av_largo[48], cel[5] = {0};
    utf8_codificar(0x2103, cel);
    snprintf(av_largo, sizeof(av_largo), NO_T("Hoy 20%s\tbien ~ ^\nLinea 2\n"), cel);
    m = mentira_nueva();
    s_res_llego = false;
    ok = ui_usb_escribir_txt(av_largo, strlen(av_largo), TXT(PRUEBA), fin_prueba) && s_modo == CAPA_PREGUNTA &&
         lv_group_get_focused(s_cap_grp) == s_cap_no && aviso_tiene(TXT(CAR_CELSIUS)) && aviso_tiene(NO_T("U+2103")) &&
         aviso_tiene(TXT(TXT_LLEVA_1_TABULADOR));
    if (ok) {
        lv_obj_t *c = caja_aviso();
        lv_obj_update_layout(s_capa);
        uint32_t np = lv_obj_get_child_cnt(c);
        lv_obj_t *bp = boton_parecidos(), *ba = boton_atras_capa();
        bool con_p = !lv_obj_has_flag(lv_obj_get_parent(bp), LV_OBJ_FLAG_HIDDEN);   // («℃» tiene parecido: «ºC»)
        // En el grupo: «Atrás», los párrafos, «Escribir con parecidos», «Escribir el resto» y «Cancelar».
        ok = np >= 4 && con_p && lv_group_get_obj_count(s_cap_grp) == np + 4;
        lv_area_t ac, asi, ano, ap, abp, aba;
        lv_obj_get_coords(c, &ac);
        lv_obj_get_coords(s_cap_si, &asi);
        lv_obj_get_coords(s_cap_no, &ano);
        lv_obj_get_coords(s_cap_txt, &ap);
        lv_obj_get_coords(bp, &abp);
        lv_obj_get_coords(ba, &aba);
        // «Atrás» arriba, encima del texto; abajo, «Escribir con parecidos» y debajo los otros dos, en la pantalla.
        ok = ok && aba.y1 >= 0 && aba.y2 <= ac.y1 && ap.y1 >= ac.y1 && abp.y1 >= ac.y2 && asi.y1 >= abp.y2 &&
             ano.y1 >= abp.y2 && asi.y2 < 240 && ano.y2 < 240 && !lv_obj_has_flag(s_cap_si, LV_OBJ_FLAG_HIDDEN);
        // De párrafo en párrafo, bajando: cada uno se ve desde su principio y, si no cabe en la caja, S (por el
        // mismo camino que una tecla de verdad) lo recorre hasta su final antes de pasar al siguiente. Al acabar, W
        // sube por el último hasta su principio. Los botones, siempre abajo y en la pantalla.
        lv_group_focus_obj(ba);
        lv_obj_t *l = nullptr;
        lv_coord_t alto_vista = lv_area_get_height(&ac) - lv_obj_get_style_pad_top(c, LV_PART_MAIN) -
                                lv_obj_get_style_pad_bottom(c, LV_PART_MAIN);   // (lo que se ve: sin el margen)
        for (uint32_t i = 0; ok && i < np; i++) {
            l = lv_obj_get_child(c, (int32_t)i);
            lv_group_focus_next(s_cap_grp);
            lv_obj_update_layout(s_capa);
            lv_obj_get_coords(l, &ap);
            bool cabe = lv_area_get_height(&ap) <= alto_vista;
            ok = lv_group_get_focused(s_cap_grp) == l && ap.y1 >= ac.y1 - 1 && ap.y1 < ac.y2 &&
                 (!cabe || ap.y2 <= ac.y2 + 1);
            int pasos = 0;
            while (ok && pasos < 40 && entrada_prueba_tecla('s') == 0) {
                lv_obj_update_layout(s_capa);
                pasos++;
            }
            lv_obj_get_coords(l, &ap);
            lv_obj_get_coords(s_cap_si, &asi);
            ok = ok && pasos < 40 && (cabe ? pasos == 0 : pasos > 0) && ap.y2 <= ac.y2 + 1 && ap.y2 > ac.y1 &&
                 asi.y1 >= ac.y2 && asi.y2 < 240;
        }
        if (ok) {
            int pasos = 0;
            while (pasos < 40 && entrada_prueba_tecla('w') == 0) {
                lv_obj_update_layout(s_capa);
                pasos++;
            }
            lv_obj_get_coords(l, &ap);
            ok = pasos < 40 && ap.y1 >= ac.y1 - 1 && ap.y1 < ac.y2;
        }
        // Desde «Cancelar», la siguiente es «Atrás» y luego el primer párrafo (vuelta a empezar).
        lv_group_focus_obj(s_cap_no);
        lv_group_focus_next(s_cap_grp);
        ok = ok && lv_group_get_focused(s_cap_grp) == ba;
        lv_group_focus_next(s_cap_grp);
        ok = ok && lv_group_get_focused(s_cap_grp) == s_cap_txt;
        lv_group_focus_obj(s_cap_no);
        lv_event_send(s_cap_no, LV_EVENT_CLICKED, nullptr);
        ok = ok && !ui_usb_activo() && s_res == RU_CANCELADO && !m->teclas && lv_obj_get_child_cnt(c) == 1;
    }
    if (!ok) return limpiar(), mal(d, n, TXT(TXT_AVISO_LARGO_MAL));
    // Salir del aviso: el botón «Atrás» y la tecla de retroceso (por el mismo camino que una tecla de verdad, con el
    // foco en un párrafo, en «Cancelar» y en «Atrás») lo cierran sin escribir nada y vuelven a donde se estaba.
    {
        const char *aviso = NO_T("Linea 1\nA\xE2\x86\x92" "B\n");
        lv_obj_t *const FOCOS[] = {nullptr, s_cap_txt, s_cap_no, nullptr};   // 0: el botón; 3: «Atrás» con el foco
        const char *const NOMBRE[] = {NO_T("Atras (clic)"), NO_T("parrafo"), NO_T("Cancelar"), NO_T("Atras")};
        for (int i = 0; i < 4; i++) {
            m = mentira_nueva();
            s_res_llego = false;
            ok = ui_usb_escribir_txt(aviso, strlen(aviso), TXT(PRUEBA), fin_prueba) && s_modo == CAPA_PREGUNTA &&
                 entrada_grupo() == s_cap_grp;
            if (ok && i == 0) {
                lv_event_send(boton_atras_capa(), LV_EVENT_CLICKED, nullptr);
            } else if (ok) {
                lv_group_focus_obj(i == 3 ? boton_atras_capa() : FOCOS[i]);
                entrada_tomar_accion();   // (nada pendiente de antes)
                uint32_t k = entrada_prueba_tecla(LV_KEY_BACKSPACE);
                Accion a = entrada_tomar_accion();
                ok = k == 0 && a == ACC_ATRAS && ui_usb_atender(a);
            }
            ok = ok && !ui_usb_activo() && s_modo == CAPA_CERRADA && s_res_llego && s_res == RU_CANCELADO &&
                 !m->teclas && entrada_grupo() != s_cap_grp;
            if (!ok) return limpiar(), mal(d, n, TXT(TXT_ATRAS_O_RETROCESO_NO_SALE), NOMBRE[i]);
        }
    }
    // «Escribir con parecidos»: «°» → «º» (español) u «o» (inglés), las comillas curvas → rectas. Escribe lo que
    // mide tu_txt_medir con parecidos y al acabar dice cuántos cambió. (Lo que no tiene parecido se salta igual: lo
    // prueba la Raspberry; aquí no, para que el resultado quepa en s_res_txt.)
    {
        // (Las comillas curvas, con su número: la letra de la pantalla no las tiene.)
        char raro2[32], ca[5] = {0}, cc[5] = {0};
        utf8_codificar(0x201C, ca);
        utf8_codificar(0x201D, cc);
        snprintf(raro2, sizeof(raro2), NO_T("N\xC2\xB0" "2 %shola%s\n"), ca, cc);
        InfoTxt ip;
        tu_txt_medir(raro2, strlen(raro2), dist, ip, true);
        m = mentira_nueva();
        s_res_llego = false;
        ok = ui_usb_escribir_txt(raro2, strlen(raro2), TXT(PRUEBA), fin_prueba) && s_modo == CAPA_PREGUNTA &&
             !lv_obj_has_flag(lv_obj_get_parent(boton_parecidos()), LV_OBJ_FLAG_HIDDEN) &&
             lv_group_get_focused(s_cap_grp) == s_cap_no && ip.cambiados == 3 && ip.imposibles == 0;
        if (ok) {
            lv_event_send(boton_parecidos(), LV_EVENT_CLICKED, nullptr);
            s_esc.t0 -= TU_TXT_CUENTA_MS;
            s_t_cuenta -= TU_TXT_CUENTA_MS;
            s_act = entrada_ultima_actividad();
            char esp[120];
            snprintf(esp, sizeof(esp), TXT(TXT_SE_CAMBIARON_N_PARECIDOS), 3u);
            ok = esperar_fin(5000) && s_res_llego && s_res == RU_HECHO && strstr(s_res_txt, esp);
        }
        if (!ok || m->intro || m->teclas != ip.teclas || m->intros_txt != 1)
            return limpiar(), mal(d, n, TXT(TXT_PARECIDOS_MAL), (unsigned)m->teclas, (unsigned)ip.teclas);
    }
    limpiar();
    snprintf(d, n, TXT(TXT_TODO_BIEN_RESUMEN), (unsigned)LINEAS, (unsigned)teclas_largo, (unsigned)(ms / 60000u));
    return true;
}

}  // namespace

const Prueba PRUEBAS_USB[] = {
    {TX_SOLO_UN_TECLADO_LO_QUE_VE_EL, 0, t_descriptor},
    {TX_NADIE_PUEDE_REINICIARLO_NI, 0, t_sin_serie},
    {TX_ESCRIBE_LO_QUE_DEBE_ESPANOL_E, 0, t_escribir},
    {TX_NUNCA_PULSA_INTRO_EL_TAB_SOLO, 0, t_intro_tab},
    {TX_LETRAS_IMPOSIBLES_Y_SIGNOS, 0, t_imposibles},
    {TX_BLOQ_MAYUS_DEL_ORDENADOR_SE, 0, t_bloq},
    {TX_CANCELAR_QUITAR_EL_CABLE_Y, 0, t_parar},
    {TX_LA_CUENTA_ATRAS_CUALQUIER_TECLA, 0, t_capa},
    {TX_BLOQUEADA_O_SIN_ORDENADOR_NO, 0, t_bloqueada},
    {TX_LO_QUE_SE_ESCRIBE_EN_LA_PSRAM_Y, 0, t_memoria},
    {TX_DISTRIBUCION_Y_VELOCIDAD_EN_LA, 0, t_ajustes},
    {TX_RITMO_NATURAL_PAUSAS_AL_AZAR, 0, t_ritmo},
    {TX_ESCRIBIR_UN_TXT_INTRO_EN_CADA, 0, t_txt},
};
const size_t N_PRUEBAS_USB = sizeof(PRUEBAS_USB) / sizeof(PRUEBAS_USB[0]);

void ui_usb_prueba_limpiar() { limpiar(); }

// Para las pruebas de Notas y Contraseñas (ui_bd.cpp): los botones de escribir del editor y de «Cambiar la contraseña»,
// con el ordenador de mentira (nunca el de verdad).
bool ui_usb_prueba_mentira(bool poner)
{
    if (!poner) {
        limpiar();
        return true;
    }
    ui_usb_cancelar();
    if (!mentira_nueva()) return false;
    s_sal = &s_sal_m;
    return true;
}

bool ui_usb_prueba_terminar(uint32_t max_ms)
{
    if (s_modo != CAPA_ESCRIBIENDO || !s_sal) return false;
    s_esc.t0 -= TU_TXT_CUENTA_MS;   // (la prueba no espera la cuenta atrás: 3 s, o 5 s con un .txt)
    s_t_cuenta -= TU_TXT_CUENTA_MS;
    s_act = entrada_ultima_actividad();
    return esperar_fin(max_ms);
}

// Lo que le llegó al ordenador de mentira al escribir un .txt: teclas, Intro de los saltos de línea y Tab.
void ui_usb_prueba_txt_recibido(uint32_t *teclas, uint32_t *intros, uint32_t *tabs, bool *intro_malo)
{
    *teclas = s_m ? s_m->teclas : 0;
    *intros = s_m ? s_m->intros_txt : 0;
    *tabs = s_m ? s_m->tabs : 0;
    *intro_malo = s_m && s_m->intro;
}

const char *ui_usb_prueba_aviso() { return s_modo == CAPA_PREGUNTA ? lv_label_get_text(s_cap_txt) : nullptr; }

const char *ui_usb_prueba_boton_si()
{
    return s_modo == CAPA_PREGUNTA ? lv_label_get_text(lv_obj_get_child(s_cap_si, 0)) : nullptr;
}

bool ui_usb_prueba_si()
{
    if (s_modo != CAPA_PREGUNTA) return false;
    lv_event_send(s_cap_si, LV_EVENT_CLICKED, nullptr);
    return s_modo == CAPA_ESCRIBIENDO;
}

uint16_t ui_usb_prueba_recibido(int *pos_tab, uint8_t *tabs, bool *intro)
{
    *pos_tab = -1;
    *tabs = 0;
    *intro = s_m && s_m->intro;
    if (!s_m) return 0;
    for (uint16_t i = 0; i < s_m->n; i++) {
        if (s_m->puls[i].tecla != HIDT_TAB) continue;
        if (*pos_tab < 0) *pos_tab = i;
        (*tabs)++;
    }
    return s_m->n;
}
