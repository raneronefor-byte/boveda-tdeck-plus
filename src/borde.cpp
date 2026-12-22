// borde.cpp — Desplazar en los bordes con la flecha de la bola (ver borde.h).
#include "borde.h"

// La parte que se ve de 'o': sus coordenadas recortadas por las de sus padres.
static void zona_visible(lv_obj_t *o, lv_area_t *a)
{
    lv_obj_get_coords(o, a);
    for (lv_obj_t *p = lv_obj_get_parent(o); p; p = lv_obj_get_parent(p)) {
        lv_area_t b;
        lv_obj_get_coords(p, &b);
        if (!_lv_area_intersect(a, a, &b)) {
            a->x1 = a->y1 = 1;
            a->x2 = a->y2 = 0;   // (no se ve)
            return;
        }
    }
}

// Lo más de dentro que contiene el punto, se puede desplazar hacia ese lado y tiene la flecha en su franja.
static lv_obj_t *buscar_en(lv_obj_t *o, const lv_point_t &p, int8_t *dir)
{
    if (lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN)) return nullptr;
    lv_area_t a;
    lv_obj_get_coords(o, &a);
    if (!_lv_area_is_point_on(&a, &p, 0)) return nullptr;
    for (int32_t i = (int32_t)lv_obj_get_child_cnt(o) - 1; i >= 0; i--) {
        lv_obj_t *r = buscar_en(lv_obj_get_child(o, i), p, dir);
        if (r) return r;
    }
    if (!lv_obj_get_parent(o)) return nullptr;   // (la pantalla entera, con su barra, no se desplaza nunca)
    if (!lv_obj_has_flag(o, LV_OBJ_FLAG_SCROLLABLE) || !(lv_obj_get_scroll_dir(o) & LV_DIR_VER)) return nullptr;
    zona_visible(o, &a);
    if (a.y2 - a.y1 < BORDE_ZONA_ARRIBA_PX + 2 * BORDE_ZONA_PX) return nullptr;   // (demasiado bajo: todo sería borde)
    if (p.y < a.y1 + BORDE_ZONA_ARRIBA_PX && lv_obj_get_scroll_top(o) > 0) {
        *dir = -1;
        return o;
    }
    if (p.y > a.y2 - BORDE_ZONA_PX && lv_obj_get_scroll_bottom(o) > 0) {
        *dir = 1;
        return o;
    }
    return nullptr;
}

// Dónde buscar en el punto: 'raiz' (las pruebas) o, si la flecha está sobre algo de la capa de encima (avisos,
// diálogos), que tapa la pantalla, solo allí; si no, la pantalla que se ve.
static lv_obj_t *raiz_en(const lv_point_t &p, lv_obj_t *raiz)
{
    if (raiz) return raiz;
    lv_obj_t *top = lv_layer_top();
    for (int32_t i = (int32_t)lv_obj_get_child_cnt(top) - 1; i >= 0; i--) {
        lv_obj_t *c = lv_obj_get_child(top, i);
        lv_area_t a;
        lv_obj_get_coords(c, &a);
        if (!lv_obj_has_flag(c, LV_OBJ_FLAG_HIDDEN) && _lv_area_is_point_on(&a, &p, 0)) return c;
    }
    return lv_scr_act();
}

lv_obj_t *borde_buscar(lv_coord_t x, lv_coord_t y, int8_t *dir, lv_obj_t *raiz)
{
    lv_point_t p = {x, y};
    *dir = 0;
    lv_obj_t *r = raiz_en(p, raiz);
    return r ? buscar_en(r, p, dir) : nullptr;
}

void borde_reiniciar(BordeEstado &e)
{
    e.obj = nullptr;
    e.dir = 0;
    e.t_entra = e.t_ult = 0;
    e.resto = 0;
}

int32_t borde_paso(BordeEstado &e, bool activo, lv_coord_t x, lv_coord_t y, uint32_t ahora, lv_obj_t *raiz)
{
    int8_t dir = 0;
    lv_obj_t *o = activo ? borde_buscar(x, y, &dir, raiz) : nullptr;
    if (!o) {
        borde_reiniciar(e);
        return 0;
    }
    if (o != e.obj || dir != e.dir) {   // recién llegada a esta franja: espera
        e.obj = o;
        e.dir = dir;
        e.t_entra = e.t_ult = ahora;
        e.resto = 0;
        return 0;
    }
    uint32_t dt = ahora - e.t_ult;
    e.t_ult = ahora;
    if (ahora - e.t_entra < BORDE_ESPERA_MS) return 0;
    if (dt > 100) dt = 100;   // (una pausa larga entre lecturas no da un salto)
    uint32_t en = ahora - e.t_entra - BORDE_ESPERA_MS;
    if (en > BORDE_ACEL_MS) en = BORDE_ACEL_MS;
    int32_t vel = BORDE_VEL_MIN + (int32_t)((BORDE_VEL_MAX - BORDE_VEL_MIN) * en / BORDE_ACEL_MS);
    e.resto += vel * (int32_t)dt;
    int32_t px = e.resto / 1000;
    if (px <= 0) return 0;
    e.resto -= px * 1000;
    int32_t puede = dir < 0 ? lv_obj_get_scroll_top(o) : lv_obj_get_scroll_bottom(o);
    if (px > puede) px = puede;
    if (px <= 0) return 0;
    lv_obj_scroll_by(o, 0, (lv_coord_t)(dir < 0 ? px : -px), LV_ANIM_OFF);
    return px;
}
