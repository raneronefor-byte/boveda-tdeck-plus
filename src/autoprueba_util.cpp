// autoprueba_util.cpp — Pruebas de los cálculos de las Utilidades (Fase 5). Las mismas en la
// Raspberry Pi (pruebas/prueba_utilidades.sh) y en el T-Deck (Diagnóstico → «Utilidades» y
// «Probarlo todo»). Los valores esperados se sacaron con otra implementación (Python: hmac,
// base64, math y el método completo de la NOAA) o vienen de las RFC.
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "autoprueba.h"
#include "bateria.h"
#include "crypto.h"
#include "idioma.h"
#include "memoria.h"
#include "textos.h"
#include "utilidades.h"

__attribute__((format(printf, 3, 4))) static bool mal(char *d, size_t n, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(d, n, fmt, ap);
    va_end(ap);
    return false;
}

static bool cerca(double a, double b, double tol) { return fabs(a - b) <= tol; }

// Un número esperado escrito con coma decimal («2,5»), con el separador decimal del idioma («2,5» · «2.5»).
static void con_separador(const char *esperado, char *out, size_t n)
{
    snprintf(out, n, "%s", esperado);
    for (char *q = out; *q; q++)
        if (*q == ',') *q = idioma_coma_decimal();
}

// --- 1. Calculadora ------------------------------------------------------------------------------------
struct CasoCalc { const char *expr; bool grados; double esperado; };

static bool probar_calc(const CasoCalc *c, size_t k, char *d, size_t n)
{
    for (size_t i = 0; i < k; i++) {
        double r = 0;
        char e[80];
        if (!calc_evaluar(c[i].expr, c[i].grados, &r, e, sizeof(e)))
            return mal(d, n, TXT(DIO_ERROR), c[i].expr, e);
        if (!cerca(r, c[i].esperado, 1e-9 * (1 + fabs(c[i].esperado))))
            return mal(d, n, TXT(DEBERIA_SER), c[i].expr, r, c[i].esperado);
    }
    snprintf(d, n, TXT(OPERACIONES_EXACTAS), (unsigned)k);
    return true;
}

static bool t_calc_basica(char *d, size_t n)
{
    static const CasoCalc C[] = {
        {"2+3*4", false, 14},   {"(2+3)×4", false, 20},  {"10÷4", false, 2.5},  {"2^3^2", false, 512},
        {"-2^2", false, -4},    {"7-2-1", false, 4},     {"2^-1", false, 0.5},  {"3,5+1,5", false, 5},
        {"1.25*4", false, 5},   {"-(3-5)", false, 2},    {" 2 + 2 ", false, 4}, {"100−1", false, 99},
    };
    return probar_calc(C, sizeof(C) / sizeof(C[0]), d, n);
}

static bool t_calc_cientifica(char *d, size_t n)
{
    static const CasoCalc C[] = {
        {"sqrt(2)", false, 1.4142135623730951}, {"√16", false, 4},      {"sin(30)", true, 0.5},
        {"cos(pi)", false, -1},                 {"tan(45)", true, 1},   {"log(1000)", false, 3},
        {"ln(e)", false, 1},                    {"5!", false, 120},     {"50%*200", false, 100},
        {"asin(1)", true, 90},                  {"sin(180)", true, 0},  {"2*π", false, 6.283185307179586},
        {"abs(-7)", false, 7},                  {"exp(0)", false, 1},   {"cos(90)", true, 0},
    };
    return probar_calc(C, sizeof(C) / sizeof(C[0]), d, n);
}

static bool t_calc_errores(char *d, size_t n)
{
    // Cada error, con su explicación exacta (en el idioma elegido: la de utilidades.cpp).
    struct Caso { const char *expr; bool grados; IdTexto error; };
    static const Caso C[] = {
        {"1/0", false, TX_DIVISION_POR_CERO},
        {"sqrt(-1)", false, TX_RAIZ_DE_UN_NUMERO_NEGATIVO},
        {"2+", false, TX_LA_EXPRESION_ESTA_INCOMPLETA},
        {"(2", false, TX_FALTA_CERRAR_UN_PARENTESIS},
        {"2)", false, TX_SOBRA_UN_PARENTESIS},
        {"2 3", false, TX_FALTA_UN_SIGNO_ENTRE_DOS_NUMEROS},
        {"foo(2)", false, TX_FUNCION_DESCONOCIDA},
        {"log(0)", false, TX_EL_LOGARITMO_SOLO_EXISTE_PARA},
        {"tan(90)", true, TX_LA_TANGENTE_DE_90_NO_EXISTE},
        {"171!", false, TX_EL_FACTORIAL_ES_PARA_ENTEROS_DE},
        {"", false, TX_ESCRIBE_UNA_OPERACION},
        {"2$3", false, TX_FALTA_UN_SIGNO_ENTRE_DOS_NUMEROS},   // tras el 2, un signo que no es una operación
        {"2+$3", false, TX_HAY_UN_SIGNO_QUE_NO_SE_ENTIENDE},   // donde va un número, un signo raro
    };
    for (const Caso &c : C) {
        double r;
        char e[100] = "";
        if (calc_evaluar(c.expr, c.grados, &r, e, sizeof(e))) return mal(d, n, TXT(NO_DIO_ERROR), c.expr);
        if (strcmp(e, texto_de(c.error))) return mal(d, n, TXT(EXPLICA_ESPERABA), c.expr, e, texto_de(c.error));
    }
    snprintf(d, n, TXT(ERRORES_EXPLICADOS_DIVISION_POR), (unsigned)(sizeof(C) / sizeof(C[0])));
    return true;
}

static bool t_calc_formato(char *d, size_t n)
{
    struct Caso { double v; const char *txt; };
    static const Caso C[] = {{14, "14"},          {2.5, "2,5"},         {1.0 / 3, "0,3333333333"}, {1e20, "1e20"},
                             {0.0000015, "1,5e-6"}, {-0.0, "0"},        {-12.75, "-12,75"},        {1234567, "1234567"}};
    char b[32], esperado[32];
    for (const Caso &c : C) {
        calc_formatear(c.v, b, sizeof(b));
        con_separador(c.txt, esperado, sizeof(esperado));
        if (strcmp(b, esperado)) return mal(d, n, TXT(SE_ESCRIBE_DEBERIA_SER), c.v, b, esperado);
    }
    snprintf(d, n, TXT(CON_COMA_DECIMAL_2_5_0));
    return true;
}

