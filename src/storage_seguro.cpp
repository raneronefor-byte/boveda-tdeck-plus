// storage_seguro.cpp — Escritura atómica, copias y borrados dentro de /carpeta_segura/.
// Ver storage_seguro.h. Sin Arduino: funciona igual en el T-Deck y en la Pi.
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "crypto.h"
#include "errores.h"
#include "memoria.h"
#include "storage_seguro.h"

// Desde la v0.4.3 cada fallo de la tarjeta apunta su paso y su errno (errores.h) para el
// registro de diagnóstico. Que un archivo no exista NO se apunta: es lo normal.

// En el T-Deck la raíz es "/sd"; en la Pi, una carpeta temporal (ruta larga).
#ifdef ARDUINO
#define RAIZ_MAX 16
#else
#define RAIZ_MAX 224
#endif
static char s_raiz[RAIZ_MAX] = "";

bool ss_fijar_raiz(const char *raiz)
{
    // Una raíz recortada apuntaría a otra carpeta: si no cabe entera, no hay raíz.
    if (!raiz || strlen(raiz) >= sizeof(s_raiz)) {
        s_raiz[0] = 0;
        return false;
    }
    strcpy(s_raiz, raiz);
    return true;
}

const char *ss_raiz() { return s_raiz; }

namespace {
struct Cerrojo {
    Cerrojo() { ss_bloquear(); }
    ~Cerrojo() { ss_desbloquear(); }
    Cerrojo(const Cerrojo &) = delete;
    Cerrojo &operator=(const Cerrojo &) = delete;
};
}

#define ABS_MAX (SS_RUTA_MAX + RAIZ_MAX)

bool ss_ruta_valida(const char *r)
{
    static const size_t L = sizeof(CARPETA_SEGURA) - 1;
    if (!r || strncmp(r, CARPETA_SEGURA, L) != 0) return false;
    if (r[L] != 0 && r[L] != '/') return false;          // "/carpeta_segura_otra" no vale
    if (strstr(r, "/..") || strstr(r, "//")) return false;  // nada de salir de la carpeta
    return strlen(r) < SS_RUTA_MAX;
}

// raíz de la tarjeta + ruta, solo si la ruta es válida
static bool absoluta(const char *ruta, char *out, size_t n)
{
    if (!s_raiz[0] || !ss_ruta_valida(ruta)) return false;   // sin tarjeta montada, nada
    int k = snprintf(out, n, "%s%s", s_raiz, ruta);
    return k > 0 && (size_t)k < n;
}

bool ss_ruta_tmp(const char *ruta, char *out, size_t n)
{
    if (!ss_ruta_valida(ruta)) return false;
    int k = snprintf(out, n, "%s.tmp", ruta);
    return k > 0 && (size_t)k < n && ss_ruta_valida(out);
}

bool ss_ruta_copia(const char *ruta, uint8_t i, char *out, size_t n)
{
    if (!ss_ruta_valida(ruta) || i < 1 || i > SS_MAX_COPIAS) return false;
    const char *barra = strrchr(ruta, '/');
    int k = snprintf(out, n, "%.*s/backup/%s.%u", (int)(barra - ruta), ruta, barra + 1, (unsigned)i);
    return k > 0 && (size_t)k < n && ss_ruta_valida(out);
}

static bool existe_abs(const char *abs)
{
    struct stat st;
    return stat(abs, &st) == 0;
}

static uint8_t *leer_abs(const char *abs, size_t *n, size_t max)
{
    struct stat st;
    if (stat(abs, &st) != 0 || S_ISDIR(st.st_mode) || st.st_size < 0 || (size_t)st.st_size > max)
        return nullptr;
    FILE *f = fopen(abs, "rb");
    if (!f) {
        err_apuntar(ERR_ERRNO, "sd: abrir para leer", errno);
        return nullptr;
    }
    size_t tam = (size_t)st.st_size;
    uint8_t *b = (uint8_t *)mem_datos(tam);   // PSRAM; si falla, lo apunta el aviso de memoria
    size_t leido = (b && tam) ? fread(b, 1, tam, f) : 0;
    if (b && leido != tam) err_apuntar(ERR_ERRNO, "sd: leer", errno);
    fclose(f);
    if (!b || leido != tam) {
        free(b);
        return nullptr;
    }
    *n = tam;
    return b;
}

