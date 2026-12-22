// ui.cpp — Interfaz LVGL de la Bóveda.
// Fase 1: arranque (motivo del último reinicio), pantalla principal (hora, fecha,
// tiempo, GPS, SD), menús vacíos, Diagnóstico y Accesibilidad.
// Fase 2: las pruebas de criptografía de Diagnóstico están en ui_cripto.cpp.
// Fase 3: el acceso (asistente, login, preguntas…) está en ui_auth.cpp. Sin la sesión
// abierta, mostrar() solo deja ver esas pantallas. Pantalla principal en 3 columnas.
// Fase 4: Notas y Contraseñas en ui_bd.cpp; mostrar() pregunta antes de salir de un editor
// con cambios sin guardar (Pantalla::puede_salir).
#include <Arduino.h>
#include <TFT_eSPI.h>
#include <lvgl.h>
#include <time.h>
#include "board.h"
#include "ajustes.h"
#include "auth.h"
#include "bateria.h"
#include "crypto.h"
#include "diag.h"
#include "entrada.h"
#include "gps.h"
#include "iconos.h"
#include "idioma.h"
#include "storage.h"
#include "textos.h"
#include "ui.h"
#include <new>
#include "sin_bloqueo.h"
#include "ui_interno.h"
#include "utf8.h"
#include "version.h"

LV_FONT_DECLARE(font_reloj_56);
LV_FONT_DECLARE(font_iconos_26);
LV_FONT_DECLARE(font_tiempo_40);

// ---------------------------------------------------------------------------
// Tamaño de letra (Accesibilidad): cada texto tiene un papel y su fuente
// depende del ajuste "normal" o "grande" (RolTexto, en ui_interno.h).
// ---------------------------------------------------------------------------
const lv_font_t *fuente(RolTexto r)
{
    bool g = ajustes_acc().letra_grande;
    switch (r) {
    case T_PEQ:    return g ? &font_es_14 : &font_es_12;
    case T_NORMAL: return g ? &font_es_18 : &font_es_14;
    default:       return g ? &font_es_22 : &font_es_18;
    }
}

lv_coord_t alto_fila() { return ajustes_acc().letra_grande ? 46 : 40; }

// ---------------------------------------------------------------------------
// Pantalla física (TFT_eSPI) y LVGL
// ---------------------------------------------------------------------------
static TFT_eSPI s_tft;
static lv_disp_t *s_disp = nullptr;
static const uint16_t ANCHO = 320, ALTO = 240, LINEAS_BUF = 40;

// Bus compartido (v0.5.2). La pantalla (ST7789) va en modo SPI 3: el reloj descansa en ALTO. La SD
// y el LoRa van en modo 0: el reloj descansa en BAJO. En el ESP32-S3, el modo que pide
// beginTransaction() no llega al reloj hasta el primer envío, y TFT_eSPI selecciona la pantalla
// (su CS en bajo) ANTES de ese envío. Así, tras usar la SD, el reloj subía con la pantalla ya
// escuchando: la pantalla contaba un bit de más y todo el primer envío llegaba corrido un bit y se
// perdía. Eso dejaba restos de la pantalla anterior (la franja de arriba al entrar en la bóveda, y
// el circulito de la v0.4.5).
// Arreglo: si otro ha usado el bus, primero un byte con los ajustes de la pantalla y NADIE
// seleccionado (todos los CS en alto): el reloj queda en alto antes de seleccionar la pantalla.
static uint32_t s_volcados = 0, s_preparados = 0, s_volcados_al_preparar = 0;

void ui_spi_pantalla(uint32_t *hz, uint8_t *modo)
{
    *hz = SPI_FREQUENCY;
    *modo = TFT_SPI_MODE;
}

void ui_preparar_bus_pantalla()
{
    SPI.beginTransaction(SPISettings(SPI_FREQUENCY, MSBFIRST, TFT_SPI_MODE));
    SPI.write(0xFF);   // nadie escucha: la SD, el LoRa y la pantalla tienen su CS en alto
    SPI.endTransaction();
    s_preparados++;
    s_volcados_al_preparar = s_volcados;
}

static void preparar_si_hace_falta()   // con el bus tomado (SpiLockPantalla)
{
    if (board_spi_usado_por_otro()) ui_preparar_bus_pantalla();
}

void ui_bus_info(InfoBusPantalla *i)
{
    i->volcados = s_volcados;
    i->preparados = s_preparados;
    i->volcados_al_preparar = s_volcados_al_preparar;
}

static void volcar(lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color_p)
{
    uint32_t w = area->x2 - area->x1 + 1;
    uint32_t h = area->y2 - area->y1 + 1;
    {
        SpiLockPantalla l;   // el bus es compartido con la SD y el LoRa
        preparar_si_hace_falta();
        s_tft.startWrite();
        s_tft.setAddrWindow(area->x1, area->y1, w, h);
        s_tft.pushColors((uint16_t *)&color_p->full, w * h, false);
        s_tft.endWrite();
    }
    s_volcados++;
    lv_disp_flush_ready(disp);
}

static void aplicar_tema()
{
    lv_theme_t *th = lv_theme_default_init(s_disp, C_TURQUESA, C_AMBAR, true, fuente(T_NORMAL));
    lv_disp_set_theme(s_disp, th);
}

static bool s_tft_listo = false;   // ya la encendió ui_arranque_iniciar()

static void encender_tft()
{
    SpiLockPantalla l;
    preparar_si_hace_falta();   // antes, el LoRa (modo 0) y quizá M5Launcher usaron el bus
    s_tft.begin();
    s_tft.setRotation(1);   // horizontal 320 x 240
    s_tft.fillScreen(TFT_BLACK);
    s_tft_listo = true;
}

// La tabla de las pantallas va en la PSRAM, como todo lo de la pantalla (la RAM interna queda para el cifrado y
// el Wi-Fi). Se reserva al empezar LVGL (iniciar_lvgl), antes de crear ninguna pantalla.
static Pantalla *s_p = nullptr;

