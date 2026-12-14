// teclado_usb.h — Escribir por USB como un teclado (V3 = v0.7.12).
// Sin Arduino ni LVGL: se prueba en la Raspberry Pi (pruebas/prueba_teclado_usb.sh).
//  - Tablas de las dos distribuciones (español de España e inglés EE. UU.): de cada carácter, la tecla (código de
//    uso HID, tabla 10 de «HID Usage Tables») y los modificadores que hay que pulsar con ella.
//  - El escritor: cuenta atrás, quitar el Bloq Mayús del ordenador si estaba puesto, escribir y volver a ponerlo.
//    Nunca pulsa Intro; el Tab solo va donde lo pide quien escribe (entre el usuario y la contraseña).
//  - Habla con el «ordenador» a través de SalidaUsb: en el T-Deck, el teclado USB de verdad (usb_hid_esp.cpp); en
//    la Pi y en Diagnóstico, un ordenador de mentira (las pruebas nunca escriben en un ordenador de verdad).
// Lo que se va a escribir (las teclas de una contraseña) va en la PSRAM (memoria.h) y se borra al acabar, al
// cancelar o al fallar.
#pragma once
#include <stddef.h>
#include <stdint.h>

enum DistUsb : uint8_t { DIST_ES = 0, DIST_US = 1 };      // español (España) / inglés (EE. UU.)
enum VelUsb : uint8_t { VEL_NORMAL = 0, VEL_LENTA = 1 };

// Modificadores del informe HID (su primer byte).
#define HIDM_MAYUS 0x02   // Mayús izquierda
#define HIDM_ALTGR 0x40   // Alt derecha (AltGr)
// Teclas (códigos de uso HID) que se nombran aparte.
#define HIDT_TAB     0x2B
#define HIDT_ESPACIO 0x2C
#define HIDT_BLOQ    0x39   // Bloq Mayús
#define HIDT_INTRO   0x28   // NUNCA se pulsa
#define HIDT_INTRO_N 0x58   // Intro del teclado numérico: NUNCA se pulsa

struct TeclaUsb {
    uint8_t mod, tecla;
};

enum ResCar : uint8_t {
    CAR_OK = 0,   // sale igual en Windows, en Linux (la Raspberry) y en Android
    CAR_DUDOSO,   // en alguno de los tres puede salir otro carácter o un espacio de más (se avisa antes)
    CAR_NO,       // no se puede escribir con esta distribución, o es un control (Intro, Tab…): no se escribe
};

// Texto fijo de Configuración → «Teclado USB» → «Escribir un texto de prueba» (nunca datos de la bóveda), para la
// distribución 'd' y en el idioma elegido: «Prueba de la Bóveda: ñ Ñ á…» · «Bóveda test: ñ Ñ á…» (con la de
// inglés EE. UU., solo ASCII: «Boveda»). Sin signos dudosos: salen exactos en Windows, en Linux y en Android
// (pruebas/prueba_teclado_usb.sh lo comprueba en los dos idiomas).
const char *tu_texto_prueba(DistUsb d);

// Teclas de un carácter (código Unicode) con la distribución 'd': 1 o 2 (tecla muerta + espacio, o + letra).
// 'sig' = el carácter que va detrás (0 = el final; '\t' = el Tab entre usuario y contraseña): decide la «~» en
// español. Con CAR_NO, *n = 0.
ResCar tu_teclas(uint32_t cp, uint32_t sig, DistUsb d, TeclaUsb out[2], uint8_t *n);

// --- El plan: las teclas de lo que se va a escribir ------------------------------------------------------
#define TU_MAX_CAR 300   // caracteres como mucho (un usuario de 120 + Tab + una contraseña de 120, con margen)
struct PlanUsb {
    TeclaUsb *teclas = nullptr;   // en la PSRAM (mem_reservar): se borra al soltarlo
    uint16_t n = 0;               // teclas
    uint16_t caracteres = 0;      // (sin el Tab)
    uint16_t dudosos = 0;         // caracteres CAR_DUDOSO (se avisa antes de escribir)
    uint16_t imposibles = 0;      // caracteres CAR_NO: si hay alguno, no se escribe nada
};
// 'a' y, con 'tab', un Tab y 'b' (usuario + Tab + contraseña; nueva + Tab + nueva). false si no hay memoria,
// si no hay nada que escribir o si pasa de TU_MAX_CAR. Con 'imposibles' > 0 el plan se hace igual (para decir
// por qué), pero tu_empezar no lo acepta.
bool tu_planear(PlanUsb &p, const char *a, const char *b, bool tab, DistUsb d);
void tu_soltar_plan(PlanUsb &p);   // lo borra de la RAM y lo suelta

