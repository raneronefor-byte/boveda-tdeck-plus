// flujo.cpp — Cifrado en flujo de archivos grandes. Ver flujo.h.
#include "flujo.h"
#include <stdlib.h>
#include <string.h>
#include "memoria.h"
#include "storage_seguro.h"
#include "textos.h"

static const uint8_t MAGIA[4] = {'B', 'V', 'D', 'A'};
static const char INFO_FLUJO[] = NO_T("BVDA v1 flujo");
static const char INFO_FLUJO_X25519[] = NO_T("BVDA v1 flujo x25519");
static const FlujoAyuda *s_ayuda = nullptr;

void flujo_fijar_ayuda(const FlujoAyuda *a) { s_ayuda = a; }
const FlujoAyuda *flujo_ayuda() { return s_ayuda; }
enum : size_t { O_SAL = 8, O_PREFIJO = 40, O_CEROS = 47, O_BLOQUE = 52, PREFIJO = 7 };

static void poner32(uint8_t *p, uint32_t v)   // como en boveda.cpp (little-endian)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static uint32_t leer32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static bool subclave(Flujo *f, const uint8_t dek[CLAVE_TAM])
{
    return hkdf_sha256(f->cab + O_SAL, SAL_TAM, dek, CLAVE_TAM, INFO_FLUJO, sizeof(INFO_FLUJO) - 1, f->k, CLAVE_TAM);
}

// prefijo (7) ‖ i (4, big-endian) ‖ marca (1)
static void nonce_de(const Flujo *f, uint32_t i, uint8_t marca, uint8_t n[NONCE_TAM])
{
    memcpy(n, f->cab + O_PREFIJO, PREFIJO);
    n[7] = (uint8_t)(i >> 24);
    n[8] = (uint8_t)(i >> 16);
    n[9] = (uint8_t)(i >> 8);
    n[10] = (uint8_t)i;
    n[11] = marca;
}

bool flujo_nuevo(Flujo *f, const uint8_t dek[CLAVE_TAM], uint8_t tipo)
{
    memset(f, 0, sizeof(*f));
    memcpy(f->cab, MAGIA, 4);
    f->cab[4] = 1;
    f->cab[5] = tipo;
    f->cab[6] = 1;   // modo: flujo
    f->cab[7] = 0;
    poner32(f->cab + O_BLOQUE, FLUJO_BLOQUE);
    // Sal y prefijo nuevos del TRNG (y los cinco bytes de en medio, a cero).
    if (!trng_llenar(f->cab + O_SAL, SAL_TAM + PREFIJO) || !subclave(f, dek)) {
        flujo_borrar(f);
        return false;
    }
    return true;
}

// Modo 2: subclave = HKDF(X25519(privada, pública del otro), sal = efímera pública ‖ pública de la bóveda).
static bool subclave_x25519(Flujo *f, const uint8_t priv[X25519_TAM], const uint8_t otra[X25519_TAM],
                            const uint8_t pub_boveda[X25519_TAM])
{
    uint8_t secreto[X25519_TAM], sal[2 * X25519_TAM];
    memcpy(sal, f->cab + O_SAL, X25519_TAM);
    memcpy(sal + X25519_TAM, pub_boveda, X25519_TAM);
    bool ok = x25519(priv, otra, secreto) &&
              hkdf_sha256(sal, sizeof(sal), secreto, X25519_TAM, INFO_FLUJO_X25519, sizeof(INFO_FLUJO_X25519) - 1,
                          f->k, CLAVE_TAM);
    cripto_borrar(secreto, sizeof(secreto));
    return ok;
}

static void cabecera_nueva(Flujo *f, uint8_t tipo, uint8_t modo)
{
    memset(f, 0, sizeof(*f));
    memcpy(f->cab, MAGIA, 4);
    f->cab[4] = 1;
    f->cab[5] = tipo;
    f->cab[6] = modo;
    f->cab[7] = 0;
    poner32(f->cab + O_BLOQUE, FLUJO_BLOQUE);
}

bool flujo_nuevo_publica(Flujo *f, const uint8_t pub[X25519_TAM], uint8_t tipo)
{
    cabecera_nueva(f, tipo, FLUJO_MODO_PUBLICA);
    uint8_t efimera[X25519_TAM];
    // Efímera y prefijo nuevos del TRNG; la pública efímera va en el sitio de la sal.
    bool ok = trng_llenar(efimera, sizeof(efimera)) && trng_llenar(f->cab + O_PREFIJO, PREFIJO) &&
              x25519_publica(efimera, f->cab + O_SAL) && subclave_x25519(f, efimera, pub, pub);
    cripto_borrar(efimera, sizeof(efimera));
    if (!ok) flujo_borrar(f);
    return ok;
}

// La cabecera es de un archivo en flujo de esta versión (modo 1 o 2).
static bool cabecera_valida(const uint8_t cab[CONT_CAB])
{
    if (memcmp(cab, MAGIA, 4) != 0 || cab[4] != 1 || (cab[6] != FLUJO_MODO_DEK && cab[6] != FLUJO_MODO_PUBLICA) ||
        cab[7] != 0)
        return false;
    for (size_t i = O_CEROS; i < O_BLOQUE; i++)
        if (cab[i]) return false;
    return leer32(cab + O_BLOQUE) == FLUJO_BLOQUE;
}