static void iniciar_lvgl()
{
    if (!s_tft_listo) encender_tft();
    lv_init();
    if (!s_p) {
        s_p = (Pantalla *)heap_caps_malloc(P_N * sizeof(Pantalla), MALLOC_CAP_SPIRAM);
        if (!s_p) lv_fallo_lvgl();   // sin PSRAM no hay pantalla: fallo registrado (se ve al volver a arrancar)
        for (int i = 0; i < P_N; i++) new (&s_p[i]) Pantalla();
    }

    static lv_disp_draw_buf_t draw_buf;
    size_t n = ANCHO * LINEAS_BUF;
    lv_color_t *b1 = (lv_color_t *)heap_caps_malloc(n * sizeof(lv_color_t), MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    lv_color_t *b2 = (lv_color_t *)heap_caps_malloc(n * sizeof(lv_color_t), MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    if (!b1) b1 = (lv_color_t *)ps_malloc(n * sizeof(lv_color_t));
    lv_disp_draw_buf_init(&draw_buf, b1, b2, n);

    static lv_disp_drv_t drv;
    lv_disp_drv_init(&drv);
    drv.hor_res = ANCHO;
    drv.ver_res = ALTO;
    drv.flush_cb = volcar;
    drv.draw_buf = &draw_buf;
    s_disp = lv_disp_drv_register(&drv);
    aplicar_tema();
}

// ---------------------------------------------------------------------------
// Pantallas (PantallaId y Pantalla, en ui_interno.h)
// ---------------------------------------------------------------------------
static const IdTexto NOMBRE_PANTALLA[P_N] = {
    TX_INICIO, TX_NOTAS, TX_CONTRASENAS, TX_CONFIGURACION, TX_TRANSFERIR, TX_ESCRIBIR_CON_N,
    TX_INFORMACION, TX_ARRANQUE, TX_DIAGNOSTICO, TX_CODIGOS_DE_TECLAS, TX_ULTIMO_REINICIO,
    TX_ACCESIBILIDAD, TX_PRUEBAS_DE_CIFRADO, TX_VELOCIDAD_DE_PBKDF2, TX_BOVEDA_DE_PRUEBA,
    TX_UTILIDADES, TX_FALTA_LA_MICROSD, TX_CABECERA_DANADA, TX_BOVEDA_NUEVA, TX_ASISTENTE_CONTRASENA,
    TX_ASISTENTE_PREGUNTAS, TX_ASISTENTE_COACCION, TX_ESPERA, TX_CODIGO_DE_RECUPERACION,
    TX_COMPROBAR_EL_CODIGO, TX_CONTRASENA_AL_ENTRAR, TX_RECUPERAR, TX_CONTRASENA_NUEVA,
    TX_PREGUNTA_LIMITE, TX_VINCULAR, TX_AVISO_DE_LA_CABECERA, TX_NOTA, TX_WEB_USUARIOS, TX_CONTRASENA_EDITAR,
    TX_PRUEBAS_DE_NOTAS_Y_CONTRASENAS, TX_PROBARLO_TODO, TX_PRUEBAS_DE_MEMORIA,
    TX_CALCULADORA, TX_CALENDARIO, TX_NOTA_DEL_DIA, TX_GPS_Y_LUGARES, TX_LUGAR, TX_GENERADOR,
    TX_CODIGOS_DE_VERIFICACION, TX_CUENTA_CODIGOS, TX_CRONOMETRO_Y_TEMPORIZADOR, TX_SOL, TX_ESTADO_DEL_EQUIPO,
    TX_LINTERNA, TX_DADOS_Y_MONEDA, TX_PRUEBAS_DE_LAS_UTILIDADES,
    TX_WI_FI, TX_REDES_CERCANAS, TX_RED_WI_FI, TX_HORA_Y_ZONA_HORARIA, TX_ZONA_HORARIA, TX_HORA_A_MANO, TX_TIEMPO,
    TX_TIEMPO_DE_DONDE, TX_SEGURIDAD, TX_SEGURIDAD_TU_CONTRASENA, TX_SEGURIDAD_CONTRASENA_NUEVA,
    TX_SEGURIDAD_PREGUNTAS, TX_SEGURIDAD_COACCION, TX_SEGURIDAD_CODIGO_NUEVO, TX_SEGURIDAD_COMPROBAR_EL_CODIGO,
    TX_PRUEBAS_DEL_WI_FI_LA_HORA_Y_EL,
    TX_TRANSFERIR_POR_LA_WEB, TX_AJUSTES_DE_TRANSFERIR, TX_PRUEBAS_DE_TRANSFERIR,
    TX_ARCHIVOS_GUARDADOS_2, TX_LEER_UN_ARCHIVO, TX_PRUEBAS_DEL_TECLADO_EN_PANTALLA,
    TX_GRABADORA, TX_ESCUCHAR_UNA_GRABACION, TX_PRUEBAS_DE_LA_GRABADORA,
    TX_TECLADO_USB, TX_PRUEBAS_DEL_TECLADO_USB, TX_CAMBIAR_LA_CONTRASENA, TX_CONTRASENAS_ANTIGUAS,
    TX_PANT_IDIOMA_INICIAL, TX_PANT_TECLADO_INICIAL, TX_IDIOMA_LANGUAGE, TX_PRUEBAS_DEL_IDIOMA,
    TX_TECLADO_Y_RATON, TX_PRUEBAS_DE_TECLADO_Y_RATON,
    TX_SB_PRUEBAS_TITULO, TX_RAPIDA_TITULO, TX_VN_TITULO,
    TX_BAT_TITULO,
};
static_assert(sizeof(NOMBRE_PANTALLA) / sizeof(NOMBRE_PANTALLA[0]) == P_N, "un nombre por pantalla");

const char *nombre_pantalla(PantallaId id) { return id < P_N ? texto_de(NOMBRE_PANTALLA[id]) : "?"; }

static PantallaId s_actual = P_ARRANQUE;
static PantallaId s_anterior = P_ARRANQUE;   // de dónde se vino a la pantalla actual

static void ocultar_contrasenas();

Pantalla &pantalla(PantallaId id) { return s_p[id]; }
PantallaId pantalla_actual() { return s_actual; }
PantallaId pantalla_anterior() { return s_anterior; }

void mostrar(PantallaId id)
{
    // Sin haber entrado, solo las pantallas del acceso: nada de la bóveda. Con la bóveda cerrada por detrás (V7),
    // también las Utilidades que no necesitan lo guardado; lo demás pide la contraseña (y vuelve allí después).
    if (!auth_sesion_abierta() && !pantalla_publica(id)) {
        if (!ui_auth_cerrada_detras()) {
            id = ui_auth_raiz();
        } else if (!sb_pantalla_libre(id)) {
            ui_auth_pedir_contrasena(id);
            return;
        }
    }
    // Un editor con cambios sin guardar pregunta antes de dejar salir.
    if (s_actual != id && s_p[s_actual].puede_salir && !s_p[s_actual].puede_salir(id)) return;
    tp_cerrar();             // el teclado en pantalla se cierra (lo escrito se queda)
    ocultar_contrasenas();   // al cambiar de pantalla, las contraseñas vuelven a ocultarse
    if (s_p[s_actual].al_ocultar && s_actual != id) s_p[s_actual].al_ocultar();
    if (s_actual != id) s_anterior = s_actual;
    s_actual = id;
    Pantalla &p = s_p[id];
    lv_scr_load(p.scr);
    entrada_set_grupo(p.grp);
    diag_marcar_pantalla(id);
    if (p.al_mostrar) p.al_mostrar();
}

static void atras()
{
    // Las pantallas sin "padre" (la de entrada, la principal…) no tienen a dónde volver.
    if (s_actual != P_INICIO && s_actual != P_ARRANQUE && s_p[s_actual].padre != s_actual)
        mostrar(s_p[s_actual].padre);
}

// Estilos comunes
static lv_style_t st_pantalla;
lv_style_t st_tarjeta, st_tarjeta_foco, st_fila_foco;

static void crear_estilos()
{
    lv_style_init(&st_pantalla);
    lv_style_set_bg_color(&st_pantalla, C_FONDO);
    lv_style_set_bg_opa(&st_pantalla, LV_OPA_COVER);
    lv_style_set_text_color(&st_pantalla, C_TEXTO);
    lv_style_set_pad_all(&st_pantalla, 0);

    lv_style_init(&st_tarjeta);
    lv_style_set_bg_color(&st_tarjeta, C_TARJETA);
    lv_style_set_bg_opa(&st_tarjeta, LV_OPA_COVER);
    lv_style_set_radius(&st_tarjeta, 14);
    lv_style_set_border_width(&st_tarjeta, 0);
    lv_style_set_shadow_width(&st_tarjeta, 0);
    lv_style_set_text_color(&st_tarjeta, C_TEXTO);
    lv_style_set_pad_all(&st_tarjeta, 4);

    // Foco muy visible: borde grueso de color + fondo más claro
    lv_style_init(&st_tarjeta_foco);
    lv_style_set_bg_color(&st_tarjeta_foco, C_TARJETA_F);
    lv_style_set_outline_width(&st_tarjeta_foco, 3);
    lv_style_set_outline_pad(&st_tarjeta_foco, 1);
    lv_style_set_outline_opa(&st_tarjeta_foco, LV_OPA_COVER);

    lv_style_init(&st_fila_foco);
    lv_style_set_bg_color(&st_fila_foco, C_TARJETA_F);
    lv_style_set_bg_opa(&st_fila_foco, LV_OPA_COVER);
    lv_style_set_border_side(&st_fila_foco, LV_BORDER_SIDE_LEFT);
    lv_style_set_border_width(&st_fila_foco, 4);
    lv_style_set_border_color(&st_fila_foco, C_TURQUESA);
    lv_style_set_text_color(&st_fila_foco, C_TEXTO);
}

static void ir_a_cb(lv_event_t *e)
{
    mostrar((PantallaId)(uintptr_t)lv_event_get_user_data(e));
}

static void atras_cb(lv_event_t *e)
{
    (void)e;
    atras();
}

Pantalla &nueva_pantalla(PantallaId id, PantallaId padre)
{
    Pantalla &p = s_p[id];
    p.scr = lv_obj_create(nullptr);
    lv_obj_add_style(p.scr, &st_pantalla, 0);
    lv_obj_clear_flag(p.scr, LV_OBJ_FLAG_SCROLLABLE);
    p.grp = lv_group_create();
    lv_group_set_wrap(p.grp, true);
    p.padre = padre;
    return p;
}

// Cabecera de las pantallas secundarias: botón Atrás + título. Devuelve el botón
// (se añade al grupo al final, para que el foco empiece en el contenido).
// Con "Botón Atrás grande" (Accesibilidad) el botón lleva texto y es más grande.
lv_obj_t *cabecera(Pantalla &p, const char *icono, const char *titulo, lv_color_t color, lv_obj_t **titulo_out)
{
    bool grande = ajustes_acc().atras_grande;
    lv_obj_t *barra = lv_obj_create(p.scr);
    lv_obj_remove_style_all(barra);
    lv_obj_set_size(barra, ANCHO, 40);
    lv_obj_set_style_bg_color(barra, C_TARJETA, 0);
    lv_obj_set_style_bg_opa(barra, LV_OPA_COVER, 0);
    lv_obj_clear_flag(barra, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *btn = lv_btn_create(barra);
    lv_obj_set_size(btn, grande ? 100 : 44, grande ? 34 : 32);
    lv_obj_align(btn, LV_ALIGN_LEFT_MID, 4, 0);
    lv_obj_add_style(btn, &st_tarjeta, 0);
    lv_obj_set_style_bg_color(btn, grande ? C_TARJETA_F : C_FONDO, 0);
    lv_obj_add_style(btn, &st_tarjeta_foco, LV_STATE_FOCUSED);
    lv_obj_set_style_outline_color(btn, C_TURQUESA, LV_STATE_FOCUSED);
    lv_obj_t *l = lv_label_create(btn);
    lv_obj_set_style_text_font(l, &font_es_18, 0);
    lv_label_set_text(l, grande ? TXT(ATRAS_2) : LV_SYMBOL_LEFT);
    lv_obj_center(l);
    lv_obj_add_event_cb(btn, atras_cb, LV_EVENT_CLICKED, nullptr);

    lv_coord_t x_titulo = grande ? 112 : 96;
    if (!grande) {
        lv_obj_t *ico = lv_label_create(barra);
        lv_obj_set_style_text_font(ico, &font_iconos_26, 0);
        lv_obj_set_style_text_color(ico, color, 0);
        lv_label_set_text(ico, icono);
        lv_obj_align(ico, LV_ALIGN_LEFT_MID, 58, 0);
    }

    lv_obj_t *t = lv_label_create(barra);
    lv_obj_set_style_text_font(t, &font_es_18, 0);
    lv_obj_set_width(t, ANCHO - x_titulo - 4 - ui_bateria_ancho());   // (V9) a la derecha, la batería
    lv_label_set_long_mode(t, LV_LABEL_LONG_CLIP);
    lv_label_set_text(t, titulo);
    lv_obj_align(t, LV_ALIGN_LEFT_MID, x_titulo, 1);
    if (titulo_out) *titulo_out = t;
    return btn;
}

// Cuerpo con scroll vertical bajo la cabecera: los elementos van uno debajo de
// otro, así la letra grande nunca se sale de la pantalla.
lv_obj_t *cuerpo(Pantalla &p, bool con_campos)
{
    lv_obj_t *c = lv_obj_create(p.scr);
    lv_obj_remove_style_all(c);
    lv_obj_set_size(c, ANCHO, ALTO - 40);
    lv_obj_set_pos(c, 0, 40);
    lv_obj_set_flex_flow(c, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_hor(c, 10, 0);
    lv_obj_set_style_pad_top(c, 6, 0);
    // Hueco abajo. (El botón flotante «Ñ á», que necesitaba 54 px, ya no existe: lo sustituye el icono del teclado en
    // pantalla de cada campo; al abrirlo, el teclado añade su propio sitio para que el campo suba.)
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

// Mensaje central para las pantallas que aún no tienen contenido.
static void aviso_vacio(Pantalla &p, const char *icono, lv_color_t color, const char *texto)
{
    lv_obj_t *ico = lv_label_create(p.scr);
    lv_obj_set_style_text_font(ico, &font_iconos_26, 0);
    lv_obj_set_style_text_color(ico, color, 0);
    lv_label_set_text(ico, icono);
    lv_obj_align(ico, LV_ALIGN_CENTER, 0, -14);

    lv_obj_t *l = lv_label_create(p.scr);
    lv_obj_set_style_text_font(l, fuente(T_NORMAL), 0);
    lv_obj_set_style_text_color(l, C_TEXTO2, 0);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(l, texto);
    lv_obj_align(l, LV_ALIGN_CENTER, 0, 38);
}

__attribute__((unused)) static void pantalla_vacia(PantallaId id, const char *icono, const char *titulo, lv_color_t color, const char *texto)
{
    Pantalla &p = nueva_pantalla(id, P_INICIO);
    lv_obj_t *atras_btn = cabecera(p, icono, titulo, color);
    aviso_vacio(p, icono, color, texto);
    lv_group_add_obj(p.grp, atras_btn);
}

static lv_obj_t *fila_lista(lv_obj_t *lista, lv_group_t *g, const char *simbolo, const char *texto)
{
    lv_obj_t *b = lv_list_add_btn(lista, simbolo, texto);
    lv_obj_set_style_bg_color(b, C_TARJETA, 0);
    lv_obj_set_style_text_color(b, C_TEXTO, 0);
    lv_obj_set_style_text_font(b, fuente(T_NORMAL), 0);
    lv_obj_set_height(b, alto_fila());
    lv_obj_add_style(b, &st_fila_foco, LV_STATE_FOCUSED);
    lv_obj_add_style(b, &st_fila_foco, LV_STATE_FOCUS_KEY);
    lv_group_add_obj(g, b);
    return b;
}

static lv_obj_t *lista_bajo_cabecera(Pantalla &p)
{
    lv_obj_t *lista = lv_list_create(p.scr);
    lv_obj_set_size(lista, ANCHO, ALTO - 40);
    lv_obj_set_pos(lista, 0, 40);
    lv_obj_set_style_bg_color(lista, C_FONDO, 0);
    lv_obj_set_style_border_width(lista, 0, 0);
    lv_obj_set_style_radius(lista, 0, 0);
    lv_obj_set_style_pad_all(lista, 4, 0);
    lv_obj_set_style_pad_row(lista, 4, 0);
    return lista;
}

static lv_obj_t *etiqueta(lv_obj_t *padre, const lv_font_t *f, lv_color_t c, lv_coord_t x, lv_coord_t y)
{
    lv_obj_t *l = lv_label_create(padre);
    lv_obj_set_style_text_font(l, f, 0);
    lv_obj_set_style_text_color(l, c, 0);
    lv_obj_set_pos(l, x, y);
    lv_label_set_text(l, "");
    return l;
}

lv_obj_t *boton_texto(lv_obj_t *padre, lv_group_t *g, const char *texto, lv_event_cb_t cb, void *dato)
{
    lv_obj_t *b = lv_btn_create(padre);
    lv_obj_set_height(b, alto_fila() - 4);
    lv_obj_set_width(b, LV_SIZE_CONTENT);
    lv_obj_add_style(b, &st_tarjeta, 0);
    lv_obj_set_style_pad_hor(b, 14, 0);
    lv_obj_add_style(b, &st_tarjeta_foco, LV_STATE_FOCUSED);
    lv_obj_set_style_outline_color(b, C_TURQUESA, LV_STATE_FOCUSED);
    lv_obj_t *l = lv_label_create(b);
    lv_obj_set_style_text_font(l, fuente(T_NORMAL), 0);
    lv_label_set_text(l, texto);
    lv_obj_center(l);
    lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, dato);
    if (g) lv_group_add_obj(g, b);
    return b;
}

// ---------------------------------------------------------------------------
// Campos de texto (TODOS los campos se crean aquí): letra según el ajuste, en las contraseñas
// botón de ojo para ver lo que se escribe, y a la derecha el icono del teclado en pantalla.
// ---------------------------------------------------------------------------
struct CampoPwd { lv_obj_t *ta, *ojo; };
static CampoPwd s_pwd[40];   // (13 del acceso y las notas + 3 de las Utilidades + 6 de la V3 + margen)
static uint8_t s_pwd_n = 0;

static void icono_ojo(lv_obj_t *ojo, bool oculto)
{
    if (!ojo) return;
    lv_label_set_text(lv_obj_get_child(ojo, 0), oculto ? LV_SYMBOL_EYE_OPEN : LV_SYMBOL_EYE_CLOSE);
}

static void ver_contrasena(lv_obj_t *ta, lv_obj_t *ojo, bool oculto)
{
    tp_ver_campo(ta, !oculto);
    icono_ojo(ojo, oculto);
}

void campo_ver_contrasena(lv_obj_t *ta, bool ver)
{
    for (uint8_t i = 0; i < s_pwd_n; i++)
        if (s_pwd[i].ta == ta) return ver_contrasena(ta, s_pwd[i].ojo, !ver);
}

static void ojo_cb(lv_event_t *e)
{
    lv_obj_t *ta = (lv_obj_t *)lv_event_get_user_data(e);
    ver_contrasena(ta, lv_event_get_target(e), !lv_textarea_get_password_mode(ta));
    lv_group_focus_obj(ta);                              // seguir escribiendo en el campo
}

static void ocultar_contrasenas()
{
    for (uint8_t i = 0; i < s_pwd_n; i++) {
        if (s_pwd[i].ta && lv_obj_is_valid(s_pwd[i].ta) && !lv_textarea_get_password_mode(s_pwd[i].ta))
            ver_contrasena(s_pwd[i].ta, s_pwd[i].ojo, true);
    }
}

// Un campo de contraseña que se borra sale de la lista (si no, su sitio en la memoria podría ser luego de otro
// objeto y ocultar_contrasenas lo trataría como un campo: p. ej. los campos de prueba del teclado en pantalla).
static void pwd_borrado_cb(lv_event_t *e)
{
    lv_obj_t *ta = lv_event_get_target(e);
    for (uint8_t i = 0; i < s_pwd_n; i++) {
        if (s_pwd[i].ta != ta) continue;
        s_pwd[i] = s_pwd[--s_pwd_n];
        return;
    }
}

// Límite de caracteres de los campos de varias líneas. (lv_textarea_set_max_length haría
// que LVGL metiera el texto letra a letra al abrir una nota larga: varios segundos.)
static void limitar_cb(lv_event_t *e)
{
    lv_obj_t *ta = lv_event_get_target(e);
    const char *nuevo = (const char *)lv_event_get_param(e);
    uint32_t max = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    if (nuevo && utf8_longitud(lv_textarea_get_text(ta)) + utf8_longitud(nuevo) > max)
        lv_textarea_set_insert_replace(ta, "");
}

lv_obj_t *crear_campo(lv_obj_t *padre, lv_group_t *g, bool contrasena, const char *ayuda, uint32_t max,
                      lv_coord_t alto)
{
    lv_obj_t *fila = lv_obj_create(padre);
    lv_obj_remove_style_all(fila);
    lv_obj_set_size(fila, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(fila, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(fila, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(fila, 6, 0);
    lv_obj_set_style_pad_all(fila, 4, 0);   // sitio para el marco de foco
    lv_obj_clear_flag(fila, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *ta = lv_textarea_create(fila);
    if (alto > 0) {
        lv_obj_set_height(ta, alto);   // varias líneas: Intro = salto de línea
        if (max) lv_obj_add_event_cb(ta, limitar_cb, LV_EVENT_INSERT, (void *)(uintptr_t)max);
    } else {
        lv_textarea_set_one_line(ta, true);
        if (max) lv_textarea_set_max_length(ta, max);
    }
    lv_textarea_set_placeholder_text(ta, ayuda);
    lv_obj_set_flex_grow(ta, 1);
    lv_obj_set_style_text_font(ta, fuente(T_CAMPO), 0);
    lv_group_add_obj(g, ta);

    if (contrasena) {
        lv_textarea_set_password_mode(ta, true);
        lv_obj_t *ojo = nullptr;
        if (ajustes_acc().ojo) {
            ojo = lv_btn_create(fila);
            lv_obj_set_size(ojo, 52, 42);
            lv_obj_add_style(ojo, &st_tarjeta, 0);
            lv_obj_add_style(ojo, &st_tarjeta_foco, LV_STATE_FOCUSED);
            lv_obj_set_style_outline_color(ojo, C_TURQUESA, LV_STATE_FOCUSED);
            lv_obj_t *l = lv_label_create(ojo);
            lv_obj_set_style_text_font(l, &font_es_22, 0);
            lv_label_set_text(l, LV_SYMBOL_EYE_OPEN);
            lv_obj_center(l);
            lv_obj_add_event_cb(ojo, ojo_cb, LV_EVENT_CLICKED, ta);
            lv_group_add_obj(g, ojo);
        }
        if (s_pwd_n < sizeof(s_pwd) / sizeof(s_pwd[0])) s_pwd[s_pwd_n++] = CampoPwd{ta, ojo};
        lv_obj_add_event_cb(ta, pwd_borrado_cb, LV_EVENT_DELETE, nullptr);
    }
    tp_preparar_campo(fila, ta, contrasena);   // marca el campo y pone el icono del teclado (si está activado)
    return ta;
}

// Solo lectura (V3): LVGL avisa (LV_EVENT_INSERT) antes de escribir Y antes de borrar; con el texto de sustitución
// vacío, no hace ninguna de las dos. Poner el texto desde el programa (poner_en_campo) sí funciona.
static void solo_leer_cb(lv_event_t *e) { lv_textarea_set_insert_replace(lv_event_get_target(e), ""); }

void campo_solo_lectura(lv_obj_t *ta)
{
    if (!ta || !lv_obj_is_valid(ta)) return;
    lv_obj_add_flag(ta, FLAG_SOLO_LEER);   // (entrada.cpp: para el teclado no es un campo de texto)
    lv_obj_add_event_cb(ta, solo_leer_cb, LV_EVENT_INSERT, nullptr);
    lv_obj_set_style_opa(ta, LV_OPA_TRANSP, LV_PART_CURSOR);   // sin cursor: no se escribe en él
    lv_obj_t *ico = tp_icono_de(ta);
    if (ico) lv_obj_del(ico);   // sin teclado en pantalla
}

// Pone un texto en un campo. Si es de contraseña, LVGL lo enseñaría en claro 1,5 s (lo que
// tarda en tapar lo último escrito): se rellena con ese tiempo a 0 y nunca se ve.
void poner_en_campo(lv_obj_t *ta, const char *txt)
{
    if (!ta || !lv_obj_is_valid(ta)) return;
    uint16_t t = lv_textarea_get_password_show_time(ta);
    lv_textarea_set_password_show_time(ta, 0);
    lv_textarea_set_text(ta, txt ? txt : "");
    lv_textarea_set_password_show_time(ta, t);
}

// Lo escrito se borra de la RAM antes de vaciar el campo. En modo contraseña, LVGL guarda
// el texto de verdad aparte (lo que devuelve lv_textarea_get_text) y en la etiqueta pone
// puntos (o la última letra un momento): se borran los dos.
void borrar_campo(lv_obj_t *ta)
{
    if (!ta || !lv_obj_is_valid(ta)) return;
    char *t = (char *)lv_textarea_get_text(ta);
    if (t) cripto_borrar(t, strlen(t));
    lv_obj_t *l = lv_textarea_get_label(ta);
    char *lt = l ? lv_label_get_text(l) : nullptr;
    if (lt) cripto_borrar(lt, strlen(lt));
    lv_textarea_set_text(ta, "");
}

// Pasos del arranque (se apuntan en el registro de fallos en el sitio de la pantalla,
// como PASO_BASE + paso: así, si falla al arrancar, se sabe en qué paso).
static const uint8_t PASO_BASE = 0xC0;
// (TX_N = "": el paso 0 no se usa)
static const IdTexto PASO_NOMBRE[] = {TX_N, TX_CIFRADO, TX_PASO_AJUSTES, TX_PASO_MICROSD, TX_GPS, TX_PASO_INTERFAZ,
                                      TX_LVGL, TX_TECLADO_Y_BOLA, TX_PASO_PANTALLAS, TX_PRIMERA_IMAGEN};
static const uint8_t PASOS_N = sizeof(PASO_NOMBRE) / sizeof(PASO_NOMBRE[0]);

// Texto de un fallo guardado (sin datos del usuario: solo direcciones del programa).
static void formatear_fallo(const InfoFallo &f, char *buf, size_t n)
{
    size_t u = 0;
    if (f.con_detalle) {
        u += snprintf(buf + u, n - u, TXT(TIPO), diag_tipo_fallo(f.tipo));
        if (f.motivo[0]) u += snprintf(buf + u, n - u, " (%s)", f.motivo);
        u += snprintf(buf + u, n - u, TXT(DIRECCION_0X_NUCLEO_PILA),
                      (unsigned long)f.pc, (unsigned long)f.nucleo);
        for (int i = 0; i < 4 && u < n; i++)
            if (f.pila[i]) u += snprintf(buf + u, n - u, " 0x%08lX", (unsigned long)f.pila[i]);
    } else {
        u += snprintf(buf + u, n - u, TXT(SIN_DETALLE_DEL_PROGRAMA_BLOQUEO));
    }
    if (u < n) {
        if (f.pantalla >= PASO_BASE && f.pantalla < PASO_BASE + PASOS_N) {
            u += snprintf(buf + u, n - u, TXT(ARRANCANDO_PASO_A_LOS_S),
                          (unsigned long)(f.pantalla - PASO_BASE), texto_de(PASO_NOMBRE[f.pantalla - PASO_BASE]),
                          (unsigned long)f.segundos);
        } else {
            const char *pant = f.pantalla < P_N ? texto_de(NOMBRE_PANTALLA[f.pantalla]) : "?";
            u += snprintf(buf + u, n - u, TXT(PANTALLA_A_LOS_S_ENCENDIDO), pant, (unsigned long)f.segundos);
        }
    }
    if (u < n)
        snprintf(buf + u, n - u, TXT(FIRMWARE_FALLOS_SEGUIDOS),
                 f.elf[0], f.elf[1], f.elf[2], f.elf[3], (unsigned long)f.fallos_seguidos);
}

void ui_texto_fallo(const InfoFallo &f, char *buf, unsigned n)
{
    if (buf && n) formatear_fallo(f, buf, n);
}

static lv_color_t color_gravedad(GravedadReinicio g)
{
    return g == REINICIO_FALLO ? C_ROJO : (g == REINICIO_AVISO ? C_AMBAR : C_VERDE);
}

// ---------------------------------------------------------------------------
// Arranque: motivo del último reinicio (unos segundos)
// ---------------------------------------------------------------------------
static lv_obj_t *s_arr_pie;
static uint32_t s_arr_inicio = 0, s_arr_duracion = 0;

static void crear_arranque()
{
    Pantalla &p = nueva_pantalla(P_ARRANQUE, P_INICIO);
    lv_obj_t *s = p.scr;

    lv_obj_t *t = etiqueta(s, &font_es_22, C_TEXTO, 12, 10);
    lv_label_set_text(t, NO_T("Bóveda"));
    lv_obj_t *v = etiqueta(s, &font_es_14, C_TEXTO2, 120, 16);
    lv_label_set_text_fmt(v, TXT(V_FASE), BOVEDA_VERSION, BOVEDA_FASE);

    lv_obj_t *l = etiqueta(s, &font_es_14, C_TEXTO2, 12, 48);
    lv_label_set_text(l, TXT(ULTIMO_REINICIO_2));
    lv_obj_t *m = etiqueta(s, &font_es_18, color_gravedad(diag_gravedad()), 12, 68);
    lv_obj_set_width(m, 296);
    lv_label_set_long_mode(m, LV_LABEL_LONG_WRAP);
    lv_label_set_text(m, diag_motivo());

    InfoFallo f;
    if (diag_fallo_actual(&f)) {
        static char buf[320];
        formatear_fallo(f, buf, sizeof(buf));
        lv_obj_t *d = etiqueta(s, fuente(T_PEQ), C_TEXTO, 12, 112);
        lv_obj_set_width(d, 296);
        lv_label_set_long_mode(d, LV_LABEL_LONG_WRAP);
        lv_label_set_text(d, buf);
    }

    s_arr_pie = etiqueta(s, &font_es_12, C_TEXTO2, 12, 222);

    switch (diag_gravedad()) {
    case REINICIO_FALLO: s_arr_duracion = 15000; break;
    case REINICIO_AVISO: s_arr_duracion = 5000; break;
    default:             s_arr_duracion = 2000; break;
    }
}

static void actualizar_arranque()
{
    uint32_t pasado = millis() - s_arr_inicio;
    uint32_t quedan = pasado < s_arr_duracion ? (s_arr_duracion - pasado + 999) / 1000 : 0;
    lv_label_set_text_fmt(s_arr_pie, TXT(SIGUE_EN_S_PULSA_UNA_TECLA_PARA), (unsigned long)quedan);
}

// ---------------------------------------------------------------------------
// Pantalla principal
// ---------------------------------------------------------------------------
static lv_obj_t *s_reloj, *s_fecha, *s_estado_gps, *s_estado_sd, *s_temp, *s_tiempo_txt, *s_tiempo_ico;


// Menú en 3 columnas sin que nada se superponga: Notas y
// Configuración a la izquierda, Utilidades (alto, ocupa las dos filas) en el centro y
// Contraseñas y Bóveda USB a la derecha. Los textos van con la letra de 14 px: medidos con
// la fuente, "Configuración" ocupa 101 px y "Utilidades" 72 px; con la de 18 px no caben
// tres columnas. Todo con un margen de 4 px: así el marco de foco (4 px) no tapa nada.
static const lv_coord_t MENU_Y = 106, MENU_MARGEN = 4, MENU_HUECO = 4, MENU_FILA = 60;
static const lv_coord_t MENU_LADO = 105;
static const lv_coord_t MENU_CENTRO = ANCHO - 2 * MENU_MARGEN - 2 * MENU_HUECO - 2 * MENU_LADO;   // 94
static const lv_coord_t MENU_X_CENTRO = MENU_MARGEN + MENU_LADO + MENU_HUECO;                    // 113
static const lv_coord_t MENU_X_DERECHA = MENU_X_CENTRO + MENU_CENTRO + MENU_HUECO;               // 211
static_assert(MENU_X_DERECHA + MENU_LADO + MENU_MARGEN == ANCHO, "las 3 columnas llenan el ancho");
static_assert(MENU_Y + MENU_MARGEN + 2 * MENU_FILA + MENU_HUECO <= ALTO - MENU_MARGEN, "y el alto");

static lv_obj_t *boton_menu(lv_obj_t *padre, lv_group_t *g, const char *icono, const lv_font_t *f_icono,
                            const char *texto, lv_color_t color, PantallaId destino,
                            lv_coord_t x, lv_coord_t y, lv_coord_t w, lv_coord_t h)
{
    lv_obj_t *b = lv_btn_create(padre);
    lv_obj_set_pos(b, x, y);
    lv_obj_set_size(b, w, h);
    lv_obj_add_style(b, &st_tarjeta, 0);
    lv_obj_set_style_pad_hor(b, 2, 0);
    lv_obj_add_style(b, &st_tarjeta_foco, LV_STATE_FOCUSED);
    lv_obj_set_style_outline_color(b, color, LV_STATE_FOCUSED);
    lv_obj_set_style_bg_color(b, C_FONDO, LV_STATE_PRESSED);
    lv_obj_set_flex_flow(b, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(b, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(b, 4, 0);

    lv_obj_t *ico = lv_label_create(b);
    lv_obj_set_style_text_font(ico, f_icono, 0);
    lv_obj_set_style_text_color(ico, color, 0);
    lv_label_set_text(ico, icono);

    lv_obj_t *l = lv_label_create(b);
    lv_obj_set_style_text_font(l, &font_es_14, 0);
    lv_label_set_text(l, texto);

    lv_obj_add_event_cb(b, ir_a_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)destino);
    lv_group_add_obj(g, b);
    return b;
}

static void actualizar_inicio()
{
    if (hora_valida()) {
        time_t t = time(nullptr);
        struct tm lt;
        localtime_r(&t, &lt);
        lv_label_set_text_fmt(s_reloj, "%02d:%02d", lt.tm_hour, lt.tm_min);
        char f[48];   // «Sábado, 5 de diciembre» · «Saturday, December 5»
        lv_label_set_text(s_fecha, idioma_fecha(f, sizeof(f), FECHA_SEMANA, lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday,
                                                lt.tm_wday));
    } else {
        lv_label_set_text(s_reloj, "--:--");
        lv_label_set_text(s_fecha, ui_ajustes_sin_hora());
    }

    // Tiempo (Fase 6): lo último que trajo Open-Meteo, o por qué no hay dato.
    TiempoInicio ti;
    ui_ajustes_tiempo(&ti);
    static const char *const ICO[3] = {ICO_SOL, ICO_SOLNUBE, ICO_LLUVIA};
    const char *ico = ti.hay ? ICO[ti.ico <= TIEMPO_LLUVIA ? ti.ico : TIEMPO_SOLNUBE] : ICO_SOLNUBE;
    if (strcmp(lv_label_get_text(s_tiempo_ico), ico) != 0) lv_label_set_text(s_tiempo_ico, ico);
    lv_obj_set_style_text_color(s_tiempo_ico, !ti.hay ? C_TEXTO2 : ti.ico == TIEMPO_SOL ? C_AMBAR
                                              : ti.ico == TIEMPO_LLUVIA ? C_TURQUESA : C_TEXTO, 0);
    char g[16];
    if (ti.hay) snprintf(g, sizeof(g), "%d°", ti.grados);
    else snprintf(g, sizeof(g), "--°");
    if (strcmp(lv_label_get_text(s_temp), g) != 0) lv_label_set_text(s_temp, g);
    if (strcmp(lv_label_get_text(s_tiempo_txt), ti.linea) != 0) lv_label_set_text(s_tiempo_txt, ti.linea);

    switch (gps_estado()) {
    case GPS_DETECTANDO:
        lv_label_set_text(s_estado_gps, TXT(BUSCANDO_EL_GPS));
        lv_obj_set_style_text_color(s_estado_gps, C_TEXTO2, 0);
        break;
    case GPS_NO_ENCONTRADO:
        lv_label_set_text(s_estado_gps, TXT(GPS_NO_DETECTADO));
        lv_obj_set_style_text_color(s_estado_gps, C_ROJO, 0);
        break;
    case GPS_SIN_POSICION:
        lv_label_set_text_fmt(s_estado_gps, TXT(GPS_SIN_SENAL_SAT), gps_satelites());
        lv_obj_set_style_text_color(s_estado_gps, C_AMBAR, 0);
        break;
    case GPS_CON_POSICION:
        lv_label_set_text_fmt(s_estado_gps, TXT(GPS_SATELITES), gps_satelites());
        lv_obj_set_style_text_color(s_estado_gps, C_VERDE, 0);
        break;
    }

    if (storage_sd_lista()) {
        lv_label_set_text(s_estado_sd, NO_T(LV_SYMBOL_SD_CARD "  SD"));
        lv_obj_set_style_text_color(s_estado_sd, C_VERDE, 0);
    } else {
        lv_label_set_text(s_estado_sd, TXT(SIN_SD));
        lv_obj_set_style_text_color(s_estado_sd, C_ROJO, 0);
    }
}

static void al_mostrar_inicio()
{
    actualizar_inicio();
    ui_ajustes_inicio_visto();   // ¿toca actualizar el tiempo o la hora por Internet?
}

static void crear_inicio()
{
    Pantalla &p = nueva_pantalla(P_INICIO, P_INICIO);
    lv_obj_t *s = p.scr;

    s_reloj = lv_label_create(s);
    lv_obj_set_style_text_font(s_reloj, &font_reloj_56, 0);
    lv_label_set_text(s_reloj, "--:--");
    lv_obj_set_pos(s_reloj, 10, 0);

    s_fecha = lv_label_create(s);
    lv_obj_set_style_text_font(s_fecha, &font_es_18, 0);
    lv_obj_set_pos(s_fecha, 12, 60);

    s_estado_gps = lv_label_create(s);
    lv_obj_set_style_text_font(s_estado_gps, fuente(T_PEQ), 0);
    lv_obj_set_pos(s_estado_gps, 12, 86);

    s_estado_sd = lv_label_create(s);
    lv_obj_set_style_text_font(s_estado_sd, fuente(T_PEQ), 0);
    lv_obj_align(s_estado_sd, LV_ALIGN_TOP_RIGHT, -12, 86);

    // Tiempo (Fase 6, Open-Meteo: ui_ajustes.cpp)
    s_tiempo_ico = lv_label_create(s);
    lv_obj_set_style_text_font(s_tiempo_ico, &font_tiempo_40, 0);
    lv_obj_set_style_text_color(s_tiempo_ico, C_TEXTO2, 0);
    lv_label_set_text(s_tiempo_ico, ICO_SOLNUBE);
    lv_obj_set_pos(s_tiempo_ico, 166, 8);   // (V9) la esquina es de la batería

    s_temp = lv_label_create(s);
    lv_obj_set_style_text_font(s_temp, &font_es_22, 0);
    lv_label_set_text(s_temp, "--°");
    lv_obj_set_pos(s_temp, 212, 16);

    s_tiempo_txt = lv_label_create(s);
    lv_obj_set_style_text_font(s_tiempo_txt, &font_es_12, 0);
    lv_obj_set_style_text_color(s_tiempo_txt, C_TEXTO2, 0);
    lv_label_set_text(s_tiempo_txt, TXT(SIN_DATOS));
    // Una sola línea a la derecha, sin pisar el reloj (si no cabe, acaba en «...»).
    lv_obj_set_width(s_tiempo_txt, 140);
    lv_label_set_long_mode(s_tiempo_txt, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_align(s_tiempo_txt, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_align(s_tiempo_txt, LV_ALIGN_TOP_RIGHT, -12, 44);

    // Menú: 3 columnas (ver MENU_*). El foco va por filas: Notas, Utilidades, Contraseñas,
    // Configuración y Bóveda USB.
    lv_obj_t *rejilla = lv_obj_create(s);
    lv_obj_remove_style_all(rejilla);
    lv_obj_set_size(rejilla, ANCHO, ALTO - MENU_Y);
    lv_obj_set_pos(rejilla, 0, MENU_Y);
    lv_obj_clear_flag(rejilla, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(rejilla, LV_OBJ_FLAG_OVERFLOW_VISIBLE);   // que el marco de foco no se corte

    const lv_coord_t y1 = MENU_MARGEN, y2 = MENU_MARGEN + MENU_FILA + MENU_HUECO;
    boton_menu(rejilla, p.grp, ICO_NOTA, &font_iconos_26, TXT(NOTAS), C_AMBAR, P_NOTAS,
               MENU_MARGEN, y1, MENU_LADO, MENU_FILA);
    boton_menu(rejilla, p.grp, ICO_UTIL, &font_tiempo_40, TXT(UTILIDADES), C_VERDE, P_UTILIDADES,
               MENU_X_CENTRO, y1, MENU_CENTRO, 2 * MENU_FILA + MENU_HUECO);
    boton_menu(rejilla, p.grp, ICO_LLAVE, &font_iconos_26, TXT(CONTRASENAS), C_TURQUESA, P_CLAVES,
               MENU_X_DERECHA, y1, MENU_LADO, MENU_FILA);
    boton_menu(rejilla, p.grp, ICO_AJUSTES, &font_iconos_26, TXT(CONFIGURACION), C_GRIS_AZUL, P_AJUSTES,
               MENU_MARGEN, y2, MENU_LADO, MENU_FILA);
    boton_menu(rejilla, p.grp, ICO_TRANSFERIR, &font_iconos_26, TXT(TRANSFERIR), C_VIOLETA, P_USB,
               MENU_X_DERECHA, y2, MENU_LADO, MENU_FILA);

    p.al_mostrar = al_mostrar_inicio;
}

// ---------------------------------------------------------------------------
// Configuración
// ---------------------------------------------------------------------------
static lv_obj_t *s_btn_bola_txt;

static void texto_bola()
{
    lv_label_set_text(s_btn_bola_txt, ajustes_modo_bola() == BOLA_RATON
                      ? TXT(BOLA_RATON_FLECHITA) : TXT(BOLA_NAVEGACION_SCROLL));
}

static void cambiar_bola_cb(lv_event_t *e)
{
    (void)e;
    ModoBola m = (ajustes_modo_bola() == BOLA_RATON) ? BOLA_NAVEGACION : BOLA_RATON;
    ajustes_set_modo_bola(m);
    entrada_set_modo_bola(m);
    texto_bola();
}

static void bloquear_cb(lv_event_t *e)
{
    (void)e;
    ui_auth_bloquear(TXT(BOVEDA_BLOQUEADA));
}

static void crear_ajustes()
{
    Pantalla &p = nueva_pantalla(P_AJUSTES, P_INICIO);
    lv_obj_t *atras_btn = cabecera(p, ICO_AJUSTES, TXT(CONFIGURACION), C_GRIS_AZUL);
    lv_obj_t *lista = lista_bajo_cabecera(p);

    lv_obj_t *b = fila_lista(lista, p.grp, LV_SYMBOL_SHUFFLE, "");
    s_btn_bola_txt = lv_obj_get_child(b, 1);
    texto_bola();
    lv_obj_add_event_cb(b, cambiar_bola_cb, LV_EVENT_CLICKED, nullptr);

    // V4: el idioma. El texto va en los dos idiomas: así se encuentra aunque se haya elegido el otro sin querer.
    b = fila_lista(lista, p.grp, LV_SYMBOL_LIST, TXT(IDIOMA_LANGUAGE));
    lv_obj_add_event_cb(b, ir_a_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)P_AJ_IDIOMA);

    // Fase 6
    b = fila_lista(lista, p.grp, LV_SYMBOL_WIFI, TXT(WI_FI));
    lv_obj_add_event_cb(b, ir_a_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)P_AJ_WIFI);
    b = fila_lista(lista, p.grp, LV_SYMBOL_BELL, TXT(HORA_Y_ZONA_HORARIA));
    lv_obj_add_event_cb(b, ir_a_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)P_AJ_HORA);
    b = fila_lista(lista, p.grp, LV_SYMBOL_IMAGE, TXT(TIEMPO));
    lv_obj_add_event_cb(b, ir_a_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)P_AJ_TIEMPO);
    b = fila_lista(lista, p.grp, LV_SYMBOL_WARNING, TXT(SEGURIDAD));
    lv_obj_add_event_cb(b, ir_a_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)P_AJ_SEGURIDAD);
    // Fase 7
    b = fila_lista(lista, p.grp, LV_SYMBOL_LOOP, TXT(TRANSFERIR_HTTP_O_HTTPS));
    lv_obj_add_event_cb(b, ir_a_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)P_AJ_CERT);
    // V3: escribir por USB como un teclado (distribución, velocidad y un texto de prueba)
    b = fila_lista(lista, p.grp, LV_SYMBOL_USB, TXT(TECLADO_USB));
    lv_obj_add_event_cb(b, ir_a_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)P_AJ_USB);

    b = fila_lista(lista, p.grp, LV_SYMBOL_KEYBOARD, TXT(ACCESIBILIDAD));
    lv_obj_add_event_cb(b, ir_a_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)P_ACCESIBILIDAD);
    b = fila_lista(lista, p.grp, LV_SYMBOL_BATTERY_FULL, TXT(BAT_TITULO));   // (V9, 6.8)
    lv_obj_add_event_cb(b, ir_a_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)P_BATERIA);

    b = fila_lista(lista, p.grp, LV_SYMBOL_EYE_OPEN, TXT(DIAGNOSTICO));
    lv_obj_add_event_cb(b, ir_a_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)P_DIAG);

    b = fila_lista(lista, p.grp, LV_SYMBOL_EYE_CLOSE, TXT(BLOQUEAR_AHORA));
    lv_obj_add_event_cb(b, bloquear_cb, LV_EVENT_CLICKED, nullptr);

    lv_obj_t *nota = lv_label_create(lista);
    lv_obj_set_style_text_font(nota, fuente(T_PEQ), 0);
    lv_obj_set_style_text_color(nota, C_TEXTO2, 0);
    lv_obj_set_width(nota, LV_PCT(100));
    lv_label_set_long_mode(nota, LV_LABEL_LONG_WRAP);
    lv_label_set_text(nota, TXT(SEGURIDAD_LIMITE_DE_FALLOS));

    lv_group_add_obj(p.grp, atras_btn);
}

// ---------------------------------------------------------------------------
// Configuración → Idioma (V4): español o inglés. Se aplica al momento: se rehacen todas las pantallas (como
// al cambiar el tamaño de letra) y se guarda en la NVS (ajustes.h).
// ---------------------------------------------------------------------------
static lv_obj_t *s_idioma_btn[IDIOMA_N], *s_idioma_msg;
static bool s_idioma_sin_guardar = false;   // la NVS falló al guardarlo: vale hasta apagar

static void pintar_idioma()
{
    // Cada idioma, con su nombre en ese idioma; el elegido, con la marca.
    static const char *const NOMBRE[IDIOMA_N] = {NO_T("Español"), NO_T("English")};
    for (int i = 0; i < IDIOMA_N; i++) {
        char t[48];
        snprintf(t, sizeof(t), i == idioma_actual() ? "%s  " LV_SYMBOL_OK : "%s", NOMBRE[i]);
        lv_label_set_text(lv_obj_get_child(s_idioma_btn[i], 0), t);
    }
    lv_label_set_text(s_idioma_msg, s_idioma_sin_guardar ? TXT(NO_SE_PUDO_GUARDAR_EL_IDIOMA) : "");
}

static void idioma_cb(lv_event_t *e)
{
    Idioma i = (Idioma)(uintptr_t)lv_event_get_user_data(e);
    if (i == idioma_actual()) return;
    s_idioma_sin_guardar = !ajustes_set_idioma(i == IDIOMA_EN ? AJ_IDIOMA_EN : AJ_IDIOMA_ES);
    idioma_poner(i);
    pedir_reconstruccion(P_AJ_IDIOMA, i);   // todas las pantallas, ya en el idioma nuevo
}

static void crear_aj_idioma()
{
    Pantalla &p = nueva_pantalla(P_AJ_IDIOMA, P_AJUSTES);
    lv_obj_t *atras = cabecera(p, ICO_AJUSTES, TXT(IDIOMA_LANGUAGE), C_GRIS_AZUL);
    lv_obj_t *c = cuerpo(p, false);
    for (int i = 0; i < IDIOMA_N; i++) {
        lv_obj_t *f = lv_obj_create(c);
        lv_obj_remove_style_all(f);
        lv_obj_set_size(f, LV_PCT(100), LV_SIZE_CONTENT);
        lv_obj_set_style_pad_all(f, 4, 0);   // sitio para el marco de foco
        lv_obj_clear_flag(f, LV_OBJ_FLAG_SCROLLABLE);
        s_idioma_btn[i] = boton_texto(f, p.grp, "", idioma_cb, (void *)(uintptr_t)i);
        lv_obj_set_size(s_idioma_btn[i], LV_PCT(100), alto_fila() + 10);
    }
    s_idioma_msg = parrafo(c, T_PEQ, C_AMBAR, "");
    parrafo(c, T_PEQ, C_TEXTO2, TXT(EL_IDIOMA_DE_LAS_PANTALLAS));
    parrafo(c, T_PEQ, C_TEXTO2, TXT(EL_TECLADO_DEL_ORDENADOR_APARTE));
    lv_group_add_obj(p.grp, atras);
    p.al_mostrar = pintar_idioma;
    pintar_idioma();
}

// ---------------------------------------------------------------------------
// Configuración → Accesibilidad
// ---------------------------------------------------------------------------
enum OpcAcc : uint8_t { A_PERS, A_LARGA, A_LARGA_MS, A_ENE, A_ATRAS, A_OJO, A_LETRA, A_BOLA, A_REBOTE, A_BORDE, A_N };
static lv_obj_t *s_acc_btn[A_N], *s_acc_lbl[A_N];
static const uint16_t LARGA_OPC[] = {400, 500, 600, 800, 1000, 1200};
static const uint16_t REBOTE_OPC[] = {0, 150, 250, 400};
static bool s_reconstruir = false;
static PantallaId s_reconstruir_destino = P_INICIO;
static int s_reconstruir_foco = -1;

void pedir_reconstruccion(PantallaId destino, int foco)
{
    s_reconstruir = true;   // se hace en ui_loop(), fuera de los eventos de LVGL
    s_reconstruir_destino = destino;
    s_reconstruir_foco = foco;
}

static void segundos_txt(char *b, size_t n, uint16_t ms)
{
    if (ms % 100 == 0) snprintf(b, n, "%u%c%u s", ms / 1000, idioma_coma_decimal(), (ms % 1000) / 100);
    else snprintf(b, n, "%u%c%02u s", ms / 1000, idioma_coma_decimal(), (ms % 1000) / 10);
}

static void texto_opc_acc(OpcAcc o, char *b, size_t n)
{
    const ConfigAcc &a = ajustes_acc();
    const char *SI = TXT(N_66BB6A_SI), *NO = NO_T("#8A96A8 No#");
    char s[16];
    switch (o) {
    case A_PERS:     snprintf(b, n, TXT(TECLAS_PERSISTENTES), a.persistentes ? SI : NO); break;
    case A_LARGA:    snprintf(b, n, TXT(PULSACION_LARGA_TILDE), a.pulsacion_larga ? SI : NO); break;
    case A_LARGA_MS: segundos_txt(s, sizeof(s), a.larga_ms); snprintf(b, n, TXT(TIEMPO_DE_PULSACION_26C6DA), s); break;
    case A_ENE:      snprintf(b, n, TXT(TECLADO_EN_PANTALLA_2), a.teclado_pantalla ? SI : NO); break;
    case A_ATRAS:    snprintf(b, n, TXT(BOTON_ATRAS_GRANDE), a.atras_grande ? SI : NO); break;
    case A_OJO:      snprintf(b, n, TXT(OJO_EN_CONTRASENAS), a.ojo ? SI : NO); break;
    case A_LETRA:    snprintf(b, n, TXT(TAMANO_DE_LETRA_26C6DA), a.letra_grande ? TXT(GRANDE) : TXT(NORMAL_2)); break;
    case A_BOLA: {
        const char *V[3] = {TXT(LENTA_2), TXT(NORMAL_2), TXT(RAPIDA)};
        snprintf(b, n, TXT(VELOCIDAD_DE_LA_BOLA_26C6DA), V[a.vel_bola > 2 ? 1 : a.vel_bola]);
        break;
    }
    case A_REBOTE:
        if (!a.rebote_ms) snprintf(b, n, TXT(IGNORAR_REPETICIONES), NO);
        else { segundos_txt(s, sizeof(s), a.rebote_ms); snprintf(b, n, TXT(IGNORAR_REPETICIONES_26C6DA), s); }
        break;
    case A_BORDE:    snprintf(b, n, TXT(DESPLAZAR_EN_LOS_BORDES), ajustes_borde() ? SI : NO); break;
    default: b[0] = 0; break;
    }
}

static void refrescar_acc()
{
    char b[96];
    for (int o = 0; o < A_N; o++) {
        texto_opc_acc((OpcAcc)o, b, sizeof(b));
        lv_label_set_text(s_acc_lbl[o], b);
    }
}

template <size_t N> static uint16_t siguiente(const uint16_t (&opc)[N], uint16_t actual)
{
    for (size_t i = 0; i < N; i++) if (opc[i] == actual) return opc[(i + 1) % N];
    return opc[0];
}

static void acc_cb(lv_event_t *e)
{
    OpcAcc o = (OpcAcc)(uintptr_t)lv_event_get_user_data(e);
    ConfigAcc a = ajustes_acc();
    bool rehacer = false;
    switch (o) {
    case A_PERS:
        a.persistentes = !a.persistentes;
        if (!a.persistentes)
            for (int m = 0; m < MOD_N; m++) entrada_set_estado_mod((Modificador)m, MOD_LIBRE);
        break;
    case A_LARGA:    a.pulsacion_larga = !a.pulsacion_larga; break;
    case A_LARGA_MS: a.larga_ms = siguiente(LARGA_OPC, a.larga_ms); break;
    case A_ENE:      a.teclado_pantalla = !a.teclado_pantalla; rehacer = true; break;   // (el icono de cada campo)
    case A_ATRAS:    a.atras_grande = !a.atras_grande; rehacer = true; break;
    case A_OJO:      a.ojo = !a.ojo; rehacer = true; break;
    case A_LETRA:    a.letra_grande = !a.letra_grande; rehacer = true; break;
    case A_BOLA:     a.vel_bola = (a.vel_bola + 1) % 3; break;
    case A_REBOTE:   a.rebote_ms = siguiente(REBOTE_OPC, a.rebote_ms); break;
    case A_BORDE:    ajustes_set_borde(!ajustes_borde()); refrescar_acc(); return;   // (no va en ConfigAcc)
    default: break;
    }
    ajustes_set_acc(a);
    if (rehacer) pedir_reconstruccion(P_ACCESIBILIDAD, o);
    else refrescar_acc();
}

static lv_obj_t *s_acc_aviso_raw;

static void al_mostrar_acc()
{
    refrescar_acc();
    bool raw = entrada_modo_teclado() == TEC_RAW;
    if (raw) lv_obj_add_flag(s_acc_aviso_raw, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_clear_flag(s_acc_aviso_raw, LV_OBJ_FLAG_HIDDEN);
}

static void crear_accesibilidad()
{
    Pantalla &p = nueva_pantalla(P_ACCESIBILIDAD, P_AJUSTES);
    lv_obj_t *atras_btn = cabecera(p, LV_SYMBOL_KEYBOARD, TXT(ACCESIBILIDAD), C_GRIS_AZUL);
    lv_obj_t *lista = lista_bajo_cabecera(p);

    lv_obj_t *intro = lv_label_create(lista);
    lv_obj_set_width(intro, LV_PCT(100));
    lv_label_set_long_mode(intro, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(intro, fuente(T_PEQ), 0);
    lv_obj_set_style_text_color(intro, C_TEXTO2, 0);
    lv_label_set_text(intro, TXT(PARA_ESCRIBIR_CON_LOS_PULGARES));

    s_acc_aviso_raw = lv_label_create(lista);
    lv_obj_set_width(s_acc_aviso_raw, LV_PCT(100));
    lv_label_set_long_mode(s_acc_aviso_raw, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(s_acc_aviso_raw, fuente(T_PEQ), 0);
    lv_obj_set_style_text_color(s_acc_aviso_raw, C_AMBAR, 0);
    lv_label_set_text(s_acc_aviso_raw, TXT(AVISO_EL_TECLADO_NO_ESTA_EN_MODO));

    static const char *const ICO[A_N] = {
        LV_SYMBOL_KEYBOARD, LV_SYMBOL_EDIT, LV_SYMBOL_LOOP, LV_SYMBOL_PLUS, LV_SYMBOL_LEFT,
        LV_SYMBOL_EYE_OPEN, LV_SYMBOL_BARS, LV_SYMBOL_SHUFFLE, LV_SYMBOL_STOP, LV_SYMBOL_DOWN,
    };
    for (int o = 0; o < A_N; o++) {
        s_acc_btn[o] = fila_lista(lista, p.grp, ICO[o], "");
        s_acc_lbl[o] = lv_obj_get_child(s_acc_btn[o], 1);
        lv_label_set_recolor(s_acc_lbl[o], true);
        lv_obj_add_event_cb(s_acc_btn[o], acc_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)o);
    }

    lv_obj_t *ayuda = lv_label_create(lista);
    lv_obj_set_width(ayuda, LV_PCT(100));
    lv_label_set_long_mode(ayuda, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(ayuda, fuente(T_PEQ), 0);
    lv_obj_set_style_text_color(ayuda, C_TEXTO2, 0);
    lv_label_set_text(ayuda,
        TXT(TECLAS_PERSISTENTES_TOCA_MAYUS));

    refrescar_acc();
    lv_group_add_obj(p.grp, atras_btn);
    p.al_mostrar = al_mostrar_acc;
}

// ---------------------------------------------------------------------------
// Diagnóstico (menú)
// ---------------------------------------------------------------------------
static void crear_diag()
{
    Pantalla &p = nueva_pantalla(P_DIAG, P_AJUSTES);
    lv_obj_t *atras_btn = cabecera(p, ICO_AJUSTES, TXT(DIAGNOSTICO), C_GRIS_AZUL);
    lv_obj_t *lista = lista_bajo_cabecera(p);

    // Primero «Probarlo todo»: todas las pruebas automáticas seguidas.
    lv_obj_t *b = fila_lista(lista, p.grp, LV_SYMBOL_PLAY, TXT(PROBARLO_TODO));
    lv_obj_add_event_cb(b, ir_a_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)P_DIAG_TODO);
    b = fila_lista(lista, p.grp, LV_SYMBOL_DRIVE, TXT(MEMORIA_RAM_INTERNA_Y_PSRAM));
    lv_obj_add_event_cb(b, ir_a_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)P_DIAG_MEMORIA);
    b = fila_lista(lista, p.grp, LV_SYMBOL_OK, TXT(PRUEBAS_DE_CIFRADO_NIST_RFC));
    lv_obj_add_event_cb(b, ir_a_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)P_DIAG_CIFRADO);
    b = fila_lista(lista, p.grp, LV_SYMBOL_CHARGE, TXT(VELOCIDAD_DE_PBKDF2));
    lv_obj_add_event_cb(b, ir_a_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)P_DIAG_PBKDF2);
    b = fila_lista(lista, p.grp, LV_SYMBOL_SD_CARD, TXT(BOVEDA_DE_PRUEBA_EN_LA_SD));
    lv_obj_add_event_cb(b, ir_a_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)P_DIAG_BOVEDA);
    b = fila_lista(lista, p.grp, LV_SYMBOL_FILE, TXT(PRUEBAS_DE_NOTAS_Y_CONTRASENAS));
    lv_obj_add_event_cb(b, ir_a_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)P_DIAG_FASE4);
    b = fila_lista(lista, p.grp, LV_SYMBOL_SETTINGS, TXT(PRUEBAS_DE_LAS_UTILIDADES));
    lv_obj_add_event_cb(b, ir_a_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)P_DIAG_UTIL);
    b = fila_lista(lista, p.grp, LV_SYMBOL_WIFI, TXT(WI_FI_HORA_Y_TIEMPO));
    lv_obj_add_event_cb(b, ir_a_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)P_DIAG_RED);
    b = fila_lista(lista, p.grp, LV_SYMBOL_UPLOAD, TXT(TRANSFERIR_POR_LA_WEB));
    lv_obj_add_event_cb(b, ir_a_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)P_DIAG_WEB);
    b = fila_lista(lista, p.grp, LV_SYMBOL_KEYBOARD, TXT(TECLADO_EN_PANTALLA));
    lv_obj_add_event_cb(b, ir_a_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)P_DIAG_TP);
    b = fila_lista(lista, p.grp, LV_SYMBOL_AUDIO, TXT(GRABADORA_DE_VOZ));
    lv_obj_add_event_cb(b, ir_a_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)P_DIAG_GRAB);
    b = fila_lista(lista, p.grp, LV_SYMBOL_USB, TXT(TECLADO_USB));
    lv_obj_add_event_cb(b, ir_a_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)P_DIAG_USB);
    b = fila_lista(lista, p.grp, LV_SYMBOL_KEYBOARD, TXT(TECLADO_Y_RATON));
    lv_obj_add_event_cb(b, ir_a_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)P_DIAG_TR);
    b = fila_lista(lista, p.grp, LV_SYMBOL_LIST, TXT(SB_PRUEBAS_TITULO));
    lv_obj_add_event_cb(b, ir_a_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)P_DIAG_SB);
    b = fila_lista(lista, p.grp, LV_SYMBOL_LIST, TXT(IDIOMA_DOS_IDIOMAS));
    lv_obj_add_event_cb(b, ir_a_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)P_DIAG_IDIOMA);
    b = fila_lista(lista, p.grp, LV_SYMBOL_KEYBOARD, TXT(CODIGOS_DE_TECLAS_MODO_RAW));
    lv_obj_add_event_cb(b, ir_a_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)P_DIAG_TECLAS);
    b = fila_lista(lista, p.grp, LV_SYMBOL_EDIT, TXT(ESCRIBIR_CON_N_Y_TILDES));
    lv_obj_add_event_cb(b, ir_a_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)P_TECLADO);
    b = fila_lista(lista, p.grp, LV_SYMBOL_REFRESH, TXT(ULTIMO_REINICIO_Y_FALLO));
    lv_obj_add_event_cb(b, ir_a_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)P_DIAG_REINICIO);
    b = fila_lista(lista, p.grp, LV_SYMBOL_BATTERY_FULL, TXT(BAT_TITULO));   // (V9, 6.8) la misma de Configuración
    lv_obj_add_event_cb(b, ir_a_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)P_BATERIA);
    b = fila_lista(lista, p.grp, LV_SYMBOL_LIST, TXT(INFORMACION_DEL_EQUIPO));
    lv_obj_add_event_cb(b, ir_a_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)P_INFO);

    lv_group_add_obj(p.grp, atras_btn);
}

