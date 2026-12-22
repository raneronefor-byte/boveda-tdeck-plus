// prueba_teclado_pantalla.cpp — El teclado en pantalla con LVGL de verdad en la Raspberry Pi (ver el .sh).
// Lo que en el T-Deck dan ui.cpp y entrada.cpp (campos, pantallas, Mayús, toques) aquí son versiones mínimas que
// imitan lo de verdad: crear_campo() y cuerpo() con las mismas medidas.
#include <lvgl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include "autoprueba.h"
#include "entrada.h"
#include "ui_interno.h"
#include "utf8.h"

// --- Reloj, memoria y fallos de LVGL --------------------------------------------------------------------------
static uint32_t s_ms = 1000;
extern "C" uint32_t millis(void) { return s_ms; }
extern "C" {
void *lv_mem_seguro_reservar(size_t n) { return malloc(n ? n : 1); }
void lv_mem_seguro_liberar(void *p) { free(p); }
void *lv_mem_seguro_redimensionar(void *p, size_t n) { return realloc(p, n); }
void lv_fallo_lvgl(void)
{
    fprintf(stderr, "LVGL detectó un fallo (assert)\n");
    abort();
}
void lv_mem_seguro_uso(LvMemUso *u) { memset(u, 0, sizeof(*u)); }
}

// --- Lo de entrada.cpp -------------------------------------------------------------------------------------
static EstadoMod s_mod[MOD_N];
EstadoMod entrada_estado_mod(Modificador m) { return s_mod[m]; }
void entrada_set_estado_mod(Modificador m, EstadoMod e) { s_mod[m] = e; }
static int16_t s_zona;
void entrada_set_zona_teclado(int16_t y) { s_zona = y; }
void entrada_prueba_borde(bool) {}
static bool s_hay_toque;
static lv_point_t s_toque;
static uint32_t s_toque_ms;
bool entrada_tomar_toque(lv_point_t *p, uint32_t *ms)
{
    if (!s_hay_toque) return false;
    s_hay_toque = false;
    *p = s_toque;
    *ms = s_toque_ms;
    return true;
}
void entrada_texto_seguro(lv_obj_t *ta)
{
    const char *t = lv_textarea_get_text(ta);
    if (!t || utf8_valido(t)) return;
    std::string s(t);
    utf8_sanear(&s[0]);
    lv_textarea_set_text(ta, s.c_str());
}

// --- Lo de ajustes.cpp y ui.cpp ----------------------------------------------------------------------------
static ConfigAcc s_acc = {1, 1, 1, 1, 1, 1, 0, 1, 600, 0};
const ConfigAcc &ajustes_acc() { return s_acc; }
lv_style_t st_tarjeta, st_tarjeta_foco, st_fila_foco;

static const lv_font_t *fuente_campo() { return s_acc.letra_grande ? &font_es_22 : &font_es_18; }

