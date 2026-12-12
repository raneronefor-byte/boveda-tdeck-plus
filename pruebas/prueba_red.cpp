// prueba_red.cpp — Se ejecuta en la Raspberry Pi, NO en el T-Deck.
// Pasa las pruebas de lo que se calcula en la Fase 6 (src/autoprueba_net.cpp): iconos del tiempo,
// coordenadas redondeadas, respuesta de Open-Meteo, paquetes NTP, elegir red, zonas horarias, hora
// manual y los cambios de seguridad sobre una cabecera de prueba en la RAM. Son las mismas que
// Diagnóstico → «Wi-Fi, hora y tiempo» hace en el T-Deck. OpenSSL hace de mbedTLS y getrandom() de
// TRNG. Sin red: nada sale de la Pi. Solo datos falsos.
// Uso: ./pruebas/prueba_red.sh
#include <cstdio>
#include <cstring>
#include <ctime>
#include <sys/random.h>
#include "../src/auth.h"
#include "../src/autoprueba.h"
#include "../src/crypto.h"

// --- Lo que en el T-Deck ponen crypto_esp.cpp, storage.cpp y auth_esp.cpp -------------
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
// (La NVS no se usa en estas pruebas.)
bool auth_nvs_leer_contadores(AuthContadores *) { return false; }
bool auth_nvs_guardar_contadores(const AuthContadores &) { return true; }
bool auth_nvs_leer_config(AuthConfig *) { return false; }
bool auth_nvs_guardar_config(const AuthConfig &) { return true; }
void auth_mac_equipo(uint8_t mac[6]) { memset(mac, 2, 6); }

int main()
{
    printf("Wi-Fi, hora y tiempo (Fase 6): cálculos\n");
    int fallos = 0;
    for (size_t i = 0; i < N_PRUEBAS_RED; i++) {
        char d[240] = "";
        bool ok = PRUEBAS_RED[i].fn(d, sizeof(d));
        if (!ok) fallos++;
        printf("  %s %s%s%s\n", ok ? "OK  " : "MAL ", PRUEBAS_RED[i].nombre, d[0] ? " — " : "", d);
    }
    printf("\n%s: %u pruebas, %d fallos\n", fallos ? "HAY FALLOS" : "TODO BIEN", (unsigned)N_PRUEBAS_RED, fallos);
    return fallos ? 1 : 0;
}