// ---------------------------------------------------------------------------
// Diagnóstico: códigos de teclas
// ---------------------------------------------------------------------------
static lv_obj_t *s_dt_modo, *s_dt_i2c, *s_dt_lista;
static char s_dt_lineas[6][96];
static uint32_t s_dt_refresco = 0;

static void texto_resultado(uint32_t r, char *out, size_t n)
{
    switch (r) {
    case 0:                snprintf(out, n, TXT(NADA)); return;
    case RES_TECLA_MUERTA: snprintf(out, n, TXT(TECLA_MUERTA_FALTA_LA_LETRA)); return;
    case RES_MOD_UNA_VEZ:  snprintf(out, n, TXT(ACTIVA_PARA_LA_SIGUIENTE_TECLA)); return;
    case RES_MOD_FIJO:     snprintf(out, n, TXT(FIJADA_DOBLE_TOQUE)); return;
    case RES_MOD_LIBRE:    snprintf(out, n, "desactivada"); return;
    case RES_IGNORADA:     snprintf(out, n, TXT(IGNORADA_REPETIDA_MUY_RAPIDO)); return;
    case RES_LUZ:          snprintf(out, n, TXT(LUZ_DEL_TECLADO)); return;
    case RES_MICRO:        snprintf(out, n, TXT(MICROFONO_GRABADORA)); return;
    case LV_KEY_ENTER:     snprintf(out, n, TXT(INTRO_2)); return;
    case LV_KEY_BACKSPACE: snprintf(out, n, TXT(RETROCESO)); return;
    case LV_KEY_ESC:       snprintf(out, n, TXT(SALIR_2)); return;
    case LV_KEY_PREV:      snprintf(out, n, TXT(FOCO_ANTERIOR)); return;
    case LV_KEY_NEXT:      snprintf(out, n, TXT(FOCO_SIGUIENTE)); return;
    default: break;
    }
    char b[5] = {0};
    uint8_t k = utf8_codificar(r, b);
    size_t u = 0;
    if (r == ' ') u += snprintf(out + u, n - u, TXT(ESPACIO_2));
    else if (k) u += snprintf(out + u, n - u, "%s", b);
    u += snprintf(out + u, n - u, "  U+%04lX ", (unsigned long)r);
    for (uint8_t i = 0; i < k && u < n; i++) u += snprintf(out + u, n - u, " %02X", (uint8_t)b[i]);
}