// --- 2. Calendario -------------------------------------------------------------------------------------
static bool t_cal_bisiestos(char *d, size_t n)
{
    if (!cal_bisiesto(2024) || cal_bisiesto(2026) || cal_bisiesto(1900) || !cal_bisiesto(2000) || cal_bisiesto(2100))
        return mal(d, n, TXT(ANOS_BISIESTOS_MAL_2024_SI_2026));
    if (cal_dias_mes(2024, 2) != 29 || cal_dias_mes(2026, 2) != 28 || cal_dias_mes(2026, 4) != 30 ||
        cal_dias_mes(2026, 12) != 31)
        return mal(d, n, TXT(DIAS_DE_CADA_MES_MAL));
    struct Caso { int y, m, d, w; };
    static const Caso C[] = {{2026, 12, 5, 5}, {2000, 1, 1, 5}, {2024, 2, 29, 3}, {1970, 1, 1, 3}, {2026, 12, 7, 0}};
    for (const Caso &c : C)
        if (cal_dia_semana(c.y, c.m, c.d) != c.w)
            return mal(d, n, TXT(NO_SALE), c.y, c.m, c.d, cal_nombre_dia(c.w));
    snprintf(d, n, TXT(N_5_DE_DICIEMBRE_DE_2026), cal_nombre_dia(cal_dia_semana(2026, 12, 5)));
    return true;
}

static bool t_cal_pascua(char *d, size_t n)
{
    struct Caso { int y, m, d; };
    static const Caso C[] = {{2000, 4, 23}, {2008, 3, 23}, {2011, 4, 24}, {2024, 3, 31},
                             {2025, 4, 20}, {2026, 4, 5},  {2027, 3, 28}, {2038, 4, 25}};
    for (const Caso &c : C) {
        int m, dd;
        cal_pascua(c.y, &m, &dd);
        if (m != c.m || dd != c.d) return mal(d, n, TXT(PASCUA_DE_DEBERIA_SER), c.y, dd, m, c.d, c.m);
    }
    snprintf(d, n, TXT(N_8_ANOS_BIEN_2026_5_DE_ABRIL));
    return true;
}

static bool t_cal_festivos(char *d, size_t n)
{
    int k = 0;
    for (int m = 1; m <= 12; m++)
        for (int dd = 1; dd <= cal_dias_mes(2026, m); dd++)
            if (cal_festivo(2026, m, dd)) k++;
    if (k != 10) return mal(d, n, TXT(N_2026_TIENE_FIESTAS_NACIONALES), k);
    const char *vs = cal_festivo(2026, 4, 3);
    if (!vs || strcmp(vs, TXT(VIERNES_SANTO))) return mal(d, n, TXT(EL_VIERNES_SANTO_DE_2026_3_DE));
    if (cal_festivo(2026, 4, 2) || cal_festivo(2026, 12, 24)) return mal(d, n, TXT(SALE_FESTIVO_UN_DIA_QUE_NO_LO_ES));
    const char *c = cal_festivo(2026, 12, 6), *i = cal_festivo(2026, 12, 8);
    if (!c || !i || strcmp(c, TXT(DIA_DE_LA_CONSTITUCION)) || strcmp(i, TXT(INMACULADA_CONCEPCION)))
        return mal(d, n, TXT(FALTAN_EL_6_O_EL_8_DE_DICIEMBRE));
    snprintf(d, n, TXT(N_10_EN_2026_CON_EL_VIERNES_SANTO));
    return true;
}

static bool t_cal_fechas(char *d, size_t n)
{
    int y = 2026, m = 12, dd = 31;
    cal_sumar_dias(&y, &m, &dd, 1);
    if (y != 2027 || m != 1 || dd != 1) return mal(d, n, TXT(N_31_12_2026_1_DIA), y, m, dd);
    y = 2024, m = 2, dd = 28;
    cal_sumar_dias(&y, &m, &dd, 1);
    if (m != 2 || dd != 29) return mal(d, n, TXT(N_28_02_2024_1_DIA_NO_ES_EL_29));
    y = 2026, m = 3, dd = 1;
    cal_sumar_dias(&y, &m, &dd, -1);
    if (m != 2 || dd != 28) return mal(d, n, TXT(N_01_03_2026_1_DIA_NO_ES_EL_28_DE));
    int a, b, c;
    if (cal_fecha(2026, 12, 5) != 20261205 || !cal_desde_fecha(20261205, &a, &b, &c) || a != 2026 || b != 12 || c != 5)
        return mal(d, n, TXT(LA_FECHA_GUARDADA_AAAAMMDD_NO));
    if (cal_desde_fecha(20260230, &a, &b, &c) || cal_desde_fecha(20261301, &a, &b, &c))
        return mal(d, n, TXT(ACEPTA_FECHAS_QUE_NO_EXISTEN_30));
    snprintf(d, n, TXT(CAMBIOS_DE_MES_Y_DE_ANO));
    return true;
}

// --- 3. GPS ------------------------------------------------------------------------------------------
static bool t_geo_distancias(char *d, size_t n)
{
    struct Caso { const char *nombre; double a, b, c, e, km, rumbo; const char *card; };
    const Caso C[] = {   // sin static: los nombres y las direcciones, en el idioma de ahora
        {TXT(MADRID_BARCELONA), 40.4168, -3.7038, 41.3874, 2.1686, 505.0964, 75.75, "E"},
        {TXT(MADRID_SEVILLA), 40.4168, -3.7038, 37.3891, -5.9845, 390.2105, 211.10, TXT(RUMBO_SO)},
        {TXT(MADRID_BILBAO), 40.4168, -3.7038, 43.2630, -2.9350, 322.8237, 11.12, "N"},
        {TXT(N_100_M_AL_NORTE), 40.4168, -3.7038, 40.4177, -3.7038, 0.1001, 0.0, "N"},
    };
    for (const Caso &c : C) {
        double km = geo_distancia_m(c.a, c.b, c.c, c.e) / 1000.0, r = geo_rumbo(c.a, c.b, c.c, c.e);
        if (!cerca(km, c.km, c.km * 0.001 + 0.0005)) return mal(d, n, TXT(KM_DEBERIA_SER), c.nombre, km, c.km);
        if (!cerca(r, c.rumbo, 0.02)) return mal(d, n, TXT(RUMBO_DEBERIA_SER), c.nombre, r, c.rumbo);
        if (strcmp(geo_cardinal(r), c.card)) return mal(d, n, TXT(DIRECCION_DEBERIA_SER), c.nombre, geo_cardinal(r), c.card);
    }
    snprintf(d, n, TXT(MADRID_BARCELONA_505_1_KM_HACIA));
    return true;
}