static bool escribir_abs(const char *abs, const void *d, size_t n)
{
    FILE *f = fopen(abs, "wb");
    if (!f) {
        err_apuntar(ERR_ERRNO, "sd: abrir para escribir", errno);
        return false;
    }
    bool ok = n == 0 || fwrite(d, 1, n, f) == n;
    if (!ok) err_apuntar(ERR_ERRNO, "sd: escribir", errno);
    if (fflush(f) != 0) {
        if (ok) err_apuntar(ERR_ERRNO, "sd: vaciar al escribir (fflush)", errno);
        ok = false;
    }
    if (fsync(fileno(f)) != 0) {   // que llegue a la tarjeta antes de seguir
        if (ok) err_apuntar(ERR_ERRNO, "sd: sincronizar (fsync)", errno);
        ok = false;
    }
    if (fclose(f) != 0) {
        if (ok) err_apuntar(ERR_ERRNO, "sd: cerrar", errno);
        ok = false;
    }
    return ok;
}

bool ss_existe(const char *ruta)
{
    Cerrojo c;
    char abs[ABS_MAX];
    return absoluta(ruta, abs, sizeof(abs)) && existe_abs(abs);
}

bool ss_es_carpeta(const char *ruta)
{
    Cerrojo c;
    char abs[ABS_MAX];
    struct stat st;
    return absoluta(ruta, abs, sizeof(abs)) && stat(abs, &st) == 0 && S_ISDIR(st.st_mode);
}

long ss_tamano(const char *ruta)
{
    Cerrojo c;
    char abs[ABS_MAX];
    struct stat st;
    if (!absoluta(ruta, abs, sizeof(abs)) || stat(abs, &st) != 0) return -1;
    return (long)st.st_size;
}

bool ss_crear_carpeta(const char *ruta)
{
    Cerrojo c;
    char abs[ABS_MAX];
    if (!absoluta(ruta, abs, sizeof(abs))) return false;
    // Crear cada nivel a partir de /carpeta_segura (la raíz de la tarjeta ya existe).
    for (size_t i = strlen(s_raiz) + 1;; i++) {
        char g = abs[i];
        if (g != '/' && g != 0) continue;
        abs[i] = 0;
        struct stat st;
        bool ok;
        if (stat(abs, &st) == 0) {
            ok = S_ISDIR(st.st_mode);
            if (!ok) err_apuntar(ERR_OTRO, "sd: crear carpeta: ya hay un archivo con ese nombre", 0);
        } else {
            ok = mkdir(abs, 0775) == 0 || errno == EEXIST;
            if (!ok) err_apuntar(ERR_ERRNO, "sd: crear carpeta", errno);
        }
        abs[i] = g;
        if (!ok) return false;
        if (g == 0) return true;
    }
}

uint8_t *ss_leer(const char *ruta, size_t *n, size_t max)
{
    Cerrojo c;
    char abs[ABS_MAX];
    return absoluta(ruta, abs, sizeof(abs)) ? leer_abs(abs, n, max) : nullptr;
}

static bool carpeta_de(const char *ruta, char *out, size_t n)
{
    const char *barra = strrchr(ruta, '/');
    if (!barra) return false;
    int k = snprintf(out, n, "%.*s", (int)(barra - ruta), ruta);
    return k > 0 && (size_t)k < n;
}