static void dt_nueva_linea(const EventoTecla &e)
{
    for (int i = 5; i > 0; i--) memcpy(s_dt_lineas[i], s_dt_lineas[i - 1], sizeof(s_dt_lineas[0]));
    char res[48];
    texto_resultado(e.resultado, res, sizeof(res));
    char *l = s_dt_lineas[0];
    size_t n = sizeof(s_dt_lineas[0]);
    if (e.origen == 0) {
        const char *nombre = entrada_nombre_tecla(e.col, e.fila);
        bool es_mod = !strcmp(nombre, TXT(SYM)) || !strcmp(nombre, TXT(ALT)) || !strcmp(nombre, TXT(MAYUS_IZQ)) ||
                      !strcmp(nombre, TXT(MAYUS_DER));
        snprintf(l, n, NO_T("%s%s%s%s (c%u f%u) → %s"),
                 (!es_mod && (e.mods & 1)) ? NO_T("Sym+") : "", (!es_mod && (e.mods & 2)) ? NO_T("Alt+") : "",
                 (!es_mod && (e.mods & 4)) ? TXT(MAYUS) : "", nombre, e.col, e.fila, res);
    } else {
        if (e.byte >= 0x20 && e.byte < 0x7F)
            snprintf(l, n, NO_T("byte 0x%02X '%c' → %s"), e.byte, e.byte, res);
        else
            snprintf(l, n, NO_T("byte 0x%02X → %s"), e.byte, res);
    }
    char todo[6 * 96 + 8];
    size_t u = 0;
    for (int i = 0; i < 6 && s_dt_lineas[i][0]; i++)
        u += snprintf(todo + u, sizeof(todo) - u, "%s%s", i ? "\n" : "", s_dt_lineas[i]);
    lv_label_set_text(s_dt_lista, u ? todo : "");
}

