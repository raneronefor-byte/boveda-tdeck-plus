// ui_bd.cpp — Notas y Contraseñas (Fase 4).
//   - Listas en orden alfabético con búsqueda rápida (sin tildes) y filas grandes.
//   - Notas: título, texto y un color de la paleta.
//   - Contraseñas: lista por web; varios usuarios por web; al abrir, web, usuario y
//     contraseña (oculta, con el ojo). Nunca se repite una contraseña en una etiqueta.
//   - Con cambios sin guardar, Atrás o Salir preguntan «¿Guardar o descartar cambios?».
//   - Todo va en /carpeta_segura/boveda.bvd, cifrado (boveda.h). Se guarda en la tarea de
//     fondo; si falla, el cambio se deshace en la RAM (la tarjeta sigue como estaba).
//   - Al bloquear (5.7), todo fuera de la RAM; lo que se estaba escribiendo se guarda antes.
// Las filas de las listas solo existen mientras se ve la lista (memoria y privacidad).
// Al final están las pruebas automáticas de la Fase 4 (Diagnóstico): usan estas mismas
// pantallas en «modo prueba», con otra carpeta, otra clave y otra base de datos en la RAM.
#include <Arduino.h>
#include <esp_heap_caps.h>
#include <lvgl.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <algorithm>
#include "auth.h"
#include "basedatos.h"
#include "boveda.h"
#include "crypto.h"
#include "entrada.h"
#include "errores.h"
#include "gps.h"
#include "lv_mem_seguro.h"
#include "memoria.h"
#include "autoprueba.h"
#include "registro.h"
#include "storage_seguro.h"
#include "ui_interno.h"
#include "utf8.h"

#define ICO_NOTA  "\xEF\x89\x89"   // f249
#define ICO_LLAVE "\xEF\x82\x84"   // f084

static const char RUTA_BD[] = CARPETA_SEGURA "/" ARCHIVO_DATOS;
// Modo prueba (Diagnóstico): otra carpeta y otra clave; no se cambia de pantalla.
#define DIR_PRUEBA_F4 DIR_PRUEBA_BOVEDA "/fase4"
static const char RUTA_PRUEBA_F4[] = DIR_PRUEBA_F4 "/" ARCHIVO_DATOS;
static bool s_prueba = false;
static const char *s_ruta = RUTA_BD;   // el archivo de la base de datos en uso
static uint8_t s_dek_prueba[CLAVE_TAM];
static const uint16_t FILAS_PASO = 40;   // filas que se crean de una vez ("Ver más" añade otras tantas)

// Paleta de las notas.
static const uint32_t COLOR_HEX[BD_COLORES] = {0xFFB300, 0x26C6DA, 0x66BB6A, 0xEF5350,
                                                0xB388FF, 0x42A5F5, 0xF06292, 0x90A4AE};
static const char *const COLOR_NOMBRE[BD_COLORES] = {"Ámbar", "Turquesa", "Verde", "Rojo",
                                                      "Violeta", "Azul", "Rosa", "Gris"};

// --- Estado ------------------------------------------------------------------------------
enum EstadoBd : uint8_t { BD_CERRADA = 0, BD_CARGANDO, BD_LISTA, BD_ROTA };
static EstadoBd s_estado = BD_CERRADA;
static BaseDatos s_bd;

enum Trabajo : uint8_t { TB_NADA = 0, TB_CARGAR, TB_GUARDAR };
static Trabajo s_pedido = TB_NADA, s_en_marcha = TB_NADA;
static uint32_t s_ticket = 0;

struct DatosCargar {
    uint8_t dek[CLAVE_TAM];
    const char *ruta;
    bool hay_archivo, leido;
    uint8_t origen;
    ResultadoBd res;
};
struct DatosGuardar {
    uint8_t dek[CLAVE_TAM];
    const char *ruta;
    bool prueba;
    char *json;
    size_t n;
    bool ok;
};
static DatosCargar s_cargar;
static DatosGuardar s_guardar;
// Último error técnico apuntado al lanzar el trabajo: si falla, el registro de la microSD
// (error_NNN.txt) lleva los errores apuntados desde entonces (con su código exacto).
static uint32_t s_err_trabajo = 0;
// Guardado pedido por las Utilidades (Fase 5): misma base de datos y mismo archivo cifrado,
// con su propio «deshacer» y su aviso al terminar (ui_bd_guardar_util).
static bool s_util_guardando = false;
static void (*s_util_deshacer)() = nullptr;
static void (*s_util_listo)(bool ok) = nullptr;

// Aviso corto en las listas ("Nota guardada.").
static char s_aviso[120] = "";
static lv_color_t s_aviso_color;
static uint32_t s_aviso_hasta = 0;

// Deshacer: si no se puede guardar en la tarjeta, la RAM vuelve a como estaba.
enum Op : uint8_t {
    OP_NADA = 0, OP_NUEVA_NOTA, OP_CAMBIO_NOTA, OP_BORRA_NOTA, OP_NUEVA_ENT, OP_CAMBIO_ENT, OP_BORRA_ENT,
    OP_BORRA_GRUPO   // «Borrar todas las de Google» (s_op_quitadas)
};
static Op s_op = OP_NADA;
static int s_op_idx = -1;
static uint32_t s_op_id = 0, s_op_siguiente = 1;
static Nota s_op_nota;
static Entrada s_op_ent;
static VectorSeguro<EntradaQuitada> s_op_quitadas;   // OP_BORRA_GRUPO: las quitadas, para deshacer
static bool s_op_a_mias = false;                     // OP_CAMBIO_ENT con «Pasar a Mis contraseñas»

// Dos grupos de contraseñas: «Mías» (las que escribe él) y «Google» (las del
// CSV de Google). Cada uno con su lista; en «Google», el botón grande es «Borrar todas las de Google».
static int8_t s_grupo = -1;   // el que se ve: ORIGEN_MIA u ORIGEN_GOOGLE (-1 = al abrir, el que tenga algo)
static int8_t s_grupo_apartado = -1;   // (el de Israel, mientras van las pruebas automáticas)
static lv_obj_t *s_grupo_btn[2] = {nullptr, nullptr};
static bool s_ct_a_mias = false;      // el botón «Pasar a Mis contraseñas» pide guardar así

// Editor abierto
enum TipoEditor : uint8_t { ED_NINGUNO = 0, ED_NOTA, ED_CUENTA };
static TipoEditor s_ed_tipo = ED_NINGUNO; // qué editor tiene algo cargado (aunque no se vea)
static uint32_t s_ed_id = 0;              // lo que se edita (0 = nuevo)
static bool s_ed_descartar = false;       // "Descartar": se sale sin guardar
static bool s_autoguardado = false;       // ya se intentó guardar antes de bloquear
static uint8_t s_ed_color = 0;
static PantallaId s_despues = P_N;        // a dónde ir tras guardar (P_N = quedarse)
static PantallaId s_destino = P_N;        // a dónde se iba cuando salió el diálogo
static PantallaId s_cuenta_padre = P_CLAVES;
static char s_web_sitio[BD_SITIO_MAX] = "";   // la web abierta en P_WEB
static uint32_t s_foco_id = 0;                // fila que se enfoca al volver a una lista
static char s_foco_sitio[BD_SITIO_MAX] = "";

// Listas
struct Lista {
    PantallaId id;
    lv_obj_t *buscar, *nueva, *estado, *filas, *atras;
    uint16_t limite;
    uint32_t t_cambio;
    bool filtro_pendiente;
    char filtro[160];   // lo buscado, ya plegado (sin tildes)
};
static Lista L_NOTAS, L_CLAVES;
static VectorSeguro<uint16_t> s_idx_notas, s_orden;   // en la PSRAM
static VectorSeguro<Sitio> s_sitios;

// Pantalla de una web (P_WEB) y editores
static lv_obj_t *s_web_titulo, *s_web_estado, *s_web_filas, *s_web_nueva, *s_web_atras;
static char s_web_txt[160] = "";   // el texto de estado de P_WEB (sin el aviso)
static lv_obj_t *s_nt_cab, *s_nt_titulo, *s_nt_texto, *s_nt_guardar, *s_nt_borrar, *s_nt_color,
    *s_nt_muestra, *s_nt_color_txt, *s_nt_info, *s_nt_gira;
static lv_obj_t *s_ct_cab, *s_ct_web, *s_ct_usuario, *s_ct_clave, *s_ct_nombre, *s_ct_nota, *s_ct_guardar,
    *s_ct_borrar, *s_ct_info, *s_ct_gira, *s_ct_mias;   // s_ct_mias: «Pasar a Mis contraseñas» (solo en las de Google)
// «Sugerir contraseña»: el panel del generador (ui_util.cpp) se abre en la misma
// pantalla del editor, en lugar de sus campos (así no se pierde lo que se estaba escribiendo).
static lv_obj_t *s_ct_cuerpo, *s_ct_sug, *s_ct_sugerir;
static bool s_sug_abierto = false;
static char s_ct_cab_antes[48];

// Diálogo (uno en cada editor)
struct Dialogo {
    PantallaId pantalla;
    lv_obj_t *fondo, *texto, *btn[3], *neutro, *foco_previo;
    void (*accion[3])();
    bool abierto;
};
static Dialogo D_NOTA, D_CUENTA, D_CLAVES;   // (D_CLAVES: «¿Borrar todas las de Google?»)
static lv_group_t *s_grp_dialogo = nullptr;

// --- Pequeñas piezas ------------------------------------------------------------------------
static const char *texto(lv_obj_t *ta) { return lv_textarea_get_text(ta); }

static bool en_blanco(const char *s)
{
    for (; *s; s++)
        if (*s != ' ' && *s != '\n' && *s != '\t' && *s != '\r') return false;
    return true;
}

static bool trabajando() { return s_pedido != TB_NADA || s_en_marcha != TB_NADA; }

// Cambiar de pantalla (en las pruebas automáticas no: se queda la de Diagnóstico).
static void navegar(PantallaId id)
{
    if (!s_prueba) mostrar(id);
}

static uint32_t ahora_unix() { return hora_valida() ? (uint32_t)time(nullptr) : 0; }

static void aviso(const char *txt, lv_color_t color)
{
    snprintf(s_aviso, sizeof(s_aviso), "%s", txt);
    s_aviso_color = color;
    s_aviso_hasta = millis() + 4000;
}

static bool aviso_activo() { return s_aviso[0] && (int32_t)(s_aviso_hasta - millis()) > 0; }

static void texto_fecha(uint32_t t, char *b, size_t n)
{
    static const char *MES[12] = {"ene", "feb", "mar", "abr", "may", "jun",
                                  "jul", "ago", "sep", "oct", "nov", "dic"};
    if (!t) {
        b[0] = 0;
        return;
    }
    time_t tt = (time_t)t;
    struct tm lt;
    localtime_r(&tt, &lt);
    snprintf(b, n, "Último cambio: %d %s %d, %02d:%02d", lt.tm_mday, MES[lt.tm_mon % 12], lt.tm_year + 1900,
             lt.tm_hour, lt.tm_min);
}

// Primera línea de un texto (sin espacios delante), como mucho 'n' - 1 bytes.
static void primera_linea(const char *s, char *out, size_t n)
{
    while (*s == ' ' || *s == '\n') s++;
    size_t u = 0;
    while (*s && *s != '\n' && u + 1 < n) {
        uint8_t k = utf8_secuencia(s);
        if (!k) k = 1;
        if (u + k >= n) break;
        memcpy(out + u, s, k);
        u += k;
        s += k;
    }
    out[u] = 0;
}

