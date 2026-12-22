// copia_tar.cpp — «Descargar copia de seguridad» (ver copia_tar.h).
// Formato tar «ustar» (POSIX.1-1988): por archivo, una cabecera de 512 bytes y el contenido rellenado con ceros hasta
// múltiplo de 512; al final, dos bloques de ceros. Lo abren tar, 7-Zip, el Explorador de Windows y el lector (7.7).
#include "copia_tar.h"

#include <stdio.h>
#include <string.h>

#include "crypto.h"
#include "memoria.h"
#include "storage_seguro.h"
#include "textos.h"
#include "version.h"

namespace {

const size_t BLOQUE = 512, TROZO = 4096, REL_MAX = 80;

struct Entrada {
    char rel[REL_MAX];   // ruta dentro de la carpeta de la bóveda
    uint64_t tam;
    uint8_t sha[HASH_TAM];
};

enum Fase : uint8_t { F_CABECERA = 0, F_DATOS, F_RELLENO, F_MAN_CABECERA, F_MAN_DATOS, F_MAN_RELLENO, F_FIN, F_ACABADO };

}  // namespace

struct CopiaTar {
    char dir[SS_RUTA_MAX];
    bool sin_grab;
    bool (*excluir)(const char *rel);
    uint32_t fecha;
    Entrada *e;
    uint32_t n, cap;
    const char *sub;   // (al listar) la subcarpeta que se está leyendo
    bool sin_memoria;
    // Al enviar
    Fase fase;
    uint32_t i;
    uint64_t pos, tam;
    SsArchivo *f;
    Sha256Partes *sh;
    char *man;
    size_t man_n, man_pos;
    uint8_t buf[TROZO];
};

static bool termina_en(const char *s, const char *fin)
{
    size_t a = strlen(s), b = strlen(fin);
    return a >= b && !strcmp(s + a - b, fin);
}

static bool anadir(const char *nombre, void *ctx)
{
    CopiaTar *c = (CopiaTar *)ctx;
    if (termina_en(nombre, ".tmp")) return true;   // (un guardado a medias)
    char rel[REL_MAX];
    int k = c->sub[0] ? snprintf(rel, sizeof(rel), "%s/%s", c->sub, nombre) : snprintf(rel, sizeof(rel), "%s", nombre);
    if (k <= 0 || (size_t)k >= sizeof(rel)) return true;   // (un nombre que no es de Bóveda)
    if (c->excluir && c->excluir(rel)) return true;
    char r[SS_RUTA_MAX];
    if (snprintf(r, sizeof(r), "%s/%s", c->dir, rel) >= (int)sizeof(r)) return true;
    long t = ss_tamano(r);
    if (t < 0) return true;
    if (c->n == c->cap) {
        uint32_t nc = c->cap ? c->cap * 2 : 64;
        Entrada *ne = (Entrada *)mem_redimensionar(c->e, nc * sizeof(Entrada));
        if (!ne) {
            c->sin_memoria = true;
            return false;
        }
        c->e = ne;
        c->cap = nc;
    }
    Entrada &e = c->e[c->n++];
    memset(&e, 0, sizeof(e));
    snprintf(e.rel, sizeof(e.rel), "%s", rel);
    e.tam = (uint64_t)t;
    return true;
}

// El texto del MANIFIESTO (sin los SHA-256 aún: 'con_sha' false da la misma longitud, con ceros).
static size_t manifiesto(const CopiaTar *c, char *out, size_t n)
{
    size_t k = 0;
    int w = snprintf(out, n, NO_T("BOVEDA-COPIA-DE-SEGURIDAD\nversion %s\ntipo %s\nfecha %lu\narchivos %lu\n"),
                     BOVEDA_VERSION, c->sin_grab ? NO_T("sin_grabaciones") : NO_T("completa"),
                     (unsigned long)c->fecha, (unsigned long)c->n);
    if (w < 0) return 0;
    k = (size_t)w;
    for (uint32_t i = 0; i < c->n; i++) {
        char hex[2 * HASH_TAM + 1];
        for (size_t b = 0; b < HASH_TAM; b++) snprintf(hex + 2 * b, 3, "%02x", c->e[i].sha[b]);
        w = snprintf(out ? out + k : nullptr, out && k < n ? n - k : 0, NO_T("%s %llu %s%s\n"), hex,
                     (unsigned long long)c->e[i].tam, COPIA_PREFIJO, c->e[i].rel);
        if (w < 0) return 0;
        k += (size_t)w;
    }
    return k;
}

