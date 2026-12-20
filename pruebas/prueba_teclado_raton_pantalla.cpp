// prueba_teclado_raton_pantalla.cpp — La pantalla «Teclado y ratón» (src/ui_teclado_raton.cpp) con LVGL DE VERDAD
// en la Raspberry Pi (ver prueba_teclado_raton.sh). Recorre lo mismo que el T-Deck:
//  - el arranque: crear_pantallas_tr() la primera vez, con la memoria nueva llena de basura (como la PSRAM del
//    T-Deck, que no viene a cero). Así se colgaba la v0.7.15 al arrancar (paso 8: pantallas);
//  - rehacer las pantallas (idioma, letra grande, bloquear) como reconstruir_ahora(): sin al_ocultar;
//  - abrir la pantalla, dejar pasar el tiempo, bloquear, y las pruebas del aparato (Diagnóstico) en los dos idiomas.
// Lo que en el T-Deck dan ui.cpp, entrada.cpp, ajustes.cpp y usb_hid_esp.cpp aquí son versiones mínimas con las
// mismas medidas y el mismo comportamiento que usa esta pantalla.
#include <lvgl.h>
#include <initializer_list>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/random.h>
#include "ajustes.h"
#include "crypto.h"
#include "autoprueba.h"
#include "entrada.h"
#include "iconos.h"
#include "idioma.h"
#include "textos.h"
#include "ui_interno.h"
#include "usb_hid_esp.h"
#include "pasar_pruebas.h"
LV_FONT_DECLARE(font_iconos_26);

// --- Memoria: nueva = basura, como la del T-Deck ------------------------------------------------------------------
extern "C" void *prueba_basura_malloc(size_t n)
{
    void *p = malloc(n ? n : 1);
    if (p) memset(p, 0xA5, n);   // (un puntero leído de aquí es 0xA5A5…: fuera de la memoria, como en el T-Deck)
    return p;
}
static uint32_t s_ms = 1000;
extern "C" uint32_t millis(void) { return s_ms; }
extern "C" {
void *lv_mem_seguro_reservar(size_t n) { return prueba_basura_malloc(n); }
void lv_mem_seguro_liberar(void *p) { free(p); }
void *lv_mem_seguro_redimensionar(void *p, size_t n) { return realloc(p, n); }
void lv_fallo_lvgl(void)
{
    fprintf(stderr, "LVGL detectó un fallo (assert)\n");
    abort();
}
void lv_mem_seguro_uso(LvMemUso *u) { memset(u, 0, sizeof(*u)); }
}

// --- Azar y reloj para el escritor USB (en el T-Deck, el TRNG) -----------------------------------------------------
bool trng_llenar(void *buf, size_t n) { return getrandom(buf, n, 0) == (ssize_t)n; }
uint32_t cripto_ms() { return s_ms; }

// --- Lo de ajustes.cpp -------------------------------------------------------------------------------------------
static ConfigAcc s_acc = {1, 1, 1, 1, 1, 1, 0, 1, 600, 0};
const ConfigAcc &ajustes_acc() { return s_acc; }
static uint8_t s_dist = DIST_ES;
uint8_t ajustes_usb_dist() { return s_dist; }

// --- Lo de entrada.cpp (solo el modo HID, igual que el de verdad) ------------------------------------------------
static bool s_hid = false;
static uint32_t s_cola[64];
static int s_n_cola = 0;
static Accion s_accion = ACC_NINGUNA;
static int32_t s_dx, s_dy;
static int8_t s_boton = -1;
void entrada_set_hid(bool si)
{
    s_hid = si;
    s_n_cola = 0;
    s_dx = s_dy = 0;
    s_boton = -1;
}
bool entrada_hid() { return s_hid; }
uint32_t entrada_hid_tomar_tecla()
{
    if (!s_hid || !s_n_cola) return 0;
    uint32_t k = s_cola[0];
    memmove(s_cola, s_cola + 1, sizeof(s_cola[0]) * (size_t)--s_n_cola);
    return k;
}
void entrada_hid_bola(int32_t *dx, int32_t *dy, bool *abajo)
{
    *dx = s_dx;
    *dy = s_dy;
    s_dx = s_dy = 0;
    *abajo = s_boton == 1;
}
uint32_t entrada_prueba_tecla_hid(uint32_t k)
{
    if (!s_hid) return k;
    if (k == LV_KEY_ESC) s_accion = ACC_SALIR;   // Alt+C sigue siendo Salir
    else if (k != LV_KEY_NEXT && k != LV_KEY_PREV && s_n_cola < 64) s_cola[s_n_cola++] = k;
    return 0;
}
void entrada_prueba_bola(int32_t dx, int32_t dy, int8_t boton)
{
    s_dx += dx;
    s_dy += dy;
    if (boton >= 0) s_boton = boton;
}
bool entrada_prueba_gesto_atras_hid() { return !s_hid; }
Accion entrada_tomar_accion()
{
    Accion a = s_accion;
    s_accion = ACC_NINGUNA;
    return a;
}

