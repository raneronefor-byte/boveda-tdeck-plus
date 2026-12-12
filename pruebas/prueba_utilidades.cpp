// prueba_utilidades.cpp — Se ejecuta en la Raspberry Pi, NO en el T-Deck.
// Pasa las pruebas de los cálculos de las Utilidades (src/autoprueba_util.cpp): las mismas que
// Diagnóstico → «Utilidades» hace en el T-Deck. OpenSSL hace de mbedTLS (HMAC para los TOTP) y
// getrandom() hace de TRNG.
// Uso: ./pruebas/prueba_utilidades.sh
#include <cstdio>
#include <ctime>
#include <sys/random.h>
#include "../src/autoprueba.h"
#include "../src/crypto.h"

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
    printf("Utilidades (Fase 5): cálculos\n");
    int fallos = 0;
    for (size_t i = 0; i < N_PRUEBAS_UTILIDADES; i++) {
        char d[200] = "";
        bool ok = PRUEBAS_UTILIDADES[i].fn(d, sizeof(d));
        if (!ok) fallos++;
        printf("  %s %s%s%s\n", ok ? "OK  " : "MAL ", PRUEBAS_UTILIDADES[i].nombre, d[0] ? " — " : "", d);
    }
    printf("\n%s: %u pruebas, %d fallos\n", fallos ? "HAY FALLOS" : "TODO BIEN", (unsigned)N_PRUEBAS_UTILIDADES, fallos);
    return fallos ? 1 : 0;
}