static const char *color_mod(bool fisico, EstadoMod e)
{
    if (fisico) return NO_T("#66BB6A");          // mantenida
    if (e == MOD_FIJO) return NO_T("#26C6DA");   // fijada
    if (e == MOD_UNA_VEZ) return NO_T("#FFB300"); // una vez
    return "#4A5566";
}

static void actualizar_diag_teclas()
{
    EventoTecla e;
    while (entrada_tomar_evento(&e)) dt_nueva_linea(e);

    uint32_t ahora = millis();
    if (ahora - s_dt_refresco < 100) return;
    s_dt_refresco = ahora;

    switch (entrada_modo_teclado()) {
    case TEC_RAW:
        lv_label_set_text(s_dt_modo, TXT(MODO_RAW_ACTIVO_ALT_N_N));
        lv_obj_set_style_text_color(s_dt_modo, C_VERDE, 0);
        break;
    case TEC_TECLA_MUERTA:
        lv_label_set_text(s_dt_modo, TXT(MODO_RAW_NO_TECLA_MUERTA_Y_LUEGO));
        lv_obj_set_style_text_color(s_dt_modo, C_TURQUESA, 0);
        break;
    case TEC_DETECTANDO:
        lv_label_set_text(s_dt_modo, TXT(MODO_RAW_DETECTANDO_PULSA_UNA));
        lv_obj_set_style_text_color(s_dt_modo, C_AMBAR, 0);
        break;
    default:
        lv_label_set_text(s_dt_modo, TXT(TECLADO_NO_DETECTADO));
        lv_obj_set_style_text_color(s_dt_modo, C_ROJO, 0);
        break;
    }

    uint8_t b[5], n = 0;
    entrada_ultima_lectura_i2c(b, &n);
    if (entrada_modo_teclado() == TEC_RAW || entrada_modo_teclado() == TEC_DETECTANDO) {
        bool sym = b[0] & 4, alt = b[0] & 16, may = (b[1] & 64) || (b[2] & 8);
        lv_label_set_text_fmt(s_dt_i2c, TXT(I2C_BYTES_SYM_ALT_MAYUS),
                              n, b[0], b[1], b[2], b[3], b[4],
                              color_mod(sym, entrada_estado_mod(MOD_SYM)),
                              color_mod(alt, entrada_estado_mod(MOD_ALT)),
                              color_mod(may, entrada_estado_mod(MOD_MAYUS)));
    } else {
        lv_label_set_text_fmt(s_dt_i2c, NO_T("I2C %u byte: 0x%02X"), n, b[0]);
    }
}