// --- El «ordenador» ----------------------------------------------------------------------------------------
struct SalidaUsb {
    void *ctx;
    bool (*conectado)(void *ctx);                           // enchufado, reconocido y no dormido
    bool (*enviar)(void *ctx, uint8_t mod, uint8_t tecla);  // un informe (tecla 0 = ninguna); false si falló
    int8_t (*bloq_mayus)(void *ctx);                        // su luz: 1 puesto, 0 quitado, -1 no se sabe
    void (*esperar)(void *ctx, uint32_t ms);                // pausa corta (entre pulsar y soltar)
    uint32_t (*ms)(void *ctx);                              // reloj (millis), para la pausa entre teclas
};

// --- El escritor -----------------------------------------------------------------------------------------
enum EstadoEsc : uint8_t {
    ESC_PARADO = 0,
    ESC_CUENTA,        // cuenta atrás (para poner el cursor en el campo del ordenador)
    ESC_BLOQ_QUITAR,   // se pulsó Bloq Mayús: se espera a que su luz se apague
    ESC_ESCRIBIENDO,
    ESC_BLOQ_PONER,    // se vuelve a poner el Bloq Mayús que tenía el ordenador
    // Finales (el plan ya está borrado):
    ESC_HECHO,
    ESC_CANCELADO,     // una tecla, la bola, un toque o el bloqueo
    ESC_DESCONECTADO,  // se quitó el cable (o el ordenador se durmió)
    ESC_FALLO_ENVIO,   // el ordenador dejó de recoger las teclas
    ESC_FALLO_BLOQ,    // no se pudo quitar el Bloq Mayús del ordenador (no se ha escrito nada)
};
#define TU_CUENTA_MS 3000   // la cuenta atrás: 3 s

// (Los campos van ordenados por tamaño: así el ritmo natural y el generador caben en los mismos 32 bytes de
// antes en el T-Deck, y la RAM interna no crece.)
struct EscritorUsb {
    EstadoEsc estado = ESC_PARADO;
    VelUsb vel = VEL_NORMAL;
    bool bloq_quitado = false;   // se quitó el Bloq Mayús del ordenador: al acabar se vuelve a poner
    bool natural = false;        // ritmo natural: la pausa entre teclas cambia al azar (ver tu_empezar)
    uint16_t i = 0;              // siguiente tecla del plan
    uint16_t escritas = 0;       // teclas ya pulsadas (para decir si se escribió algo antes de parar)
    uint32_t t0 = 0;             // empezó la cuenta atrás / se pulsó Bloq Mayús
    uint32_t t_sig = 0;          // cuándo toca la siguiente tecla
    uint32_t azar = 0;           // el generador del ritmo natural (xorshift32; no es un secreto)
    PlanUsb plan;
};
inline bool tu_activo(const EscritorUsb &e) { return e.estado >= ESC_CUENTA && e.estado <= ESC_BLOQ_PONER; }

// Empieza la cuenta atrás con el plan (se queda con él: 'p' queda vacío). false (y lo borra) si tiene
// caracteres imposibles, está vacío o ya se estaba escribiendo. Con 'natural' (ritmo natural), la pausa entre
// una tecla y la siguiente va al azar de tu_pausa_entre() al doble, como cuando escribe una persona; el
// generador se siembra aquí con el TRNG (o, si no responde, con el reloj).
bool tu_empezar(EscritorUsb &e, PlanUsb &p, VelUsb v, bool natural, uint32_t ahora);
// Un paso: llamar a menudo (en cada vuelta del bucle). Devuelve el estado.
EstadoEsc tu_paso(EscritorUsb &e, const SalidaUsb &s, uint32_t ahora);
// Parar ya: suelta todas las teclas, vuelve a poner el Bloq Mayús si se quitó y borra el plan.
void tu_cancelar(EscritorUsb &e, const SalidaUsb &s, EstadoEsc motivo = ESC_CANCELADO);
// Segundos que quedan de la cuenta atrás (3, 2, 1; 0 si ya no está en la cuenta).
uint8_t tu_segundos(const EscritorUsb &e, uint32_t ahora);
// Pausas (ms): entre pulsar y soltar una tecla, y entre una tecla y la siguiente (sin ritmo natural; con él, de
// esta al doble).
uint32_t tu_pausa_tecla(VelUsb v);
uint32_t tu_pausa_entre(VelUsb v);
