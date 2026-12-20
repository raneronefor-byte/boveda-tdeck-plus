// ui_teclado_raton.cpp — Utilidades → «Teclado y ratón» (V6 = v0.7.15): el T-Deck como teclado y ratón del ordenador
// por el cable USB (por si se rompe el del ordenador). La lógica está en teclado_raton.cpp (probada en la Pi).
//  - Lo que se teclea en el T-Deck va al ordenador (entrada.cpp, modo HID): letras, ñ, tildes, Intro, Retroceso.
//  - La bola mueve el ratón; pulsarla = clic (mantenerla y girarla = arrastrar).
//  - Botones en pantalla: Ctrl, Alt, Mayús, «Clic derecho», «Desplazar», Esc, Tab, Supr, flechas, á é í ó ú ü ñ ¿ ¡ €
//    º ª; en la segunda página, Windows, Inicio, Fin, Re Pág, Av Pág y F1 a F12.
//  - Salir: el botón «Salir» de arriba o Alt+C. Deslizar, Retroceso y la bola larga no salen.
//  - Al salir, al bloquear, al quitar el cable o si algo falla: todo suelto en el ordenador.
// El envío «libre» (con Intro) solo está encendido con esta pantalla abierta (usb_hid_libre). Todo el estado va en
// la PSRAM; en la RAM interna fija solo queda un puntero.
#include <Arduino.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "ajustes.h"
#include "autoprueba.h"
#include "auth.h"
#include "entrada.h"
#include "esp_heap_caps.h"
#include "iconos.h"
#include "memoria.h"
#include "mentira_hid.h"
#include "teclado_raton.h"
#include "textos.h"
#include "ui_interno.h"
#include "usb_hid_esp.h"
#include "utf8.h"

