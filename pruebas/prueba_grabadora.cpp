// prueba_grabadora.cpp — Se ejecuta en la Raspberry Pi, NO en el T-Deck.
// Pasa las pruebas de la Grabadora que no necesitan el micrófono (src/autoprueba_grab.cpp): las mismas que
// Diagnóstico → «Grabadora» hace en el T-Deck. OpenSSL hace de mbedTLS, getrandom() de TRNG y una carpeta temporal
// de "tarjeta".
// Uso: ./pruebas/prueba_grabadora.sh
#include <cstdio>
#include <cstring>
#include <ctime>
#include <sys/random.h>
#include <sys/statvfs.h>
#include "../src/autoprueba.h"
#include "../src/crypto.h"
#include "../src/storage_seguro.h"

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

void ss_bloquear() {}
void ss_desbloquear() {}

bool ss_espacio_libre(uint64_t *libres)
{
    struct statvfs s;
    if (statvfs(ss_raiz(), &s) != 0) return false;
    *libres = (uint64_t)s.f_bavail * s.f_frsize;
    return true;
}

int main(int argc, char **argv)
{
    if (argc < 2 || !ss_fijar_raiz(argv[1])) {
        printf("Uso: prueba_grabadora <carpeta que hace de tarjeta>\n");
        return 2;
    }
    printf("Grabadora de voz: cifrado en flujo con audio falso, cortes de luz, .wav y cálculos\n");
    int fallos = 0;
    for (size_t i = 0; i < N_PRUEBAS_GRAB; i++) {
        char d[300] = "";
        bool ok = PRUEBAS_GRAB[i].fn(d, sizeof(d));
        if (!ok) fallos++;
        printf("  %s %s%s%s\n", ok ? "OK  " : "MAL ", PRUEBAS_GRAB[i].nombre, d[0] ? " — " : "", d);
        // En el T-Deck el detalle tiene 160 bytes (ui_cripto.cpp): uno más largo saldría cortado.
        if (strlen(d) > 159) {
            fallos++;
            printf("  MAL   (el detalle de arriba tiene %u bytes: en el T-Deck caben 159 y saldría cortado)\n",
                   (unsigned)strlen(d));
        }
    }
    printf("\n%s: %u pruebas, %d fallos\n", fallos ? "HAY FALLOS" : "TODO BIEN", (unsigned)N_PRUEBAS_GRAB, fallos);
    return fallos ? 1 : 0;
}
