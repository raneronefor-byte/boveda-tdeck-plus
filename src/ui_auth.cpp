// ui_auth.cpp — Pantallas del acceso a la bóveda (Fase 3):
//   - sin microSD, cabecera de claves dañada;
//   - asistente inicial: contraseña maestra, preguntas de seguridad, código de coacción
//     (opcional) y código de recuperación (se enseña UNA vez y se comprueba tecleándolo);
//   - login con contador de fallos en la NVS y retrasos; recuperación con el código en
//     papel y contraseña nueva; pregunta de autodestrucción; vinculación a este T-Deck;
//     aviso si alguien ha tocado la cabecera; bloqueo automático tras 5 min sin uso.
// La lógica está en auth.cpp (probada en la Pi); aquí van las pantallas y el orden.
// Lo lento (PBKDF2) va en la tarea de fondo: la pantalla sigue viva mientras tanto.
// Nunca se enseña una contraseña ni una respuesta fuera de su campo, y lo escrito se
// borra de la RAM (borrar_campo) en cuanto se usa. Nada se escribe en Serial.
#include <Arduino.h>
#include <lvgl.h>
#include <stdio.h>
#include <string.h>
#include "ajustes.h"
#include "auth.h"
#include "memoria.h"
#include "crypto.h"
#include "entrada.h"
#include "errores.h"
#include "iconos.h"
#include "idioma.h"
#include "registro.h"
#include "sin_bloqueo.h"
#include "storage.h"
#include "teclado_usb.h"
#include "textos.h"
#include "ui_interno.h"
#include "utf8.h"

LV_FONT_DECLARE(font_iconos_26);

static const lv_coord_t ANCHO = 320;

namespace {
enum Pedido : uint8_t {
    PED_NADA = 0, PED_CREAR, PED_GUARDAR_NUEVA, PED_ENTRAR, PED_RECUPERAR, PED_PREGUNTA,
    PED_VINCULAR, PED_ACTUALIZAR, PED_AUTODESTRUIR, PED_DE_CERO, PED_BORRAR_APARTADO,
};

// De dónde vienen las pantallas compartidas (preguntas, coacción).
enum Flujo : uint8_t {
    FLUJO_ASISTENTE,          // bóveda nueva
    FLUJO_REPARAR,            // cabecera manipulada, tras entrar con la contraseña
    FLUJO_RECUPERAR,          // código de recuperación -> contraseña nueva
    FLUJO_RECUPERAR_REPARAR,  // las dos cosas
};

// Un formulario: Intro en un campo pasa al siguiente; en el último, envía.
struct Form {
    lv_obj_t *campo[6];
    uint8_t n;
    lv_obj_t *btn, *gira, *estado, *titulo;
    void (*enviar)();
    char msg[128];             // último mensaje (se ve también durante la espera)
    lv_color_t color;
    bool esperando;
};
}

// --- Estado ------------------------------------------------------------------------------
static Pedido s_pedido = PED_NADA, s_en_marcha = PED_NADA;
static uint32_t s_ticket = 0;                // número del trabajo en marcha (cripto_lanzar_n)
static bool s_bloqueo_pedido = false;        // bloquear en cuanto no haya nada a medias
static char s_bloqueo_motivo[64] = "";
static bool s_apartado_pendiente = false;   // borrar lo apartado por la coacción
static Flujo s_flujo = FLUJO_ASISTENTE;
static PantallaId s_raiz = P_LOGIN;          // la pantalla de entrada actual
static uint32_t s_espera_hasta = 0;          // antes de este millis() no hay otro intento (5.2)
static bool s_vincular = false;              // pregunta de vinculación acertada (5.6)
static bool s_minusculas = false;            // respuestas: mayúsculas y minúsculas dan igual
static char s_msg_login[96] = "";
static char s_msg_bienvenida[96] = "";
static uint32_t s_t_refresco = 0;
// «Utilidades sin bloqueo» (V7, sin_bloqueo.h): bits de s_sb y a dónde se vuelve tras escribir la contraseña.
enum : uint8_t {
    SB_CERRADA = 1,      // la bóveda está cerrada por detrás: se sigue en Utilidades sin contraseña
    SB_POR_TIEMPO = 2,   // el bloqueo pedido es el automático (solo ese se hace por detrás)
    SB_PRUEBA = 4,       // Diagnóstico: las Utilidades se portan como con la bóveda cerrada (sin cerrar nada)
};
static uint8_t s_sb = 0;
static PantallaId s_sb_volver = P_INICIO;

// Datos de los trabajos: estáticos (RAM interna) y borrados tras usarlos.
// (V8) El del asistente lleva la cabecera de claves, que crece con la clave pública: va en la PSRAM (aquí, solo
// un puntero). Se reserva la primera vez y se queda (a cero tras cada uso).
static TrabajoCrear *s_crear_p = nullptr;
static TrabajoCrear &trabajo_crear()
{
    if (!s_crear_p) {
        s_crear_p = (TrabajoCrear *)mem_reservar(sizeof(TrabajoCrear));   // a cero
        if (!s_crear_p) abort();   // (sin PSRAM no hay nada que hacer: queda como fallo registrado)
    }
    return *s_crear_p;
}
#define s_crear (trabajo_crear())
static TrabajoEntrar s_entrar;
static TrabajoRecuperar s_recuperar;
static TrabajoPregunta s_pregunta;
static TrabajoActualizar s_actualizar;
static TrabajoBorrar s_borrar;
static DatosPreguntas s_preg;                // preguntas recogidas, a la espera de guardarse
static uint8_t s_dek_pendiente[CLAVE_TAM];   // DEK abierta pero sin sesión (reparar, contraseña nueva)
static bool s_hay_dek_pendiente = false;

static Form F_PWD, F_PREG, F_COA, F_CONF, F_LOGIN, F_REC, F_NUEVA, F_PREGUNTA, F_VINC;

// Objetos sueltos
static lv_obj_t *s_bien_msg, *s_codigo_lbl, *s_preg_btn_min, *s_preg_intro;
static lv_obj_t *s_coa_intro, *s_pregunta_txt, *s_pregunta_quedan, *s_vinc_txt;
static lv_obj_t *s_espera_ico, *s_espera_tit, *s_espera_txt, *s_espera_gira, *s_espera_btn;
static lv_obj_t *s_cab_mal_btn;
static void (*s_espera_accion)() = nullptr;
static uint32_t s_de_cero_t = 0;