namespace {

// Lo que hace cada botón: tipo en el byte alto, valor en el bajo.
enum : uint16_t { B_MOD = 0x100, B_TECLA = 0x200, B_CAR = 0x300, B_CLIC_DER = 0x400, B_DESPLAZAR = 0x500,
                  B_PAGINA = 0x600 };
// Las letras y signos de los botones (en la flash).
const uint32_t CARS[] = {0xE1, 0xE9, 0xED, 0xF3, 0xFA, 0xFC, 0xF1, 0xBF, 0xA1, 0x20AC, 0xBA, 0xAA};
const size_t N_CARS = sizeof(CARS) / sizeof(CARS[0]);

struct EstadoTr {
    TecladoRaton t;
    const SalidaHid *sal;        // el ordenador de verdad o, en las pruebas, el de mentira
    bool activo;                 // la pantalla está abierta y el modo encendido
    bool boton_antes;            // la bola estaba pulsada en la lectura anterior
    int8_t conectado;            // -1 = aún no se ha pintado
    uint32_t aviso_hasta;        // hasta cuándo se ve un aviso (millis)
    uint32_t enviadas;           // teclas y clics enviados desde que se abrió (para las pruebas)
    ResTr ultimo;                // el último resultado (para las pruebas)
    lv_timer_t *timer;
    lv_obj_t *estado, *pag1, *pag2, *salir;
    lv_obj_t *mod[TRM_N], *clic_der, *desplazar;
    // (V8, 5.9) Abierto desde la pantalla de la contraseña, sin escribirla: aviso grande y se cierra solo a los
    // 5 minutos sin usar. Al salir, vuelve a la pantalla de la contraseña.
    bool desde_login;
    uint32_t ultimo_uso;
    lv_obj_t *aviso_login;
};
EstadoTr *s_e = nullptr;   // (en la PSRAM)

const SalidaHid &sal() { return (s_e && s_e->sal) ? *s_e->sal : usb_hid_salida_libre(); }

void marcar(lv_obj_t *b, bool si)
{
    if (!b) return;
    if (si) lv_obj_add_state(b, LV_STATE_CHECKED);
    else lv_obj_clear_state(b, LV_STATE_CHECKED);
}

void pintar_marcas()
{
    if (!s_e) return;
    for (int i = 0; i < TRM_N; i++) marcar(s_e->mod[i], tr_mod_activo(s_e->t, (ModTr)i));
    marcar(s_e->clic_der, s_e->t.clic_derecho);
    marcar(s_e->desplazar, s_e->t.desplazar);
}

void pintar_estado(bool forzar = false)
{
    if (!s_e || !s_e->estado) return;
    uint32_t ahora = millis();
    if (s_e->aviso_hasta && (int32_t)(ahora - s_e->aviso_hasta) < 0 && !forzar) return;   // (se ve un aviso)
    s_e->aviso_hasta = 0;
    bool con = sal().conectado(sal().ctx);
    if (!forzar && (int8_t)con == s_e->conectado) return;
    s_e->conectado = (int8_t)con;
    lv_obj_set_style_text_color(s_e->estado, con ? C_VERDE : C_AMBAR, 0);
    lv_label_set_text(s_e->estado, con ? TXT(TR_CONECTADO_VA_AL_ORDENADOR) : TXT(TR_CONECTA_EL_CABLE));
}

void avisar(const char *t)
{
    if (!s_e || !s_e->estado) return;
    s_e->aviso_hasta = millis() + 3000;
    s_e->conectado = -1;   // (al acabar el aviso, se vuelve a pintar el estado)
    lv_obj_set_style_text_color(s_e->estado, C_AMBAR, 0);
    lv_label_set_text(s_e->estado, t);
}

// Lo que dice un resultado (si no fue bien).
void resultado(ResTr r, uint32_t cp)
{
    if (!s_e) return;
    s_e->ultimo = r;
    if (r == TR_OK) {
        s_e->enviadas++;
        return;
    }
    char t[160];
    if (r == TR_NO_SALE) {
        char c[8] = "";
        c[utf8_codificar(cp, c)] = 0;
        snprintf(t, sizeof(t), TXT(TR_NO_EXISTE_EN_EL_TECLADO), c,
                 s_e->t.dist == DIST_US ? TXT(TR_DIST_INGLES) : TXT(TR_DIST_ESPANOL));
        avisar(t);
    } else if (r == TR_SIN_ORDENADOR) {
        avisar(TXT(TR_CONECTA_EL_CABLE));
    } else {
        avisar(TXT(TR_EL_ORDENADOR_NO_RESPONDE));
    }
}

// Una tecla del teclado del T-Deck (ya traducida: letra, ñ, tildes, Intro, Retroceso).
void tecla_fisica(uint32_t k)
{
    if (k == LV_KEY_ENTER) resultado(tr_especial(s_e->t, TT_INTRO, sal()), 0);
    else if (k == LV_KEY_BACKSPACE) resultado(tr_especial(s_e->t, TT_BORRAR, sal()), 0);
    else if (k >= 0x20) resultado(tr_caracter(s_e->t, k, sal()), k);
    pintar_marcas();
}

#define TR_LOGIN_MAX_MS (5u * 60u * 1000u)   // desde la pantalla de la contraseña: 5 min sin usar y se cierra

void usado() { if (s_e) s_e->ultimo_uso = millis(); }

// Desde la pantalla de la contraseña: 5 min sin teclas, bola ni botones (del ordenador) ni toques (de la pantalla).
bool login_caducado(uint32_t desde_uso_ms, uint32_t inactivo_ms)
{
    return desde_uso_ms > TR_LOGIN_MAX_MS && inactivo_ms > TR_LOGIN_MAX_MS;
}

void paso()
{
    if (!s_e || !s_e->activo) return;
    if (s_e->desde_login && login_caducado(millis() - s_e->ultimo_uso, lv_disp_get_inactive_time(nullptr))) {
        mostrar(P_LOGIN);   // (al_ocultar suelta todo lo pulsado en el ordenador)
        return;
    }
    bool con = sal().conectado(sal().ctx);
    if (!con && (s_e->t.botones || s_e->t.mods_clic)) tr_soltar_todo(s_e->t, sal());   // se quitó el cable
    for (int i = 0; i < 24; i++) {
        uint32_t k = entrada_hid_tomar_tecla();
        if (!k) break;
        usado();
        tecla_fisica(k);
    }
    int32_t dx = 0, dy = 0;
    bool abajo = false;
    entrada_hid_bola(&dx, &dy, &abajo);
    if (dx || dy || abajo) usado();
    if (dx || dy) {
        ResTr r = tr_mover(s_e->t, dx, dy, sal());
        if (r != TR_OK && r != TR_SIN_ORDENADOR) resultado(r, 0);
    }
    if (abajo != s_e->boton_antes) {
        s_e->boton_antes = abajo;
        resultado(tr_boton(s_e->t, abajo, sal()), 0);
        pintar_marcas();
    }
    pintar_estado();
}

void timer_cb(lv_timer_t *) { paso(); }

void entrar()
{
    if (!s_e || s_e->activo) return;
    tr_reiniciar(s_e->t, (DistUsb)ajustes_usb_dist(), ajustes_acc().vel_bola);
    entrada_set_hid(true);
    if (!entrada_hid()) {   // (sin PSRAM para la cola: no se enciende)
        avisar(TXT(TR_SIN_MEMORIA));
        return;
    }
    usb_hid_libre(true);
    s_e->activo = true;
    s_e->boton_antes = false;
    s_e->conectado = -1;
    s_e->aviso_hasta = 0;
    s_e->enviadas = 0;
    s_e->ultimo = TR_OK;
    s_e->ultimo_uso = millis();
    if (s_e->aviso_login) {
        if (s_e->desde_login) lv_obj_clear_flag(s_e->aviso_login, LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(s_e->aviso_login, LV_OBJ_FLAG_HIDDEN);
    }
    if (!s_e->timer) s_e->timer = lv_timer_create(timer_cb, 10, nullptr);
    if (s_e->pag1) lv_obj_clear_flag(s_e->pag1, LV_OBJ_FLAG_HIDDEN);
    if (s_e->pag2) lv_obj_add_flag(s_e->pag2, LV_OBJ_FLAG_HIDDEN);
    pintar_marcas();
    pintar_estado(true);
}

void salir_modo()
{
    if (!s_e) return;
    if (s_e->timer) {
        lv_timer_del(s_e->timer);
        s_e->timer = nullptr;
    }
    if (s_e->activo) tr_soltar_todo(s_e->t, sal());   // nada se queda pulsado en el ordenador
    s_e->activo = false;
    usb_hid_libre(false);
    entrada_set_hid(false);
    tr_poner_desplazar(s_e->t, false);
}

void al_mostrar() { entrar(); }
void al_ocultar()
{
    salir_modo();
    if (s_e) s_e->desde_login = false;   // (la próxima vez, desde Utilidades, como siempre)
}

void boton_cb(lv_event_t *ev)
{
    if (!s_e || !s_e->activo) return;
    usado();
    uint16_t v = (uint16_t)(uintptr_t)lv_event_get_user_data(ev);
    uint16_t tipo = v & 0xFF00, val = v & 0xFF;
    switch (tipo) {
    case B_MOD: resultado(tr_tocar_mod(s_e->t, (ModTr)val, sal()), 0); break;
    case B_TECLA: resultado(tr_especial(s_e->t, (TeclaTr)val, sal()), 0); break;
    case B_CAR:
        if (val < N_CARS) resultado(tr_caracter(s_e->t, CARS[val], sal()), CARS[val]);
        break;
    case B_CLIC_DER: tr_poner_clic_derecho(s_e->t, !s_e->t.clic_derecho); break;
    case B_DESPLAZAR: tr_poner_desplazar(s_e->t, !s_e->t.desplazar); break;
    case B_PAGINA: {
        bool a_la_2 = val == 2;
        if (s_e->pag1) {
            if (a_la_2) lv_obj_add_flag(s_e->pag1, LV_OBJ_FLAG_HIDDEN);
            else lv_obj_clear_flag(s_e->pag1, LV_OBJ_FLAG_HIDDEN);
        }
        if (s_e->pag2) {
            if (a_la_2) lv_obj_clear_flag(s_e->pag2, LV_OBJ_FLAG_HIDDEN);
            else lv_obj_add_flag(s_e->pag2, LV_OBJ_FLAG_HIDDEN);
        }
        break;
    }
    default: break;
    }
    pintar_marcas();
}

lv_obj_t *fila(lv_obj_t *c)
{
    lv_obj_t *f = lv_obj_create(c);
    lv_obj_remove_style_all(f);
    lv_obj_set_size(f, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(f, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(f, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(f, 2, 0);
    lv_obj_set_style_pad_column(f, 4, 0);
    lv_obj_clear_flag(f, LV_OBJ_FLAG_SCROLLABLE);
    return f;
}

// Botón para los pulgares (se reparten el ancho de la fila). 'repite': mantenido, se repite (flechas, Supr).
lv_obj_t *boton(lv_obj_t *f, const char *t, uint16_t v, bool marcable = false, bool repite = false)
{
    lv_obj_t *b = boton_texto(f, nullptr, t, boton_cb, (void *)(uintptr_t)v);
    lv_obj_set_height(b, alto_fila() + 2);
    lv_obj_set_style_pad_hor(b, 2, 0);
    lv_obj_set_flex_grow(b, 1);
    lv_obj_set_width(b, 10);   // (el ancho lo reparte flex_grow)
    lv_obj_clear_flag(b, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
    if (marcable) {
        lv_obj_set_style_bg_color(b, lv_color_hex(0x00838F), LV_STATE_CHECKED);
        lv_obj_set_style_text_color(b, lv_color_white(), LV_STATE_CHECKED);
    }
    if (repite) lv_obj_add_event_cb(b, boton_cb, LV_EVENT_LONG_PRESSED_REPEAT, (void *)(uintptr_t)v);
    return b;
}

void crear()
{
    Pantalla &p = nueva_pantalla(P_UT_TR, P_UTILIDADES);
    p.al_mostrar = al_mostrar;
    p.al_ocultar = al_ocultar;
    lv_obj_t *titulo = nullptr;
    lv_obj_t *atras = cabecera(p, ICO_TECLADO, TXT(TECLADO_Y_RATON), C_TURQUESA, &titulo);
    // «Salir» grande en vez de «Atrás» (se sale con él o con Alt+C; deslizar y Retroceso van al ordenador).
    lv_obj_t *barra = lv_obj_get_parent(atras);
    for (uint32_t i = 0; i < lv_obj_get_child_cnt(barra); i++) {
        lv_obj_t *o = lv_obj_get_child(barra, (int32_t)i);
        if (o != atras && o != titulo) lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);   // (el icono)
    }
    lv_obj_set_width(atras, 84);
    lv_label_set_text(lv_obj_get_child(atras, 0), TXT(TR_SALIR));
    lv_obj_set_width(titulo, 320 - 100);   // (la pantalla tiene 320 de ancho)
    lv_obj_align(titulo, LV_ALIGN_LEFT_MID, 96, 1);
    ui_usb_icono_cabecera(titulo);
    s_e->salir = atras;

    lv_obj_t *c = cuerpo(p, false);
    lv_obj_set_style_pad_row(c, 2, 0);
    // (V8, 5.9) Desde la pantalla de la contraseña: que no se teclee aquí la contraseña maestra creyendo estar allí.
    s_e->aviso_login = parrafo(c, T_NORMAL, C_ROJO, TXT(TR_AVISO_DESDE_LOGIN));
    lv_obj_add_flag(s_e->aviso_login, LV_OBJ_FLAG_HIDDEN);
    s_e->estado = parrafo(c, T_PEQ, C_AMBAR, TXT(TR_CONECTA_EL_CABLE));

    // Página 1
    lv_obj_t *p1 = lv_obj_create(c);
    lv_obj_remove_style_all(p1);
    lv_obj_set_size(p1, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(p1, LV_FLEX_FLOW_COLUMN);
    lv_obj_clear_flag(p1, LV_OBJ_FLAG_SCROLLABLE);
    s_e->pag1 = p1;
    lv_obj_t *f = fila(p1);
    s_e->mod[TRM_CTRL] = boton(f, TXT(TR_CTRL), B_MOD | TRM_CTRL, true);
    s_e->mod[TRM_ALT] = boton(f, TXT(TR_ALT), B_MOD | TRM_ALT, true);
    s_e->mod[TRM_MAYUS] = boton(f, TXT(TR_MAYUS), B_MOD | TRM_MAYUS, true);
    s_e->clic_der = boton(f, TXT(TR_CLIC_DERECHO), B_CLIC_DER, true);
    f = fila(p1);
    s_e->desplazar = boton(f, TXT(TR_DESPLAZAR), B_DESPLAZAR, true);
    boton(f, TXT(TR_ESC), B_TECLA | TT_ESC);
    boton(f, TXT(TR_TAB), B_TECLA | TT_TAB);
    boton(f, TXT(TR_SUPR), B_TECLA | TT_SUPR, false, true);
    f = fila(p1);
    boton(f, LV_SYMBOL_LEFT, B_TECLA | TT_IZQ, false, true);
    boton(f, LV_SYMBOL_UP, B_TECLA | TT_ARRIBA, false, true);
    boton(f, LV_SYMBOL_DOWN, B_TECLA | TT_ABAJO, false, true);
    boton(f, LV_SYMBOL_RIGHT, B_TECLA | TT_DER, false, true);
    for (size_t i = 0; i < N_CARS; i++) {
        if (i % 6 == 0) f = fila(p1);
        char t[8] = "";
        t[utf8_codificar(CARS[i], t)] = 0;
        boton(f, t, (uint16_t)(B_CAR | i));
    }
    f = fila(p1);
    boton(f, TXT(TR_MAS_TECLAS), B_PAGINA | 2);

    // Página 2
    lv_obj_t *p2 = lv_obj_create(c);
    lv_obj_remove_style_all(p2);
    lv_obj_set_size(p2, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(p2, LV_FLEX_FLOW_COLUMN);
    lv_obj_clear_flag(p2, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(p2, LV_OBJ_FLAG_HIDDEN);
    s_e->pag2 = p2;
    f = fila(p2);
    s_e->mod[TRM_WIN] = boton(f, TXT(TR_WIN), B_MOD | TRM_WIN, true);
    boton(f, TXT(TR_INICIO), B_TECLA | TT_INICIO);
    boton(f, TXT(TR_FIN), B_TECLA | TT_FIN);
    f = fila(p2);
    boton(f, TXT(TR_REPAG), B_TECLA | TT_REPAG, false, true);
    boton(f, TXT(TR_AVPAG), B_TECLA | TT_AVPAG, false, true);
    for (int i = 0; i < 12; i++) {
        if (i % 6 == 0) f = fila(p2);
        char t[8];
        snprintf(t, sizeof(t), "F%d", i + 1);
        boton(f, t, (uint16_t)(B_TECLA | (TT_F1 + i)));
    }
    f = fila(p2);
    boton(f, TXT(TR_VOLVER_A_LAS_TECLAS), B_PAGINA | 1);

    parrafo(c, T_PEQ, C_TEXTO2, TXT(TR_AYUDA));
    lv_group_add_obj(p.grp, atras);
}

}  // namespace

void crear_pantallas_tr()
{
    if (!s_e) {
        // a cero antes de salir_modo(): con basura, borraría un temporizador que no existe (fallo de la v0.7.15)
        s_e = (EstadoTr *)mem_reservar(sizeof(EstadoTr));
        if (!s_e) return;
        memset((void *)s_e, 0, sizeof(EstadoTr));
    }
    salir_modo();   // (al rehacer las pantallas no se llama a al_ocultar: nada se queda encendido ni pulsado)
    const SalidaHid *s = s_e->sal;
    memset((void *)s_e, 0, sizeof(EstadoTr));
    s_e->sal = s;
    s_e->conectado = -1;
    crear();
}

void ui_tr_al_bloquear() { salir_modo(); }

void ui_tr_abrir_desde_login()
{
    if (!s_e) return;
    s_e->desde_login = true;
    mostrar(P_UT_TR);
    if (pantalla_actual() != P_UT_TR) s_e->desde_login = false;
}

bool ui_tr_desde_login() { return s_e && s_e->desde_login; }

bool ui_tr_activo() { return s_e && s_e->activo; }

// =====================================================================================================
// Pruebas del aparato (Diagnóstico → «Teclado y ratón» y «Probarlo todo»), siempre con el ordenador de mentira.
// =====================================================================================================
namespace {

__attribute__((format(printf, 3, 4))) bool mal(char *d, size_t n, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(d, n, fmt, ap);
    va_end(ap);
    return false;
}

void limpiar()
{
    salir_modo();
    if (s_e) s_e->sal = nullptr;
    mh_soltar();
    entrada_tomar_accion();   // (lo que pidieron las pruebas, como Salir, no se queda pendiente)
}

// Abre el modo como al entrar en la pantalla, pero con el ordenador de mentira (sin cambiar de pantalla).
bool abrir(char *d, size_t n)
{
    limpiar();
    if (!s_e) return mal(d, n, "%s", TXT(TR_SIN_MEMORIA));
    if (!mh_nueva()) return mal(d, n, "%s", TXT(TR_SIN_MEMORIA_PRUEBA));
    s_e->sal = &mh_salida();
    entrar();
    if (!s_e->activo || !entrada_hid() || !usb_hid_libre_activo()) {
        limpiar();
        return mal(d, n, "%s", TXT(TR_NO_SE_ENCENDIO_EL_MODO));
    }
    return true;
}

// 1. Lo que se teclea en el T-Deck va al ordenador (y no a la pantalla); Alt+C sale; Retroceso no es Atrás.
bool t_teclas(char *d, size_t n)
{
    if (!abrir(d, n)) return false;
    const uint32_t K[] = {'h', 'o', 'l', 'a', 0xF1, LV_KEY_ENTER, LV_KEY_BACKSPACE};
    for (uint32_t k : K)
        if (entrada_prueba_tecla_hid(k) != 0) return limpiar(), mal(d, n, "%s", TXT(TR_TECLA_FUE_A_LA_PANTALLA));
    paso();
    TeclaUsb p[16], k2[2];
    uint8_t nk2 = 0;
    uint16_t esperadas = (uint16_t)(6 + (tu_teclas(0xF1, 0, s_e->t.dist, k2, &nk2) != CAR_NO ? 1 : 0));   // (ñ)
    uint16_t m = mh_pulsadas(p, 16);
    bool ok = m == esperadas && p[m - 2].tecla == 0x28 && p[m - 1].tecla == 0x2A && !mh_algo_pulsado();
    if (!ok) return limpiar(), mal(d, n, TXT(TR_TECLAS_RECIBIDAS_MAL), (unsigned)m, (unsigned)esperadas);
    if (entrada_tomar_accion() != ACC_NINGUNA) return limpiar(), mal(d, n, "%s", TXT(TR_RETROCESO_FUE_ATRAS));
    if (entrada_prueba_gesto_atras_hid()) return limpiar(), mal(d, n, "%s", TXT(TR_DESLIZAR_FUE_ATRAS));
    entrada_prueba_tecla_hid(LV_KEY_ESC);   // Alt+C
    paso();
    if (entrada_tomar_accion() != ACC_SALIR || mh_pulsadas(p, 16) != esperadas)
        return limpiar(), mal(d, n, "%s", TXT(TR_ALT_C_NO_SALE));
    limpiar();
    snprintf(d, n, "%s", TXT(TR_TECLAS_BIEN));
    return true;
}

// 2. La bola: mueve, clic al pulsarla, arrastra, y la pulsación larga no va al menú.
bool t_bola(char *d, size_t n)
{
    if (!abrir(d, n)) return false;
    entrada_prueba_bola(3, -2, 0);
    paso();
    InformeHid r;
    if (!mh_ultimo_raton(&r) || r.dx <= 0 || r.dy >= 0) return limpiar(), mal(d, n, "%s", TXT(TR_BOLA_NO_MUEVE));
    entrada_prueba_bola(0, 0, 1);
    paso();
    entrada_prueba_bola(2, 0, 1);
    paso();
    if (!mh_ultimo_raton(&r) || r.botones != HIDB_IZQ) return limpiar(), mal(d, n, "%s", TXT(TR_BOLA_NO_ARRASTRA));
    entrada_prueba_bola(0, 0, 0);
    paso();
    if (!mh_ultimo_raton(&r) || r.botones) return limpiar(), mal(d, n, "%s", TXT(TR_BOLA_NO_SUELTA));
    if (entrada_tomar_accion() != ACC_NINGUNA) return limpiar(), mal(d, n, "%s", TXT(TR_BOLA_FUE_AL_MENU));
    limpiar();
    snprintf(d, n, "%s", TXT(TR_BOLA_BIEN));
    return true;
}

// 3. Los botones de la pantalla: Ctrl + c, «Clic derecho», «Desplazar», ñ y la segunda página.
bool t_botones(char *d, size_t n)
{
    if (!abrir(d, n)) return false;
    lv_event_send(s_e->mod[TRM_CTRL], LV_EVENT_CLICKED, nullptr);
    if (!lv_obj_has_state(s_e->mod[TRM_CTRL], LV_STATE_CHECKED))
        return limpiar(), mal(d, n, "%s", TXT(TR_CTRL_NO_SE_MARCA));
    entrada_prueba_tecla_hid('c');
    paso();
    TeclaUsb p[8];
    if (mh_pulsadas(p, 8) != 1 || p[0].mod != HIDM_CTRL || p[0].tecla != 0x06 ||
        lv_obj_has_state(s_e->mod[TRM_CTRL], LV_STATE_CHECKED))
        return limpiar(), mal(d, n, "%s", TXT(TR_CTRL_C_PANTALLA_MAL));
    lv_event_send(s_e->clic_der, LV_EVENT_CLICKED, nullptr);
    entrada_prueba_bola(0, 0, 1);
    paso();
    InformeHid r;
    bool der = mh_ultimo_raton(&r) && r.botones == HIDB_DER;
    entrada_prueba_bola(0, 0, 0);
    paso();
    if (!der || lv_obj_has_state(s_e->clic_der, LV_STATE_CHECKED))
        return limpiar(), mal(d, n, "%s", TXT(TR_CLIC_DERECHO_PANTALLA_MAL));
    lv_event_send(s_e->desplazar, LV_EVENT_CLICKED, nullptr);
    entrada_prueba_bola(0, -3 * tr_pulsos_rueda(s_e->t.vel), -1);
    paso();
    if (!mh_ultimo_raton(&r) || r.rueda <= 0 || r.dy) return limpiar(), mal(d, n, "%s", TXT(TR_DESPLAZAR_PANTALLA_MAL));
    lv_event_send(s_e->desplazar, LV_EVENT_CLICKED, nullptr);
    uint16_t antes = mh()->n;
    // La ñ de la pantalla (el séptimo botón de letras): en la distribución elegida.
    lv_obj_t *fila_n = lv_obj_get_child(s_e->pag1, 4);
    lv_event_send(lv_obj_get_child(fila_n, 0), LV_EVENT_CLICKED, nullptr);
    TeclaUsb k[2];
    uint8_t nk = 0;
    bool sale = tu_teclas(0xF1, 0, s_e->t.dist, k, &nk) != CAR_NO;
    uint16_t m = mh_pulsadas(p, 8, antes);
    if (sale ? (m != 1 || p[0].tecla != k[0].tecla) : (m != 0 || s_e->ultimo != TR_NO_SALE))
        return limpiar(), mal(d, n, "%s", TXT(TR_ENE_PANTALLA_MAL));
    // Segunda página: F5.
    lv_obj_t *pagina = lv_obj_get_child(lv_obj_get_child(s_e->pag1, 5), 0);
    lv_event_send(pagina, LV_EVENT_CLICKED, nullptr);
    if (!lv_obj_has_flag(s_e->pag1, LV_OBJ_FLAG_HIDDEN) || lv_obj_has_flag(s_e->pag2, LV_OBJ_FLAG_HIDDEN))
        return limpiar(), mal(d, n, "%s", TXT(TR_PAGINA_2_MAL));
    antes = mh()->n;
    lv_event_send(lv_obj_get_child(lv_obj_get_child(s_e->pag2, 2), 4), LV_EVENT_CLICKED, nullptr);
    if (mh_pulsadas(p, 8, antes) != 1 || p[0].tecla != 0x3E) return limpiar(), mal(d, n, "%s", TXT(TR_F5_MAL));
    limpiar();
    snprintf(d, n, "%s", TXT(TR_BOTONES_BIEN));
    return true;
}

// 4. Salir, bloquear y quitar el cable: todo suelto, el envío libre apagado y el T-Deck vuelve a ser el de siempre.
bool t_salir(char *d, size_t n)
{
    for (int caso = 0; caso < 3; caso++) {
        if (!abrir(d, n)) return false;
        lv_event_send(s_e->mod[TRM_CTRL], LV_EVENT_CLICKED, nullptr);
        entrada_prueba_bola(0, 0, 1);   // Ctrl + botón pulsados en el ordenador
        paso();
        if (!mh_algo_pulsado()) return limpiar(), mal(d, n, "%s", TXT(TR_NADA_PULSADO_ANTES));
        if (caso == 0) al_ocultar();             // salir de la pantalla
        else if (caso == 1) ui_tr_al_bloquear(); // bloquear
        else {                                   // quitar el cable
            mh()->conectado = false;
            paso();
            mh()->conectado = true;
        }
        bool fuera = caso == 2 ? (s_e->t.botones == 0 && s_e->t.mods_clic == 0)
                               : (!s_e->activo && !entrada_hid() && !usb_hid_libre_activo() && !mh_algo_pulsado());
        if (!fuera) return limpiar(), mal(d, n, TXT(TR_NO_SOLTO_AL_SALIR), caso + 1);
        limpiar();
    }
    // Sin la pantalla abierta, el envío libre no manda nada (ni Intro ni el ratón).
    const SalidaHid &l = usb_hid_salida_libre();
    if (usb_hid_libre_activo() || l.teclado(l.ctx, 0, 0x28) || l.raton(l.ctx, HIDB_IZQ, 0, 0, 0, 0))
        return mal(d, n, "%s", TXT(TR_LIBRE_FUERA_MAL));
    snprintf(d, n, "%s", TXT(TR_SALIR_BIEN));
    return true;
}

// 5. Lo que ve el ordenador (teclado y ratón) y la memoria: abrir y cerrar la pantalla no gasta RAM interna.
bool t_memoria(char *d, size_t n)
{
    if (!usb_hid_hay_raton()) return mal(d, n, "%s", TXT(TR_SIN_RATON));
    InfoUsb i;
    if (!usb_hid_info(&i) || i.teclados != 1 || i.ratones != 1 || i.otras)
        return mal(d, n, TXT(TECLADO_Y_RATON_DENTRO_MAL), i.teclados, i.ratones, i.otras);
    if (!abrir(d, n)) return false;
    limpiar();   // (la primera vez LVGL y el temporizador ya han reservado lo suyo)
    size_t antes = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    for (int k = 0; k < 3; k++) {
        if (!abrir(d, n)) return false;
        entrada_prueba_tecla_hid('a');
        entrada_prueba_bola(4, 4, -1);
        paso();
        limpiar();
    }
    size_t despues = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    long dif = (long)antes - (long)despues;
    if (dif > 64) return mal(d, n, TXT(TR_RAM_INTERNA_CRECE), dif);
    snprintf(d, n, TXT(TR_MEMORIA_BIEN), (unsigned)sizeof(EstadoTr));
    return true;
}

// 6. (V7, «Utilidades sin bloqueo») Al cerrarse la bóveda por detrás, suelta todo lo pulsado y se sigue usando: lo
//    mismo que hace el T-Deck (soltar al bloquear, rehacer las pantallas y volver a abrir esta).
bool t_cerrar_detras(char *d, size_t n)
{
    if (!abrir(d, n)) return false;
    lv_event_send(s_e->mod[TRM_CTRL], LV_EVENT_CLICKED, nullptr);
    entrada_prueba_bola(0, 0, 1);   // Ctrl + botón pulsados en el ordenador
    paso();
    if (!mh_algo_pulsado()) return limpiar(), mal(d, n, "%s", TXT(TR_NADA_PULSADO_ANTES));
    ui_tr_al_bloquear();   // (al pedir el bloqueo)
    if (mh_algo_pulsado()) return limpiar(), mal(d, n, "%s", TXT(SB_P_TR_NO_SUELTA));
    entrar();              // (al volver a enseñar la pantalla, ya cerrada)
    if (!s_e->activo || !entrada_hid() || !usb_hid_libre_activo()) return limpiar(), mal(d, n, "%s", TXT(SB_P_TR_NO_SIGUE));
    uint16_t antes = mh()->n;
    entrada_prueba_tecla_hid('a');
    paso();
    TeclaUsb p[4];
    if (mh_pulsadas(p, 4, antes) != 1 || mh_algo_pulsado()) return limpiar(), mal(d, n, "%s", TXT(SB_P_TR_NO_SIGUE));
    limpiar();
    snprintf(d, n, "%s", TXT(SB_P_TR_BIEN));
    return true;
}

}  // namespace

void ui_tr_prueba_limpiar() { limpiar(); }
bool ui_tr_prueba_cerrar_detras(char *d, size_t n) { return t_cerrar_detras(d, n); }

// 6. (V8, 5.9) Abierto desde la pantalla de la contraseña: se ve sin entrar, con el aviso grande, y se cierra a los
// 5 min sin usar (cada tecla cuenta como uso). Al salir, ya no se ve sin entrar.
bool t_desde_login(char *d, size_t n)
{
    struct Limpia {
        ~Limpia()
        {
            if (s_e) s_e->desde_login = false;
            limpiar();
        }
    } limpia;
    if (!s_e) return mal(d, n, "%s", TXT(TR_SIN_MEMORIA));
    if (pantalla_publica(P_UT_TR)) return mal(d, n, "%s", TXT(TR_P_LOGIN_PUBLICA));
    s_e->desde_login = true;
    if (!abrir(d, n)) return false;
    s_e->desde_login = true;
    if (!pantalla_publica(P_UT_TR)) return mal(d, n, "%s", TXT(TR_P_LOGIN_PUBLICA));
    if (!s_e->aviso_login || lv_obj_has_flag(s_e->aviso_login, LV_OBJ_FLAG_HIDDEN))
        return mal(d, n, "%s", TXT(TR_P_LOGIN_AVISO));
    const uint32_t M = TR_LOGIN_MAX_MS;
    if (!login_caducado(M + 1, M + 1) || login_caducado(M - 1, M + 1) || login_caducado(M + 1, 10))
        return mal(d, n, "%s", TXT(TR_P_LOGIN_CADUCA));
    s_e->ultimo_uso = millis() - M;   // (como si llevara 5 min sin usar)
    entrada_prueba_tecla_hid('a');
    paso();
    if (millis() - s_e->ultimo_uso > 1000) return mal(d, n, "%s", TXT(TR_P_LOGIN_USO));
    al_ocultar();
    if (s_e->desde_login || pantalla_publica(P_UT_TR)) return mal(d, n, "%s", TXT(TR_P_LOGIN_PUBLICA));
    snprintf(d, n, "%s", TXT(TR_P_LOGIN_BIEN));
    return true;
}

const Prueba PRUEBAS_TR_EQUIPO[] = {
    {TX_TR_P_TECLAS_AL_ORDENADOR, 0, t_teclas},
    {TX_TR_P_LA_BOLA, 0, t_bola},
    {TX_TR_P_BOTONES, 0, t_botones},
    {TX_TR_P_SALIR, 0, t_salir},
    {TX_TR_P_MEMORIA, 0, t_memoria},
    {TX_TR_P_DESDE_LOGIN, 0, t_desde_login},
};
const size_t N_PRUEBAS_TR_EQUIPO = sizeof(PRUEBAS_TR_EQUIPO) / sizeof(PRUEBAS_TR_EQUIPO[0]);