static lv_obj_t *fila_botones(lv_obj_t *c)
{
    lv_obj_t *f = lv_obj_create(c);
    lv_obj_remove_style_all(f);
    lv_obj_set_size(f, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(f, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(f, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(f, 4, 0);   // sitio para el marco de foco
    lv_obj_set_style_pad_column(f, 8, 0);
    lv_obj_set_style_pad_row(f, 8, 0);
    lv_obj_clear_flag(f, LV_OBJ_FLAG_SCROLLABLE);
    return f;
}

// Botón grande para los pulgares (crece para llenar la fila).
static lv_obj_t *boton_grande(lv_obj_t *fila, lv_group_t *g, const char *txt, lv_event_cb_t cb, void *dato = nullptr)
{
    lv_obj_t *b = boton_texto(fila, g, txt, cb, dato);
    lv_obj_set_height(b, alto_fila() + 4);
    lv_obj_set_flex_grow(b, 1);
    return b;
}

static lv_obj_t *ruedecita(lv_obj_t *padre)
{
    lv_obj_t *r = lv_spinner_create(padre, 1000, 60);
    lv_obj_set_size(r, 28, 28);
    lv_obj_set_style_arc_width(r, 4, LV_PART_MAIN);
    lv_obj_set_style_arc_width(r, 4, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(r, C_TURQUESA, LV_PART_INDICATOR);
    lv_obj_clear_flag(r, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(r, LV_OBJ_FLAG_HIDDEN);
    return r;
}

// Una fila grande de lista: barra de color (opcional), título y una segunda línea gris.
static lv_obj_t *fila(lv_obj_t *cont, lv_group_t *g, bool barra, lv_color_t color, const char *titulo,
                      const char *sub, lv_event_cb_t cb, uintptr_t dato)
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
    if (barra) {
        lv_obj_t *c = lv_obj_create(b);
        lv_obj_remove_style_all(c);
        lv_obj_set_size(c, 6, 30);
        lv_obj_set_style_radius(c, 3, 0);
        lv_obj_set_style_bg_color(c, color, 0);
        lv_obj_set_style_bg_opa(c, LV_OPA_COVER, 0);
        lv_obj_clear_flag(c, LV_OBJ_FLAG_CLICKABLE);
    }
    lv_obj_t *col = lv_obj_create(b);
    lv_obj_remove_style_all(col);
    lv_obj_set_height(col, LV_SIZE_CONTENT);
    lv_obj_set_flex_grow(col, 1);
    lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(col, 2, 0);
    lv_obj_clear_flag(col, LV_OBJ_FLAG_CLICKABLE);   // el toque va al botón
    lv_obj_clear_flag(col, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *l = lv_label_create(col);
    lv_obj_set_width(l, LV_PCT(100));
    lv_label_set_long_mode(l, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(l, fuente(T_NORMAL), 0);
    lv_obj_set_style_text_color(l, C_TEXTO, 0);
    lv_label_set_text(l, titulo);
    if (sub && sub[0]) {
        lv_obj_t *s = lv_label_create(col);
        lv_obj_set_width(s, LV_PCT(100));
        lv_label_set_long_mode(s, LV_LABEL_LONG_DOT);
        lv_obj_set_style_text_font(s, fuente(T_PEQ), 0);
        lv_obj_set_style_text_color(s, C_TEXTO2, 0);
        lv_label_set_text(s, sub);
    }
    lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, (void *)dato);
    lv_group_add_obj(g, b);
    return b;
}

// --- Diálogo "¿Guardar o descartar cambios?" (y "¿Borrar?") -----------------------------------
static void dialogo_cerrar(Dialogo &d, bool restaurar_foco)
{
    if (!d.abierto) return;
    d.abierto = false;
    lv_obj_add_flag(d.fondo, LV_OBJ_FLAG_HIDDEN);
    lv_group_remove_all_objs(s_grp_dialogo);
    if (!s_prueba) entrada_set_grupo(pantalla(d.pantalla).grp);
    if (restaurar_foco && d.foco_previo && lv_obj_is_valid(d.foco_previo)) lv_group_focus_obj(d.foco_previo);
}

static void dialogo_btn_cb(lv_event_t *e)
{
    uintptr_t i = (uintptr_t)lv_event_get_user_data(e);
    Dialogo *d = D_NOTA.abierto ? &D_NOTA : (D_CUENTA.abierto ? &D_CUENTA : (D_CLAVES.abierto ? &D_CLAVES : nullptr));
    if (!d || i > 2) return;
    void (*a)() = d->accion[i];
    dialogo_cerrar(*d, a == nullptr);   // "Seguir editando" vuelve al campo de antes
    if (a) a();
}

static void dialogo_crear(Dialogo &d, Pantalla &p, PantallaId id, lv_obj_t *neutro)
{
    if (!s_grp_dialogo) {
        s_grp_dialogo = lv_group_create();
        lv_group_set_wrap(s_grp_dialogo, true);
    }
    d = Dialogo();
    d.pantalla = id;
    d.neutro = neutro;
    d.fondo = lv_obj_create(p.scr);   // encima de todo lo de la pantalla
    lv_obj_remove_style_all(d.fondo);
    lv_obj_set_size(d.fondo, 320, 240);
    lv_obj_set_pos(d.fondo, 0, 0);
    lv_obj_set_style_bg_color(d.fondo, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(d.fondo, LV_OPA_70, 0);
    lv_obj_add_flag(d.fondo, LV_OBJ_FLAG_CLICKABLE);   // los toques no pasan a lo de debajo
    lv_obj_clear_flag(d.fondo, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *caja = lv_obj_create(d.fondo);
    lv_obj_remove_style_all(caja);
    lv_obj_set_size(caja, 300, LV_SIZE_CONTENT);
    lv_obj_center(caja);
    lv_obj_set_style_bg_color(caja, C_TARJETA, 0);
    lv_obj_set_style_bg_opa(caja, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(caja, 12, 0);
    lv_obj_set_style_border_width(caja, 2, 0);
    lv_obj_set_style_border_color(caja, C_AMBAR, 0);
    lv_obj_set_style_pad_all(caja, 10, 0);
    lv_obj_set_style_pad_row(caja, 8, 0);
    lv_obj_set_flex_flow(caja, LV_FLEX_FLOW_COLUMN);
    lv_obj_clear_flag(caja, LV_OBJ_FLAG_SCROLLABLE);
    d.texto = parrafo(caja, T_NORMAL, C_TEXTO, "");
    for (uintptr_t i = 0; i < 3; i++) {
        d.btn[i] = boton_texto(caja, nullptr, "", dialogo_btn_cb, (void *)i);
        lv_obj_set_width(d.btn[i], LV_PCT(100));
        lv_obj_set_height(d.btn[i], alto_fila());
    }
    lv_obj_add_flag(d.fondo, LV_OBJ_FLAG_HIDDEN);
}

static void dialogo_abrir(Dialogo &d, const char *txt, const char *b0, void (*a0)(), const char *b1, void (*a1)(),
                          const char *b2, void (*a2)())
{
    Pantalla &p = pantalla(d.pantalla);
    d.foco_previo = lv_group_get_focused(p.grp);
    // El foco sale del campo de texto: así el teclado en pantalla se cierra y no tapa el diálogo.
    if (d.neutro) lv_group_focus_obj(d.neutro);
    lv_label_set_text(d.texto, txt);
    const char *t[3] = {b0, b1, b2};
    void (*a[3])() = {a0, a1, a2};
    lv_group_remove_all_objs(s_grp_dialogo);
    for (int i = 0; i < 3; i++) {
        d.accion[i] = a[i];
        if (t[i]) {
            lv_label_set_text(lv_obj_get_child(d.btn[i], 0), t[i]);
            lv_obj_clear_flag(d.btn[i], LV_OBJ_FLAG_HIDDEN);
            lv_group_add_obj(s_grp_dialogo, d.btn[i]);
        } else {
            lv_obj_add_flag(d.btn[i], LV_OBJ_FLAG_HIDDEN);
        }
    }
    lv_obj_clear_flag(d.fondo, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(d.fondo);
    if (!s_prueba) entrada_set_grupo(s_grp_dialogo);
    lv_group_focus_obj(d.btn[0]);
    d.abierto = true;
}

// --- Deshacer --------------------------------------------------------------------------------
static void olvidar_deshacer()
{
    s_op = OP_NADA;
    s_op_idx = -1;
    s_op_nota = Nota();     // lo viejo se borra de la RAM
    s_op_ent = Entrada();
    VectorSeguro<EntradaQuitada>().swap(s_op_quitadas);   // (sus textos se borran al soltarlos)
    s_op_a_mias = false;
}

static void deshacer()
{
    switch (s_op) {
    case OP_NUEVA_NOTA: if (!s_bd.notas.empty()) s_bd.notas.pop_back(); break;
    case OP_CAMBIO_NOTA: std::swap(s_bd.notas[s_op_idx], s_op_nota); break;
    case OP_BORRA_NOTA: s_bd.notas.insert(s_bd.notas.begin() + s_op_idx, std::move(s_op_nota)); break;
    case OP_NUEVA_ENT: if (!s_bd.entradas.empty()) s_bd.entradas.pop_back(); break;
    case OP_CAMBIO_ENT: std::swap(s_bd.entradas[s_op_idx], s_op_ent); break;
    case OP_BORRA_ENT: s_bd.entradas.insert(s_bd.entradas.begin() + s_op_idx, std::move(s_op_ent)); break;
    case OP_BORRA_GRUPO: bd_devolver_grupo(s_bd, s_op_quitadas); break;
    default: break;
    }
    if (s_op != OP_NADA) s_bd.siguiente = s_op_siguiente;
    olvidar_deshacer();
}

// --- Trabajos en la tarea de fondo -------------------------------------------------------------
static bool hay_archivo_bd(const char *ruta)
{
    char r[SS_RUTA_MAX];
    if (ss_existe(ruta)) return true;
    if (ss_ruta_tmp(ruta, r, sizeof(r)) && ss_existe(r)) return true;
    for (uint8_t i = 1; i <= SS_MAX_COPIAS; i++)
        if (ss_ruta_copia(ruta, i, r, sizeof(r)) && ss_existe(r)) return true;
    return false;
}

// Seguro: en modo prueba solo se escribe en la carpeta de prueba, y fuera de él solo en
// el archivo de verdad. Nunca al revés.
static bool ruta_permitida(const char *ruta, bool prueba)
{
    return ruta && strcmp(ruta, prueba ? RUTA_PRUEBA_F4 : RUTA_BD) == 0;
}

static void trabajo_cargar(void *arg)
{
    DatosCargar *d = (DatosCargar *)arg;
    d->leido = false;
    d->res = BD_OK;
    d->origen = 0;
    s_bd.vaciar();
    d->hay_archivo = hay_archivo_bd(d->ruta);
    if (d->hay_archivo) {
        size_t n = 0;
        uint8_t tipo = 0;
        uint8_t *claro = datos_cargar(d->ruta, d->dek, &n, &tipo, &d->origen);
        if (claro) {
            d->leido = true;
            d->res = (tipo == CONT_BASE_DATOS) ? bd_desde_json(s_bd, (const char *)claro, n) : BD_JSON_MAL;
            cripto_borrar(claro, n);
            free(claro);
        }
    }
    cripto_borrar(d->dek, sizeof(d->dek));
}

static void trabajo_guardar(void *arg)
{
    DatosGuardar *d = (DatosGuardar *)arg;
    d->ok = ruta_permitida(d->ruta, d->prueba) && datos_guardar(d->ruta, d->dek, CONT_BASE_DATOS, d->json, d->n);
    cripto_borrar(d->dek, sizeof(d->dek));
}

// --- Editores: ocupado y mensajes ----------------------------------------------------------------
static void editor_ocupado(bool si)
{
    lv_obj_t *btn[5] = {s_nt_guardar, s_nt_borrar, s_ct_guardar, s_ct_borrar, s_ct_mias};
    for (lv_obj_t *b : btn) {
        if (!b) continue;
        if (si) lv_obj_add_state(b, LV_STATE_DISABLED);
        else lv_obj_clear_state(b, LV_STATE_DISABLED);
    }
    lv_obj_t *g[2] = {s_nt_gira, s_ct_gira};
    for (lv_obj_t *r : g) {
        if (!r) continue;
        if (si) lv_obj_clear_flag(r, LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(r, LV_OBJ_FLAG_HIDDEN);
    }
}

static void mensaje_editor(lv_obj_t *info, lv_color_t color, const char *txt)
{
    lv_obj_set_style_text_color(info, color, 0);
    lv_label_set_text(info, txt);
    if (txt[0]) lv_obj_scroll_to_view_recursive(info, LV_ANIM_ON);
}

// Lanza el guardado de toda la base de datos (con el cambio ya hecho en la RAM).
static bool guardar_bd(PantallaId despues, lv_obj_t *info)
{
    size_t n = 0;
    const uint8_t *dek = s_prueba ? s_dek_prueba : auth_dek();
    char *j = dek ? bd_a_json(s_bd, &n) : nullptr;
    if (!j) {
        deshacer();
        mensaje_editor(info, C_ROJO, "No hay memoria para guardar: no ha cambiado nada.");
        return false;
    }
    memcpy(s_guardar.dek, dek, CLAVE_TAM);
    s_guardar.ruta = s_ruta;
    s_guardar.prueba = s_prueba;
    s_guardar.json = j;
    s_guardar.n = n;
    s_guardar.ok = false;
    s_despues = despues;
    s_pedido = TB_GUARDAR;
    editor_ocupado(true);
    mensaje_editor(info, C_TEXTO2, "Guardando…");
    return true;
}

// --- Listas: textos de estado ----------------------------------------------------------------------
// El grupo de contraseñas que se ve; al abrir, el que tenga algo (si «Mías» está vacía y «Google» no, «Google»).
static uint8_t grupo_actual()
{
    if (s_grupo < 0)
        s_grupo = (bd_contar_entradas(s_bd, ORIGEN_MIA) == 0 && bd_contar_entradas(s_bd, ORIGEN_GOOGLE) > 0)
                      ? (int8_t)ORIGEN_GOOGLE
                      : (int8_t)ORIGEN_MIA;
    return (uint8_t)s_grupo;
}

static bool web_tiene_entradas(const char *sitio) { return bd_sitio_tiene(s_bd, sitio, grupo_actual()); }

static void pintar_estado(lv_obj_t *l, lv_color_t color, const char *txt)
{
    lv_obj_set_style_text_color(l, color, 0);
    lv_label_set_text(l, txt);
}

// Texto de estado de una lista; 'mostradas' = filas que coinciden con la búsqueda.
static void estado_lista(Lista &l, size_t mostradas)
{
    char t[160];
    if (aviso_activo()) {
        pintar_estado(l.estado, s_aviso_color, s_aviso);
        return;
    }
    if (s_estado == BD_CARGANDO) {
        pintar_estado(l.estado, C_AMBAR, "Abriendo la bóveda…");
        return;
    }
    if (s_estado == BD_ROTA) {
        pintar_estado(l.estado, C_ROJO,
                      "No se puede leer la base de datos de la microSD (ni sus copias). Para no perder nada, "
                      "no se puede guardar. Apaga y revisa la tarjeta en el ordenador.");
        return;
    }
    bool notas = l.id == P_NOTAS;
    bool google = !notas && grupo_actual() == ORIGEN_GOOGLE;
    if ((notas ? s_bd.notas.size() : bd_contar_entradas(s_bd, grupo_actual())) == 0) {
        snprintf(t, sizeof(t), "%s",
                 notas    ? "Aún no hay notas: crea una con «Nueva nota»."
                 : google ? "No hay contraseñas del CSV de Google. Se importan desde Transferir → Web → Importar."
                          : "Aún no hay contraseñas tuyas: añade una con «Nueva contraseña».");
    } else if (l.filtro[0]) {
        snprintf(t, sizeof(t), "Encontradas: %u. Intro = ir a la lista.", (unsigned)mostradas);
    } else if (notas) {
        size_t n = s_bd.notas.size();
        snprintf(t, sizeof(t), "%u nota%s. Escribe para buscar; Intro = ir a la lista.", (unsigned)n,
                 n == 1 ? "" : "s");
    } else {
        // Sin búsqueda, 'mostradas' son todas las webs del grupo.
        size_t e = bd_contar_entradas(s_bd, grupo_actual());
        snprintf(t, sizeof(t), "%u web%s, %u contraseña%s%s. Escribe para buscar; Intro = ir a la lista.",
                 (unsigned)mostradas, mostradas == 1 ? "" : "s", (unsigned)e, e == 1 ? "" : "s",
                 google ? " del CSV de Google" : "");
    }
    pintar_estado(l.estado, mostradas || !l.filtro[0] ? C_TEXTO2 : C_AMBAR, t);
}

static void ver_mas_cb(lv_event_t *e);
static void salir_lista(Lista &l, bool a_su_editor);
static void nota_fila_cb(lv_event_t *e);
static void sitio_fila_cb(lv_event_t *e);

static lv_obj_t *boton_ver_mas(Lista &l, size_t quedan)
{
    char t[48];
    snprintf(t, sizeof(t), LV_SYMBOL_DOWN "  Ver %u más", (unsigned)quedan);
    lv_obj_t *f = fila_botones(l.filas);
    return boton_grande(f, pantalla(l.id).grp, t, ver_mas_cb, &l);
}

// Rehace las filas de la lista de notas (solo mientras se ve).
static void rehacer_notas()
{
    Lista &l = L_NOTAS;
    lv_group_t *g = pantalla(P_NOTAS).grp;
    lv_obj_clean(l.filas);   // también las saca del grupo de foco
    s_idx_notas.clear();
    if (s_estado != BD_LISTA) {
        lv_obj_add_state(l.nueva, LV_STATE_DISABLED);
        estado_lista(l, 0);
        return;
    }
    lv_obj_clear_state(l.nueva, LV_STATE_DISABLED);
    bd_lista_notas(s_bd, l.filtro, s_idx_notas);
    lv_group_remove_obj(l.atras);
    lv_obj_t *enfocar = nullptr;
    size_t n = s_idx_notas.size(), hasta = std::min<size_t>(n, l.limite);
    char titulo[BD_MAX_TITULO * 4 + 1], sub[160];
    for (size_t k = 0; k < hasta; k++) {
        const Nota &x = s_bd.notas[s_idx_notas[k]];
        bd_titulo_nota(x, titulo, sizeof(titulo));
        if (!x.titulo.vacio()) primera_linea(x.texto.c(), sub, sizeof(sub));
        else sub[0] = 0;
        lv_obj_t *b = fila(l.filas, g, true, lv_color_hex(COLOR_HEX[x.color]), titulo, sub, nota_fila_cb, x.id);
        if (x.id == s_foco_id) enfocar = b;
    }
    if (n > hasta) boton_ver_mas(l, n - hasta);
    lv_group_add_obj(g, l.atras);
    cripto_borrar(titulo, sizeof(titulo));
    cripto_borrar(sub, sizeof(sub));
    estado_lista(l, n);
    if (enfocar) lv_group_focus_obj(enfocar);
}

// Los dos botones de grupo («Mías · 5» y «Google · 312», el elegido en ámbar) y el botón grande: en «Mías»,
// «Nueva contraseña»; en «Google», «Borrar todas las de Google» (en rojo).
static void pintar_grupos()
{
    uint8_t g = grupo_actual();
    char t[48];
    for (uint8_t k = 0; k < 2; k++) {
        if (!s_grupo_btn[k]) continue;
        snprintf(t, sizeof(t), "%s · %u", k == ORIGEN_GOOGLE ? "Google" : "Mías",
                 (unsigned)bd_contar_entradas(s_bd, k));
        lv_label_set_text(lv_obj_get_child(s_grupo_btn[k], 0), t);
        if (k == g) lv_obj_add_state(s_grupo_btn[k], LV_STATE_CHECKED);
        else lv_obj_clear_state(s_grupo_btn[k], LV_STATE_CHECKED);
    }
    lv_obj_t *b = L_CLAVES.nueva;
    if (!b) return;
    if (g == ORIGEN_GOOGLE) {
        lv_label_set_text(lv_obj_get_child(b, 0), LV_SYMBOL_TRASH "  Borrar todas las de Google");
        lv_obj_set_style_bg_color(b, C_ROJO, 0);
    } else {
        lv_label_set_text(lv_obj_get_child(b, 0), LV_SYMBOL_PLUS "  Nueva contraseña");
        lv_obj_remove_local_style_prop(b, LV_STYLE_BG_COLOR, 0);
    }
}

// Rehace las filas de la lista de contraseñas (una por web, solo las del grupo elegido).
static void rehacer_claves()
{
    Lista &l = L_CLAVES;
    lv_group_t *g = pantalla(P_CLAVES).grp;
    lv_obj_clean(l.filas);
    s_orden.clear();
    bd_borrar_sitios(s_sitios);
    pintar_grupos();
    bool ocupado = trabajando();
    for (lv_obj_t *b : s_grupo_btn)
        if (b) {
            if (ocupado || s_estado != BD_LISTA) lv_obj_add_state(b, LV_STATE_DISABLED);
            else lv_obj_clear_state(b, LV_STATE_DISABLED);
        }
    if (s_estado != BD_LISTA) {
        lv_obj_add_state(l.nueva, LV_STATE_DISABLED);
        estado_lista(l, 0);
        return;
    }
    // En «Google» sin ninguna, no hay nada que borrar.
    if (ocupado || (grupo_actual() == ORIGEN_GOOGLE && !bd_contar_entradas(s_bd, ORIGEN_GOOGLE)))
        lv_obj_add_state(l.nueva, LV_STATE_DISABLED);
    else lv_obj_clear_state(l.nueva, LV_STATE_DISABLED);
    bd_lista_sitios(s_bd, l.filtro, s_orden, s_sitios, grupo_actual());
    lv_group_remove_obj(l.atras);
    lv_obj_t *enfocar = nullptr;
    size_t n = s_sitios.size(), hasta = std::min<size_t>(n, l.limite);
    char sub[160];
    for (size_t k = 0; k < hasta; k++) {
        const Sitio &s = s_sitios[k];
        if (s.n == 1) {
            const char *u = s_bd.entradas[s_orden[s.primero]].usuario.c();
            snprintf(sub, sizeof(sub), "%s", u[0] ? u : "(sin usuario)");
        } else {
            snprintf(sub, sizeof(sub), "%u usuarios", (unsigned)s.n);
        }
        lv_obj_t *b = fila(l.filas, g, true, C_TURQUESA, s.nombre, sub, sitio_fila_cb, k);
        if (s_foco_sitio[0] && !strcmp(s.sitio, s_foco_sitio)) enfocar = b;
    }
    if (n > hasta) boton_ver_mas(l, n - hasta);
    lv_group_add_obj(g, l.atras);
    cripto_borrar(sub, sizeof(sub));
    estado_lista(l, n);
    if (enfocar) lv_group_focus_obj(enfocar);
}

static void rehacer(Lista &l)
{
    if (l.id == P_NOTAS) rehacer_notas();
    else rehacer_claves();
}

static void aplicar_filtro(Lista &l)
{
    l.filtro_pendiente = false;
    bd_plegar(texto(l.buscar), l.filtro, sizeof(l.filtro));
    l.limite = FILAS_PASO;
    rehacer(l);
}

static void ver_mas_cb(lv_event_t *e)
{
    Lista *l = (Lista *)lv_event_get_user_data(e);
    uint16_t antes = l->limite;
    l->limite = (uint16_t)std::min<uint32_t>(60000u, (uint32_t)l->limite + FILAS_PASO);
    rehacer(*l);
    lv_obj_t *primera_nueva = lv_obj_get_child(l->filas, antes);
    if (primera_nueva) lv_group_focus_obj(primera_nueva);
}

static void buscar_cb(lv_event_t *e)
{
    Lista *l = (Lista *)lv_event_get_user_data(e);
    l->filtro_pendiente = true;   // se aplica al dejar de escribir (ui_bd_loop)
    l->t_cambio = millis();
}

// Intro en el buscador: a la primera fila (o a "Nueva" si no hay ninguna).
static void buscar_listo_cb(lv_event_t *e)
{
    Lista *l = (Lista *)lv_event_get_user_data(e);
    if (l->filtro_pendiente) aplicar_filtro(*l);
    lv_obj_t *primera = lv_obj_get_child(l->filas, 0);
    lv_group_focus_obj(primera ? primera : l->nueva);
}

// --- Abrir los editores ---------------------------------------------------------------------------
static void pintar_color()
{
    lv_obj_set_style_bg_color(s_nt_muestra, lv_color_hex(COLOR_HEX[s_ed_color]), 0);
    char t[64];
    snprintf(t, sizeof(t), "Color: %s", COLOR_NOMBRE[s_ed_color]);
    lv_label_set_text(s_nt_color_txt, t);
}

// Carga una nota en su editor (0 = nueva), sin cambiar de pantalla. false si no se puede.
static bool cargar_nota_en_editor(uint32_t id)
{
    if (s_estado != BD_LISTA || trabajando()) return false;
    int i = id ? s_bd.indice_nota(id) : -1;
    if (id && i < 0) return false;
    s_ed_tipo = ED_NOTA;
    s_ed_id = id;
    s_ed_descartar = false;
    s_autoguardado = false;
    char f[64] = "";
    if (i >= 0) {
        const Nota &n = s_bd.notas[i];
        poner_en_campo(s_nt_titulo, n.titulo.c());
        poner_en_campo(s_nt_texto, n.texto.c());
        lv_textarea_set_cursor_pos(s_nt_texto, 0);   // se lee desde el principio
        s_ed_color = n.color;
        texto_fecha(n.mod, f, sizeof(f));
        lv_label_set_text(s_nt_cab, "Nota");
    } else {
        borrar_campo(s_nt_titulo);
        borrar_campo(s_nt_texto);
        s_ed_color = 0;
        lv_label_set_text(s_nt_cab, "Nota nueva");
    }
    pintar_color();
    mensaje_editor(s_nt_info, C_TEXTO2, f);
    s_foco_id = id;
    return true;
}

static void abrir_nota(uint32_t id)
{
    if (cargar_nota_en_editor(id)) navegar(P_NOTA);
}

// Carga una contraseña en su editor (0 = nueva, con 'web_nueva' ya puesta), sin cambiar de pantalla.
static bool cargar_cuenta_en_editor(uint32_t id, PantallaId padre, const char *web_nueva)
{
    if (s_estado != BD_LISTA || trabajando()) return false;
    int i = id ? s_bd.indice_entrada(id) : -1;
    if (id && i < 0) return false;
    s_ed_tipo = ED_CUENTA;
    s_ed_id = id;
    s_ed_descartar = false;
    s_autoguardado = false;
    s_cuenta_padre = padre;
    pantalla(P_CUENTA).padre = padre;
    char f[64] = "";
    if (i >= 0) {
        const Entrada &x = s_bd.entradas[i];
        poner_en_campo(s_ct_web, x.web.c());
        poner_en_campo(s_ct_usuario, x.usuario.c());
        poner_en_campo(s_ct_clave, x.clave.c());
        poner_en_campo(s_ct_nombre, x.nombre.c());
        poner_en_campo(s_ct_nota, x.nota.c());
        texto_fecha(x.mod, f, sizeof(f));
        lv_label_set_text(s_ct_cab, x.origen == ORIGEN_GOOGLE ? "Contraseña · Google" : "Contraseña");
    } else {
        borrar_campo(s_ct_web);
        borrar_campo(s_ct_usuario);
        borrar_campo(s_ct_clave);
        borrar_campo(s_ct_nombre);
        borrar_campo(s_ct_nota);
        if (web_nueva && web_nueva[0]) poner_en_campo(s_ct_web, web_nueva);
        lv_label_set_text(s_ct_cab, "Contraseña nueva");
    }
    // «Pasar a Mis contraseñas», solo en las del grupo «Google».
    if (i >= 0 && s_bd.entradas[i].origen == ORIGEN_GOOGLE) lv_obj_clear_flag(lv_obj_get_parent(s_ct_mias), LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(lv_obj_get_parent(s_ct_mias), LV_OBJ_FLAG_HIDDEN);
    mensaje_editor(s_ct_info, C_TEXTO2, f);
    s_foco_id = id;
    return true;
}

static void abrir_cuenta(uint32_t id, PantallaId padre, const char *web_nueva)
{
    if (cargar_cuenta_en_editor(id, padre, web_nueva)) navegar(P_CUENTA);
}

static void abrir_web(const char *sitio)
{
    if (s_estado != BD_LISTA) return;
    snprintf(s_web_sitio, sizeof(s_web_sitio), "%s", sitio);
    s_foco_id = 0;
    navegar(P_WEB);
}

static void nota_fila_cb(lv_event_t *e) { abrir_nota((uint32_t)(uintptr_t)lv_event_get_user_data(e)); }

static void sitio_fila_cb(lv_event_t *e)
{
    uintptr_t k = (uintptr_t)lv_event_get_user_data(e);
    if (k >= s_sitios.size()) return;
    const Sitio &s = s_sitios[k];
    snprintf(s_foco_sitio, sizeof(s_foco_sitio), "%s", s.sitio);
    if (s.n == 1) abrir_cuenta(s_bd.entradas[s_orden[s.primero]].id, P_CLAVES, nullptr);
    else abrir_web(s.sitio);
}

static void nueva_nota_cb(lv_event_t *e)
{
    (void)e;
    abrir_nota(0);
}

static bool guardar_bd(PantallaId despues, lv_obj_t *info);

// «Borrar todas las de Google» (tras confirmarlo): se quitan, la lista se rehace (sus filas apuntaban a ellas)
// y se guarda. Si no se puede guardar, vuelven todas (deshacer).
static void claves_borrar_grupo_si()
{
    if (trabajando() || s_estado != BD_LISTA) return;
    olvidar_deshacer();
    s_op_siguiente = s_bd.siguiente;
    if (!bd_quitar_grupo(s_bd, ORIGEN_GOOGLE, s_op_quitadas)) return;
    s_op = OP_BORRA_GRUPO;
    s_foco_sitio[0] = 0;
    if (!guardar_bd(P_N, L_CLAVES.estado)) {   // (ya lo ha deshecho)
        aviso("No hay memoria para guardar: no se ha borrado nada.", C_ROJO);
        rehacer_claves();
        return;
    }
    rehacer_claves();
    pintar_estado(L_CLAVES.estado, C_TEXTO2, "Borrando…");
}

static void nueva_cuenta_cb(lv_event_t *e)
{
    (void)e;
    if (grupo_actual() != ORIGEN_GOOGLE) {
        abrir_cuenta(0, P_CLAVES, nullptr);   // las nuevas siempre son «Mías»
        return;
    }
    size_t k = bd_contar_entradas(s_bd, ORIGEN_GOOGLE);
    if (trabajando() || s_estado != BD_LISTA || !k) return;
    char t[200];
    snprintf(t, sizeof(t), "¿Borrar %s %u contraseña%s importada%s del CSV de Google? Las de «Mías» no se tocan. "
                           "No se podrá deshacer.",
             k == 1 ? "la" : "las", (unsigned)k, k == 1 ? "" : "s", k == 1 ? "" : "s");
    dialogo_abrir(D_CLAVES, t, LV_SYMBOL_TRASH "  Borrar todas", claves_borrar_grupo_si, LV_SYMBOL_CLOSE "  Cancelar",
                  nullptr, nullptr, nullptr);
}

static void grupo_cb(lv_event_t *e)
{
    uint8_t g = (uint8_t)(uintptr_t)lv_event_get_user_data(e);
    if (trabajando() || g == grupo_actual()) return;
    s_grupo = (int8_t)g;
    s_foco_sitio[0] = 0;
    L_CLAVES.limite = FILAS_PASO;
    rehacer_claves();
}

// Arriba de la lista de contraseñas: los dos botones de grupo (el elegido, en ámbar).
static void crear_grupos(lv_obj_t *c, lv_group_t *g)
{
    lv_obj_t *f = fila_botones(c);
    for (uintptr_t k = 0; k < 2; k++) {
        s_grupo_btn[k] = boton_grande(f, g, k == ORIGEN_GOOGLE ? "Google" : "Mías", grupo_cb, (void *)k);
        lv_obj_set_style_bg_color(s_grupo_btn[k], C_AMBAR, LV_STATE_CHECKED);
        lv_obj_set_style_text_color(s_grupo_btn[k], C_FONDO, LV_STATE_CHECKED);
    }
}

// --- Lista de notas y de contraseñas ----------------------------------------------------------------
static void al_mostrar_lista(Lista &l)
{
    // Desde el menú (o cualquier sitio que no sea lo abierto desde la lista), sin búsqueda.
    PantallaId de = pantalla_anterior();
    bool de_lo_suyo = (l.id == P_NOTAS) ? de == P_NOTA : (de == P_WEB || de == P_CUENTA);
    if (!de_lo_suyo) salir_lista(l, false);
    l.limite = FILAS_PASO;
    l.filtro_pendiente = false;
    bd_plegar(texto(l.buscar), l.filtro, sizeof(l.filtro));
    rehacer(l);
    lv_obj_t *f = lv_group_get_focused(pantalla(l.id).grp);
    if (!f || lv_obj_get_parent(f) != l.filas) lv_group_focus_obj(l.buscar);   // búsqueda rápida
    s_foco_id = 0;
    s_foco_sitio[0] = 0;
}

static void al_ocultar_lista(Lista &l)
{
    lv_obj_clean(l.filas);   // las filas (con títulos y usuarios) solo existen mientras se ven
    if (l.id == P_NOTAS) s_idx_notas.clear();
    else {
        s_orden.clear();
        bd_borrar_sitios(s_sitios);
    }
}

// Al salir de la lista hacia otro sitio que no sea lo que se abrió desde ella, la búsqueda
// se borra (la próxima vez la lista sale entera).
static void salir_lista(Lista &l, bool a_su_editor)
{
    if (a_su_editor) return;
    borrar_campo(l.buscar);
    l.filtro[0] = 0;
    l.filtro_pendiente = false;
}

static void al_mostrar_notas() { al_mostrar_lista(L_NOTAS); }
static void al_ocultar_notas() { al_ocultar_lista(L_NOTAS); }
static bool notas_puede_salir(PantallaId d)
{
    salir_lista(L_NOTAS, d == P_NOTA);
    return true;
}
static void al_mostrar_claves() { al_mostrar_lista(L_CLAVES); }
static void al_ocultar_claves()
{
    dialogo_cerrar(D_CLAVES, false);
    al_ocultar_lista(L_CLAVES);
}
static bool claves_puede_salir(PantallaId d)
{
    if (D_CLAVES.abierto) {   // Atrás con el diálogo abierto = cancelar
        dialogo_cerrar(D_CLAVES, true);
        return false;
    }
    if (trabajando()) return false;   // (borrando las de Google)
    salir_lista(L_CLAVES, d == P_WEB || d == P_CUENTA);
    return true;
}

static void crear_lista(Lista &l, PantallaId id, const char *icono, const char *titulo, lv_color_t color,
                        const char *txt_nueva, lv_event_cb_t cb_nueva,
                        void (*arriba)(lv_obj_t *c, lv_group_t *g) = nullptr)
{
    l = Lista();
    l.id = id;
    l.limite = FILAS_PASO;
    Pantalla &p = nueva_pantalla(id, P_INICIO);
    l.atras = cabecera(p, icono, titulo, color);
    lv_obj_t *c = cuerpo(p, true);
    if (arriba) arriba(c, p.grp);   // (lo primero, también para el foco)
    l.buscar = crear_campo(c, p.grp, false, "Buscar…", 40);
    lv_obj_add_event_cb(l.buscar, buscar_cb, LV_EVENT_VALUE_CHANGED, &l);
    lv_obj_add_event_cb(l.buscar, buscar_listo_cb, LV_EVENT_READY, &l);
    lv_obj_t *fb = fila_botones(c);
    l.nueva = boton_grande(fb, p.grp, txt_nueva, cb_nueva);
    l.estado = parrafo(c, T_PEQ, C_TEXTO2, "");
    l.filas = lv_obj_create(c);
    lv_obj_remove_style_all(l.filas);
    lv_obj_set_size(l.filas, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(l.filas, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(l.filas, 6, 0);
    lv_obj_set_style_pad_hor(l.filas, 2, 0);
    lv_obj_clear_flag(l.filas, LV_OBJ_FLAG_SCROLLABLE);
    lv_group_add_obj(p.grp, l.atras);
}

// --- Una web con varios usuarios (P_WEB) ------------------------------------------------------------
static void web_fila_cb(lv_event_t *e)
{
    abrir_cuenta((uint32_t)(uintptr_t)lv_event_get_user_data(e), P_WEB, nullptr);
}

static void web_nueva_cb(lv_event_t *e)
{
    (void)e;
    // La web nueva, con la misma dirección que las demás de este sitio.
    const char *w = s_web_sitio;
    char s[BD_SITIO_MAX];
    for (const Entrada &x : s_bd.entradas) {
        bd_sitio(x.web.c(), s, sizeof(s));
        if (!strcmp(s, s_web_sitio)) {
            w = x.web.c();
            break;
        }
    }
    abrir_cuenta(0, P_WEB, w);
}

static void al_mostrar_web()
{
    lv_group_t *g = pantalla(P_WEB).grp;
    lv_obj_clean(s_web_filas);
    lv_group_remove_obj(s_web_atras);
    VectorSeguro<uint16_t> orden;
    VectorSeguro<Sitio> sitios;
    bd_lista_sitios(s_bd, "", orden, sitios, grupo_actual());   // solo los usuarios del grupo que se ve
    // «Añadir usuario» solo en «Mías»: el grupo «Google» solo se llena con el CSV.
    if (grupo_actual() == ORIGEN_GOOGLE) lv_obj_add_flag(lv_obj_get_parent(s_web_nueva), LV_OBJ_FLAG_HIDDEN);
    else lv_obj_clear_flag(lv_obj_get_parent(s_web_nueva), LV_OBJ_FLAG_HIDDEN);
    const Sitio *s = nullptr;
    for (const Sitio &x : sitios)
        if (!strcmp(x.sitio, s_web_sitio)) s = &x;
    lv_obj_t *enfocar = nullptr;
    char *t = s_web_txt, sub[160];
    const size_t nt = sizeof(s_web_txt);
    if (s) {
        lv_label_set_text(s_web_titulo, s->nombre);
        for (uint16_t j = 0; j < s->n; j++) {
            const Entrada &x = s_bd.entradas[orden[s->primero + j]];
            if (!x.nombre.vacio()) snprintf(sub, sizeof(sub), "%s", x.nombre.c());
            else primera_linea(x.nota.c(), sub, sizeof(sub));
            lv_obj_t *b = fila(s_web_filas, g, false, C_TURQUESA, x.usuario.vacio() ? "(sin usuario)" : x.usuario.c(),
                               sub, web_fila_cb, x.id);
            if (x.id == s_foco_id) enfocar = b;
        }
        snprintf(t, nt, "%u usuario%s en %s", (unsigned)s->n, s->n == 1 ? "" : "s", s->sitio);
    } else {
        snprintf(t, nt, "Ya no queda ningún usuario en esta web.");
    }
    lv_group_add_obj(g, s_web_atras);
    if (aviso_activo()) pintar_estado(s_web_estado, s_aviso_color, s_aviso);
    else pintar_estado(s_web_estado, C_TEXTO2, t);
    lv_obj_t *primera = lv_obj_get_child(s_web_filas, 0);
    lv_group_focus_obj(enfocar ? enfocar : primera ? primera : grupo_actual() == ORIGEN_GOOGLE ? s_web_atras : s_web_nueva);
    cripto_borrar(sub, sizeof(sub));
    bd_borrar_sitios(sitios);
    s_foco_id = 0;
}

static void al_ocultar_web() { lv_obj_clean(s_web_filas); }

static void crear_web()
{
    Pantalla &p = nueva_pantalla(P_WEB, P_CLAVES);
    s_web_atras = cabecera(p, ICO_LLAVE, "", C_TURQUESA, &s_web_titulo);
    lv_obj_t *c = cuerpo(p, false);
    lv_obj_t *fb = fila_botones(c);
    s_web_nueva = boton_grande(fb, p.grp, LV_SYMBOL_PLUS "  Añadir usuario", web_nueva_cb);
    s_web_estado = parrafo(c, T_PEQ, C_TEXTO2, "");
    s_web_filas = lv_obj_create(c);
    lv_obj_remove_style_all(s_web_filas);
    lv_obj_set_size(s_web_filas, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(s_web_filas, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(s_web_filas, 6, 0);
    lv_obj_set_style_pad_hor(s_web_filas, 2, 0);
    lv_obj_clear_flag(s_web_filas, LV_OBJ_FLAG_SCROLLABLE);
    lv_group_add_obj(p.grp, s_web_atras);
    p.al_mostrar = al_mostrar_web;
    p.al_ocultar = al_ocultar_web;
}

// --- Editor de notas (P_NOTA) -------------------------------------------------------------------------
static bool nota_hay_cambios()
{
    if (s_ed_descartar || s_estado != BD_LISTA) return false;
    const char *t = texto(s_nt_titulo), *x = texto(s_nt_texto);
    if (!s_ed_id) return !en_blanco(t) || !en_blanco(x);
    int i = s_bd.indice_nota(s_ed_id);
    if (i < 0) return false;
    const Nota &n = s_bd.notas[i];
    return strcmp(t, n.titulo.c()) != 0 || strcmp(x, n.texto.c()) != 0 || s_ed_color != n.color;
}

// Guarda lo del editor (true = guardando). 'despues': a dónde ir al terminar (P_N = quedarse).
static bool nota_guardar(PantallaId despues)
{
    if (trabajando() || s_estado != BD_LISTA) return false;
    const char *t = texto(s_nt_titulo), *x = texto(s_nt_texto);
    if (en_blanco(t) && en_blanco(x)) {
        mensaje_editor(s_nt_info, C_AMBAR, "La nota está vacía: escribe algo (o bórrala).");
        return false;
    }
    Nota n;
    n.color = s_ed_color;
    n.mod = ahora_unix();
    if (!n.titulo.poner(t, BD_MAX_TITULO) || !n.texto.poner(x, BD_MAX_TEXTO)) {
        mensaje_editor(s_nt_info, C_ROJO, "No hay memoria para guardar.");
        return false;
    }
    s_op_siguiente = s_bd.siguiente;
    if (s_ed_id) {
        int i = s_bd.indice_nota(s_ed_id);
        if (i < 0) return false;
        n.id = s_ed_id;
        s_op = OP_CAMBIO_NOTA;
        s_op_idx = i;
        s_op_nota = std::move(s_bd.notas[i]);
        s_bd.notas[i] = std::move(n);
    } else {
        if (s_bd.notas.size() >= BD_MAX_NOTAS) {
            mensaje_editor(s_nt_info, C_ROJO, "No caben más notas.");
            return false;
        }
        n.id = s_bd.nuevo_id();
        s_op = OP_NUEVA_NOTA;
        s_op_id = n.id;
        s_bd.notas.push_back(std::move(n));
    }
    return guardar_bd(despues, s_nt_info);
}

static void nota_borrar_si()
{
    if (trabajando()) return;
    if (!s_ed_id) {   // nunca se guardó: basta con salir
        s_ed_descartar = true;
        navegar(P_NOTAS);
        return;
    }
    int i = s_bd.indice_nota(s_ed_id);
    if (i < 0) return;
    s_op_siguiente = s_bd.siguiente;
    s_op = OP_BORRA_NOTA;
    s_op_idx = i;
    s_op_nota = std::move(s_bd.notas[i]);
    s_bd.notas.erase(s_bd.notas.begin() + i);
    guardar_bd(P_NOTAS, s_nt_info);
}

static void nota_guardar_cb(lv_event_t *e)
{
    (void)e;
    nota_guardar(P_NOTAS);
}

static void nota_borrar_cb(lv_event_t *e)
{
    (void)e;
    if (trabajando()) return;
    dialogo_abrir(D_NOTA, s_ed_id ? "¿Borrar esta nota? No se podrá recuperar." : "¿Tirar esta nota nueva?",
                  LV_SYMBOL_TRASH "  Borrar", nota_borrar_si, LV_SYMBOL_CLOSE "  Cancelar", nullptr, nullptr, nullptr);
}

static void nota_color_cb(lv_event_t *e)
{
    (void)e;
    s_ed_color = (uint8_t)((s_ed_color + 1) % BD_COLORES);
    pintar_color();
}

static void nota_dlg_guardar() { nota_guardar(s_destino); }

static void nota_dlg_descartar()
{
    s_ed_descartar = true;
    navegar(s_destino);
}

static bool nota_puede_salir(PantallaId destino)
{
    if (trabajando()) return false;   // guardando: un momento
    if (D_NOTA.abierto) {             // Atrás con el diálogo abierto = seguir editando
        dialogo_cerrar(D_NOTA, true);
        return false;
    }
    if (!nota_hay_cambios()) return true;
    s_destino = destino;
    dialogo_abrir(D_NOTA, "¿Guardar o descartar cambios?", LV_SYMBOL_SAVE "  Guardar", nota_dlg_guardar,
                  LV_SYMBOL_CLOSE "  Descartar", nota_dlg_descartar, LV_SYMBOL_EDIT "  Seguir editando", nullptr);
    return false;
}

static void al_mostrar_nota() { lv_group_focus_obj(s_ed_id ? s_nt_texto : s_nt_titulo); }

static void al_ocultar_nota()
{
    if (s_ed_tipo == ED_NOTA) s_ed_tipo = ED_NINGUNO;
    dialogo_cerrar(D_NOTA, false);
    borrar_campo(s_nt_titulo);   // lo escrito, fuera de la RAM
    borrar_campo(s_nt_texto);
}

static void titulo_listo_cb(lv_event_t *e)
{
    (void)e;
    lv_group_focus_obj(s_nt_texto);
}

static void crear_nota()
{
    Pantalla &p = nueva_pantalla(P_NOTA, P_NOTAS);
    lv_obj_t *atras = cabecera(p, ICO_NOTA, "Nota", C_AMBAR, &s_nt_cab);
    lv_obj_t *c = cuerpo(p, true);
    s_nt_titulo = crear_campo(c, p.grp, false, "Título", BD_MAX_TITULO);
    lv_obj_add_event_cb(s_nt_titulo, titulo_listo_cb, LV_EVENT_READY, nullptr);
    lv_obj_t *fb = fila_botones(c);
    s_nt_guardar = boton_grande(fb, p.grp, LV_SYMBOL_SAVE "  Guardar", nota_guardar_cb);
    s_nt_borrar = boton_grande(fb, p.grp, LV_SYMBOL_TRASH "  Borrar", nota_borrar_cb);
    s_nt_gira = ruedecita(fb);
    // Color: un botón que va pasando por la paleta.
    lv_obj_t *fc = fila_botones(c);
    s_nt_color = boton_grande(fc, p.grp, "", nota_color_cb);
    lv_obj_t *l = lv_obj_get_child(s_nt_color, 0);
    lv_obj_set_flex_flow(s_nt_color, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(s_nt_color, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(s_nt_color, 10, 0);
    s_nt_muestra = lv_obj_create(s_nt_color);
    lv_obj_remove_style_all(s_nt_muestra);
    lv_obj_set_size(s_nt_muestra, 20, 20);
    lv_obj_set_style_radius(s_nt_muestra, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(s_nt_muestra, LV_OPA_COVER, 0);
    lv_obj_clear_flag(s_nt_muestra, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_move_to_index(s_nt_muestra, 0);
    s_nt_color_txt = l;
    s_nt_texto = crear_campo(c, p.grp, false, "Escribe aquí…", BD_MAX_TEXTO, 112);
    s_nt_info = parrafo(c, T_PEQ, C_TEXTO2, "");
    lv_group_add_obj(p.grp, atras);
    p.al_mostrar = al_mostrar_nota;
    p.al_ocultar = al_ocultar_nota;
    p.puede_salir = nota_puede_salir;
    dialogo_crear(D_NOTA, p, P_NOTA, s_nt_guardar);
    pintar_color();
}

// --- Editor de contraseñas (P_CUENTA) ---------------------------------------------------------------------
static bool cuenta_hay_cambios()
{
    if (s_ed_descartar || s_estado != BD_LISTA) return false;
    lv_obj_t *c[5] = {s_ct_web, s_ct_usuario, s_ct_clave, s_ct_nombre, s_ct_nota};
    if (!s_ed_id) {
        for (lv_obj_t *t : c)
            if (!en_blanco(texto(t))) return true;
        return false;
    }
    int i = s_bd.indice_entrada(s_ed_id);
    if (i < 0) return false;
    const Entrada &x = s_bd.entradas[i];
    const Texto *v[5] = {&x.web, &x.usuario, &x.clave, &x.nombre, &x.nota};
    for (int k = 0; k < 5; k++)
        if (strcmp(texto(c[k]), v[k]->c()) != 0) return true;
    return false;
}

static bool cuenta_guardar(PantallaId despues)
{
    bool a_mias = s_ct_a_mias;   // lo pidió «Pasar a Mis contraseñas» (solo para este guardado)
    s_ct_a_mias = false;
    if (trabajando() || s_estado != BD_LISTA) return false;
    const char *w = texto(s_ct_web), *u = texto(s_ct_usuario), *k = texto(s_ct_clave);
    if (en_blanco(w)) {
        mensaje_editor(s_ct_info, C_AMBAR, "Escribe la web (o un nombre, p. ej. «Banco»).");
        lv_group_focus_obj(s_ct_web);
        return false;
    }
    if (en_blanco(u) && k[0] == 0) {
        mensaje_editor(s_ct_info, C_AMBAR, "Escribe el usuario o la contraseña.");
        lv_group_focus_obj(s_ct_usuario);
        return false;
    }
    if (bd_duplicada(s_bd, w, u, s_ed_id)) {
        mensaje_editor(s_ct_info, C_AMBAR,
                       "Ya hay una contraseña de ese usuario en esa web: búscala en «Mías» o en «Google».");
        return false;
    }
    Entrada n;
    n.mod = ahora_unix();
    if (!n.web.poner(w, BD_MAX_WEB) || !n.usuario.poner(u, BD_MAX_USUARIO) || !n.clave.poner(k, BD_MAX_CLAVE) ||
        !n.nombre.poner(texto(s_ct_nombre), BD_MAX_NOMBRE) || !n.nota.poner(texto(s_ct_nota), BD_MAX_NOTA_CLAVE)) {
        mensaje_editor(s_ct_info, C_ROJO, "No hay memoria para guardar.");
        return false;
    }
    s_op_siguiente = s_bd.siguiente;
    if (s_ed_id) {
        int i = s_bd.indice_entrada(s_ed_id);
        if (i < 0) return false;
        n.id = s_ed_id;
        // Sigue en su grupo, salvo «Pasar a Mis contraseñas» (al revés no: «Google» solo se llena con el CSV).
        s_op_a_mias = a_mias && s_bd.entradas[i].origen != ORIGEN_MIA;
        n.origen = a_mias ? (uint8_t)ORIGEN_MIA : s_bd.entradas[i].origen;
        s_op = OP_CAMBIO_ENT;
        s_op_idx = i;
        s_op_ent = std::move(s_bd.entradas[i]);
        s_bd.entradas[i] = std::move(n);
    } else {
        if (s_bd.entradas.size() >= BD_MAX_ENTRADAS) {
            mensaje_editor(s_ct_info, C_ROJO, "No caben más contraseñas.");
            return false;
        }
        n.id = s_bd.nuevo_id();
        s_op = OP_NUEVA_ENT;
        s_op_id = n.id;
        s_bd.entradas.push_back(std::move(n));
    }
    return guardar_bd(despues, s_ct_info);
}

static void cuenta_borrar_si()
{
    if (trabajando()) return;
    if (!s_ed_id) {
        s_ed_descartar = true;
        navegar(s_cuenta_padre);
        return;
    }
    int i = s_bd.indice_entrada(s_ed_id);
    if (i < 0) return;
    s_op_siguiente = s_bd.siguiente;
    s_op = OP_BORRA_ENT;
    s_op_idx = i;
    s_op_ent = std::move(s_bd.entradas[i]);
    s_bd.entradas.erase(s_bd.entradas.begin() + i);
    guardar_bd(s_cuenta_padre, s_ct_info);
}

static void cuenta_guardar_cb(lv_event_t *e)
{
    (void)e;
    cuenta_guardar(s_cuenta_padre);
}

// «Pasar a Mis contraseñas»: se guarda (con lo que se haya cambiado) en el grupo «Mías» y se vuelve a la lista
// de «Mías», con ella enfocada.
static void cuenta_mias_cb(lv_event_t *e)
{
    (void)e;
    if (trabajando()) return;
    s_ct_a_mias = true;
    cuenta_guardar(P_CLAVES);
}

static void cuenta_borrar_cb(lv_event_t *e)
{
    (void)e;
    if (trabajando()) return;
    dialogo_abrir(D_CUENTA, s_ed_id ? "¿Borrar esta contraseña? No se podrá recuperar." : "¿Tirar esta contraseña nueva?",
                  LV_SYMBOL_TRASH "  Borrar", cuenta_borrar_si, LV_SYMBOL_CLOSE "  Cancelar", nullptr, nullptr, nullptr);
}

static void cuenta_dlg_guardar() { cuenta_guardar(s_destino); }

static void cuenta_dlg_descartar()
{
    s_ed_descartar = true;
    navegar(s_destino);
}

// --- «Sugerir contraseña» ---------------------------------------------------------------------------
static void sugerir_cerrar(bool a_la_clave)
{
    if (!s_sug_abierto) return;
    s_sug_abierto = false;
    ui_util_sugerir_cerrar();   // lo sugerido (si no se usó), fuera de la RAM
    lv_obj_add_flag(s_ct_sug, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(s_ct_cuerpo, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(s_ct_cab, s_ct_cab_antes);
    lv_group_focus_obj(a_la_clave ? s_ct_clave : s_ct_sugerir);
}

// «Usar esta»: al campo de la contraseña (oculta, como siempre). Se guarda con «Guardar», y con ella las opciones.
static void sugerir_usar(const char *clave)
{
    poner_en_campo(s_ct_clave, clave);
    sugerir_cerrar(true);
    mensaje_editor(s_ct_info, C_VERDE, "Contraseña puesta: pulsa Guardar para guardarla.");
}

static void sugerir_cb(lv_event_t *e)
{
    (void)e;
    if (trabajando() || s_sug_abierto || s_estado != BD_LISTA) return;
    snprintf(s_ct_cab_antes, sizeof(s_ct_cab_antes), "%s", lv_label_get_text(s_ct_cab));
    lv_group_focus_obj(s_ct_sugerir);   // (el foco sale de los campos: el teclado en pantalla se cierra)
    lv_obj_add_flag(s_ct_cuerpo, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(s_ct_sug, LV_OBJ_FLAG_HIDDEN);
    lv_obj_scroll_to_y(s_ct_sug, 0, LV_ANIM_OFF);
    lv_label_set_text(s_ct_cab, "Sugerir contraseña");
    s_sug_abierto = true;
    ui_util_sugerir_abrir();   // genera una y pone el foco en «Usar esta»
}

static bool cuenta_puede_salir(PantallaId destino)
{
    if (trabajando()) return false;
    if (s_sug_abierto) {   // Atrás (o Salir) cierra el panel y vuelve a los campos, sin tocar nada
        sugerir_cerrar(false);
        return false;
    }
    if (D_CUENTA.abierto) {
        dialogo_cerrar(D_CUENTA, true);
        return false;
    }
    if (!cuenta_hay_cambios()) return true;
    s_destino = destino;
    dialogo_abrir(D_CUENTA, "¿Guardar o descartar cambios?", LV_SYMBOL_SAVE "  Guardar", cuenta_dlg_guardar,
                  LV_SYMBOL_CLOSE "  Descartar", cuenta_dlg_descartar, LV_SYMBOL_EDIT "  Seguir editando", nullptr);
    return false;
}

static void al_mostrar_cuenta() { lv_group_focus_obj(s_ed_id ? s_ct_usuario : s_ct_web); }

static void al_ocultar_cuenta()
{
    sugerir_cerrar(false);
    if (s_ed_tipo == ED_CUENTA) s_ed_tipo = ED_NINGUNO;
    dialogo_cerrar(D_CUENTA, false);
    lv_obj_t *c[5] = {s_ct_web, s_ct_usuario, s_ct_clave, s_ct_nombre, s_ct_nota};
    for (lv_obj_t *t : c) borrar_campo(t);   // web, usuario y contraseña fuera de la RAM
}

// Intro en un campo de una línea: al siguiente campo.
static void siguiente_cb(lv_event_t *e)
{
    lv_obj_t *sig = (lv_obj_t *)lv_event_get_user_data(e);
    if (sig) lv_group_focus_obj(sig);
}

static void crear_cuenta()
{
    Pantalla &p = nueva_pantalla(P_CUENTA, P_CLAVES);
    lv_obj_t *atras = cabecera(p, ICO_LLAVE, "Contraseña", C_TURQUESA, &s_ct_cab);
    lv_obj_t *c = cuerpo(p, true);
    s_ct_web = crear_campo(c, p.grp, false, "Web (p. ej. google.com)", BD_MAX_WEB);
    s_ct_usuario = crear_campo(c, p.grp, false, "Usuario o correo", BD_MAX_USUARIO);
    s_ct_clave = crear_campo(c, p.grp, true, "Contraseña", BD_MAX_CLAVE);
    lv_obj_t *fs = fila_botones(c);
    s_ct_sugerir = boton_grande(fs, p.grp, LV_SYMBOL_REFRESH "  Sugerir contraseña", sugerir_cb);
    lv_obj_t *fb = fila_botones(c);
    s_ct_guardar = boton_grande(fb, p.grp, LV_SYMBOL_SAVE "  Guardar", cuenta_guardar_cb);
    s_ct_borrar = boton_grande(fb, p.grp, LV_SYMBOL_TRASH "  Borrar", cuenta_borrar_cb);
    s_ct_gira = ruedecita(fb);
    lv_obj_t *fm = fila_botones(c);   // (oculta salvo en las del grupo «Google»)
    s_ct_mias = boton_grande(fm, p.grp, "Pasar a «Mis contraseñas»", cuenta_mias_cb);
    lv_obj_add_flag(fm, LV_OBJ_FLAG_HIDDEN);
    s_ct_nombre = crear_campo(c, p.grp, false, "Nombre (opcional)", BD_MAX_NOMBRE);
    s_ct_nota = crear_campo(c, p.grp, false, "Nota (opcional)", BD_MAX_NOTA_CLAVE, 70);
    s_ct_info = parrafo(c, T_PEQ, C_TEXTO2, "");
    lv_obj_add_event_cb(s_ct_web, siguiente_cb, LV_EVENT_READY, s_ct_usuario);
    lv_obj_add_event_cb(s_ct_usuario, siguiente_cb, LV_EVENT_READY, s_ct_clave);
    lv_obj_add_event_cb(s_ct_clave, siguiente_cb, LV_EVENT_READY, s_ct_nombre);
    lv_obj_add_event_cb(s_ct_nombre, siguiente_cb, LV_EVENT_READY, s_ct_nota);
    // El panel de «Sugerir», encima de los campos (oculto hasta que se pulse).
    s_ct_cuerpo = c;
    s_sug_abierto = false;
    s_ct_sug = cuerpo(p, true);
    ui_util_sugerir_crear(p, s_ct_sug, sugerir_usar);
    lv_obj_add_flag(s_ct_sug, LV_OBJ_FLAG_HIDDEN);
    lv_group_add_obj(p.grp, atras);
    p.al_mostrar = al_mostrar_cuenta;
    p.al_ocultar = al_ocultar_cuenta;
    p.puede_salir = cuenta_puede_salir;
    dialogo_crear(D_CUENTA, p, P_CUENTA, s_ct_guardar);
}

// --- Trabajos terminados --------------------------------------------------------------------------------
static void cargado()
{
    const DatosCargar &d = s_cargar;
    if (!d.hay_archivo) {
        s_estado = BD_LISTA;   // bóveda nueva (o la vacía tras la coacción): se crea al guardar
    } else if (!d.leido || d.res != BD_OK) {
        s_estado = BD_ROTA;    // no se toca la tarjeta: no se puede guardar encima
        s_bd.vaciar();
        if (!s_prueba)   // fallo grave en uso normal: error_NNN.txt en /boveda_diagnostico/
            registro_error_grave(!d.leido ? "No se pudo leer la base de datos de notas y contraseñas "
                                            "(ni su .tmp ni sus copias): aviso rojo, no se guarda nada encima"
                                          : "La base de datos se descifró, pero su contenido no es válido",
                                 s_err_trabajo);
    } else {
        s_estado = BD_LISTA;
        if (d.origen == SS_TEMPORAL)
            aviso("Se terminó de guardar un cambio que quedó a medias (corte de luz).", C_AMBAR);
        else if (d.origen >= SS_COPIA_1)
            aviso("El archivo estaba dañado: se ha recuperado la copia de seguridad más reciente.", C_AMBAR);
    }
    PantallaId a = pantalla_actual();
    if (!s_prueba && a == P_NOTAS) rehacer_notas();
    else if (!s_prueba && a == P_CLAVES) rehacer_claves();
}

static void guardado()
{
    mem_liberar(s_guardar.json);   // el JSON (con todo descifrado) se borra al soltarlo
    s_guardar.json = nullptr;
    s_guardar.n = 0;
    if (s_util_guardando) {   // lo pidieron las Utilidades
        s_util_guardando = false;
        void (*desh)() = s_util_deshacer;
        void (*listo)(bool) = s_util_listo;
        s_util_deshacer = nullptr;
        s_util_listo = nullptr;
        if (!s_guardar.ok) {
            if (desh) desh();
            if (!s_guardar.prueba)
                registro_error_grave("No se pudo guardar la base de datos (Utilidades; no ha cambiado nada)", s_err_trabajo);
        }
        if (listo) listo(s_guardar.ok);
        return;
    }
    editor_ocupado(false);
    lv_obj_t *info = (s_ed_tipo == ED_CUENTA) ? s_ct_info : s_nt_info;
    if (!s_guardar.ok) {
        bool grupo = s_op == OP_BORRA_GRUPO;
        deshacer();
        if (!s_guardar.prueba)   // fallo grave en uso normal: error_NNN.txt en /boveda_diagnostico/
            registro_error_grave("No se pudo guardar la base de datos de notas y contraseñas (no ha cambiado nada)",
                                 s_err_trabajo);
        s_despues = P_N;
        if (grupo) {   // «Borrar todas las de Google»: vuelven todas a la lista
            aviso("No se pudo guardar en la microSD: no se ha borrado nada. Revisa la tarjeta.", C_ROJO);
            if (pantalla_actual() == P_CLAVES || s_prueba) rehacer_claves();
            return;
        }
        mensaje_editor(info, C_ROJO, "No se pudo guardar en la microSD: no ha cambiado nada. Revisa la tarjeta y "
                                     "vuelve a intentarlo.");
        return;
    }
    Op op = s_op;
    uint32_t id_nuevo = s_op_id;
    bool a_mias = s_op_a_mias;
    size_t quitadas = s_op_quitadas.size();
    olvidar_deshacer();
    switch (op) {
    case OP_NUEVA_NOTA:
    case OP_CAMBIO_NOTA:
        if (op == OP_NUEVA_NOTA) s_ed_id = id_nuevo;
        s_foco_id = s_ed_id;
        aviso("Nota guardada.", C_VERDE);
        break;
    case OP_BORRA_NOTA:
        s_ed_descartar = true;
        s_foco_id = 0;
        aviso("Nota borrada.", C_VERDE);
        break;
    case OP_NUEVA_ENT:
    case OP_CAMBIO_ENT: {
        if (op == OP_NUEVA_ENT) s_ed_id = id_nuevo;
        s_foco_id = s_ed_id;
        int i = s_bd.indice_entrada(s_ed_id);
        if (i >= 0) bd_sitio(s_bd.entradas[i].web.c(), s_foco_sitio, sizeof(s_foco_sitio));
        if (a_mias) {   // «Pasar a Mis contraseñas»: se vuelve a la lista de «Mías», con ella enfocada
            s_grupo = ORIGEN_MIA;
            aviso("Pasada a «Mis contraseñas».", C_VERDE);
        } else {
            aviso("Contraseña guardada.", C_VERDE);
        }
        break;
    }
    case OP_BORRA_GRUPO: {
        char t[96];
        snprintf(t, sizeof(t), "Borradas %u contraseña%s del CSV de Google.", (unsigned)quitadas, quitadas == 1 ? "" : "s");
        aviso(t, C_VERDE);
        if (pantalla_actual() == P_CLAVES || s_prueba) rehacer_claves();
        s_despues = P_N;
        return;   // (se queda en la lista)
    }
    case OP_BORRA_ENT:
        s_ed_descartar = true;
        s_foco_id = 0;
        aviso("Contraseña borrada.", C_VERDE);
        break;
    default:
        break;
    }
    PantallaId d = s_despues;
    s_despues = P_N;
    if (d == P_N) {
        mensaje_editor(info, C_VERDE, "Guardado.");   // (guardado antes de bloquear)
        return;
    }
    if (d == P_WEB && !web_tiene_entradas(s_web_sitio)) d = P_CLAVES;
    navegar(d);
}

// --- Lo que ven ui.cpp y ui_auth.cpp ----------------------------------------------------------------------
void crear_pantallas_bd()
{
    crear_lista(L_NOTAS, P_NOTAS, ICO_NOTA, "Notas", C_AMBAR, LV_SYMBOL_PLUS "  Nueva nota", nueva_nota_cb);
    Pantalla &pn = pantalla(P_NOTAS);
    pn.al_mostrar = al_mostrar_notas;
    pn.al_ocultar = al_ocultar_notas;
    pn.puede_salir = notas_puede_salir;
    crear_lista(L_CLAVES, P_CLAVES, ICO_LLAVE, "Contraseñas", C_TURQUESA, LV_SYMBOL_PLUS "  Nueva contraseña",
                nueva_cuenta_cb, crear_grupos);
    Pantalla &pc = pantalla(P_CLAVES);
    dialogo_crear(D_CLAVES, pc, P_CLAVES, L_CLAVES.nueva);
    pc.al_mostrar = al_mostrar_claves;
    pc.al_ocultar = al_ocultar_claves;
    pc.puede_salir = claves_puede_salir;
    crear_web();
    crear_nota();
    crear_cuenta();
}

void ui_bd_abrir()
{
    const uint8_t *dek = auth_dek();
    if (!dek) return;
    s_bd.vaciar();
    memcpy(s_cargar.dek, dek, CLAVE_TAM);
    s_cargar.ruta = RUTA_BD;
    s_estado = BD_CARGANDO;
    s_pedido = TB_CARGAR;
}

static BaseDatos s_bd_apartada;   // la de Israel mientras dura una prueba automática

void ui_bd_cerrar()
{
    // Solo se llama sin trabajos en marcha (el bloqueo espera a que terminen).
    olvidar_deshacer();
    s_bd.vaciar();
    s_bd_apartada.vaciar();   // (si se bloqueó en mitad de una prueba automática)
    s_prueba = false;
    s_ruta = RUTA_BD;
    cripto_borrar(s_dek_prueba, sizeof(s_dek_prueba));
    s_ed_tipo = ED_NINGUNO;
    s_idx_notas.clear();
    s_orden.clear();
    bd_borrar_sitios(s_sitios);
    if (s_guardar.json) mem_liberar(s_guardar.json);
    cripto_borrar(&s_guardar, sizeof(s_guardar));
    s_util_guardando = false;
    s_util_deshacer = nullptr;
    s_util_listo = nullptr;
    ui_util_cerrar();   // lo de las Utilidades que había en la RAM (historial, editores…)
    cripto_borrar(&s_cargar, sizeof(s_cargar));
    s_estado = BD_CERRADA;
    s_pedido = TB_NADA;
    s_ed_id = 0;
    s_ed_descartar = false;
    s_foco_id = 0;
    s_foco_sitio[0] = 0;
    s_web_sitio[0] = 0;
    s_aviso[0] = 0;
    s_despues = s_destino = P_N;
    D_NOTA.abierto = D_CUENTA.abierto = D_CLAVES.abierto = false;
    s_grupo = -1;   // al volver a entrar, el grupo que tenga algo
    L_NOTAS.filtro[0] = L_CLAVES.filtro[0] = 0;
    L_NOTAS.filtro_pendiente = L_CLAVES.filtro_pendiente = false;
}

bool ui_bd_listo_para_bloquear()
{
    if (trabajando()) return false;
    if (!ui_util_listo_para_bloquear()) return false;   // guarda antes lo que se escribía en una utilidad
    if (s_ed_tipo != ED_NINGUNO && !s_autoguardado && s_estado == BD_LISTA) {
        // Lo que se estaba escribiendo se guarda antes de bloquear (una sola vez: si la
        // tarjeta falla, se bloquea igual).
        s_autoguardado = true;
        bool nota = (s_ed_tipo == ED_NOTA);
        if (nota ? nota_hay_cambios() : cuenta_hay_cambios()) {
            dialogo_cerrar(nota ? D_NOTA : D_CUENTA, false);
            if (nota ? nota_guardar(P_N) : cuenta_guardar(P_N)) return false;
        }
    }
    return true;
}

// Los trabajos de la tarea de fondo: recoger el que ha terminado y lanzar el pedido.
// (También lo usan las pruebas automáticas para esperar a sus guardados.)
static void trabajos_paso()
{
    // 1) Nuestro trabajo ha terminado.
    if (s_en_marcha != TB_NADA && cripto_terminado(s_ticket)) {
        Trabajo t = s_en_marcha;
        s_en_marcha = TB_NADA;
        if (t == TB_CARGAR) cargado();
        else guardado();
    }
    // 2) Lanzar lo pedido en cuanto la tarea de fondo esté libre.
    if (s_pedido != TB_NADA && s_en_marcha == TB_NADA && !cripto_ocupado()) {
        Trabajo t = s_pedido;
        s_err_trabajo = err_ultimo();
        uint32_t n = (t == TB_CARGAR) ? cripto_lanzar_n(trabajo_cargar, &s_cargar)
                                      : cripto_lanzar_n(trabajo_guardar, &s_guardar);
        if (n) {
            s_ticket = n;
            s_en_marcha = t;
            s_pedido = TB_NADA;
        }
    }
}

void ui_bd_loop()
{
    trabajos_paso();
    // 3) Búsqueda: se aplica cuando se deja de escribir un momento.
    PantallaId a = pantalla_actual();
    Lista *l = (a == P_NOTAS) ? &L_NOTAS : (a == P_CLAVES ? &L_CLAVES : nullptr);
    if (l && l->filtro_pendiente && millis() - l->t_cambio >= 250) aplicar_filtro(*l);
    // 4) El aviso ("Nota guardada.") se quita a los 4 s.
    if (s_aviso[0] && !aviso_activo()) {
        s_aviso[0] = 0;
        if (l) estado_lista(*l, l->id == P_NOTAS ? s_idx_notas.size() : s_sitios.size());
        else if (a == P_WEB) pintar_estado(s_web_estado, C_TEXTO2, s_web_txt);
    }
}

// ============================================================================================
// Pruebas automáticas de la Fase 4 (Configuración → Diagnóstico → «Notas y Contraseñas»).
// Usan estas mismas funciones y pantallas en «modo prueba»:
//  - tus notas y contraseñas se apartan en la RAM y vuelven intactas al final; tu archivo de
//    la tarjeta y sus copias NO se tocan (solo se leen, para comprobar al final que siguen igual);
//  - la base de datos de prueba va en DIR_PRUEBA_F4, cifrada con otra DEK del TRNG, y se borra
//    al terminar;
//  - no se cambia de pantalla (se queda la de Diagnóstico) ni se toca el teclado.
// Cada prueba espera a sus guardados y deja el editor cerrado. Solo datos FALSOS, y nada se
// escribe en Serial.
// ============================================================================================
static EstadoBd s_estado_apartado = BD_CERRADA;
static uint8_t s_huella_ram[HASH_TAM], s_huella_arch[HASH_TAM];
static int s_arch_existen = 0;
static bool s_huellas = false;
static uint32_t s_id_nube = 0, s_id_zapato = 0, s_id_ana = 0;
static char s_buf_prueba[3200];   // textos al azar del estrés (estático: la pila es pequeña)

__attribute__((format(printf, 3, 4))) static bool mal(char *d, size_t n, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(d, n, fmt, ap);
    va_end(ap);
    return false;
}

// Recoge y lanza los guardados/cargas pendientes hasta que no quede ninguno.
static bool esperar(char *d, size_t n)
{
    uint32_t t0 = millis();
    while (trabajando()) {
        trabajos_paso();
        if (!trabajando()) break;
        if (millis() - t0 > 30000) return mal(d, n, "la tarea de fondo no termina (más de 30 s)");
        vTaskDelay(pdMS_TO_TICKS(5));
    }
    return true;
}

static void cerrar_editor_prueba()
{
    sugerir_cerrar(false);
    dialogo_cerrar(D_NOTA, false);
    dialogo_cerrar(D_CUENTA, false);
    dialogo_cerrar(D_CLAVES, false);
    s_ct_a_mias = false;
    lv_obj_t *c[7] = {s_nt_titulo, s_nt_texto, s_ct_web, s_ct_usuario, s_ct_clave, s_ct_nombre, s_ct_nota};
    for (lv_obj_t *t : c) borrar_campo(t);
    s_ed_tipo = ED_NINGUNO;
    s_ed_id = 0;
    s_ed_descartar = false;
}

// SHA-256 del JSON de una base de datos (para comprobar que algo sigue igual).
static bool huella_bd(const BaseDatos &bd, uint8_t out[HASH_TAM])
{
    size_t n = 0;
    char *j = bd_a_json(bd, &n);
    if (!j) return false;
    bool ok = sha256(j, n, out);
    mem_liberar(j);
    return ok;
}

// SHA-256 de un archivo tal cual está en la tarjeta (cifrado). 'hay' = existe.
static bool huella_archivo(const char *ruta, uint8_t out[HASH_TAM], bool *hay)
{
    memset(out, 0, HASH_TAM);
    long t = ss_tamano(ruta);
    *hay = t >= 0;
    if (t < 0) return true;
    size_t n = 0;
    uint8_t *b = ss_leer(ruta, &n, (size_t)t);
    if (!b) return false;
    bool ok = sha256(b, n, out);
    free(b);
    return ok;
}

// El archivo de una base de datos, su .tmp y sus copias de backup/.
static int rutas_bd(const char *ruta, char out[][SS_RUTA_MAX])
{
    int nr = 0;
    snprintf(out[nr++], SS_RUTA_MAX, "%s", ruta);
    if (ss_ruta_tmp(ruta, out[nr], SS_RUTA_MAX)) nr++;
    for (uint8_t k = 1; k <= SS_MAX_COPIAS; k++)
        if (ss_ruta_copia(ruta, k, out[nr], SS_RUTA_MAX)) nr++;
    return nr;
}

// Huella de todos esos archivos tal cual están en la tarjeta ('existen' = cuántos hay).
static bool huella_archivos(const char *ruta, uint8_t out[HASH_TAM], int *existen)
{
    char r[2 + SS_MAX_COPIAS][SS_RUTA_MAX];
    uint8_t h[(2 + SS_MAX_COPIAS) * (HASH_TAM + 1)];
    int nr = rutas_bd(ruta, r);
    *existen = 0;
    for (int k = 0; k < nr; k++) {
        bool hay = false;
        uint8_t *p = h + k * (HASH_TAM + 1);
        if (!huella_archivo(r[k], p, &hay)) return false;
        p[HASH_TAM] = hay ? 1 : 0;
        if (hay) (*existen)++;
    }
    return sha256(h, (size_t)nr * (HASH_TAM + 1), out);
}

// Cierra y vuelve a abrir la base de datos de prueba (como tras un reinicio).
// Seguro: los archivos que tocan las pruebas se nombran SIEMPRE con RUTA_PRUEBA_F4 (nunca
// con s_ruta), así ningún fallo puede llevarlas a tu base de datos de verdad.
static bool recargar(char *d, size_t n)
{
    if (!s_prueba) return mal(d, n, "la prueba se cortó: no se toca nada");
    s_bd.vaciar();
    s_estado = BD_CARGANDO;
    memcpy(s_cargar.dek, s_dek_prueba, CLAVE_TAM);
    s_cargar.ruta = RUTA_PRUEBA_F4;
    s_pedido = TB_CARGAR;
    return esperar(d, n);
}

static int nota_por_titulo(const char *t)
{
    for (size_t i = 0; i < s_bd.notas.size(); i++)
        if (!strcmp(s_bd.notas[i].titulo.c(), t)) return (int)i;
    return -1;
}

static int entrada_por_usuario(const char *u)
{
    for (size_t i = 0; i < s_bd.entradas.size(); i++)
        if (!strcmp(s_bd.entradas[i].usuario.c(), u)) return (int)i;
    return -1;
}

// Texto de la línea k (0 = la grande, 1 = la gris) de una fila de lista, tal como se ve.
static const char *texto_fila(lv_obj_t *fila, uint32_t k)
{
    uint32_t h = fila ? lv_obj_get_child_cnt(fila) : 0;
    lv_obj_t *col = h ? lv_obj_get_child(fila, (int32_t)h - 1) : nullptr;   // la columna de textos es la última
    lv_obj_t *l = col ? lv_obj_get_child(col, (int32_t)k) : nullptr;
    return (l && lv_obj_check_type(l, &lv_label_class)) ? lv_label_get_text(l) : "";
}

// Busca en la lista de notas como si se escribiera en «Buscar…»: devuelve cuántas filas
// salen y sus títulos en 'visto' (tal como se ven, después de colocarlas en la pantalla).
static uint32_t buscar_notas(const char *q, char *visto, size_t nv)
{
    poner_en_campo(L_NOTAS.buscar, q);
    aplicar_filtro(L_NOTAS);
    lv_obj_update_layout(L_NOTAS.filas);
    uint32_t filas = lv_obj_get_child_cnt(L_NOTAS.filas);
    size_t u = 0;
    visto[0] = 0;
    for (uint32_t k = 0; k < filas && k < 8 && u < nv; k++)
        u += snprintf(visto + u, nv - u, "%s%s", k ? ", " : "",
                      texto_fila(lv_obj_get_child(L_NOTAS.filas, (int32_t)k), 0));
    return filas;
}

static void limpiar_listas_prueba()
{
    if (L_NOTAS.filas && lv_obj_is_valid(L_NOTAS.filas)) lv_obj_clean(L_NOTAS.filas);
    if (L_CLAVES.filas && lv_obj_is_valid(L_CLAVES.filas)) lv_obj_clean(L_CLAVES.filas);
    borrar_campo(L_NOTAS.buscar);
    borrar_campo(L_CLAVES.buscar);
    L_NOTAS.filtro[0] = L_CLAVES.filtro[0] = 0;
    L_NOTAS.filtro_pendiente = L_CLAVES.filtro_pendiente = false;
    L_NOTAS.limite = L_CLAVES.limite = FILAS_PASO;
    s_idx_notas.clear();
    s_orden.clear();
    bd_borrar_sitios(s_sitios);
}

// La etiqueta de un campo de contraseña solo enseña puntos (un mismo carácter repetido,
// tantos como letras tiene la contraseña) y nunca la contraseña.
static bool solo_puntos(lv_obj_t *ta, const char *clave)
{
    const char *t = lv_label_get_text(lv_textarea_get_label(ta));
    size_t n = utf8_longitud(t);
    if (n != utf8_longitud(clave) || strstr(t, clave)) return false;
    uint8_t k = utf8_secuencia(t);
    for (const char *p = t; *p; p += k)
        if (!k || utf8_secuencia(p) != k || memcmp(p, t, k) != 0) return false;
    return true;
}

// Escribe la versión de la RAM en «boveda.bvd.tmp» (entera o a medias), como hace el
// guardado antes de que se corte la luz.
static bool escribir_tmp(bool entero)
{
    if (!s_prueba) return false;
    size_t n = 0;
    char *j = bd_a_json(s_bd, &n);
    if (!j) return false;
    size_t nc = cont_tam(n);
    uint8_t *c = (uint8_t *)mem_datos(nc);
    bool ok = c && cont_cifrar(s_dek_prueba, CONT_BASE_DATOS, j, n, c);
    mem_liberar(j);
    char tmp[SS_RUTA_MAX];
    ok = ok && ss_ruta_tmp(RUTA_PRUEBA_F4, tmp, sizeof(tmp)) &&
         ss_escribir_atomico(tmp, c, entero ? nc : nc / 2, nullptr, nullptr, 0);
    free(c);
    return ok;
}

// --- Las pruebas ----------------------------------------------------------------------------
static bool t_preparar(char *d, size_t n)
{
    if (s_prueba) ui_bd_prueba_limpiar();   // restos de una prueba cortada
    s_huellas = false;
    if (!auth_sesion_abierta()) return mal(d, n, "la bóveda no está abierta");
    // Si tu base de datos aún se está abriendo o guardando, se espera (10 s como mucho).
    uint32_t t0 = millis();
    while ((trabajando() || cripto_ocupado()) && millis() - t0 < 10000) {
        trabajos_paso();
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    if (s_estado == BD_CARGANDO || s_estado == BD_CERRADA || trabajando() || cripto_ocupado())
        return mal(d, n, "tu bóveda aún se está abriendo o guardando: espera un momento y repite");
    // Huellas de tus datos (en la RAM y en la tarjeta): al terminar tienen que ser iguales.
    if (!huella_bd(s_bd, s_huella_ram) || !huella_archivos(RUTA_BD, s_huella_arch, &s_arch_existen))
        return mal(d, n, "no hay memoria para tomar la huella de tus datos");
    s_huellas = true;
    unsigned nn = (unsigned)s_bd.notas.size(), ne = (unsigned)s_bd.entradas.size();
    if (!trng_llenar(s_dek_prueba, CLAVE_TAM)) return mal(d, n, "el generador aleatorio (TRNG) no responde");
    std::swap(s_bd, s_bd_apartada);   // tus datos, a un lado (siguen en la RAM)
    s_estado_apartado = s_estado;
    s_grupo_apartado = s_grupo;       // (el grupo que tenías elegido en Contraseñas)
    s_grupo = ORIGEN_MIA;
    s_estado = BD_LISTA;
    s_ruta = RUTA_PRUEBA_F4;
    s_prueba = true;
    olvidar_deshacer();
    cerrar_editor_prueba();
    limpiar_listas_prueba();
    s_aviso[0] = 0;
    s_foco_id = 0;
    s_foco_sitio[0] = 0;
    ss_borrar_arbol(DIR_PRUEBA_F4);
    if (!ss_crear_carpeta(DIR_PRUEBA_F4)) return mal(d, n, "no se puede escribir en la microSD");
    snprintf(d, n, "tus %u notas y %u contraseñas, apartadas; la prueba va en %s/", nn, ne, DIR_PRUEBA_F4);
    return true;
}

static const char *const NOTAS_PRUEBA[4][2] = {
    {"Zapato", "Comprar zapatos nuevos para el invierno"},
    {"árbol", "Regar el árbol del patio"},
    {"Ñandú", "Un ave que corre muchísimo"},
    {"nube", "Una nube blanca sobre el mar"},
};

static bool t_crear_notas(char *d, size_t n)
{
    for (int k = 0; k < 4; k++) {
        const char *t = NOTAS_PRUEBA[k][0];
        if (!cargar_nota_en_editor(0)) return mal(d, n, "el editor no abre una nota nueva");
        poner_en_campo(s_nt_titulo, t);
        poner_en_campo(s_nt_texto, NOTAS_PRUEBA[k][1]);
        s_ed_color = (uint8_t)k;
        if (!nota_guardar(P_N)) {
            mal(d, n, "«%s» no se guardó: %s", t, lv_label_get_text(s_nt_info));
            cerrar_editor_prueba();
            return false;
        }
        if (!esperar(d, n)) return false;
        if (nota_por_titulo(t) < 0) {
            mal(d, n, "«%s» no está tras guardarla: %s", t, lv_label_get_text(s_nt_info));
            cerrar_editor_prueba();
            return false;
        }
    }
    cerrar_editor_prueba();
    s_id_nube = s_bd.notas[nota_por_titulo("nube")].id;
    s_id_zapato = s_bd.notas[nota_por_titulo("Zapato")].id;
    snprintf(d, n, "Zapato, árbol, Ñandú y nube: guardadas (cifradas) en la carpeta de prueba");
    return true;
}

static bool t_orden(char *d, size_t n)
{
    static const char *const ESPERADO[4] = {"árbol", "nube", "Ñandú", "Zapato"};
    char visto[160];
    uint32_t filas = buscar_notas("", visto, sizeof(visto));
    bool ok = filas == 4;
    for (uint32_t k = 0; ok && k < 4; k++)
        ok = !strcmp(texto_fila(lv_obj_get_child(L_NOTAS.filas, (int32_t)k), 0), ESPERADO[k]);
    lv_obj_clean(L_NOTAS.filas);
    snprintf(d, n, "%s: %s", ok ? "en la lista" : "sale (y debía ser árbol, nube, Ñandú, Zapato)", visto);
    return ok;
}

static bool t_buscar_nandu(char *d, size_t n)
{
    char visto[160];
    uint32_t filas = buscar_notas("nandu", visto, sizeof(visto));
    bool ok = filas == 1 && !strcmp(visto, "Ñandú");
    lv_obj_clean(L_NOTAS.filas);
    snprintf(d, n, "«nandu» encuentra: %s", filas ? visto : "nada");
    return ok;
}

static bool t_buscar_texto(char *d, size_t n)
{
    char visto[160];
    uint32_t filas = buscar_notas("blanca", visto, sizeof(visto));
    bool ok = filas == 1 && !strcmp(visto, "nube");
    char nada[8];
    buscar_notas("", nada, sizeof(nada));   // la búsqueda, otra vez vacía
    lv_obj_clean(L_NOTAS.filas);
    snprintf(d, n, "«blanca» (dentro del texto de «nube») encuentra: %s", filas ? visto : "nada");
    return ok;
}

static bool t_descartar(char *d, size_t n)
{
    if (!cargar_nota_en_editor(s_id_nube)) return mal(d, n, "no se abre la nota «nube»");
    poner_en_campo(s_nt_titulo, "nube cambiada");
    bool cambios = nota_hay_cambios();
    bool sale = nota_puede_salir(P_NOTAS);   // como pulsar Atrás
    bool pregunta = !sale && D_NOTA.abierto &&
                    !strcmp(lv_label_get_text(D_NOTA.texto), "¿Guardar o descartar cambios?") &&
                    strstr(lv_label_get_text(lv_obj_get_child(D_NOTA.btn[1], 0)), "Descartar");
    if (D_NOTA.abierto) lv_event_send(D_NOTA.btn[1], LV_EVENT_CLICKED, nullptr);   // «Descartar»
    int i = s_bd.indice_nota(s_id_nube);
    bool igual = i >= 0 && !strcmp(s_bd.notas[i].titulo.c(), "nube") && !D_NOTA.abierto && !nota_hay_cambios() &&
                 !trabajando();
    cerrar_editor_prueba();
    if (!cambios) return mal(d, n, "no se dio cuenta de que la nota había cambiado");
    if (!pregunta) return mal(d, n, "Atrás no preguntó «¿Guardar o descartar cambios?» con sus botones");
    if (!igual) return mal(d, n, "tras «Descartar», la nota cambió o la pregunta siguió abierta");
    snprintf(d, n, "preguntó «¿Guardar o descartar cambios?» y, al descartar, la nota sigue igual");
    return true;
}

static bool t_guardar_dialogo(char *d, size_t n)
{
    static const char NUEVO[] = "Una nube gris de tormenta";
    if (!cargar_nota_en_editor(s_id_nube)) return mal(d, n, "no se abre la nota «nube»");
    poner_en_campo(s_nt_texto, NUEVO);
    nota_puede_salir(P_NOTAS);   // como pulsar Atrás
    if (!D_NOTA.abierto) {
        cerrar_editor_prueba();
        return mal(d, n, "Atrás no preguntó «¿Guardar o descartar cambios?»");
    }
    lv_event_send(D_NOTA.btn[0], LV_EVENT_CLICKED, nullptr);   // «Guardar»
    if (!esperar(d, n)) return false;
    int i = s_bd.indice_nota(s_id_nube);
    bool ok = i >= 0 && !strcmp(s_bd.notas[i].texto.c(), NUEVO) && !strcmp(s_aviso, "Nota guardada.");
    char info[96];
    snprintf(info, sizeof(info), "%s", lv_label_get_text(s_nt_info));
    cerrar_editor_prueba();
    if (!ok) return mal(d, n, "tras «Guardar» el texto no cambió (%s)", info);
    snprintf(d, n, "guardada desde la pregunta: «%s»", NUEVO);
    return true;
}

static bool t_borrar(char *d, size_t n)
{
    if (!cargar_nota_en_editor(s_id_zapato)) return mal(d, n, "no se abre la nota «Zapato»");
    lv_event_send(s_nt_borrar, LV_EVENT_CLICKED, nullptr);   // botón «Borrar»
    bool pregunta = D_NOTA.abierto && strstr(lv_label_get_text(D_NOTA.texto), "¿Borrar esta nota?");
    if (D_NOTA.abierto) lv_event_send(D_NOTA.btn[0], LV_EVENT_CLICKED, nullptr);   // confirmar
    if (!esperar(d, n)) return false;
    bool ok = pregunta && nota_por_titulo("Zapato") < 0 && s_bd.notas.size() == 3;
    cerrar_editor_prueba();
    if (!pregunta) return mal(d, n, "no pidió confirmación antes de borrar");
    if (!ok) return mal(d, n, "«Zapato» sigue ahí tras borrarla");
    snprintf(d, n, "pidió confirmación y «Zapato» ya no está (quedan 3)");
    return true;
}

static bool guardar_cuenta_prueba(const char *web, const char *usuario, const char *clave, PantallaId padre)
{
    if (!cargar_cuenta_en_editor(0, padre, web)) return false;
    poner_en_campo(s_ct_web, web);
    poner_en_campo(s_ct_usuario, usuario);
    poner_en_campo(s_ct_clave, clave);
    return cuenta_guardar(P_N);
}

static bool t_cuenta_nueva(char *d, size_t n)
{
    if (!guardar_cuenta_prueba("google.com", "ana@correo.es", "Clave-Falsa-123", P_CLAVES)) {
        mal(d, n, "no se guardó: %s", lv_label_get_text(s_ct_info));
        cerrar_editor_prueba();
        return false;
    }
    if (!esperar(d, n)) return false;
    int i = entrada_por_usuario("ana@correo.es");
    cerrar_editor_prueba();
    if (i < 0) return mal(d, n, "no está tras guardarla");
    s_id_ana = s_bd.entradas[i].id;
    snprintf(d, n, "google.com · ana@correo.es: guardada");
    return true;
}

static bool t_ojo(char *d, size_t n)
{
    static const char CLAVE[] = "Clave-Falsa-123";
    if (!cargar_cuenta_en_editor(s_id_ana, P_CLAVES, nullptr))
        return mal(d, n, "no se abre la contraseña de google.com");
    bool oculta = lv_textarea_get_password_mode(s_ct_clave) && solo_puntos(s_ct_clave, CLAVE) &&
                  !strcmp(lv_textarea_get_text(s_ct_clave), CLAVE);
    lv_obj_t *ojo = lv_obj_get_child(lv_obj_get_parent(s_ct_clave), 1);   // (crear_campo: campo y ojo)
    if (!ojo) {
        cerrar_editor_prueba();
        if (!oculta) return mal(d, n, "la contraseña NO sale oculta al abrirla");
        snprintf(d, n, "sale oculta (el ojo está desactivado en Accesibilidad: no se prueba)");
        return true;
    }
    lv_event_send(ojo, LV_EVENT_CLICKED, nullptr);   // el ojo: enseñar
    bool se_ve = !lv_textarea_get_password_mode(s_ct_clave) &&
                 !strcmp(lv_label_get_text(lv_textarea_get_label(s_ct_clave)), CLAVE);
    lv_event_send(ojo, LV_EVENT_CLICKED, nullptr);   // el ojo: ocultar otra vez
    bool vuelve = lv_textarea_get_password_mode(s_ct_clave) && solo_puntos(s_ct_clave, CLAVE);
    cerrar_editor_prueba();
    if (!oculta) return mal(d, n, "la contraseña NO sale oculta al abrirla");
    if (!se_ve) return mal(d, n, "el ojo no la enseña");
    if (!vuelve) return mal(d, n, "al pulsar otra vez el ojo no se oculta");
    snprintf(d, n, "sale oculta (solo puntos), el ojo la enseña y la vuelve a ocultar");
    return true;
}

// «Sugerir contraseña»: el panel del generador dentro del editor. La crea el
// T-Deck con las opciones de la bóveda; Atrás cierra el panel sin tocar nada; «Usar esta» la pone (oculta) en el
// campo; al guardar, la contraseña es «Mía» y las opciones quedan guardadas (cifradas) con ella.
static bool t_sugerir(char *d, size_t n)
{
    static const char PERMITIDOS[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    OpcionesGen antes = s_bd.gen;
    char c[GEN_SALIDA_MAX];
    c[0] = 0;
    bool ok = true;
    if (!cargar_cuenta_en_editor(0, P_CLAVES, "sugerir.es")) return mal(d, n, "no se abre el editor");
    poner_en_campo(s_ct_usuario, "sugerida@correo.es");
    s_bd.gen = OpcionesGen();
    s_bd.gen.largo = 18;
    s_bd.gen.simbolos = GEN_SIM_GUIONES;
    s_bd.gen.frase = 1;   // (en «Sugerir» no hay frases: sale una contraseña igual)
    snprintf(s_bd.gen.mios, sizeof(s_bd.gen.mios), "%s", "#%&*");   // (no se usan, pero no deben cambiar)
    lv_event_send(s_ct_sugerir, LV_EVENT_CLICKED, nullptr);
    snprintf(c, sizeof(c), "%s", ui_util_sugerir_clave());
    if (!s_sug_abierto || !lv_obj_has_flag(s_ct_cuerpo, LV_OBJ_FLAG_HIDDEN) || lv_obj_has_flag(s_ct_sug, LV_OBJ_FLAG_HIDDEN))
        ok = mal(d, n, "«Sugerir contraseña» no abre su panel");
    else if (strcmp(s_bd.gen.mios, "#%&*") != 0)
        ok = mal(d, n, "al abrir el panel, «Los míos» (#%%&*) se corta: «%s»", s_bd.gen.mios);
    else if (strlen(c) != 18 || strspn(c, PERMITIDOS) != 18 || !strpbrk(c, "-_"))
        ok = mal(d, n, "la sugerida no tiene 18 caracteres con - o _ (tiene %u)", (unsigned)strlen(c));
    else if (lv_group_get_focused(pantalla(P_CUENTA).grp) != ui_util_sugerir_boton_usar())
        ok = mal(d, n, "al abrirse, el foco no está en «Usar esta»");
    // Atrás: se cierra sin tocar la contraseña del editor, y lo sugerido sale de la RAM.
    else if (cuenta_puede_salir(P_CLAVES) || s_sug_abierto || texto(s_ct_clave)[0] ||
             lv_obj_has_flag(s_ct_cuerpo, LV_OBJ_FLAG_HIDDEN) || D_CUENTA.abierto)
        ok = mal(d, n, "Atrás no cierra el panel, o toca la contraseña");
    else if (ui_util_sugerir_clave()[0])
        ok = mal(d, n, "al cerrarlo, lo sugerido se queda en el panel");
    if (ok) {
        lv_event_send(s_ct_sugerir, LV_EVENT_CLICKED, nullptr);
        snprintf(c, sizeof(c), "%s", ui_util_sugerir_clave());
        lv_event_send(ui_util_sugerir_boton_usar(), LV_EVENT_CLICKED, nullptr);
        if (s_sug_abierto || !c[0] || strcmp(texto(s_ct_clave), c) || !lv_textarea_get_password_mode(s_ct_clave) ||
            !solo_puntos(s_ct_clave, c))
            ok = mal(d, n, "«Usar esta» no la pone (oculta) en el campo de la contraseña");
        else if (!cuenta_guardar(P_N))
            ok = mal(d, n, "no se guardó: %s", lv_label_get_text(s_ct_info));
    }
    if (!ok) {
        cerrar_editor_prueba();
        s_bd.gen = antes;
        cripto_borrar(c, sizeof(c));
        return false;
    }
    if (!esperar(d, n) || !recargar(d, n)) return false;
    cerrar_editor_prueba();
    int i = entrada_por_usuario("sugerida@correo.es");
    if (i < 0 || strcmp(s_bd.entradas[i].clave.c(), c) != 0 || s_bd.entradas[i].origen != ORIGEN_MIA)
        ok = mal(d, n, "tras guardar y leer de la tarjeta, no está (o no es «Mía», o es otra contraseña)");
    else if (s_bd.gen.largo != 18 || s_bd.gen.simbolos != GEN_SIM_GUIONES || strcmp(s_bd.gen.mios, "#%&*") != 0)
        ok = mal(d, n, "las opciones (18 caracteres, - _, «Los míos» #%%&*) no se guardaron con ella");
    cripto_borrar(c, sizeof(c));
    // Se borra (las pruebas siguientes cuentan las contraseñas). Las opciones de antes vuelven
    // antes de borrarla: así se guardan con el borrado y la tarjeta queda igual que la memoria
    // (lo comprueba «Reinicio simulado»).
    s_bd.gen = antes;
    if (i >= 0 && cargar_cuenta_en_editor(s_bd.entradas[i].id, P_CLAVES, nullptr)) {
        cuenta_borrar_si();
        if (!esperar(d, n)) return false;
    }
    cerrar_editor_prueba();
    if (ok) snprintf(d, n, "18 caracteres con - o _; «Los míos» intactos; Atrás no toca nada; «Usar esta» la pone oculta; se guarda «Mía»");
    return ok;
}

static bool t_dos_usuarios(char *d, size_t n)
{
    if (!guardar_cuenta_prueba("https://www.google.com/", "luis@correo.es", "Otra-Clave-456", P_WEB)) {
        mal(d, n, "el segundo usuario no se guardó: %s", lv_label_get_text(s_ct_info));
        cerrar_editor_prueba();
        return false;
    }
    if (!esperar(d, n)) return false;
    cerrar_editor_prueba();
    // La lista de contraseñas, como se ve en pantalla.
    limpiar_listas_prueba();
    rehacer_claves();
    lv_obj_update_layout(L_CLAVES.filas);
    char linea2[64] = "(no sale google.com)";
    uint32_t filas = lv_obj_get_child_cnt(L_CLAVES.filas);
    for (uint32_t k = 0; k < filas; k++) {
        lv_obj_t *f = lv_obj_get_child(L_CLAVES.filas, (int32_t)k);
        if (!strcmp(texto_fila(f, 0), "google.com")) snprintf(linea2, sizeof(linea2), "%s", texto_fila(f, 1));
    }
    limpiar_listas_prueba();
    bool ok = filas == 1 && !strcmp(linea2, "2 usuarios");
    snprintf(d, n, "la lista enseña «google.com: %s»%s", linea2, ok ? "" : " (debía ser «2 usuarios»)");
    return ok;
}

static bool t_repetido(char *d, size_t n)
{
    size_t antes = s_bd.entradas.size();
    bool lanzado = guardar_cuenta_prueba("google.com", "ANA@correo.es", "otra cualquiera", P_CLAVES);
    if (lanzado && !esperar(d, n)) return false;
    char info[160];
    snprintf(info, sizeof(info), "%s", lv_label_get_text(s_ct_info));
    cerrar_editor_prueba();
    if (lanzado || s_bd.entradas.size() != antes) return mal(d, n, "dejó guardar el mismo usuario otra vez");
    if (!strstr(info, "Ya hay una contraseña de ese usuario")) return mal(d, n, "no avisó: «%s»", info);
    snprintf(d, n, "«ANA@correo.es» en google.com: avisa «Ya hay una contraseña de ese usuario…»");
    return true;
}

// Dos grupos de contraseñas: «Mías» y «Google» (las del CSV).
static uint32_t filas_claves(char *visto, size_t nv)
{
    limpiar_listas_prueba();
    rehacer_claves();
    lv_obj_update_layout(L_CLAVES.filas);
    uint32_t filas = 0, u = 0;
    visto[0] = 0;
    for (uint32_t k = 0; k < lv_obj_get_child_cnt(L_CLAVES.filas); k++) {
        lv_obj_t *f = lv_obj_get_child(L_CLAVES.filas, (int32_t)k);
        if (!lv_obj_check_type(f, &lv_btn_class)) continue;   // (no el «Ver más»)
        filas++;
        if (u < nv) u += (uint32_t)snprintf(visto + u, nv - u, "%s%s: %s", filas > 1 ? "; " : "", texto_fila(f, 0), texto_fila(f, 1));
    }
    return filas;
}

static bool t_grupos(char *d, size_t n)
{
    // Tres del grupo «Google», como las deja el CSV (en la bóveda de prueba; las de antes son «Mías»).
    static const char *const W[3] = {"https://www.google.com/", "https://tienda.es", "https://banco.es"};
    static const char *const U[3] = {"pepe@correo.es", "eva", "yo"};
    size_t mias = bd_contar_entradas(s_bd, ORIGEN_MIA);
    for (int k = 0; k < 3; k++) {
        Entrada e;
        e.id = s_bd.nuevo_id();
        e.origen = ORIGEN_GOOGLE;
        if (!e.web.poner(W[k], BD_MAX_WEB) || !e.usuario.poner(U[k], BD_MAX_USUARIO) || !e.clave.poner("G-Falsa-1", BD_MAX_CLAVE))
            return mal(d, n, "sin memoria");
        s_bd.entradas.push_back(std::move(e));
    }
    // 1. Cada grupo con su lista: «google.com» sale en los dos, cada vez con sus usuarios.
    char visto[200];
    s_grupo = ORIGEN_GOOGLE;
    uint32_t fg = filas_claves(visto, sizeof(visto));
    bool lista_g = fg == 3 && strstr(visto, "google.com: pepe@correo.es") && strstr(visto, "tienda.es: eva") &&
                   strstr(visto, "banco.es: yo");
    bool rojo = strstr(lv_label_get_text(lv_obj_get_child(L_CLAVES.nueva, 0)), "Borrar todas") != nullptr;
    char vg[200];
    snprintf(vg, sizeof(vg), "%s", visto);
    s_grupo = ORIGEN_MIA;
    uint32_t fm = filas_claves(visto, sizeof(visto));
    bool lista_m = fm == 1 && strstr(visto, "google.com: 2 usuarios");
    bool nueva = strstr(lv_label_get_text(lv_obj_get_child(L_CLAVES.nueva, 0)), "Nueva contraseña") != nullptr;
    limpiar_listas_prueba();
    if (!lista_g) return mal(d, n, "la lista de «Google» enseña «%s»", vg);
    if (!lista_m) return mal(d, n, "la lista de «Mías» enseña «%s»", visto);
    if (!rojo || !nueva) return mal(d, n, "el botón grande no cambia («Nueva contraseña» / «Borrar todas»)");
    // 2. Editar una de «Google» en el T-Deck: sigue en «Google». «Pasar a Mis contraseñas»: a «Mías».
    s_grupo = ORIGEN_GOOGLE;
    int i = entrada_por_usuario("eva");
    uint32_t id_eva = i >= 0 ? s_bd.entradas[i].id : 0;
    if (!cargar_cuenta_en_editor(id_eva, P_CLAVES, nullptr)) return mal(d, n, "no se abre una de «Google»");
    bool boton = !lv_obj_has_flag(lv_obj_get_parent(s_ct_mias), LV_OBJ_FLAG_HIDDEN);
    poner_en_campo(s_ct_clave, "G-Falsa-2");
    if (!cuenta_guardar(P_N) || !esperar(d, n)) {
        cerrar_editor_prueba();
        return mal(d, n, "no se guarda una de «Google»");
    }
    i = entrada_por_usuario("eva");
    bool sigue = i >= 0 && s_bd.entradas[i].origen == ORIGEN_GOOGLE && !strcmp(s_bd.entradas[i].clave.c(), "G-Falsa-2");
    lv_event_send(s_ct_mias, LV_EVENT_CLICKED, nullptr);   // el botón, como al tocarlo
    if (!esperar(d, n)) return false;
    i = entrada_por_usuario("eva");
    bool pasada = i >= 0 && s_bd.entradas[i].origen == ORIGEN_MIA && s_grupo == ORIGEN_MIA;
    cerrar_editor_prueba();
    if (!cargar_cuenta_en_editor(id_eva, P_CLAVES, nullptr)) return mal(d, n, "no se abre tras pasarla");
    bool sin_boton = lv_obj_has_flag(lv_obj_get_parent(s_ct_mias), LV_OBJ_FLAG_HIDDEN);
    cerrar_editor_prueba();
    if (!boton || !sin_boton) return mal(d, n, "«Pasar a Mis contraseñas» no sale (solo) en las de «Google»");
    if (!sigue) return mal(d, n, "al editarla en el T-Deck, una de «Google» cambia de grupo");
    if (!pasada) return mal(d, n, "«Pasar a Mis contraseñas» no la pasa");
    // 3. «Borrar todas las de Google», con su pregunta: quedan las mías (también la que se pasó) y se guarda.
    s_grupo = ORIGEN_GOOGLE;
    limpiar_listas_prueba();
    rehacer_claves();
    lv_event_send(L_CLAVES.nueva, LV_EVENT_CLICKED, nullptr);
    bool pregunta = D_CLAVES.abierto && strstr(lv_label_get_text(D_CLAVES.texto), "¿Borrar las 2 contraseñas") != nullptr;
    if (!pregunta) {
        dialogo_cerrar(D_CLAVES, false);
        limpiar_listas_prueba();
        return mal(d, n, "no pregunta antes de borrar («%s»)", lv_label_get_text(D_CLAVES.texto));
    }
    lv_event_send(D_CLAVES.btn[0], LV_EVENT_CLICKED, nullptr);   // «Borrar todas»
    if (!esperar(d, n)) return false;
    limpiar_listas_prueba();
    bool borradas = bd_contar_entradas(s_bd, ORIGEN_GOOGLE) == 0 && bd_contar_entradas(s_bd, ORIGEN_MIA) == mias + 1;
    if (!recargar(d, n)) return false;
    bool guardado = s_estado == BD_LISTA && bd_contar_entradas(s_bd, ORIGEN_GOOGLE) == 0 &&
                    bd_contar_entradas(s_bd, ORIGEN_MIA) == mias + 1 && entrada_por_usuario("eva") >= 0;
    s_grupo = ORIGEN_MIA;
    if (!borradas) return mal(d, n, "«Borrar todas las de Google» toca las mías o deja alguna");
    if (!guardado) return mal(d, n, "tras volver a abrir la bóveda, el borrado no está guardado");
    snprintf(d, n, "cada grupo con su lista; editar no cambia de grupo; «Pasar a Mis contraseñas»; «Borrar todas "
                   "las de Google» pregunta, deja las %u mías y queda guardado", (unsigned)(mias + 1));
    return true;
}

static bool t_reinicio(char *d, size_t n)
{
    uint8_t antes[HASH_TAM], despues[HASH_TAM];
    unsigned nn = (unsigned)s_bd.notas.size(), ne = (unsigned)s_bd.entradas.size();
    if (!huella_bd(s_bd, antes)) return mal(d, n, "sin memoria");
    if (!recargar(d, n)) return false;
    if (s_estado != BD_LISTA) return mal(d, n, "no se pudo volver a abrir");
    bool ok = huella_bd(s_bd, despues) && cripto_iguales(antes, despues, HASH_TAM);
    if (!ok) return mal(d, n, "al volver a abrirla, algo ha cambiado");
    snprintf(d, n, "cerrada y abierta otra vez: %u notas y %u contraseñas, iguales", nn, ne);
    return true;
}

static bool t_corte_final(char *d, size_t n)
{
    // La luz se corta al final de un guardado: el .tmp nuevo ya está escrito y comprobado, y
    // la versión anterior ya ha salido de su sitio (el guardado la pasa a backup/; aquí basta
    // con quitarla), pero el .tmp aún no se ha renombrado.
    Nota x;
    x.id = s_bd.nuevo_id();
    x.titulo.poner("Corte de luz", BD_MAX_TITULO);
    x.texto.poner("Guardada justo antes del corte", BD_MAX_TEXTO);
    s_bd.notas.push_back(std::move(x));
    bool escrito = escribir_tmp(true);
    s_bd.notas.pop_back();
    if (!escrito || !ss_borrar(RUTA_PRUEBA_F4)) return mal(d, n, "no se pudo preparar el corte en la tarjeta");
    if (!recargar(d, n)) return false;
    bool ok = s_estado == BD_LISTA && nota_por_titulo("Corte de luz") >= 0 && s_cargar.origen == SS_TEMPORAL &&
              strstr(s_aviso, "a medias");
    if (!ok) return mal(d, n, "al abrir no se terminó el guardado que quedó a medias");
    snprintf(d, n, "al abrir se terminó el guardado («Corte de luz» está) y avisa del corte");
    return true;
}

static bool t_corte_mitad(char *d, size_t n)
{
    // Ahora la luz se corta A MITAD de escribir el .tmp: tiene que quedar la versión de antes.
    Nota x;
    x.id = s_bd.nuevo_id();
    x.titulo.poner("Corte a medias", BD_MAX_TITULO);
    s_bd.notas.push_back(std::move(x));
    bool escrito = escribir_tmp(false);
    s_bd.notas.pop_back();
    if (!escrito) return mal(d, n, "no se pudo preparar el .tmp a medias");
    if (!recargar(d, n)) return false;
    char tmp[SS_RUTA_MAX];
    ss_ruta_tmp(RUTA_PRUEBA_F4, tmp, sizeof(tmp));
    bool ok = s_estado == BD_LISTA && nota_por_titulo("Corte a medias") < 0 && nota_por_titulo("Corte de luz") >= 0 &&
              s_cargar.origen == SS_ARCHIVO && !ss_existe(tmp);
    if (!ok) return mal(d, n, "no quedó la versión anterior entera (o el .tmp roto sigue ahí)");
    snprintf(d, n, "queda la versión anterior, entera; el .tmp roto se descarta");
    return true;
}

static bool t_bloqueo(char *d, size_t n)
{
    static const char TITULO[] = "Escrita sin guardar", TEXTO[] = "Lo que estaba escribiendo al bloquearse";
    if (!cargar_nota_en_editor(0)) return mal(d, n, "el editor no abre una nota nueva");
    poner_en_campo(s_nt_titulo, TITULO);
    poner_en_campo(s_nt_texto, TEXTO);
    // Lo mismo que hace el bloqueo automático con lo que se está escribiendo (sin esperar
    // 5 min y sin bloquear de verdad, para poder seguir con las pruebas).
    if (ui_bd_listo_para_bloquear()) {
        cerrar_editor_prueba();
        return mal(d, n, "se habría bloqueado sin guardar lo escrito");
    }
    if (!esperar(d, n)) return false;
    bool listo = ui_bd_listo_para_bloquear();
    cerrar_editor_prueba();
    if (!listo) return mal(d, n, "después de guardar aún no dejaba bloquear");
    if (!recargar(d, n)) return false;   // ¿está de verdad en la tarjeta?
    int i = nota_por_titulo(TITULO);
    if (i < 0 || strcmp(s_bd.notas[i].texto.c(), TEXTO) != 0) return mal(d, n, "lo escrito no está tras volver a abrir");
    snprintf(d, n, "lo escrito se guardó antes de bloquear (comprobado tras volver a abrir)");
    return true;
}

static bool t_danada(char *d, size_t n)
{
    // Dañar el archivo y TODAS sus copias (y el .tmp, si lo hay) con datos al azar.
    char r[2 + SS_MAX_COPIAS][SS_RUTA_MAX];
    int nr = rutas_bd(RUTA_PRUEBA_F4, r), danados = 0;
    for (int k = 0; k < nr; k++)
        if (ss_existe(r[k]) && ss_sobrescribir_aleatorio(r[k])) danados++;
    if (danados < 2) return mal(d, n, "no había archivo y copias que dañar");
    uint8_t h_antes[HASH_TAM], h_despues[HASH_TAM];
    int e_antes = 0, e_despues = 0;
    if (!huella_archivos(RUTA_PRUEBA_F4, h_antes, &e_antes)) return mal(d, n, "sin memoria");
    if (!recargar(d, n)) return false;
    bool rota = s_estado == BD_ROTA;
    s_aviso[0] = 0;   // (si quedaba un aviso verde de antes, taparía el rojo)
    rehacer_notas();
    const char *txt = lv_label_get_text(L_NOTAS.estado);
    lv_color_t col = lv_obj_get_style_text_color(L_NOTAS.estado, LV_PART_MAIN);
    bool aviso_rojo = strstr(txt, "No se puede leer la base de datos") && col.full == C_ROJO.full;
    bool nueva_off = lv_obj_has_state(L_NOTAS.nueva, LV_STATE_DISABLED);
    bool no_abre = !cargar_nota_en_editor(0);
    bool no_guarda = !nota_guardar(P_N) && !trabajando();   // aunque se intente, nada
    bool intactos = huella_archivos(RUTA_PRUEBA_F4, h_despues, &e_despues) && e_antes == e_despues &&
                    cripto_iguales(h_antes, h_despues, HASH_TAM);
    // Para las pruebas siguientes: carpeta limpia y base de datos vacía.
    limpiar_listas_prueba();
    cerrar_editor_prueba();
    ss_borrar_arbol(DIR_PRUEBA_F4);
    ss_crear_carpeta(DIR_PRUEBA_F4);
    s_bd.vaciar();
    s_estado = BD_LISTA;
    s_aviso[0] = 0;
    if (!rota) return mal(d, n, "con el archivo y sus copias dañados, se abrió como si nada");
    if (!aviso_rojo) return mal(d, n, "no sale el aviso rojo «No se puede leer la base de datos…»");
    if (!nueva_off || !no_abre || !no_guarda) return mal(d, n, "con la base de datos dañada aún se podía crear o guardar");
    if (!intactos) return mal(d, n, "¡se escribió encima de los archivos dañados!");
    snprintf(d, n, "aviso rojo, «Nueva nota» desactivado y los %d archivos dañados, sin tocar", danados);
    return true;
}

// --- Estrés de memoria -----------------------------------------------------------------------
static uint32_t s_azar = 1;

static uint32_t azar()   // xorshift: siempre la misma serie (no es para claves)
{
    s_azar ^= s_azar << 13;
    s_azar ^= s_azar >> 17;
    s_azar ^= s_azar << 5;
    return s_azar;
}

// Texto al azar de 'n_car' caracteres (con ñ, tildes y signos), en s_buf_prueba.
static const char *texto_azar(size_t n_car)
{
    static const char *const TROZO[16] = {"a", "e", "ñ", "á", "o", "Ü", " ", "z", "r", "¿", "x", "é", "m", "!", "Ñ", "7"};
    size_t u = 0;
    for (size_t k = 0; k < n_car; k++) {
        const char *t = TROZO[azar() % 16];
        size_t l = strlen(t);
        if (u + l + 1 >= sizeof(s_buf_prueba)) break;
        memcpy(s_buf_prueba + u, t, l);
        u += l;
    }
    s_buf_prueba[u] = 0;
    return s_buf_prueba;
}

// Una ronda: 120 notas y 120 contraseñas, listas en pantalla, búsquedas, etiquetas que crecen
// y encogen (la memoria que fallaba en la v0.4.0), guardarlo todo cifrado y borrarlo.
static bool ronda_estres(char *d, size_t n)
{
    s_azar = 12345;   // la misma ronda cada vez: así se puede comparar la memoria
    for (int k = 0; k < 120; k++) {
        Nota x;
        x.id = s_bd.nuevo_id();
        x.color = (uint8_t)(k % BD_COLORES);
        x.titulo.poner(texto_azar(1 + azar() % BD_MAX_TITULO), BD_MAX_TITULO);
        x.texto.poner(texto_azar(azar() % 1500), BD_MAX_TEXTO);
        s_bd.notas.push_back(std::move(x));
        Entrada e;
        e.id = s_bd.nuevo_id();
        char web[32];
        snprintf(web, sizeof(web), "web%d.es", k % 60);   // 2 usuarios por web
        e.web.poner(web, BD_MAX_WEB);
        e.usuario.poner(texto_azar(1 + azar() % 30), BD_MAX_USUARIO);
        e.clave.poner(texto_azar(8 + azar() % 30), BD_MAX_CLAVE);
        e.nota.poner(texto_azar(azar() % 200), BD_MAX_NOTA_CLAVE);
        s_bd.entradas.push_back(std::move(e));
    }
    rehacer_notas();
    rehacer_claves();
    char visto[160];
    buscar_notas("ña", visto, sizeof(visto));
    buscar_notas("", visto, sizeof(visto));
    limpiar_listas_prueba();
    lv_obj_t *caja = lv_obj_create(L_NOTAS.filas);
    lv_obj_t *et[24];
    for (int k = 0; k < 24; k++) et[k] = lv_label_create(caja);
    for (int op = 0; op < 600; op++) lv_label_set_text(et[azar() % 24], texto_azar(azar() % 700));
    lv_obj_del(caja);
    if (!guardar_bd(P_N, s_nt_info)) return mal(d, n, "no se pudo empezar a guardar: %s", lv_label_get_text(s_nt_info));
    if (!esperar(d, n)) return false;
    if (!s_guardar.ok) return mal(d, n, "no se pudo guardar en la microSD");
    VectorSeguro<Nota>().swap(s_bd.notas);   // todo fuera (cada texto se borra al soltarse)
    VectorSeguro<Entrada>().swap(s_bd.entradas);
    cripto_borrar(s_buf_prueba, sizeof(s_buf_prueba));
    return true;
}

static bool t_estres(char *d, size_t n)
{
    const int RONDAS = 4;
    size_t ri[RONDAS], rp[RONDAS];
    for (int r = 0; r < RONDAS; r++) {
        if (!ronda_estres(d, n)) return false;
        ri[r] = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
        rp[r] = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
    }
    // TODAS las marcas de control de la memoria (sin escribir nada en Serial).
    bool integra = heap_caps_check_integrity_all(false);
    // La 1.ª ronda prepara búferes que se quedan; después, la memoria libre no puede ir bajando.
    size_t min_i = ri[1], min_p = rp[1];
    for (int r = 2; r < RONDAS; r++) {
        if (ri[r] < min_i) min_i = ri[r];
        if (rp[r] < min_p) min_p = rp[r];
    }
    long baja_i = (long)ri[0] - (long)min_i, baja_p = (long)rp[0] - (long)min_p;
    s_bd.vaciar();
    // Desde la v0.4.3 LVGL va entero a la PSRAM: la RAM interna es para el cifrado por DMA.
    LvMemUso lv;
    lv_mem_seguro_uso(&lv);
    if (!integra) return mal(d, n, "¡la memoria está dañada (marcas de control rotas)!");
    if (lv.bloques_interna || lv.pico_interna)
        return mal(d, n, "LVGL ha usado la RAM interna (%u bloques ahora, máximo %u bytes): debería ir todo a la PSRAM",
                   (unsigned)lv.bloques_interna, (unsigned)lv.pico_interna);
    if (baja_i > 4096 || baja_p > 16384)
        return mal(d, n, "la memoria libre va bajando: %ld bytes de RAM interna y %ld de PSRAM en %d rondas", baja_i,
                   baja_p, RONDAS - 1);
    snprintf(d, n, "%d rondas de 120 notas y 120 contraseñas. Libre: RAM interna %u → %u, PSRAM %u → %u; íntegra",
             RONDAS, (unsigned)ri[0], (unsigned)ri[RONDAS - 1], (unsigned)rp[0], (unsigned)rp[RONDAS - 1]);
    return true;
}

static bool t_devolver(char *d, size_t n)
{
    bool habia_huellas = s_huellas;
    ui_bd_prueba_limpiar();
    s_huellas = false;
    if (!habia_huellas) {
        snprintf(d, n, "carpeta de prueba borrada (tus datos no se llegaron a apartar)");
        return !ss_existe(DIR_PRUEBA_F4);
    }
    uint8_t h[HASH_TAM];
    int existen = -1;
    bool ram = huella_bd(s_bd, h) && cripto_iguales(h, s_huella_ram, HASH_TAM);
    bool arch = huella_archivos(RUTA_BD, h, &existen) && existen == s_arch_existen &&
                cripto_iguales(h, s_huella_arch, HASH_TAM);
    cripto_borrar(s_huella_ram, sizeof(s_huella_ram));
    cripto_borrar(s_huella_arch, sizeof(s_huella_arch));
    if (!ram) return mal(d, n, "¡tus notas y contraseñas en la RAM no son iguales que al empezar!");
    if (!arch) return mal(d, n, "¡tu base de datos de la tarjeta (o sus copias) ha cambiado!");
    if (ss_existe(DIR_PRUEBA_F4) || s_prueba) return mal(d, n, "no se pudo borrar la carpeta de prueba");
    snprintf(d, n, "tus %u notas y %u contraseñas, iguales que antes (y tus %d archivos de la tarjeta)",
             (unsigned)s_bd.notas.size(), (unsigned)s_bd.entradas.size(), existen);
    return true;
}

void ui_bd_prueba_limpiar()
{
    if (s_prueba) {
        char tmp[8];
        esperar(tmp, sizeof(tmp));   // ningún guardado de la prueba a medias
        cerrar_editor_prueba();
        olvidar_deshacer();
        limpiar_listas_prueba();
        s_bd.vaciar();
        std::swap(s_bd, s_bd_apartada);   // vuelven tus datos
        s_estado = s_estado_apartado;
        s_grupo = s_grupo_apartado;
        s_ruta = RUTA_BD;
        s_prueba = false;
        cripto_borrar(s_dek_prueba, sizeof(s_dek_prueba));
        s_aviso[0] = 0;
        s_foco_id = 0;
        s_foco_sitio[0] = 0;
    }
    ss_borrar_arbol(DIR_PRUEBA_F4);
    ss_borrar_carpeta_vacia(DIR_PRUEBA_BOVEDA);   // (solo si quedó vacía)
}

// Las pruebas de en medio solo se hacen en modo prueba: si se hubiese cortado (p. ej. por un
// bloqueo), no tocan nada (ni la RAM ni la tarjeta).
template <bool (*prueba)(char *, size_t)> static bool en_prueba(char *d, size_t n)
{
    if (!s_prueba || s_ruta != RUTA_PRUEBA_F4)
        return mal(d, n, "la prueba se cortó (¿se bloqueó la bóveda?): no se ha tocado nada");
    return prueba(d, n);
}

const Prueba PRUEBAS_FASE4[] = {
    {"Apartar tus datos y preparar la prueba", PR_CRITICA, t_preparar},
    {"Crear 4 notas con el editor", PR_CRITICA, en_prueba<t_crear_notas>},
    {"Orden: árbol, nube, Ñandú, Zapato", 0, en_prueba<t_orden>},
    {"Buscar «nandu» (sin ñ ni tilde)", 0, en_prueba<t_buscar_nandu>},
    {"Buscar una palabra del texto", 0, en_prueba<t_buscar_texto>},
    {"Editar y «Descartar»", 0, en_prueba<t_descartar>},
    {"Editar y «Guardar»", 0, en_prueba<t_guardar_dialogo>},
    {"Borrar una nota (con confirmación)", 0, en_prueba<t_borrar>},
    {"Contraseña nueva para google.com", 0, en_prueba<t_cuenta_nueva>},
    {"Sale oculta y el ojo la enseña", 0, en_prueba<t_ojo>},
    {"Otro usuario: «2 usuarios»", 0, en_prueba<t_dos_usuarios>},
    {"No deja repetir el mismo usuario", 0, en_prueba<t_repetido>},
    {"Grupos «Mías» y «Google»: listas, pasar y borrar", 0, en_prueba<t_grupos>},
    {"«Sugerir contraseña» en el editor", 0, en_prueba<t_sugerir>},
    {"Reinicio simulado: todo sigue ahí", 0, en_prueba<t_reinicio>},
    {"Corte de luz al final de guardar", 0, en_prueba<t_corte_final>},
    {"Corte de luz a mitad de guardar", 0, en_prueba<t_corte_mitad>},
    {"Bloqueo automático a mitad de escribir", 0, en_prueba<t_bloqueo>},
    {"Base de datos dañada: aviso rojo", 0, en_prueba<t_danada>},
    {"Estrés de memoria (tarda unos segundos)", 0, en_prueba<t_estres>},
    {"Devolver tus datos y borrar la prueba", PR_SIEMPRE, t_devolver},
};
const size_t N_PRUEBAS_FASE4 = sizeof(PRUEBAS_FASE4) / sizeof(PRUEBAS_FASE4[0]);

// ============================================================================================
// Para las Utilidades (Fase 5, ui_util.cpp): la misma base de datos, el mismo guardado cifrado y
// atómico, y las piezas de la bóveda de prueba de Diagnóstico.
// ============================================================================================
BaseDatos *ui_bd_datos() { return s_estado == BD_LISTA ? &s_bd : nullptr; }

// Transferir (Fase 7): la clave y la carpeta de la bóveda EN USO (la de prueba en Diagnóstico).
const uint8_t *ui_bd_dek() { return s_prueba ? s_dek_prueba : auth_dek(); }
const char *ui_bd_carpeta() { return s_prueba ? DIR_PRUEBA_F4 : CARPETA_SEGURA; }

const char *ui_bd_por_que_no()
{
    switch (s_estado) {
    case BD_CERRADA: return "La bóveda no está abierta.";
    case BD_CARGANDO: return "Abriendo la bóveda… Un momento.";
    case BD_ROTA: return "No se puede leer la base de datos: no se guarda nada encima (mira Notas).";
    default: return trabajando() ? "Guardando… Un momento." : "";
    }
}

bool ui_bd_ocupada() { return trabajando(); }

uint32_t ui_bd_ahora() { return ahora_unix(); }

bool ui_bd_guardar_util(void (*deshacer)(), void (*listo)(bool ok))
{
    if (s_estado != BD_LISTA || trabajando()) return false;
    size_t n = 0;
    const uint8_t *dek = s_prueba ? s_dek_prueba : auth_dek();
    char *j = dek ? bd_a_json(s_bd, &n) : nullptr;
    if (!j) return false;   // quien llama deshace su cambio
    memcpy(s_guardar.dek, dek, CLAVE_TAM);
    s_guardar.ruta = s_ruta;
    s_guardar.prueba = s_prueba;
    s_guardar.json = j;
    s_guardar.n = n;
    s_guardar.ok = false;
    s_despues = P_N;
    s_util_guardando = true;
    s_util_deshacer = deshacer;
    s_util_listo = listo;
    s_pedido = TB_GUARDAR;
    return true;
}

bool ui_bd_nueva_cuenta_con_clave(const char *clave, PantallaId volver)
{
    if (!clave || !cargar_cuenta_en_editor(0, volver, nullptr)) return false;
    poner_en_campo(s_ct_clave, clave);
    navegar(P_CUENTA);
    return true;
}

// ¿Está 'claro' tal cual (sin cifrar) en el archivo de la bóveda de prueba? Solo en modo prueba.
bool ui_bd_prueba_archivo_tiene(const char *claro, bool *tiene)
{
    *tiene = false;
    if (!s_prueba || !claro || !claro[0]) return false;
    long t = ss_tamano(RUTA_PRUEBA_F4);
    if (t <= 0) return false;
    size_t n = 0;
    uint8_t *b = ss_leer(RUTA_PRUEBA_F4, &n, (size_t)t);
    if (!b) return false;
    size_t k = strlen(claro);
    for (size_t i = 0; i + k <= n && !*tiene; i++)
        if (memcmp(b + i, claro, k) == 0) *tiene = true;
    free(b);
    return true;
}

bool ui_bd_prueba_campo_clave_es(const char *clave)
{
    return s_ed_tipo == ED_CUENTA && clave && !strcmp(texto(s_ct_clave), clave);
}

void ui_bd_prueba_cerrar_editor() { cerrar_editor_prueba(); }

bool ui_bd_prueba_preparar(char *d, size_t n) { return t_preparar(d, n); }
bool ui_bd_prueba_esperar(char *d, size_t n) { return esperar(d, n); }
bool ui_bd_prueba_recargar(char *d, size_t n) { return recargar(d, n); }
bool ui_bd_prueba_devolver(char *d, size_t n) { return t_devolver(d, n); }
bool ui_bd_en_prueba() { return s_prueba; }
void ui_bd_paso() { trabajos_paso(); }