bool flujo_abrir_privada(Flujo *f, const uint8_t priv[X25519_TAM], const uint8_t pub[X25519_TAM],
                         const uint8_t cab[CONT_CAB], uint8_t *tipo)
{
    memset(f, 0, sizeof(*f));
    if (!cabecera_valida(cab) || cab[6] != FLUJO_MODO_PUBLICA) return false;
    memcpy(f->cab, cab, CONT_CAB);
    if (!subclave_x25519(f, priv, f->cab + O_SAL, pub)) {
        flujo_borrar(f);
        return false;
    }
    if (tipo) *tipo = cab[5];
    return true;
}

bool flujo_abrir(Flujo *f, const uint8_t dek[CLAVE_TAM], const uint8_t cab[CONT_CAB], uint8_t *tipo)
{
    memset(f, 0, sizeof(*f));
    if (!cabecera_valida(cab)) return false;
    if (cab[6] == FLUJO_MODO_PUBLICA) {
        const Flujo *r = s_ayuda ? s_ayuda->recordado : nullptr;
        if (r && memcmp(r->cab, cab, CONT_CAB) == 0) {   // el que se acaba de grabar (solo ese archivo)
            memcpy(f->cab, cab, CONT_CAB);
            memcpy(f->k, r->k, CLAVE_TAM);
            if (tipo) *tipo = cab[5];
            return true;
        }
        uint8_t priv[X25519_TAM], pub[X25519_TAM];
        bool ok = dek && s_ayuda && s_ayuda->privada && s_ayuda->privada(dek, priv, pub) &&
                  flujo_abrir_privada(f, priv, pub, cab, tipo);
        cripto_borrar(priv, sizeof(priv));
        return ok;
    }
    if (!dek) return false;
    memcpy(f->cab, cab, CONT_CAB);
    if (!subclave(f, dek)) {
        flujo_borrar(f);
        return false;
    }
    if (tipo) *tipo = cab[5];
    return true;
}

bool flujo_abrir_memo(Flujo *f, const uint8_t dek[CLAVE_TAM], const uint8_t cab[CONT_CAB], uint8_t *tipo,
                      const Flujo *memo)
{
    if (memo && cabecera_valida(cab) && memcmp(memo->cab, cab, CONT_CAB) == 0) {   // (a cero nunca es válida)
        memset(f, 0, sizeof(*f));
        memcpy(f->cab, cab, CONT_CAB);
        memcpy(f->k, memo->k, CLAVE_TAM);
        if (tipo) *tipo = cab[5];
        return true;
    }
    return flujo_abrir(f, dek, cab, tipo);
}

bool flujo_cifrar(Flujo *f, const uint8_t *claro, size_t n, bool ultimo, uint8_t *out)
{
    if (f->cerrado || f->bloque >= FLUJO_MAX_BLOQUES) return false;
    if (ultimo ? n >= FLUJO_BLOQUE : n != FLUJO_BLOQUE) return false;
    uint8_t nonce[NONCE_TAM];
    nonce_de(f, f->bloque, ultimo ? FLUJO_ULTIMO : FLUJO_SIGUE, nonce);
    if (!gcm_cifrar(f->k, nonce, f->cab, CONT_CAB, claro, n, out, out + n)) return false;
    f->bloque++;
    if (ultimo) f->cerrado = true;
    return true;
}

bool flujo_cerrar_tras_corte(Flujo *f, uint8_t out[TAG_TAM])
{
    if (f->cerrado || f->bloque >= FLUJO_MAX_BLOQUES) return false;
    uint8_t nonce[NONCE_TAM];
    nonce_de(f, f->bloque, FLUJO_CERRADO_TRAS_CORTE, nonce);
    if (!gcm_cifrar(f->k, nonce, f->cab, CONT_CAB, nullptr, 0, out, out)) return false;
    f->bloque++;
    f->cerrado = true;
    return true;
}

bool flujo_descifrar(const Flujo *f, uint32_t i, uint8_t marca, const uint8_t *cif, size_t n_cif, uint8_t *claro)
{
    if (n_cif < TAG_TAM || n_cif > FLUJO_BLOQUE_CIF) return false;
    size_t n = n_cif - TAG_TAM;
    // Los intermedios van llenos; el último no (y el de la marca 2, vacío).
    if (marca == FLUJO_SIGUE ? n != FLUJO_BLOQUE : marca == FLUJO_ULTIMO ? n >= FLUJO_BLOQUE : n != 0) return false;
    if (marca > FLUJO_CERRADO_TRAS_CORTE) return false;
    uint8_t nonce[NONCE_TAM];
    nonce_de(f, i, marca, nonce);
    return gcm_descifrar(f->k, nonce, f->cab, CONT_CAB, cif, n, cif + n, claro);
}

void flujo_borrar(Flujo *f) { cripto_borrar(f, sizeof(*f)); }

