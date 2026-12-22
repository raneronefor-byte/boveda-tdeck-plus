// utilidades.cpp — Ver utilidades.h. Sin Arduino ni LVGL (se prueba en la Raspberry Pi).
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "crypto.h"
#include "idioma.h"
#include "textos.h"
#include "utilidades.h"
#include "bateria.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// =====================================================================================================
// Azar sin sesgo (TRNG)
// =====================================================================================================
static uint8_t s_reserva[64];
static size_t s_pos = sizeof(s_reserva);   // vacía: hay que pedir más al TRNG

static bool azar_u32(uint32_t *v)
{
    if (s_pos + 4 > sizeof(s_reserva)) {
        if (!trng_llenar(s_reserva, sizeof(s_reserva))) return false;
        s_pos = 0;
    }
    memcpy(v, s_reserva + s_pos, 4);
    cripto_borrar(s_reserva + s_pos, 4);   // lo usado no se queda en la RAM
    s_pos += 4;
    return true;
}

void azar_borrar()
{
    cripto_borrar(s_reserva, sizeof(s_reserva));
    s_pos = sizeof(s_reserva);
}

bool azar_menor(uint32_t n, uint32_t *r)
{
    if (!r || n == 0) return false;
    if (n == 1) {
        *r = 0;
        return true;
    }
    // Se descartan los valores del último trozo incompleto: así cada resultado sale igual de a menudo.
    uint64_t limite = 0x100000000ULL - (0x100000000ULL % n);
    for (int intento = 0; intento < 64; intento++) {
        uint32_t v;
        if (!azar_u32(&v)) return false;
        if ((uint64_t)v < limite) {
            *r = v % n;
            return true;
        }
    }
    return false;   // (con un TRNG sano no pasa nunca)
}

bool azar_dado(uint32_t caras, uint32_t *r)
{
    uint32_t v;
    if (caras < 2 || !azar_menor(caras, &v)) return false;
    *r = v + 1;
    return true;
}

bool azar_moneda(bool *cara)
{
    uint32_t v;
    if (!cara || !azar_menor(2, &v)) return false;
    *cara = v == 0;
    return true;
}

// =====================================================================================================
// 1. Calculadora: análisis descendente recursivo
// =====================================================================================================
namespace {
struct Analizador {
    const char *p;
    bool grados;
    const char *error;   // nullptr = sin error
    int nivel;

    void saltar_espacios()
    {
        while (*p == ' ' || *p == '\t') p++;
    }
    // ¿Empieza aquí 'txt' (bytes UTF-8)? Si sí, lo salta.
    bool toma(const char *txt)
    {
        saltar_espacios();
        size_t l = strlen(txt);
        if (strncmp(p, txt, l) != 0) return false;
        p += l;
        return true;
    }
    double fallo(const char *e)
    {
        if (!error) error = e;
        return 0;
    }

    double numero()
    {
        saltar_espacios();
        const char *ini = p;
        double v = 0;
        bool cifras = false;
        while (*p >= '0' && *p <= '9') {
            v = v * 10 + (*p - '0');
            p++;
            cifras = true;
        }
        if (*p == ',' || *p == '.') {
            p++;
            double f = 0.1;
            while (*p >= '0' && *p <= '9') {
                v += (*p - '0') * f;
                f /= 10;
                p++;
                cifras = true;
            }
        }
        if (!cifras) {
            p = ini;
            return fallo(TXT(FALTA_UN_NUMERO));
        }
        return v;
    }

    double a_radianes(double x) { return grados ? x * M_PI / 180.0 : x; }
    double de_radianes(double x) { return grados ? x * 180.0 / M_PI : x; }

    // seno/coseno/tangente con los ángulos exactos (sin(180°) = 0, no 1,2e-16)
    double trig(int cual, double x)
    {
        if (grados) {
            double r = fmod(x, 360.0);
            if (r < 0) r += 360.0;
            if (fmod(r, 90.0) == 0.0) {
                int k = (int)(r / 90.0);   // 0, 1, 2, 3
                static const double SEN[4] = {0, 1, 0, -1}, COS[4] = {1, 0, -1, 0};
                if (cual == 0) return SEN[k];
                if (cual == 1) return COS[k];
                if (k == 1 || k == 3) return fallo(TXT(LA_TANGENTE_DE_90_NO_EXISTE));
                return 0;
            }
        }
        double a = a_radianes(x);
        double v = cual == 0 ? sin(a) : cual == 1 ? cos(a) : tan(a);
        if (fabs(v) < 1e-15) v = 0;
        return v;
    }

    double funcion(const char *nombre, double x)
    {
        if (!strcmp(nombre, "sqrt") || !strcmp(nombre, "raiz")) {
            if (x < 0) return fallo(TXT(RAIZ_DE_UN_NUMERO_NEGATIVO));
            return sqrt(x);
        }
        if (!strcmp(nombre, "sin") || !strcmp(nombre, "sen")) return trig(0, x);
        if (!strcmp(nombre, "cos")) return trig(1, x);
        if (!strcmp(nombre, "tan")) return trig(2, x);
        if (!strcmp(nombre, "asin") || !strcmp(nombre, "asen") || !strcmp(nombre, "acos")) {
            if (x < -1 || x > 1) return fallo(TXT(EL_ARCOSENO_Y_EL_ARCOCOSENO_VAN));
            return de_radianes(nombre[1] == 'c' ? acos(x) : asin(x));
        }
        if (!strcmp(nombre, "atan")) return de_radianes(atan(x));
        if (!strcmp(nombre, "log")) {
            if (x <= 0) return fallo(TXT(EL_LOGARITMO_SOLO_EXISTE_PARA));
            return log10(x);
        }
        if (!strcmp(nombre, "ln")) {
            if (x <= 0) return fallo(TXT(EL_LOGARITMO_SOLO_EXISTE_PARA));
            return log(x);
        }
        if (!strcmp(nombre, "exp")) return exp(x);
        if (!strcmp(nombre, "abs")) return fabs(x);
        return fallo(TXT(FUNCION_DESCONOCIDA));
    }