static bool t_geo_textos(char *d, size_t n)
{
    double v = 0;
    if (!geo_leer("40,4168", true, &v) || !cerca(v, 40.4168, 1e-9)) return mal(d, n, TXT(NO_LEE_40_4168));
    if (!geo_leer("3,7038 O", false, &v) || !cerca(v, -3.7038, 1e-9)) return mal(d, n, TXT(NO_LEE_3_7038_O));
    if (!geo_leer("-3.7038", false, &v) || !cerca(v, -3.7038, 1e-9)) return mal(d, n, TXT(NO_LEE_3_7038));
    if (!geo_leer("40.4 N", true, &v) || !cerca(v, 40.4, 1e-9)) return mal(d, n, TXT(NO_LEE_40_4_N));
    if (!geo_leer("33,9° S", true, &v) || !cerca(v, -33.9, 1e-9)) return mal(d, n, TXT(NO_LEE_33_9_S));
    if (geo_leer("95", true, &v) || geo_leer("abc", true, &v) || geo_leer("40 E", true, &v) || geo_leer("-3 O", false, &v))
        return mal(d, n, TXT(ACEPTA_UNA_COORDENADA_IMPOSIBLE));
    char t[48];
    char esperado[48];
    geo_texto_coord(40.4168, -3.7038, t, sizeof(t));
    snprintf(esperado, sizeof(esperado), "40%c41680° %s  3%c70380° %s", idioma_coma_decimal(), TXT(RUMBO_N),
             idioma_coma_decimal(), TXT(RUMBO_O));
    if (strcmp(t, esperado)) return mal(d, n, TXT(COORDENADAS_ESCRITAS), t);
    struct Caso { double m; const char *txt; };
    static const Caso C[] = {{850, "850 m"}, {12345, NO_T("12,3 km")}, {505096, NO_T("505 km")}, {999.4, "999 m"}};
    for (const Caso &c : C) {
        geo_texto_distancia(c.m, t, sizeof(t));
        con_separador(c.txt, esperado, sizeof(esperado));
        if (strcmp(t, esperado)) return mal(d, n, TXT(M_SE_ESCRIBE_DEBERIA_SER), c.m, t, esperado);
    }
    snprintf(d, n, TXT(N_40_41680_N_3_70380_O_12_3_KM));
    return true;
}

// --- 4. Generador --------------------------------------------------------------------------------------------
static bool t_gen_claves(char *d, size_t n)
{
    static char vistas[200][21];
    const char *juegos[4] = {NO_T("ABCDEFGHIJKLMNOPQRSTUVWXYZ"), "abcdefghijklmnopqrstuvwxyz", "0123456789", "!#$%&*+-=?@_.:"};
    for (int k = 0; k < 200; k++) {
        if (!gen_clave(vistas[k], 20, 15, false)) return mal(d, n, TXT(NO_SE_PUDO_GENERAR_TRNG));
        if (strlen(vistas[k]) != 20) return mal(d, n, TXT(SALIO_UNA_DE_CARACTERES), (unsigned)strlen(vistas[k]));
        for (int j = 0; j < 4; j++)
            if (!strpbrk(vistas[k], juegos[j])) return mal(d, n, TXT(LE_FALTA_UN_JUEGO_DE_CARACTERES));
        for (int i = 0; i < 20; i++) {
            bool en = false;
            for (int j = 0; j < 4 && !en; j++) en = strchr(juegos[j], vistas[k][i]) != nullptr;
            if (!en) return mal(d, n, TXT(LLEVA_UN_CARACTER_QUE_NO_ES_DE));
        }
        for (int i = 0; i < k; i++)
            if (!strcmp(vistas[i], vistas[k])) return mal(d, n, TXT(SALIERON_DOS_IGUALES));
    }
    char c[GEN_LARGO_MAX + 1];
    for (int k = 0; k < 200; k++) {
        if (!gen_clave(c, 30, 15, true)) return mal(d, n, TXT(NO_SE_PUDO_GENERAR_SIN_PARECIDOS));
        if (strpbrk(c, NO_T("0Oo1lI"))) return mal(d, n, TXT(SIN_PARECIDOS_DEJA_0_O_O_1_L_O_I));
    }
    if (!gen_clave(c, GEN_LARGO_MIN, GEN_CIFRAS, false) || strlen(c) != 8 || !gen_clave(c, GEN_LARGO_MAX, 15, false) ||
        strlen(c) != 64)
        return mal(d, n, TXT(NO_RESPETA_LOS_LARGOS_DE_8_Y_64));
    if (gen_clave(c, 7, 15, false) || gen_clave(c, 20, 0, false)) return mal(d, n, TXT(ACEPTA_UN_LARGO_O_UNOS_JUEGOS));
    double b = gen_bits_clave(20, 15, false);
    if (!cerca(b, 20 * log2(76.0), 1e-9)) return mal(d, n, TXT(BITS_DE_20_CARACTERES), b);
    cripto_borrar(vistas, sizeof(vistas));
    cripto_borrar(c, sizeof(c));
    snprintf(d, n, TXT(N_200_DISTINTAS_CON_TODOS_LOS), b);
    return true;
}

// Opciones de «Sugerir» y de la web: largo, letras y números, y los símbolos
// (ninguno, solo - y _, todos o los que escriba él).
static bool solo_de(const char *c, const char *permitidos)
{
    for (; *c; c++)
        if (!strchr(permitidos, *c)) return false;
    return true;
}

static bool t_gen_opciones(char *d, size_t n)
{
    static const char LETRAS[] = NO_T("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789");
    char c[GEN_SALIDA_MAX], perm[128];
    OpcionesGen o;
    o.largo = 16;
    o.simbolos = GEN_SIM_GUIONES;
    snprintf(perm, sizeof(perm), "%s-_", LETRAS);
    for (int k = 0; k < 200; k++) {
        if (!gen_con_opciones(c, sizeof(c), o)) return mal(d, n, TXT(NO_SE_PUDO_GENERAR_TRNG));
        if (strlen(c) != 16 || !solo_de(c, perm) || !strpbrk(c, "-_") || !strpbrk(c, "0123456789") ||
            !strpbrk(c, NO_T("ABCDEFGHIJKLMNOPQRSTUVWXYZ")) || !strpbrk(c, "abcdefghijklmnopqrstuvwxyz"))
            return mal(d, n, TXT(CON_SALIO_UNA_QUE_NO_VALE_LARGO), (unsigned)strlen(c));
    }
    o.simbolos = GEN_SIM_NINGUNO;
    o.juegos = GEN_MINUS | GEN_CIFRAS;
    for (int k = 0; k < 100; k++) {
        if (!gen_con_opciones(c, sizeof(c), o)) return mal(d, n, TXT(NO_SE_PUDO_GENERAR_SIN_SIMBOLOS));
        if (!solo_de(c, "abcdefghijklmnopqrstuvwxyz0123456789")) return mal(d, n, TXT(NINGUNO_O_SIN_ABC_DEJA_OTRA_COSA));
    }
    o.simbolos = GEN_SIM_MIOS;
    o.juegos = GEN_MAYUS | GEN_MINUS | GEN_CIFRAS;
    snprintf(o.mios, sizeof(o.mios), "%s", "!?");
    snprintf(perm, sizeof(perm), "%s!?", LETRAS);
    for (int k = 0; k < 100; k++) {
        if (!gen_con_opciones(c, sizeof(c), o)) return mal(d, n, TXT(NO_SE_PUDO_GENERAR_CON_LOS_MIOS));
        if (!solo_de(c, perm) || !strpbrk(c, "!?")) return mal(d, n, TXT(CON_LOS_MIOS_SALIO_OTRO_SIMBOLO));
    }
    char m[GEN_MIOS_MAX + 1];
    if (gen_simbolos_limpiar(NO_T("aa--1 _\xC3\xB1_!!\t"), m, sizeof(m)) != 3 || strcmp(m, "-_!"))
        return mal(d, n, TXT(LOS_MIOS_NO_SE_LIMPIA_BIEN), m);
    snprintf(o.mios, sizeof(o.mios), "%s", NO_T("abc 12"));
    if (!gen_opciones_problema(o) || gen_con_opciones(c, sizeof(c), o))
        return mal(d, n, TXT(LOS_MIOS_SIN_NINGUN_SIMBOLO));
    o.simbolos = GEN_SIM_GUIONES;
    double b = gen_bits_opciones(o);
    if (!cerca(b, 16 * log2(64.0), 1e-9)) return mal(d, n, TXT(BITS_DE_16_CARACTERES_CON_Y), b);
    o.largo = 3;
    gen_opciones_arreglar(o);
    if (o.largo != GEN_LARGO_MIN) return mal(d, n, TXT(UN_LARGO_DE_3_NO_SE_ARREGLA_A_8));
    o.frase = 1;
    o.palabras = 4;
    o.sep = '.';
    int puntos = 0;
    if (!gen_con_opciones(c, sizeof(c), o)) return mal(d, n, TXT(NO_SE_PUDO_GENERAR_LA_FRASE));
    for (const char *q = c; *q; q++) puntos += *q == '.';
    if (puntos != 3) return mal(d, n, TXT(LA_FRASE_DE_4_PALABRAS_NO_TIENE));
    cripto_borrar(c, sizeof(c));
    snprintf(d, n, TXT(SIN_SIMBOLOS_Y_LOS_MIOS_SOLO_LO), b);
    return true;
}

