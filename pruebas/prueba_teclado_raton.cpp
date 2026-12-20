// prueba_teclado_raton.cpp — Se ejecuta en la Raspberry Pi, NO en el T-Deck.
// Pasa las pruebas de la lógica de «Teclado y ratón» (src/autoprueba_tr.cpp) con un ordenador de mentira: las
// mismas que Diagnóstico → «Teclado y ratón» hace en el T-Deck. Nunca escribe en un ordenador de verdad.
// Uso: ./pruebas/prueba_teclado_raton.sh
#include <cstdio>
#include <ctime>
#include <sys/random.h>
#include "../src/autoprueba.h"
#include "../src/crypto.h"
#include "pasar_pruebas.h"

bool trng_llenar(void *buf, size_t n)
{
    uint8_t *p = (uint8_t *)buf;
    size_t hecho = 0;
    while (hecho < n) {
        ssize_t k = getrandom(p + hecho, n - hecho, 0);
        if (k <= 0) return false;
        hecho += (size_t)k;
    }
    return true;
}

uint32_t cripto_ms()
{
    timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint32_t)(ts.tv_sec * 1000 + ts.tv_nsec / 1000000);
}

int main()
{
    printf("Teclado y ratón (V6): la lógica, con un ordenador de mentira\n");
    int total = 0;
    int fallos = pasar_pruebas(PRUEBAS_TR, N_PRUEBAS_TR, &total);
    printf("\n%s: %d pruebas (en español y en inglés), %d fallos\n", fallos ? "HAY FALLOS" : "TODO BIEN", total, fallos);
    return fallos ? 1 : 0;
}
