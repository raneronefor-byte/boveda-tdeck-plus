// mentira_hid.h — Un «ordenador de mentira» para las pruebas de «Teclado y ratón» (V6): apunta los informes de
// teclado y de ratón que le llegan, sin escribir nada en un ordenador de verdad. Va en la PSRAM (mem_reservar).
// Lo usan las pruebas de la lógica (autoprueba_tr.cpp, también en la Raspberry Pi) y las de la pantalla
// (ui_teclado_raton.cpp).
#pragma once
#include <stdint.h>
#include "teclado_raton.h"

struct InformeHid {
    uint8_t raton;              // 0 = teclado, 1 = ratón
    uint8_t mod, tecla;         // teclado
    uint8_t botones;            // ratón
    int8_t dx, dy, rueda, lado; // ratón
};

#define MH_MAX 600
struct MentiraHid {
    bool conectado;
    uint32_t fallar_desde;      // desde este informe ya no los recoge (0 = siempre los recoge)
    uint32_t total;             // informes recibidos (también los que no caben en la lista)
    uint16_t n;                 // apuntados
    InformeHid inf[MH_MAX];
};

MentiraHid *mh_nueva();             // conectado y a cero (si ya había uno, se reutiliza)
void mh_soltar();                   // lo borra y lo suelta
MentiraHid *mh();                   // el de ahora (o nullptr)
const SalidaHid &mh_salida();       // para tr_* (habla con el de ahora)
void mh_vaciar();                   // olvida lo apuntado (sigue conectado como estaba)
// Teclas pulsadas (informes de teclado con tecla, cada una una vez aunque se repita el informe) desde 'desde'.
uint16_t mh_pulsadas(TeclaUsb *out, uint16_t max, uint16_t desde = 0);
// El último informe de teclado y el último de ratón (false si no hubo).
bool mh_ultimo_teclado(InformeHid *out);
bool mh_ultimo_raton(InformeHid *out);
// ¿Queda algo pulsado? (el último de teclado con algo, o el último de ratón con algún botón)
bool mh_algo_pulsado();
