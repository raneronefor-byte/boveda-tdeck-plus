// registro.cpp — Archivos y textos del registro de diagnóstico (ver registro.h).
// Sin Arduino: fopen/mkdir/opendir de la librería C, que en el T-Deck van a la SD montada en
// "/sd" (la misma raíz que storage_seguro). Así también se prueba en la Raspberry Pi.
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "errores.h"
#include "registro.h"
#include "storage_seguro.h"

namespace {
struct Cerrojo {   // el bus SPI de la tarjeta se comparte con la pantalla
    Cerrojo() { ss_bloquear(); }
    ~Cerrojo() { ss_desbloquear(); }
    Cerrojo(const Cerrojo &) = delete;
    Cerrojo &operator=(const Cerrojo &) = delete;
};

// raíz de la tarjeta + DIR_REGISTRO (false sin tarjeta montada)
bool carpeta(char *out, size_t n)
{
    const char *r = ss_raiz();
    if (!r || !r[0]) return false;
    int k = snprintf(out, n, "%s%s", r, DIR_REGISTRO);
    return k > 0 && (size_t)k < n;
}

// "<prefijo>_NNN.txt" -> NNN (1..999); cualquier otro nombre -> 0
unsigned numero_de(const char *nombre, const char *prefijo)
{
    size_t l = strlen(prefijo);
    if (strncmp(nombre, prefijo, l) != 0 || nombre[l] != '_') return 0;
    const char *p = nombre + l + 1;
    for (int i = 0; i < 3; i++)
        if (!isdigit((unsigned char)p[i])) return 0;
    if (strcmp(p + 3, ".txt") != 0) return 0;
    return (unsigned)((p[0] - '0') * 100 + (p[1] - '0') * 10 + (p[2] - '0'));
}

bool escribir(const char *ruta, const char *modo, const char *texto)
{
    FILE *f = fopen(ruta, modo);
    if (!f) {
        err_apuntar(ERR_ERRNO, "registro: abrir el archivo", errno);
        return false;
    }
    size_t l = strlen(texto);
    bool ok = l == 0 || fwrite(texto, 1, l, f) == l;
    ok = fflush(f) == 0 && ok;
    ok = fsync(fileno(f)) == 0 && ok;
    int e = errno;
    ok = fclose(f) == 0 && ok;
    if (!ok) err_apuntar(ERR_ERRNO, "registro: escribir el archivo", e ? e : errno);
    return ok;
}

// snprintf que nunca se pasa del final y lleva la cuenta de lo escrito
__attribute__((format(printf, 4, 5))) void poner(char *buf, size_t n, size_t &u, const char *fmt, ...)
{
    if (u >= n) return;
    va_list ap;
    va_start(ap, fmt);
    int k = vsnprintf(buf + u, n - u, fmt, ap);
    va_end(ap);
    if (k > 0) u = (u + (size_t)k < n) ? u + (size_t)k : n - 1;
}
}

bool registro_nuevo(const char *prefijo, const char *texto, char *ruta, size_t n)
{
    if (ruta && n) ruta[0] = 0;
    if (!prefijo || !prefijo[0] || strlen(prefijo) > 24 || strchr(prefijo, '/') || strchr(prefijo, '.'))
        return false;
    char dir[REGISTRO_RUTA_MAX];
    if (!carpeta(dir, sizeof(dir))) return false;
    Cerrojo c;
    struct stat st;
    if (stat(dir, &st) != 0) {
        if (mkdir(dir, 0775) != 0 && errno != EEXIST) {
            err_apuntar(ERR_ERRNO, "registro: crear la carpeta", errno);
            return false;
        }
    } else if (!S_ISDIR(st.st_mode)) {
        return false;   // hay un archivo con ese nombre: no se toca
    }
    unsigned mayor = 0;
    DIR *d = opendir(dir);
    if (!d) {
        err_apuntar(ERR_ERRNO, "registro: leer la carpeta", errno);
        return false;
    }
    struct dirent *e;
    while ((e = readdir(d)) != nullptr) {
        unsigned k = numero_de(e->d_name, prefijo);
        if (k > mayor) mayor = k;
    }
    closedir(d);
    if (mayor >= REGISTRO_MAX_NUM) return false;   // no se borra nada para hacer sitio

    char r[REGISTRO_RUTA_MAX];
    int k = snprintf(r, sizeof(r), "%s/%s_%03u.txt", dir, prefijo, mayor + 1);
    if (k <= 0 || (size_t)k >= sizeof(r) || (ruta && (size_t)k >= n)) return false;
    if (stat(r, &st) == 0) return false;   // nunca se pisa un archivo que ya está
    if (!escribir(r, "w", texto ? texto : "")) return false;
    if (ruta) memcpy(ruta, r, (size_t)k + 1);
    return true;
}

bool registro_anadir(const char *ruta, const char *texto)
{
    char dir[REGISTRO_RUTA_MAX];
    if (!ruta || !texto || !carpeta(dir, sizeof(dir))) return false;
    size_t l = strlen(dir);
    // Solo un archivo que esté justo dentro de DIR_REGISTRO.
    if (strncmp(ruta, dir, l) != 0 || ruta[l] != '/' || !ruta[l + 1] || strchr(ruta + l + 1, '/') ||
        strstr(ruta, ".."))
        return false;
    Cerrojo c;
    return escribir(ruta, "a", texto);
}

const char *registro_nombre(const char *ruta)
{
    if (!ruta) return "";
    const char *b = strrchr(ruta, '/');
    return b ? b + 1 : ruta;
}