// Escribe 'tmp' y lo comprueba leyéndolo de la tarjeta: idéntico y aceptado por 'verificar'. Si no, lo quita.
static bool tmp_comprobado(const char *tmp, const void *datos, size_t n, SsVerificar verificar, void *ctx)
{
    remove(tmp);
    if (!escribir_abs(tmp, datos, n)) {
        remove(tmp);
        return false;
    }
    size_t m = 0;
    uint8_t *leido = leer_abs(tmp, &m, n);
    bool ok = leido && m == n && (n == 0 || memcmp(leido, datos, n) == 0);
    if (leido && !ok) err_apuntar(ERR_OTRO, "sd: el .tmp releído no es igual a lo escrito", (int32_t)m);
    if (!leido) err_apuntar(ERR_OTRO, "sd: no se pudo releer el .tmp recién escrito", 0);
    if (ok && verificar && !verificar(leido, m, ctx)) {
        err_apuntar(ERR_OTRO, "sd: el .tmp releído no pasa la comprobación (no descifra)", 0);
        ok = false;
    }
    if (leido) {
        cripto_borrar(leido, m);
        free(leido);
    }
    if (!ok) remove(tmp);
    return ok;
}

static bool escribir_atomico(const char *ruta, const void *datos, size_t n,
                             SsVerificar verificar, void *ctx, uint8_t copias)
{
    if (copias > SS_MAX_COPIAS) copias = SS_MAX_COPIAS;
    char abs[ABS_MAX], tmp[ABS_MAX], r_tmp[SS_RUTA_MAX], dir[SS_RUTA_MAX];
    if (!absoluta(ruta, abs, sizeof(abs)) || !ss_ruta_tmp(ruta, r_tmp, sizeof(r_tmp)) ||
        !absoluta(r_tmp, tmp, sizeof(tmp)) || !carpeta_de(ruta, dir, sizeof(dir)) ||
        !ss_crear_carpeta(dir))
        return false;
    if (copias) {
        char r_copia[SS_RUTA_MAX], dir_copias[SS_RUTA_MAX];
        if (!ss_ruta_copia(ruta, 1, r_copia, sizeof(r_copia)) ||
            !carpeta_de(r_copia, dir_copias, sizeof(dir_copias)) || !ss_crear_carpeta(dir_copias))
            return false;
    }

    // 1) Escribir el .tmp y comprobarlo leyéndolo de la tarjeta. Si la tarjeta falla, se repite una vez entero
    //    (v0.7.11: en el T-Deck se vio un EIO suelto): son los mismos bytes, ya cifrados (ningún nonce se repite).
    bool ok = tmp_comprobado(tmp, datos, n, verificar, ctx);
    if (!ok) {
        usleep(20000);
        ok = tmp_comprobado(tmp, datos, n, verificar, ctx);
        if (ok) err_apuntar(ERR_OTRO, "sd: guardar: a la 2.ª vez, bien (el fallo de antes fue puntual)", 0);
    }
    if (!ok) return false;

    // 2) La versión anterior pasa a backup/ (rotando) o se quita.
    if (existe_abs(abs)) {
        if (copias) {
            char a[ABS_MAX], b[ABS_MAX], ra[SS_RUTA_MAX], rb[SS_RUTA_MAX];
            if (ss_ruta_copia(ruta, copias, ra, sizeof(ra)) && absoluta(ra, a, sizeof(a))) remove(a);
            for (int i = copias - 1; i >= 1; i--) {
                if (ss_ruta_copia(ruta, i, ra, sizeof(ra)) && absoluta(ra, a, sizeof(a)) &&
                    ss_ruta_copia(ruta, i + 1, rb, sizeof(rb)) && absoluta(rb, b, sizeof(b)) && existe_abs(a))
                    rename(a, b);
            }
            if (!ss_ruta_copia(ruta, 1, ra, sizeof(ra)) || !absoluta(ra, a, sizeof(a))) return false;
            remove(a);
            if (rename(abs, a) != 0) {   // la versión anterior sigue en su sitio
                err_apuntar(ERR_ERRNO, "sd: pasar la versión anterior a backup/ (rename)", errno);
                return false;
            }
        } else if (remove(abs) != 0) {
            err_apuntar(ERR_ERRNO, "sd: quitar la versión anterior", errno);
            return false;
        }
    }

    // 3) El .tmp ya comprobado pasa a ser el archivo. Si se corta aquí, ss_leer_verificado
    //    encuentra el .tmp bueno y termina el trabajo.
    if (rename(tmp, abs) != 0) {
        err_apuntar(ERR_ERRNO, "sd: renombrar el .tmp (último paso)", errno);
        return false;
    }
    return true;
}

