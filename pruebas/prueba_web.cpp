// prueba_web.cpp — Se ejecuta en la Raspberry Pi, NO en el T-Deck.
// Pasa las pruebas de lo que se calcula en Transferir por la web (src/autoprueba_web.cpp). Son las mismas
// que Diagnóstico → «Transferir» hace en el T-Deck. OpenSSL hace de mbedTLS y getrandom() de TRNG.
// Sin red ni tarjeta: solo datos falsos en la RAM.
// Uso: ./pruebas/prueba_web.sh
#include <cstdio>
#include <cstring>
#include <ctime>
#include <sys/random.h>
#include "../src/autoprueba.h"
#include "../src/crypto.h"

// --- Lo que en el T-Deck pone crypto_esp.cpp --------------------------------------------------------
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
    printf("Transferir por la web (Fase 7): cálculos\n");
    int fallos = 0;
    for (size_t i = 0; i < N_PRUEBAS_WEB; i++) {
        char d[240] = "";
        bool ok = PRUEBAS_WEB[i].fn(d, sizeof(d));
        if (!ok) fallos++;
        printf("  %s %s%s%s\n", ok ? "OK  " : "MAL ", PRUEBAS_WEB[i].nombre, d[0] ? " — " : "", d);
    }
    printf("\n%s: %u pruebas, %d fallos\n", fallos ? "HAY FALLOS" : "TODO BIEN", (unsigned)N_PRUEBAS_WEB, fallos);
    return fallos ? 1 : 0;
}
