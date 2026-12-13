// autoprueba_util.cpp — Pruebas de los cálculos de las Utilidades (Fase 5). Las mismas en la
// Raspberry Pi (pruebas/prueba_utilidades.sh) y en el T-Deck (Diagnóstico → «Utilidades» y
// «Probarlo todo»). Los valores esperados se sacaron con otra implementación (Python: hmac,
// base64, math y el método completo de la NOAA) o vienen de las RFC.
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "autoprueba.h"
#include "crypto.h"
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

// --- 1. Calculadora ------------------------------------------------------------------------------------
struct CasoCalc { const char *expr; bool grados; double esperado; };

static bool probar_calc(const CasoCalc *c, size_t k, char *d, size_t n)
{
    for (size_t i = 0; i < k; i++) {
        double r = 0;
        char e[80];
        if (!calc_evaluar(c[i].expr, c[i].grados, &r, e, sizeof(e)))
            return mal(d, n, "«%s» dio error: %s", c[i].expr, e);
        if (!cerca(r, c[i].esperado, 1e-9 * (1 + fabs(c[i].esperado))))
            return mal(d, n, "«%s» = %.10g (debería ser %.10g)", c[i].expr, r, c[i].esperado);
    }
    snprintf(d, n, "%u operaciones exactas", (unsigned)k);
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
    struct Caso { const char *expr; bool grados; const char *contiene; };
    static const Caso C[] = {
        {"1/0", false, "división por cero"},  {"sqrt(-1)", false, "negativo"}, {"2+", false, "incompleta"},
        {"(2", false, "paréntesis"},          {"2)", false, "sobra"},          {"2 3", false, "falta un signo"},
        {"foo(2)", false, "desconocida"},     {"log(0)", false, "logaritmo"},   {"tan(90)", true, "tangente"},
        {"171!", false, "factorial"},         {"", false, "escribe"},          {"2$3", false, "signo"},
    };
    for (const Caso &c : C) {
        double r;
        char e[80] = "";
        if (calc_evaluar(c.expr, c.grados, &r, e, sizeof(e))) return mal(d, n, "«%s» no dio error", c.expr);
        if (!strstr(e, c.contiene)) return mal(d, n, "«%s» explica «%s» (esperaba «%s»)", c.expr, e, c.contiene);
    }
    snprintf(d, n, "%u errores explicados (división por cero, paréntesis…)", (unsigned)(sizeof(C) / sizeof(C[0])));
    return true;
}

static bool t_calc_formato(char *d, size_t n)
{
    struct Caso { double v; const char *txt; };
    static const Caso C[] = {{14, "14"},          {2.5, "2,5"},         {1.0 / 3, "0,3333333333"}, {1e20, "1e20"},
                             {0.0000015, "1,5e-6"}, {-0.0, "0"},        {-12.75, "-12,75"},        {1234567, "1234567"}};
    char b[32];
    for (const Caso &c : C) {
        calc_formatear(c.v, b, sizeof(b));
        if (strcmp(b, c.txt)) return mal(d, n, "%.10g se escribe «%s» (debería ser «%s»)", c.v, b, c.txt);
    }
    snprintf(d, n, "con coma decimal: 2,5 · 0,3333333333 · 1e20");
    return true;
}

// --- 2. Calendario -------------------------------------------------------------------------------------
static bool t_cal_bisiestos(char *d, size_t n)
{
    if (!cal_bisiesto(2024) || cal_bisiesto(2026) || cal_bisiesto(1900) || !cal_bisiesto(2000) || cal_bisiesto(2100))
        return mal(d, n, "años bisiestos mal (2024 sí, 2026 no, 1900 no, 2000 sí, 2100 no)");
    if (cal_dias_mes(2024, 2) != 29 || cal_dias_mes(2026, 2) != 28 || cal_dias_mes(2026, 4) != 30 ||
        cal_dias_mes(2026, 12) != 31)
        return mal(d, n, "días de cada mes mal");
    struct Caso { int y, m, d, w; };
    static const Caso C[] = {{2026, 12, 5, 5}, {2000, 1, 1, 5}, {2024, 2, 29, 3}, {1970, 1, 1, 3}, {2026, 12, 7, 0}};
    for (const Caso &c : C)
        if (cal_dia_semana(c.y, c.m, c.d) != c.w)
            return mal(d, n, "%d-%02d-%02d no sale %s", c.y, c.m, c.d, cal_nombre_dia(c.w));
    snprintf(d, n, "5 de diciembre de 2026: %s", cal_nombre_dia(cal_dia_semana(2026, 12, 5)));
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
        if (m != c.m || dd != c.d) return mal(d, n, "Pascua de %d: %d/%d (debería ser %d/%d)", c.y, dd, m, c.d, c.m);
    }
    snprintf(d, n, "8 años bien (2026: 5 de abril)");
    return true;
}