bool ss_escribir_atomico(const char *ruta, const void *datos, size_t n,
                         SsVerificar verificar, void *ctx, uint8_t copias)
{
    Cerrojo c;
    return escribir_atomico(ruta, datos, n, verificar, ctx, copias);
}

uint8_t *ss_leer_verificado(const char *ruta, size_t *n, size_t max, SsVerificar verificar,
                            void *ctx, uint8_t copias, uint8_t *origen)
{
    Cerrojo c;
    if (copias > SS_MAX_COPIAS) copias = SS_MAX_COPIAS;
    char abs[ABS_MAX], tmp[ABS_MAX], r_tmp[SS_RUTA_MAX];
    if (!absoluta(ruta, abs, sizeof(abs)) || !ss_ruta_tmp(ruta, r_tmp, sizeof(r_tmp)) ||
        !absoluta(r_tmp, tmp, sizeof(tmp)))
        return nullptr;

    for (uint8_t k = 0; k < 2 + copias; k++) {
        char cand[ABS_MAX], r_cand[SS_RUTA_MAX];
        if (k == 0) snprintf(cand, sizeof(cand), "%s", abs);
        else if (k == 1) snprintf(cand, sizeof(cand), "%s", tmp);
        else if (!ss_ruta_copia(ruta, k - 1, r_cand, sizeof(r_cand)) || !absoluta(r_cand, cand, sizeof(cand)))
            continue;

        size_t m = 0;
        uint8_t *b = leer_abs(cand, &m, max);
        if (!b) continue;
        if (verificar && !verificar(b, m, ctx)) {
            err_apuntar(ERR_OTRO, "sd: no pasa la comprobación (1 = el archivo, 2 = su .tmp, 3-5 = copias 1-3)",
                        (int32_t)k + 1);
            cripto_borrar(b, m);
            free(b);
            continue;
        }
        if (k == 0) {
            remove(tmp);                 // restos de un guardado que no llegó a terminar
        } else if (k == 1) {
            remove(abs);                 // el principal faltaba o estaba dañado
            rename(tmp, abs);
        } else {
            escribir_atomico(ruta, b, m, verificar, ctx, 0);   // restaurar la copia (sin rotar)
        }
        if (origen) *origen = k;
        *n = m;
        return b;
    }
    return nullptr;
}

bool ss_borrar(const char *ruta)
{
    Cerrojo c;
    char abs[ABS_MAX];
    if (!absoluta(ruta, abs, sizeof(abs))) return false;
    return remove(abs) == 0 || !existe_abs(abs);
}

// Primera entrada de la carpeta 'abs' (sin "." ni ".." ni 'saltar'): se copia en 'nombre'.
// El cerrojo del bus solo se tiene mientras se lee la carpeta.
static bool primera_entrada(const char *abs, const char *saltar, char *nombre, size_t n, bool *error)
{
    Cerrojo c;
    *error = false;
    nombre[0] = 0;
    DIR *d = opendir(abs);
    if (!d) {
        *error = true;
        return false;
    }
    struct dirent *e;
    while ((e = readdir(d)) != nullptr) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        if (saltar && !strcmp(e->d_name, saltar)) continue;
        if (strlen(e->d_name) >= n) {
            *error = true;
            break;
        }
        strcpy(nombre, e->d_name);
        break;
    }
    closedir(d);
    return nombre[0] != 0;
}

// Borra 'abs' (archivo o carpeta con todo lo de dentro). Para no depender de cómo se
// comporta readdir() mientras se borra, se busca una entrada, se cierra y se borra.
// El cerrojo del bus SPI se toma en cada paso (no durante todo el borrado): así la
// pantalla sigue viva aunque se borre mucho en segundo plano.
static bool borrar_arbol_abs(char *abs, size_t cap, int nivel)
{
    struct stat st;
    {
        Cerrojo c;
        if (stat(abs, &st) != 0) return true;   // ya no existe
        if (!S_ISDIR(st.st_mode)) return remove(abs) == 0;
    }
    if (nivel > 8) return false;
    size_t l = strlen(abs);
    char nombre[256];
    for (int vueltas = 0; vueltas < 10000; vueltas++) {
        bool error;
        if (!primera_entrada(abs, nullptr, nombre, sizeof(nombre), &error)) {
            if (error) return false;
            break;
        }
        if (l + 2 + strlen(nombre) > cap) return false;
        abs[l] = '/';
        strcpy(abs + l + 1, nombre);
        bool ok = borrar_arbol_abs(abs, cap, nivel + 1);
        abs[l] = 0;
        if (!ok) return false;
    }
    abs[l] = 0;
    Cerrojo c;
    return rmdir(abs) == 0;
}

