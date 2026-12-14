// idioma.cpp — El idioma de los textos, las fechas y los decimales (ver idioma.h).
#include "idioma.h"
#include <stdio.h>

static Idioma s_idioma = IDIOMA_ES;   // hasta leer la NVS: español

Idioma idioma_actual()
{
    return s_idioma;
}

void idioma_poner(Idioma idioma)
{
    s_idioma = idioma == IDIOMA_EN ? IDIOMA_EN : IDIOMA_ES;
}

static const IdTexto MESES[12] = {TX_MES_ENERO,      TX_MES_FEBRERO, TX_MES_MARZO,     TX_MES_ABRIL,
                                  TX_MES_MAYO,       TX_MES_JUNIO,   TX_MES_JULIO,     TX_MES_AGOSTO,
                                  TX_MES_SEPTIEMBRE, TX_MES_OCTUBRE, TX_MES_NOVIEMBRE, TX_MES_DICIEMBRE};
static const IdTexto MESES_CORTOS[12] = {TX_MES_CORTO_ENE, TX_MES_CORTO_FEB, TX_MES_CORTO_MAR, TX_MES_CORTO_ABR,
                                         TX_MES_CORTO_MAY, TX_MES_CORTO_JUN, TX_MES_CORTO_JUL, TX_MES_CORTO_AGO,
                                         TX_MES_CORTO_SEP, TX_MES_CORTO_OCT, TX_MES_CORTO_NOV, TX_MES_CORTO_DIC};
static const IdTexto DIAS[7] = {TX_DIA_DOMINGO, TX_DIA_LUNES,   TX_DIA_MARTES, TX_DIA_MIERCOLES,
                                TX_DIA_JUEVES,  TX_DIA_VIERNES, TX_DIA_SABADO};
static const IdTexto LETRAS[7] = {TX_DIA_LETRA_LUNES,  TX_DIA_LETRA_MARTES,  TX_DIA_LETRA_MIERCOLES,
                                  TX_DIA_LETRA_JUEVES, TX_DIA_LETRA_VIERNES, TX_DIA_LETRA_SABADO,
                                  TX_DIA_LETRA_DOMINGO};

const char *idioma_mes(int mes) { return mes >= 1 && mes <= 12 ? texto_de(MESES[mes - 1]) : "?"; }

const char *idioma_mes_corto(int mes) { return mes >= 1 && mes <= 12 ? texto_de(MESES_CORTOS[mes - 1]) : "?"; }

const char *idioma_dia_semana(int wday) { return wday >= 0 && wday < 7 ? texto_de(DIAS[wday]) : "?"; }

const char *idioma_dia_letra(int i) { return i >= 0 && i < 7 ? texto_de(LETRAS[i]) : "?"; }

const char *idioma_fecha(char *b, size_t n, EstiloFecha estilo, int anyo, int mes, int dia, int wday)
{
    if (!b || !n) return "";
    const char *m = idioma_mes(mes), *mc = idioma_mes_corto(mes), *s = idioma_dia_semana(wday);
    if (s_idioma == IDIOMA_EN) {
        switch (estilo) {
        case FECHA_CORTA: snprintf(b, n, NO_T("%s %d"), mc, dia); break;
        case FECHA_CORTA_ANYO: snprintf(b, n, NO_T("%s %d, %d"), mc, dia, anyo); break;
        case FECHA_LARGA_ANYO: snprintf(b, n, NO_T("%s %d, %d"), m, dia, anyo); break;
        case FECHA_MES_ANYO: snprintf(b, n, NO_T("%s %d"), m, anyo); break;
        case FECHA_SEMANA: snprintf(b, n, NO_T("%s, %s %d"), s, m, dia); break;
        default: snprintf(b, n, NO_T("%s, %s %d, %d"), s, m, dia, anyo); break;
        }
        return b;
    }
    switch (estilo) {
    case FECHA_CORTA: snprintf(b, n, NO_T("%d %s"), dia, mc); break;
    case FECHA_CORTA_ANYO: snprintf(b, n, NO_T("%d %s %d"), dia, mc, anyo); break;
    case FECHA_LARGA_ANYO: snprintf(b, n, NO_T("%d de %s de %d"), dia, m, anyo); break;
    case FECHA_MES_ANYO: snprintf(b, n, NO_T("%s de %d"), m, anyo); break;
    case FECHA_SEMANA:
        snprintf(b, n, NO_T("%s, %d de %s"), s, dia, m);
        if (b[0] >= 'a' && b[0] <= 'z') b[0] = (char)(b[0] - 'a' + 'A');   // «Sábado» (los días empiezan en ASCII)
        break;
    case FECHA_SEMANA_ANYO: snprintf(b, n, NO_T("%s, %d de %s de %d"), s, dia, m, anyo); break;
    default: snprintf(b, n, NO_T("%s %d de %s de %d"), s, dia, m, anyo); break;
    }
    return b;
}

char idioma_coma_decimal() { return s_idioma == IDIOMA_EN ? '.' : ','; }
char idioma_separador_miles() { return s_idioma == IDIOMA_EN ? ',' : ' '; }