    double primario()
    {
        if (++nivel > 40) return fallo(TXT(DEMASIADOS_PARENTESIS));
        double v = 0;
        saltar_espacios();
        if (toma("(")) {
            v = expresion();
            if (!error && !toma(")")) fallo(TXT(FALTA_CERRAR_UN_PARENTESIS));
        } else if (toma("\xE2\x88\x9A")) {   // √
            v = postfijo();
            if (!error) v = funcion("sqrt", v);
        } else if (toma("\xCF\x80")) {       // π
            v = M_PI;
        } else if ((*p >= '0' && *p <= '9') || *p == ',' || *p == '.') {
            v = numero();
        } else if ((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z')) {
            char nombre[8];
            size_t l = 0;
            while (((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z')) && l + 1 < sizeof(nombre)) {
                char c = *p++;
                nombre[l++] = (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c;
            }
            nombre[l] = 0;
            if ((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z')) {
                v = fallo(TXT(NOMBRE_DESCONOCIDO));
            } else if (!strcmp(nombre, "pi")) {
                v = M_PI;
            } else if (!strcmp(nombre, "e")) {
                v = M_E;
            } else if (toma("(")) {
                double x = expresion();
                if (!error && !toma(")")) fallo(TXT(FALTA_CERRAR_UN_PARENTESIS));
                if (!error) v = funcion(nombre, x);
            } else {
                v = fallo(TXT(TRAS_UNA_FUNCION_VA_UN));
            }
        } else if (*p == 0) {
            v = fallo(TXT(LA_EXPRESION_ESTA_INCOMPLETA));
        } else {
            v = fallo(TXT(HAY_UN_SIGNO_QUE_NO_SE_ENTIENDE));
        }
        nivel--;
        return v;
    }

    double postfijo()
    {
        double v = primario();
        for (;;) {
            if (error) return 0;
            if (toma("!")) {
                if (v < 0 || v != floor(v) || v > 170) return fallo(TXT(EL_FACTORIAL_ES_PARA_ENTEROS_DE));
                double f = 1;
                for (int i = 2; i <= (int)v; i++) f *= i;
                v = f;
            } else if (toma("%")) {
                v /= 100.0;
            } else {
                return v;
            }
        }
    }

    double unario()
    {
        if (toma("-") || toma("\xE2\x88\x92")) return -unario();   // - o − (signo menos)
        if (toma("+")) return unario();
        return potencia();
    }

    double potencia()
    {
        double base = postfijo();
        if (error) return 0;
        if (toma("^")) {
            double e = unario();   // por la derecha: 2^3^2 = 2^9
            if (error) return 0;
            if (base == 0 && e < 0) return fallo(TXT(DIVISION_POR_CERO));
            if (base < 0 && e != floor(e)) return fallo(TXT(POTENCIA_DE_UN_NEGATIVO_CON));
            return pow(base, e);
        }
        return base;
    }

    double termino()
    {
        double v = unario();
        for (;;) {
            if (error) return 0;
            if (toma("*") || toma("\xC3\x97")) {   // * ×
                v *= unario();
            } else if (toma("/") || toma("\xC3\xB7") || toma(":")) {   // / ÷ :
                double d = unario();
                if (error) return 0;
                if (d == 0) return fallo(TXT(DIVISION_POR_CERO));
                v /= d;
            } else {
                return v;
            }
        }
    }

    double expresion()
    {
        double v = termino();
        for (;;) {
            if (error) return 0;
            if (toma("+")) v += termino();
            else if (toma("-") || toma("\xE2\x88\x92")) v -= termino();
            else return v;
        }
    }
};
}

bool calc_evaluar(const char *expr, bool grados, double *res, char *error, size_t n)
{
    if (error && n) error[0] = 0;
    Analizador a{expr ? expr : "", grados, nullptr, 0};
    a.saltar_espacios();
    double v = 0;
    if (!*a.p) a.error = TXT(ESCRIBE_UNA_OPERACION);
    else v = a.expresion();
    a.saltar_espacios();
    if (!a.error && *a.p) a.error = (*a.p == ')') ? TXT(SOBRA_UN_PARENTESIS) : TXT(FALTA_UN_SIGNO_ENTRE_DOS_NUMEROS);
    if (!a.error && (isnan(v) || isinf(v))) a.error = TXT(EL_RESULTADO_ES_DEMASIADO_GRANDE);
    if (a.error) {
        if (error && n) snprintf(error, n, "%s", a.error);
        return false;
    }
    if (v == 0) v = 0;   // sin "-0"
    *res = v;
    return true;
}

void calc_formatear(double v, char *out, size_t n)
{
    if (!out || !n) return;
    if (v == 0) v = 0;
    char b[40];
    snprintf(b, sizeof(b), "%.10g", v);
    // 1e+20 -> 1e20 ; 1.5e-07 -> 1,5e-7 ; el punto, con el separador decimal del idioma
    size_t u = 0;
    for (const char *s = b; *s && u + 1 < n; s++) {
        if (*s == '.') {
            out[u++] = idioma_coma_decimal();
        } else if (*s == 'e') {
            out[u++] = 'e';
            if (s[1] == '+') s++;
            else if (s[1] == '-' && u + 1 < n) out[u++] = *++s;
            while (s[1] == '0' && s[2]) s++;   // ceros de delante del exponente
        } else {
            out[u++] = *s;
        }
    }
    out[u] = 0;
}

// =====================================================================================================
// 2. Calendario
// =====================================================================================================
bool cal_bisiesto(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }

int cal_dias_mes(int y, int m)
{
    static const int D[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (m < 1 || m > 12) return 0;
    return (m == 2 && cal_bisiesto(y)) ? 29 : D[m - 1];
}

// Días desde 1970-01-01 (H. Hinnant) y al revés.
static int64_t dias_desde_civil(int y, int m, int d)
{
    y -= m <= 2;
    const int64_t era = (y >= 0 ? y : y - 399) / 400;
    const int64_t yoe = y - era * 400;
    const int64_t doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const int64_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

static void civil_desde_dias(int64_t z, int *y, int *m, int *d)
{
    z += 719468;
    const int64_t era = (z >= 0 ? z : z - 146096) / 146097;
    const int64_t doe = z - era * 146097;
    const int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const int64_t mp = (5 * doy + 2) / 153;
    *d = (int)(doy - (153 * mp + 2) / 5 + 1);
    *m = (int)(mp < 10 ? mp + 3 : mp - 9);
    *y = (int)(yoe + era * 400 + (*m <= 2));
}

int cal_dia_semana(int y, int m, int d)
{
    int64_t z = dias_desde_civil(y, m, d);   // 1970-01-01 fue jueves (3)
    int w = (int)((z + 3) % 7);
    return w < 0 ? w + 7 : w;
}

void cal_pascua(int y, int *mes, int *dia)
{
    int a = y % 19, b = y / 100, c = y % 100, d = b / 4, e = b % 4, f = (b + 8) / 25, g = (b - f + 1) / 3;
    int h = (19 * a + b - d - g + 15) % 30, i = c / 4, k = c % 4;
    int l = (32 + 2 * e + 2 * i - h - k) % 7, m = (a + 11 * h + 22 * l) / 451;
    *mes = (h + l - 7 * m + 114) / 31;
    *dia = (h + l - 7 * m + 114) % 31 + 1;
}

const char *cal_festivo(int y, int m, int d)
{
    struct Fijo { uint8_t m, d; IdTexto nombre; };
    static const Fijo FIJOS[] = {
        {1, 1, TX_ANO_NUEVO},           {1, 6, TX_EPIFANIA_DEL_SENOR},         {5, 1, TX_FIESTA_DEL_TRABAJO},
        {8, 15, TX_ASUNCION_DE_LA_VIRGEN}, {10, 12, TX_FIESTA_NACIONAL_DE_ESPANA}, {11, 1, TX_TODOS_LOS_SANTOS},
        {12, 6, TX_DIA_DE_LA_CONSTITUCION}, {12, 8, TX_INMACULADA_CONCEPCION}, {12, 25, TX_NAVIDAD},
    };
    for (const Fijo &f : FIJOS)
        if (f.m == m && f.d == d) return texto_de(f.nombre);
    int pm, pd;
    cal_pascua(y, &pm, &pd);
    int vy = y, vm = pm, vd = pd;
    cal_sumar_dias(&vy, &vm, &vd, -2);
    if (vm == m && vd == d) return TXT(VIERNES_SANTO);
    return nullptr;
}

const char *cal_nombre_mes(int m)
{
    return idioma_mes(m);
}

const char *cal_nombre_dia(int w)
{
    return (w >= 0 && w < 7) ? idioma_dia_semana((w + 1) % 7) : "?";   // idioma: 0 = domingo
}

uint32_t cal_fecha(int y, int m, int d) { return (uint32_t)(y * 10000 + m * 100 + d); }

bool cal_desde_fecha(uint32_t f, int *y, int *m, int *d)
{
    *y = (int)(f / 10000);
    *m = (int)(f / 100 % 100);
    *d = (int)(f % 100);
    return *y >= 1900 && *y <= 2200 && *m >= 1 && *m <= 12 && *d >= 1 && *d <= cal_dias_mes(*y, *m);
}

void cal_sumar_dias(int *y, int *m, int *d, int dias)
{
    civil_desde_dias(dias_desde_civil(*y, *m, *d) + dias, y, m, d);
}

// =====================================================================================================
// 3. Distancias y direcciones
// =====================================================================================================
static double rad(double g) { return g * M_PI / 180.0; }

double geo_distancia_m(double lat1, double lon1, double lat2, double lon2)
{
    const double R = 6371008.8;   // radio medio de la Tierra (m)
    double dp = rad(lat2 - lat1), dl = rad(lon2 - lon1);
    double h = sin(dp / 2) * sin(dp / 2) + cos(rad(lat1)) * cos(rad(lat2)) * sin(dl / 2) * sin(dl / 2);
    if (h > 1) h = 1;
    return 2 * R * asin(sqrt(h));
}

double geo_rumbo(double lat1, double lon1, double lat2, double lon2)
{
    double p1 = rad(lat1), p2 = rad(lat2), dl = rad(lon2 - lon1);
    double y = sin(dl) * cos(p2), x = cos(p1) * sin(p2) - sin(p1) * cos(p2) * cos(dl);
    double g = atan2(y, x) * 180.0 / M_PI;
    g = fmod(g + 360.0, 360.0);
    return g;
}

const char *geo_cardinal(double g)
{
    static const IdTexto C[8] = {TX_RUMBO_N, TX_RUMBO_NE, TX_RUMBO_E, TX_RUMBO_SE,
                                 TX_RUMBO_S, TX_RUMBO_SO, TX_RUMBO_O, TX_RUMBO_NO};
    g = fmod(fmod(g, 360.0) + 360.0, 360.0);
    return texto_de(C[(int)((g + 22.5) / 45.0) % 8]);
}

// Número con 'dec' decimales y el separador decimal del idioma (coma en español, punto en inglés).
static void con_coma(double v, int dec, char *out, size_t n)
{
    snprintf(out, n, "%.*f", dec, v);
    const char c = idioma_coma_decimal();
    for (char *s = out; *s; s++)
        if (*s == '.') *s = c;
}

void geo_texto_distancia(double m, char *out, size_t n)
{
    char b[24];
    if (m < 1000) {
        snprintf(out, n, "%d m", (int)(m + 0.5));
    } else if (m < 100000) {
        con_coma(m / 1000.0, 1, b, sizeof(b));
        snprintf(out, n, NO_T("%s km"), b);
    } else {
        snprintf(out, n, NO_T("%ld km"), (long)(m / 1000.0 + 0.5));
    }
}

void geo_texto_coord(double lat, double lon, char *out, size_t n)
{
    char a[24], b[24];
    con_coma(fabs(lat), 5, a, sizeof(a));
    con_coma(fabs(lon), 5, b, sizeof(b));
    snprintf(out, n, "%s° %s  %s° %s", a, texto_de(lat < 0 ? TX_RUMBO_S : TX_RUMBO_N), b,
             texto_de(lon < 0 ? TX_RUMBO_O : TX_RUMBO_E));
}

bool geo_leer(const char *s, bool es_latitud, double *v)
{
    if (!s || !v) return false;
    while (*s == ' ') s++;
    int signo = 1;
    if (*s == '-' || *s == '+') {
        if (*s == '-') signo = -1;
        s++;
    }
    double x = 0;
    bool cifras = false;
    while (*s >= '0' && *s <= '9') {
        x = x * 10 + (*s++ - '0');
        cifras = true;
    }
    if (*s == ',' || *s == '.') {
        s++;
        double f = 0.1;
        while (*s >= '0' && *s <= '9') {
            x += (*s++ - '0') * f;
            f /= 10;
            cifras = true;
        }
    }
    if (!cifras) return false;
    if (!strncmp(s, "\xC2\xB0", 2)) s += 2;   // °
    while (*s == ' ') s++;
    char c = *s;
    if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
    if (c) {
        bool ok = es_latitud ? (c == 'N' || c == 'S') : (c == 'E' || c == 'O' || c == 'W');
        if (!ok || signo < 0) return false;
        if (c == 'S' || c == 'O' || c == 'W') signo = -1;
        s++;
        while (*s == ' ') s++;
        if (*s) return false;
    }
    x *= signo;
    if (fabs(x) > (es_latitud ? 90.0 : 180.0)) return false;
    *v = x;
    return true;
}

// =====================================================================================================
// 4. Generador
// =====================================================================================================
static const char MAYUS[] = NO_T("ABCDEFGHIJKLMNOPQRSTUVWXYZ");
static const char MINUS[] = "abcdefghijklmnopqrstuvwxyz";
static const char CIFRAS[] = "0123456789";
static const char SIMBOLOS[] = GEN_SIMBOLOS_TODOS;
static const char PARECIDOS[] = NO_T("0Oo1lI");

static size_t juego(uint8_t cual, bool sin_parecidos, char *out, size_t n, const char *simbolos)
{
    const char *base = cual == GEN_MAYUS    ? MAYUS
                       : cual == GEN_MINUS  ? MINUS
                       : cual == GEN_CIFRAS ? CIFRAS
                       : simbolos           ? simbolos
                                            : SIMBOLOS;
    size_t u = 0;
    for (const char *s = base; *s; s++) {
        if (sin_parecidos && strchr(PARECIDOS, *s)) continue;
        if (u + 1 < n) out[u++] = *s;
    }
    if (n) out[u] = 0;
    return u;
}

size_t gen_alfabeto(uint8_t juegos, bool sin_parecidos, char *out, size_t n, const char *simbolos)
{
    size_t u = 0;
    if (n) out[0] = 0;
    for (uint8_t j = 1; j <= GEN_SIMBOLOS; j <<= 1)
        if (juegos & j) u += juego(j, sin_parecidos, out + u, n > u ? n - u : 0, simbolos);
    return u;
}

double gen_bits_clave(size_t largo, uint8_t juegos, bool sin_parecidos, const char *simbolos)
{
    char a[100];
    size_t n = gen_alfabeto(juegos, sin_parecidos, a, sizeof(a), simbolos);
    return n > 1 ? (double)largo * log2((double)n) : 0;
}

bool gen_clave(char *out, size_t largo, uint8_t juegos, bool sin_parecidos, const char *simbolos)
{
    if (!out || largo < GEN_LARGO_MIN || largo > GEN_LARGO_MAX || !(juegos & 15)) return false;
    if ((juegos & GEN_SIMBOLOS) && simbolos && !simbolos[0]) return false;   // símbolos, pero ninguno
    char a[100];
    size_t n = gen_alfabeto(juegos, sin_parecidos, a, sizeof(a), simbolos);
    if (n < 2) return false;
    bool ok = false;
    // Se repite hasta que tenga al menos uno de cada juego (así todas las válidas salen igual de a menudo).
    for (int intento = 0; intento < 200 && !ok; intento++) {
        uint8_t vistos = 0;
        size_t i = 0;
        for (; i < largo; i++) {
            uint32_t k;
            if (!azar_menor((uint32_t)n, &k)) break;
            out[i] = a[k];
            for (uint8_t j = 1; j <= GEN_SIMBOLOS; j <<= 1) {
                char g[GEN_MIOS_MAX + 8];
                if ((juegos & j) && juego(j, sin_parecidos, g, sizeof(g), simbolos) && strchr(g, out[i])) vistos |= j;
            }
        }
        if (i < largo) break;   // el TRNG falló
        out[largo] = 0;
        ok = (vistos & juegos) == (juegos & 15);
    }
    azar_borrar();
    if (!ok) cripto_borrar(out, largo + 1);
    return ok;
}

const char *const *gen_palabras(uint16_t *n)
{
    bool en = idioma_actual() == IDIOMA_EN;
    if (n) *n = en ? N_PALABRAS_EN : N_PALABRAS_ES;
    return en ? PALABRAS_EN : PALABRAS_ES;
}

double gen_bits_frase(int palabras, bool numero)
{
    uint16_t np = 0;
    gen_palabras(&np);
    return palabras * log2((double)np) + (numero ? log2(100.0) : 0);
}

bool gen_frase(char *out, size_t n, int palabras, char sep, bool mayus, bool numero)
{
    if (!out || !n || palabras < GEN_PALABRAS_MIN || palabras > GEN_PALABRAS_MAX) return false;
    uint16_t np = 0;
    const char *const *lista = gen_palabras(&np);   // la del idioma de la Bóveda
    size_t u = 0;
    bool ok = true;
    for (int i = 0; i < palabras && ok; i++) {
        uint32_t k;
        ok = azar_menor(np, &k);
        if (!ok) break;
        const char *w = lista[k];
        size_t l = strlen(w);
        ok = u + l + 2 < n;
        if (!ok) break;
        if (i && sep) out[u++] = sep;
        memcpy(out + u, w, l);
        if (mayus && out[u] >= 'a' && out[u] <= 'z') out[u] = (char)(out[u] - 'a' + 'A');
        u += l;
    }
    if (ok && numero) {
        uint32_t k;
        ok = azar_menor(100, &k) && u + 4 < n;
        if (ok) {
            if (sep) out[u++] = sep;
            out[u++] = (char)('0' + k / 10);
            out[u++] = (char)('0' + k % 10);
        }
    }
    azar_borrar();
    if (!ok) {
        cripto_borrar(out, n);
        return false;
    }
    out[u] = 0;
    return true;
}

bool gen_facil(char *out, size_t n)
{
    return gen_frase(out, n, GEN_FACIL_PALABRAS, '.', true, true);
}

// ¿Está 'w' en la lista? (Las dos están en orden alfabético: búsqueda binaria.)
static bool en_lista(const char *const *lista, uint16_t n, const char *w)
{
    int a = 0, b = (int)n - 1;
    while (a <= b) {
        int m = (a + b) / 2, c = strcmp(lista[m], w);
        if (c == 0) return true;
        if (c < 0) a = m + 1;
        else b = m - 1;
    }
    return false;
}

// Comprueba la forma: 5 palabras de una de las dos listas, todas de la misma (de 3 a 9 letras, la primera en
// mayúscula), cada una con un punto detrás, y 2 cifras al final. Solo letras ASCII, cifras y puntos: sale igual
// con teclado español o inglés.
bool gen_facil_valida(const char *f)
{
    if (!f) return false;
    bool es = true, en = true;   // ¿todas, de la lista española? ¿de la inglesa?
    const char *q = f;
    for (int p = 0; p < GEN_FACIL_PALABRAS; p++) {
        if (*q < 'A' || *q > 'Z') return false;
        char w[10];
        size_t l = 0;
        w[l++] = (char)(*q++ - 'A' + 'a');
        while (*q >= 'a' && *q <= 'z') {
            if (l >= 9) return false;
            w[l++] = *q++;
        }
        if (l < 3 || *q != '.') return false;
        w[l] = 0;
        q++;
        es = es && en_lista(PALABRAS_ES, N_PALABRAS_ES, w);
        en = en && en_lista(PALABRAS_EN, N_PALABRAS_EN, w);
        if (!es && !en) return false;
    }
    return q[0] >= '0' && q[0] <= '9' && q[1] >= '0' && q[1] <= '9' && q[2] == 0;
}

double gen_bits_facil()
{
    return gen_bits_frase(GEN_FACIL_PALABRAS, true);
}

const char *gen_fuerza(double bits)
{
    if (bits < 45) return TXT(DEBIL);
    if (bits < 60) return TXT(ACEPTABLE);
    if (bits < 80) return TXT(FUERTE);
    return TXT(MUY_FUERTE);
}

// --- Opciones (Utilidades, «Sugerir» y la web) ------------------------------------------------------------
size_t gen_simbolos_limpiar(const char *in, char *out, size_t n)
{
    size_t u = 0;
    if (!out || !n) return 0;
    out[0] = 0;
    for (const unsigned char *s = (const unsigned char *)(in ? in : ""); *s; s++) {
        char c = (char)*s;
        bool signo = *s > 0x20 && *s < 0x7F && !(c >= 'a' && c <= 'z') && !(c >= 'A' && c <= 'Z') && !(c >= '0' && c <= '9');
        if (!signo || memchr(out, c, u) || u >= GEN_MIOS_MAX || u + 1 >= n) continue;
        out[u++] = c;
        out[u] = 0;
    }
    return u;
}

void gen_opciones_arreglar(OpcionesGen &o)
{
    if (o.frase > GEN_MODO_FACIL) o.frase = GEN_MODO_FRASE;   // (antes de la V3, todo lo que no era 0 era frase)
    if (o.largo < GEN_LARGO_MIN) o.largo = GEN_LARGO_MIN;
    if (o.largo > GEN_LARGO_MAX) o.largo = GEN_LARGO_MAX;
    o.juegos &= (uint8_t)(GEN_MAYUS | GEN_MINUS | GEN_CIFRAS);
    if (!o.juegos) o.juegos = GEN_MAYUS | GEN_MINUS | GEN_CIFRAS;
    if (o.simbolos > GEN_SIM_MIOS) o.simbolos = GEN_SIM_TODOS;
    char m[GEN_MIOS_MAX + 1];
    o.mios[GEN_MIOS_MAX] = 0;
    gen_simbolos_limpiar(o.mios, m, sizeof(m));
    memcpy(o.mios, m, sizeof(m));
    o.sin_parecidos = o.sin_parecidos ? 1 : 0;
    if (o.palabras < GEN_PALABRAS_MIN) o.palabras = GEN_PALABRAS_MIN;
    if (o.palabras > GEN_PALABRAS_MAX) o.palabras = GEN_PALABRAS_MAX;
    if (o.sep != '-' && o.sep != ' ' && o.sep != '.' && o.sep != '_') o.sep = '-';
    o.mayus = o.mayus ? 1 : 0;
    o.numero = o.numero ? 1 : 0;
}

bool gen_opciones_iguales(const OpcionesGen &a, const OpcionesGen &b)
{
    return a.frase == b.frase && a.largo == b.largo && a.juegos == b.juegos && a.simbolos == b.simbolos &&
           !strcmp(a.mios, b.mios) && a.sin_parecidos == b.sin_parecidos && a.palabras == b.palabras && a.sep == b.sep &&
           a.mayus == b.mayus && a.numero == b.numero;
}

const char *gen_simbolos_de(const OpcionesGen &o, char *buf, size_t n)
{
    if (!buf || !n) return "";
    buf[0] = 0;
    switch (o.simbolos) {
    case GEN_SIM_GUIONES: snprintf(buf, n, "-_"); break;
    case GEN_SIM_TODOS: snprintf(buf, n, "%s", SIMBOLOS); break;
    case GEN_SIM_MIOS: gen_simbolos_limpiar(o.mios, buf, n); break;
    default: break;
    }
    return buf;
}

const char *gen_opciones_problema(const OpcionesGen &o)
{
    char s[GEN_MIOS_MAX + 1];
    if (!o.frase && o.simbolos == GEN_SIM_MIOS && !gen_simbolos_de(o, s, sizeof(s))[0])
        return TXT(ESCRIBE_EN_LOS_MIOS_LOS_SIMBOLOS);
    return nullptr;
}

// Los juegos y los símbolos de unas opciones ya arregladas.
static uint8_t juegos_de(const OpcionesGen &o, const char *sim)
{
    uint8_t j = o.juegos & (uint8_t)(GEN_MAYUS | GEN_MINUS | GEN_CIFRAS);
    return sim[0] ? (uint8_t)(j | GEN_SIMBOLOS) : j;
}

bool gen_con_opciones(char *out, size_t n, const OpcionesGen &op)
{
    OpcionesGen o = op;
    gen_opciones_arreglar(o);
    if (!out || !n || gen_opciones_problema(o)) return false;
    if (o.frase == GEN_MODO_FACIL) return gen_facil(out, n);
    if (o.frase) return gen_frase(out, n, o.palabras, o.sep, o.mayus, o.numero);
    if (n < (size_t)o.largo + 1) return false;
    char s[GEN_MIOS_MAX + 1];
    const char *sim = gen_simbolos_de(o, s, sizeof(s));
    return gen_clave(out, o.largo, juegos_de(o, sim), o.sin_parecidos, sim);
}

double gen_bits_opciones(const OpcionesGen &op)
{
    OpcionesGen o = op;
    gen_opciones_arreglar(o);
    if (o.frase == GEN_MODO_FACIL) return gen_bits_facil();
    if (o.frase) return gen_bits_frase(o.palabras, o.numero);
    char s[GEN_MIOS_MAX + 1];
    const char *sim = gen_simbolos_de(o, s, sizeof(s));
    return gen_bits_clave(o.largo, juegos_de(o, sim), o.sin_parecidos, sim);
}

// =====================================================================================================
// 5. TOTP / HOTP
// =====================================================================================================
bool otp_base32(const char *s, uint8_t *out, size_t max, size_t *n)
{
    static const char AB[] = NO_T("ABCDEFGHIJKLMNOPQRSTUVWXYZ234567");
    uint32_t acum = 0;
    int bits = 0;
    size_t u = 0;
    bool relleno = false;
    for (; s && *s; s++) {
        char c = *s;
        if (c == ' ' || c == '-') continue;
        if (c == '=') {
            relleno = true;
            continue;
        }
        if (relleno) return false;   // nada tras el relleno
        if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
        const char *k = strchr(AB, c);
        if (!k || !c) return false;
        acum = (acum << 5) | (uint32_t)(k - AB);
        bits += 5;
        if (bits >= 8) {
            bits -= 8;
            if (u >= max) return false;
            out[u++] = (uint8_t)(acum >> bits);
        }
        acum &= (1u << bits) - 1;
    }
    *n = u;
    return true;
}

bool otp_hotp(const uint8_t *clave, size_t nclave, uint64_t contador, uint8_t digitos, AlgOtp alg, uint32_t *codigo)
{
    if (!clave || !nclave || digitos < 6 || digitos > 8 || alg > OTP_SHA512 || !codigo) return false;
    uint8_t msg[8], h[64];
    for (int i = 7; i >= 0; i--) {
        msg[i] = (uint8_t)(contador & 0xFF);
        contador >>= 8;
    }
    size_t nh = 0;
    bool ok = hmac_alg((uint8_t)alg, clave, nclave, msg, sizeof(msg), h, &nh) && nh >= 20;
    if (ok) {
        uint8_t o = h[nh - 1] & 0x0F;
        uint32_t v = ((uint32_t)(h[o] & 0x7F) << 24) | ((uint32_t)h[o + 1] << 16) | ((uint32_t)h[o + 2] << 8) | h[o + 3];
        uint32_t m = 1;
        for (int i = 0; i < digitos; i++) m *= 10;
        *codigo = v % m;
    }
    cripto_borrar(h, sizeof(h));
    return ok;
}

bool otp_totp(const uint8_t *clave, size_t nclave, uint64_t t_unix, uint8_t periodo, uint8_t digitos, AlgOtp alg,
              uint32_t *codigo)
{
    if (!periodo) return false;
    return otp_hotp(clave, nclave, t_unix / periodo, digitos, alg, codigo);
}

bool otp_secreto_valido(const char *s)
{
    uint8_t b[128];
    size_t n = 0;
    bool ok = otp_base32(s, b, sizeof(b), &n) && n >= 10;
    cripto_borrar(b, sizeof(b));
    return ok;
}

const char *otp_nombre_alg(AlgOtp a)
{
    return a == OTP_SHA256 ? NO_T("SHA-256") : a == OTP_SHA512 ? NO_T("SHA-512") : NO_T("SHA-1");
}

// =====================================================================================================
// 6. Cronómetro y temporizador
// =====================================================================================================
void crono_iniciar(Cronometro &c, uint32_t ahora)
{
    if (c.marcha) return;
    c.marcha = true;
    c.inicio = ahora;
}

void crono_parar(Cronometro &c, uint32_t ahora)
{
    if (!c.marcha) return;
    c.acumulado += ahora - c.inicio;
    c.marcha = false;
}

void crono_reiniciar(Cronometro &c) { c = Cronometro(); }

uint32_t crono_ms(const Cronometro &c, uint32_t ahora) { return c.acumulado + (c.marcha ? ahora - c.inicio : 0); }

void crono_vuelta(Cronometro &c, uint32_t ahora)
{
    if (!c.marcha) return;
    memmove(c.vuelta + 1, c.vuelta, sizeof(c.vuelta[0]) * (CRONO_VUELTAS - 1));
    c.vuelta[0] = crono_ms(c, ahora);
    if (c.n_vueltas < CRONO_VUELTAS) c.n_vueltas++;
}

void temp_poner(Temporizador &t, uint32_t ms)
{
    t = Temporizador();
    t.duracion = t.restante = ms;
}

void temp_iniciar(Temporizador &t, uint32_t ahora)
{
    if (t.marcha || t.restante == 0) return;
    t.marcha = true;
    t.sonando = false;
    t.fin = ahora + t.restante;
}

void temp_parar(Temporizador &t, uint32_t ahora)
{
    if (!t.marcha) return;
    t.restante = temp_restante(t, ahora);
    t.marcha = false;
}

void temp_reiniciar(Temporizador &t) { temp_poner(t, t.duracion); }

uint32_t temp_restante(const Temporizador &t, uint32_t ahora)
{
    if (!t.marcha) return t.restante;
    int32_t q = (int32_t)(t.fin - ahora);
    return q > 0 ? (uint32_t)q : 0;
}

bool temp_comprobar(Temporizador &t, uint32_t ahora)
{
    if (!t.marcha || temp_restante(t, ahora) > 0) return false;
    t.marcha = false;
    t.restante = 0;
    t.sonando = true;
    return true;
}

void temp_callar(Temporizador &t) { t.sonando = false; }

void texto_tiempo(uint32_t ms, bool decimas, char *out, size_t n)
{
    uint32_t s = ms / 1000;
    if (s >= 3600) snprintf(out, n, "%lu:%02lu:%02lu", (unsigned long)(s / 3600), (unsigned long)(s / 60 % 60),
                            (unsigned long)(s % 60));
    else if (decimas) snprintf(out, n, "%02lu:%02lu%c%lu", (unsigned long)(s / 60), (unsigned long)(s % 60),
                               idioma_coma_decimal(), (unsigned long)(ms / 100 % 10));
    else snprintf(out, n, "%02lu:%02lu", (unsigned long)(s / 60), (unsigned long)(s % 60));
}

// =====================================================================================================
// 7. Salida y puesta de sol (NOAA, "General Solar Position Calculations")
// =====================================================================================================
static void sol_parametros(int doy, int dias_anio, double minutos_utc, double *eqtime, double *decl)
{
    double g = 2 * M_PI / dias_anio * (doy - 1 + (minutos_utc / 60.0 - 12) / 24.0);
    *eqtime = 229.18 * (0.000075 + 0.001868 * cos(g) - 0.032077 * sin(g) - 0.014615 * cos(2 * g) -
                        0.040849 * sin(2 * g));
    *decl = 0.006918 - 0.399912 * cos(g) + 0.070257 * sin(g) - 0.006758 * cos(2 * g) + 0.000907 * sin(2 * g) -
            0.002697 * cos(3 * g) + 0.00148 * sin(3 * g);
}

// cos del ángulo horario de la salida/puesta (fuera de [-1, 1]: no sale o no se pone)
static double sol_cos_h(double lat, double decl)
{
    return cos(rad(90.833)) / (cos(rad(lat)) * cos(decl)) - tan(rad(lat)) * tan(decl);
}

EstadoSol sol_horas(int y, int m, int d, double lat, double lon, double *salida, double *puesta, double *mediodia)
{
    int doy = (int)(dias_desde_civil(y, m, d) - dias_desde_civil(y, 1, 1)) + 1;
    int dias_anio = cal_bisiesto(y) ? 366 : 365;
    double eq, decl;
    sol_parametros(doy, dias_anio, 720, &eq, &decl);
    if (mediodia) *mediodia = 720 - 4 * lon - eq;
    double c = sol_cos_h(lat, decl);
    if (c > 1) return SOL_NOCHE_POLAR;
    if (c < -1) return SOL_MEDIANOCHE;
    for (int ev = 0; ev < 2; ev++) {
        double t = 720;
        for (int it = 0; it < 3; it++) {   // se afina con la hora del propio suceso
            sol_parametros(doy, dias_anio, t, &eq, &decl);
            double cc = sol_cos_h(lat, decl);
            if (cc > 1) cc = 1;
            if (cc < -1) cc = -1;
            double h = acos(cc) * 180.0 / M_PI;
            t = 720 - 4 * (lon + (ev == 0 ? h : -h)) - eq;
        }
        if (ev == 0) *salida = t;
        else *puesta = t;
    }
    return SOL_NORMAL;
}

// =====================================================================================================
// 8. Estado del equipo
// =====================================================================================================
// Curva de una batería de litio (LiPo de una celda) con poca carga: mV de verdad del 100 % al 0 %, de 5 en 5
// (bateria.h). La de cada batería, tras calibrarla, va en la NVS.
const uint16_t BAT_CURVA_LITIO[BAT_PUNTOS] = {4200, 4150, 4110, 4080, 4020, 3980, 3950, 3910, 3870, 3850, 3840,
                                              3820, 3800, 3790, 3770, 3750, 3730, 3710, 3690, 3610, 3270};

int bat_pct_curva(uint32_t mv, const uint16_t curva[BAT_PUNTOS])
{
    if (mv >= curva[0]) return 100;
    if (mv <= curva[BAT_PUNTOS - 1]) return 0;
    for (int i = 1; i < BAT_PUNTOS; i++) {
        if (mv >= curva[i]) {
            uint32_t arriba = curva[i - 1], abajo = curva[i];
            int pct_arriba = 100 - 5 * (i - 1), pct_abajo = 100 - 5 * i;
            if (arriba == abajo) return pct_arriba;
            double f = (double)(mv - abajo) / (double)(arriba - abajo);
            return (int)(pct_abajo + f * (pct_arriba - pct_abajo) + 0.5);
        }
    }
    return 0;
}

int bateria_porcentaje(uint32_t mv) { return bat_pct_curva(mv, BAT_CURVA_LITIO); }

void texto_tamano(uint64_t bytes, char *out, size_t n)
{
    char b[24];
    if (bytes < 1024ULL * 1024) {
        snprintf(out, n, NO_T("%lu KB"), (unsigned long)((bytes + 1023) / 1024));
    } else if (bytes < 1024ULL * 1024 * 1024) {
        snprintf(out, n, NO_T("%lu MB"), (unsigned long)((bytes + 512 * 1024) / (1024 * 1024)));
    } else {
        con_coma((double)bytes / (1024.0 * 1024 * 1024), 1, b, sizeof(b));
        snprintf(out, n, NO_T("%s GB"), b);
    }
}