static void al_mostrar_diag_teclas()
{
    memset(s_dt_lineas, 0, sizeof(s_dt_lineas));
    lv_label_set_text(s_dt_lista, TXT(PULSA_TECLAS_AQUI_SALE_EL_CODIGO));
    entrada_set_captura(true);
    actualizar_diag_teclas();
}

static void al_ocultar_diag_teclas() { entrada_set_captura(false); }

static void crear_diag_teclas()
{
    Pantalla &p = nueva_pantalla(P_DIAG_TECLAS, P_DIAG);
    lv_obj_t *atras_btn = cabecera(p, ICO_TECLADO, TXT(CODIGOS_DE_TECLAS), C_GRIS_AZUL);
    lv_obj_t *c = cuerpo(p, false);

    s_dt_modo = parrafo(c, T_NORMAL, C_TEXTO, "");
    s_dt_i2c = parrafo(c, T_PEQ, C_TEXTO2, "");
    lv_label_set_recolor(s_dt_i2c, true);

    s_dt_lista = parrafo(c, T_PEQ, C_TEXTO, "");
    lv_obj_set_height(s_dt_lista, lv_font_get_line_height(fuente(T_PEQ)) * 6 + 4);
    lv_label_set_long_mode(s_dt_lista, LV_LABEL_LONG_CLIP);

    lv_obj_t *muestra = parrafo(c, T_PEQ, C_AMBAR, "");
    lv_obj_set_style_text_font(muestra, &font_es_18, 0);
    lv_label_set_text(muestra, NO_T("ñ Ñ á é í ó ú ü ¿ ¡ ° € …"));

    parrafo(c, T_PEQ, C_TEXTO2, TXT(SALIR_ALT_C_DESLIZAR_O_MANTENER));

    lv_group_add_obj(p.grp, atras_btn);
    p.al_mostrar = al_mostrar_diag_teclas;
    p.al_ocultar = al_ocultar_diag_teclas;
}

// ---------------------------------------------------------------------------
// Diagnóstico: último reinicio y fallo
// ---------------------------------------------------------------------------
static lv_obj_t *s_dr_actual, *s_dr_fallo, *s_dr_borrar;

static void al_mostrar_diag_reinicio()
{
    lv_label_set_text_fmt(s_dr_actual, TXT(ESTE_ARRANQUE_2), diag_motivo());
    lv_obj_set_style_text_color(s_dr_actual, color_gravedad(diag_gravedad()), 0);
    InfoFallo f;
    if (diag_fallo_guardado(&f)) {
        static char buf[320];
        formatear_fallo(f, buf, sizeof(buf));
        lv_label_set_text(s_dr_fallo, buf);
        lv_obj_clear_state(s_dr_borrar, LV_STATE_DISABLED);
    } else {
        lv_label_set_text(s_dr_fallo, TXT(NO_HAY_NINGUN_FALLO_GUARDADO));
        lv_obj_add_state(s_dr_borrar, LV_STATE_DISABLED);
    }
}

static void borrar_fallo_cb(lv_event_t *e)
{
    (void)e;
    diag_borrar_fallo_guardado();
    al_mostrar_diag_reinicio();
}

static void crear_diag_reinicio()
{
    Pantalla &p = nueva_pantalla(P_DIAG_REINICIO, P_DIAG);
    lv_obj_t *atras_btn = cabecera(p, LV_SYMBOL_REFRESH, TXT(ULTIMO_REINICIO), C_GRIS_AZUL);
    lv_obj_t *c = cuerpo(p, false);

    s_dr_actual = parrafo(c, T_NORMAL, C_TEXTO, "");
    parrafo(c, T_NORMAL, C_TEXTO2, TXT(ULTIMO_FALLO_GUARDADO));
    s_dr_fallo = parrafo(c, T_PEQ, C_TEXTO, "");
    s_dr_borrar = boton_texto(c, p.grp, TXT(BORRAR_REGISTRO), borrar_fallo_cb);

    lv_group_add_obj(p.grp, atras_btn);
    p.al_mostrar = al_mostrar_diag_reinicio;
}

// ---------------------------------------------------------------------------
// Diagnóstico: escribir con ñ y tildes (+ campo de contraseña de prueba)
// ---------------------------------------------------------------------------
static lv_obj_t *s_tec_modo, *s_tec_ayuda, *s_tec_area, *s_tec_pwd, *s_tec_eco;

static void actualizar_teclado()
{
    const ConfigAcc &a = ajustes_acc();
    switch (entrada_modo_teclado()) {
    case TEC_NO_DETECTADO:
        lv_label_set_text(s_tec_modo, TXT(TECLADO_NO_DETECTADO_2));
        lv_obj_set_style_text_color(s_tec_modo, C_ROJO, 0);
        lv_label_set_text(s_tec_ayuda, "");
        break;
    case TEC_DETECTANDO:
        lv_label_set_text(s_tec_modo, TXT(TECLADO_PULSA_UNA_LETRA_PARA));
        lv_obj_set_style_text_color(s_tec_modo, C_AMBAR, 0);
        lv_label_set_text(s_tec_ayuda, "");
        break;
    case TEC_RAW: {
        lv_label_set_text(s_tec_modo, TXT(TECLADO_MODO_RAW));
        lv_obj_set_style_text_color(s_tec_modo, C_VERDE, 0);
        // Corto y ARRIBA de los campos: así se ve entero (y el teclado en pantalla no lo tapa).
        static char ayuda[256];
        char s[16];
        segundos_txt(s, sizeof(s), a.larga_ms);
        snprintf(ayuda, sizeof(ayuda), TXT(ALT_N_N_ALT_VOCAL_TILDE_ALT_Y_U),
                 a.pulsacion_larga ? TXT(MANTEN_N_A_E_I_O_U) : "",
                 a.pulsacion_larga ? s : "",
                 a.pulsacion_larga ? NO_T("): ñ á é í ó ú ¿ ¡") : "",
                 a.persistentes ? TXT(MAYUS_ALT_SYM_TOCA_Y_SUELTA_2) : "",
                 TXT(RETROCESO_CON_EL_CAMPO_VACIO_2));
        if (strcmp(lv_label_get_text(s_tec_ayuda), ayuda) != 0) lv_label_set_text(s_tec_ayuda, ayuda);
        break;
    }
    case TEC_TECLA_MUERTA:
        lv_label_set_text(s_tec_modo, entrada_tecla_muerta_pendiente()
                          ? TXT(TECLADO_PULSADO_ESCRIBE_LA_LETRA)
                          : TXT(TECLADO_MODO_TECLA_MUERTA));
        lv_obj_set_style_text_color(s_tec_modo, C_TURQUESA, 0);
        lv_label_set_text(s_tec_ayuda, TXT(N_N_VOCAL_TILDE_Y_U_ALT_C_SALIR));
        break;
    }
}

static void teclado_listo_cb(lv_event_t *e)
{
    lv_obj_t *ta = lv_event_get_target(e);
    if (ta == s_tec_pwd) {
        // Nunca se repite la contraseña en pantalla: solo cuántos caracteres tiene.
        lv_label_set_text_fmt(s_tec_eco, TXT(INTRO_CONTRASENA_DE_CARACTERES),
                              (unsigned)utf8_longitud(lv_textarea_get_text(ta)));
    } else {
        lv_label_set_text_fmt(s_tec_eco, TXT(INTRO_3), lv_textarea_get_text(ta));
    }
    lv_group_focus_next(s_p[P_TECLADO].grp);
}