static bool t_cal_festivos(char *d, size_t n)
{
    int k = 0;
    for (int m = 1; m <= 12; m++)
        for (int dd = 1; dd <= cal_dias_mes(2026, m); dd++)
            if (cal_festivo(2026, m, dd)) k++;
    if (k != 10) return mal(d, n, "2026 tiene %d fiestas nacionales (deberían ser 10)", k);
    const char *vs = cal_festivo(2026, 4, 3);
    if (!vs || strcmp(vs, "Viernes Santo")) return mal(d, n, "el Viernes Santo de 2026 (3 de abril) no sale");
    if (cal_festivo(2026, 4, 2) || cal_festivo(2026, 12, 24)) return mal(d, n, "sale festivo un día que no lo es");
    const char *c = cal_festivo(2026, 12, 6), *i = cal_festivo(2026, 12, 8);
    if (!c || !i || !strstr(c, "Constitución") || !strstr(i, "Inmaculada")) return mal(d, n, "faltan el 6 o el 8 de diciembre");
    snprintf(d, n, "10 en 2026, con el Viernes Santo el 3 de abril");
    return true;
}

static bool t_cal_fechas(char *d, size_t n)
{
    int y = 2026, m = 12, dd = 31;
    cal_sumar_dias(&y, &m, &dd, 1);
    if (y != 2027 || m != 1 || dd != 1) return mal(d, n, "31-12-2026 + 1 día = %d-%d-%d", y, m, dd);
    y = 2024, m = 2, dd = 28;
    cal_sumar_dias(&y, &m, &dd, 1);
    if (m != 2 || dd != 29) return mal(d, n, "28-02-2024 + 1 día no es el 29");
    y = 2026, m = 3, dd = 1;
    cal_sumar_dias(&y, &m, &dd, -1);
    if (m != 2 || dd != 28) return mal(d, n, "01-03-2026 - 1 día no es el 28 de febrero");
    int a, b, c;
    if (cal_fecha(2026, 12, 5) != 20261205 || !cal_desde_fecha(20261205, &a, &b, &c) || a != 2026 || b != 12 || c != 5)
        return mal(d, n, "la fecha guardada (AAAAMMDD) no vuelve igual");
    if (cal_desde_fecha(20260230, &a, &b, &c) || cal_desde_fecha(20261301, &a, &b, &c))
        return mal(d, n, "acepta fechas que no existen (30 de febrero)");
    snprintf(d, n, "cambios de mes y de año, bisiestos y fechas imposibles");
    return true;
}

// --- 3. GPS ------------------------------------------------------------------------------------------
static bool t_geo_distancias(char *d, size_t n)
{
    struct Caso { const char *nombre; double a, b, c, e, km, rumbo; const char *card; };
    static const Caso C[] = {
        {"Madrid-Barcelona", 40.4168, -3.7038, 41.3874, 2.1686, 505.0964, 75.75, "E"},
        {"Madrid-Sevilla", 40.4168, -3.7038, 37.3891, -5.9845, 390.2105, 211.10, "SO"},
        {"Madrid-Bilbao", 40.4168, -3.7038, 43.2630, -2.9350, 322.8237, 11.12, "N"},
        {"100 m al norte", 40.4168, -3.7038, 40.4177, -3.7038, 0.1001, 0.0, "N"},
    };
    for (const Caso &c : C) {
        double km = geo_distancia_m(c.a, c.b, c.c, c.e) / 1000.0, r = geo_rumbo(c.a, c.b, c.c, c.e);
        if (!cerca(km, c.km, c.km * 0.001 + 0.0005)) return mal(d, n, "%s: %.3f km (debería ser %.3f)", c.nombre, km, c.km);
        if (!cerca(r, c.rumbo, 0.02)) return mal(d, n, "%s: rumbo %.2f° (debería ser %.2f°)", c.nombre, r, c.rumbo);
        if (strcmp(geo_cardinal(r), c.card)) return mal(d, n, "%s: dirección %s (debería ser %s)", c.nombre, geo_cardinal(r), c.card);
    }
    snprintf(d, n, "Madrid-Barcelona 505,1 km hacia el E (75,75°)");
    return true;
}

