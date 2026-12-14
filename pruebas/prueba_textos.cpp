// prueba_textos.cpp — Prueba en la Raspberry Pi src/textos.cpp y src/idioma.cpp: cada texto existe en los dos
// idiomas (nunca nullptr ni vacío, y en UTF-8 válido), el idioma se cambia y un número fuera de la tabla da "".
// La lanza pruebas/prueba_textos.sh.
#include <stdio.h>
#include <string.h>
#include "autoprueba.h"
#include "idioma.h"
#include "textos.h"

static int s_bien = 0, s_mal = 0;

static void comprobar(const char *que, bool ok)
{
    if (ok) {
        s_bien++;
    } else {
        s_mal++;
        printf("  MAL: %s\n", que);
    }
}

// UTF-8 bien formado (sin secuencias cortadas ni bytes sueltos).
static bool utf8_valido(const char *s)
{
    const unsigned char *p = (const unsigned char *)s;
    while (*p) {
        unsigned n = *p < 0x80 ? 0 : (*p & 0xE0) == 0xC0 ? 1 : (*p & 0xF0) == 0xE0 ? 2 : (*p & 0xF8) == 0xF0 ? 3 : 9;
        if (n == 9 || (n == 1 && *p < 0xC2)) return false;
        p++;
        for (unsigned i = 0; i < n; i++, p++)
            if ((*p & 0xC0) != 0x80) return false;
    }
    return true;
}

int main()
{
    printf("Textos: %u en cada idioma\n", (unsigned)TX_N);
    comprobar("al empezar, español", idioma_actual() == IDIOMA_ES);

    unsigned malos = 0;
    for (unsigned i = 0; i < (unsigned)TX_N; i++) {
        const char *es = texto_idioma((IdTexto)i, IDIOMA_ES);
        const char *en = texto_idioma((IdTexto)i, IDIOMA_EN);
        if (!es || !en || !es[0] || !en[0] || !utf8_valido(es) || !utf8_valido(en)) malos++;
    }
    comprobar("cada texto, en español y en inglés (no vacío y en UTF-8 válido)", malos == 0);

    bool fuera = texto_de(TX_N) && !texto_de(TX_N)[0] && texto_de((IdTexto)60000) && !texto_de((IdTexto)60000)[0] &&
                 !texto_idioma((IdTexto)60000, IDIOMA_EN)[0];
    comprobar("un número fuera de la tabla da \"\" (nunca nullptr)", fuera);

    bool sigue_es = true, sigue_en = true;
    for (unsigned i = 0; i < (unsigned)TX_N; i++)
        if (texto_de((IdTexto)i) != texto_idioma((IdTexto)i, IDIOMA_ES)) sigue_es = false;
    idioma_poner(IDIOMA_EN);
    comprobar("se cambia a inglés", idioma_actual() == IDIOMA_EN);
    for (unsigned i = 0; i < (unsigned)TX_N; i++)
        if (texto_de((IdTexto)i) != texto_idioma((IdTexto)i, IDIOMA_EN)) sigue_en = false;
    comprobar("TXT() da el texto del idioma puesto (español y luego inglés)", sigue_es && sigue_en);
    idioma_poner((Idioma)7);
    comprobar("un idioma que no existe deja el español", idioma_actual() == IDIOMA_ES);
    idioma_poner(IDIOMA_ES);

    // Fechas: el sábado 5 de diciembre de 2026, en cada estilo y en los dos idiomas.
    static const char *const ES[] = {"5 dic", "5 dic 2026", "5 de diciembre de 2026", "diciembre de 2026",
                                     "Sábado, 5 de diciembre", "sábado, 5 de diciembre de 2026",
                                     "sábado 5 de diciembre de 2026"};
    static const char *const EN[] = {"Dec 5", "Dec 5, 2026", "December 5, 2026", "December 2026",
                                     "Saturday, December 5", "Saturday, December 5, 2026",
                                     "Saturday, December 5, 2026"};
    char b[64];
    for (int idioma = 0; idioma < 2; idioma++) {
        idioma_poner(idioma ? IDIOMA_EN : IDIOMA_ES);
        bool bien = true;
        for (int e = 0; e <= (int)FECHA_SEMANA_ANYO_SIN_COMA; e++) {
            idioma_fecha(b, sizeof(b), (EstiloFecha)e, 2026, 12, 5, 6);
            if (strcmp(b, idioma ? EN[e] : ES[e])) {
                printf("    estilo %d: «%s»\n", e, b);
                bien = false;
            }
        }
        comprobar(idioma ? "fechas en inglés (Dec 5, 2026…)" : "fechas en español (5 dic 2026…)", bien);
    }
    idioma_poner(IDIOMA_ES);
    char corto[6];
    idioma_fecha(corto, sizeof(corto), FECHA_LARGA_ANYO, 2026, 12, 5);
    comprobar("fecha en un hueco pequeño: se corta sin pasarse", !strcmp(corto, "5 de "));
    comprobar("mes, día y letra fuera de rango: «?»", !strcmp(idioma_mes(0), "?") && !strcmp(idioma_mes(13), "?") &&
                                                          !strcmp(idioma_mes_corto(13), "?") &&
                                                          !strcmp(idioma_dia_semana(7), "?") &&
                                                          !strcmp(idioma_dia_letra(-1), "?"));
    bool letras = !strcmp(idioma_dia_letra(0), "L") && !strcmp(idioma_dia_letra(2), "X") &&
                  !strcmp(idioma_dia_letra(6), "D") && idioma_coma_decimal() == ',';
    idioma_poner(IDIOMA_EN);
    letras = letras && !strcmp(idioma_dia_letra(0), "M") && !strcmp(idioma_dia_letra(2), "W") &&
             !strcmp(idioma_dia_letra(6), "S") && idioma_coma_decimal() == '.' && !strcmp(idioma_mes(1), "January");
    idioma_poner(IDIOMA_ES);
    comprobar("letras del calendario y coma decimal en cada idioma", letras);

    // Las pruebas de Diagnóstico → «Idioma» (autoprueba_idioma.cpp), con la pantalla en cada idioma.
    for (int i = 0; i < IDIOMA_N; i++) {
        idioma_poner((Idioma)i);
        for (size_t k = 0; k < N_PRUEBAS_IDIOMA; k++) {
            char d[200] = "";
            bool ok = PRUEBAS_IDIOMA[k].fn(d, sizeof(d));
            printf("  %s P-IDI-%02u %s — %s\n", ok ? "OK " : "MAL", (unsigned)k + 1, texto_de(PRUEBAS_IDIOMA[k].nombre), d);
            comprobar(texto_de(PRUEBAS_IDIOMA[k].nombre), ok && idioma_actual() == (Idioma)i);
        }
    }
    idioma_poner(IDIOMA_ES);

    if (s_mal) {
        printf("FALLAN %d de %d\n", s_mal, s_bien + s_mal);
        return 1;
    }
    printf("TODO BIEN: %d de %d\n", s_bien, s_bien);
    return 0;
}