// --- Lo de usb_hid_esp.cpp: sin cable (el envío libre solo con la pantalla abierta) --------------------------------
static bool s_libre = false;
void usb_hid_libre(bool si) { s_libre = si; }
bool usb_hid_libre_activo() { return s_libre; }
bool usb_hid_hay_raton() { return true; }
static bool l_con(void *) { return false; }
static bool l_tec(void *, uint8_t, uint8_t) { return false; }
static bool l_rat(void *, uint8_t, int8_t, int8_t, int8_t, int8_t) { return false; }
static const SalidaHid S_LIBRE = {nullptr, l_con, l_tec, l_rat};
const SalidaHid &usb_hid_salida_libre() { return S_LIBRE; }
bool usb_hid_info(InfoUsb *out)
{
    *out = InfoUsb();
    out->interfaces = out->hid = out->teclados = out->ratones = 1;
    return true;
}

// --- Lo de ui.cpp y ui_usb.cpp (mismas medidas) ---------------------------------------------------------------------
lv_style_t st_tarjeta, st_tarjeta_foco, st_fila_foco;
const lv_font_t *fuente(RolTexto r)
{
    bool g = s_acc.letra_grande;
    return r == T_PEQ ? (g ? &font_es_14 : &font_es_12) : r == T_NORMAL ? (g ? &font_es_18 : &font_es_14)
                                                                         : (g ? &font_es_22 : &font_es_18);
}
lv_coord_t alto_fila() { return s_acc.letra_grande ? 46 : 40; }
static Pantalla s_p[P_N];
Pantalla &pantalla(PantallaId id) { return s_p[id]; }
static PantallaId s_actual = P_UT_TR;
void mostrar(PantallaId id) { s_actual = id; }
PantallaId pantalla_actual() { return s_actual; }
bool pantalla_publica(PantallaId id) { return id == P_UT_TR && ui_tr_desde_login(); }   // como en ui_auth.cpp
Pantalla &nueva_pantalla(PantallaId id, PantallaId padre)
{
    Pantalla &p = s_p[id];
    p.scr = lv_obj_create(nullptr);
    lv_obj_clear_flag(p.scr, LV_OBJ_FLAG_SCROLLABLE);
    p.grp = lv_group_create();
    p.padre = padre;
    return p;
}
lv_obj_t *cabecera(Pantalla &p, const char *icono, const char *titulo, lv_color_t color, lv_obj_t **titulo_out)
{
    bool grande = s_acc.atras_grande;
    lv_obj_t *barra = lv_obj_create(p.scr);
    lv_obj_remove_style_all(barra);
    lv_obj_set_size(barra, 320, 40);
    lv_obj_clear_flag(barra, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *btn = lv_btn_create(barra);
    lv_obj_set_size(btn, grande ? 100 : 44, grande ? 34 : 32);
    lv_obj_align(btn, LV_ALIGN_LEFT_MID, 4, 0);
    lv_obj_t *l = lv_label_create(btn);
    lv_obj_set_style_text_font(l, &font_es_18, 0);
    lv_label_set_text(l, grande ? "Atrás" : LV_SYMBOL_LEFT);
    lv_obj_center(l);
    lv_coord_t x = grande ? 112 : 96;
    if (!grande) {
        lv_obj_t *ico = lv_label_create(barra);
        lv_obj_set_style_text_font(ico, &font_iconos_26, 0);
        lv_obj_set_style_text_color(ico, color, 0);
        lv_label_set_text(ico, icono);
        lv_obj_align(ico, LV_ALIGN_LEFT_MID, 58, 0);
    }
    lv_obj_t *t = lv_label_create(barra);
    lv_obj_set_style_text_font(t, &font_es_18, 0);
    lv_obj_set_width(t, 320 - x - 4);
    lv_label_set_long_mode(t, LV_LABEL_LONG_CLIP);
    lv_label_set_text(t, titulo);
    lv_obj_align(t, LV_ALIGN_LEFT_MID, x, 1);
    if (titulo_out) *titulo_out = t;
    return btn;
}
lv_obj_t *cuerpo(Pantalla &p, bool con_campos)
{
    lv_obj_t *c = lv_obj_create(p.scr);
    lv_obj_remove_style_all(c);
    lv_obj_set_size(c, 320, 200);
    lv_obj_set_pos(c, 0, 40);
    lv_obj_set_flex_flow(c, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_hor(c, 10, 0);
    lv_obj_set_style_pad_top(c, 6, 0);
    lv_obj_set_style_pad_bottom(c, con_campos ? 12 : 8, 0);
    lv_obj_set_style_pad_row(c, 6, 0);
    lv_obj_set_scroll_dir(c, LV_DIR_VER);
    return c;
}
lv_obj_t *parrafo(lv_obj_t *padre, RolTexto rol, lv_color_t color, const char *txt)
{
    lv_obj_t *l = lv_label_create(padre);
    lv_obj_set_width(l, LV_PCT(100));
    lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(l, fuente(rol), 0);
    lv_obj_set_style_text_color(l, color, 0);
    lv_label_set_text(l, txt);
    return l;
}
lv_obj_t *boton_texto(lv_obj_t *padre, lv_group_t *g, const char *texto, lv_event_cb_t cb, void *dato)
{
    lv_obj_t *b = lv_btn_create(padre);
    lv_obj_set_height(b, alto_fila() - 4);
    lv_obj_set_width(b, LV_SIZE_CONTENT);
    lv_obj_set_style_pad_hor(b, 14, 0);
    lv_obj_t *l = lv_label_create(b);
    lv_obj_set_style_text_font(l, fuente(T_NORMAL), 0);
    lv_label_set_text(l, texto);
    lv_obj_center(l);
    lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, dato);
    if (g) lv_group_add_obj(g, b);
    return b;
}
void ui_usb_icono_cabecera(lv_obj_t *titulo)
{
    lv_obj_set_width(titulo, lv_obj_get_style_width(titulo, LV_PART_MAIN) - 34);
    lv_obj_t *i = lv_label_create(lv_obj_get_parent(titulo));
    lv_obj_set_style_text_font(i, &font_iconos_26, 0);
    lv_label_set_text(i, ICO_USB);
    lv_obj_align(i, LV_ALIGN_RIGHT_MID, -8, 0);
}

// Como reconstruir_ahora() de ui.cpp: las pantallas nuevas se crean con las viejas aún vivas (sin al_ocultar) y
// después se borran las viejas.
static void rehacer()
{
    Pantalla viejas[P_N];
    for (int i = 0; i < P_N; i++) {
        viejas[i] = s_p[i];
        s_p[i] = Pantalla();
    }
    crear_pantallas_tr();
    if (s_p[P_UT_TR].scr) lv_scr_load(s_p[P_UT_TR].scr);
    for (int i = 0; i < P_N; i++) if (viejas[i].grp) lv_group_del(viejas[i].grp);
    for (int i = 0; i < P_N; i++) if (viejas[i].scr) lv_obj_del(viejas[i].scr);
}

// --- Pantalla de mentira ---------------------------------------------------------------------------------------------
static lv_color_t s_buf[320 * 40];
static void volcar(lv_disp_drv_t *d, const lv_area_t *, lv_color_t *) { lv_disp_flush_ready(d); }
static void pasar(uint32_t ms)   // deja pasar el tiempo, de 10 en 10 ms (como el bucle del T-Deck)
{
    for (uint32_t t = 0; t < ms; t += 10) {
        s_ms += 10;
        lv_timer_handler();
    }
}
static int contar_timers()
{
    int n = 0;
    for (lv_timer_t *t = lv_timer_get_next(nullptr); t; t = lv_timer_get_next(t)) n++;
    return n;
}

static int g_pruebas = 0, g_fallos = 0;
static void comprobar(const char *nombre, bool ok)
{
    g_pruebas++;
    if (!ok) g_fallos++;
    printf("  %s %s\n", ok ? "OK  " : "MAL ", nombre);
}

// Ningún botón se sale de la pantalla por los lados (ni con la letra grande).
static bool dentro(lv_obj_t *o)
{
    lv_area_t a;
    lv_obj_get_coords(o, &a);
    if (lv_obj_check_type(o, &lv_btn_class) && !lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN) && (a.x1 < 0 || a.x2 >= 320))
        return false;
    for (uint32_t i = 0; i < lv_obj_get_child_cnt(o); i++)
        if (!dentro(lv_obj_get_child(o, (int32_t)i))) return false;
    return true;
}