// --- Piezas de las pantallas ---------------------------------------------------------------
// Cabecera sin botón Atrás: en las pantallas de entrada no hay a dónde volver.
static lv_obj_t *cabecera_fija(Pantalla &p, const char *icono, const char *titulo, lv_color_t color,
                               lv_obj_t **ico_out = nullptr)
{
    lv_obj_t *barra = lv_obj_create(p.scr);
    lv_obj_remove_style_all(barra);
    lv_obj_set_size(barra, ANCHO, 40);
    lv_obj_set_style_bg_color(barra, C_TARJETA, 0);
    lv_obj_set_style_bg_opa(barra, LV_OPA_COVER, 0);
    lv_obj_clear_flag(barra, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *ico = lv_label_create(barra);
    lv_obj_set_style_text_font(ico, &font_iconos_26, 0);
    lv_obj_set_style_text_color(ico, color, 0);
    lv_label_set_text(ico, icono);
    lv_obj_align(ico, LV_ALIGN_LEFT_MID, 10, 0);
    if (ico_out) *ico_out = ico;
    lv_obj_t *t = lv_label_create(barra);
    lv_obj_set_style_text_font(t, &font_es_18, 0);
    lv_obj_set_width(t, ANCHO - 52 - ui_bateria_ancho());   // (V9) a la derecha, la batería
    lv_label_set_long_mode(t, LV_LABEL_LONG_CLIP);
    lv_label_set_text(t, titulo);
    lv_obj_align(t, LV_ALIGN_LEFT_MID, 48, 1);
    return t;
}

static void campo_listo_cb(lv_event_t *e)
{
    Form *f = (Form *)lv_event_get_user_data(e);
    lv_obj_t *ta = lv_event_get_target(e);
    for (uint8_t i = 0; i < f->n; i++) {
        if (f->campo[i] != ta) continue;
        if (i + 1 < f->n) lv_group_focus_obj(f->campo[i + 1]);
        else if (f->enviar && !lv_obj_has_state(f->btn, LV_STATE_DISABLED)) f->enviar();
        return;
    }
}

static lv_obj_t *campo(Form &f, lv_obj_t *c, lv_group_t *g, bool pwd, const char *ayuda, uint32_t max)
{
    lv_obj_t *ta = crear_campo(c, g, pwd, ayuda, max);
    lv_obj_add_event_cb(ta, campo_listo_cb, LV_EVENT_READY, &f);
    if (f.n < sizeof(f.campo) / sizeof(f.campo[0])) f.campo[f.n++] = ta;
    return ta;
}

static void enviar_cb(lv_event_t *e)
{
    Form *f = (Form *)lv_event_get_user_data(e);
    if (f->enviar) f->enviar();
}

static lv_obj_t *fila_botones(lv_obj_t *c)
{
    lv_obj_t *fila = lv_obj_create(c);
    lv_obj_remove_style_all(fila);
    lv_obj_set_size(fila, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(fila, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(fila, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(fila, 4, 0);   // sitio para el marco de foco
    lv_obj_set_style_pad_column(fila, 14, 0);
    lv_obj_set_style_pad_row(fila, 8, 0);
    lv_obj_clear_flag(fila, LV_OBJ_FLAG_SCROLLABLE);
    return fila;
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

// Botón de enviar + ruedecita (mientras se comprueba) + línea de estado debajo.
static void pie(Form &f, lv_obj_t *c, lv_group_t *g, const char *texto, void (*enviar)())
{
    lv_obj_t *fila = fila_botones(c);
    f.enviar = enviar;
    f.btn = boton_texto(fila, g, texto, enviar_cb, &f);
    f.gira = ruedecita(fila);
    f.estado = parrafo(c, T_NORMAL, C_TEXTO2, "");
}

static void estado(Form &f, lv_color_t color, const char *txt)
{
    snprintf(f.msg, sizeof(f.msg), "%s", txt);
    f.color = color;
    lv_obj_set_style_text_color(f.estado, color, 0);
    lv_label_set_text(f.estado, txt);
    // Que el mensaje se vea aunque el formulario sea más alto que la pantalla.
    if (txt[0]) lv_obj_scroll_to_view_recursive(f.estado, LV_ANIM_ON);
}

static void ocupado(Form &f, bool si)
{
    if (si) {
        lv_obj_add_state(f.btn, LV_STATE_DISABLED);
        lv_obj_clear_flag(f.gira, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_clear_state(f.btn, LV_STATE_DISABLED);
        lv_obj_add_flag(f.gira, LV_OBJ_FLAG_HIDDEN);
    }
}

static void vaciar(Form &f)
{
    for (uint8_t i = 0; i < f.n; i++) borrar_campo(f.campo[i]);
}

static const char *texto(lv_obj_t *ta) { return lv_textarea_get_text(ta); }

static bool solo_espacios(const char *s)
{
    for (; *s; s++)
        if (*s != ' ') return false;
    return true;
}

// Un texto de la tarjeta (las preguntas) se sanea antes de enseñarlo.
static void poner_texto_externo(lv_obj_t *l, const char *txt)
{
    char b[CAB_TXT_PREGUNTA];
    snprintf(b, sizeof(b), "%s", txt);
    utf8_sanear(b);
    lv_label_set_text(l, b);
}

static void duracion(uint32_t ms, char *b, size_t n)
{
    uint32_t s = (ms + 999) / 1000;
    if (s >= 60) snprintf(b, n, NO_T("%lu min %02lu s"), (unsigned long)(s / 60), (unsigned long)(s % 60));
    else snprintf(b, n, "%lu s", (unsigned long)s);
}

static const char *texto_error_clave(ErrorClave e)
{
    switch (e) {
    case CLAVE_CORTA: return TXT(TIENE_QUE_TENER_AL_MENOS_12);
    case CLAVE_LARGA: return TXT(ES_DEMASIADO_LARGA_64_CARACTERES);
    case CLAVE_NO_COINCIDEN: return TXT(LAS_DOS_NO_COINCIDEN_VUELVE_A);
    default: return "";
    }
}

static bool ocupado_global() { return s_pedido != PED_NADA || s_en_marcha != PED_NADA; }

static bool esperando_retraso() { return (int32_t)(s_espera_hasta - millis()) > 0; }

static void pedir(Pedido p) { s_pedido = p; }

static void dek_pendiente(const uint8_t dek[CLAVE_TAM])
{
    memcpy(s_dek_pendiente, dek, CLAVE_TAM);
    s_hay_dek_pendiente = true;
}

static void soltar_dek_pendiente()
{
    cripto_borrar(s_dek_pendiente, sizeof(s_dek_pendiente));
    s_hay_dek_pendiente = false;
}

// Se abre la sesión y se va a la pantalla principal.
static void entrar(const uint8_t dek[CLAVE_TAM])
{
    // Con la bóveda cerrada por detrás (V7), se vuelve a lo que se quería abrir; si no, a la pantalla principal.
    PantallaId ir = (s_sb & SB_CERRADA) ? s_sb_volver : P_INICIO;
    s_sb &= (uint8_t)~SB_CERRADA;
    s_sb_volver = P_INICIO;
    auth_abrir_sesion(dek);
    // (V8, 5.9) La pública de las grabaciones, ya comprobada (firma de la cabecera y privada), se apunta en la NVS:
    // la grabación rápida, sin contraseña, solo graba si la de la microSD coincide con esta.
    if (cab_tiene_x25519(auth_cabecera())) ajustes_set_xpub(auth_cabecera().x_pub);
    ui_bd_abrir();   // Fase 4: leer las notas y contraseñas (en la tarea de fondo)
    soltar_dek_pendiente();
    s_raiz = P_LOGIN;
    s_msg_login[0] = 0;
    mostrar(ir);
}

// Se deja de estar «cerrada por detrás»: ya no se puede volver a Utilidades sin contraseña (V7).
static void sb_del_todo()
{
    s_sb &= (uint8_t)~SB_CERRADA;
    s_sb_volver = P_INICIO;
    ui_util_olvidar_cerrada();   // la contraseña oculta del Generador y el historial en memoria, a cero
}

// --- Pantalla de espera (crear, guardar, borrar) -------------------------------------------
static void espera(const char *icono, lv_color_t color, const char *titulo, const char *txt)
{
    lv_label_set_text(s_espera_ico, icono);
    lv_obj_set_style_text_color(s_espera_ico, color, 0);
    lv_label_set_text(s_espera_tit, titulo);
    lv_obj_set_style_text_color(s_espera_txt, C_TEXTO, 0);
    lv_label_set_text(s_espera_txt, txt);
    lv_obj_clear_flag(s_espera_gira, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(s_espera_btn, LV_OBJ_FLAG_HIDDEN);
    s_espera_accion = nullptr;
    if (pantalla_actual() != P_ESPERA) mostrar(P_ESPERA);
}

// Último error técnico apuntado al lanzar el trabajo de fondo (para el registro de la microSD).
static uint32_t s_err_lanzado = 0;

static void espera_error(const char *txt, const char *boton, void (*accion)())
{
    // Fallo grave: /boveda_diagnostico/error_NNN.txt con los códigos exactos (txt es un texto fijo).
    registro_error_grave(txt, s_err_lanzado);
    lv_obj_set_style_text_color(s_espera_txt, C_ROJO, 0);
    lv_label_set_text(s_espera_txt, txt);
    lv_obj_add_flag(s_espera_gira, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(lv_obj_get_child(s_espera_btn, 0), boton);
    lv_obj_clear_flag(s_espera_btn, LV_OBJ_FLAG_HIDDEN);
    lv_group_focus_obj(s_espera_btn);
    s_espera_accion = accion;
    if (pantalla_actual() != P_ESPERA) mostrar(P_ESPERA);
}

static void espera_btn_cb(lv_event_t *e)
{
    (void)e;
    void (*a)() = s_espera_accion;
    s_espera_accion = nullptr;
    if (a) a();
}

static void ir_a_entrada() { mostrar(ui_auth_entrada()); }

// --- Retrasos y límite (5.2) ----------------------------------------------------------------
static void armar_retraso() { s_espera_hasta = millis() + auth_retraso_ms(auth_contadores().fallos); }

static void autodestruir(const char *txt)
{
    sb_del_todo();
    s_raiz = P_ESPERA;
    espera(ICO_AVISO, C_ROJO, TXT(BORRANDO_LA_BOVEDA), txt);
    pedir(PED_AUTODESTRUIR);
}

static void ir_a_pregunta()
{
    sb_del_todo();   // pasado el límite de fallos, bloqueada del todo (V7)
    s_raiz = P_PREGUNTA;
    mostrar(P_PREGUNTA);
}

// Intento fallido (ya contado y guardado ANTES de comprobar): retraso o pregunta.
static void fallo_intento(Form &f, const char *que)
{
    if (auth_limite_superado()) {
        ir_a_pregunta();
        return;
    }
    armar_retraso();
    char t[128];
    snprintf(t, sizeof(t), TXT(FALLOS_DE), que, (unsigned)auth_contadores().fallos,
             (unsigned)auth_config().limite_fallos);
    estado(f, C_ROJO, t);
    f.esperando = false;
    lv_group_focus_obj(f.campo[0]);
}

// Antes de un intento: true si se puede comprobar (ya contado y guardado en la NVS).
static bool preparar_intento(Form &f)
{
    if (ocupado_global() || esperando_retraso()) return false;
    if (!auth_contar_intento()) {
        registro_error_grave(TXT(NO_SE_PUDO_GUARDAR_EL_CONTADOR_2), err_ultimo());
        estado(f, C_ROJO, TXT(NO_SE_PUDO_GUARDAR_EL_CONTADOR_3));
        return false;
    }
    return true;
}

// Mientras dura el retraso: cuenta atrás y botón desactivado.
static void refrescar_retraso(Form &f)
{
    if (!f.btn || ocupado_global()) return;
    int32_t quedan = (int32_t)(s_espera_hasta - millis());
    if (quedan > 0) {
        char d[24], t[200];
        duracion((uint32_t)quedan, d, sizeof(d));
        snprintf(t, sizeof(t), TXT(ESPERA_PARA_VOLVER_A_INTENTARLO), f.msg, f.msg[0] ? "\n" : "", d);
        lv_obj_set_style_text_color(f.estado, f.msg[0] ? f.color : C_AMBAR, 0);
        lv_label_set_text(f.estado, t);
        lv_obj_add_state(f.btn, LV_STATE_DISABLED);
        f.esperando = true;
    } else if (f.esperando) {
        f.esperando = false;
        lv_obj_clear_state(f.btn, LV_STATE_DISABLED);
        lv_obj_set_style_text_color(f.estado, f.color, 0);
        lv_label_set_text(f.estado, f.msg);
    }
}

// --- Sin microSD ----------------------------------------------------------------------------
static void sin_sd_reintentar_cb(lv_event_t *e)
{
    (void)e;
    storage_iniciar();
    ir_a_entrada();
}

static void crear_sin_sd()
{
    Pantalla &p = nueva_pantalla(P_SIN_SD, P_SIN_SD);
    cabecera_fija(p, ICO_SD, TXT(FALTA_LA_MICROSD), C_AMBAR);
    lv_obj_t *c = cuerpo(p, false);
    parrafo(c, T_NORMAL, C_TEXTO, TXT(LA_BOVEDA_VIVE_EN_LA_MICROSD_Y));
    parrafo(c, T_PEQ, C_TEXTO2, TXT(PON_LA_TARJETA_CON_EL_T_DECK));
    lv_obj_t *f = fila_botones(c);
    boton_texto(f, p.grp, TXT(REINTENTAR), sin_sd_reintentar_cb);
}

// --- Cabecera dañada ------------------------------------------------------------------------
static void cab_mal_reintentar_cb(lv_event_t *e)
{
    (void)e;
    ir_a_entrada();
}

static void de_cero_cb(lv_event_t *e)
{
    (void)e;
    // Se pide pulsar dos veces: borra /carpeta_segura entera (nada más de la tarjeta).
    if (millis() - s_de_cero_t > 5000 || !s_de_cero_t) {
        s_de_cero_t = millis();
        lv_label_set_text(lv_obj_get_child(s_cab_mal_btn, 0), TXT(SEGURO_PULSA_OTRA_VEZ));
        return;
    }
    s_de_cero_t = 0;
    s_raiz = P_ESPERA;
    espera(ICO_AVISO, C_ROJO, TXT(EMPEZAR_DE_CERO), TXT(BORRANDO_CARPETA_SEGURA_NADA_MAS));
    pedir(PED_DE_CERO);
}

static void al_mostrar_cab_mal()
{
    s_de_cero_t = 0;
    lv_label_set_text(lv_obj_get_child(s_cab_mal_btn, 0), TXT(EMPEZAR_DE_CERO_2));
}

static void crear_cab_mal()
{
    Pantalla &p = nueva_pantalla(P_CABECERA_MAL, P_CABECERA_MAL);
    cabecera_fija(p, ICO_AVISO, TXT(NO_SE_PUEDE_ABRIR_LA_BOVEDA), C_ROJO);
    lv_obj_t *c = cuerpo(p, false);
    parrafo(c, T_NORMAL, C_TEXTO,
            TXT(EN_CARPETA_SEGURA_FALTA_LA));
    parrafo(c, T_PEQ, C_TEXTO2,
            TXT(SI_TIENES_UNA_COPIA_DE_LA));
    lv_obj_t *f = fila_botones(c);
    boton_texto(f, p.grp, TXT(REINTENTAR), cab_mal_reintentar_cb);
    s_cab_mal_btn = boton_texto(f, p.grp, TXT(EMPEZAR_DE_CERO_2), de_cero_cb);
    p.al_mostrar = al_mostrar_cab_mal;
}

// --- (V8) Bóveda de una versión más nueva ---------------------------------------------------------
// Sin «Empezar de cero»: no está dañada, y ese botón lo borraría todo. Solo «Reintentar» (tras poner la copia).
static void crear_version_nueva()
{
    Pantalla &p = nueva_pantalla(P_VERSION_NUEVA, P_VERSION_NUEVA);
    cabecera_fija(p, ICO_AVISO, TXT(VN_TITULO), C_AMBAR);
    lv_obj_t *c = cuerpo(p, true);
    parrafo(c, T_NORMAL, C_TEXTO, TXT(VN_TEXTO));
    parrafo(c, T_NORMAL, C_TEXTO2, TXT(VN_QUE_HACER));
    lv_obj_t *f = fila_botones(c);
    boton_texto(f, p.grp, TXT(REINTENTAR), cab_mal_reintentar_cb);
}

// --- Espera ----------------------------------------------------------------------------------
static void crear_espera()
{
    Pantalla &p = nueva_pantalla(P_ESPERA, P_ESPERA);
    s_espera_tit = cabecera_fija(p, ICO_CANDADO, "", C_TURQUESA, &s_espera_ico);
    lv_obj_t *c = cuerpo(p, false);
    lv_obj_set_flex_align(c, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_top(c, 16, 0);
    s_espera_gira = ruedecita(c);
    lv_obj_set_size(s_espera_gira, 48, 48);
    lv_obj_clear_flag(s_espera_gira, LV_OBJ_FLAG_HIDDEN);
    s_espera_txt = parrafo(c, T_NORMAL, C_TEXTO, "");
    lv_obj_set_style_text_align(s_espera_txt, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_t *f = fila_botones(c);
    lv_obj_set_flex_align(f, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    s_espera_btn = boton_texto(f, p.grp, "", espera_btn_cb);
    lv_obj_add_flag(s_espera_btn, LV_OBJ_FLAG_HIDDEN);
}

// --- Primer arranque (V4): el idioma y el teclado del ordenador ----------------------------------------
// Solo sin bóveda y sin idioma elegido (ui_auth_entrada). El idioma elegido se pone al momento (se rehacen todas
// las pantallas en él), pero se guarda en la NVS al elegir el teclado del ordenador: si se apaga antes, la próxima
// vez se vuelve a preguntar. Después, la bienvenida del asistente.
static lv_obj_t *s_idi_btn[IDIOMA_N], *s_tec_btn[2];

// Un botón grande, a todo lo ancho.
static lv_obj_t *boton_ancho(lv_obj_t *c, lv_group_t *g, const char *txt, lv_event_cb_t cb, uintptr_t dato)
{
    lv_obj_t *f = lv_obj_create(c);
    lv_obj_remove_style_all(f);
    lv_obj_set_size(f, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_style_pad_all(f, 4, 0);   // sitio para el marco de foco
    lv_obj_clear_flag(f, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *b = boton_texto(f, g, txt, cb, (void *)dato);
    lv_obj_set_size(b, LV_PCT(100), alto_fila() + 10);
    return b;
}

static void idioma_inicial_cb(lv_event_t *e)
{
    Idioma i = (Idioma)(uintptr_t)lv_event_get_user_data(e);
    if (i == idioma_actual()) {
        mostrar(P_TECLADO_INICIAL);
        return;
    }
    idioma_poner(i);
    pedir_reconstruccion(P_TECLADO_INICIAL, -1);   // todas las pantallas, ya en el idioma elegido
}

static void al_mostrar_idioma_inicial() { lv_group_focus_obj(s_idi_btn[idioma_actual() == IDIOMA_EN ? 1 : 0]); }

static void crear_idioma_inicial()
{
    // Antes de elegir: los textos, en los dos idiomas a la vez; cada idioma, con su nombre en ese idioma.
    Pantalla &p = nueva_pantalla(P_IDIOMA_INICIAL, P_IDIOMA_INICIAL);
    cabecera_fija(p, ICO_CANDADO, TXT(IDIOMA_LANGUAGE), C_TURQUESA);
    lv_obj_t *c = cuerpo(p, false);
    parrafo(c, T_NORMAL, C_TEXTO, TXT(ELIGE_EL_IDIOMA_CHOOSE));
    s_idi_btn[0] = boton_ancho(c, p.grp, NO_T("Español"), idioma_inicial_cb, IDIOMA_ES);
    s_idi_btn[1] = boton_ancho(c, p.grp, NO_T("English"), idioma_inicial_cb, IDIOMA_EN);
    parrafo(c, T_PEQ, C_TEXTO2, TXT(SE_PUEDE_CAMBIAR_DESPUES_IDIOMA));
    p.al_mostrar = al_mostrar_idioma_inicial;
}

static void teclado_inicial_cb(lv_event_t *e)
{
    uint8_t dist = (uint8_t)(uintptr_t)lv_event_get_user_data(e);
    // Si la NVS fallase, se sigue igual: el idioma se volvería a preguntar en el próximo arranque y el teclado se
    // puede cambiar en Configuración → Teclado USB.
    ajustes_set_usb(dist, ajustes_usb_vel(), ajustes_usb_natural());
    ajustes_set_idioma(idioma_actual() == IDIOMA_EN ? AJ_IDIOMA_EN : AJ_IDIOMA_ES);
    s_raiz = P_BIENVENIDA;
    mostrar(P_BIENVENIDA);
}

// Marcado de entrada, el teclado que suele ir con el idioma elegido.
static void al_mostrar_teclado_inicial() { lv_group_focus_obj(s_tec_btn[idioma_actual() == IDIOMA_EN ? 1 : 0]); }

static void crear_teclado_inicial()
{
    Pantalla &p = nueva_pantalla(P_TECLADO_INICIAL, P_IDIOMA_INICIAL);   // Atrás: volver a elegir el idioma
    lv_obj_t *atras = cabecera(p, ICO_TECLADO, TXT(TECLADO_DEL_ORDENADOR), C_TURQUESA);
    lv_obj_t *c = cuerpo(p, false);
    parrafo(c, T_NORMAL, C_TEXTO, TXT(QUE_TECLADO_TIENE_TU_ORDENADOR));
    s_tec_btn[0] = boton_ancho(c, p.grp, TXT(TECLADO_ESPANOL_ESPANA), teclado_inicial_cb, DIST_ES);
    s_tec_btn[1] = boton_ancho(c, p.grp, TXT(TECLADO_INGLES_EE_UU), teclado_inicial_cb, DIST_US);
    parrafo(c, T_PEQ, C_TEXTO2, TXT(EL_T_DECK_PUEDE_ESCRIBIR_POR_USB));
    lv_group_add_obj(p.grp, atras);
    p.al_mostrar = al_mostrar_teclado_inicial;
}

// --- Asistente: bienvenida -------------------------------------------------------------------
static void vaciar_asistente()
{
    vaciar(F_PWD);
    vaciar(F_PREG);
    vaciar(F_COA);
    vaciar(F_CONF);
    cripto_borrar(&s_preg, sizeof(s_preg));
}

static void empezar_cb(lv_event_t *e)
{
    (void)e;
    s_flujo = FLUJO_ASISTENTE;
    s_minusculas = false;
    vaciar_asistente();
    estado(F_PWD, C_TEXTO2, "");
    mostrar(P_ASIS_CONTRASENA);
}

static void al_mostrar_bienvenida()
{
    // Si se vuelve aquí desde el asistente, lo escrito se borra.
    vaciar_asistente();
    auth_crear_borrar(&s_crear);
    lv_label_set_text(s_bien_msg, s_msg_bienvenida);
}

static void crear_bienvenida()
{
    Pantalla &p = nueva_pantalla(P_BIENVENIDA, P_BIENVENIDA);
    cabecera_fija(p, ICO_CANDADO, TXT(BOVEDA_NUEVA), C_TURQUESA);
    lv_obj_t *c = cuerpo(p, false);
    s_bien_msg = parrafo(c, T_NORMAL, C_AMBAR, "");
    parrafo(c, T_NORMAL, C_TEXTO, TXT(NO_HAY_NINGUNA_BOVEDA_EN_ESTA));
    parrafo(c, T_PEQ, C_TEXTO2,
            TXT(N_1_CONTRASENA_MAESTRA_2_PREGUNTAS));
    lv_obj_t *f = fila_botones(c);
    boton_texto(f, p.grp, TXT(EMPEZAR), empezar_cb);
    p.al_mostrar = al_mostrar_bienvenida;
}

// --- Asistente 1/4: contraseña ---------------------------------------------------------------
static void pwd_enviar()
{
    ErrorClave e = auth_validar_nueva(texto(F_PWD.campo[0]), texto(F_PWD.campo[1]));
    if (e != CLAVE_VALIDA) {
        estado(F_PWD, C_ROJO, texto_error_clave(e));
        return;
    }
    estado(F_PWD, C_TEXTO2, "");
    mostrar(P_ASIS_PREGUNTAS);
}

static void al_mostrar_pwd() { lv_group_focus_obj(F_PWD.campo[0]); }

static void crear_asis_pwd()
{
    Form &f = F_PWD;
    f = Form();
    Pantalla &p = nueva_pantalla(P_ASIS_CONTRASENA, P_BIENVENIDA);
    lv_obj_t *atras = cabecera(p, ICO_CANDADO, TXT(N_1_4_CONTRASENA), C_TURQUESA);
    lv_obj_t *c = cuerpo(p, true);
    parrafo(c, T_PEQ, C_TEXTO2,
            TXT(MINIMO_12_CARACTERES_LO_MAS));
    campo(f, c, p.grp, true, TXT(CONTRASENA_MAESTRA), AUTH_MAX_CONTRASENA);
    campo(f, c, p.grp, true, TXT(REPITELA), AUTH_MAX_CONTRASENA);
    pie(f, c, p.grp, TXT(SIGUIENTE), pwd_enviar);
    lv_group_add_obj(p.grp, atras);
    p.al_mostrar = al_mostrar_pwd;
}

// --- Asistente 2/4 (y reparar): preguntas ----------------------------------------------------
static void texto_minusculas()
{
    lv_label_set_text(lv_obj_get_child(s_preg_btn_min, 0),
                      s_minusculas ? TXT(MAYUSCULAS_DAN_IGUAL) : TXT(MAYUSCULAS_CUENTAN));
}

static void minusculas_cb(lv_event_t *e)
{
    (void)e;
    s_minusculas = !s_minusculas;
    texto_minusculas();
}

// Recoge las preguntas de los campos (respuestas ya normalizadas). false = falta algo.
static bool tomar_preguntas(DatosPreguntas *d)
{
    memset(d, 0, sizeof(*d));
    d->minusculas = s_minusculas;
    char t[160];
    for (uint8_t i = 0; i < CAB_MAX_PREGUNTAS; i++) {
        const char *q = texto(F_PREG.campo[2 * i]), *r = texto(F_PREG.campo[2 * i + 1]);
        bool hay_q = !solo_espacios(q), hay_r = !solo_espacios(r);
        if (!hay_q && !hay_r) {
            if (i == 0) {
                estado(F_PREG, C_ROJO, TXT(LA_PREGUNTA_1_ES_OBLIGATORIA_CON));
                cripto_borrar(d, sizeof(*d));
                return false;
            }
            continue;
        }
        if (!hay_q || !hay_r) {
            snprintf(t, sizeof(t), TXT(PREGUNTA_FALTA), i + 1, hay_q ? TXT(LA_RESPUESTA) : TXT(LA_PREGUNTA));
            estado(F_PREG, C_ROJO, t);
            cripto_borrar(d, sizeof(*d));
            return false;
        }
        // La pregunta sin espacios sobrantes (sin pasarla a minúsculas).
        if (!auth_normalizar_respuesta(q, false, d->texto[d->num], CAB_TXT_PREGUNTA)) {
            snprintf(t, sizeof(t), TXT(LA_PREGUNTA_ES_DEMASIADO_LARGA), i + 1);
            estado(F_PREG, C_ROJO, t);
            cripto_borrar(d, sizeof(*d));
            return false;
        }
        if (!auth_normalizar_respuesta(r, d->minusculas, d->respuesta[d->num], AUTH_RESP_MAX)) {
            snprintf(t, sizeof(t), TXT(LA_RESPUESTA_ES_DEMASIADO_LARGA), i + 1);
            estado(F_PREG, C_ROJO, t);
            cripto_borrar(d, sizeof(*d));
            return false;
        }
        d->num++;
    }
    return true;
}

static void preg_enviar()
{
    if (!tomar_preguntas(&s_preg)) return;
    estado(F_PREG, C_TEXTO2, "");
    if (s_flujo == FLUJO_RECUPERAR_REPARAR) mostrar(P_NUEVA_CONTRASENA);
    else mostrar(P_ASIS_COACCION);
}

static void al_mostrar_preg()
{
    bool asis = s_flujo == FLUJO_ASISTENTE;
    lv_label_set_text(F_PREG.titulo, asis ? TXT(N_2_4_PREGUNTAS) : TXT(PREGUNTAS_NUEVAS));
    lv_label_set_text(s_preg_intro,
                      asis ? TXT(NO_ABREN_LA_BOVEDA_SIRVEN_PARA)
                           : TXT(VUELVE_A_PONER_TUS_PREGUNTAS_DE));
    // En el asistente se vuelve a la contraseña; al reparar no hay paso anterior.
    pantalla(P_ASIS_PREGUNTAS).padre = asis ? P_ASIS_CONTRASENA : P_ASIS_PREGUNTAS;
    texto_minusculas();
    lv_group_focus_obj(F_PREG.campo[0]);
}

static void crear_asis_preg()
{
    Form &f = F_PREG;
    f = Form();
    Pantalla &p = nueva_pantalla(P_ASIS_PREGUNTAS, P_ASIS_CONTRASENA);
    lv_obj_t *atras = cabecera(p, ICO_PREGUNTA, "", C_TURQUESA, &f.titulo);
    lv_obj_t *c = cuerpo(p, true);
    s_preg_intro = parrafo(c, T_PEQ, C_TEXTO2, "");
    const char *NUM[3] = {TXT(PREGUNTA_1_OBLIGATORIA), TXT(PREGUNTA_2_OPCIONAL), TXT(PREGUNTA_3_OPCIONAL)};
    for (int i = 0; i < 3; i++) {
        parrafo(c, T_NORMAL, C_TURQUESA, NUM[i]);
        campo(f, c, p.grp, false, TXT(PREGUNTA), AUTH_MAX_PREGUNTA);
        campo(f, c, p.grp, false, TXT(RESPUESTA), AUTH_MAX_RESPUESTA);
    }
    parrafo(c, T_PEQ, C_TEXTO2, TXT(EN_LAS_RESPUESTAS_LEON_Y_LEON));
    lv_obj_t *fm = fila_botones(c);
    s_preg_btn_min = boton_texto(fm, p.grp, "", minusculas_cb);
    pie(f, c, p.grp, TXT(SIGUIENTE), preg_enviar);
    lv_group_add_obj(p.grp, atras);
    p.al_mostrar = al_mostrar_preg;
}

// --- Asistente 3/4 (y reparar): coacción ----------------------------------------------------
static void coa_enviar()
{
    const char *a = texto(F_COA.campo[0]), *b = texto(F_COA.campo[1]);
    bool hay = a[0] || b[0];
    if (hay) {
        ErrorClave e = auth_validar_nueva(a, b);
        if (e != CLAVE_VALIDA) {
            char t[160];
            snprintf(t, sizeof(t), TXT(CODIGO_DE_COACCION_2), texto_error_clave(e));
            estado(F_COA, C_ROJO, t);
            return;
        }
    }
    if (s_flujo == FLUJO_ASISTENTE) {
        const char *pwd = texto(F_PWD.campo[0]);
        if (hay && strcmp(pwd, a) == 0) {
            estado(F_COA, C_ROJO, TXT(EL_CODIGO_DE_COACCION_NO_PUEDE));
            return;
        }
        auth_crear_borrar(&s_crear);
        snprintf(s_crear.contrasena, sizeof(s_crear.contrasena), "%s", pwd);
        snprintf(s_crear.coaccion, sizeof(s_crear.coaccion), "%s", hay ? a : "");
        s_crear.preg = s_preg;
        s_crear.iteraciones = 0;   // calibrar: ~2,5 s en este T-Deck (4)
        vaciar_asistente();        // lo escrito ya está en s_crear: fuera de los campos
        estado(F_COA, C_TEXTO2, "");
        s_raiz = P_ESPERA;
        espera(ICO_CANDADO, C_TURQUESA, TXT(CREANDO_LA_BOVEDA), TXT(MIDIENDO_LA_VELOCIDAD_DE_ESTE_T));
        pedir(PED_CREAR);
        return;
    }
    // Reparar (tras entrar): preguntas y coacción nuevas con la DEK ya abierta.
    auth_actualizar_borrar(&s_actualizar);
    s_actualizar.con_coaccion = true;
    s_actualizar.con_preguntas = true;
    s_actualizar.preg = s_preg;
    snprintf(s_actualizar.coaccion, sizeof(s_actualizar.coaccion), "%s", hay ? a : "");
    memcpy(s_actualizar.dek, s_dek_pendiente, CLAVE_TAM);
    vaciar(F_COA);
    vaciar(F_PREG);
    estado(F_COA, C_TEXTO2, "");
    espera(ICO_CANDADO, C_TURQUESA, TXT(GUARDANDO), TXT(GUARDANDO_LAS_PREGUNTAS_Y_EL));
    pedir(PED_ACTUALIZAR);
}

static void al_mostrar_coa()
{
    bool asis = s_flujo == FLUJO_ASISTENTE;
    lv_label_set_text(F_COA.titulo, asis ? TXT(N_3_4_COACCION) : TXT(COACCION));
    lv_label_set_text(lv_obj_get_child(F_COA.btn, 0),
                      asis ? TXT(CREAR_LA_BOVEDA) : TXT(GUARDAR));
    lv_group_focus_obj(F_COA.campo[0]);
}

static void crear_asis_coa()
{
    Form &f = F_COA;
    f = Form();
    Pantalla &p = nueva_pantalla(P_ASIS_COACCION, P_ASIS_PREGUNTAS);
    lv_obj_t *atras = cabecera(p, ICO_AVISO, "", C_AMBAR, &f.titulo);
    lv_obj_t *c = cuerpo(p, true);
    s_coa_intro = parrafo(c, T_PEQ, C_TEXTO2,
            TXT(OPCIONAL_ES_UNA_CONTRASENA_FALSA));
    campo(f, c, p.grp, true, TXT(CODIGO_DE_COACCION_OPCIONAL), AUTH_MAX_CONTRASENA);
    campo(f, c, p.grp, true, TXT(REPITELO), AUTH_MAX_CONTRASENA);
    pie(f, c, p.grp, "", coa_enviar);
    lv_group_add_obj(p.grp, atras);
    p.al_mostrar = al_mostrar_coa;
}

// --- Asistente 4/4: código de recuperación ---------------------------------------------------
static void borrar_codigo_mostrado()
{
    if (!s_codigo_lbl) return;
    char *t = lv_label_get_text(s_codigo_lbl);
    if (t) cripto_borrar(t, strlen(t));
    lv_label_set_text(s_codigo_lbl, "");
}

static void al_mostrar_codigo()
{
    // "ABCDE-FGHIJ-KLMNO-PQRST-UVWXY" -> en 3 líneas, de dos en dos grupos.
    const char *k = s_crear.codigo;
    char t[40];
    if (strlen(k) != CODIGO_REC_TXT - 1) {
        lv_label_set_text(s_codigo_lbl, "?");
        return;
    }
    snprintf(t, sizeof(t), "%.11s\n%.11s\n%.5s", k, k + 12, k + 24);
    lv_label_set_text(s_codigo_lbl, t);
    cripto_borrar(t, sizeof(t));
}

static void ya_apuntado_cb(lv_event_t *e)
{
    (void)e;
    estado(F_CONF, C_TEXTO2, "");
    mostrar(P_ASIS_CONFIRMAR);
}

static void crear_asis_codigo()
{
    Pantalla &p = nueva_pantalla(P_ASIS_CODIGO, P_ASIS_CODIGO);
    cabecera_fija(p, ICO_LLAVE, TXT(N_4_4_CODIGO_DE_RECUPERACION), C_AMBAR);
    lv_obj_t *c = cuerpo(p, false);
    parrafo(c, T_PEQ, C_AMBAR,
            TXT(APUNTALO_AHORA_EN_PAPEL_LETRA_A));
    s_codigo_lbl = lv_label_create(c);
    lv_obj_set_style_text_font(s_codigo_lbl, &font_es_22, 0);
    lv_obj_set_style_text_color(s_codigo_lbl, C_TEXTO, 0);
    lv_obj_set_style_text_letter_space(s_codigo_lbl, 2, 0);
    lv_obj_set_style_text_line_space(s_codigo_lbl, 6, 0);
    lv_obj_set_style_pad_ver(s_codigo_lbl, 6, 0);
    lv_label_set_text(s_codigo_lbl, "");
    parrafo(c, T_PEQ, C_TEXTO2, TXT(SOLO_LETRAS_A_Z_Y_NUMEROS_DEL_2));
    lv_obj_t *f = fila_botones(c);
    boton_texto(f, p.grp, TXT(YA_LO_HE_APUNTADO), ya_apuntado_cb);
    p.al_mostrar = al_mostrar_codigo;
}

// --- Asistente: comprobar el código ----------------------------------------------------------
static void conf_enviar()
{
    if (ocupado_global()) return;
    char a[CODIGO_REC_NORM], b[CODIGO_REC_NORM];
    bool ok = codigo_rec_normalizar(texto(F_CONF.campo[0]), a) && codigo_rec_normalizar(s_crear.codigo, b) &&
              cripto_iguales(a, b, CODIGO_REC_NORM - 1);
    cripto_borrar(a, sizeof(a));
    cripto_borrar(b, sizeof(b));
    if (!ok) {
        estado(F_CONF, C_ROJO, TXT(NO_COINCIDE_REVISA_EL_PAPEL_CON));
        return;
    }
    vaciar(F_CONF);
    estado(F_CONF, C_TEXTO2, "");
    espera(ICO_CANDADO, C_TURQUESA, TXT(GUARDANDO_LA_BOVEDA), TXT(GUARDANDO_EN_LA_MICROSD));
    pedir(PED_GUARDAR_NUEVA);
}

static void al_mostrar_conf() { lv_group_focus_obj(F_CONF.campo[0]); }

static void crear_asis_conf()
{
    Form &f = F_CONF;
    f = Form();
    Pantalla &p = nueva_pantalla(P_ASIS_CONFIRMAR, P_ASIS_CODIGO);
    lv_obj_t *atras = cabecera(p, ICO_LLAVE, TXT(COMPRUEBA_EL_CODIGO), C_AMBAR);
    lv_obj_t *c = cuerpo(p, true);
    parrafo(c, T_PEQ, C_TEXTO2,
            TXT(ESCRIBELO_COPIANDOLO_DE_TU_PAPEL));
    campo(f, c, p.grp, false, TXT(CODIGO_DE_RECUPERACION), AUTH_CODIGO_MAX - 1);
    pie(f, c, p.grp, TXT(COMPROBAR), conf_enviar);
    lv_group_add_obj(p.grp, atras);
    p.al_mostrar = al_mostrar_conf;
}

// --- Login -------------------------------------------------------------------------------------
static void login_enviar()
{
    Form &f = F_LOGIN;
    const char *t = texto(f.campo[0]);
    if (ocupado_global() || esperando_retraso()) return;
    if (!t[0]) {
        estado(f, C_AMBAR, TXT(ESCRIBE_LA_CONTRASENA));
        return;
    }
    if (strlen(t) >= sizeof(s_entrar.entrada)) {
        estado(f, C_ROJO, TXT(DEMASIADO_LARGA));
        return;
    }
    // 5.2: el intento se cuenta y se guarda en la NVS ANTES de comprobarlo.
    if (!preparar_intento(f)) return;
    snprintf(s_entrar.entrada, sizeof(s_entrar.entrada), "%s", t);
    borrar_campo(f.campo[0]);
    s_entrar.vincular = s_vincular;
    ocupado(f, true);
    lv_obj_set_style_text_color(f.estado, C_TEXTO2, 0);
    lv_label_set_text(f.estado, TXT(COMPROBANDO));
    pedir(PED_ENTRAR);
}

static void olvidada_cb(lv_event_t *e)
{
    (void)e;
    if (ocupado_global()) return;
    estado(F_REC, C_TEXTO2, "");
    mostrar(P_RECUPERAR);
}

// La fila «Volver a Utilidades» / «Bloquear del todo» (V7): la última del cuerpo de la pantalla de la contraseña.
static lv_obj_t *fila_sb()
{
    lv_obj_t *scr = pantalla(P_LOGIN).scr;
    lv_obj_t *c = scr ? lv_obj_get_child(scr, 1) : nullptr;
    return c ? lv_obj_get_child(c, -1) : nullptr;
}

// (V8, 5.9) La fila «Grabar» / «Teclado y ratón»: la penúltima del cuerpo (justo antes de fila_sb).
static lv_obj_t *fila_rapida()
{
    lv_obj_t *scr = pantalla(P_LOGIN).scr;
    lv_obj_t *c = scr ? lv_obj_get_child(scr, 1) : nullptr;
    return c ? lv_obj_get_child(c, -2) : nullptr;
}

static void ver_fila(lv_obj_t *f, bool si)
{
    if (!f) return;
    // (cada botón también: el grupo de LVGL no salta los que tienen oculto solo el padre)
    for (int32_t i = -1; i < (int32_t)lv_obj_get_child_cnt(f); i++) {
        lv_obj_t *o = i < 0 ? f : lv_obj_get_child(f, i);
        if (si) lv_obj_clear_flag(o, LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
    }
}

static void ver_fila_sb(bool si) { ver_fila(fila_sb(), si); }

// (V8, 5.9) El acceso rápido sale solo si la bóveda tiene su clave pública y este T-Deck la tiene apuntada (la
// misma). En las de antes, después de entrar una vez con la V8.
bool ui_auth_rapida_disponible()
{
    const CabeceraClaves &c = auth_cabecera();
    uint8_t x[X25519_TAM];
    return s_raiz == P_LOGIN && cab_tiene_x25519(c) && ajustes_xpub(x) && cripto_iguales(x, c.x_pub, X25519_TAM);
}

static void rapida_grabar_cb(lv_event_t *)
{
    if (ocupado_global()) return;
    ui_grab_rapida_abrir();
}

static void rapida_tr_cb(lv_event_t *)
{
    if (ocupado_global()) return;
    ui_tr_abrir_desde_login();
}

static void sb_volver_cb(lv_event_t *e)
{
    (void)e;
    if ((s_sb & SB_CERRADA) && !ocupado_global()) mostrar(P_UTILIDADES);
}

static void sb_bloquear_cb(lv_event_t *e)
{
    (void)e;
    if (!(s_sb & SB_CERRADA) || ocupado_global()) return;
    sb_del_todo();
    snprintf(s_msg_login, sizeof(s_msg_login), "%s", TXT(SB_BLOQUEADA_DEL_TODO));
    mostrar(P_LOGIN);
    ver_fila_sb(false);
    estado(F_LOGIN, C_AMBAR, s_msg_login);
    lv_group_focus_obj(F_LOGIN.campo[0]);
}

static void al_mostrar_login()
{
    Form &f = F_LOGIN;
    ver_fila_sb((s_sb & SB_CERRADA) != 0);
    ver_fila(fila_rapida(), ui_auth_rapida_disponible());
    if (!ocupado_global()) {
        ocupado(f, false);
        uint16_t fallos = auth_contadores().fallos;
        if (s_sb & SB_CERRADA) {
            char t[200];
            snprintf(t, sizeof(t), "%s%s%s", s_msg_login, s_msg_login[0] ? "\n" : "", TXT(SB_LOGIN_CERRADA));
            estado(f, C_AMBAR, t);
        } else if (s_msg_login[0]) {
            estado(f, C_AMBAR, s_msg_login);
        } else if (fallos) {
            char t[80];
            snprintf(t, sizeof(t), TXT(FALLOS_SEGUIDOS_DE), (unsigned)fallos, (unsigned)auth_config().limite_fallos);
            estado(f, C_AMBAR, t);
        } else {
            estado(f, C_TEXTO2, "");
        }
    }
    f.esperando = false;
    refrescar_retraso(f);
    lv_group_focus_obj(f.campo[0]);
}

static void al_ocultar_login() { borrar_campo(F_LOGIN.campo[0]); }

static void crear_login()
{
    Form &f = F_LOGIN;
    f = Form();
    Pantalla &p = nueva_pantalla(P_LOGIN, P_LOGIN);
    cabecera_fija(p, ICO_CANDADO, NO_T("Bóveda"), C_TURQUESA);
    lv_obj_t *c = cuerpo(p, true);
    campo(f, c, p.grp, true, TXT(CONTRASENA_MAESTRA), AUTH_MAX_CONTRASENA);
    pie(f, c, p.grp, TXT(ENTRAR), login_enviar);
    lv_obj_t *fo = fila_botones(c);
    boton_texto(fo, p.grp, TXT(HE_OLVIDADO_LA_CONTRASENA), olvidada_cb);
    // (V8, 5.9) Sin escribir la contraseña: solo estos dos (ui_auth_rapida_disponible). Penúltima fila (fila_rapida).
    lv_obj_t *fr = fila_botones(c);
    boton_texto(fr, p.grp, TXT(GRABAR), rapida_grabar_cb);
    boton_texto(fr, p.grp, TXT(TECLADO_Y_RATON), rapida_tr_cb);
    ver_fila(fr, false);
    // (V7) Solo con la bóveda cerrada por detrás; tiene que ser lo último del cuerpo (fila_sb).
    lv_obj_t *fs = fila_botones(c);
    boton_texto(fs, p.grp, TXT(SB_VOLVER_A_UTILIDADES), sb_volver_cb);
    boton_texto(fs, p.grp, TXT(SB_BLOQUEAR_DEL_TODO_BOTON), sb_bloquear_cb);
    ver_fila_sb(false);
    p.al_mostrar = al_mostrar_login;
    p.al_ocultar = al_ocultar_login;
}

// --- Recuperar con el código en papel ----------------------------------------------------------
static void rec_enviar()
{
    Form &f = F_REC;
    const char *t = texto(f.campo[0]);
    if (ocupado_global() || esperando_retraso()) return;
    // Un código con otra forma no cuenta como intento: no se comprueba nada.
    char norm[CODIGO_REC_NORM];
    bool forma = codigo_rec_normalizar(t, norm);
    cripto_borrar(norm, sizeof(norm));
    if (!forma || strlen(t) >= sizeof(s_recuperar.codigo)) {
        estado(f, C_AMBAR, TXT(EL_CODIGO_TIENE_25_LETRAS_Y));
        return;
    }
    if (!preparar_intento(f)) return;   // 5.2: cuenta como intento (también el código)
    snprintf(s_recuperar.codigo, sizeof(s_recuperar.codigo), "%s", t);
    borrar_campo(f.campo[0]);
    ocupado(f, true);
    lv_obj_set_style_text_color(f.estado, C_TEXTO2, 0);
    lv_label_set_text(f.estado, TXT(COMPROBANDO));
    pedir(PED_RECUPERAR);
}

static void al_mostrar_rec()
{
    // El botón se reactiva aquí (pudo quedar desactivado por una espera anterior) y, si
    // aún hay que esperar, refrescar_retraso lo vuelve a desactivar.
    if (!ocupado_global()) ocupado(F_REC, false);
    F_REC.esperando = false;
    refrescar_retraso(F_REC);
    lv_group_focus_obj(F_REC.campo[0]);
}

static void al_ocultar_rec() { borrar_campo(F_REC.campo[0]); }

static void crear_recuperar()
{
    Form &f = F_REC;
    f = Form();
    Pantalla &p = nueva_pantalla(P_RECUPERAR, P_LOGIN);
    lv_obj_t *atras = cabecera(p, ICO_LLAVE, TXT(RECUPERAR), C_AMBAR);
    lv_obj_t *c = cuerpo(p, true);
    parrafo(c, T_PEQ, C_TEXTO2,
            TXT(EL_CODIGO_DE_25_LETRAS_Y_NUMEROS));
    campo(f, c, p.grp, false, TXT(CODIGO_DE_RECUPERACION), AUTH_CODIGO_MAX - 1);
    pie(f, c, p.grp, TXT(COMPROBAR), rec_enviar);
    lv_group_add_obj(p.grp, atras);
    p.al_mostrar = al_mostrar_rec;
    p.al_ocultar = al_ocultar_rec;
}

// --- Contraseña nueva (tras el código de recuperación) ----------------------------------------
static void nueva_enviar()
{
    Form &f = F_NUEVA;
    if (ocupado_global() || !s_hay_dek_pendiente) return;
    const char *a = texto(f.campo[0]), *b = texto(f.campo[1]), *c = texto(f.campo[2]), *d = texto(f.campo[3]);
    ErrorClave e = auth_validar_nueva(a, b);
    if (e != CLAVE_VALIDA) {
        estado(f, C_ROJO, texto_error_clave(e));
        return;
    }
    bool hay = c[0] || d[0];
    if (hay) {
        e = auth_validar_nueva(c, d);
        if (e != CLAVE_VALIDA) {
            char t[160];
            snprintf(t, sizeof(t), TXT(CODIGO_DE_COACCION_2), texto_error_clave(e));
            estado(f, C_ROJO, t);
            return;
        }
        if (strcmp(a, c) == 0) {
            estado(f, C_ROJO, TXT(EL_CODIGO_DE_COACCION_NO_PUEDE_2));
            return;
        }
    }
    auth_actualizar_borrar(&s_actualizar);
    s_actualizar.con_contrasena = true;
    s_actualizar.con_coaccion = true;   // 5.5: al cambiar la contraseña se pide de nuevo
    s_actualizar.con_preguntas = (s_flujo == FLUJO_RECUPERAR_REPARAR);
    if (s_actualizar.con_preguntas) s_actualizar.preg = s_preg;
    snprintf(s_actualizar.contrasena, sizeof(s_actualizar.contrasena), "%s", a);
    snprintf(s_actualizar.coaccion, sizeof(s_actualizar.coaccion), "%s", hay ? c : "");
    memcpy(s_actualizar.dek, s_dek_pendiente, CLAVE_TAM);
    vaciar(f);
    vaciar(F_PREG);
    estado(f, C_TEXTO2, "");
    espera(ICO_CANDADO, C_TURQUESA, TXT(GUARDANDO), TXT(GUARDANDO_LA_CONTRASENA_NUEVA));
    pedir(PED_ACTUALIZAR);
}

static void al_mostrar_nueva() { lv_group_focus_obj(F_NUEVA.campo[0]); }

static void crear_nueva()
{
    Form &f = F_NUEVA;
    f = Form();
    Pantalla &p = nueva_pantalla(P_NUEVA_CONTRASENA, P_NUEVA_CONTRASENA);
    cabecera_fija(p, ICO_CANDADO, TXT(CONTRASENA_NUEVA), C_TURQUESA);
    lv_obj_t *c = cuerpo(p, true);
    parrafo(c, T_PEQ, C_VERDE, TXT(CODIGO_CORRECTO_PON_UNA));
    parrafo(c, T_PEQ, C_AMBAR, TXT(ANTES_AVISO_RECUPERAR));   // (7.1: la copia de antes lleva la contraseña de antes)
    campo(f, c, p.grp, true, TXT(CONTRASENA_NUEVA), AUTH_MAX_CONTRASENA);
    campo(f, c, p.grp, true, TXT(REPITELA), AUTH_MAX_CONTRASENA);
    parrafo(c, T_PEQ, C_TEXTO2,
            TXT(CODIGO_DE_COACCION_AL_CAMBIAR_LA));
    campo(f, c, p.grp, true, TXT(CODIGO_DE_COACCION_OPCIONAL), AUTH_MAX_CONTRASENA);
    campo(f, c, p.grp, true, TXT(REPITELO), AUTH_MAX_CONTRASENA);
    pie(f, c, p.grp, TXT(GUARDAR), nueva_enviar);
    p.al_mostrar = al_mostrar_nueva;
}

// --- Pregunta de autodestrucción (5.4) ----------------------------------------------------------
static void pregunta_enviar()
{
    Form &f = F_PREGUNTA;
    const char *t = texto(f.campo[0]);
    if (ocupado_global()) return;
    if (solo_espacios(t)) {
        estado(f, C_AMBAR, TXT(ESCRIBE_LA_RESPUESTA));
        return;
    }
    if (strlen(t) >= sizeof(s_pregunta.respuesta)) {
        estado(f, C_ROJO, TXT(DEMASIADO_LARGA));
        return;
    }
    uint8_t i = auth_pregunta_control();
    // Como con la contraseña: el intento se guarda ANTES de comprobarlo.
    if (!auth_contar_intento_pregunta()) {
        registro_error_grave(TXT(NO_SE_PUDO_GUARDAR_EL_CONTADOR_4), err_ultimo());
        estado(f, C_ROJO, TXT(NO_SE_PUDO_GUARDAR_EL_CONTADOR_3));
        return;
    }
    s_pregunta.indice = i;
    snprintf(s_pregunta.respuesta, sizeof(s_pregunta.respuesta), "%s", t);
    borrar_campo(f.campo[0]);
    ocupado(f, true);
    lv_obj_set_style_text_color(f.estado, C_TEXTO2, 0);
    lv_label_set_text(f.estado, TXT(COMPROBANDO));
    pedir(PED_PREGUNTA);
}

static void al_mostrar_pregunta()
{
    Form &f = F_PREGUNTA;
    uint8_t i = auth_pregunta_control();
    if (i == 0xFF) {
        // Una cabecera sin preguntas solo puede ser una cabecera manipulada: no hay nada
        // que preguntar, así que se aplica 5.4 como con una respuesta incorrecta.
        autodestruir(TXT(LA_CABECERA_NO_TIENE_PREGUNTAS));
        return;
    }
    poner_texto_externo(s_pregunta_txt, auth_cabecera().pregunta[i].texto);
    uint8_t q = auth_intentos_pregunta_quedan();
    char t[64];
    if (q > 1) snprintf(t, sizeof(t), TXT(TE_QUEDAN_INTENTOS), q);
    else snprintf(t, sizeof(t), TXT(SOLO_TIENES_1_INTENTO));
    lv_label_set_text(s_pregunta_quedan, t);
    if (!ocupado_global()) {
        ocupado(f, false);
        estado(f, C_TEXTO2, "");
    }
    lv_group_focus_obj(f.campo[0]);
}

static void al_ocultar_pregunta() { borrar_campo(F_PREGUNTA.campo[0]); }

static void crear_pregunta()
{
    Form &f = F_PREGUNTA;
    f = Form();
    Pantalla &p = nueva_pantalla(P_PREGUNTA, P_PREGUNTA);
    cabecera_fija(p, ICO_AVISO, TXT(DEMASIADOS_INTENTOS), C_ROJO);
    lv_obj_t *c = cuerpo(p, true);
    parrafo(c, T_PEQ, C_ROJO, TXT(LIMITE_DE_INTENTOS_SUPERADO_SI));
    s_pregunta_quedan = parrafo(c, T_PEQ, C_AMBAR, "");
    s_pregunta_txt = parrafo(c, T_NORMAL, C_TEXTO, "");
    campo(f, c, p.grp, true, TXT(RESPUESTA), AUTH_MAX_RESPUESTA);
    pie(f, c, p.grp, TXT(RESPONDER), pregunta_enviar);
    p.al_mostrar = al_mostrar_pregunta;
    p.al_ocultar = al_ocultar_pregunta;
}

// --- Vinculación a este T-Deck (5.6) --------------------------------------------------------------
static void vinc_enviar()
{
    Form &f = F_VINC;
    const char *t = texto(f.campo[0]);
    if (ocupado_global() || esperando_retraso()) return;
    if (solo_espacios(t)) {
        estado(f, C_AMBAR, TXT(ESCRIBE_LA_RESPUESTA));
        return;
    }
    if (strlen(t) >= sizeof(s_pregunta.respuesta)) {
        estado(f, C_ROJO, TXT(DEMASIADO_LARGA));
        return;
    }
    uint8_t i = auth_pregunta_control();
    if (i == 0xFF) return;
    if (!preparar_intento(f)) return;   // los fallos con preguntas también cuentan (5.2)
    s_pregunta.indice = i;
    snprintf(s_pregunta.respuesta, sizeof(s_pregunta.respuesta), "%s", t);
    borrar_campo(f.campo[0]);
    ocupado(f, true);
    lv_obj_set_style_text_color(f.estado, C_TEXTO2, 0);
    lv_label_set_text(f.estado, TXT(COMPROBANDO));
    pedir(PED_VINCULAR);
}

static void al_mostrar_vinc()
{
    Form &f = F_VINC;
    uint8_t i = auth_pregunta_control();
    if (i == 0xFF) {
        lv_label_set_text(s_vinc_txt, TXT(ESTA_BOVEDA_NO_TIENE_PREGUNTAS));
        estado(f, C_ROJO, TXT(NO_SE_PUEDE_VINCULAR_A_ESTE_T));
        lv_obj_add_state(f.btn, LV_STATE_DISABLED);
        return;
    }
    poner_texto_externo(s_vinc_txt, auth_cabecera().pregunta[i].texto);
    if (!ocupado_global()) ocupado(f, false);
    f.esperando = false;
    refrescar_retraso(f);
    lv_group_focus_obj(f.campo[0]);
}

static void al_ocultar_vinc() { borrar_campo(F_VINC.campo[0]); }

static void crear_vincular()
{
    Form &f = F_VINC;
    f = Form();
    Pantalla &p = nueva_pantalla(P_VINCULAR, P_VINCULAR);
    cabecera_fija(p, ICO_AVISO, TXT(OTRO_T_DECK), C_AMBAR);
    lv_obj_t *c = cuerpo(p, true);
    parrafo(c, T_PEQ, C_AMBAR,
            TXT(ESTA_BOVEDA_ES_DE_OTRO_T_DECK));
    s_vinc_txt = parrafo(c, T_NORMAL, C_TEXTO, "");
    campo(f, c, p.grp, true, TXT(RESPUESTA), AUTH_MAX_RESPUESTA);
    pie(f, c, p.grp, TXT(RESPONDER), vinc_enviar);
    p.al_mostrar = al_mostrar_vinc;
    p.al_ocultar = al_ocultar_vinc;
}

// --- Aviso: la cabecera no cuadra -------------------------------------------------------------------
static void reparar_cb(lv_event_t *e)
{
    (void)e;
    s_minusculas = (auth_cabecera().opciones & CAB_OPC_MINUSCULAS) != 0;
    vaciar(F_PREG);
    vaciar(F_COA);
    estado(F_PREG, C_TEXTO2, "");
    mostrar(P_ASIS_PREGUNTAS);
}

static void crear_reparar()
{
    Pantalla &p = nueva_pantalla(P_REPARAR, P_REPARAR);
    cabecera_fija(p, ICO_AVISO, TXT(AVISO_DE_SEGURIDAD), C_AMBAR);
    lv_obj_t *c = cuerpo(p, false);
    parrafo(c, T_NORMAL, C_AMBAR,
            TXT(LA_CABECERA_DE_CLAVES_NO_CUADRA));
    parrafo(c, T_PEQ, C_TEXTO2,
            TXT(TU_CONTRASENA_O_TU_CODIGO_ES));
    lv_obj_t *f = fila_botones(c);
    boton_texto(f, p.grp, TXT(CONTINUAR), reparar_cb);
}

// --- Reintentos desde la pantalla de espera ---------------------------------------------------------
static void reintentar_crear()
{
    espera(ICO_CANDADO, C_TURQUESA, TXT(CREANDO_LA_BOVEDA), TXT(MIDIENDO_LA_VELOCIDAD_DE_ESTE_T));
    pedir(PED_CREAR);
}

static void reintentar_guardar()
{
    espera(ICO_CANDADO, C_TURQUESA, TXT(GUARDANDO_LA_BOVEDA), TXT(GUARDANDO_EN_LA_MICROSD));
    pedir(PED_GUARDAR_NUEVA);
}

static void reintentar_actualizar()
{
    espera(ICO_CANDADO, C_TURQUESA, TXT(GUARDANDO), TXT(GUARDANDO_EN_LA_MICROSD));
    pedir(PED_ACTUALIZAR);
}

static void reintentar_autodestruir() { autodestruir(TXT(BORRANDO_LA_BOVEDA_2)); }

// --- Trabajos terminados ---------------------------------------------------------------------------
static void terminado(Pedido p)
{
    switch (p) {
    case PED_CREAR:
        if (s_crear.ok) {
            s_raiz = P_ASIS_CODIGO;
            mostrar(P_ASIS_CODIGO);
        } else {
            espera_error(TXT(NO_SE_PUDO_CREAR_LA_BOVEDA_FALLO), TXT(VOLVER_A_INTENTAR),
                         reintentar_crear);
        }
        break;

    case PED_GUARDAR_NUEVA:
        if (s_crear.ok) {
            uint8_t dek[CLAVE_TAM];
            memcpy(dek, s_crear.dek, CLAVE_TAM);
            borrar_codigo_mostrado();
            auth_crear_borrar(&s_crear);
            auth_reiniciar_contadores();
            s_msg_bienvenida[0] = 0;
            entrar(dek);
            cripto_borrar(dek, sizeof(dek));
        } else if (s_crear.ya_habia) {
            borrar_codigo_mostrado();
            auth_crear_borrar(&s_crear);
            espera_error(TXT(YA_HAY_UNA_BOVEDA_EN_ESTA), TXT(CONTINUAR_2),
                         ir_a_entrada);
        } else {
            espera_error(TXT(NO_SE_PUDO_GUARDAR_EN_LA_MICROSD_4), TXT(VOLVER_A_INTENTAR), reintentar_guardar);
        }
        break;

    case PED_ENTRAR:
        ocupado(F_LOGIN, false);
        if (s_entrar.res == CLAVE_OK) {
            // Contador a 0 (5.2). También tras la coacción: que no se note nada.
            auth_intento_correcto();
            s_vincular = false;
            if (!s_entrar.coaccion && !s_entrar.cabecera_ok) {
                dek_pendiente(s_entrar.dek);
                s_flujo = FLUJO_REPARAR;
                s_raiz = P_REPARAR;
                mostrar(P_REPARAR);
            } else {
                if (s_entrar.coaccion || auth_hay_apartado()) s_apartado_pendiente = true;
                bool antes_mal = s_entrar.antes == ANTES_FALLO;
                entrar(s_entrar.dek);
                // (V9, 7.1) Sin la copia de antes no se convierte la cabecera (se intentará otra vez al entrar).
                if (antes_mal) {
                    registro_error_grave(TXT(ANTES_E_COPIAR_AVISO), err_ultimo());
                    ui_nota(TXT(ANTES_E_COPIAR_AVISO));
                }
            }
        } else {
            fallo_intento(F_LOGIN, TXT(CONTRASENA_INCORRECTA));
        }
        cripto_borrar(&s_entrar, sizeof(s_entrar));
        break;

    case PED_RECUPERAR:
        ocupado(F_REC, false);
        if (s_recuperar.ok) {
            auth_intento_correcto();
            dek_pendiente(s_recuperar.dek);
            s_flujo = s_recuperar.cabecera_ok ? FLUJO_RECUPERAR : FLUJO_RECUPERAR_REPARAR;
            s_raiz = s_recuperar.cabecera_ok ? P_NUEVA_CONTRASENA : P_REPARAR;
            vaciar(F_NUEVA);
            estado(F_NUEVA, C_TEXTO2, "");
            mostrar(s_raiz);
        } else {
            fallo_intento(F_REC, TXT(CODIGO_INCORRECTO));
        }
        cripto_borrar(&s_recuperar, sizeof(s_recuperar));
        break;

    case PED_PREGUNTA:
        ocupado(F_PREGUNTA, false);
        if (s_pregunta.ok) {
            // 5.4: correcta -> contador a 0 y vuelta al login.
            auth_reiniciar_contadores();
            s_espera_hasta = 0;
            snprintf(s_msg_login, sizeof(s_msg_login), TXT(RESPUESTA_CORRECTA_PUEDES_VOLVER));
            s_raiz = (auth_mac_coincide() || s_vincular) ? P_LOGIN : P_VINCULAR;
            mostrar(s_raiz);
        } else if (auth_pregunta_agotada()) {
            autodestruir(TXT(RESPUESTA_INCORRECTA_BORRANDO_LA));
        } else {
            char t[96];
            snprintf(t, sizeof(t), TXT(RESPUESTA_INCORRECTA_TE_QUEDAN), auth_intentos_pregunta_quedan());
            estado(F_PREGUNTA, C_ROJO, t);
        }
        cripto_borrar(&s_pregunta, sizeof(s_pregunta));
        break;

    case PED_VINCULAR:
        ocupado(F_VINC, false);
        if (s_pregunta.ok) {
            auth_deshacer_intento();   // la respuesta era buena: ese intento no cuenta
            s_vincular = true;
            snprintf(s_msg_login, sizeof(s_msg_login), TXT(RESPUESTA_CORRECTA_AL_ENTRAR_LA));
            s_raiz = P_LOGIN;
            mostrar(P_LOGIN);
        } else {
            fallo_intento(F_VINC, TXT(RESPUESTA_INCORRECTA));
        }
        cripto_borrar(&s_pregunta, sizeof(s_pregunta));
        break;

    case PED_ACTUALIZAR:
        if (s_actualizar.ok) {
            uint8_t dek[CLAVE_TAM];
            memcpy(dek, s_actualizar.dek, CLAVE_TAM);
            auth_actualizar_borrar(&s_actualizar);
            cripto_borrar(&s_preg, sizeof(s_preg));
            entrar(dek);
            cripto_borrar(dek, sizeof(dek));
        } else if (s_actualizar.coaccion_es_clave) {
            // Solo puede pasar al reparar: el código de coacción escrito abre la bóveda.
            auth_actualizar_borrar(&s_actualizar);
            estado(F_COA, C_ROJO, TXT(ESE_CODIGO_ABRE_LA_BOVEDA_ES_TU));
            mostrar(P_ASIS_COACCION);
        } else {
            espera_error(TXT(NO_SE_PUDO_GUARDAR_EN_LA_MICROSD_4), TXT(VOLVER_A_INTENTAR), reintentar_actualizar);
        }
        break;

    case PED_AUTODESTRUIR:
        if (!s_borrar.ok) {
            // Sin terminar (¿falta la tarjeta?): el borrado sigue pendiente, también tras reiniciar.
            espera_error(TXT(NO_SE_PUDO_TERMINAR_EL_BORRADO), TXT(REINTENTAR_2), reintentar_autodestruir);
            break;
        }
        auth_reiniciar_contadores();
        auth_cerrar_sesion();
        soltar_dek_pendiente();
        snprintf(s_msg_bienvenida, sizeof(s_msg_bienvenida), TXT(LA_BOVEDA_ANTERIOR_SE_HA_BORRADO));
        s_raiz = P_BIENVENIDA;
        mostrar(P_BIENVENIDA);
        break;

    case PED_DE_CERO:
        if (!s_borrar.ok) {
            espera_error(TXT(NO_SE_PUDO_BORRAR_CARPETA_SEGURA), TXT(VOLVER), ir_a_entrada);
            break;
        }
        auth_reiniciar_contadores();
        snprintf(s_msg_bienvenida, sizeof(s_msg_bienvenida), TXT(CARPETA_SEGURA_SE_HA_BORRADO));
        s_raiz = P_BIENVENIDA;
        mostrar(P_BIENVENIDA);
        break;

    default:
        break;
    }
}

static TrabajoCripto funcion(Pedido p, void **arg)
{
    switch (p) {
    case PED_CREAR: *arg = &s_crear; return auth_trabajo_crear;
    case PED_GUARDAR_NUEVA: *arg = &s_crear; return auth_trabajo_guardar_nueva;
    case PED_ENTRAR: *arg = &s_entrar; return auth_trabajo_entrar;
    case PED_RECUPERAR: *arg = &s_recuperar; return auth_trabajo_recuperar;
    case PED_PREGUNTA:
    case PED_VINCULAR: *arg = &s_pregunta; return auth_trabajo_pregunta;
    case PED_ACTUALIZAR:
        s_actualizar.con_xpub = ajustes_xpub(s_actualizar.xpub);   // (V8) por si hay que reparar la pública
        *arg = &s_actualizar;
        return auth_trabajo_actualizar;
    case PED_AUTODESTRUIR:
    case PED_DE_CERO: *arg = &s_borrar; return auth_trabajo_autodestruir;
    case PED_BORRAR_APARTADO: *arg = &s_borrar; return auth_trabajo_borrar_apartado;
    default: return nullptr;
    }
}

// --- Lo que ve ui.cpp ---------------------------------------------------------------------------------
bool pantalla_publica(PantallaId id)
{
    // (V8, 5.9) Y el acceso rápido desde la pantalla de la contraseña: la grabación rápida y «Teclado y ratón»
    // (este, solo si se abrió desde allí).
    return id == P_ARRANQUE || (id >= P_SIN_SD && id <= P_REPARAR) || id == P_IDIOMA_INICIAL ||
           id == P_TECLADO_INICIAL || id == P_GRAB_RAPIDA || id == P_VERSION_NUEVA ||
           (id == P_UT_TR && ui_tr_desde_login());
}

PantallaId ui_auth_raiz() { return s_raiz; }

PantallaId ui_auth_entrada()
{
    if (auth_sesion_abierta()) return P_INICIO;
    s_vincular = false;
    EstadoArranque a = auth_arranque(storage_sd_lista());
    // Con una bóveda ya hecha (de antes de la V4) y sin idioma elegido: español, sin preguntar.
    if (a != ARR_SIN_SD && a != ARR_SIN_BOVEDA && ajustes_idioma() == AJ_IDIOMA_SIN_ELEGIR)
        ajustes_set_idioma(AJ_IDIOMA_ES);
    switch (a) {
    case ARR_SIN_SD: s_raiz = P_SIN_SD; break;
    case ARR_BORRADO_PENDIENTE:
        autodestruir(TXT(SE_FALLO_LA_PREGUNTA_DE));
        break;
    case ARR_SIN_BOVEDA:
        // La primera vez (V4): antes del asistente, el idioma y el teclado del ordenador.
        s_raiz = ajustes_idioma() == AJ_IDIOMA_SIN_ELEGIR ? P_IDIOMA_INICIAL : P_BIENVENIDA;
        break;
    case ARR_CABECERA_MAL: s_raiz = P_CABECERA_MAL; break;
    case ARR_VERSION_NUEVA: s_raiz = P_VERSION_NUEVA; break;
    case ARR_PREGUNTA: s_raiz = P_PREGUNTA; break;
    case ARR_VINCULAR:
        s_raiz = P_VINCULAR;
        armar_retraso();   // tras un reinicio, el retraso se aplica entero (5.2)
        break;
    case ARR_LOGIN:
        s_raiz = P_LOGIN;
        armar_retraso();
        break;
    }
    return s_raiz;
}

// El bloqueo de verdad: se hace en ui_auth_loop cuando no queda nada a medias.
static void bloquear_ya()
{
    // «Utilidades sin bloqueo» (V7): el automático, con la opción encendida y en Utilidades, cierra por detrás.
    PantallaId actual = pantalla_actual();
    bool detras = sb_cerrar_por_detras((s_sb & SB_POR_TIEMPO) != 0, ui_bd_util_libre(), actual) &&
                  !auth_limite_superado();
    s_sb &= (uint8_t)~SB_POR_TIEMPO;
    if (detras) ui_util_al_cerrar_detras();   // (antes de cerrar: aparta la contraseña del Generador, oculta)
    ui_transferir_cerrar(); // Transferir (Fase 7): ya apagado; lo suyo, fuera de la RAM
    ui_ajustes_cerrar();    // Configuración (Fase 6): el Wi-Fi se apaga y lo de sus pantallas, fuera
    ui_bd_cerrar();         // notas y contraseñas fuera de la RAM
    auth_cerrar_sesion();   // 5.7: la DEK fuera de la RAM
    soltar_dek_pendiente();
    auth_actualizar_borrar(&s_actualizar);
    cripto_borrar(&s_preg, sizeof(s_preg));
    snprintf(s_msg_login, sizeof(s_msg_login), "%s", s_bloqueo_motivo);
    if (detras) {
        // Cerrada por detrás: lo mismo que al bloquear (la DEK y los datos fuera, todas las pantallas rehechas), pero
        // se sigue en Utilidades. Lo que pida la contraseña lleva a la pantalla de siempre.
        s_sb |= SB_CERRADA;
        s_sb_volver = P_INICIO;
        s_raiz = P_LOGIN;
        armar_retraso();
        // (V8, 5.7) Si estaba grabando, sigue: a la grabación rápida, con «Grabando» y «Parar».
        pedir_reconstruccion(ui_grab_sigue_grabando() ? P_GRAB_RAPIDA : sb_destino_al_cerrar(actual), -1);
        return;
    }
    sb_del_todo();
    // Si se pasó el límite de fallos (al volver a escribir la contraseña en Configuración →
    // Seguridad), toca la pregunta de seguridad (5.4); si no, el login con su retraso (5.2).
    if (auth_limite_superado()) {
        s_raiz = P_PREGUNTA;
    } else {
        s_raiz = P_LOGIN;
        armar_retraso();
    }
    // Rehacer todas las pantallas: no queda nada escrito ni nada de la bóveda a la vista. (V8, 5.7) Si estaba
    // grabando, la grabación sigue (con la clave pública): a la grabación rápida, con «Grabando» y «Parar».
    pedir_reconstruccion(ui_grab_sigue_grabando() && s_raiz == P_LOGIN ? P_GRAB_RAPIDA : s_raiz, -1);
}

bool ui_auth_bloqueo_pendiente() { return s_bloqueo_pedido; }

// --- «Utilidades sin bloqueo» (V7) ----------------------------------------------------------------------------
bool ui_auth_cerrada_detras() { return (s_sb & (SB_CERRADA | SB_PRUEBA)) != 0; }
bool ui_auth_simulando_cerrada() { return (s_sb & SB_PRUEBA) != 0; }
void ui_auth_prueba_cerrada(bool si)
{
    if (si) s_sb |= SB_PRUEBA;
    else s_sb &= (uint8_t)~SB_PRUEBA;
}

void ui_auth_pedir_contrasena(PantallaId querida)
{
    if (!(s_sb & SB_CERRADA) || auth_sesion_abierta()) return;
    s_sb_volver = sb_volver_tras_clave(querida);
    s_raiz = P_LOGIN;
    mostrar(P_LOGIN);
}

bool ui_auth_prueba_login(bool cerrada, bool *ver_volver, bool *ver_bloquear)
{
    uint8_t antes = s_sb;
    if (cerrada) s_sb |= SB_CERRADA;
    else s_sb &= (uint8_t)~SB_CERRADA;
    ver_fila_sb(cerrada);
    lv_obj_t *f = fila_sb();
    bool ok = f && lv_obj_get_child_cnt(f) == 2;
    if (ok) {
        *ver_volver = !lv_obj_has_flag(lv_obj_get_child(f, 0), LV_OBJ_FLAG_HIDDEN);
        *ver_bloquear = !lv_obj_has_flag(lv_obj_get_child(f, 1), LV_OBJ_FLAG_HIDDEN);
    }
    s_sb = antes;
    ver_fila_sb((s_sb & SB_CERRADA) != 0);
    return ok;
}

void ui_auth_bloquear(const char *motivo)
{
    // No se bloquea a mitad de guardar: se espera a que termine (y lo que se estaba
    // escribiendo en una nota o contraseña se guarda antes, ui_bd_listo_para_bloquear).
    snprintf(s_bloqueo_motivo, sizeof(s_bloqueo_motivo), "%s", motivo ? motivo : "");
    s_bloqueo_pedido = true;
    s_sb &= (uint8_t)~SB_POR_TIEMPO;   // (el automático lo vuelve a marcar: ui_auth_loop)
    // Escribiendo por USB (V3, 6.3): se para ya (con la bóveda bloqueada no se escribe nada).
    ui_usb_cancelar();
    // «Teclado y ratón» (V6, 6.6): sale del modo y suelta todo lo pulsado en el ordenador.
    ui_tr_al_bloquear();
    // Transferir (7.6): la sesión web se cierra al momento y se apaga.
    ui_transferir_al_bloquear();
}

void crear_pantallas_auth()
{
    crear_sin_sd();
    crear_cab_mal();
    crear_version_nueva();
    crear_espera();
    crear_idioma_inicial();
    crear_teclado_inicial();
    crear_bienvenida();
    crear_asis_pwd();
    crear_asis_preg();
    crear_asis_coa();
    crear_asis_codigo();
    crear_asis_conf();
    crear_login();
    crear_recuperar();
    crear_nueva();
    crear_pregunta();
    crear_vincular();
    crear_reparar();
}

void ui_auth_loop()
{
    // 1) Nuestro trabajo ha terminado.
    if (s_en_marcha != PED_NADA && cripto_terminado(s_ticket)) {
        Pedido p = s_en_marcha;
        s_en_marcha = PED_NADA;
        terminado(p);
    }
    // 2) Lanzar lo pedido en cuanto la tarea de fondo esté libre (p. ej. tras una prueba de
    //    Diagnóstico). Sin nada pedido, se borra lo apartado por la coacción.
    if (s_en_marcha == PED_NADA && !cripto_ocupado()) {
        Pedido p = s_pedido;
        bool de_fondo = false;
        if (p == PED_NADA && s_apartado_pendiente) {
            p = PED_BORRAR_APARTADO;
            de_fondo = true;
        }
        if (p != PED_NADA) {
            void *arg = nullptr;
            TrabajoCripto fn = funcion(p, &arg);
            s_err_lanzado = err_ultimo();
            uint32_t n = fn ? cripto_lanzar_n(fn, arg) : 0;
            if (n) {
                s_ticket = n;
                s_en_marcha = p;
                if (de_fondo) s_apartado_pendiente = false;
                else s_pedido = PED_NADA;
            }
        }
    }

    uint32_t ahora = millis();
    if (ahora - s_t_refresco >= 200) {
        s_t_refresco = ahora;
        PantallaId a = pantalla_actual();
        if (a == P_LOGIN) refrescar_retraso(F_LOGIN);
        else if (a == P_RECUPERAR) refrescar_retraso(F_REC);
        else if (a == P_VINCULAR) refrescar_retraso(F_VINC);
        else if (a == P_ESPERA && s_en_marcha == PED_CREAR) {
            uint8_t paso = s_crear.paso, pasos = s_crear.pasos;
            char t[128];
            if (paso <= 1) {
                snprintf(t, sizeof(t), TXT(MIDIENDO_LA_VELOCIDAD_DE_ESTE_T));
            } else {
                unsigned quedan = (unsigned)((pasos >= paso ? pasos - paso + 1 : 1) * 5 + 1) / 2;
                snprintf(t, sizeof(t), TXT(CALCULANDO_LAS_CLAVES_PASO_DE),
                         paso, pasos, quedan);
            }
            if (strcmp(lv_label_get_text(s_espera_txt), t) != 0) lv_label_set_text(s_espera_txt, t);
        }
    }

    // 3) Bloqueo automático (5.7): tras X min sin tocar nada, la DEK fuera de la RAM.
    if ((auth_sesion_abierta() || s_hay_dek_pendiente) && !s_bloqueo_pedido && !ocupado_global()) {
        uint32_t limite = (uint32_t)auth_config().bloqueo_s * 1000u;
        if (ahora - entrada_ultima_actividad() >= limite) {
            char m[64];
            snprintf(m, sizeof(m), TXT(BLOQUEADA_TRAS_MIN_SIN_USARLA), (unsigned)(auth_config().bloqueo_s / 60));
            ui_auth_bloquear(m);
            s_sb |= SB_POR_TIEMPO;
        }
    }
    // 4) El bloqueo pedido (por tiempo o «Bloquear ahora»), cuando no hay nada a medias:
    //    ningún trabajo en la tarea de fondo y lo que se editaba, ya guardado.
    if (s_bloqueo_pedido && !ocupado_global() && !cripto_ocupado() && ui_bd_listo_para_bloquear() &&
        ui_ajustes_listo_para_bloquear() && ui_transferir_listo_para_bloquear()) {
        s_bloqueo_pedido = false;
        bloquear_ya();
    }
}