static void al_mostrar_teclado()
{
    actualizar_teclado();
    lv_group_focus_obj(s_tec_area);
}

static void crear_teclado()
{
    Pantalla &p = nueva_pantalla(P_TECLADO, P_DIAG);
    lv_obj_t *atras_btn = cabecera(p, ICO_TECLADO, TXT(ESCRIBIR_CON_N), C_GRIS_AZUL);
    lv_obj_t *c = cuerpo(p, true);

    // La ayuda va arriba (antes estaba abajo: se cortaba y la tapaba el botón «Ñ á», que ya no existe).
    s_tec_modo = parrafo(c, T_NORMAL, C_TEXTO, "");
    s_tec_ayuda = parrafo(c, T_PEQ, C_TEXTO2, "");
    s_tec_area = crear_campo(c, p.grp, false, TXT(ESCRIBE_QUE_TAL_ANO_NANDU));
    lv_obj_add_event_cb(s_tec_area, teclado_listo_cb, LV_EVENT_READY, nullptr);

    parrafo(c, T_PEQ, C_TEXTO2, TXT(CONTRASENA_DE_PRUEBA_EL_OJO_LA));
    s_tec_pwd = crear_campo(c, p.grp, true, TXT(CONTRASENA));
    lv_obj_add_event_cb(s_tec_pwd, teclado_listo_cb, LV_EVENT_READY, nullptr);

    s_tec_eco = parrafo(c, T_NORMAL, C_TEXTO, "");
    lv_label_set_long_mode(s_tec_eco, LV_LABEL_LONG_CLIP);

    lv_group_add_obj(p.grp, atras_btn);
    p.al_mostrar = al_mostrar_teclado;
}

// ---------------------------------------------------------------------------
// Información del equipo
// ---------------------------------------------------------------------------
static lv_obj_t *s_info_lista, *s_info_atras;

static void info_fila(const char *simbolo, const char *texto)
{
    lv_obj_t *b = fila_lista(s_info_lista, s_p[P_INFO].grp, simbolo, texto);
    lv_obj_set_height(b, alto_fila() - 6);
}

static void al_mostrar_info()
{
    lv_group_remove_all_objs(s_p[P_INFO].grp);
    lv_obj_clean(s_info_lista);
    char t[96];

    uint8_t elf[4];
    diag_elf_actual(elf);
    snprintf(t, sizeof(t), TXT(BOVEDA_V_FASE), BOVEDA_VERSION, BOVEDA_FASE,
             elf[0], elf[1], elf[2], elf[3]);
    info_fila(LV_SYMBOL_HOME, t);

    const char *tec = TXT(NO_DETECTADO);
    switch (entrada_modo_teclado()) {
    case TEC_DETECTANDO: tec = TXT(DETECTANDO_PULSA_UNA_TECLA); break;
    case TEC_RAW: tec = TXT(MODO_RAW_ALT_N_N); break;
    case TEC_TECLA_MUERTA: tec = TXT(TECLA_MUERTA_N_N); break;
    default: break;
    }
    snprintf(t, sizeof(t), TXT(TECLADO_2), tec);
    info_fila(LV_SYMBOL_KEYBOARD, t);

    snprintf(t, sizeof(t), TXT(TACTIL_GT911), entrada_tactil_ok() ? NO_T("OK") : TXT(NO_DETECTADO));
    info_fila(LV_SYMBOL_EDIT, t);

    snprintf(t, sizeof(t), TXT(BOLA), ajustes_modo_bola() == BOLA_RATON ? TXT(RATON) : TXT(NAVEGACION));
    info_fila(LV_SYMBOL_SHUFFLE, t);

    const char *g = "buscando";
    switch (gps_estado()) {
    case GPS_NO_ENCONTRADO: g = TXT(NO_DETECTADO); break;
    case GPS_SIN_POSICION: g = TXT(SIN_POSICION); break;
    case GPS_CON_POSICION: g = TXT(CON_POSICION); break;
    default: break;
    }
    if (gps_baudios()) snprintf(t, sizeof(t), TXT(GPS_BAUDIOS_SAT), g, (unsigned long)gps_baudios(), gps_satelites());
    else snprintf(t, sizeof(t), NO_T("GPS: %s"), g);
    info_fila(LV_SYMBOL_GPS, t);

    if (storage_sd_lista())
        snprintf(t, sizeof(t), TXT(SD_MB_USADOS_DE_MB), (unsigned long)storage_sd_usado_mb(),
                 (unsigned long)storage_sd_total_mb());
    else snprintf(t, sizeof(t), TXT(SD_NO_HAY_TARJETA));
    info_fila(LV_SYMBOL_SD_CARD, t);

    snprintf(t, sizeof(t), TXT(PSRAM_LIBRE_KB_DE_KB), (unsigned long)(ESP.getFreePsram() / 1024),
             (unsigned long)(ESP.getPsramSize() / 1024));
    info_fila(LV_SYMBOL_DRIVE, t);

    snprintf(t, sizeof(t), TXT(RAM_INTERNA_LIBRE_KB), (unsigned long)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024));
    info_fila(LV_SYMBOL_DRIVE, t);

    snprintf(t, sizeof(t), TXT(LORA_BLUETOOTH_APAGADO), board_lora_dormido() ? TXT(DORMIDO) : TXT(APAGADO_CS_EN_ALTO));
    info_fila(LV_SYMBOL_CLOSE, t);

    lv_group_add_obj(s_p[P_INFO].grp, s_info_atras);
}

static void crear_info()
{
    Pantalla &p = nueva_pantalla(P_INFO, P_DIAG);
    s_info_atras = cabecera(p, ICO_AJUSTES, TXT(INFORMACION), C_GRIS_AZUL);
    s_info_lista = lista_bajo_cabecera(p);
    p.al_mostrar = al_mostrar_info;
}

// ---------------------------------------------------------------------------
// Capa superior (encima de todas las pantallas): indicadores de Mayús/Alt/Sym y el
// teclado en pantalla (ui_teclado_pantalla.cpp).
// ---------------------------------------------------------------------------
static lv_obj_t *s_ind_cont, *s_ind[MOD_N], *s_ind_lbl[MOD_N];
static uint8_t s_ind_visto[MOD_N] = {0xFF, 0xFF, 0xFF};
static const IdTexto IND_UNA[MOD_N] = {TX_MAYUS_2, TX_ALT, TX_SYM};
static const IdTexto IND_FIJO[MOD_N] = {TX_BLOQ_MAYUS_2, TX_ALT_FIJO, TX_SYM_FIJO};

// Tocar un aviso: «Sym» (de una vez) se queda fijo («SYM FIJO»: números y
// signos sin mantener Sym); tocar el fijo lo quita. Igual con Mayús y Alt.
static void indicador_cb(lv_event_t *e)
{
    entrada_aviso_tocado((Modificador)(uintptr_t)lv_event_get_user_data(e));
}

// El candado (V7): la bóveda está cerrada por detrás; tocarlo pide la contraseña y vuelve aquí.
static void candado_cb(lv_event_t *e)
{
    (void)e;
    ui_auth_pedir_contrasena(s_actual);
}

// (el primer hijo de los avisos: no gasta otra variable fija)
static lv_obj_t *candado() { return lv_obj_get_child(s_ind_cont, 0); }

