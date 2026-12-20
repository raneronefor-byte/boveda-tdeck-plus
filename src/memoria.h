// memoria.h — Memoria para los datos (notas, contraseñas, JSON de la base de datos, listas,
// archivos y sus búferes). Regla fija (desde la incidencia
// de la v0.4.2): en el T-Deck, los datos van a la PSRAM; la RAM interna se reserva para el
// cifrado por hardware (DMA), el Wi-Fi y el HTTPS.
//  - mem_reservar/mem_liberar: lo descifrado. Al liberarlo se borra antes.
//    Cada bloque guarda su tamaño delante, para borrar exactamente lo pedido.
//  - VectorSeguro<T>: std::vector con esa misma memoria (listas con datos de la bóveda).
//  - mem_datos: como malloc (se libera con free), pero en la PSRAM. Para búferes que ya se
//    borran a mano antes de soltarlos (archivos leídos, cifrados, copias temporales).
// Sin Arduino: en la Raspberry Pi usa malloc (pruebas/prueba_bd.sh y prueba_memoria.sh).
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include <vector>
#ifdef ARDUINO
#include "esp_heap_caps.h"
#endif

void *mem_reservar(size_t n);                  // a cero; nullptr si no hay memoria
void mem_liberar(void *p);                     // borra el bloque entero y lo libera (nullptr: nada)
void *mem_redimensionar(void *p, size_t n);    // como realloc; el bloque viejo se borra
size_t mem_tamano(const void *p);              // lo que se pidió (0 si nullptr)

// Como malloc(n) (n = 0 vale como 1) y se libera con free(), pero en la PSRAM del T-Deck
// (la RAM interna, solo si la PSRAM estuviese llena).
inline void *mem_datos(size_t n)
{
    if (n == 0) n = 1;
#ifdef ARDUINO
    void *p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    return p ? p : malloc(n);
#else
    return malloc(n);
#endif
}

// Asignador para std::vector: mem_reservar/mem_liberar (PSRAM y borrado al soltar, también la
// copia vieja cuando el vector crece). Sin memoria, se para como haría new (abort).
template <class T> struct AsignadorSeguro {
    typedef T value_type;
    AsignadorSeguro() noexcept {}
    template <class U> AsignadorSeguro(const AsignadorSeguro<U> &) noexcept {}
    T *allocate(size_t n)
    {
        if (n > ((size_t)-1) / sizeof(T)) abort();
        void *p = mem_reservar(n * sizeof(T));
        if (!p) abort();
        return static_cast<T *>(p);
    }
    void deallocate(T *p, size_t) noexcept { mem_liberar(p); }
};
template <class T, class U> bool operator==(const AsignadorSeguro<T> &, const AsignadorSeguro<U> &) { return true; }
template <class T, class U> bool operator!=(const AsignadorSeguro<T> &, const AsignadorSeguro<U> &) { return false; }

template <class T> using VectorSeguro = std::vector<T, AsignadorSeguro<T>>;
