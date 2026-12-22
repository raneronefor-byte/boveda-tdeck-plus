// copia_antes.cpp — Copia antes de cambiar de formato (ver copia_antes.h).
#include "copia_antes.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "basedatos.h"
#include "boveda.h"
#include "memoria.h"
#include "storage_seguro.h"
#include "textos.h"
#include "version.h"

// Lo que se copia (y se pone en su sitio al volver): rutas dentro de la carpeta de la bóveda. formato.txt va aparte
// (en la copia se llama formato_original.txt: el formato.txt de la copia es el suyo).
static const char *const ARCHIVOS[] = {
    ARCHIVO_CLAVES, ARCHIVO_CLAVES_COPIA, ARCHIVO_DATOS,
    "backup/" ARCHIVO_DATOS ".1", "backup/" ARCHIVO_DATOS ".2", "backup/" ARCHIVO_DATOS ".3",
};
static const size_t N_ARCHIVOS = sizeof(ARCHIVOS) / sizeof(ARCHIVOS[0]);
static const size_t TROZO = 4096;
static const char ANTES_MAGIA[] = NO_T("BOVEDA-COPIA-ANTES");

static bool ruta(const char *dir, const char *a, const char *b, char *out, size_t n)
{
    int k = b ? snprintf(out, n, "%s/%s/%s", dir, a, b) : snprintf(out, n, "%s/%s", dir, a);
    return k > 0 && (size_t)k < n && ss_ruta_valida(out);
}

// Copia un archivo por trozos (la base de datos puede ser grande) y lo lleva a la tarjeta. false si algo falla.
static bool copiar_archivo(const char *de, const char *a, uint8_t *buf)
{
    SsArchivo *f = ss_abrir(de, SS_LEER);
    if (!f) return false;
    SsArchivo *g = ss_abrir(a, SS_CREAR);
    bool ok = g != nullptr;
    uint64_t tam = ok ? ss_tam_abierto(f) : 0, pos = 0;
    while (ok && pos < tam) {
        size_t n = (size_t)((tam - pos) < TROZO ? (tam - pos) : TROZO);
        ok = ss_leer_en(f, pos, buf, n) == n && ss_escribir_en(g, pos, buf, n);
        pos += n;
    }
    ss_cerrar(f);
    ok = ss_cerrar(g) && ok;
    // Comprobar: mide lo mismo.
    if (ok) ok = ss_tamano(a) == (long)tam;
    if (!ok && g) ss_borrar(a);
    return ok;
}

// Copia 'de' en 'a' pasando por 'a.tmp' (un corte deja el de antes o el nuevo, nunca uno a medias).
static bool poner_archivo(const char *de, const char *a, uint8_t *buf)
{
    char t[SS_RUTA_MAX];
    if (!ss_ruta_tmp(a, t, sizeof(t))) return false;
    if (ss_existe(t)) ss_borrar(t);
    if (!copiar_archivo(de, t, buf)) return false;
    if (ss_existe(a) && !ss_borrar(a)) return false;
    return ss_mover(t, a);
}

static void carpeta_de(const char *archivo, char *out, size_t n)
{
    snprintf(out, n, "%s", archivo);
    char *b = strrchr(out, '/');
    if (b) *b = 0;
}

size_t antes_texto(const AntesInfo &i, char *out, size_t n)
{
    int k = snprintf(out, n, NO_T("%s\ncabecera %u\ndatos %u\nfirmware %s\nhecha_por %s\n"), ANTES_MAGIA,
                     (unsigned)i.cab, (unsigned)i.datos, i.firmware[0] ? i.firmware : "?", i.hecha_por);
    return (k > 0 && (size_t)k < n) ? (size_t)k : 0;
}