bool ss_borrar_arbol(const char *ruta)
{
    char abs[ABS_MAX + 256];
    if (!absoluta(ruta, abs, sizeof(abs))) return false;
    return borrar_arbol_abs(abs, sizeof(abs), 0);
}

int ss_contar_entradas(const char *ruta, const char *const *ignorar, size_t n_ignorar)
{
    Cerrojo c;
    char abs[ABS_MAX];
    if (!absoluta(ruta, abs, sizeof(abs))) return -1;
    DIR *d = opendir(abs);
    if (!d) return -1;
    int n = 0;
    struct dirent *e;
    while ((e = readdir(d)) != nullptr) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        bool ign = false;
        for (size_t i = 0; i < n_ignorar && !ign; i++) ign = !strcmp(e->d_name, ignorar[i]);
        if (!ign) n++;
    }
    closedir(d);
    return n;
}

bool ss_apartar(const char *ruta, const char *destino)
{
    char base[ABS_MAX], rdest[SS_RUTA_MAX], dst[ABS_MAX];
    int k = snprintf(rdest, sizeof(rdest), "%s/%s", ruta, destino);
    if (!destino[0] || strchr(destino, '/') || k <= 0 || (size_t)k >= sizeof(rdest) ||
        !absoluta(ruta, base, sizeof(base)) || !absoluta(rdest, dst, sizeof(dst)))
        return false;
    if (!ss_crear_carpeta(rdest)) return false;
    char nombre[256], de[ABS_MAX + 256], a[ABS_MAX + 256 + 8];
    for (int vueltas = 0; vueltas < 1000; vueltas++) {
        bool error;
        if (!primera_entrada(base, destino, nombre, sizeof(nombre), &error)) return !error;
        snprintf(de, sizeof(de), "%s/%s", base, nombre);
        // Si en 'destino' ya hay algo con ese nombre (de una vez anterior), se le añade un número.
        bool movido = false;
        for (int i = 0; i < 100 && !movido; i++) {
            if (i == 0) snprintf(a, sizeof(a), "%s/%s", dst, nombre);
            else snprintf(a, sizeof(a), "%s/%s.%d", dst, nombre, i);
            Cerrojo c;
            if (existe_abs(a)) continue;
            if (rename(de, a) != 0) return false;
            movido = true;
        }
        if (!movido) return false;
    }
    return false;
}

bool ss_borrar_carpeta_vacia(const char *ruta)
{
    Cerrojo c;
    char abs[ABS_MAX];
    if (!absoluta(ruta, abs, sizeof(abs))) return false;
    return rmdir(abs) == 0;
}

bool ss_sobrescribir_aleatorio(const char *ruta)
{
    Cerrojo c;
    char abs[ABS_MAX];
    struct stat st;
    if (!absoluta(ruta, abs, sizeof(abs)) || stat(abs, &st) != 0 || S_ISDIR(st.st_mode)) return false;
    FILE *f = fopen(abs, "r+b");
    if (!f) return false;
    uint8_t buf[256];
    size_t quedan = (size_t)st.st_size;
    bool ok = true;
    while (quedan && ok) {
        size_t k = quedan < sizeof(buf) ? quedan : sizeof(buf);
        if (!trng_llenar(buf, k)) memset(buf, 0, k);
        ok = fwrite(buf, 1, k, f) == k;
        quedan -= k;
    }
    ok = fflush(f) == 0 && ok;
    ok = fsync(fileno(f)) == 0 && ok;
    ok = fclose(f) == 0 && ok;
    cripto_borrar(buf, sizeof(buf));
    return ok;
}