static bool t_geo_textos(char *d, size_t n)
{
    double v = 0;
    if (!geo_leer("40,4168", true, &v) || !cerca(v, 40.4168, 1e-9)) return mal(d, n, "no lee «40,4168»");
    if (!geo_leer("3,7038 O", false, &v) || !cerca(v, -3.7038, 1e-9)) return mal(d, n, "no lee «3,7038 O»");
    if (!geo_leer("-3.7038", false, &v) || !cerca(v, -3.7038, 1e-9)) return mal(d, n, "no lee «-3.7038»");
    if (!geo_leer("40.4 N", true, &v) || !cerca(v, 40.4, 1e-9)) return mal(d, n, "no lee «40.4 N»");
    if (!geo_leer("33,9° S", true, &v) || !cerca(v, -33.9, 1e-9)) return mal(d, n, "no lee «33,9° S»");
    if (geo_leer("95", true, &v) || geo_leer("abc", true, &v) || geo_leer("40 E", true, &v) || geo_leer("-3 O", false, &v))
        return mal(d, n, "acepta una coordenada imposible (95° o «40 E» como latitud)");
    char t[48];
    geo_texto_coord(40.4168, -3.7038, t, sizeof(t));
    if (strcmp(t, "40,41680° N  3,70380° O")) return mal(d, n, "coordenadas escritas «%s»", t);
    struct Caso { double m; const char *txt; };
    static const Caso C[] = {{850, "850 m"}, {12345, "12,3 km"}, {505096, "505 km"}, {999.4, "999 m"}};
    for (const Caso &c : C) {
        geo_texto_distancia(c.m, t, sizeof(t));
        if (strcmp(t, c.txt)) return mal(d, n, "%.1f m se escribe «%s» (debería ser «%s»)", c.m, t, c.txt);
    }
    snprintf(d, n, "40,41680° N  3,70380° O · 12,3 km");
    return true;
}