bool antes_entender(const char *txt, size_t n, AntesInfo *i)
{
    char b[FORMATO_TAM_MAX + 1];
    if (!txt || !i || n == 0 || n > FORMATO_TAM_MAX) return false;
    memcpy(b, txt, n);
    b[n] = 0;
    if (strncmp(b, ANTES_MAGIA, sizeof(ANTES_MAGIA) - 1) != 0) return false;
    memset(i, 0, sizeof(*i));
    int c = -1;
    for (char *l = strchr(b, '\n'); l; l = strchr(l + 1, '\n')) {
        unsigned v = 0;
        char t[16];
        if (sscanf(l + 1, NO_T("cabecera %u"), &v) == 1 && v <= 255) c = (int)v;
        else if (sscanf(l + 1, NO_T("datos %u"), &v) == 1 && v <= 255) i->datos = (uint8_t)v;
        else if (sscanf(l + 1, NO_T("firmware %15s"), t) == 1) snprintf(i->firmware, sizeof(i->firmware), "%s", strcmp(t, "?") ? t : "");
        else if (sscanf(l + 1, NO_T("hecha_por %15s"), t) == 1) snprintf(i->hecha_por, sizeof(i->hecha_por), "%s", t);
    }
    if (c < 1) return false;
    i->cab = (uint8_t)c;
    return true;
}

// El «firmware X» de formato.txt (lo escribe la V8 y las siguientes).
static void firmware_de_formato(const char *dir, char *out, size_t n)
{
    out[0] = 0;
    char r[SS_RUTA_MAX];
    if (!ruta(dir, ARCHIVO_FORMATO, nullptr, r, sizeof(r)) || !ss_existe(r)) return;
    size_t m = 0;
    uint8_t *t = ss_leer(r, &m, FORMATO_TAM_MAX);
    if (!t) return;
    char b[FORMATO_TAM_MAX + 1];
    memcpy(b, t, m);
    b[m] = 0;
    free(t);
    const char *f = strstr(b, NO_T("\nfirmware "));
    char v[16];
    if (f && sscanf(f + 10, "%15s", v) == 1) snprintf(out, n, "%s", v);
}

bool antes_hace_falta(const char *dir)
{
    uint8_t cab = cab_version_en_tarjeta(dir), fc = 0, fd = 0;
    if (!cab) return false;   // (no hay bóveda)
    if (cab < CAB_VERSION_MAX) return true;
    return formato_leer(dir, &fc, &fd) && (fc < CAB_VERSION_MAX || fd < BD_VERSION);
}

bool antes_hay(const char *dir, AntesInfo *info)
{
    char r[SS_RUTA_MAX];
    if (!ruta(dir, CARPETA_ANTES, ARCHIVO_FORMATO, r, sizeof(r)) || !ss_existe(r)) return false;
    size_t n = 0;
    uint8_t *t = ss_leer(r, &n, FORMATO_TAM_MAX);
    AntesInfo i;
    bool ok = t && antes_entender((const char *)t, n, &i);
    free(t);
    if (ok && info) *info = i;
    return ok;
}

bool antes_destruir_claves(const char *dir)
{
    char r[SS_RUTA_MAX];
    if (!ruta(dir, CARPETA_ANTES, nullptr, r, sizeof(r))) return false;
    return !ss_existe(r) || cab_destruir(r);
}

bool antes_borrar(const char *dir)
{
    char r[SS_RUTA_MAX];
    if (!ruta(dir, CARPETA_ANTES, nullptr, r, sizeof(r))) return false;
    if (!ss_existe(r)) return true;
    // Primero su formato.txt (deja de contar como copia) y la cabecera (sin ella, nada se abre); luego lo demás.
    char f[SS_RUTA_MAX];
    if (ruta(dir, CARPETA_ANTES, ARCHIVO_FORMATO, f, sizeof(f)) && ss_existe(f)) ss_borrar(f);
    bool ok = cab_destruir(r);
    for (size_t i = 0; i < N_ARCHIVOS; i++) {
        char a[SS_RUTA_MAX], t[SS_RUTA_MAX];
        if (!ruta(dir, CARPETA_ANTES, ARCHIVOS[i], a, sizeof(a))) continue;
        if (ss_existe(a)) ok = ss_borrar_seguro(a) && ok;
        if (ss_ruta_tmp(a, t, sizeof(t)) && ss_existe(t)) ok = ss_borrar_seguro(t) && ok;
    }
    return ss_borrar_arbol(r) && ok;
}