lv_obj_t *crear_campo(lv_obj_t *padre, lv_group_t *g, bool contrasena, const char *ayuda, uint32_t max,
                      lv_coord_t alto)
{
    lv_obj_t *fila = lv_obj_create(padre);
    lv_obj_remove_style_all(fila);
    lv_obj_set_size(fila, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(fila, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(fila, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(fila, 6, 0);
    lv_obj_set_style_pad_all(fila, 4, 0);
    lv_obj_clear_flag(fila, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *ta = lv_textarea_create(fila);
    if (alto > 0) {
        lv_obj_set_height(ta, alto);
    } else {
        lv_textarea_set_one_line(ta, true);
        if (max) lv_textarea_set_max_length(ta, max);
    }
    lv_textarea_set_placeholder_text(ta, ayuda);
    lv_obj_set_flex_grow(ta, 1);
    lv_obj_set_style_text_font(ta, fuente_campo(), 0);
    lv_group_add_obj(g, ta);
    if (contrasena) {
        lv_textarea_set_password_mode(ta, true);
        lv_obj_t *ojo = lv_btn_create(fila);   // el ojo, del mismo tamaño
        lv_obj_set_size(ojo, 52, 42);
        lv_group_add_obj(g, ojo);
    }
    tp_preparar_campo(fila, ta, contrasena);
    return ta;
}
void poner_en_campo(lv_obj_t *ta, const char *txt) { lv_textarea_set_text(ta, txt ? txt : ""); }
void campo_ver_contrasena(lv_obj_t *ta, bool ver) { tp_ver_campo(ta, ver); }   // (el ojo de ui.cpp)
void borrar_campo(lv_obj_t *ta) { lv_textarea_set_text(ta, ""); }

static Pantalla s_p[P_N];
Pantalla &pantalla(PantallaId id) { return s_p[id]; }
const char *nombre_pantalla(PantallaId id)
{
    switch (id) {
    case P_NOTA: return "Nota";
    case P_LOGIN: return "Entrar";
    case P_CUENTA: return "Cuenta";
    case P_AJ_CONTRASENA: return "Cambiar la contraseña";
    case P_UT_DIA: return "Nota del día";
    default: return "?";
    }
}

// Una pantalla como las de verdad: cabecera de 40 y cuerpo() con scroll (mismas medidas que ui.cpp).
static lv_obj_t *pantalla_falsa(PantallaId id)
{
    Pantalla &p = s_p[id];
    p.scr = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(p.scr, C_FONDO, 0);
    p.grp = lv_group_create();
    lv_obj_t *cab = lv_obj_create(p.scr);
    lv_obj_set_size(cab, 320, 40);
    lv_obj_set_style_bg_color(cab, C_TARJETA, 0);
    lv_obj_t *c = lv_obj_create(p.scr);
    lv_obj_remove_style_all(c);
    lv_obj_set_size(c, 320, 200);
    lv_obj_set_pos(c, 0, 40);
    lv_obj_set_flex_flow(c, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_hor(c, 10, 0);
    lv_obj_set_style_pad_top(c, 6, 0);
    lv_obj_set_style_pad_bottom(c, 12, 0);
    lv_obj_set_style_pad_row(c, 6, 0);
    lv_obj_set_scroll_dir(c, LV_DIR_VER);
    return c;
}

static lv_obj_t *parrafo_falso(lv_obj_t *c, const char *t)
{
    lv_obj_t *l = lv_label_create(c);
    lv_obj_set_width(l, LV_PCT(100));
    lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_color(l, C_TEXTO, 0);
    lv_label_set_text(l, t);
    return l;
}

static lv_obj_t *s_titulo, *s_texto, *s_login, *s_clave, *s_nota_cuenta, *s_info_cuenta;

static lv_obj_t *s_vacia;   // se ve mientras se rehacen las demás (LVGL no deja borrar la que se ve)

static void crear_pantallas()
{
    if (!s_vacia) s_vacia = lv_obj_create(nullptr);
    lv_scr_load(s_vacia);
    for (auto &p : s_p) {
        if (p.grp) lv_group_del(p.grp);
        if (p.scr) lv_obj_del(p.scr);
        p = Pantalla();
    }
    lv_obj_t *c = pantalla_falsa(P_NOTA);
    s_titulo = crear_campo(c, s_p[P_NOTA].grp, false, "Título", 60);
    s_texto = crear_campo(c, s_p[P_NOTA].grp, false, "Escribe aquí…", 0, 112);
    parrafo_falso(c, "Color:");
    c = pantalla_falsa(P_LOGIN);
    parrafo_falso(c, "Escribe tu contraseña maestra para abrir la bóveda. Mínimo 12 caracteres.");
    s_login = crear_campo(c, s_p[P_LOGIN].grp, true, "Contraseña", 64);
    c = pantalla_falsa(P_CUENTA);
    crear_campo(c, s_p[P_CUENTA].grp, false, "Web", 0);
    crear_campo(c, s_p[P_CUENTA].grp, false, "Usuario", 0);
    s_clave = crear_campo(c, s_p[P_CUENTA].grp, true, "Contraseña", 0);
    crear_campo(c, s_p[P_CUENTA].grp, false, "Nombre (opcional)", 0);
    s_nota_cuenta = crear_campo(c, s_p[P_CUENTA].grp, false, "Nota (opcional)", 0, 70);
    s_info_cuenta = parrafo_falso(c, "");   // (el mensaje del editor: «Guardado…»)
    c = pantalla_falsa(P_AJ_CONTRASENA);
    for (int i = 0; i < 4; i++) crear_campo(c, s_p[P_AJ_CONTRASENA].grp, true, "Contraseña nueva", 0);
    c = pantalla_falsa(P_UT_DIA);
    parrafo_falso(c, "Lunes, 7 de diciembre de 2026");
    crear_campo(c, s_p[P_UT_DIA].grp, false, "Escribe la nota de este día", 0, 110);
    lv_obj_t *oculto = lv_obj_create(c);   // un trozo oculto con un campo (p. ej. «añadir pregunta»)
    lv_obj_add_flag(oculto, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_size(oculto, LV_PCT(100), LV_SIZE_CONTENT);
    crear_campo(oculto, s_p[P_UT_DIA].grp, false, "Oculto", 0);
    for (auto &p : s_p)
        if (p.scr) lv_obj_update_layout(p.scr);
}

// --- Pantalla de mentira y dedo de mentira ---------------------------------------------------------------------
static lv_color_t s_buf[320 * 240];
static uint32_t s_fb[320 * 240];   // lo que se ve (RGB)
static void volcar(lv_disp_drv_t *d, const lv_area_t *a, lv_color_t *px)
{
    for (int y = a->y1; y <= a->y2; y++)
        for (int x = a->x1; x <= a->x2; x++) s_fb[y * 320 + x] = lv_color_to32(*px++) & 0xFFFFFF;
    lv_disp_flush_ready(d);
}
static bool s_pulsado;
static lv_point_t s_dedo;
static void leer_dedo(lv_indev_drv_t *, lv_indev_data_t *data)
{
    data->point = s_dedo;
    data->state = s_pulsado ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

static void pasar(uint32_t ms)   // deja pasar el tiempo, de 10 en 10 ms (como el bucle del T-Deck)
{
    for (uint32_t t = 0; t < ms; t += 10) {
        s_ms += 10;
        lv_timer_handler();
    }
}
static void apretar(lv_point_t p)
{
    s_dedo = p;
    s_pulsado = true;
    s_toque = p;   // (entrada.cpp apunta así cada toque nuevo)
    s_toque_ms = s_ms;
    s_hay_toque = true;
    pasar(60);
}
static void mover(lv_point_t p)
{
    s_dedo = p;
    pasar(60);
}
static void soltar()
{
    s_pulsado = false;
    pasar(60);
}
static void tocar_punto(lv_point_t p)
{
    apretar(p);
    soltar();
}

static lv_point_t centro(lv_obj_t *o)
{
    lv_area_t a;
    lv_obj_get_coords(o, &a);
    return {(lv_coord_t)((a.x1 + a.x2) / 2), (lv_coord_t)((a.y1 + a.y2) / 2)};
}
static bool area_tecla(const char *t, lv_area_t *out)
{
    lv_obj_t *kb = tp_teclado();
    lv_btnmatrix_t *m = (lv_btnmatrix_t *)kb;
    lv_area_t k;
    lv_obj_get_coords(kb, &k);
    for (uint16_t i = 0; i < m->btn_cnt; i++) {
        if (strcmp(lv_btnmatrix_get_btn_text(kb, i), t)) continue;
        *out = m->button_areas[i];
        lv_area_move(out, k.x1, k.y1);
        return true;
    }
    return false;
}
static lv_point_t punto_tecla(const char *t)
{
    lv_area_t a;
    if (!area_tecla(t, &a)) {
        printf("  (no se encontró la tecla «%s»)\n", t);
        return {0, 0};
    }
    return {(lv_coord_t)((a.x1 + a.x2) / 2), (lv_coord_t)((a.y1 + a.y2) / 2)};
}
static void tocar_tecla(const char *t) { tocar_punto(punto_tecla(t)); }

static void foto(const char *dir, const char *nombre)
{
    if (!dir || !dir[0]) return;
    lv_refr_now(nullptr);
    std::string ruta = std::string(dir) + "/" + nombre + ".ppm";
    FILE *f = fopen(ruta.c_str(), "wb");
    if (!f) return;
    fprintf(f, "P6\n320 240\n255\n");
    for (uint32_t v : s_fb) {
        unsigned char rgb[3] = {(unsigned char)(v >> 16), (unsigned char)(v >> 8), (unsigned char)v};
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}

// Copia de lo que se ve en un rectángulo (para saber si algo se dibujó encima).
static std::vector<uint32_t> trozo(const lv_area_t &a)
{
    lv_refr_now(nullptr);
    std::vector<uint32_t> v;
    for (int y = a.y1; y <= a.y2; y++)
        for (int x = a.x1; x <= a.x2; x++) v.push_back(s_fb[y * 320 + x]);
    return v;
}

// --- Las pruebas con el dedo ---------------------------------------------------------------------------------
static int s_bien, s_mal;
static void apuntar(bool ok, const char *nombre, const std::string &detalle = "")
{
    (ok ? s_bien : s_mal)++;
    printf("  %s %s%s%s\n", ok ? "OK  " : "MAL ", nombre, detalle.empty() ? "" : " — ", detalle.c_str());
}

static void con_el_dedo(const char *fotos)
{
    printf("\nCon el dedo (LVGL de verdad, pantalla de mentira de 320 x 240)\n");
    tp_cerrar();
    lv_scr_load(s_p[P_NOTA].scr);
    lv_indev_set_group(lv_indev_get_next(nullptr), s_p[P_NOTA].grp);
    pasar(50);
    foto(fotos, "0_nota_cerrado");

    // 1. El icono abre el teclado y el campo sube por encima.
    lv_obj_t *ico = tp_icono_de(s_titulo);
    tocar_punto(centro(ico));
    lv_area_t a;
    lv_obj_get_coords(lv_obj_get_parent(s_titulo), &a);
    apuntar(tp_destino() == s_titulo && a.y2 <= TP_ARRIBA, "Tocar el icono abre el teclado y el campo se ve",
            "campo en y " + std::to_string(a.y1) + "-" + std::to_string(a.y2));
    foto(fotos, "1_minusculas");

    // 2. Tocar teclas escribe (y la burbuja se dibuja sin problemas).
    poner_en_campo(s_titulo, "");
    apretar(punto_tecla("h"));
    foto(fotos, "2_burbuja_h");
    soltar();
    for (const char *t : {"o", "l", "a"}) tocar_tecla(t);
    tocar_tecla("ñá");
    foto(fotos, "3_capa_ene");
    tocar_tecla("ñ");
    tocar_tecla("á");
    tocar_tecla("1#");
    foto(fotos, "4_capa_1");
    tocar_tecla("?");
    tocar_tecla("abc");
    tocar_tecla("ABC");
    foto(fotos, "5_mayusculas");
    tocar_tecla("Ñ");
    apuntar(!strcmp(lv_textarea_get_text(s_titulo), "holañá?Ñ"), "Tocar teclas de las 4 capas escribe",
            std::string("«") + lv_textarea_get_text(s_titulo) + "»");

    // 3. Apretar una tecla y salir del teclado sin soltar: no escribe nada.
    std::string antes = lv_textarea_get_text(s_titulo);
    apretar(punto_tecla("abc"));
    soltar();
    apretar(punto_tecla("w"));
    mover({160, 60});
    soltar();
    apuntar(antes == lv_textarea_get_text(s_titulo), "Apretar una tecla y salir de ella sin soltar no escribe");

    // 4. Mantener una letra: una sola; mantener ⌫: borra seguido.
    poner_en_campo(s_titulo, "");
    apretar(punto_tecla("a"));
    pasar(1500);
    soltar();
    apuntar(!strcmp(lv_textarea_get_text(s_titulo), "a"), "Mantener una letra la escribe una sola vez",
            std::string("«") + lv_textarea_get_text(s_titulo) + "»");
    poner_en_campo(s_titulo, "abcdefghijklmnopqrstuvwxyz");
    apretar(punto_tecla(LV_SYMBOL_BACKSPACE));
    pasar(1500);
    soltar();
    size_t queda = strlen(lv_textarea_get_text(s_titulo));
    apuntar(queda < 20, "Mantener ⌫ borra seguido", "quedan " + std::to_string(queda) + " de 26");

    // 5. La burbuja: en un campo normal se dibuja por encima de la tecla; en una contraseña, no.
    lv_area_t ta, encima;
    area_tecla("s", &ta);   // segunda fila: la burbuja tapa la tecla de encima («w»)
    encima = ta;
    encima.y2 = ta.y1 - 3;
    encima.y1 = ta.y1 - lv_area_get_height(&ta) + 2;
    auto quieto = trozo(encima);
    apretar(punto_tecla("s"));
    bool burbuja_normal = trozo(encima) != quieto;
    soltar();
    lv_scr_load(s_p[P_LOGIN].scr);
    pasar(50);
    tocar_punto(centro(tp_icono_de(s_login)));
    pasar(50);
    foto(fotos, "6_contrasena");
    bool abierto_login = tp_destino() == s_login;
    tp_poner_capa(TP_MIN);
    area_tecla("s", &ta);
    encima = ta;
    encima.y2 = ta.y1 - 3;
    encima.y1 = ta.y1 - lv_area_get_height(&ta) + 2;
    quieto = trozo(encima);
    apretar(punto_tecla("s"));
    bool burbuja_pwd = trozo(encima) != quieto;
    foto(fotos, "7_contrasena_s");
    soltar();
    apuntar(abierto_login && burbuja_normal && !burbuja_pwd, "La burbuja sale en un campo normal y NO en una contraseña",
            std::string("normal: ") + (burbuja_normal ? "sí" : "no") + ", contraseña: " + (burbuja_pwd ? "sí" : "no"));

    // 6. Tocar fuera del teclado lo cierra sin perder lo escrito; tocar el propio campo no.
    poner_en_campo(s_login, "secreto de prueba");
    tocar_punto(centro(s_login));
    tp_loop(tp_destino());
    bool sigue = tp_abierto();
    tocar_punto({160, 50});   // la cabecera
    tp_loop(tp_destino());
    apuntar(sigue && !tp_abierto() && !strcmp(lv_textarea_get_text(s_login), "secreto de prueba"),
            "Tocar el campo no lo cierra; tocar fuera sí, sin perder lo escrito");

    // 7. Una nota (varias líneas): se encoge para que se vea el cursor y al cerrar vuelve a su alto.
    lv_scr_load(s_p[P_NOTA].scr);
    pasar(50);
    lv_coord_t alto = lv_obj_get_height(s_texto);
    tocar_punto(centro(tp_icono_de(s_texto)));
    lv_obj_get_coords(lv_obj_get_parent(s_texto), &a);
    foto(fotos, "8_nota_abierta");
    bool cabe = tp_destino() == s_texto && a.y2 <= TP_ARRIBA && a.y1 >= 40;
    tocar_tecla(LV_SYMBOL_CLOSE);
    pasar(50);
    apuntar(cabe && !tp_abierto() && lv_obj_get_height(s_texto) == alto,
            "Una nota cabe encima del teclado y al cerrarlo vuelve a su alto",
            "y " + std::to_string(a.y1) + "-" + std::to_string(a.y2));

    // 8. El foco pasa al campo siguiente (Intro): el teclado lo sigue.
    lv_scr_load(s_p[P_CUENTA].scr);
    lv_indev_set_group(lv_indev_get_next(nullptr), s_p[P_CUENTA].grp);
    pasar(50);
    lv_group_focus_obj(s_clave);
    pasar(600);   // (con el foco, LVGL desplaza la pantalla hasta el campo con una animación: se espera a que se vea)
    tocar_punto(centro(tp_icono_de(s_clave)));
    lv_group_focus_obj(s_nota_cuenta);
    tp_loop(s_nota_cuenta);
    lv_obj_get_coords(lv_obj_get_parent(s_nota_cuenta), &a);
    foto(fotos, "9_cuenta_nota");
    bool sigue_foco = tp_destino() == s_nota_cuenta && a.y2 <= TP_ARRIBA && a.y1 >= 40;
    tp_loop(nullptr);   // el foco pasa a un botón: se cierra
    apuntar(sigue_foco && !tp_abierto(), "El teclado sigue al foco de campo en campo y se cierra en un botón");

    // 9. La pantalla se borra con el teclado abierto: no queda nada colgando.
    tocar_punto(centro(tp_icono_de(s_clave)));
    bool ab = tp_abierto();
    crear_pantallas();   // (como al bloquear o cambiar el tamaño de letra: se rehacen todas)
    lv_scr_load(s_p[P_NOTA].scr);
    pasar(100);
    apuntar(ab && !tp_abierto() && lv_obj_has_flag(tp_teclado(), LV_OBJ_FLAG_HIDDEN),
            "Borrar la pantalla con el teclado abierto lo cierra sin fallos");
}

// Como deja la pantalla «Contraseña (editar)» la prueba de Notas y Contraseñas (v0.7.3 en el T-Deck): un mensaje
// largo al final, el cuerpo desplazado hasta él y luego el mensaje borrado. El cuerpo queda desplazado MÁS ALLÁ de su
// final (hueco vacío abajo): una posición que LVGL no deja volver a poner con lv_obj_scroll_to_y().
static bool desplazar_de_mas()
{
    lv_obj_t *c = lv_obj_get_parent(s_info_cuenta);
    lv_label_set_text(s_info_cuenta, "Guardado. Este mensaje es largo a propósito para que el cuerpo tenga que "
                                     "bajar hasta él: una línea, otra línea, otra más y otra más todavía.");
    lv_obj_update_layout(c);
    lv_obj_scroll_to_view_recursive(s_info_cuenta, LV_ANIM_OFF);
    lv_label_set_text(s_info_cuenta, "");
    lv_obj_update_layout(c);
    return lv_obj_get_scroll_bottom(c) < 0 && lv_obj_get_scroll_y(c) > 0;
}

// (ui.cpp) Los avisos Mayús/Alt/Sym no están en esta pantalla de mentira: esa prueba se salta aquí. La lógica
// de los avisos se prueba en prueba_teclado.sh, y la de verdad, en el T-Deck.
bool ui_prueba_avisos(char *d, size_t n)
{
    snprintf(d, n, "(solo en el T-Deck)");
    return true;
}

static void correr_pruebas(const char *titulo)
{
    apuntar(desplazar_de_mas(), "Preparado: «Cuenta» desplazada más allá de su final (como en el T-Deck)");
    printf("\n%s\n", titulo);
    for (size_t i = 0; i < N_PRUEBAS_TP; i++) {
        char d[400] = "";
        if (PRUEBAS_TP[i].fn == ui_prueba_avisos) {
            printf("  --  %s: solo en el T-Deck (la lógica, en prueba_teclado.sh)\n", texto_de(PRUEBAS_TP[i].nombre));
            continue;
        }
        bool ok = PRUEBAS_TP[i].fn(d, sizeof(d));
        apuntar(ok, texto_de(PRUEBAS_TP[i].nombre), d);
    }
}

int main(int argc, char **argv)
{
    const char *fotos = argc > 1 ? argv[1] : "";
    lv_init();
    static lv_disp_draw_buf_t db;
    lv_disp_draw_buf_init(&db, s_buf, nullptr, 320 * 240);
    static lv_disp_drv_t dd;
    lv_disp_drv_init(&dd);
    dd.hor_res = 320;
    dd.ver_res = 240;
    dd.flush_cb = volcar;
    dd.draw_buf = &db;
    lv_disp_drv_register(&dd);
    static lv_indev_drv_t id;
    lv_indev_drv_init(&id);
    id.type = LV_INDEV_TYPE_POINTER;
    id.read_cb = leer_dedo;
    lv_indev_drv_register(&id);
    lv_style_init(&st_tarjeta);
    lv_style_set_bg_color(&st_tarjeta, C_TARJETA);
    lv_style_set_bg_opa(&st_tarjeta, LV_OPA_COVER);
    lv_style_init(&st_tarjeta_foco);
    lv_style_init(&st_fila_foco);
    tp_crear();
    crear_pantallas();
    printf("Teclado en pantalla\n");
    correr_pruebas("Las pruebas de Diagnóstico → «Teclado en pantalla» (letra normal)");
    con_el_dedo(fotos);
    s_acc.letra_grande = 1;   // otra vez con la letra grande (los campos son más altos)
    crear_pantallas();
    correr_pruebas("Otra vez, con la letra grande");
    s_acc.teclado_pantalla = 0;   // desactivado en Accesibilidad: sin icono
    crear_pantallas();
    char d[400] = "";
    bool ok = PRUEBAS_TP[N_PRUEBAS_TP - 1].fn(d, sizeof(d));
    apuntar(ok && !tp_icono_de(s_titulo), "Desactivado en Accesibilidad: sin icono", d);
    printf("\n%s: %d pruebas, %d fallos\n", s_mal ? "HAY FALLOS" : "TODO BIEN", s_bien + s_mal, s_mal);
    return s_mal ? 1 : 0;
}
