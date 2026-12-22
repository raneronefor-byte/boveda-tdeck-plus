// borde.h — Desplazar en los bordes con la flecha de la bola (modo ratón).
// Dejar la flecha junto al borde de arriba o de abajo de algo que se puede desplazar (menús, listas, notas, avisos
// largos) lo desplaza solo hacia ese lado: empieza tras BORDE_ESPERA_MS, despacio, y va más rápido si sigue allí;
// para al apartar la flecha o al llegar al final. Si hay uno dentro de otro, se mueve el de dentro mientras pueda.
// Solo LVGL (sin Arduino): la Raspberry lo prueba con LVGL de verdad (pruebas/prueba_teclado_pantalla.sh).
// Desplazar solo no cuenta como uso para el bloqueo automático (no llama a nada de eso).
#pragma once
#include <stdint.h>
#include "lvgl.h"

#define BORDE_ZONA_PX    15      // franja junto al borde de abajo
#define BORDE_ZONA_ARRIBA_PX 30  // la de arriba, más ancha (la flecha se pasa); sobre la barra, nada: ahí está «Atrás»
#define BORDE_ESPERA_MS  400     // así pasar hacia «Atrás» no desplaza nada
#define BORDE_VEL_MIN    60      // px/s al empezar
#define BORDE_VEL_MAX    600     // px/s tras BORDE_ACEL_MS en el borde
#define BORDE_ACEL_MS    2500

struct BordeEstado {
    lv_obj_t *obj;      // lo que se desplaza (solo se compara: puede haberse borrado)
    int8_t dir;         // -1 hacia arriba (borde de arriba), +1 hacia abajo
    uint32_t t_entra;   // cuándo llegó la flecha a esa franja
    uint32_t t_ult;     // el paso anterior
    int32_t resto;      // milésimas de píxel que faltan por mover
    bool prueba;        // una prueba de Diagnóstico lo mueve a mano (entrada.cpp no lo toca)
};

// Qué se desplazaría con la flecha en (x, y) y hacia dónde (nullptr: nada). 'raiz': dónde buscar (nullptr: la capa
// de encima y la pantalla que se ve; las pruebas, en una pantalla suya que no se ve).
lv_obj_t *borde_buscar(lv_coord_t x, lv_coord_t y, int8_t *dir, lv_obj_t *raiz = nullptr);
// Un paso (en cada lectura de la bola). Devuelve los píxeles desplazados ahora (0 = nada).
int32_t borde_paso(BordeEstado &e, bool activo, lv_coord_t x, lv_coord_t y, uint32_t ahora, lv_obj_t *raiz = nullptr);
void borde_reiniciar(BordeEstado &e);