// write() puede escribir menos de lo pedido (p. ej. con la tarjeta llena): se repite hasta acabar o fallar.
static bool escribir_fd(int fd, const void *d, size_t n)
{
    const uint8_t *p = (const uint8_t *)d;
    while (n > 0) {
        ssize_t k = write(fd, p, n);
        if (k < 0 && errno == EINTR) continue;
        if (k <= 0) {
            if (k == 0) errno = ENOSPC;   // no escribió nada y no dice por qué: la tarjeta, llena
            return false;
        }
        p += k;
        n -= (size_t)k;
    }
    return true;
}

// --- Borrado seguro con ceros (7.5) -------------------------------------------------------------------------------
// Por trozos de 8 KB (en la PSRAM), soltando el bus entre trozo y trozo: un archivo de varios MB no congela la
// pantalla. Los archivos de la grabadora ya van cifrados: los ceros bastan (y son más rápidos que el TRNG).
bool ss_sobrescribir_ceros(const char *ruta, volatile uint8_t *progreso)
{
    char abs[ABS_MAX];
    struct stat st;
    int fd = -1;
    {
        Cerrojo c;
        if (!absoluta(ruta, abs, sizeof(abs)) || stat(abs, &st) != 0 || S_ISDIR(st.st_mode)) return false;
        fd = open(abs, O_RDWR);   // con el descriptor, sin stdio: cada trozo es una sola escritura (v0.7.10)
    }
    if (fd < 0) {
        err_apuntar(ERR_ERRNO, "sd: abrir para borrar", errno);
        return false;
    }
    const size_t TROZO = 8192;
    uint8_t *ceros = (uint8_t *)mem_datos(TROZO);
    bool ok = ceros != nullptr;
    if (ceros) memset(ceros, 0, TROZO);
    uint64_t total = (uint64_t)st.st_size, hecho = 0;
    while (ok && hecho < total) {
        size_t k = total - hecho < TROZO ? (size_t)(total - hecho) : TROZO;
        {
            Cerrojo c;
            ok = escribir_fd(fd, ceros, k);
            if (!ok) err_apuntar(ERR_ERRNO, "sd: escribir ceros", errno);
        }
        hecho += k;
        if (progreso) *progreso = (uint8_t)(hecho * 100 / total);
    }
    {
        Cerrojo c;
        ok = fsync(fd) == 0 && ok;
        ok = close(fd) == 0 && ok;
    }
    free(ceros);
    if (progreso) *progreso = 100;
    return ok;
}

bool ss_borrar_seguro(const char *ruta, volatile uint8_t *progreso)
{
    if (!ss_ruta_valida(ruta)) return false;   // fuera de /carpeta_segura, nada
    if (!ss_existe(ruta)) return true;
    bool ok = ss_sobrescribir_ceros(ruta, progreso);
    // Aunque no se pudiera sobrescribir entero, se borra: lo que quede va cifrado.
    return ss_borrar(ruta) && ok;
}

// --- Archivos grandes por trozos ----------------------------------------------------------------------------------
// v0.7.10: con el descriptor del archivo (open/read/write/lseek), sin stdio. La newlib del compilador (hecha para
// ocupar poco) lee un archivo SIN búfer de 1 byte en 1 byte: un bloque de 8 KB eran 8 208 llamadas a read() con su
// cerrojo y su FatFs (≈18 KB/s: los tirones al escuchar y el fallo de «Probarlo todo» de la v0.7.9). Así cada
// bloque es UNA llamada y FatFs lee o escribe los sectores enteros de golpe. Tampoco hay búfer de stdio: nada se
// reserva en la RAM interna.
struct SsArchivo {
    int fd;
    char abs[ABS_MAX];   // (v0.7.11) para volver a abrirlo si la tarjeta falla: ss_anadir y ss_sincronizar_en
};