static void octal(char *campo, size_t ancho, uint64_t v)
{
    // 'ancho' - 1 cifras octales y un 0 al final.
    campo[ancho - 1] = 0;
    for (size_t i = ancho - 1; i-- > 0;) {
        campo[i] = (char)('0' + (v & 7));
        v >>= 3;
    }
}

static bool cabecera_tar(uint8_t h[BLOQUE], const char *nombre, uint64_t tam, uint32_t fecha)
{
    memset(h, 0, BLOQUE);
    size_t ln = strlen(nombre);
    if (ln >= 100 || tam > 077777777777ull) return false;
    memcpy(h, nombre, ln);
    char *c = (char *)h;
    octal(c + 100, 8, 0600);            // modo
    octal(c + 108, 8, 0);               // uid
    octal(c + 116, 8, 0);               // gid
    octal(c + 124, 12, tam);            // tamaño
    octal(c + 136, 12, fecha);          // fecha
    memset(c + 148, ' ', 8);            // (la suma se calcula con espacios aquí)
    c[156] = '0';                       // archivo normal
    memcpy(c + 257, "ustar", 6);        // magia (con su 0)
    memcpy(c + 263, "00", 2);           // versión
    memcpy(c + 265, "boveda", 6);       // usuario
    memcpy(c + 297, "boveda", 6);       // grupo
    uint32_t suma = 0;
    for (size_t i = 0; i < BLOQUE; i++) suma += h[i];
    octal(c + 148, 7, suma);            // 6 cifras, 0 y un espacio
    c[155] = ' ';
    return true;
}

static uint64_t relleno(uint64_t tam) { return (BLOQUE - (tam % BLOQUE)) % BLOQUE; }

CopiaTar *copia_tar_abrir(const char *dir, bool sin_grabaciones, bool (*excluir)(const char *rel), uint32_t fecha)
{
    CopiaTar *c = (CopiaTar *)mem_reservar(sizeof(CopiaTar));
    if (!c) return nullptr;
    snprintf(c->dir, sizeof(c->dir), "%s", dir);
    c->sin_grab = sin_grabaciones;
    c->excluir = excluir;
    c->fecha = fecha;
    static const char *const SUBS[] = {"", "backup", "archivos", "grabaciones", "rapidas", "antes", "antes/backup"};
    int raiz = -1;
    for (const char *s : SUBS) {
        if (sin_grabaciones && (!strcmp(s, "grabaciones") || !strcmp(s, "rapidas"))) continue;
        char r[SS_RUTA_MAX];
        snprintf(r, sizeof(r), s[0] ? "%s/%s" : "%s", dir, s);
        c->sub = s;
        int k = ss_listar(r, anadir, c);
        if (!s[0]) raiz = k;
        if (c->sin_memoria) break;
    }
    if (raiz < 0 || c->sin_memoria) {
        copia_tar_cerrar(c);
        return nullptr;
    }
    c->fase = c->n ? F_CABECERA : F_MAN_CABECERA;
    return c;
}

uint32_t copia_tar_archivos(const CopiaTar *c) { return c ? c->n : 0; }

uint64_t copia_tar_bytes(const CopiaTar *c)
{
    if (!c) return 0;
    uint64_t t = 0;
    for (uint32_t i = 0; i < c->n; i++) t += BLOQUE + c->e[i].tam + relleno(c->e[i].tam);
    size_t m = manifiesto(c, nullptr, 0);
    return t + BLOQUE + m + relleno(m) + 2 * BLOQUE;
}

