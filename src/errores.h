// errores.h — Los últimos errores técnicos con su código exacto, para el registro de
// diagnóstico de la microSD (registro.h) y para Diagnóstico.
// Solo se guardan códigos (mbedTLS, errno de la tarjeta, tamaño y tipo de una reserva de
// memoria fallida) y el número de un texto FIJO del programa: NUNCA datos del usuario (ni
// textos, ni claves, ni rutas con nombres suyos).
// Cada texto lleva delante su código de error, igual en los dos idiomas («E-SD-05 sd:
// escribir»; traducciones/textos.txt). Se traduce al escribirlo, en el idioma de ese momento.
// Sin Arduino: se compila igual en el T-Deck y en la Raspberry Pi.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "textos.h"

enum TipoError : uint8_t {
    ERR_MBEDTLS = 1,   // código de mbedTLS (p. ej. -0x5180) o -1 del AES/SHA por hardware
    ERR_ERRNO,         // errno de una operación de la tarjeta
    ERR_MEMORIA,       // reserva fallida: 'codigo' = bytes pedidos, 'extra' = tipo de memoria (caps)
    ERR_OTRO,          // otro fallo comprobado por el programa ('codigo' depende de 'donde')
};

struct ErrorTecnico {
    uint32_t n;          // número de orden desde el arranque (1, 2, 3…)
    uint8_t tipo;        // TipoError
    uint16_t donde;      // IdTexto: qué falló, con su código delante (E-SD-05…)
    int32_t codigo;
    uint32_t extra;
};

// Apunta un error. 'donde' es el texto que dice qué falló, con su código delante
// (pruebas/prueba_textos.py comprueba que lo lleva y que no se repite).
void err_apuntar(TipoError tipo, IdTexto donde, int32_t codigo, uint32_t extra = 0);
uint32_t err_ultimo();   // número del último error apuntado (0 = ninguno desde el arranque)
// Copia los errores con número > 'desde' que aún se recuerdan (los 16 últimos), del más
// antiguo al más nuevo. Devuelve cuántos ha copiado.
size_t err_desde(uint32_t desde, ErrorTecnico *out, size_t max);
// Reservas de memoria fallidas desde el arranque (en cualquier parte del programa).
uint32_t err_reservas_fallidas();
// Una línea: «mbedtls_gcm_setkey: -0x6180 (CIPHER_ALLOC_FAILED: sin RAM interna)». Devuelve buf.
const char *err_texto(const ErrorTecnico &e, char *buf, size_t n);

// T-Deck: apunta cada reserva de memoria que falle en el ESP-IDF (con su tamaño y tipo).
void err_iniciar();