// Una lista de palabras (la española o la inglesa, V4): de 3 a 9 letras a-z, en orden y sin repetir.
static bool lista_bien(const char *const *lista, uint16_t np, char *d, size_t n)
{
    if (np < 1000) return mal(d, n, TXT(LA_LISTA_SOLO_TIENE_PALABRAS), (unsigned)np);
    for (uint16_t i = 0; i < np; i++) {
        const char *w = lista[i];
        size_t l = strlen(w);
        if (l < 3 || l > 9) return mal(d, n, TXT(NO_TIENE_DE_3_A_9_LETRAS), w);
        for (size_t k = 0; k < l; k++)
            if (w[k] < 'a' || w[k] > 'z') return mal(d, n, TXT(LLEVA_ALGO_QUE_NO_ES_A_Z), w);
        if (i && strcmp(lista[i - 1], w) >= 0) return mal(d, n, TXT(LISTA_DESORDENADA_O_REPETIDA_EN), w);
    }
    return true;
}

static bool t_gen_frases(char *d, size_t n)
{
    if (!lista_bien(PALABRAS_ES, N_PALABRAS_ES, d, n) || !lista_bien(PALABRAS_EN, N_PALABRAS_EN, d, n)) return false;
    // Las frases salen con la lista del idioma de ahora.
    uint16_t np = 0;
    const char *const *lista = gen_palabras(&np);
    if (lista != (idioma_actual() == IDIOMA_EN ? PALABRAS_EN : PALABRAS_ES))
        return mal(d, n, TXT(LAS_FRASES_NO_USAN_LA_LISTA_DEL));
    char f[160];
    for (int k = 0; k < 50; k++) {
        if (!gen_frase(f, sizeof(f), 6, '-', false, false)) return mal(d, n, TXT(NO_SE_PUDO_GENERAR_TRNG));
        int palabras = 0;
        char copia[160];
        snprintf(copia, sizeof(copia), "%s", f);
        for (char *t = strtok(copia, "-"); t; t = strtok(nullptr, "-")) {
            bool esta = false;
            for (uint16_t i = 0; i < np && !esta; i++) esta = !strcmp(lista[i], t);
            if (!esta) return mal(d, n, TXT(NO_ESTA_EN_LA_LISTA), t);
            palabras++;
        }
        if (palabras != 6) return mal(d, n, TXT(SALIERON_PALABRAS_DEBERIAN_SER_6), palabras);
    }
    if (!gen_frase(f, sizeof(f), 4, ' ', true, true)) return mal(d, n, TXT(NO_SE_PUDO_GENERAR_CON));
    size_t l = strlen(f);
    if (f[0] < 'A' || f[0] > 'Z' || l < 3 || f[l - 1] < '0' || f[l - 1] > '9' || f[l - 2] < '0' || f[l - 2] > '9' ||
        f[l - 3] != ' ')
        return mal(d, n, TXT(CON_MAYUSCULAS_Y_NUMERO_SALIO), f);
    if (gen_frase(f, 10, 6, '-', false, false)) return mal(d, n, TXT(DICE_QUE_CABE_EN_UN_SITIO));
    double b = gen_bits_frase(6, false);
    cripto_borrar(f, sizeof(f));
    snprintf(d, n, TXT(PALABRAS_6_PALABRAS_BITS), (unsigned)np, b);
    return true;
}

// «Fácil de recordar» (V3): 5 palabras de la lista con mayúscula, puntos y 2 cifras; solo letras,
// cifras y puntos (sale igual con teclado español o inglés); al menos 60 bits: la lista tiene 2048 palabras.
static bool t_gen_facil(char *d, size_t n)
{
    if (N_PALABRAS_ES != 2048) return mal(d, n, TXT(LA_LISTA_TIENE_PALABRAS_DEBEN), (unsigned)N_PALABRAS_ES);
    if (N_PALABRAS_EN != 2048) return mal(d, n, TXT(LA_LISTA_TIENE_PALABRAS_DEBEN), (unsigned)N_PALABRAS_EN);
    double b = gen_bits_facil();
    if (b < 60) return mal(d, n, TXT(SOLO_BITS_DEBEN_SER_60_O_MAS), b);
    if (!cerca(b, 5 * 11 + log2(100.0), 1e-9)) return mal(d, n, TXT(BITS_MAL_CALCULADOS), b);
    char f[GEN_SALIDA_MAX];
    for (int k = 0; k < 200; k++) {
        if (!gen_facil(f, sizeof(f))) return mal(d, n, TXT(NO_SE_PUDO_GENERAR_TRNG));
        if (!gen_facil_valida(f)) return mal(d, n, TXT(NO_SALE_COMO_CABALLO_PUERTA_NUBE));
        if (strspn(f, NO_T("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789.")) != strlen(f))
            return mal(d, n, TXT(LLEVA_ALGO_QUE_NO_ES_LETRA_CIFRA));
    }
    // Las opciones de la bóveda en modo «fácil» dan lo mismo (y los modos raros se arreglan).
    OpcionesGen o;
    o.frase = GEN_MODO_FACIL;
    if (!gen_con_opciones(f, sizeof(f), o) || !gen_facil_valida(f)) return mal(d, n, TXT(CON_EL_MODO_FACIL_NO_SALE_IGUAL));
    if (!cerca(gen_bits_opciones(o), b, 1e-9) || gen_opciones_problema(o)) return mal(d, n, TXT(EL_MODO_FACIL_DA_OTROS_BITS));
    o.frase = 9;
    gen_opciones_arreglar(o);
    if (o.frase > GEN_MODO_FACIL) return mal(d, n, TXT(UN_MODO_DESCONOCIDO_NO_SE));
    // Y la comprobación no se deja engañar.
    if (!gen_facil_valida(NO_T("Caballo.Puerta.Nube.Lento.Mar.27"))) return mal(d, n, TXT(NO_DA_POR_BUENA_CABALLO_PUERTA));
    if (!gen_facil_valida(NO_T("Horse.Door.Cloud.Slow.Sea.27"))) return mal(d, n, TXT(NO_DA_POR_BUENA_HORSE_DOOR));
    // (la última: palabras de las dos listas mezcladas)
    const char *malas[] = {NO_T("Caballo.Puerta.Nube.Lento.Mar"), "caballo.Puerta.Nube.Lento.Mar.27", NO_T("Caballo.Puerta.Nube.Lento.Mar.2"),
                           NO_T("Caballo.Puerta.Nube.Lento.27"), NO_T("Caballo.Puerta.Nube.Lento.Mar.Sol.27"),
                           NO_T("Caballo-Puerta-Nube-Lento-Mar-27"), NO_T("Xqzt.Puerta.Nube.Lento.Mar.27"),
                           NO_T("Caballo.Door.Nube.Slow.Mar.27")};
    for (const char *m : malas)
        if (gen_facil_valida(m)) return mal(d, n, TXT(DA_POR_BUENA), m);
    cripto_borrar(f, sizeof(f));
    snprintf(d, n, TXT(N_2048_PALABRAS_5_CON_MAYUSCULA), b);
    return true;
}