void copia_tar_cerrar(CopiaTar *c)
{
    if (!c) return;
    ss_cerrar(c->f);
    sha256_partes_acabar(c->sh, nullptr);
    mem_liberar(c->man);
    mem_liberar(c->e);
    mem_liberar(c);
}

static size_t ceros(CopiaTar *c, size_t n, const uint8_t **datos)
{
    memset(c->buf, 0, n);
    *datos = c->buf;
    return n;
}

size_t copia_tar_trozo(CopiaTar *c, const uint8_t **datos, bool *error)
{
    *error = false;
    if (!c) {
        *error = true;
        return 0;
    }
    char nombre[SS_RUTA_MAX];
    for (;;) {
        switch (c->fase) {
        case F_CABECERA: {
            Entrada &e = c->e[c->i];
            char r[SS_RUTA_MAX];
            if (snprintf(r, sizeof(r), "%s/%s", c->dir, e.rel) >= (int)sizeof(r)) break;
            c->f = ss_abrir(r, SS_LEER);
            c->sh = sha256_partes_nuevo();
            if (!c->f || !c->sh) break;
            e.tam = ss_tam_abierto(c->f);   // (lo de ahora: entre listar y enviar no se guarda nada)
            snprintf(nombre, sizeof(nombre), "%s%s", COPIA_PREFIJO, e.rel);
            if (!cabecera_tar(c->buf, nombre, e.tam, c->fecha)) break;
            c->pos = 0;
            c->fase = F_DATOS;
            *datos = c->buf;
            return BLOQUE;
        }
        case F_DATOS: {
            Entrada &e = c->e[c->i];
            if (c->pos >= e.tam) {
                ss_cerrar(c->f);
                c->f = nullptr;
                if (!sha256_partes_acabar(c->sh, e.sha)) {
                    c->sh = nullptr;
                    *error = true;
                    return 0;
                }
                c->sh = nullptr;
                c->fase = F_RELLENO;
                continue;
            }
            size_t n = (size_t)((e.tam - c->pos) < TROZO ? (e.tam - c->pos) : TROZO);
            if (ss_leer_en(c->f, c->pos, c->buf, n) != n || !sha256_partes_sumar(c->sh, c->buf, n)) break;
            c->pos += n;
            *datos = c->buf;
            return n;
        }
        case F_RELLENO: {
            size_t r = (size_t)relleno(c->e[c->i].tam);
            c->i++;
            c->fase = c->i < c->n ? F_CABECERA : F_MAN_CABECERA;
            if (r) return ceros(c, r, datos);
            continue;
        }
        case F_MAN_CABECERA: {
            c->man_n = manifiesto(c, nullptr, 0);
            c->man = (char *)mem_reservar(c->man_n + 1);
            if (!c->man || manifiesto(c, c->man, c->man_n + 1) != c->man_n) break;
            if (!cabecera_tar(c->buf, COPIA_MANIFIESTO, c->man_n, c->fecha)) break;
            c->man_pos = 0;
            c->fase = F_MAN_DATOS;
            *datos = c->buf;
            return BLOQUE;
        }
        case F_MAN_DATOS: {
            if (c->man_pos >= c->man_n) {
                c->fase = F_MAN_RELLENO;
                continue;
            }
            size_t n = c->man_n - c->man_pos < TROZO ? c->man_n - c->man_pos : TROZO;
            memcpy(c->buf, c->man + c->man_pos, n);
            c->man_pos += n;
            *datos = c->buf;
            return n;
        }
        case F_MAN_RELLENO: {
            size_t r = (size_t)relleno(c->man_n);
            c->fase = F_FIN;
            if (r) return ceros(c, r, datos);
            continue;
        }
        case F_FIN:
            c->fase = F_ACABADO;
            return ceros(c, 2 * BLOQUE, datos);
        case F_ACABADO:
        default:
            return 0;
        }
        // (un 'break' del switch: algo falló)
        *error = true;
        return 0;
    }
}