// --- 4. Generador --------------------------------------------------------------------------------------------
static bool t_gen_claves(char *d, size_t n)
{
    static char vistas[200][21];
    const char *juegos[4] = {"ABCDEFGHIJKLMNOPQRSTUVWXYZ", "abcdefghijklmnopqrstuvwxyz", "0123456789", "!#$%&*+-=?@_.:"};
    for (int k = 0; k < 200; k++) {
        if (!gen_clave(vistas[k], 20, 15, false)) return mal(d, n, "no se pudo generar (¿TRNG?)");
        if (strlen(vistas[k]) != 20) return mal(d, n, "salió una de %u caracteres", (unsigned)strlen(vistas[k]));
        for (int j = 0; j < 4; j++)
            if (!strpbrk(vistas[k], juegos[j])) return mal(d, n, "le falta un juego de caracteres");
        for (int i = 0; i < 20; i++) {
            bool en = false;
            for (int j = 0; j < 4 && !en; j++) en = strchr(juegos[j], vistas[k][i]) != nullptr;
            if (!en) return mal(d, n, "lleva un carácter que no es de los juegos");
        }
        for (int i = 0; i < k; i++)
            if (!strcmp(vistas[i], vistas[k])) return mal(d, n, "¡salieron dos iguales!");
    }
    char c[GEN_LARGO_MAX + 1];
    for (int k = 0; k < 200; k++) {
        if (!gen_clave(c, 30, 15, true)) return mal(d, n, "no se pudo generar sin parecidos");
        if (strpbrk(c, "0Oo1lI")) return mal(d, n, "«sin parecidos» deja 0, O, o, 1, l o I");
    }
    if (!gen_clave(c, GEN_LARGO_MIN, GEN_CIFRAS, false) || strlen(c) != 8 || !gen_clave(c, GEN_LARGO_MAX, 15, false) ||
        strlen(c) != 64)
        return mal(d, n, "no respeta los largos de 8 y 64");
    if (gen_clave(c, 7, 15, false) || gen_clave(c, 20, 0, false)) return mal(d, n, "acepta un largo o unos juegos imposibles");
    double b = gen_bits_clave(20, 15, false);
    if (!cerca(b, 20 * log2(76.0), 1e-9)) return mal(d, n, "bits de 20 caracteres: %.1f", b);
    cripto_borrar(vistas, sizeof(vistas));
    cripto_borrar(c, sizeof(c));
    snprintf(d, n, "200 distintas, con todos los juegos; 20 caracteres = %.0f bits", b);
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
    static const char LETRAS[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
    char c[GEN_SALIDA_MAX], perm[128];
    OpcionesGen o;
    o.largo = 16;
    o.simbolos = GEN_SIM_GUIONES;
    snprintf(perm, sizeof(perm), "%s-_", LETRAS);
    for (int k = 0; k < 200; k++) {
        if (!gen_con_opciones(c, sizeof(c), o)) return mal(d, n, "no se pudo generar (¿TRNG?)");
        if (strlen(c) != 16 || !solo_de(c, perm) || !strpbrk(c, "-_") || !strpbrk(c, "0123456789") ||
            !strpbrk(c, "ABCDEFGHIJKLMNOPQRSTUVWXYZ") || !strpbrk(c, "abcdefghijklmnopqrstuvwxyz"))
            return mal(d, n, "con «- _» salió una que no vale (largo %u, o le falta un tipo)", (unsigned)strlen(c));
    }
    o.simbolos = GEN_SIM_NINGUNO;
    o.juegos = GEN_MINUS | GEN_CIFRAS;
    for (int k = 0; k < 100; k++) {
        if (!gen_con_opciones(c, sizeof(c), o)) return mal(d, n, "no se pudo generar sin símbolos");
        if (!solo_de(c, "abcdefghijklmnopqrstuvwxyz0123456789")) return mal(d, n, "«Ninguno» o «sin ABC» deja otra cosa");
    }
    o.simbolos = GEN_SIM_MIOS;
    o.juegos = GEN_MAYUS | GEN_MINUS | GEN_CIFRAS;
    snprintf(o.mios, sizeof(o.mios), "%s", "!?");
    snprintf(perm, sizeof(perm), "%s!?", LETRAS);
    for (int k = 0; k < 100; k++) {
        if (!gen_con_opciones(c, sizeof(c), o)) return mal(d, n, "no se pudo generar con «Los míos»");
        if (!solo_de(c, perm) || !strpbrk(c, "!?")) return mal(d, n, "con «Los míos» = !? salió otro símbolo");
    }
    char m[GEN_MIOS_MAX + 1];
    if (gen_simbolos_limpiar("aa--1 _\xC3\xB1_!!\t", m, sizeof(m)) != 3 || strcmp(m, "-_!"))
        return mal(d, n, "«Los míos» no se limpia bien: «%s» (debería ser «-_!»)", m);
    snprintf(o.mios, sizeof(o.mios), "%s", "abc 12");
    if (!gen_opciones_problema(o) || gen_con_opciones(c, sizeof(c), o))
        return mal(d, n, "«Los míos» sin ningún símbolo válido no avisa");
    o.simbolos = GEN_SIM_GUIONES;
    double b = gen_bits_opciones(o);
    if (!cerca(b, 16 * log2(64.0), 1e-9)) return mal(d, n, "bits de 16 caracteres con - y _: %.1f", b);
    o.largo = 3;
    gen_opciones_arreglar(o);
    if (o.largo != GEN_LARGO_MIN) return mal(d, n, "un largo de 3 no se arregla a 8");
    o.frase = 1;
    o.palabras = 4;
    o.sep = '.';
    int puntos = 0;
    if (!gen_con_opciones(c, sizeof(c), o)) return mal(d, n, "no se pudo generar la frase");
    for (const char *q = c; *q; q++) puntos += *q == '.';
    if (puntos != 3) return mal(d, n, "la frase de 4 palabras no tiene 3 puntos");
    cripto_borrar(c, sizeof(c));
    snprintf(d, n, "«- _», sin símbolos y «Los míos» (!?): solo lo elegido; 16 con - y _ = %.0f bits", b);
    return true;
}

static bool t_gen_frases(char *d, size_t n)
{
    if (N_PALABRAS_ES < 1000) return mal(d, n, "la lista solo tiene %u palabras", (unsigned)N_PALABRAS_ES);
    for (uint16_t i = 0; i < N_PALABRAS_ES; i++) {
        const char *w = PALABRAS_ES[i];
        size_t l = strlen(w);
        if (l < 3 || l > 9) return mal(d, n, "«%s» no tiene de 3 a 9 letras", w);
        for (size_t k = 0; k < l; k++)
            if (w[k] < 'a' || w[k] > 'z') return mal(d, n, "«%s» lleva algo que no es a-z", w);
        if (i && strcmp(PALABRAS_ES[i - 1], w) >= 0) return mal(d, n, "lista desordenada o repetida en «%s»", w);
    }
    char f[160];
    for (int k = 0; k < 50; k++) {
        if (!gen_frase(f, sizeof(f), 6, '-', false, false)) return mal(d, n, "no se pudo generar (¿TRNG?)");
        int palabras = 0;
        char copia[160];
        snprintf(copia, sizeof(copia), "%s", f);
        for (char *t = strtok(copia, "-"); t; t = strtok(nullptr, "-")) {
            bool esta = false;
            for (uint16_t i = 0; i < N_PALABRAS_ES && !esta; i++) esta = !strcmp(PALABRAS_ES[i], t);
            if (!esta) return mal(d, n, "«%s» no está en la lista", t);
            palabras++;
        }
        if (palabras != 6) return mal(d, n, "salieron %d palabras (deberían ser 6)", palabras);
    }
    if (!gen_frase(f, sizeof(f), 4, ' ', true, true)) return mal(d, n, "no se pudo generar con mayúsculas y número");
    size_t l = strlen(f);
    if (f[0] < 'A' || f[0] > 'Z' || l < 3 || f[l - 1] < '0' || f[l - 1] > '9' || f[l - 2] < '0' || f[l - 2] > '9' ||
        f[l - 3] != ' ')
        return mal(d, n, "con mayúsculas y número salió «%s»", f);
    if (gen_frase(f, 10, 6, '-', false, false)) return mal(d, n, "dice que cabe en un sitio demasiado pequeño");
    double b = gen_bits_frase(6, false);
    cripto_borrar(f, sizeof(f));
    snprintf(d, n, "%u palabras; 6 palabras = %.0f bits", (unsigned)N_PALABRAS_ES, b);
    return true;
}

// «Fácil de recordar» (V3): 5 palabras de la lista con mayúscula, puntos y 2 cifras; solo letras,
// cifras y puntos (sale igual con teclado español o inglés); al menos 60 bits: la lista tiene 2048 palabras.
static bool t_gen_facil(char *d, size_t n)
{
    if (N_PALABRAS_ES != 2048) return mal(d, n, "la lista tiene %u palabras (deben ser 2048: 11 bits cada una)", (unsigned)N_PALABRAS_ES);
    double b = gen_bits_facil();
    if (b < 60) return mal(d, n, "solo %.1f bits (deben ser 60 o más)", b);
    if (!cerca(b, 5 * 11 + log2(100.0), 1e-9)) return mal(d, n, "bits mal calculados: %.2f", b);
    char f[GEN_SALIDA_MAX];
    for (int k = 0; k < 200; k++) {
        if (!gen_facil(f, sizeof(f))) return mal(d, n, "no se pudo generar (¿TRNG?)");
        if (!gen_facil_valida(f)) return mal(d, n, "no sale como Caballo.Puerta.Nube.Lento.Mar.27");
        if (strspn(f, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789.") != strlen(f))
            return mal(d, n, "lleva algo que no es letra, cifra o punto");
    }
    // Las opciones de la bóveda en modo «fácil» dan lo mismo (y los modos raros se arreglan).
    OpcionesGen o;
    o.frase = GEN_MODO_FACIL;
    if (!gen_con_opciones(f, sizeof(f), o) || !gen_facil_valida(f)) return mal(d, n, "con el modo «fácil» no sale igual");
    if (!cerca(gen_bits_opciones(o), b, 1e-9) || gen_opciones_problema(o)) return mal(d, n, "el modo «fácil» da otros bits");
    o.frase = 9;
    gen_opciones_arreglar(o);
    if (o.frase > GEN_MODO_FACIL) return mal(d, n, "un modo desconocido no se arregla");
    // Y la comprobación no se deja engañar.
    if (!gen_facil_valida("Caballo.Puerta.Nube.Lento.Mar.27")) return mal(d, n, "no da por buena Caballo.Puerta.Nube.Lento.Mar.27");
    const char *malas[] = {"Caballo.Puerta.Nube.Lento.Mar", "caballo.Puerta.Nube.Lento.Mar.27", "Caballo.Puerta.Nube.Lento.Mar.2",
                           "Caballo.Puerta.Nube.Lento.27", "Caballo.Puerta.Nube.Lento.Mar.Sol.27",
                           "Caballo-Puerta-Nube-Lento-Mar-27", "Xqzt.Puerta.Nube.Lento.Mar.27"};
    for (const char *m : malas)
        if (gen_facil_valida(m)) return mal(d, n, "da por buena «%s»", m);
    cripto_borrar(f, sizeof(f));
    snprintf(d, n, "2048 palabras; 5 con mayúscula, puntos y 2 cifras = %.1f bits; solo letras, cifras y puntos", b);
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
            if (!azar_menor(k, &r) || r >= k) return mal(d, n, "el TRNG no responde o se sale del rango");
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
        return mal(d, n, "reparto desigual en [0, %lu) dos veces seguidas: chi² = %.1f (límite %.1f)", (unsigned long)k, s, limite);
    return true;
}

static bool t_gen_sin_sesgo(char *d, size_t n)
{
    double x7, x10, x76;
    // Límites con p = 0,001 (gl = k - 1): 6 → 22,46; 9 → 27,88; 75 → 120,0
    if (!chi2(7, 7000, 22.46, &x7, d, n) || !chi2(10, 10000, 27.88, &x10, d, n) || !chi2(76, 15200, 120.0, &x76, d, n))
        return false;
    snprintf(d, n, "chi²: %.1f (7), %.1f (10), %.1f (76)", x7, x10, x76);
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
            return mal(d, n, "HOTP (RFC 4226) contador %u: %06lu", (unsigned)i, (unsigned long)c);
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
            return mal(d, n, "no se pudo calcular (HMAC)");
        if (a != c.s1 || b != c.s256 || e != c.s512)
            return mal(d, n, "TOTP (RFC 6238) en t = %llu: %08lu %08lu %08lu", (unsigned long long)c.t, (unsigned long)a,
                       (unsigned long)b, (unsigned long)e);
    }
    snprintf(d, n, "HOTP 10 de 10 y TOTP 18 de 18 (SHA-1, SHA-256 y SHA-512)");
    return true;
}

static bool t_otp_base32(char *d, size_t n)
{
    struct Caso { const char *b32, *claro; };
    static const Caso C[] = {{"", ""},           {"MY======", "f"},         {"MZXQ====", "fo"},     {"MZXW6===", "foo"},
                             {"MZXW6YQ=", "foob"}, {"MZXW6YTB", "fooba"},   {"MZXW6YTBOI======", "foobar"},
                             {"mzxw 6ytb oi", "foobar"}};
    for (const Caso &c : C) {
        uint8_t b[16];
        size_t k = 0;
        if (!otp_base32(c.b32, b, sizeof(b), &k) || k != strlen(c.claro) || memcmp(b, c.claro, k))
            return mal(d, n, "base32 «%s» no da «%s»", c.b32, c.claro);
    }
    uint8_t b[16];
    size_t k;
    if (otp_base32("MZ1W", b, sizeof(b), &k) || otp_base32("MZ0W", b, sizeof(b), &k) || otp_base32("MY==A", b, sizeof(b), &k))
        return mal(d, n, "acepta un base32 que no vale (1, 0 o algo tras el =)");
    if (!otp_secreto_valido("JBSWY3DPEHPK3PXP") || otp_secreto_valido("MZXW6===") || otp_secreto_valido("JBSW Y3DP E!"))
        return mal(d, n, "comprueba mal los secretos (al menos 80 bits)");
    snprintf(d, n, "RFC 4648, con minúsculas y espacios; secretos de 80 bits o más");
    return true;
}

// --- 6. Cronómetro y temporizador ------------------------------------------------------------------------------------
static bool t_crono(char *d, size_t n)
{
    Cronometro c;
    crono_iniciar(c, 1000);
    crono_vuelta(c, 3500);
    crono_parar(c, 4000);
    if (crono_ms(c, 9000) != 3000) return mal(d, n, "parado sigue contando: %lu ms", (unsigned long)crono_ms(c, 9000));
    crono_iniciar(c, 10000);
    crono_vuelta(c, 11000);
    if (crono_ms(c, 12000) != 5000 || c.n_vueltas != 2 || c.vuelta[0] != 4000 || c.vuelta[1] != 2500)
        return mal(d, n, "vueltas o tiempo mal (%lu ms)", (unsigned long)crono_ms(c, 12000));
    crono_reiniciar(c);
    if (crono_ms(c, 20000) || c.marcha || c.n_vueltas) return mal(d, n, "reiniciar no lo deja a cero");
    char t[16];
    texto_tiempo(65400, true, t, sizeof(t));
    if (strcmp(t, "01:05,4")) return mal(d, n, "65,4 s se escribe «%s»", t);
    texto_tiempo(3723000, true, t, sizeof(t));
    if (strcmp(t, "1:02:03")) return mal(d, n, "1 h 2 min 3 s se escribe «%s»", t);
    snprintf(d, n, "marcha, pausa, vueltas y «01:05,4»");
    return true;
}

static bool t_temporizador(char *d, size_t n)
{
    Temporizador t;
    temp_poner(t, 5000);
    temp_iniciar(t, 100);
    if (temp_comprobar(t, 3000) || temp_restante(t, 3000) != 2100) return mal(d, n, "cuenta atrás mal");
    temp_parar(t, 3000);
    if (temp_restante(t, 60000) != 2100) return mal(d, n, "en pausa sigue bajando");
    temp_iniciar(t, 70000);
    if (temp_comprobar(t, 72099)) return mal(d, n, "suena antes de tiempo");
    if (!temp_comprobar(t, 72100) || !t.sonando) return mal(d, n, "no suena al llegar a cero");
    if (temp_comprobar(t, 80000)) return mal(d, n, "avisa dos veces");
    temp_callar(t);
    temp_reiniciar(t);
    if (t.sonando || temp_restante(t, 0) != 5000) return mal(d, n, "reiniciar no vuelve a 5 s");
    // El reloj de millis() da la vuelta cada 49 días: también tiene que funcionar.
    temp_poner(t, 1000);
    temp_iniciar(t, 0xFFFFFE00u);
    if (temp_comprobar(t, 0x00000100u) || !temp_comprobar(t, 0x000001E8u)) return mal(d, n, "falla al dar la vuelta millis()");
    snprintf(d, n, "cuenta atrás, pausa y un solo aviso al llegar a cero");
    return true;
}

// --- 7. Sol -------------------------------------------------------------------------------------------------------------
static bool t_sol(char *d, size_t n)
{
    struct Caso { const char *nombre; int y, m, dd; double lat, lon, sal, pue; };
    // Minutos UTC del método completo de la NOAA (Python); aquí se usa el corto: ±3 min.
    static const Caso C[] = {
        {"Madrid 21-jun", 2026, 6, 21, 40.4168, -3.7038, 284.8, 1188.5},
        {"Madrid 21-dic", 2026, 12, 21, 40.4168, -3.7038, 454.3, 1011.4},
        {"Madrid 5-dic", 2026, 12, 5, 40.4168, -3.7038, 442.4, 1008.2},
        {"Ecuador 20-mar", 2026, 3, 20, 0, 0, 364.2, 1090.7},
        {"Sídney 15-ene", 2026, 1, 15, -33.8688, 151.2093, -300.5, 549.0},
    };
    for (const Caso &c : C) {
        double s = 0, p = 0, md = 0;
        if (sol_horas(c.y, c.m, c.dd, c.lat, c.lon, &s, &p, &md) != SOL_NORMAL) return mal(d, n, "%s: no sale el sol", c.nombre);
        if (!cerca(s, c.sal, 3) || !cerca(p, c.pue, 3))
            return mal(d, n, "%s: salida %.1f y puesta %.1f min UTC (deberían ser %.1f y %.1f)", c.nombre, s, p, c.sal, c.pue);
    }
    double s, p, md;
    if (sol_horas(2026, 12, 21, 69.6492, 18.9553, &s, &p, &md) != SOL_NOCHE_POLAR) return mal(d, n, "Tromsø en diciembre: falta la noche polar");
    if (sol_horas(2026, 6, 21, 69.6492, 18.9553, &s, &p, &md) != SOL_MEDIANOCHE) return mal(d, n, "Tromsø en junio: falta el sol de medianoche");
    snprintf(d, n, "Madrid 21-jun: 6:45 y 21:49 (hora de verano); noche polar y sol de medianoche");
    return true;
}

// --- 8. Equipo --------------------------------------------------------------------------------------------------------------
static bool t_equipo_calculos(char *d, size_t n)
{
    if (bateria_porcentaje(4250) != 100 || bateria_porcentaje(4200) != 100 || bateria_porcentaje(3300) != 0 ||
        bateria_porcentaje(3000) != 0 || bateria_porcentaje(3700) != 30)
        return mal(d, n, "porcentaje de batería mal (4,2 V = 100 %%, 3,7 V = 30 %%, 3,3 V = 0 %%)");
    for (uint32_t mv = 3000; mv < 4300; mv += 10)
        if (bateria_porcentaje(mv + 10) < bateria_porcentaje(mv)) return mal(d, n, "el porcentaje baja al subir la tensión");
    struct Caso { uint64_t b; const char *txt; };
    static const Caso C[] = {{512ULL * 1024 * 1024, "512 MB"}, {31890000000ULL, "29,7 GB"}, {2048, "2 KB"}};
    char t[24];
    for (const Caso &c : C) {
        texto_tamano(c.b, t, sizeof(t));
        if (strcmp(t, c.txt)) return mal(d, n, "%llu bytes se escriben «%s» (debería ser «%s»)", (unsigned long long)c.b, t, c.txt);
    }
    snprintf(d, n, "batería: 3,7 V = 30 %%; tarjeta: «29,7 GB»");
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
            if (!azar_dado(6, &r) || r < 1 || r > 6) return mal(d, n, "un dado de 6 dio %lu", (unsigned long)r);
            cuenta[r]++;
        }
        s = 0;
        for (int i = 1; i <= 6; i++) s += (cuenta[i] - 1000.0) * (cuenta[i] - 1000.0) / 1000.0;
        if (s <= 20.52) break;
    }
    if (s > 20.52) return mal(d, n, "dado cargado dos veces seguidas: chi² = %.1f (límite 20,5)", s);
    static const uint32_t CARAS[] = {4, 8, 10, 12, 20, 100};
    for (uint32_t caras : CARAS)
        for (int i = 0; i < 300; i++) {
            uint32_t r;
            if (!azar_dado(caras, &r) || r < 1 || r > caras) return mal(d, n, "un dado de %lu dio %lu", (unsigned long)caras, (unsigned long)r);
        }
    int caras = 0;
    for (int intento = 0; intento < INTENTOS_AZAR; intento++) {
        caras = 0;
        for (int i = 0; i < 4000; i++) {
            bool c;
            if (!azar_moneda(&c)) return mal(d, n, "la moneda no responde (TRNG)");
            caras += c;
        }
        if (caras >= 2000 - 253 && caras <= 2000 + 253) break;
    }
    azar_borrar();
    if (caras < 2000 - 253 || caras > 2000 + 253) return mal(d, n, "moneda trucada dos veces seguidas: %d caras de 4000", caras);
    snprintf(d, n, "6000 dados (chi² %.1f) y %d caras de 4000", s, caras);
    return true;
}