// Las pruebas de azar usan límites con p = 0,001: un generador perfecto se pasa 1 vez de cada 1000 por pura
// mala suerte. Para que eso no dé un «HAY FALLOS» falso, si se pasa se repite UNA vez con tiradas nuevas y
// solo falla si se pasa las dos (un generador perfecto: 1 vez de cada millón; uno con sesgo, casi siempre).
static const int INTENTOS_AZAR = 2;

// Chi cuadrado de 'tiradas' números en [0, k) (sin sesgo por el muestreo por rechazo).
static bool chi2(uint32_t k, uint32_t tiradas, double limite, double *x, char *d, size_t n)
{
    double s = 0;
    for (int intento = 0; intento < INTENTOS_AZAR; intento++) {
        uint32_t cuenta[100] = {0};
        for (uint32_t i = 0; i < tiradas; i++) {
            uint32_t r;
            if (!azar_menor(k, &r) || r >= k) return mal(d, n, TXT(EL_TRNG_NO_RESPONDE_O_SE_SALE));
            cuenta[r]++;
        }
        azar_borrar();
        double esp = (double)tiradas / k;
        s = 0;
        for (uint32_t i = 0; i < k; i++) s += (cuenta[i] - esp) * (cuenta[i] - esp) / esp;
        if (s <= limite) break;
    }
    *x = s;
    if (s > limite)
        return mal(d, n, TXT(REPARTO_DESIGUAL_EN_0_DOS_VECES), (unsigned long)k, s, limite);
    return true;
}

static bool t_gen_sin_sesgo(char *d, size_t n)
{
    double x7, x10, x76;
    // Límites con p = 0,001 (gl = k - 1): 6 → 22,46; 9 → 27,88; 75 → 120,0
    if (!chi2(7, 7000, 22.46, &x7, d, n) || !chi2(10, 10000, 27.88, &x10, d, n) || !chi2(76, 15200, 120.0, &x76, d, n))
        return false;
    snprintf(d, n, NO_T("chi²: %.1f (7), %.1f (10), %.1f (76)"), x7, x10, x76);
    return true;
}

// --- 5. TOTP -------------------------------------------------------------------------------------------------
static bool t_otp_rfc(char *d, size_t n)
{
    static const uint32_t HOTP[10] = {755224, 287082, 359152, 969429, 338314, 254676, 287922, 162583, 399871, 520489};
    const uint8_t *k1 = (const uint8_t *)"12345678901234567890";
    for (uint64_t i = 0; i < 10; i++) {
        uint32_t c;
        if (!otp_hotp(k1, 20, i, 6, OTP_SHA1, &c) || c != HOTP[i])
            return mal(d, n, TXT(HOTP_RFC_4226_CONTADOR), (unsigned)i, (unsigned long)c);
    }
    struct Caso { uint64_t t; uint32_t s1, s256, s512; };
    static const Caso C[] = {{59ULL, 94287082, 46119246, 90693936},          {1111111109ULL, 7081804, 68084774, 25091201},
                             {1111111111ULL, 14050471, 67062674, 99943326},  {1234567890ULL, 89005924, 91819424, 93441116},
                             {2000000000ULL, 69279037, 90698825, 38618901},  {20000000000ULL, 65353130, 77737706, 47863826}};
    const uint8_t *k2 = (const uint8_t *)"12345678901234567890123456789012";
    const uint8_t *k5 = (const uint8_t *)"1234567890123456789012345678901234567890123456789012345678901234";
    for (const Caso &c : C) {
        uint32_t a, b, e;
        if (!otp_totp(k1, 20, c.t, 30, 8, OTP_SHA1, &a) || !otp_totp(k2, 32, c.t, 30, 8, OTP_SHA256, &b) ||
            !otp_totp(k5, 64, c.t, 30, 8, OTP_SHA512, &e))
            return mal(d, n, TXT(NO_SE_PUDO_CALCULAR_HMAC));
        if (a != c.s1 || b != c.s256 || e != c.s512)
            return mal(d, n, TXT(TOTP_RFC_6238_EN_T), (unsigned long long)c.t, (unsigned long)a,
                       (unsigned long)b, (unsigned long)e);
    }
    snprintf(d, n, TXT(HOTP_10_DE_10_Y_TOTP_18_DE_18));
    return true;
}

static bool t_otp_base32(char *d, size_t n)
{
    struct Caso { const char *b32, *claro; };
    static const Caso C[] = {{"", ""},           {NO_T("MY======"), "f"},         {NO_T("MZXQ===="), "fo"},     {NO_T("MZXW6==="), "foo"},
                             {NO_T("MZXW6YQ="), "foob"}, {NO_T("MZXW6YTB"), "fooba"},   {NO_T("MZXW6YTBOI======"), "foobar"},
                             {NO_T("mzxw 6ytb oi"), "foobar"}};
    for (const Caso &c : C) {
        uint8_t b[16];
        size_t k = 0;
        if (!otp_base32(c.b32, b, sizeof(b), &k) || k != strlen(c.claro) || memcmp(b, c.claro, k))
            return mal(d, n, TXT(BASE32_NO_DA), c.b32, c.claro);
    }
    uint8_t b[16];
    size_t k;
    if (otp_base32(NO_T("MZ1W"), b, sizeof(b), &k) || otp_base32(NO_T("MZ0W"), b, sizeof(b), &k) || otp_base32(NO_T("MY==A"), b, sizeof(b), &k))
        return mal(d, n, TXT(ACEPTA_UN_BASE32_QUE_NO_VALE_1_0));
    if (!otp_secreto_valido(NO_T("JBSWY3DPEHPK3PXP")) || otp_secreto_valido(NO_T("MZXW6===")) || otp_secreto_valido(NO_T("JBSW Y3DP E!")))
        return mal(d, n, TXT(COMPRUEBA_MAL_LOS_SECRETOS_AL));
    snprintf(d, n, TXT(RFC_4648_CON_MINUSCULAS_Y));
    return true;
}

