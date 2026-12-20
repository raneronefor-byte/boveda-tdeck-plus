// grabadora_wav.cpp — Lector .wav por trozos de una grabación cifrada (ver grabadora.h). Lo usa la web de
// Transferir para «Escuchar» y «Bajar .wav»: la tarea del servidor pide trozo a trozo y cada
// bloque se descifra justo antes de enviarlo. También llena la copia de la PSRAM para escuchar en el T-Deck
// (v0.7.10). Sin Arduino: se prueba en la Pi (prueba_grabadora.sh).
#include <stdlib.h>
#include <string.h>
#include "flujo.h"
#include "grabadora.h"
#include "memoria.h"
#include "storage_seguro.h"

struct LectorWav {
    Flujo f;
    SsArchivo *a;
    uint32_t llenos, resto, bloque;
    bool cab_dada;
    uint8_t cab[GRAB_WAV_CAB];
    uint8_t *cif, *claro;   // PSRAM
};

LectorWav *wav_abrir(const char *ruta, const uint8_t dek[32], uint32_t *bytes_audio)
{
    LectorWav *l = (LectorWav *)mem_reservar(sizeof(LectorWav));   // (memoria que se borra: lleva la subclave)
    if (!l) return nullptr;
    memset(l, 0, sizeof(*l));
    l->cif = (uint8_t *)mem_datos(FLUJO_BLOQUE_CIF);
    l->claro = (uint8_t *)mem_reservar(FLUJO_BLOQUE);
    l->a = ss_abrir(ruta, SS_LEER);
    uint8_t c[CONT_CAB], tipo = 0;
    bool ok = l->cif && l->claro && l->a && ss_leer_en(l->a, 0, c, CONT_CAB) == CONT_CAB &&
              flujo_abrir(&l->f, dek, c, &tipo) && tipo == CONT_GRABACION &&
              flujo_medir(ss_tam_abierto(l->a), &l->llenos, &l->resto);
    uint64_t audio = (uint64_t)l->llenos * FLUJO_BLOQUE + l->resto;
    if (!ok || audio > 0xFFFFFFFFull - 64) {
        wav_cerrar(l);
        return nullptr;
    }
    grab_cabecera_wav(l->cab, (uint32_t)audio);
    if (bytes_audio) *bytes_audio = (uint32_t)audio;
    return l;
}

size_t wav_trozo(LectorWav *l, const uint8_t **datos, bool *error)
{
    *error = false;
    *datos = nullptr;
    if (!l) {
        *error = true;
        return 0;
    }
    if (!l->cab_dada) {
        l->cab_dada = true;
        *datos = l->cab;
        return GRAB_WAV_CAB;
    }
    while (l->bloque <= l->llenos) {
        size_t n = 0;
        if (!flujo_leer_bloque(l->a, &l->f, l->bloque, l->llenos, l->resto, l->cif, l->claro, &n)) {
            *error = true;
            l->bloque = l->llenos + 1;   // y ya no se da nada más
            return 0;
        }
        l->bloque++;
        if (n) {
            *datos = l->claro;
            return n;
        }
    }
    return 0;
}

void wav_cerrar(LectorWav *l)
{
    if (!l) return;
    ss_cerrar(l->a);
    free(l->cif);
    mem_liberar(l->claro);   // (se borra al soltarla)
    flujo_borrar(&l->f);
    mem_liberar(l);
}

// --- Llenar la copia de la PSRAM (v0.7.10) ----------------------------------------------------------------------
struct LlenadoCopia {
    Flujo f;
    SsArchivo *a;
    uint32_t llenos, resto;
    uint8_t *cif;   // PSRAM
};

LlenadoCopia *llenado_abrir(const char *ruta, const uint8_t dek[32], uint32_t *bytes_audio, const Flujo *memo)
{
    LlenadoCopia *l = (LlenadoCopia *)mem_reservar(sizeof(LlenadoCopia));   // (memoria que se borra: lleva la subclave)
    if (!l) return nullptr;
    memset(l, 0, sizeof(*l));
    l->cif = (uint8_t *)mem_datos(FLUJO_BLOQUE_CIF);
    l->a = ss_abrir(ruta, SS_LEER);
    uint8_t c[CONT_CAB], tipo = 0;
    bool ok = l->cif && l->a && ss_leer_en(l->a, 0, c, CONT_CAB) == CONT_CAB && flujo_abrir_memo(&l->f, dek, c, &tipo, memo) &&
              tipo == CONT_GRABACION && flujo_medir(ss_tam_abierto(l->a), &l->llenos, &l->resto);
    uint64_t audio = (uint64_t)l->llenos * FLUJO_BLOQUE + l->resto;
    if (!ok || audio > 0xFFFFFFFFull - 64) {
        llenado_cerrar(l);
        return nullptr;
    }
    if (bytes_audio) *bytes_audio = (uint32_t)audio;
    return l;
}

int llenado_paso(LlenadoCopia *l, CopiaAudio *c)
{
    static_assert(COPIA_BLOQUE == FLUJO_BLOQUE, "la copia va por bloques del cifrado en flujo");
    if (!l || !c || !c->datos) return -1;
    // La copia tiene que ser de este archivo: los mismos bloques y los mismos bytes.
    if (c->bloques != l->llenos + 1u || c->n != l->llenos * FLUJO_BLOQUE + l->resto) return -1;
    uint32_t b = copia_siguiente(c);
    if (b >= c->bloques) return 0;
    size_t n = 0;
    // Directamente en su sitio de la copia (la reserva es de bloques enteros: el último también cabe).
    if (!flujo_leer_bloque(l->a, &l->f, b, l->llenos, l->resto, l->cif, c->datos + (size_t)b * COPIA_BLOQUE, &n) ||
        n != copia_tam_bloque(c, b))
        return -1;
    copia_marcar(c, b);
    return 1;
}

void llenado_cerrar(LlenadoCopia *l)
{
    if (!l) return;
    ss_cerrar(l->a);
    free(l->cif);   // (va cifrado: nada que borrar)
    flujo_borrar(&l->f);
    mem_liberar(l);
}