bool antes_copiar(const char *dir)
{
    AntesInfo info;
    memset(&info, 0, sizeof(info));
    info.cab = cab_version_en_tarjeta(dir);
    uint8_t fc = 0, fd = 0;
    if (formato_leer(dir, &fc, &fd)) info.datos = fd;
    firmware_de_formato(dir, info.firmware, sizeof(info.firmware));
    snprintf(info.hecha_por, sizeof(info.hecha_por), "%s", BOVEDA_VERSION);
    if (!info.cab || !antes_borrar(dir)) return false;   // (solo la de la última conversión)
    uint8_t *buf = (uint8_t *)mem_datos(TROZO);
    if (!buf) return false;
    bool ok = true;
    for (size_t i = 0; ok && i < N_ARCHIVOS; i++) {
        char de[SS_RUTA_MAX], a[SS_RUTA_MAX], car[SS_RUTA_MAX];
        if (!ruta(dir, ARCHIVOS[i], nullptr, de, sizeof(de)) || !ruta(dir, CARPETA_ANTES, ARCHIVOS[i], a, sizeof(a))) {
            ok = false;
            break;
        }
        if (!ss_existe(de)) continue;
        carpeta_de(a, car, sizeof(car));
        ok = ss_crear_carpeta(car) && copiar_archivo(de, a, buf);
    }
    char de[SS_RUTA_MAX], a[SS_RUTA_MAX];
    if (ok && ruta(dir, ARCHIVO_FORMATO, nullptr, de, sizeof(de)) && ss_existe(de))
        ok = ruta(dir, CARPETA_ANTES, ANTES_FORMATO_ORIG, a, sizeof(a)) && copiar_archivo(de, a, buf);
    free(buf);
    // El último: su formato.txt (con él, la copia cuenta).
    char t[FORMATO_TAM_MAX];
    size_t n = ok ? antes_texto(info, t, sizeof(t)) : 0;
    ok = ok && n && ruta(dir, CARPETA_ANTES, ARCHIVO_FORMATO, a, sizeof(a)) &&
         ss_escribir_atomico(a, t, n, nullptr, nullptr, 0);
    if (!ok) antes_borrar(dir);
    return ok;
}

bool antes_restaurar(const char *dir)
{
    if (!antes_hay(dir, nullptr)) return false;
    uint8_t *buf = (uint8_t *)mem_datos(TROZO);
    if (!buf) return false;
    bool ok = true;
    // Los .tmp que hubiera (un guardado a medias de la versión nueva) no deben ganar a la copia al leer.
    for (size_t i = 0; i < N_ARCHIVOS; i++) {
        char a[SS_RUTA_MAX], t[SS_RUTA_MAX];
        if (ruta(dir, ARCHIVOS[i], nullptr, a, sizeof(a)) && ss_ruta_tmp(a, t, sizeof(t)) && ss_existe(t))
            ok = ss_borrar(t) && ok;
    }
    for (size_t i = 0; ok && i < N_ARCHIVOS; i++) {
        char de[SS_RUTA_MAX], a[SS_RUTA_MAX], car[SS_RUTA_MAX];
        if (!ruta(dir, CARPETA_ANTES, ARCHIVOS[i], de, sizeof(de)) || !ruta(dir, ARCHIVOS[i], nullptr, a, sizeof(a))) {
            ok = false;
            break;
        }
        if (ss_existe(de)) {
            carpeta_de(a, car, sizeof(car));
            ok = ss_crear_carpeta(car) && poner_archivo(de, a, buf);
        } else if (ss_existe(a)) {
            ok = ss_borrar(a);   // (la versión de antes no lo tenía)
        }
    }
    // formato.txt: el de entonces o ninguno (si no, la versión de antes vería una bóveda «más nueva»).
    char de[SS_RUTA_MAX], a[SS_RUTA_MAX];
    if (ok && ruta(dir, CARPETA_ANTES, ANTES_FORMATO_ORIG, de, sizeof(de)) &&
        ruta(dir, ARCHIVO_FORMATO, nullptr, a, sizeof(a))) {
        if (ss_existe(de)) ok = poner_archivo(de, a, buf);
        else if (ss_existe(a)) ok = ss_borrar(a);
    }
    free(buf);
    // La copia ya está en su sitio: fuera (si se vuelve a entrar con esta versión, se hace otra).
    if (ok) {
        char r[SS_RUTA_MAX];
        ok = ruta(dir, CARPETA_ANTES, nullptr, r, sizeof(r)) && ss_borrar_arbol(r);
    }
    return ok;
}