// --- 6. Cronómetro y temporizador ------------------------------------------------------------------------------------
static bool t_crono(char *d, size_t n)
{
    Cronometro c;
    crono_iniciar(c, 1000);
    crono_vuelta(c, 3500);
    crono_parar(c, 4000);
    if (crono_ms(c, 9000) != 3000) return mal(d, n, TXT(PARADO_SIGUE_CONTANDO_MS), (unsigned long)crono_ms(c, 9000));
    crono_iniciar(c, 10000);
    crono_vuelta(c, 11000);
    if (crono_ms(c, 12000) != 5000 || c.n_vueltas != 2 || c.vuelta[0] != 4000 || c.vuelta[1] != 2500)
        return mal(d, n, TXT(VUELTAS_O_TIEMPO_MAL_MS), (unsigned long)crono_ms(c, 12000));
    crono_reiniciar(c);
    if (crono_ms(c, 20000) || c.marcha || c.n_vueltas) return mal(d, n, TXT(REINICIAR_NO_LO_DEJA_A_CERO));
    char t[16], esperado[16];
    texto_tiempo(65400, true, t, sizeof(t));
    con_separador("01:05,4", esperado, sizeof(esperado));
    if (strcmp(t, esperado)) return mal(d, n, TXT(N_65_4_S_SE_ESCRIBE), t);
    texto_tiempo(3723000, true, t, sizeof(t));
    if (strcmp(t, "1:02:03")) return mal(d, n, TXT(N_1_H_2_MIN_3_S_SE_ESCRIBE), t);
    snprintf(d, n, TXT(MARCHA_PAUSA_VUELTAS_Y_01_05_4));
    return true;
}

static bool t_temporizador(char *d, size_t n)
{
    Temporizador t;
    temp_poner(t, 5000);
    temp_iniciar(t, 100);
    if (temp_comprobar(t, 3000) || temp_restante(t, 3000) != 2100) return mal(d, n, TXT(CUENTA_ATRAS_MAL));
    temp_parar(t, 3000);
    if (temp_restante(t, 60000) != 2100) return mal(d, n, TXT(EN_PAUSA_SIGUE_BAJANDO));
    temp_iniciar(t, 70000);
    if (temp_comprobar(t, 72099)) return mal(d, n, TXT(SUENA_ANTES_DE_TIEMPO));
    if (!temp_comprobar(t, 72100) || !t.sonando) return mal(d, n, TXT(NO_SUENA_AL_LLEGAR_A_CERO));
    if (temp_comprobar(t, 80000)) return mal(d, n, TXT(AVISA_DOS_VECES));
    temp_callar(t);
    temp_reiniciar(t);
    if (t.sonando || temp_restante(t, 0) != 5000) return mal(d, n, TXT(REINICIAR_NO_VUELVE_A_5_S));
    // El reloj de millis() da la vuelta cada 49 días: también tiene que funcionar.
    temp_poner(t, 1000);
    temp_iniciar(t, 0xFFFFFE00u);
    if (temp_comprobar(t, 0x00000100u) || !temp_comprobar(t, 0x000001E8u)) return mal(d, n, TXT(FALLA_AL_DAR_LA_VUELTA_MILLIS));
    snprintf(d, n, TXT(CUENTA_ATRAS_PAUSA_Y_UN_SOLO));
    return true;
}

// --- 7. Sol -------------------------------------------------------------------------------------------------------------
static bool t_sol(char *d, size_t n)
{
    struct Caso { const char *nombre; int y, m, dd; double lat, lon, sal, pue; };
    // Minutos UTC del método completo de la NOAA (Python); aquí se usa el corto: ±3 min. Sin static: los nombres,
    // en el idioma de ahora.
    const Caso C[] = {
        {TXT(MADRID_21_JUN), 2026, 6, 21, 40.4168, -3.7038, 284.8, 1188.5},
        {TXT(MADRID_21_DIC), 2026, 12, 21, 40.4168, -3.7038, 454.3, 1011.4},
        {TXT(MADRID_5_DIC), 2026, 12, 5, 40.4168, -3.7038, 442.4, 1008.2},
        {TXT(ECUADOR_20_MAR), 2026, 3, 20, 0, 0, 364.2, 1090.7},
        {TXT(SIDNEY_15_ENE), 2026, 1, 15, -33.8688, 151.2093, -300.5, 549.0},
    };
    for (const Caso &c : C) {
        double s = 0, p = 0, md = 0;
        if (sol_horas(c.y, c.m, c.dd, c.lat, c.lon, &s, &p, &md) != SOL_NORMAL) return mal(d, n, TXT(NO_SALE_EL_SOL), c.nombre);
        if (!cerca(s, c.sal, 3) || !cerca(p, c.pue, 3))
            return mal(d, n, TXT(SALIDA_Y_PUESTA_MIN_UTC_DEBERIAN), c.nombre, s, p, c.sal, c.pue);
    }
    double s, p, md;
    if (sol_horas(2026, 12, 21, 69.6492, 18.9553, &s, &p, &md) != SOL_NOCHE_POLAR) return mal(d, n, TXT(TROMS_EN_DICIEMBRE_FALTA_LA));
    if (sol_horas(2026, 6, 21, 69.6492, 18.9553, &s, &p, &md) != SOL_MEDIANOCHE) return mal(d, n, TXT(TROMS_EN_JUNIO_FALTA_EL_SOL_DE));
    snprintf(d, n, TXT(MADRID_21_JUN_6_45_Y_21_49_HORA));
    return true;
}

// --- 8. Equipo --------------------------------------------------------------------------------------------------------------
static bool t_equipo_calculos(char *d, size_t n)
{
    if (bateria_porcentaje(4250) != 100 || bateria_porcentaje(4200) != 100 || bateria_porcentaje(3270) != 0 ||
        bateria_porcentaje(3000) != 0 || bateria_porcentaje(3800) != 40)
        return mal(d, n, TXT(PORCENTAJE_DE_BATERIA_MAL_4_2_V));
    for (uint32_t mv = 3000; mv < 4300; mv += 10)
        if (bateria_porcentaje(mv + 10) < bateria_porcentaje(mv)) return mal(d, n, TXT(EL_PORCENTAJE_BAJA_AL_SUBIR_LA));
    struct Caso { uint64_t b; const char *txt; };
    static const Caso C[] = {{512ULL * 1024 * 1024, NO_T("512 MB")}, {31890000000ULL, NO_T("29,7 GB")}, {2048, NO_T("2 KB")}};
    char t[24], esperado[24];
    for (const Caso &c : C) {
        texto_tamano(c.b, t, sizeof(t));
        con_separador(c.txt, esperado, sizeof(esperado));
        if (strcmp(t, esperado))
            return mal(d, n, TXT(BYTES_SE_ESCRIBEN_DEBERIA_SER), (unsigned long long)c.b, t, esperado);
    }
    snprintf(d, n, TXT(BATERIA_3_7_V_30_TARJETA_29_7_GB));
    return true;
}