SsArchivo *ss_abrir(const char *ruta, SsModo modo)
{
    char abs[ABS_MAX];
    if (!absoluta(ruta, abs, sizeof(abs))) return nullptr;
    static const int MODOS[] = {O_RDONLY, O_RDWR | O_CREAT | O_TRUNC, O_RDWR};
    if (modo > SS_MODIFICAR) return nullptr;
    SsArchivo *a = (SsArchivo *)mem_datos(sizeof(SsArchivo));
    if (!a) return nullptr;
    memcpy(a->abs, abs, sizeof(abs));
    Cerrojo c;
    a->fd = open(abs, MODOS[modo], 0644);
    if (a->fd < 0) {
        if (modo != SS_LEER || existe_abs(abs)) err_apuntar(ERR_ERRNO, "sd: abrir por trozos", errno);
        free(a);
        return nullptr;
    }
    return a;
}

static bool ir_a(int fd, uint64_t pos) { return lseek(fd, (off_t)pos, SEEK_SET) == (off_t)pos; }

// --- Repetir una vez si la tarjeta falla (v0.7.11) ----------------------------------------------------------------
// En la v0.7.10, «Probarlo todo» vio un EIO suelto al escribir (el único error de la tarjeta en toda la pasada). FatFs
// deja el error pegado al archivo abierto: para repetir hay que cerrarlo, abrirlo otra vez y volver a escribir donde
// tocaba. Son los mismos bytes, ya cifrados: ningún nonce se repite.
static uint32_t s_fallar = 0;
void ss_prueba_fallar(uint32_t veces) { s_fallar = veces; }

static bool escribir_o_fallar(int fd, const void *d, size_t n)
{
    if (s_fallar) {   // (pruebas) como la tarjeta: llega la mitad y da EIO
        s_fallar--;
        escribir_fd(fd, d, n / 2);
        errno = EIO;
        return false;
    }
    return escribir_fd(fd, d, n);
}

// Cierra el descriptor (si falla, se suelta igual) y lo abre otra vez para escribir, sin vaciarlo. Con el cerrojo.
static bool reabrir(SsArchivo *a)
{
    if (a->fd >= 0) close(a->fd);
    a->fd = open(a->abs, O_RDWR, 0644);
    return a->fd >= 0;
}

bool ss_anadir(SsArchivo *a, uint64_t pos, const void *d, size_t n, uint32_t *repetidas)
{
    if (!a || pos > 0x7FFFFFFFu) return false;
    int e;
    {
        Cerrojo c;
        if (a->fd >= 0 && ir_a(a->fd, pos) && (n == 0 || escribir_o_fallar(a->fd, d, n))) return true;
        e = errno;
        err_apuntar(ERR_ERRNO, "sd: escribir por trozos", e);
    }
    if (e == ENOSPC) return false;   // la tarjeta, llena: repetir no sirve
    usleep(20000);                   // (un momento, soltando el bus)
    Cerrojo c;
    struct stat st;
    if (!reabrir(a) || fstat(a->fd, &st) != 0 || st.st_size < 0 || (uint64_t)st.st_size < pos) {
        err_apuntar(ERR_ERRNO, "sd: escribir por trozos: al abrir otra vez falta lo de antes", errno);
        return false;
    }
    // Lo que llegara del intento fallido, fuera; y otra vez desde 'pos'.
    if (ftruncate(a->fd, (off_t)pos) != 0 || !ir_a(a->fd, pos) || (n && !escribir_o_fallar(a->fd, d, n))) {
        err_apuntar(ERR_ERRNO, "sd: escribir por trozos (2.ª vez)", errno);
        return false;
    }
    err_apuntar(ERR_OTRO, "sd: escribir por trozos: a la 2.ª vez, bien (el fallo de antes fue puntual)", 0);
    if (repetidas) (*repetidas)++;
    return true;
}

