// ui_bateria.cpp — Configuración → «Batería» (también en Diagnóstico): qué muestra el indicador, el
// ajuste de «Batería llena ahora» y la calibración por descarga. Los cálculos, en bateria.cpp; el ADC y la NVS, en
// bateria_esp.cpp.
// Memoria: los objetos de la pantalla van en la PSRAM; el puntero va en el dato de usuario de la pantalla (sin RAM interna fija).
#include <Arduino.h>
#include <lvgl.h>
#include <stdio.h>
#include <string.h>

#include "bateria.h"
#include "iconos.h"
#include "idioma.h"
#include "memoria.h"
#include "textos.h"
#include "ui_interno.h"

namespace {
struct UiBat {
    lv_obj_t *estado, *detalle, *msg, *mostrar[3], *cal_lbl, *curva_btn;
    uint32_t t;
};
// (sin RAM interna fija: el puntero va en el dato de usuario de la propia pantalla y se suelta al borrarla)
UiBat *ub()
{
    Pantalla &p = pantalla(P_BATERIA);
    return p.scr ? (UiBat *)lv_obj_get_user_data(p.scr) : nullptr;
}
void ub_soltar_cb(lv_event_t *e)
{
    lv_obj_t *o = lv_event_get_target(e);
    void *x = lv_obj_get_user_data(o);
    lv_obj_set_user_data(o, nullptr);
    mem_liberar(x);
}

void con_coma(double v, int dec, char *out, size_t n)
{
    snprintf(out, n, "%.*f", dec, v);
    const char c = idioma_coma_decimal();
    for (char *s = out; *s; s++)
        if (*s == '.') *s = c;
}

void aviso(lv_color_t c, const char *t)
{
    UiBat *s_ub = ub();
    if (!s_ub) return;
    lv_obj_set_style_text_color(s_ub->msg, c, 0);
    lv_label_set_text(s_ub->msg, t);
}

void pintar()
{
    UiBat *s_ub = ub();
    if (!s_ub) return;
    const BatEstado *e = bateria_estado();
    char t[320];
    if (!e) {
        lv_label_set_text(s_ub->estado, TXT(BAT_SIN_MEMORIA));
        return;
    }
    if (e->cable) {
        snprintf(t, sizeof(t), TXT(BAT_ESTADO_CABLE));
    } else if (!e->leido || e->pct < 0) {
        snprintf(t, sizeof(t), TXT(BAT_ESTADO_MIDIENDO));
    } else {
        char v[16];
        con_coma(e->mv / 1000.0, 2, v, sizeof(v));
        snprintf(t, sizeof(t), TXT(BAT_ESTADO_PCT_V), (int)e->pct, v);
    }
    lv_label_set_text(s_ub->estado, t);

    char crudo[16], f[16], curva[80];
    con_coma(e->ultimo_crudo / 1000.0, 2, crudo, sizeof(crudo));
    con_coma(e->cfg.factor / 10000.0, 4, f, sizeof(f));
    if (e->cfg.curva_ok)
        snprintf(curva, sizeof(curva), TXT(BAT_CURVA_PROPIA), (unsigned)(e->cfg.cal_minutos / 60),
                 (unsigned)(e->cfg.cal_minutos % 60));
    else
        snprintf(curva, sizeof(curva), TXT(BAT_CURVA_LITIO_TXT));
    static const IdTexto TIPO[4] = {TX_BAT_ADC_NINGUNA, TX_BAT_ADC_VREF, TX_BAT_ADC_DOS_PUNTOS, TX_BAT_ADC_CURVA};
    uint8_t tipo = bateria_tipo_calibracion();
    snprintf(t, sizeof(t), TXT(BAT_DETALLE), crudo, f, e->cfg.ajustado ? TXT(BAT_AJUSTADO) : TXT(BAT_SIN_AJUSTAR),
             curva, texto_de(TIPO[tipo < 4 ? tipo : 0]));
    lv_label_set_text(s_ub->detalle, t);

    for (int i = 0; i < 3; i++) {
        bool este = e->cfg.mostrar == i;
        lv_obj_set_style_border_color(s_ub->mostrar[i], este ? C_TURQUESA : C_TARJETA_F, 0);
        lv_obj_set_style_border_width(s_ub->mostrar[i], este ? 3 : 1, 0);
    }
    if (bateria_cal_en_marcha())
        snprintf(t, sizeof(t), TXT(BAT_CAL_CANCELAR_BOTON), (unsigned long)bateria_cal_minutos());
    else
        snprintf(t, sizeof(t), TXT(BAT_CAL_EMPEZAR_BOTON));
    lv_label_set_text(s_ub->cal_lbl, t);
    if (e->cfg.curva_ok) lv_obj_clear_flag(s_ub->curva_btn, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(s_ub->curva_btn, LV_OBJ_FLAG_HIDDEN);
    s_ub->t = millis();
}

void mostrar_cb(lv_event_t *ev)
{
    uint8_t m = (uint8_t)(uintptr_t)lv_event_get_user_data(ev);
    if (!bateria_set_mostrar(m)) {
        aviso(C_ROJO, TXT(BAT_E_GUARDAR));
        return;
    }
    // Las cabeceras dejan a la batería el sitio que ocupa: se rehacen las pantallas.
    pedir_reconstruccion(P_BATERIA, -1);
}

void llena_cb(lv_event_t *)
{
    uint16_t f = 0;
    switch (bateria_llena_ahora(&f)) {
    case BAT_LLENA_OK: {
        char v[16], t[160];
        con_coma(f / 10000.0, 4, v, sizeof(v));
        snprintf(t, sizeof(t), TXT(BAT_LLENA_HECHO), v);
        aviso(C_VERDE, t);
        break;
    }
    case BAT_LLENA_CABLE: aviso(C_AMBAR, TXT(BAT_LLENA_QUITA_CABLE)); break;
    case BAT_LLENA_ESPERA: aviso(C_AMBAR, TXT(BAT_LLENA_ESPERA_TXT)); break;
    case BAT_LLENA_RARA: aviso(C_AMBAR, TXT(BAT_LLENA_RARA_TXT)); break;
    default: aviso(C_ROJO, TXT(BAT_E_GUARDAR)); break;
    }
    pintar();
}

void quitar_ajuste_cb(lv_event_t *)
{
    if (bateria_quitar_ajuste()) aviso(C_VERDE, TXT(BAT_AJUSTE_QUITADO));
    else aviso(C_ROJO, TXT(BAT_E_GUARDAR));
    pintar();
}

void cal_cb(lv_event_t *)
{
    if (bateria_cal_en_marcha()) {
        bateria_cal_cancelar();
        aviso(C_AMBAR, TXT(BAT_CAL_CANCELADA));
    } else {
        const BatEstado *e = bateria_estado();
        char ruta[96], t[240];
        if (e && e->cable) {
            aviso(C_AMBAR, TXT(BAT_CAL_QUITA_CABLE));
        } else if (bateria_cal_empezar(ruta, sizeof(ruta))) {
            snprintf(t, sizeof(t), TXT(BAT_CAL_EMPEZADA), ruta);
            aviso(C_VERDE, t);
        } else {
            aviso(C_ROJO, TXT(BAT_E_CAL_ARCHIVO));
        }
    }
    pintar();
}

void curva_cb(lv_event_t *)
{
    if (bateria_quitar_curva()) aviso(C_VERDE, TXT(BAT_CURVA_QUITADA));
    else aviso(C_ROJO, TXT(BAT_E_GUARDAR));
    pintar();
}

lv_obj_t *fila(lv_obj_t *c)
{
    lv_obj_t *f = lv_obj_create(c);
    lv_obj_remove_style_all(f);
    lv_obj_set_size(f, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(f, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_style_pad_column(f, 6, 0);
    lv_obj_set_style_pad_row(f, 6, 0);
    lv_obj_clear_flag(f, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(f, LV_OBJ_FLAG_OVERFLOW_VISIBLE);   // que el marco de foco no se corte
    return f;
}

void al_mostrar()
{
    UiBat *s_ub = ub();
    if (s_ub) lv_label_set_text(s_ub->msg, "");
    pintar();
}
}   // namespace

void crear_pantalla_bateria()
{
    UiBat *u = (UiBat *)mem_reservar(sizeof(UiBat));
    if (!u) return;
    Pantalla &p = nueva_pantalla(P_BATERIA, P_AJUSTES);
    lv_obj_set_user_data(p.scr, u);
    lv_obj_add_event_cb(p.scr, ub_soltar_cb, LV_EVENT_DELETE, nullptr);
    UiBat *const s_ub = u;
    lv_obj_t *atras = cabecera(p, ICO_BATERIA, TXT(BAT_TITULO), C_GRIS_AZUL);
    lv_obj_t *c = cuerpo(p, false);
    s_ub->estado = parrafo(c, T_CAMPO, C_TEXTO, "");
    s_ub->msg = parrafo(c, T_NORMAL, C_TEXTO2, "");
    parrafo(c, T_NORMAL, C_TEXTO2, TXT(BAT_MOSTRAR_TXT));
    lv_obj_t *f = fila(c);
    static const IdTexto M[3] = {TX_BAT_VER_PCT_BOTON, TX_BAT_VER_V_BOTON, TX_BAT_VER_AMBOS_BOTON};
    for (int i = 0; i < 3; i++) s_ub->mostrar[i] = boton_texto(f, p.grp, texto_de(M[i]), mostrar_cb, (void *)(uintptr_t)i);
    parrafo(c, T_PEQ, C_TEXTO2, TXT(BAT_LLENA_EXPLICA));
    f = fila(c);
    boton_texto(f, p.grp, TXT(BAT_LLENA_BOTON), llena_cb);
    boton_texto(f, p.grp, TXT(BAT_QUITAR_AJUSTE_BOTON), quitar_ajuste_cb);
    parrafo(c, T_PEQ, C_TEXTO2, TXT(BAT_CAL_EXPLICA));
    f = fila(c);
    lv_obj_t *b = boton_texto(f, p.grp, "", cal_cb);
    s_ub->cal_lbl = lv_obj_get_child(b, 0);
    s_ub->curva_btn = boton_texto(f, p.grp, TXT(BAT_QUITAR_CURVA_BOTON), curva_cb);
    s_ub->detalle = parrafo(c, T_PEQ, C_TEXTO2, "");
    lv_group_add_obj(p.grp, atras);
    p.al_mostrar = al_mostrar;
}

void ui_bateria_loop()
{
    UiBat *s_ub = ub();
    if (s_ub && pantalla_actual() == P_BATERIA && millis() - s_ub->t >= 1000) pintar();
}
