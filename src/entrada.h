// entrada.h — Teclado (I2C 0x55), trackball y pantalla táctil (GT911) para LVGL.
//
// Teclado: NO se reprograma su microcontrolador. Se intenta el modo raw (0x03):
//   - raw:            Alt+n = ñ, Alt+vocal = vocal con tilde, Alt+C = Salir.
//   - tecla muerta:   $ y luego n = ñ, $ + vocal = tilde, $ + $ = $.
//   Extras en ambos modos: y -> ü, ? -> ¿, ! -> ¡.
//   La lógica de las teclas está en teclado.cpp (probada en la Pi).
//   Las letras se entregan a LVGL como bytes UTF-8 (utf8_empaquetar_lvgl) y,
//   antes de cada tecla, el texto del campo se comprueba y se repara si no fuese
//   UTF-8 válido: así Retroceso siempre borra el carácter entero y nunca cuelga.
// Accesibilidad (las dos primeras solo con modo raw):
//   - teclas persistentes: Mayús, Alt y Sym se tocan y se sueltan y valen para la
//     siguiente tecla; doble toque = fijas (Mayús fija = Bloq Mayús);
//   - pulsación larga: n a e i o u ? ! mantenidas -> ñ á é í ó ú ¿ ¡;
//   - ignorar la misma tecla repetida muy rápido (no afecta a los modificadores).
// Trackball: modo ratón (flechita con aceleración) o modo navegación (mueve el foco).
//   Pulsación larga = volver al menú principal. Velocidad configurable.
// Táctil: deslizar de izquierda a derecha = Atrás; hacia abajo sobre el teclado en pantalla = cerrarlo
//   (gesto_en_curso/gesto_completo, en teclado.cpp: probados en la Pi).
#pragma once
#include <lvgl.h>
#include "ajustes.h"
#include "teclado.h"

// Campo de solo lectura (V3: la contraseña pendiente y las antiguas, ui.cpp: campo_solo_lectura): para el teclado
// no es un campo de texto (W/S pasan al siguiente, Retroceso es Atrás) y LVGL no deja cambiarlo.
#define FLAG_SOLO_LEER LV_OBJ_FLAG_USER_4
// Campo de contraseña (lo pone tp_preparar_campo): el teclado en pantalla va sin «burbuja», y deslizar empezando
// en él no es Atrás (así se puede arrastrar el texto sin salir de la pantalla).
#define FLAG_CONTRASENA LV_OBJ_FLAG_USER_2

enum Accion : uint8_t {
    ACC_NINGUNA = 0,
    ACC_ATRAS,      // swipe a la derecha, Retroceso con el campo vacío o fuera de un campo
    ACC_SALIR,      // Alt+C: cerrar la pantalla actual y volver al menú
    ACC_INICIO,     // pulsación larga del trackball: menú principal
    ACC_BAJAR_TECLADO,   // deslizar hacia abajo sobre el teclado en pantalla: cerrarlo
};

enum ModoTeclado : uint8_t {
    TEC_NO_DETECTADO = 0,
    TEC_DETECTANDO,       // pendiente de la primera tecla para saber si hay modo raw
    TEC_RAW,              // Alt+n = ñ
    TEC_TECLA_MUERTA,     // $ + n = ñ
};

void entrada_iniciar();                  // tras lv_init() y registrar la pantalla
void entrada_set_grupo(lv_group_t *g);   // grupo de foco de la pantalla activa
lv_group_t *entrada_grupo();             // el grupo de foco actual (p. ej. el de un diálogo)
void entrada_set_modo_bola(ModoBola m);
Accion entrada_tomar_accion();           // acción pendiente (se consume)
uint32_t entrada_ultima_actividad();
// Transferir (Fase 7, 7.6): lo que se hace desde el navegador cuenta como uso del T-Deck (bloqueo automático).
void entrada_marcar_actividad();     // millis() de la última tecla, toque o movimiento
uint32_t entrada_ultima_tecla();         // millis() de la última tecla del teclado físico (sin modificadores)

ModoTeclado entrada_modo_teclado();
bool entrada_tactil_ok();
bool entrada_tecla_muerta_pendiente();   // se pulsó $ y espera la siguiente letra

EstadoMod entrada_estado_mod(Modificador m);
void entrada_set_estado_mod(Modificador m, EstadoMod e);   // p. ej. Bloq Mayús desde el teclado en pantalla
void entrada_aviso_tocado(Modificador m);   // tocar su aviso: de una vez → fijo; fijo → nada (teclado.h)

// Teclado en pantalla (ui_teclado_pantalla.cpp): dónde empieza (0 = cerrado), para el gesto de cerrarlo.
void entrada_set_zona_teclado(int16_t y);
// El último toque nuevo (dedo o clic de la flechita): dónde y cuándo empezó. Se consume al leerlo.
bool entrada_tomar_toque(lv_point_t *p, uint32_t *ms);

