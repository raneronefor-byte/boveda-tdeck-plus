// memoria.cpp — Ver memoria.h.
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "crypto.h"
#include "memoria.h"
#ifdef ARDUINO
#include "esp_heap_caps.h"
#endif
// En la Pi, pruebas/prueba_memoria.sh pone aquí un montón con marcas de control (como el
// del ESP32) para comprobar que nunca se escribe fuera de un bloque.
#ifndef MEM_MALLOC
#define MEM_MALLOC malloc
#define MEM_FREE   free
#endif

namespace {
// Delante de cada bloque van 16 bytes (así lo de detrás queda alineado): el tamaño pedido
// y una marca para reconocer los bloques propios.
struct Cabecera {
    size_t n;
    size_t marca;
};
const size_t CAB = 16;
const size_t MARCA = (size_t)0x6D656D53u;   // "Smem"
static_assert(sizeof(Cabecera) <= CAB, "la cabecera cabe en 16 bytes");

void *bruto(size_t n)
{
#ifdef ARDUINO
    void *p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    return p ? p : malloc(n);   // sin PSRAM libre, la RAM normal
#else
    return MEM_MALLOC(n);
#endif
}

Cabecera *cabecera_de(const void *p)
{
    return p ? (Cabecera *)((uint8_t *)const_cast<void *>(p) - CAB) : nullptr;
}
}

void *mem_reservar(size_t n)
{
    if (n > ((size_t)-1) - CAB) return nullptr;
    uint8_t *b = (uint8_t *)bruto(n + CAB);
    if (!b) return nullptr;
    Cabecera *c = (Cabecera *)b;
    c->n = n;
    c->marca = MARCA;
    memset(b + CAB, 0, n);   // siempre a cero: leer un campo sin rellenar no da basura (fallo de la v0.7.15)
    return b + CAB;
}

size_t mem_tamano(const void *p)
{
    Cabecera *c = cabecera_de(p);
    return (c && c->marca == MARCA) ? c->n : 0;
}

void mem_liberar(void *p)
{
    Cabecera *c = cabecera_de(p);
    if (!c || c->marca != MARCA) return;   // no es nuestro (no debería pasar): mejor no tocarlo
    cripto_borrar(c, c->n + CAB);          // lo pedido, cabecera incluida, y nada más
    MEM_FREE(c);
}

void *mem_redimensionar(void *p, size_t n)
{
    if (!p) return mem_reservar(n);
    if (n == 0) {
        mem_liberar(p);
        return nullptr;
    }
    size_t viejo = mem_tamano(p);
    void *q = mem_reservar(n);
    if (!q) return nullptr;   // como realloc: el bloque viejo sigue valiendo
    memcpy(q, p, viejo < n ? viejo : n);
    mem_liberar(p);
    return q;
}
