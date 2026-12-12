// Arduino.h de mentira para compilar LVGL y el teclado en pantalla en la Raspberry Pi
// (pruebas/prueba_teclado_pantalla.sh). Solo hace falta millis(): el reloj lo lleva la prueba.
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
uint32_t millis(void);
#ifdef __cplusplus
}
#endif