const char *registro_miles(uint32_t v, char *b, size_t n)
{
    if (v < 1000u) snprintf(b, n, "%lu", (unsigned long)v);
    else if (v < 1000000u) snprintf(b, n, "%lu %03lu", (unsigned long)(v / 1000u), (unsigned long)(v % 1000u));
    else if (v < 1000000000u)
        snprintf(b, n, "%lu %03lu %03lu", (unsigned long)(v / 1000000u), (unsigned long)(v / 1000u % 1000u),
                 (unsigned long)(v % 1000u));
    else
        snprintf(b, n, "%lu %03lu %03lu %03lu", (unsigned long)(v / 1000000000u),
                 (unsigned long)(v / 1000000u % 1000u), (unsigned long)(v / 1000u % 1000u),
                 (unsigned long)(v % 1000u));
    return b;
}

// «a» o «a → b» con miles
static void par(char *buf, size_t n, size_t &u, uint32_t a, const uint32_t *b)
{
    char x[24], y[24];
    if (b) poner(buf, n, u, "%s → %s", registro_miles(a, x, sizeof(x)), registro_miles(*b, y, sizeof(y)));
    else poner(buf, n, u, "%s", registro_miles(a, x, sizeof(x)));
}

size_t registro_texto_memoria(char *buf, size_t n, const MemoriaLibre &a, const MemoriaLibre *d)
{
    size_t u = 0;
    if (!buf || n == 0) return 0;
    buf[0] = 0;
    poner(buf, n, u, "RAM interna libre ");
    par(buf, n, u, a.interna, d ? &d->interna : nullptr);
    poner(buf, n, u, " B (bloque mayor ");
    par(buf, n, u, a.interna_bloque, d ? &d->interna_bloque : nullptr);
    poner(buf, n, u, "; para DMA ");
    par(buf, n, u, a.dma_bloque, d ? &d->dma_bloque : nullptr);
    poner(buf, n, u, ") · PSRAM libre ");
    par(buf, n, u, a.psram, d ? &d->psram : nullptr);
    poner(buf, n, u, " B (bloque mayor ");
    par(buf, n, u, a.psram_bloque, d ? &d->psram_bloque : nullptr);
    poner(buf, n, u, ")");
    return u;
}

size_t registro_texto_errores(char *buf, size_t n, uint32_t desde, const char *sangria)
{
    size_t u = 0;
    if (!buf || n == 0) return 0;
    buf[0] = 0;
    if (!sangria) sangria = "";
    ErrorTecnico lista[16];
    size_t k = err_desde(desde, lista, sizeof(lista) / sizeof(lista[0]));
    uint32_t ult = err_ultimo();
    if (ult > desde && ult - desde > k)
        poner(buf, n, u, "%s(%lu errores anteriores ya no se recuerdan: solo se guardan los 16 últimos)\n",
              sangria, (unsigned long)(ult - desde - k));
    char t[200];
    for (size_t i = 0; i < k; i++)
        poner(buf, n, u, "%serror %lu: %s\n", sangria, (unsigned long)lista[i].n, err_texto(lista[i], t, sizeof(t)));
    return u;
}

// --- Símbolos de LVGL en el registro --------------------------------------------------------------------------
static const char *palabra_simbolo(uint32_t cp)
{
    switch (cp) {
    case 0xF00C: return "[OK]";        // LV_SYMBOL_OK (la tecla ✓ del teclado en pantalla)
    case 0xF8A2: return "[Intro]";     // LV_SYMBOL_NEW_LINE
    case 0xF55A: return "[borrar]";    // LV_SYMBOL_BACKSPACE
    case 0xF00D: return "[X]";         // LV_SYMBOL_CLOSE
    case 0xF053: return "[<]";         // LV_SYMBOL_LEFT
    case 0xF054: return "[>]";         // LV_SYMBOL_RIGHT
    case 0xF11C: return "[teclado]";   // LV_SYMBOL_KEYBOARD
    default: return "[símbolo]";
    }
}

size_t registro_legible(char *buf, size_t n, const char *txt)
{
    if (!buf || !n) return 0;
    size_t u = 0;
    const unsigned char *p = (const unsigned char *)(txt ? txt : "");
    while (*p) {
        const char *pon = (const char *)p;
        size_t lp = 1, k;
        if (p[0] == 0xEF && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80) {
            uint32_t cp = ((uint32_t)(p[0] & 0x0F) << 12) | ((uint32_t)(p[1] & 0x3F) << 6) | (p[2] & 0x3F);
            lp = 3;
            if (cp >= 0xF000 && cp <= 0xF8FF) pon = palabra_simbolo(cp);
            k = (pon == (const char *)p) ? 3 : strlen(pon);
        } else {
            // Una letra entera (1 a 4 bytes) o nada: si está cortada al final del texto, se para ahí.
            if (p[0] >= 0xF0) lp = 4;
            else if (p[0] >= 0xE0) lp = 3;
            else if (p[0] >= 0xC0) lp = 2;
            for (size_t j = 1; j < lp; j++)
                if ((p[j] & 0xC0) != 0x80) { lp = j; break; }   // (mal formada: se copia lo que hay, byte a byte)
            k = lp;
        }
        if (u + k >= n) break;   // no cabe entera: se corta antes
        memcpy(buf + u, pon, k);
        u += k;
        p += lp;
    }
    buf[u] = 0;
    return u;
}