static void al_fallar(int)
{
    printf("\n  MAL  La pantalla «Teclado y ratón» se ha colgado (en el T-Deck: fallo al arrancar o al abrirla)\n");
    fflush(stdout);
    _exit(1);
}

int main()
{
    signal(SIGSEGV, al_fallar);
    signal(SIGBUS, al_fallar);
    lv_init();
    static lv_disp_draw_buf_t db;
    lv_disp_draw_buf_init(&db, s_buf, nullptr, 320 * 40);
    static lv_disp_drv_t dd;
    lv_disp_drv_init(&dd);
    dd.hor_res = 320;
    dd.ver_res = 240;
    dd.flush_cb = volcar;
    dd.draw_buf = &db;
    lv_disp_drv_register(&dd);
    idioma_poner(IDIOMA_ES);

    printf("La pantalla «Teclado y ratón» con LVGL de verdad (memoria nueva con basura, como en el T-Deck)\n");
    int timers0 = contar_timers();
    crear_pantallas_tr();   // el arranque (paso 8: pantallas)
    comprobar("Arranque: crear la pantalla la primera vez no se cuelga", s_p[P_UT_TR].scr != nullptr);
    comprobar("Arranque: no deja nada encendido (ni el modo, ni el envío libre, ni su temporizador)",
              !ui_tr_activo() && !s_libre && !s_hid && contar_timers() == timers0);
    rehacer();
    comprobar("Rehacer las pantallas (idioma, letra, bloquear) no se cuelga", s_p[P_UT_TR].scr != nullptr);

    // Abrir la pantalla, como mostrar(): al_mostrar.
    lv_scr_load(s_p[P_UT_TR].scr);
    s_p[P_UT_TR].al_mostrar();
    pasar(200);
    comprobar("Abrirla enciende el modo, el envío libre y su temporizador",
              ui_tr_activo() && s_libre && s_hid && contar_timers() == timers0 + 1);
    ui_tr_al_bloquear();
    comprobar("Bloquear lo apaga todo y quita su temporizador",
              !ui_tr_activo() && !s_libre && !s_hid && contar_timers() == timers0);
    s_p[P_UT_TR].al_mostrar();
    pasar(50);
    rehacer();   // rehacer con la pantalla abierta (p. ej. al bloquear se rehacen todas)
    pasar(50);
    comprobar("Rehacer con la pantalla abierta lo apaga todo (sin al_ocultar)",
              !ui_tr_activo() && !s_libre && !s_hid && contar_timers() == timers0);
    s_p[P_UT_TR].al_mostrar();
    pasar(50);
    s_p[P_UT_TR].al_ocultar();
    comprobar("Salir de la pantalla (al_ocultar) lo apaga todo",
              !ui_tr_activo() && !s_libre && !s_hid && contar_timers() == timers0);

    for (int grande = 0; grande < 2; grande++) {
        s_acc.letra_grande = (uint8_t)grande;
        s_acc.atras_grande = (uint8_t)grande;
        rehacer();
        lv_obj_update_layout(s_p[P_UT_TR].scr);
        comprobar(grande ? "Con la letra grande, ningún botón se sale por los lados"
                         : "Con la letra normal, ningún botón se sale por los lados",
                  dentro(s_p[P_UT_TR].scr));
    }
    s_acc.letra_grande = 0;
    s_acc.atras_grande = 1;
    rehacer();

    printf("\nLas pruebas del aparato (Diagnóstico → «Teclado y ratón»), con el ordenador de mentira\n");
    for (uint8_t d : {(uint8_t)DIST_ES, (uint8_t)DIST_US}) {
        s_dist = d;
        printf("\n  (teclado del ordenador: %s)", d == DIST_US ? "inglés EE. UU." : "español");
        g_fallos += pasar_pruebas(PRUEBAS_TR_EQUIPO, N_PRUEBAS_TR_EQUIPO, &g_pruebas);
        ui_tr_prueba_limpiar();
    }
    comprobar("Tras las pruebas no queda nada encendido",
              !ui_tr_activo() && !s_libre && !s_hid && contar_timers() == timers0);

    printf("\n%s: %d pruebas, %d fallos\n", g_fallos ? "HAY FALLOS" : "TODO BIEN", g_pruebas, g_fallos);
    return g_fallos ? 1 : 0;
}
