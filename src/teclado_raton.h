// teclado_raton.h — Utilidades → «Teclado y ratón» (V6 = v0.7.15): el T-Deck como teclado y ratón del ordenador por
// el cable USB. Sin Arduino ni LVGL: se prueba en la Raspberry Pi (pruebas/prueba_teclado_raton.sh) y en Diagnóstico
// con un «ordenador de mentira».
//  - Teclado: cada carácter con la distribución elegida (las tablas de teclado_usb.h), las teclas especiales (Intro,
//    Retroceso, Tab, Esc, Supr, flechas, Inicio, Fin, Re Pág, Av Pág, F1 a F12) y los modificadores de una vez:
//    Ctrl, Alt, Mayús y Windows se quedan pulsados hasta la siguiente tecla (o clic); otro toque los quita, y
//    Windows tocada dos veces es la tecla de Windows sola (abre el menú Inicio).
//  - Ratón: la bola con aceleración; el clic (mantenerlo pulsado mientras se gira = arrastrar); «Clic derecho» (el
//    siguiente clic es derecho) y «Desplazar» (la bola mueve la página: rueda y a los lados).
//  - Soltar todo: nada se queda pulsado en el ordenador (al salir, al bloquear, al quitar el cable o si falla algo).
// Aquí sí se pulsa Intro (si lo pulsa quien usa el T-Deck): el envío «libre» de usb_hid_esp.cpp, que solo funciona
// con la pantalla de «Teclado y ratón» abierta. Escribir contraseñas y los .txt siguen con sus reglas (teclado_usb.h).
#pragma once
#include <stdint.h>
#include "teclado_usb.h"

// Modificadores del informe HID (su primer byte; HIDM_MAYUS y HIDM_ALTGR están en teclado_usb.h).
#define HIDM_CTRL 0x01   // Ctrl izquierda
#define HIDM_ALT  0x04   // Alt izquierda
#define HIDM_WIN  0x08   // tecla de Windows (GUI) izquierda
// Botones del ratón.
#define HIDB_IZQ 0x01
#define HIDB_DER 0x02

// --- El «ordenador» --------------------------------------------------------------------------------------
struct SalidaHid {
    void *ctx;
    bool (*conectado)(void *ctx);                           // enchufado, reconocido y no dormido
    bool (*teclado)(void *ctx, uint8_t mod, uint8_t tecla); // un informe de teclado (tecla 0 = ninguna)
    bool (*raton)(void *ctx, uint8_t botones, int8_t dx, int8_t dy, int8_t rueda, int8_t lado);
};

enum ModTr : uint8_t { TRM_CTRL = 0, TRM_ALT, TRM_MAYUS, TRM_WIN, TRM_N };

enum TeclaTr : uint8_t {
    TT_INTRO = 0, TT_BORRAR, TT_TAB, TT_ESC, TT_SUPR,
    TT_IZQ, TT_DER, TT_ARRIBA, TT_ABAJO,
    TT_INICIO, TT_FIN, TT_REPAG, TT_AVPAG,
    TT_F1, TT_F2, TT_F3, TT_F4, TT_F5, TT_F6, TT_F7, TT_F8, TT_F9, TT_F10, TT_F11, TT_F12,
    TT_N
};
uint8_t tr_codigo(TeclaTr t);   // su código de uso HID (0 si no existe)

enum ResTr : uint8_t {
    TR_OK = 0,
    TR_SIN_ORDENADOR,   // no hay ordenador (o está dormido): no se envía nada
    TR_NO_SALE,         // el carácter no existe en la distribución elegida: no se envía nada
    TR_FALLO,           // el ordenador dejó de recoger los informes (se intenta soltar todo)
};

struct TecladoRaton {
    DistUsb dist = DIST_ES;
    uint8_t vel = 1;          // velocidad de la bola: 0 lenta, 1 normal, 2 rápida (la de Accesibilidad)
    uint8_t mods = 0;         // modificadores de una vez (bits de 1 << ModTr)
    bool clic_derecho = false;// el siguiente clic es derecho
    bool desplazar = false;   // la bola mueve la página
    uint8_t botones = 0;      // botones del ratón pulsados ahora en el ordenador
    uint8_t mods_clic = 0;    // modificadores de teclado pulsados mientras dura un clic (Ctrl+clic…)
    int16_t resto_v = 0, resto_h = 0;   // pulsos de la bola que aún no llegan a un paso de la rueda
};

void tr_reiniciar(TecladoRaton &t, DistUsb d, uint8_t vel);   // todo suelto y apagado
// Los modificadores de una vez, como HID (Ctrl → HIDM_CTRL…).
uint8_t tr_mods_hid(const TecladoRaton &t);
bool tr_mod_activo(const TecladoRaton &t, ModTr m);
// Tocar un modificador en la pantalla: lo pone (para la siguiente tecla) o lo quita. Windows puesta y tocada otra
// vez = la tecla de Windows sola (y se quita).
ResTr tr_tocar_mod(TecladoRaton &t, ModTr m, const SalidaHid &s);
// Un carácter (código Unicode) con la distribución elegida y los modificadores de una vez (que se gastan).
ResTr tr_caracter(TecladoRaton &t, uint32_t cp, const SalidaHid &s);
// Una tecla especial con los modificadores de una vez (que se gastan).
ResTr tr_especial(TecladoRaton &t, TeclaTr k, const SalidaHid &s);
// La bola: pulsos desde la última vez (dx > 0 = a la derecha; dy > 0 = hacia abajo). Mueve el ratón, o la página
// con «Desplazar».
ResTr tr_mover(TecladoRaton &t, int32_t dx, int32_t dy, const SalidaHid &s);
// El botón de la bola: pulsado (abajo = true) o suelto. Con «Clic derecho», ese clic es derecho (y se quita al
// soltar). Con modificadores de una vez, se mantienen pulsados durante el clic (Ctrl+clic) y se gastan.
ResTr tr_boton(TecladoRaton &t, bool abajo, const SalidaHid &s);
void tr_poner_clic_derecho(TecladoRaton &t, bool si);
void tr_poner_desplazar(TecladoRaton &t, bool si);
// Suelta todas las teclas y botones del ordenador (si está) y quita los modificadores, «Clic derecho» y lo
// pendiente. «Desplazar» se queda como estaba (es un modo de la pantalla).
void tr_soltar_todo(TecladoRaton &t, const SalidaHid &s);
// Píxeles que se mueve el ratón con 'pulsos' de la bola en una lectura (con el signo), según la velocidad: con
// aceleración (más rápido, más lejos por pulso). Puede pasar de 127: tr_mover lo parte en varios informes.
int32_t tr_pixeles(int32_t pulsos, uint8_t vel);
// Pulsos de la bola por cada paso de la rueda, según la velocidad.
int32_t tr_pulsos_rueda(uint8_t vel);