const Prueba PRUEBAS_UTILIDADES[] = {
    {"Calculadora: operaciones y prioridad", 0, t_calc_basica},
    {"Calculadora científica", 0, t_calc_cientifica},
    {"Calculadora: errores explicados", 0, t_calc_errores},
    {"Calculadora: resultado con coma", 0, t_calc_formato},
    {"Calendario: bisiestos y días de la semana", 0, t_cal_bisiestos},
    {"Calendario: Pascua", 0, t_cal_pascua},
    {"Calendario: las 10 fiestas nacionales", 0, t_cal_festivos},
    {"Calendario: sumar días y fechas guardadas", 0, t_cal_fechas},
    {"GPS: distancias y direcciones", 0, t_geo_distancias},
    {"GPS: coordenadas escritas a mano", 0, t_geo_textos},
    {"Generador: contraseñas", 0, t_gen_claves},
    {"Generador: frases de palabras", 0, t_gen_frases},
    {"Generador: fácil de recordar (5 palabras, puntos y 2 cifras)", 0, t_gen_facil},
    {"Generador: símbolos a elegir (- _, todos, los míos)", 0, t_gen_opciones},
    {"Generador, dados y moneda: sin sesgo", 0, t_gen_sin_sesgo},
    {"Códigos TOTP (RFC 6238 y 4226)", 0, t_otp_rfc},
    {"Códigos TOTP: secretos en base32", 0, t_otp_base32},
    {"Cronómetro", 0, t_crono},
    {"Temporizador", 0, t_temporizador},
    {"Salida y puesta de sol", 0, t_sol},
    {"Estado del equipo: batería y tamaños", 0, t_equipo_calculos},
    {"Dados y moneda", 0, t_dados},
};
const size_t N_PRUEBAS_UTILIDADES = sizeof(PRUEBAS_UTILIDADES) / sizeof(PRUEBAS_UTILIDADES[0]);