// --- 8b. Indicador de batería (V9): media, filtro, cable, carga, curva de una descarga -------------------------------
static BatConfig bat_cfg_prueba()
{
    BatConfig c;
    memset(&c, 0, sizeof(c));
    c.version = BAT_CONFIG_VERSION;
    c.factor = BAT_FACTOR_DEF;
    return c;
}

// Varias lecturas iguales, una cada 5 s (como el T-Deck).
static uint32_t bat_leer_varias(BatEstado &e, uint32_t crudo, bool carga, uint32_t t, uint32_t veces)
{
    for (uint32_t i = 0; i < veces; i++, t += 5000) bat_nueva_lectura(e, crudo, carga, t);
    return t;
}

static bool t_bat_medida(char *d, size_t n)
{
    // La media sin las más raras: 64 lecturas con 6 disparatadas dan lo mismo que sin ellas.
    uint16_t v[64];
    for (int i = 0; i < 64; i++) v[i] = (uint16_t)(3900 + (i % 5) - 2);
    v[3] = 100; v[10] = 4095; v[20] = 0; v[33] = 5000; v[40] = 2000; v[50] = 4400;
    uint32_t m = bat_media_recortada(v, 64);
    if (m < 3898 || m > 3902) return mal(d, n, TXT(BAT_P_MEDIA), (unsigned long)m);
    // La corrección: ×1,05 por defecto; «Batería llena ahora» con 4000 crudos = 4,20 V → 10 500.
    BatConfig c = bat_cfg_prueba();
    if (bat_corregir(c, 4000) != 4200) return mal(d, n, TXT(BAT_P_CORREGIR), (unsigned long)bat_corregir(c, 4000));
    uint16_t f = 0;
    if (!bat_factor_llena(4000, &f) || f != 10500 || bat_factor_llena(3000, &f) || bat_factor_llena(5000, &f))
        return mal(d, n, TXT(BAT_P_LLENA));
    // El filtro: una lectura rara no mueve casi nada y, pasado el primer minuto, sin cable nunca sube.
    BatEstado e;
    bat_reiniciar(e, c);
    uint32_t t = bat_leer_varias(e, 3800, false, 1000, 14);   // 70 s: ya no es el primer minuto
    int p0 = e.pct;
    uint16_t mv0 = e.mv;
    if (!e.leido || p0 < 0 || mv0 < 3950 || mv0 > 4040) return mal(d, n, TXT(BAT_P_PRIMERA), (int)p0, (unsigned)mv0);
    t = bat_leer_varias(e, 4150, false, t, 1);   // una que sube mucho (sin cable)
    if (e.pct > p0 || e.mv > mv0) return mal(d, n, TXT(BAT_P_SUBE), (int)e.pct, (int)p0);
    t = bat_leer_varias(e, 3500, false, t, 1);   // una que baja mucho: solo baja un poco
    if (p0 - e.pct > 3) return mal(d, n, TXT(BAT_P_SALTO), (int)p0, (int)e.pct);
    t = bat_leer_varias(e, 3700, false, t, 60);   // la batería baja de verdad: el porcentaje la sigue
    if (e.pct >= p0) return mal(d, n, TXT(BAT_P_NO_BAJA), (int)p0, (int)e.pct);
    snprintf(d, n, TXT(BAT_P_MEDIDA_BIEN), (int)p0, (int)e.pct);
    return true;
}

static bool t_bat_cable_carga(char *d, size_t n)
{
    BatConfig c = bat_cfg_prueba();
    BatEstado e;
    bat_reiniciar(e, c);
    uint32_t t = bat_leer_varias(e, 3850, false, 1000, 14);
    // Con el cable: rayo y «con cable», sin número.
    t = bat_leer_varias(e, 4470, false, t, 1);
    char txt[48];
    bat_texto(e, txt, sizeof(txt));
    if (!e.cable || e.leido || !strstr(txt, TXT(BAT_CON_CABLE)) || strcmp(bat_icono(e), "\xEF\x83\xA7"))
        return mal(d, n, TXT(BAT_P_CABLE), txt);
    t = bat_leer_varias(e, 4280, false, t, 2);   // entre los dos umbrales: sigue con cable
    if (!e.cable) return mal(d, n, TXT(BAT_P_CABLE_BAILA));
    // Al quitarlo, unos segundos sin número (se asienta) y luego vuelve.
    t = bat_leer_varias(e, 3950, false, t, 1);
    if (e.cable || e.leido) return mal(d, n, TXT(BAT_P_SIN_CABLE));
    t = bat_leer_varias(e, 3950, false, t, 4);
    if (!e.leido || e.pct < 0) return mal(d, n, TXT(BAT_P_VUELVE));
    // Con carga (Wi-Fi, grabar): baja 200 mV, pero se compensa; al acabar, 20 s sin leer y sigue igual.
    t = bat_leer_varias(e, 3950, false, t, 14);
    int p0 = e.pct;
    t = bat_leer_varias(e, 3750, true, t, 30);
    if (p0 - e.pct > 2) return mal(d, n, TXT(BAT_P_CARGA), (int)p0, (int)e.pct);
    t = bat_leer_varias(e, 3950, false, t, 10);
    if (p0 - e.pct > 2 || e.pct > p0) return mal(d, n, TXT(BAT_P_CARGA), (int)p0, (int)e.pct);
    // El texto, según lo elegido.
    e.cfg.mostrar = BAT_VER_V;
    bat_texto(e, txt, sizeof(txt), true);
    char coma = idioma_coma_decimal();
    if (!strchr(txt, coma) || !strstr(txt, NO_T(" V"))) return mal(d, n, TXT(BAT_P_TEXTO), txt);
    e.cfg.mostrar = BAT_VER_PCT;
    bat_texto(e, txt, sizeof(txt), true);
    if (!strchr(txt, '%')) return mal(d, n, TXT(BAT_P_TEXTO), txt);
    snprintf(d, n, TXT(BAT_P_CABLE_BIEN), (int)p0);
    return true;
}

static bool t_bat_curva_en(char *d, size_t n, uint16_t *mv, uint16_t *trabajo, const size_t N);
static bool t_bat_curva(char *d, size_t n)
{
    // Una descarga falsa de 300 minutos: de 4,05 V a 3,30 V crudos, con huecos y un salto suelto.
    const size_t N = 300;
    uint16_t *mv = (uint16_t *)mem_reservar(3 * N * sizeof(uint16_t));   // (la PSRAM en el T-Deck)
    if (!mv) return mal(d, n, TXT(BAT_SIN_MEMORIA));
    bool ok = t_bat_curva_en(d, n, mv, mv + N, N);
    mem_liberar(mv);
    return ok;
}