// Repara el texto de un campo si no fuese UTF-8 válido (antes de insertar o borrar).
void entrada_texto_seguro(lv_obj_t *ta);

// Luz del teclado (comando 0x01), para la linterna de las Utilidades.
bool entrada_luz_teclado(bool encendida);
bool entrada_luz_teclado_encendida();

// --- Diagnóstico de teclado -------------------------------------------------
// En modo captura, las teclas NO actúan (solo Alt+C, que sale): se guardan como
// eventos para enseñarlos en pantalla. Solo se activa en la pantalla de prueba
// y no se guarda nada en ningún otro sitio. (Códigos RES_* en teclado.h.)
struct EventoTecla {
    uint8_t origen;      // 0 = matriz (modo raw), 1 = byte (modo tecla)
    uint8_t col, fila;   // posición en la matriz (modo raw)
    uint8_t mods;        // bit0 Sym, bit1 Alt, bit2 Mayús (modo raw, efectivos)
    uint8_t byte;        // byte recibido (modo tecla)
    uint32_t resultado;  // código Unicode, LV_KEY_*, 0 = nada, RES_*
};

void entrada_set_captura(bool activa);
bool entrada_tomar_evento(EventoTecla *e);
// Tecla del micrófono (modo raw; sin Sym): cuántas veces se pulsó desde la última llamada (y se ponen a 0).
// La recoge la Grabadora en su pantalla (empieza y para); en las demás se descarta.
uint8_t entrada_tomar_micro();
void entrada_simular_micro();   // lo mismo que pulsarla (las pruebas)
// Dos pulsaciones seguidas de la tecla del micrófono (el atajo para grabar): cuántas parejas desde la última llamada
// (y se ponen a 0) y si la primera de la última solo encendió la luz. Una pareja no cuenta en entrada_tomar_micro()
// su segunda pulsación.
uint8_t entrada_tomar_micro_doble(bool *primera_tragada);
void entrada_prueba_borde(bool si);   // (las pruebas) true: la flecha no desplaza en los bordes mientras tanto
void entrada_simular_micro_tecla(uint32_t ahora);   // (las pruebas) una pulsación de verdad, en el momento 'ahora'
// Las pruebas: una tecla del teclado físico (ya traducida por teclado.cpp: LV_KEY_BACKSPACE, 'w'…) por el mismo
// camino que las de verdad, con el foco de ahora. Devuelve la que recibiría LVGL (0 si se volvió una acción, como
// Atrás o Salir: entonces está en entrada_tomar_accion()).
uint32_t entrada_prueba_tecla(uint32_t k);
void entrada_ultima_lectura_i2c(uint8_t bytes[5], uint8_t *n);   // última respuesta del teclado

// --- «Teclado y ratón» (V6): el teclado y la bola, para el ordenador ---------------------------------------------
// Encendido: las teclas (ya traducidas por teclado.cpp: letras, ñ, tildes, Intro, Retroceso) van a una cola propia
// en vez de a LVGL; Alt+C sigue siendo Salir; Alt+W/S no hacen nada. La bola se lee en crudo (sin flechita, sin
// clic ni pulsación larga del T-Deck) y deslizar el dedo no es Atrás. Apagado: todo como siempre.
void entrada_set_hid(bool si);
bool entrada_hid();
uint32_t entrada_hid_tomar_tecla();   // la siguiente tecla para el ordenador (0 = ninguna)
// La bola: pulsos desde la última vez (dx > 0 = derecha; dy > 0 = abajo) y si el botón está pulsado ahora.
void entrada_hid_bola(int32_t *dx, int32_t *dy, bool *abajo);
// Las pruebas: una tecla por el mismo camino (con el modo encendido, a la cola), la bola de mentira (boton: -1 la de
// verdad, 0 suelta, 1 pulsada) y si deslizar sería Atrás.
uint32_t entrada_prueba_tecla_hid(uint32_t k);
void entrada_prueba_bola(int32_t dx, int32_t dy, int8_t boton);
bool entrada_prueba_gesto_atras_hid();
const char *entrada_nombre_tecla(uint8_t col, uint8_t fila);    // nombre de una tecla de la matriz

// (V8, 5.9) La luz de la pantalla se apaga a los 30 s mientras se graba. La primera tecla, toque o movimiento de la
// bola solo la vuelve a encender (no hace nada más). Lo lleva ui_grabadora.cpp (el estado, en la PSRAM).
//  - LUZ_TECLA y LUZ_MOVER: true si la luz estaba apagada (ya encendida): esa entrada se traga.
//  - LUZ_TOQUE y LUZ_BOTON ('pulsado' = el dedo o el botón abajo): se traga desde que se pulsa hasta que se suelta.
enum FuenteLuz : uint8_t { LUZ_TECLA = 0, LUZ_MOVER, LUZ_TOQUE, LUZ_BOTON };
bool luz_tragar(FuenteLuz f, bool pulsado);