uint64_t flujo_tam(uint64_t n_claro)
{
    return CONT_CAB + (n_claro / FLUJO_BLOQUE) * FLUJO_BLOQUE_CIF + (n_claro % FLUJO_BLOQUE) + TAG_TAM;
}

bool flujo_medir(uint64_t tam, uint32_t *llenos, uint32_t *resto)
{
    if (tam < CONT_CAB + TAG_TAM) return false;
    uint64_t d = tam - CONT_CAB - TAG_TAM;
    uint64_t k = d / FLUJO_BLOQUE_CIF, r = d % FLUJO_BLOQUE_CIF;
    if (r >= FLUJO_BLOQUE || k >= FLUJO_MAX_BLOQUES) return false;   // el último nunca va lleno
    *llenos = (uint32_t)k;
    *resto = (uint32_t)r;
    return true;
}

bool flujo_leer_bloque(SsArchivo *a, const Flujo *f, uint32_t i, uint32_t llenos, uint32_t resto, uint8_t *cif,
                       uint8_t *claro, size_t *n)
{
    if (i > llenos) return false;
    size_t n_cif = (i < llenos ? FLUJO_BLOQUE : resto) + TAG_TAM;
    if (ss_leer_en(a, flujo_pos(i), cif, n_cif) != n_cif) return false;
    bool ok;
    if (i < llenos) ok = flujo_descifrar(f, i, FLUJO_SIGUE, cif, n_cif, claro);
    else ok = flujo_descifrar(f, i, FLUJO_ULTIMO, cif, n_cif, claro) ||
              (resto == 0 && flujo_descifrar(f, i, FLUJO_CERRADO_TRAS_CORTE, cif, n_cif, claro));
    *n = ok ? n_cif - TAG_TAM : 0;
    return ok;
}

ResultadoRecuperar flujo_recuperar(const char *ruta, const uint8_t dek[CLAVE_TAM], uint8_t tipo, uint64_t *n_claro)
{
    *n_claro = 0;
    if (!ss_existe(ruta)) return FR_NO_ESTA;
    SsArchivo *a = ss_abrir(ruta, SS_MODIFICAR);
    if (!a) return FR_ERROR_SD;
    uint64_t tam = ss_tam_abierto(a);
    uint8_t cab[CONT_CAB];
    if (tam < CONT_CAB) {
        ss_cerrar(a);
        return FR_SIN_CABECERA;
    }
    if (ss_leer_en(a, 0, cab, CONT_CAB) != CONT_CAB) {
        ss_cerrar(a);
        return FR_ERROR_SD;
    }
    Flujo f;
    uint8_t t = 0;
    if (!flujo_abrir(&f, dek, cab, &t) || t != tipo) {
        flujo_borrar(&f);
        ss_cerrar(a);
        return FR_DANADO;
    }
    uint8_t *cif = (uint8_t *)mem_datos(FLUJO_BLOQUE_CIF);
    uint8_t *claro = (uint8_t *)mem_datos(FLUJO_BLOQUE);
    ResultadoRecuperar r = FR_ERROR_SD;
    if (!cif || !claro) goto fin;
    {
        // ¿Ya estaba completo? (el corte llegó entre cerrar el archivo y guardar el índice)
        uint32_t llenos = 0, resto = 0;
        size_t n = 0;
        if (flujo_medir(tam, &llenos, &resto) && flujo_leer_bloque(a, &f, llenos, llenos, resto, cif, claro, &n)) {
            *n_claro = (uint64_t)llenos * FLUJO_BLOQUE + resto;
            r = FR_COMPLETO;
            goto fin;
        }
        // Si no: los bloques completos que descifran, en orden. El primero que falle (o el trozo a medias del
        // final) y todo lo de detrás se quita.
        uint32_t hay = (uint32_t)((tam - CONT_CAB) / FLUJO_BLOQUE_CIF), buenos = 0;
        if (hay > FLUJO_MAX_BLOQUES - 1) hay = FLUJO_MAX_BLOQUES - 1;
        while (buenos < hay) {
            if (ss_leer_en(a, flujo_pos(buenos), cif, FLUJO_BLOQUE_CIF) != FLUJO_BLOQUE_CIF) goto fin;   // error SD
            if (!flujo_descifrar(&f, buenos, FLUJO_SIGUE, cif, FLUJO_BLOQUE_CIF, claro)) break;
            buenos++;
        }
        f.bloque = buenos;
        uint8_t tag[TAG_TAM];
        if (!ss_recortar(a, flujo_pos(buenos)) || !flujo_cerrar_tras_corte(&f, tag) ||
            !ss_escribir_en(a, flujo_pos(buenos), tag, TAG_TAM) || !ss_sincronizar(a))
            goto fin;
        *n_claro = (uint64_t)buenos * FLUJO_BLOQUE;
        r = FR_CERRADO;
    }
fin:
    if (claro) cripto_borrar(claro, FLUJO_BLOQUE);
    free(claro);
    free(cif);
    flujo_borrar(&f);
    if (!ss_cerrar(a) && r != FR_COMPLETO) r = FR_ERROR_SD;
    return r;
}