static bool t_bat_curva_en(char *d, size_t n, uint16_t *mv, uint16_t *trabajo, const size_t N)
{
    for (size_t i = 0; i < N; i++) mv[i] = (uint16_t)(4050 - (750 * i) / (N - 1));
    mv[17] = 0; mv[80] = 0; mv[81] = 0; mv[150] = 4300;
    uint16_t curva[BAT_PUNTOS];
    if (!bat_calcular_curva(mv, N, curva, trabajo)) return mal(d, n, TXT(BAT_P_CURVA_NO));
    for (int k = 1; k < BAT_PUNTOS; k++)
        if (curva[k] > curva[k - 1]) return mal(d, n, TXT(BAT_P_CURVA_SUBE), k);
    if (curva[0] < 4030 || curva[0] > 4050 || curva[BAT_PUNTOS - 1] < 3300 || curva[BAT_PUNTOS - 1] > 3330)
        return mal(d, n, TXT(BAT_P_CURVA_EXTREMOS), (unsigned)curva[0], (unsigned)curva[BAT_PUNTOS - 1]);
    // Con la curva propia, el porcentaje sale del tiempo que quedaba: a mitad de la descarga, ~50 %.
    BatConfig c = bat_cfg_prueba();
    memcpy(c.curva, curva, sizeof(curva));
    c.curva_ok = 1;
    BatEstado e;
    bat_reiniciar(e, c);
    bat_leer_varias(e, mv[(N - BAT_CAL_MARGEN) / 2], false, 1000, 3);
    if (e.pct < 45 || e.pct > 55) return mal(d, n, TXT(BAT_P_CURVA_MITAD), (int)e.pct);
    // No valen: corta, sin bajar o con demasiados huecos.
    if (bat_calcular_curva(mv, 50, curva, trabajo)) return mal(d, n, TXT(BAT_P_CURVA_CORTA));
    for (size_t i = 0; i < N; i++) mv[i] = 3900;
    if (bat_calcular_curva(mv, N, curva, trabajo)) return mal(d, n, TXT(BAT_P_CURVA_PLANA));
    for (size_t i = 0; i < N; i++) mv[i] = (i % 2) ? 0 : (uint16_t)(4050 - (750 * i) / (N - 1));
    if (bat_calcular_curva(mv, N, curva, trabajo)) return mal(d, n, TXT(BAT_P_CURVA_HUECOS));
    // Las líneas del archivo: «minuto;mV».
    uint32_t mi = 0, v = 0;
    if (!bat_leer_linea(NO_T("12;3950\n"), &mi, &v) || mi != 12 || v != 3950 || bat_leer_linea(NO_T("x;1"), &mi, &v) ||
        bat_leer_linea(NO_T("12;3950;9"), &mi, &v) || bat_leer_linea(NO_T("# Bateria"), &mi, &v))
        return mal(d, n, TXT(BAT_P_LINEAS));
    snprintf(d, n, TXT(BAT_P_CURVA_BIEN), (unsigned)N);
    return true;
}

// --- 9. Dados y moneda --------------------------------------------------------------------------------------------------
static bool t_dados(char *d, size_t n)
{
    double s = 0;
    for (int intento = 0; intento < INTENTOS_AZAR; intento++) {
        uint32_t cuenta[7] = {0};
        for (int i = 0; i < 6000; i++) {
            uint32_t r;
            if (!azar_dado(6, &r) || r < 1 || r > 6) return mal(d, n, TXT(UN_DADO_DE_6_DIO), (unsigned long)r);
            cuenta[r]++;
        }
        s = 0;
        for (int i = 1; i <= 6; i++) s += (cuenta[i] - 1000.0) * (cuenta[i] - 1000.0) / 1000.0;
        if (s <= 20.52) break;
    }
    if (s > 20.52) return mal(d, n, TXT(DADO_CARGADO_DOS_VECES_SEGUIDAS), s);
    static const uint32_t CARAS[] = {4, 8, 10, 12, 20, 100};
    for (uint32_t caras : CARAS)
        for (int i = 0; i < 300; i++) {
            uint32_t r;
            if (!azar_dado(caras, &r) || r < 1 || r > caras) return mal(d, n, TXT(UN_DADO_DE_DIO), (unsigned long)caras, (unsigned long)r);
        }
    int caras = 0;
    for (int intento = 0; intento < INTENTOS_AZAR; intento++) {
        caras = 0;
        for (int i = 0; i < 4000; i++) {
            bool c;
            if (!azar_moneda(&c)) return mal(d, n, TXT(LA_MONEDA_NO_RESPONDE_TRNG));
            caras += c;
        }
        if (caras >= 2000 - 253 && caras <= 2000 + 253) break;
    }
    azar_borrar();
    if (caras < 2000 - 253 || caras > 2000 + 253) return mal(d, n, TXT(MONEDA_TRUCADA_DOS_VECES), caras);
    snprintf(d, n, TXT(N_6000_DADOS_CHI_Y_CARAS_DE_4000), s, caras);
    return true;
}

const Prueba PRUEBAS_UTILIDADES[] = {
    {TX_CALCULADORA_OPERACIONES_Y, 0, t_calc_basica},
    {TX_CALCULADORA_CIENTIFICA, 0, t_calc_cientifica},
    {TX_CALCULADORA_ERRORES_EXPLICADOS, 0, t_calc_errores},
    {TX_CALCULADORA_RESULTADO_CON_COMA, 0, t_calc_formato},
    {TX_CALENDARIO_BISIESTOS_Y_DIAS_DE, 0, t_cal_bisiestos},
    {TX_CALENDARIO_PASCUA, 0, t_cal_pascua},
    {TX_CALENDARIO_LAS_10_FIESTAS, 0, t_cal_festivos},
    {TX_CALENDARIO_SUMAR_DIAS_Y_FECHAS, 0, t_cal_fechas},
    {TX_GPS_DISTANCIAS_Y_DIRECCIONES, 0, t_geo_distancias},
    {TX_GPS_COORDENADAS_ESCRITAS_A_MANO, 0, t_geo_textos},
    {TX_GENERADOR_CONTRASENAS, 0, t_gen_claves},
    {TX_GENERADOR_FRASES_DE_PALABRAS, 0, t_gen_frases},
    {TX_GENERADOR_FACIL_DE_RECORDAR_5, 0, t_gen_facil},
    {TX_GENERADOR_SIMBOLOS_A_ELEGIR, 0, t_gen_opciones},
    {TX_GENERADOR_DADOS_Y_MONEDA_SIN, 0, t_gen_sin_sesgo},
    {TX_CODIGOS_TOTP_RFC_6238_Y_4226, 0, t_otp_rfc},
    {TX_CODIGOS_TOTP_SECRETOS_EN_BASE32, 0, t_otp_base32},
    {TX_CRONOMETRO, 0, t_crono},
    {TX_TEMPORIZADOR, 0, t_temporizador},
    {TX_SALIDA_Y_PUESTA_DE_SOL, 0, t_sol},
    {TX_ESTADO_DEL_EQUIPO_BATERIA_Y, 0, t_equipo_calculos},
    {TX_BAT_P_NOMBRE_MEDIDA, 0, t_bat_medida},
    {TX_BAT_P_NOMBRE_CABLE, 0, t_bat_cable_carga},
    {TX_BAT_P_NOMBRE_CURVA, 0, t_bat_curva},
    {TX_DADOS_Y_MONEDA, 0, t_dados},
};
const size_t N_PRUEBAS_UTILIDADES = sizeof(PRUEBAS_UTILIDADES) / sizeof(PRUEBAS_UTILIDADES[0]);
