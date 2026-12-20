// rapidas.cpp — Grabaciones rápidas (V8). Ver rapidas.h.
#include "rapidas.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "boveda.h"
#include "flujo.h"
#include "memoria.h"
#include "textos.h"

static const char EXT_AUDIO[] = ".bvg", EXT_INFO[] = ".bvi";
static const uint8_t MAGIA_INFO[4] = {'B', 'V', 'R', 'I'};

bool rap_rutas(const char *carpeta, const char *fid, char *audio, char *info, size_t n)
{
    int a = snprintf(audio, n, "%s/%s%s", carpeta, fid, EXT_AUDIO);
    int b = snprintf(info, n, "%s/%s%s", carpeta, fid, EXT_INFO);
    return a > 0 && (size_t)a < n && b > 0 && (size_t)b < n;
}

// ¿Es «<16 cifras hexadecimales en minúscula><ext>»? Copia el id en 'fid'.
static bool nombre_valido(const char *nombre, const char *ext, char fid[RAP_FID + 1])
{
    size_t l = strlen(nombre), le = strlen(ext);
    if (l != RAP_FID + le || strcmp(nombre + RAP_FID, ext) != 0) return false;
    for (int i = 0; i < RAP_FID; i++) {
        char c = nombre[i];
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    }
    memcpy(fid, nombre, RAP_FID);
    fid[RAP_FID] = 0;
    return true;
}

struct Contar {
    const char *carpeta;
    RapCuenta *c;
};

static bool contar_uno(const char *nombre, void *ctx)
{
    Contar *k = (Contar *)ctx;
    char fid[RAP_FID + 1], ruta[SS_RUTA_MAX];
    if (!nombre_valido(nombre, EXT_AUDIO, fid)) return true;
    int m = snprintf(ruta, sizeof(ruta), "%s/%s", k->carpeta, nombre);
    long t = (m > 0 && (size_t)m < sizeof(ruta)) ? ss_tamano(ruta) : -1;
    k->c->n++;
    // Audio: el de un archivo completo, exacto; el de uno a medias (se cortó la luz), lo que ocupan sus bloques sin
    // las etiquetas.
    uint32_t llenos = 0, resto = 0;
    if (t > 0 && flujo_medir((uint64_t)t, &llenos, &resto))
        k->c->bytes_audio += (uint64_t)llenos * FLUJO_BLOQUE + resto;
    else if (t > (long)CONT_CAB)
        k->c->bytes_audio += (uint64_t)(t - (long)CONT_CAB) * FLUJO_BLOQUE / FLUJO_BLOQUE_CIF;
    return true;
}

bool rap_contar(const char *carpeta, RapCuenta *c)
{
    c->n = 0;
    c->bytes_audio = 0;
    if (!ss_existe(carpeta)) return true;   // ninguna todavía
    Contar k = {carpeta, c};
    return ss_listar(carpeta, contar_uno, &k) >= 0;
}

uint64_t rap_queda(const RapCuenta &c)
{
    const uint64_t MAX = (uint64_t)RAP_MAX_S * 32000u;   // 16 kHz, mono, 16 bits (GRAB_BYTES_S)
    if (c.n >= RAP_MAX_N || c.bytes_audio >= MAX) return 0;
    return MAX - c.bytes_audio;
}

struct Listar {
    char (*fids)[RAP_FID + 1];
    int max, n;
};

static bool listar_uno(const char *nombre, void *ctx)
{
    Listar *l = (Listar *)ctx;
    char fid[RAP_FID + 1];
    if (!nombre_valido(nombre, EXT_AUDIO, fid) && !nombre_valido(nombre, EXT_INFO, fid)) return true;
    for (int i = 0; i < l->n; i++)
        if (strcmp(l->fids[i], fid) == 0) return true;   // (ya está: el otro de sus dos archivos)
    if (l->n >= l->max) return false;
    memcpy(l->fids[l->n++], fid, RAP_FID + 1);
    return true;
}

int rap_listar(const char *carpeta, char (*fids)[RAP_FID + 1], int max)
{
    if (!ss_existe(carpeta)) return 0;
    Listar l = {fids, max, 0};
    return ss_listar(carpeta, listar_uno, &l) < 0 ? -1 : l.n;
}

// Claro del archivo de nombre y fecha: "BVRI" · 1 (versión) · fecha (4, little-endian) · largo (1) · nombre.
bool rap_info_escribir(const char *ruta, const uint8_t pub[X25519_TAM], uint32_t fecha, const char *nombre)
{
    uint8_t claro[10 + RAP_NOMBRE_MAX], cif[sizeof(claro) + TAG_TAM];
    size_t l = nombre ? strlen(nombre) : 0;
    if (l >= RAP_NOMBRE_MAX) l = RAP_NOMBRE_MAX - 1;
    memcpy(claro, MAGIA_INFO, 4);
    claro[4] = 1;
    claro[5] = (uint8_t)fecha;
    claro[6] = (uint8_t)(fecha >> 8);
    claro[7] = (uint8_t)(fecha >> 16);
    claro[8] = (uint8_t)(fecha >> 24);
    claro[9] = (uint8_t)l;
    if (l) memcpy(claro + 10, nombre, l);
    size_t n = 10 + l;
    Flujo f;
    bool ok = flujo_nuevo_publica(&f, pub, CONT_GRAB_INFO) && flujo_cifrar(&f, claro, n, true, cif);
    SsArchivo *a = ok ? ss_abrir(ruta, SS_CREAR) : nullptr;
    ok = ok && a && ss_escribir(a, f.cab, CONT_CAB) && ss_escribir(a, cif, n + TAG_TAM);
    ok = ss_cerrar(a) && ok;
    flujo_borrar(&f);
    cripto_borrar(claro, sizeof(claro));
    if (!ok) ss_borrar(ruta);
    return ok;
}

bool rap_info_leer(const char *ruta, const uint8_t dek[CLAVE_TAM], uint32_t *fecha, char *nombre, size_t n)
{
    if (n) nombre[0] = 0;
    *fecha = 0;
    size_t m = 0;
    uint8_t *b = ss_leer(ruta, &m, CONT_CAB + 10 + RAP_NOMBRE_MAX + TAG_TAM);
    uint8_t claro[10 + RAP_NOMBRE_MAX];
    Flujo f;
    uint8_t tipo = 0;
    bool ok = b && m > CONT_CAB + TAG_TAM && m - CONT_CAB - TAG_TAM <= sizeof(claro) &&
              flujo_abrir(&f, dek, b, &tipo) && tipo == CONT_GRAB_INFO &&
              flujo_descifrar(&f, 0, FLUJO_ULTIMO, b + CONT_CAB, m - CONT_CAB, claro);
    size_t nc = ok ? m - CONT_CAB - TAG_TAM : 0;
    ok = ok && nc >= 10 && memcmp(claro, MAGIA_INFO, 4) == 0 && claro[4] == 1 && (size_t)claro[9] + 10 == nc;
    if (ok) {
        *fecha = (uint32_t)claro[5] | ((uint32_t)claro[6] << 8) | ((uint32_t)claro[7] << 16) |
                 ((uint32_t)claro[8] << 24);
        size_t l = claro[9];
        if (l >= n) l = n ? n - 1 : 0;
        if (n) {
            memcpy(nombre, claro + 10, l);
            nombre[l] = 0;
        }
    }
    flujo_borrar(&f);
    cripto_borrar(claro, sizeof(claro));
    free(b);
    return ok;
}
