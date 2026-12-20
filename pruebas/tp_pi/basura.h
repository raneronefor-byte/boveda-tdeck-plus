// basura.h — Para las pruebas con pantallas en la Raspberry Pi: la memoria nueva sale llena de basura, como la del
// T-Deck (que no viene a cero). Así se ve un campo que se lee sin rellenar.
#pragma once
#include <stddef.h>
#ifdef __cplusplus
extern "C"
#endif
void *prueba_basura_malloc(size_t n);