bool ss_sincronizar_en(SsArchivo *a, uint64_t pos, uint32_t *repetidas)
{
    if (!a) return false;
    {
        Cerrojo c;
        if (a->fd >= 0 && fsync(a->fd) == 0) return true;
        err_apuntar(ERR_ERRNO, "sd: sincronizar por trozos", errno);
    }
    usleep(20000);
    Cerrojo c;
    struct stat st;
    // Al cerrar, FatFs intenta otra vez llevar a la tarjeta lo pendiente; el tamaño dice si llegó todo.
    if (!reabrir(a) || fstat(a->fd, &st) != 0 || st.st_size < 0 || (uint64_t)st.st_size != pos || !ir_a(a->fd, pos)) {
        err_apuntar(ERR_ERRNO, "sd: sincronizar por trozos (2.ª vez)", errno);
        return false;
    }
    err_apuntar(ERR_OTRO, "sd: sincronizar por trozos: a la 2.ª vez, bien (el fallo de antes fue puntual)", 0);
    if (repetidas) (*repetidas)++;
    return true;
}

bool ss_escribir(SsArchivo *a, const void *d, size_t n)
{
    if (!a) return false;
    Cerrojo c;
    bool ok = n == 0 || escribir_fd(a->fd, d, n);
    if (!ok) err_apuntar(ERR_ERRNO, "sd: escribir por trozos", errno);
    return ok;
}

bool ss_escribir_en(SsArchivo *a, uint64_t pos, const void *d, size_t n)
{
    if (!a || pos > 0x7FFFFFFFu) return false;
    Cerrojo c;
    if (!ir_a(a->fd, pos)) {
        err_apuntar(ERR_ERRNO, "sd: ir a una posición", errno);
        return false;
    }
    bool ok = n == 0 || escribir_fd(a->fd, d, n);
    if (!ok) err_apuntar(ERR_ERRNO, "sd: escribir por trozos", errno);
    return ok;
}

size_t ss_leer_en(SsArchivo *a, uint64_t pos, void *d, size_t n)
{
    if (!a || pos > 0x7FFFFFFFu) return 0;
    Cerrojo c;
    off_t r = lseek(a->fd, (off_t)pos, SEEK_SET);
    if (r < 0) {
        err_apuntar(ERR_ERRNO, "sd: ir a una posición para leer", errno);
        return 0;
    }
    if ((uint64_t)r != pos) return 0;   // más allá del final (al leer, FatFs no pasa del final): nada que leer
    uint8_t *p = (uint8_t *)d;
    size_t hecho = 0;
    while (hecho < n) {   // read() puede dar menos de lo pedido: se sigue hasta el final del archivo
        ssize_t k = read(a->fd, p + hecho, n - hecho);
        if (k < 0 && errno == EINTR) continue;
        if (k < 0) {
            err_apuntar(ERR_ERRNO, "sd: leer por trozos", errno);
            break;
        }
        if (k == 0) break;   // fin del archivo
        hecho += (size_t)k;
    }
    return hecho;
}

uint64_t ss_tam_abierto(SsArchivo *a)
{
    if (!a) return 0;
    Cerrojo c;
    struct stat st;
    if (fstat(a->fd, &st) == 0 && st.st_size >= 0) return (uint64_t)st.st_size;
    off_t actual = lseek(a->fd, 0, SEEK_CUR);
    off_t fin = lseek(a->fd, 0, SEEK_END);
    if (actual >= 0) lseek(a->fd, actual, SEEK_SET);
    return fin > 0 ? (uint64_t)fin : 0;
}

bool ss_recortar(SsArchivo *a, uint64_t tam)
{
    if (!a || tam > 0x7FFFFFFFu) return false;
    Cerrojo c;
    if (ftruncate(a->fd, (off_t)tam) != 0) {
        err_apuntar(ERR_ERRNO, "sd: recortar", errno);
        return false;
    }
    return ir_a(a->fd, tam);
}

bool ss_sincronizar(SsArchivo *a)
{
    if (!a) return false;
    Cerrojo c;
    if (fsync(a->fd) != 0) {
        err_apuntar(ERR_ERRNO, "sd: sincronizar por trozos", errno);
        return false;
    }
    return true;
}

bool ss_cerrar(SsArchivo *a)
{
    if (!a) return true;
    bool ok;
    {
        Cerrojo c;
        ok = fsync(a->fd) == 0;
        ok = close(a->fd) == 0 && ok;
        if (!ok) err_apuntar(ERR_ERRNO, "sd: cerrar por trozos", errno);
    }
    free(a);
    return ok;
}
