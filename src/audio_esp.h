// audio_esp.h — Micrófono (ES7210 por I2S 1) y altavoz de voz (MAX98357A por I2S 0) de la Grabadora
//. Solo en el T-Deck.
//
// RAM interna [excepción de la regla de memoria]: solo mientras
// graba o suena, unos 5 KB: 2 KB de DMA del I2S y la pila (3 KB) de una tarea pequeña que pasa el sonido entre el
// DMA y la PSRAM (el framework no deja poner pilas de tareas en la PSRAM). Al parar se suelta todo; Diagnóstico
// lo comprueba. El sonido en sí va siempre a la PSRAM (el anillo o la copia de grabadora.h).
// Nunca graba ni suena a la vez: o el micrófono, o la voz. Los pitidos (utilidades_esp.cpp) usan el mismo
// altavoz: un pitido (la alarma del temporizador) corta la voz, y la voz suelta antes el I2S de los pitidos.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "grabadora.h"

// --- Micrófono -------------------------------------------------------------------------------------------------
// Empieza a meter en 'destino' el sonido (mono, 16 kHz, 16 bits) con la sensibilidad 'sens' (0..2) y la pareja de
// micrófonos de mic_poner_ruta(). 'falso' (las pruebas): sin tocar el micrófono, la tarea mete al mismo ritmo el
// audio falso de grab_muestra_falsa(i, semilla). false si no se puede (el texto, en audio_error()).
bool mic_empezar(Anillo *destino, uint8_t sens, bool falso, uint32_t semilla);
// (Diagnóstico) El estéreo tal cual llega de la pareja 'ruta' (sin sumar ni filtrar), en 'destino'.
bool mic_empezar_crudo(Anillo *destino, uint8_t sens, uint8_t ruta);
// Para la tarea (espera a que termine), suelta el I2S y su memoria y apaga el ES7210. Lo que ya está en el anillo
// se queda (lo saca quien lo cifra).
void mic_parar();
bool mic_activo();
bool mic_presente();             // ¿responde el ES7210 por I2C?
uint16_t mic_tomar_pico();       // pico (0..32767) desde la última vez: para la barra de nivel
uint32_t mic_perdidos();         // bytes que no cupieron en el anillo (si la tarjeta se atasca mucho)
// Pareja de micrófonos (grabadora.h, MicRuta): la que se usará la próxima vez que empiece.
void mic_poner_ruta(uint8_t ruta);
uint8_t mic_ruta();
// (Grabando de verdad) 0,3 s sin una sola muestra distinta de cero en los dos canales: por esa pareja no llega
// nada (su salida no está conectada al ESP32).
bool mic_sin_senal();
// (Grabando de verdad, desde la tarea de la pantalla: usa el I2C) Cambia de pareja sin parar de grabar.
bool mic_cambiar_ruta(uint8_t ruta);
// Zumbido (v0.7.11; grabadora.h): frecuencias (Hz; 0 = ninguna) que se quitan con un filtro de muesca la próxima vez
// que empiece a grabar (no en el modo «crudo» de Diagnóstico). Las de la NVS: ajustes_zumbido().
void mic_poner_zumbido(const uint16_t hz[ZUM_MAX]);
// (Diagnóstico) Lo que se escribió en el ES7210 y lo que se pudo leer la última vez que empezó el micrófono de verdad;
// -1 = no se pudo leer. Desde la v0.7.11 (driver de Espressif) todo se ESCRIBE ENTERO, sin leer antes: si leer no
// funciona (en la v0.7.10 la identificación daba «60 00»), la ganancia es igualmente la elegida. Elegir la pareja
// nunca impide grabar. Ver «Micrófono: registros del ES7210» en Diagnóstico.
struct Es7210Lectura {
    int16_t id_sin[2];        // 0x3D y 0x3E (0x72 0x10) antes de los relojes del I2S
    int16_t id_con[2];        // lo mismo con los relojes en marcha («repeated start», lo normal)
    int16_t id_stop[2];       // con los relojes y un STOP entre pedir el registro y leerlo
    uint8_t forma;            // cómo se lee bien: 0 = no se puede; 1 = «repeated start»; 2 = con STOP
    uint8_t reg12;            // lo escrito en 0x12 para la pareja (0x20, 0x10 o 0x00)
    int16_t reg12_leido;      // leído de la forma que funcione (con los relojes)
    uint8_t ganancia_esc[4];  // lo escrito en 0x43..0x46 (bit 4: entrada elegida; bits 3..0: ganancia)
    int16_t ganancia[4];      // leído de la forma que funcione
    uint16_t escrituras;      // registros escritos al empezar (driver + pareja + relojes)
    uint16_t sin_ack;         // de ellos, los que el chip no confirmó por I2C
};
void mic_lectura(Es7210Lectura *l);
// Nivel de la voz de lo último que se grabó (grabadora.h: MedidorNivel; 0 si no se sabe). Se conserva al parar.
uint16_t mic_nivel();

// --- Voz por el altavoz ----------------------------------------------------------------------------------------
// a) Descifrando por trozos: saca el sonido (mono, 16 kHz) de 'origen' y lo envía al altavoz con el volumen 'vol'
//    (0..GRAB_VOL_MAX). Las grabaciones de antes de la v0.7.10 de más de 2 min, o si no cabe la copia.
bool voz_empezar(Anillo *origen, uint8_t vol, uint16_t ganancia = 256);
void voz_fin_datos();            // ya no llegará más: cuando el anillo se vacíe (y suene lo último), termina
// b) Desde la copia de la PSRAM (v0.7.10): empieza en el byte 'pos' y espera en silencio lo que aún no esté
//    descifrado (al empezar o tras un salto, esa espera no cuenta como corte). Termina al llegar al final.
//    'ganancia': la de grab_ganancia_escucha (Q8).
bool voz_empezar_copia(CopiaAudio *copia, uint32_t pos, uint8_t vol, uint16_t ganancia);
void voz_ir_a(uint32_t pos);     // salta (solo con la copia)
uint32_t voz_posicion();         // con la copia: byte por el que va lo que se ha enviado al altavoz
void voz_volumen(uint8_t vol);
bool voz_terminada();
void voz_parar();                // para la tarea y suelta el I2S
bool voz_activa();

// --- Comunes ---------------------------------------------------------------------------------------------------
uint32_t audio_bytes();          // bytes de audio (mono) que han pasado: metidos al grabar, enviados al sonar
// Calidad de lo último que grabó o sonó (v0.7.9, tras «se oye entrecortado»): se pone a cero al empezar y se
// conserva al parar. La cuentan el DMA del I2S (sus avisos de cola llena) y la tarea pequeña.
struct AudioCalidad {
    uint32_t cortes;      // trozos de 4-8 ms que se perdieron: al grabar, el DMA se llenó sin recogerlo a tiempo;
                          // al sonar, el DMA se quedó sin sonido nuevo (hasta el último trozo: v0.7.10)
    uint32_t vacios;      // (al sonar) veces que faltó sonido antes del final
    uint32_t saturadas;   // (al grabar) muestras en el tope: el sonido llegó demasiado fuerte
    uint32_t muestras;    // (al grabar) muestras recogidas
};
void audio_calidad(AudioCalidad *c);
uint32_t audio_pila_min();       // lo menos que ha quedado libre de la pila de la tarea (bytes), para Diagnóstico
const char *audio_error();       // por qué no empezó lo último
