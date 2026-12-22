// teclado.h — Lógica del teclado del T-Deck, sin Arduino ni LVGL:
// mapa de la matriz, ñ y tildes, teclas persistentes, pulsación larga,
// tecla muerta $ y filtro de repeticiones. entrada.cpp le pasa lo que lee por
// I2C y el tiempo; así se puede probar en la Raspberry Pi
// (pruebas/prueba_teclado.sh) con pulsaciones simuladas.
#pragma once
#include <stdint.h>
#include "ajustes.h"

#define KB_COLS  5
#define KB_FILAS 7

// Teclas lógicas especiales: mismos valores que LV_KEY_* de LVGL
// (entrada.cpp lo comprueba al compilar).
enum : uint32_t {
    TK_BORRAR = 8,       // LV_KEY_BACKSPACE
    TK_SIGUIENTE = 9,    // LV_KEY_NEXT
    TK_INTRO = 10,       // LV_KEY_ENTER
    TK_ANTERIOR = 11,    // LV_KEY_PREV
    TK_SALIR = 27,       // LV_KEY_ESC
};

// Resultados que no son teclas, solo avisos para el diagnóstico.
#define RES_ESPECIAL      0xFFFFFF00u
#define RES_MOD_UNA_VEZ   0xFFFFFF01u    // modificador activado para la siguiente tecla
#define RES_MOD_FIJO      0xFFFFFF02u    // modificador fijado (doble toque)
#define RES_MOD_LIBRE     0xFFFFFF03u    // modificador desactivado
#define RES_IGNORADA      0xFFFFFF04u    // tecla repetida demasiado rápido
#define RES_LUZ           0xFFFFFF05u    // luz del teclado encendida/apagada
#define RES_MICRO         0xFFFFFF06u    // tecla del micrófono (sin Sym): la Grabadora (0.7.8) empieza o para
#define RES_TECLA_MUERTA  0xFFFFFFFFu    // se pulsó $ y falta la letra

enum Modificador : uint8_t { MOD_MAYUS = 0, MOD_ALT, MOD_SYM, MOD_N };
enum EstadoMod : uint8_t {
    MOD_LIBRE = 0,   // solo actúa mientras se mantiene pulsado
    MOD_UNA_VEZ,     // tocado: vale para la siguiente tecla
    MOD_FIJO,        // doble toque: vale hasta que se vuelva a tocar (Mayús = Bloq Mayús)
};

// Lo que produce la lógica.
struct SalidaTeclado {
    void (*tecla)(uint32_t k);   // tecla para LVGL: código Unicode o TK_*
    void (*evento)(uint8_t origen, uint8_t col, uint8_t fila, uint8_t mods, uint8_t byte, uint32_t res);
    void (*luz)();               // alternar la luz del teclado
};

void teclado_reiniciar();   // estado inicial (al detectar el teclado)

// Modo raw: estado de la matriz (bit fila de cada columna). Llamar en CADA lectura,
// aunque no cambie (así se detecta la pulsación larga).
void teclado_raw(const uint8_t ahora[KB_COLS], uint32_t t_ms, const ConfigAcc &acc, const SalidaTeclado &s);

// Modo tecla (firmware antiguo del teclado): un byte por pulsación.
void teclado_byte(uint8_t b, uint32_t t_ms, const ConfigAcc &acc, const SalidaTeclado &s);

EstadoMod teclado_estado_mod(Modificador m);
void teclado_set_estado_mod(Modificador m, EstadoMod e);
// Tocar en la pantalla el aviso de un modificador: el de una vez («Sym»,
// «Mayús», «Alt») se queda fijo («SYM FIJO», «BLOQ MAYÚS», «ALT FIJO»), y tocar el fijo lo quita.
void teclado_aviso_tocado(Modificador m);
bool teclado_muerta_pendiente();
uint32_t teclado_componer(uint32_t c);                        // ñ, tildes, ü, ¿, ¡ (0 si no hay)
const char *teclado_nombre(uint8_t col, uint8_t fila);        // nombre de una tecla de la matriz
bool teclado_posicion(char letra, uint8_t *col, uint8_t *fila);  // dónde está una letra (pruebas)

// --- Gestos con el dedo en la pantalla táctil (entrada.cpp los usa; probados en la Pi) ---------------------------
// dx, dy: lo que se ha movido el dedo desde que tocó (píxeles; dy > 0 = hacia abajo). y0: dónde tocó.
// zona_teclado: dónde empieza el teclado en pantalla (0 = cerrado).
enum Gesto : uint8_t {
    GESTO_NADA = 0,
    GESTO_ATRAS,           // de izquierda a derecha
    GESTO_BAJAR_TECLADO,   // hacia abajo, empezando sobre el teclado en pantalla: lo cierra
};
// Mientras el dedo se mueve: ¿ya es un gesto? (Entonces deja de ser una pulsación: no pulsa lo de debajo.)
Gesto gesto_en_curso(int dx, int dy, int y0, int zona_teclado);
// Al levantar el dedo: ¿el gesto llegó lo bastante lejos para contar?
bool gesto_completo(Gesto g, int dx, int dy);

// --- Atajo del micrófono: dos pulsaciones seguidas (entrada.cpp lo usa; probado en la Pi) -------------------------
// Menos de MIC_DOBLE_MS entre las dos. La segunda de una pareja nunca cuenta como pulsación sola; una tercera empieza
// otra pareja. 'tragada': esa pulsación solo encendió la luz (grabando con la luz apagada).
#define MIC_DOBLE_MS 500u
struct MicDoble {
    uint16_t t;         // cuándo fue la primera de una pareja (los 16 bits bajos de los ms; basta para 0,5 s)
    uint8_t dobles;     // parejas sin recoger
    uint8_t trag;       // bit 0: la primera de la pareja que espera se tragó; bit 1: la de la última pareja;
                        // bit 2: hay una primera esperando
};
// Una pulsación. true si cuenta como pulsación sola (la primera de una pareja posible y no tragada).
bool mic_doble_pulsar(MicDoble &m, uint32_t ahora, bool tragada);
// Las parejas desde la última vez (y se ponen a 0); 'primera_tragada' de la última.
uint8_t mic_doble_tomar(MicDoble &m, bool *primera_tragada);
