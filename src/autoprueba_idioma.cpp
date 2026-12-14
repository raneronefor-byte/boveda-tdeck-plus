// autoprueba_idioma.cpp — Pruebas de los dos idiomas: Diagnóstico → «Idioma» y «Probarlo todo».
// Sin Arduino: también se prueban en la Raspberry Pi (pruebas/prueba_textos.sh, en los dos idiomas).
// Todos los textos, en español y en inglés, con los mismos huecos (%d, %s…) y los mismos códigos de error;
// fechas y números según el idioma; los errores técnicos, con su código en los dos. Deja el idioma como estaba.
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "autoprueba.h"
#include "errores.h"
#include "idioma.h"
#include "textos.h"

namespace {
__attribute__((format(printf, 3, 4))) bool mal(char *d, size_t n, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(d, n, fmt, ap);
    va_end(ap);
    return false;
}

// Los huecos de printf, en orden y sin el texto: «%d %s %.1f» → «d s .1f». (%% no cuenta.)
void huecos(const char *t, char *out, size_t n)
{
    size_t u = 0;
    for (const char *p = t; *p && u + 2 < n; p++) {
        if (*p != '%') continue;
        p++;
        if (*p == '%') continue;
        const char *q = p;
        while (*q && strchr("-+#0123456789.lhzjt", *q)) q++;
        if (!*q || !strchr("diouxXcsfeEgGp", *q)) continue;   // un «%» suelto (no es un hueco)
        for (; p <= q && u + 2 < n; p++) out[u++] = *p;
        out[u++] = ' ';
        p = q;
    }
    out[u] = 0;
}

// El código E-ZONA-NN de un texto (delante o entre paréntesis detrás): «E-SD-04». false si no lleva.
bool codigo_de(const char *t, char *out, size_t n)
{
    for (const char *p = strstr(t, "E-"); p; p = strstr(p + 1, "E-")) {
        if (p != t && p[-1] != ' ' && p[-1] != '(') continue;
        const char *q = p + 2;
        while (*q >= 'A' && *q <= 'Z') q++;
        if (q == p + 2 || q[0] != '-' || q[1] < '0' || q[1] > '9' || q[2] < '0' || q[2] > '9') continue;
        size_t l = (size_t)(q + 3 - p);
        if (l >= n) return false;
        memcpy(out, p, l);
        out[l] = 0;
        return true;
    }
    return false;
}

bool t_todos(char *d, size_t n)
{
    for (unsigned i = 0; i < TX_N; i++) {
        const char *es = texto_idioma((IdTexto)i, IDIOMA_ES), *en = texto_idioma((IdTexto)i, IDIOMA_EN);
        if (!es || !en || (es[0] && !en[0]) || (!es[0] && en[0])) return mal(d, n, TXT(EL_TEXTO_N_FALTA_EN_UN_IDIOMA), i);
    }
    snprintf(d, n, TXT(TEXTOS_EN_ESPANOL_Y_EN_INGLES), (unsigned)TX_N);
    return true;
}

bool t_huecos(char *d, size_t n)
{
    char a[64], b[64];
    for (unsigned i = 0; i < TX_N; i++) {
        huecos(texto_idioma((IdTexto)i, IDIOMA_ES), a, sizeof(a));
        huecos(texto_idioma((IdTexto)i, IDIOMA_EN), b, sizeof(b));
        if (strcmp(a, b)) return mal(d, n, TXT(EL_TEXTO_N_NO_TIENE_LOS_MISMOS), i, a, b);
    }
    snprintf(d, n, TXT(LOS_MISMOS_HUECOS_EN_LOS_DOS));
    return true;
}

bool t_codigos(char *d, size_t n)
{
    unsigned cuantos = 0;
    char a[16], b[16], c[16];
    for (unsigned i = 0; i < TX_N; i++) {
        bool hay = codigo_de(texto_idioma((IdTexto)i, IDIOMA_ES), a, sizeof(a));
        bool hay_en = codigo_de(texto_idioma((IdTexto)i, IDIOMA_EN), b, sizeof(b));
        if (hay != hay_en || (hay && strcmp(a, b))) return mal(d, n, TXT(EL_CODIGO_DEL_TEXTO_N_NO_ES_EL), i);
        if (!hay) continue;
        cuantos++;
        for (unsigned j = i + 1; j < TX_N; j++)
            if (codigo_de(texto_idioma((IdTexto)j, IDIOMA_ES), c, sizeof(c)) && !strcmp(a, c))
                return mal(d, n, TXT(EL_CODIGO_ESTA_EN_DOS_TEXTOS), a);
    }
    snprintf(d, n, TXT(CODIGOS_DE_ERROR_CADA_UNO_EN_UN), cuantos);
    return true;
}

bool t_formatos(char *d, size_t n)
{
    const Idioma antes = idioma_actual();
    char f[64];
    bool ok = true;
    idioma_poner(IDIOMA_EN);
    ok = ok && !strcmp(idioma_fecha(f, sizeof(f), FECHA_LARGA_ANYO, 2026, 12, 5), NO_T("December 5, 2026"));
    ok = ok && idioma_coma_decimal() == '.' && idioma_separador_miles() == ',';
    ok = ok && !strcmp(texto_de(TX_MES_ENERO), NO_T("January"));
    idioma_poner(IDIOMA_ES);
    ok = ok && !strcmp(idioma_fecha(f, sizeof(f), FECHA_LARGA_ANYO, 2026, 12, 5), NO_T("5 de diciembre de 2026"));
    ok = ok && idioma_coma_decimal() == ',' && idioma_separador_miles() == ' ';
    ok = ok && !strcmp(texto_de(TX_MES_ENERO), NO_T("enero"));
    idioma_poner(antes);
    if (!ok) return mal(d, n, TXT(LAS_FECHAS_O_LOS_NUMEROS_NO));
    snprintf(d, n, TXT(FECHAS_Y_NUMEROS_SEGUN_EL_IDIOMA));
    return true;
}

bool t_errores(char *d, size_t n)
{
    const Idioma antes = idioma_actual();
    ErrorTecnico e = {1, ERR_ERRNO, TX_SD_ESCRIBIR, 28, 0};
    char es[160], en[160], ce[16], ci[16];
    idioma_poner(IDIOMA_ES);
    err_texto(e, es, sizeof(es));
    idioma_poner(IDIOMA_EN);
    err_texto(e, en, sizeof(en));
    idioma_poner(antes);
    if (!codigo_de(es, ce, sizeof(ce)) || !codigo_de(en, ci, sizeof(ci)) || strcmp(ce, ci) || !strcmp(es, en))
        return mal(d, n, TXT(UN_ERROR_TECNICO_NO_LLEVA_EL_MISMO));
    snprintf(d, n, TXT(UN_ERROR_TECNICO_LLEVA_EL_MISMO), ce);
    return true;
}
}  // namespace

const Prueba PRUEBAS_IDIOMA[] = {
    {TX_TODOS_LOS_TEXTOS_EN_LOS_DOS, PR_CRITICA, t_todos},
    {TX_LOS_MISMOS_HUECOS_D_S_EN_LOS, 0, t_huecos},
    {TX_LOS_MISMOS_CODIGOS_DE_ERROR, 0, t_codigos},
    {TX_FECHAS_Y_NUMEROS_EN_CADA, 0, t_formatos},
    {TX_ERRORES_TECNICOS_EN_LOS_DOS, 0, t_errores},
};
const size_t N_PRUEBAS_IDIOMA = sizeof(PRUEBAS_IDIOMA) / sizeof(PRUEBAS_IDIOMA[0]);