static void crear_indicadores()
{
    s_ind_cont = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(s_ind_cont);
    lv_obj_set_size(s_ind_cont, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_align(s_ind_cont, LV_ALIGN_TOP_RIGHT, -4, 4);
    lv_obj_set_flex_flow(s_ind_cont, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(s_ind_cont, 4, 0);
    lv_obj_clear_flag(s_ind_cont, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(s_ind_cont, LV_OBJ_FLAG_SCROLLABLE);
    {
        lv_obj_t *p = lv_obj_create(s_ind_cont);
        lv_obj_remove_style_all(p);
        lv_obj_set_size(p, 40, 32);
        lv_obj_set_style_radius(p, 10, 0);
        lv_obj_set_style_border_width(p, 2, 0);
        lv_obj_set_style_border_color(p, C_AMBAR, 0);
        lv_obj_set_style_bg_color(p, C_FONDO, 0);
        lv_obj_set_style_bg_opa(p, LV_OPA_COVER, 0);
        lv_obj_clear_flag(p, LV_OBJ_FLAG_CLICK_FOCUSABLE);
        lv_obj_add_flag(p, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_flag(p, LV_OBJ_FLAG_HIDDEN);
        lv_obj_t *l = lv_label_create(p);
        lv_obj_set_style_text_font(l, &font_iconos_26, 0);
        lv_obj_set_style_text_color(l, C_AMBAR, 0);
        lv_label_set_text(l, ICO_CANDADO);
        lv_obj_center(l);
        lv_obj_add_event_cb(p, candado_cb, LV_EVENT_CLICKED, nullptr);
    }
    for (int m = 0; m < MOD_N; m++) {
        lv_obj_t *p = lv_obj_create(s_ind_cont);
        lv_obj_remove_style_all(p);
        lv_obj_set_size(p, LV_SIZE_CONTENT, 32);
        lv_obj_set_style_radius(p, 10, 0);
        lv_obj_set_style_border_width(p, 2, 0);
        lv_obj_set_style_border_color(p, C_AMBAR, 0);
        lv_obj_set_style_bg_opa(p, LV_OPA_COVER, 0);
        lv_obj_set_style_pad_hor(p, 10, 0);
        lv_obj_clear_flag(p, LV_OBJ_FLAG_CLICK_FOCUSABLE);
        lv_obj_add_flag(p, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_flag(p, LV_OBJ_FLAG_HIDDEN);
        lv_obj_t *l = lv_label_create(p);
        lv_obj_set_style_text_font(l, &font_es_18, 0);
        lv_obj_center(l);
        lv_obj_add_event_cb(p, indicador_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)m);
        s_ind[m] = p;
        s_ind_lbl[m] = l;
    }
    // (V9, 6.8) La batería: el último de la fila (en la esquina). Sin variable fija: es el último hijo.
    lv_obj_t *b = lv_label_create(s_ind_cont);
    lv_obj_set_height(b, 32);
    lv_obj_set_style_text_color(b, C_TEXTO2, 0);
    lv_obj_set_style_text_align(b, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_set_style_pad_top(b, 7, 0);
    lv_obj_clear_flag(b, LV_OBJ_FLAG_CLICKABLE);
    lv_label_set_text(b, "");
}

// (V9, 6.8) El indicador de batería: el último hijo de la fila de avisos.
static lv_obj_t *indicador_bateria() { return lv_obj_get_child(s_ind_cont, -1); }

// Lo que ocupa el indicador (para dejarle sitio en las cabeceras): según lo que se muestra.
lv_coord_t ui_bateria_ancho()
{
    const BatEstado *e = bateria_estado();
    if (!e) return 0;
    switch (e->cfg.mostrar) {
    case BAT_VER_V: return 84;
    case BAT_VER_AMBOS: return 64;
    default: return 72;
    }
}

static void actualizar_bateria()
{
    const BatEstado *e = bateria_estado();
    lv_obj_t *b = indicador_bateria();
    if (!e || !b) return;
    char t[48];
    bat_texto(*e, t, sizeof(t));
    if (strcmp(lv_label_get_text(b), t)) {
        bool dos = e->cfg.mostrar == BAT_VER_AMBOS && !e->cable;   // los dos: en dos líneas pequeñas
        lv_obj_set_style_text_font(b, dos ? &font_es_12 : &font_es_14, 0);
        lv_obj_set_style_pad_top(b, dos ? 2 : 7, 0);
        lv_label_set_text(b, t);
    }
    lv_color_t c = e->cable ? C_TURQUESA : (e->pct >= 0 && e->pct < 10) ? C_ROJO
                                          : (e->pct >= 0 && e->pct < 25) ? C_AMBAR : C_TEXTO2;
    if (lv_obj_get_style_text_color(b, LV_PART_MAIN).full != c.full) lv_obj_set_style_text_color(b, c, 0);
}

static void actualizar_indicadores();

// Prueba (Diagnóstico → «Teclado en pantalla» y «Probarlo todo»): cada aviso, de una vez → tocarlo → fijo (con su
// texto) → tocarlo → se quita. Deja los modificadores como estaban.
bool ui_prueba_avisos(char *d, size_t n)
{
    EstadoMod antes[MOD_N];
    for (int m = 0; m < MOD_N; m++) antes[m] = entrada_estado_mod((Modificador)m);
    bool ok = true;
    for (int m = 0; m < MOD_N && ok; m++) {
        for (int k = 0; k < MOD_N; k++) entrada_set_estado_mod((Modificador)k, MOD_LIBRE);
        entrada_set_estado_mod((Modificador)m, MOD_UNA_VEZ);
        actualizar_indicadores();
        if (lv_obj_has_flag(s_ind[m], LV_OBJ_FLAG_HIDDEN) ||
            strcmp(lv_label_get_text(s_ind_lbl[m]), texto_de(IND_UNA[m]))) {
            snprintf(d, n, TXT(NO_SALE_EL_AVISO), texto_de(IND_UNA[m]));
            ok = false;
            break;
        }
        lv_event_send(s_ind[m], LV_EVENT_CLICKED, nullptr);
        actualizar_indicadores();
        if (entrada_estado_mod((Modificador)m) != MOD_FIJO ||
            strcmp(lv_label_get_text(s_ind_lbl[m]), texto_de(IND_FIJO[m]))) {
            snprintf(d, n, TXT(TOCAR_NO_LO_DEJA_FIJO), texto_de(IND_UNA[m]), texto_de(IND_FIJO[m]));
            ok = false;
            break;
        }
        lv_event_send(s_ind[m], LV_EVENT_CLICKED, nullptr);
        actualizar_indicadores();
        if (entrada_estado_mod((Modificador)m) != MOD_LIBRE || !lv_obj_has_flag(s_ind[m], LV_OBJ_FLAG_HIDDEN)) {
            snprintf(d, n, TXT(TOCAR_NO_LO_QUITA), texto_de(IND_FIJO[m]));
            ok = false;
        }
    }
    for (int m = 0; m < MOD_N; m++) entrada_set_estado_mod((Modificador)m, antes[m]);
    actualizar_indicadores();
    if (ok) snprintf(d, n, TXT(MAYUS_BLOQ_MAYUS_ALT_ALT_FIJO));
    return ok;
}

static void actualizar_indicadores()
{
    actualizar_bateria();
    // El candado (V7): solo con la bóveda cerrada de verdad por detrás y fuera de las pantallas del acceso. En
    // «Teclado y ratón», a la izquierda de su icono USB.
    bool ver = !auth_sesion_abierta() && ui_auth_cerrada_detras() && !pantalla_publica(s_actual);
    if (ver == lv_obj_has_flag(candado(), LV_OBJ_FLAG_HIDDEN)) {
        if (ver) lv_obj_clear_flag(candado(), LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(candado(), LV_OBJ_FLAG_HIDDEN);
    }
    lv_coord_t x = s_actual == P_UT_TR ? -40 : -4;
    if (lv_obj_get_style_x(s_ind_cont, LV_PART_MAIN) != x) lv_obj_align(s_ind_cont, LV_ALIGN_TOP_RIGHT, x, 4);
    for (int m = 0; m < MOD_N; m++) {
        EstadoMod e = entrada_estado_mod((Modificador)m);
        if (s_ind_visto[m] == e) continue;
        s_ind_visto[m] = e;
        if (e == MOD_LIBRE) {
            lv_obj_add_flag(s_ind[m], LV_OBJ_FLAG_HIDDEN);
            continue;
        }
        bool fijo = (e == MOD_FIJO);
        lv_obj_set_style_bg_color(s_ind[m], fijo ? C_AMBAR : C_FONDO, 0);
        lv_obj_set_style_text_color(s_ind_lbl[m], fijo ? C_FONDO : C_AMBAR, 0);
        lv_label_set_text(s_ind_lbl[m], fijo ? texto_de(IND_FIJO[m]) : texto_de(IND_UNA[m]));
        lv_obj_clear_flag(s_ind[m], LV_OBJ_FLAG_HIDDEN);
    }
}

// --- Teclado en pantalla (ui_teclado_pantalla.cpp) ------------------------------------------------
// Sustituye al botón «Ñ á» y a su panel: el campo con el foco.
static lv_obj_t *foco_texto_actual()
{
    lv_obj_t *f = lv_group_get_focused(s_p[s_actual].grp);
    return (f && lv_obj_check_type(f, &lv_textarea_class) && !lv_obj_has_flag(f, FLAG_SOLO_LEER)) ? f : nullptr;
}

static void actualizar_capa_superior()
{
    actualizar_indicadores();

    // El teclado en pantalla sigue al foco (o se cierra), al Bloq Mayús y a los toques fuera de él. El teclado
    // físico sigue escribiendo a la vez (con él abierto no se cierra, al revés que el panel «Ñ á»).
    tp_loop(foco_texto_actual());
}

// ---------------------------------------------------------------------------
// Crear / reconstruir todas las pantallas
// ---------------------------------------------------------------------------
static void crear_pantallas()
{
    s_pwd_n = 0;
    crear_arranque();
    crear_inicio();
    crear_ajustes();
    crear_aj_idioma();
    crear_accesibilidad();
    crear_diag();
    crear_diag_teclas();
    crear_diag_reinicio();
    crear_teclado();
    crear_info();
    crear_pantallas_cripto();
    crear_pantallas_auth();
    crear_pantallas_bd();   // Notas y Contraseñas (Fase 4)
    crear_pantallas_util(); // Utilidades (Fase 5)
    crear_pantallas_ajustes(); // Configuración completa (Fase 6)
    crear_pantallas_transferir(); // Transferir por la web (Fase 7)
    crear_pantallas_usb();        // Escribir por USB: la capa de la cuenta atrás y Configuración → Teclado USB (V3)
    crear_pantallas_tr();         // Utilidades → Teclado y ratón (V6)
    crear_pantalla_bateria();     // Configuración → Batería (V9)
}

// Cambiar el tamaño de letra, el botón Atrás, el ojo o el idioma rehace todas las pantallas
// al momento (sin reiniciar). Se llama desde ui_loop(), nunca desde un evento.
static void reconstruir_ahora()
{
    tp_cerrar();
    tp_idioma();   // el teclado en pantalla no se rehace: solo su tecla Bloq Mayús cambia con el idioma
    Pantalla viejas[P_N];
    for (int i = 0; i < P_N; i++) {
        viejas[i] = s_p[i];
        s_p[i] = Pantalla();
    }
    aplicar_tema();
    lv_obj_report_style_change(nullptr);
    crear_pantallas();

    PantallaId destino = s_reconstruir_destino;
    s_actual = destino;          // sin llamar a al_ocultar de la pantalla vieja
    mostrar(destino);
    if (destino == P_ACCESIBILIDAD && s_reconstruir_foco >= 0 && s_reconstruir_foco < A_N)
        lv_group_focus_obj(s_acc_btn[s_reconstruir_foco]);
    if (destino == P_AJ_IDIOMA && s_reconstruir_foco >= 0 && s_reconstruir_foco < IDIOMA_N)
        lv_group_focus_obj(s_idioma_btn[s_reconstruir_foco]);

    // Borrar lo viejo: primero los grupos (sus objetos aún existen) y luego las pantallas.
    for (int i = 0; i < P_N; i++) if (viejas[i].grp) lv_group_del(viejas[i].grp);
    for (int i = 0; i < P_N; i++) if (viejas[i].scr) lv_obj_del(viejas[i].scr);
}

// ---------------------------------------------------------------------------
// Bucle
// ---------------------------------------------------------------------------
static uint32_t s_ult_refresco = 0;

void ui_iniciar()
{
    bool luz = s_tft_listo;   // con la pantalla de emergencia, la luz ya está encendida
    ui_arranque_paso(6);
    iniciar_lvgl();
    crear_estilos();
    ui_arranque_paso(7);
    entrada_iniciar();
    ui_arranque_paso(8);
    crear_pantallas();
    crear_indicadores();
    tp_crear();   // el teclado en pantalla (capa de encima)

    // Primero, unos segundos, el motivo del último reinicio.
    ui_arranque_paso(9);
    mostrar(P_ARRANQUE);
    s_arr_inicio = millis();
    actualizar_arranque();
    lv_timer_handler();

    if (!luz) {   // (solo si no se llamó a ui_arranque_iniciar)
        pinMode(BOARD_BL_PIN, OUTPUT);
        for (int i = 0; i <= 16; ++i) {
            board_set_brightness(i);
            delay(20);
        }
    }
}

// ---------------------------------------------------------------------------
// Arranque de emergencia (desde la v0.4.1): la pantalla y su luz se encienden LO PRIMERO,
// antes de LVGL, y se escribe con las letras del propio controlador (TFT_eSPI). Así, si
// algo falla al arrancar, se ve en qué paso y por qué, en vez de una pantalla negra.
// Esas letras solo traen ASCII: aquí se escribe sin tildes.
// ---------------------------------------------------------------------------
static void a_ascii(const char *in, char *out, size_t n)
{
    size_t u = 0;
    const unsigned char *p = (const unsigned char *)in;
    while (*p && u + 1 < n) {
        if (*p < 0x80) {
            out[u++] = (char)*p++;
            continue;
        }
        char c = '?';
        size_t usa = 1;
        if (p[0] == 0xC3 && p[1]) {
            static const char MAPA[] = NO_T("AAAAAAACEEEEIIIIDNOOOOOxOUUUUYPsaaaaaaaceeeeiiiidnooooo/ouuuuypy");
            if (p[1] >= 0x80 && p[1] <= 0xBF) c = MAPA[p[1] - 0x80];
            usa = 2;
        } else if (p[0] == 0xC2 && p[1]) {
            c = (p[1] == 0xBF || p[1] == 0xA1) ? 0 : (p[1] == 0xB7 ? '.' : '?');   // ¿ ¡ fuera
            usa = 2;
        } else {
            uint8_t k = utf8_secuencia((const char *)p);
            usa = k ? k : 1;
        }
        p += usa;
        if (c) out[u++] = c;
    }
    out[u] = 0;
}

static void tft_texto(const char *txt, int16_t x, int16_t y, uint16_t color, bool varias_lineas = false)
{
    char a[400];
    a_ascii(txt, a, sizeof(a));
    SpiLockPantalla l;
    preparar_si_hace_falta();   // entre paso y paso del arranque se usa la SD
    s_tft.setTextFont(2);   // 16 px
    s_tft.setTextColor(color, TFT_BLACK);
    if (varias_lineas) {
        s_tft.setTextWrap(true);
        s_tft.setCursor(x, y);
        s_tft.print(a);
    } else {
        s_tft.fillRect(0, y, 320, 16, TFT_BLACK);
        s_tft.drawString(a, x, y);
    }
}

void ui_arranque_iniciar()
{
    encender_tft();
    pinMode(BOARD_BL_PIN, OUTPUT);
    board_set_brightness(16);   // la luz ya: nunca más una pantalla negra sin explicación

    char t[120];
    uint8_t elf[4];
    diag_elf_actual(elf);
    snprintf(t, sizeof(t), TXT(BOVEDA_V_FASE_HUELLA), BOVEDA_VERSION, BOVEDA_FASE, elf[0], elf[1],
             elf[2], elf[3]);
    tft_texto(t, 4, 4, TFT_WHITE);
    tft_texto(TXT(ARRANCANDO), 4, 24, TFT_CYAN);

    InfoFallo f;
    if (diag_gravedad() != REINICIO_FALLO || !diag_fallo_actual(&f)) return;
    // El arranque anterior acabó en un fallo: se enseña ya, antes de que pueda repetirse.
    static char buf[320];
    formatear_fallo(f, buf, sizeof(buf));
    tft_texto(TXT(EL_ARRANQUE_ANTERIOR_FALLO), 4, 48, TFT_RED);
    tft_texto(buf, 4, 66, TFT_YELLOW, true);
    if (f.fallos_seguidos < 2) return;
    // Falla una y otra vez: se para aquí un rato para poder leerlo (o hacerle una foto).
    pinMode(BOARD_BOOT_PIN, INPUT);
    for (int s = 30; s > 0; s--) {
        snprintf(t, sizeof(t), TXT(FALLA_VECES_SEGUIDAS_PULSA_LA),
                 (unsigned long)f.fallos_seguidos, s);
        tft_texto(t, 4, 222, TFT_WHITE);
        for (int k = 0; k < 10; k++) {
            if (digitalRead(BOARD_BOOT_PIN) == LOW) return;
            delay(100);
        }
    }
}

void ui_arranque_paso(uint8_t paso)
{
    if (paso >= PASOS_N) return;
    diag_marcar_pantalla((uint8_t)(PASO_BASE + paso));   // si falla aquí, el registro lo dirá
    if (!s_tft_listo) return;
    char t[64];
    snprintf(t, sizeof(t), TXT(ARRANCANDO_2), texto_de(PASO_NOMBRE[paso]));
    tft_texto(t, 4, 24, TFT_CYAN);
}

void ui_loop()
{
    lv_timer_handler();

    if (s_reconstruir) {
        s_reconstruir = false;
        reconstruir_ahora();
    }

    Accion a = entrada_tomar_accion();
    // Escribiendo por USB (V3): Atrás, Salir, la bola larga… solo cancelan (como cualquier tecla).
    if (ui_usb_atender(a)) a = ACC_NINGUNA;
    bool dentro = auth_sesion_abierta();
    if (s_actual == P_ARRANQUE) {
        // Cualquier tecla, toque o movimiento (o el tiempo) pasa al acceso: asistente,
        // login… (Fase 3). La pantalla principal solo se ve tras la contraseña.
        bool tocado = (int32_t)(entrada_ultima_actividad() - s_arr_inicio) > 300;
        if (tocado || a != ACC_NINGUNA || millis() - s_arr_inicio >= s_arr_duracion)
            mostrar(dentro ? P_INICIO : ui_auth_entrada());
    } else if (tp_atender(a)) {
        // Con el teclado en pantalla abierto, Atrás, Salir (Alt+C) y deslizar hacia abajo solo lo cierran (lo
        // escrito se queda). La pulsación larga de la bola lo cierra y además va al menú (abajo).
    } else {
        // Con la bóveda cerrada por detrás (V7), en la pantalla de la contraseña, Atrás y Salir vuelven a Utilidades;
        // fuera de ella, Salir va al menú principal, que pide la contraseña.
        bool detras = !dentro && ui_auth_cerrada_detras();
        switch (a) {
        case ACC_ATRAS:
            if (detras && s_actual == P_LOGIN) mostrar(P_UTILIDADES);
            else atras();
            break;
        case ACC_SALIR:
        case ACC_INICIO:
            // Sin haber entrado no hay menú principal: Salir es como Atrás.
            if (detras) mostrar(s_actual == P_LOGIN ? P_UTILIDADES : P_INICIO);
            else if (!dentro) atras();
            else if (s_actual != P_INICIO) mostrar(P_INICIO);
            break;
        default: break;
        }
    }

    bateria_tick();   // (V9) mide cada 5 s y lleva la calibración por descarga
    actualizar_capa_superior();
    if (s_actual == P_DIAG_TECLAS) actualizar_diag_teclas();
    ui_cripto_loop();
    ui_auth_loop();
    ui_bd_loop();
    ui_util_loop();
    ui_ajustes_loop();
    ui_transferir_loop();
    ui_usb_loop();
    ui_bateria_loop();

    uint32_t ahora = millis();
    if (ahora - s_ult_refresco >= 500) {
        s_ult_refresco = ahora;
        diag_tick();
        if (s_actual == P_INICIO) actualizar_inicio();
        else if (s_actual == P_TECLADO) actualizar_teclado();
        else if (s_actual == P_ARRANQUE) actualizar_arranque();
    }
}
