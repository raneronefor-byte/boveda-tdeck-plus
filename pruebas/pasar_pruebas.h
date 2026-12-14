// pasar_pruebas.h — Para las pruebas de la Raspberry Pi (no va en el T-Deck).
// Pasa una lista de pruebas de Diagnóstico (src/autoprueba.h) dos veces, en español y en inglés: los textos y lo
// que se compara cambian con el idioma. Cuenta como fallo también un detalle que en el T-Deck saldría cortado
// (allí caben 159 bytes: ui_cripto.cpp).
#pragma once
#include <cstdio>
#include <cstring>
#include "../src/autoprueba.h"
#include "../src/idioma.h"

static const size_t DETALLE_TDECK = 159;

// Devuelve cuántas fallan (en los dos idiomas) y suma a *total cuántas se han pasado.
inline int pasar_pruebas(const Prueba *p, size_t n, int *total)
{
    int fallos = 0;
    const Idioma idiomas[] = {IDIOMA_ES, IDIOMA_EN};
    for (Idioma idi : idiomas) {
        idioma_poner(idi);
        printf("\n  [%s]\n", idi == IDIOMA_EN ? "en inglés" : "en español");
        for (size_t i = 0; i < n; i++) {
            char d[300] = "";
            bool ok = p[i].fn(d, sizeof(d));
            if (!ok) fallos++;
            (*total)++;
            printf("  %s %s%s%s\n", ok ? "OK  " : "MAL ", texto_de(p[i].nombre), d[0] ? " — " : "", d);
            if (strlen(d) > DETALLE_TDECK) {
                fallos++;
                printf("  MAL   (el detalle de arriba tiene %u bytes: en el T-Deck caben %u y saldría cortado)\n",
                       (unsigned)strlen(d), (unsigned)DETALLE_TDECK);
            }
        }
    }
    idioma_poner(IDIOMA_ES);
    return fallos;
}
