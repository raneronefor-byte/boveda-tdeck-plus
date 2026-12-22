// ajustes.h — Ajustes NO sensibles guardados en la NVS.
// La NVS es la de M5Launcher (compartida): se usa SOLO el namespace propio
// "boveda" y nunca se borra la NVS entera.
// Aquí no va nada secreto (eso irá cifrado en la SD).
#pragma once
#include <stdint.h>

enum ModoBola : uint8_t {
    BOLA_RATON = 0,        // flechita en pantalla, clic = pulsar
    BOLA_NAVEGACION = 1,   // mueve el foco y hace scroll, clic = aceptar
};

// Accesibilidad. Valores por defecto en ajustes.cpp.
struct ConfigAcc {
    uint8_t version;          // formato guardado en la NVS
    uint8_t persistentes;     // Mayús/Alt/Sym: toque = una vez, doble toque = fijas
    uint8_t pulsacion_larga;  // n a e i o u ? ! mantenidas -> ñ á é í ó ú ¿ ¡
    uint8_t teclado_pantalla; // icono del teclado en pantalla en cada campo (antes, botón «Ñ á»)
    uint8_t atras_grande;     // botón "Atrás" grande en la cabecera
    uint8_t ojo;              // botón de ojo en los campos de contraseña
    uint8_t letra_grande;     // tamaño de letra: 0 normal, 1 grande
    uint8_t vel_bola;         // 0 lenta, 1 normal, 2 rápida
    uint16_t larga_ms;        // tiempo de pulsación larga
    uint16_t rebote_ms;       // ignorar la misma tecla repetida antes de este tiempo (0 = no)
};

void ajustes_cargar();

ModoBola ajustes_modo_bola();
void ajustes_set_modo_bola(ModoBola m);

const ConfigAcc &ajustes_acc();
void ajustes_set_acc(const ConfigAcc &c);
// Desplazar en los bordes con la flecha de la bola (6.9). Clave "bord" (1 = encendido, por defecto).
bool ajustes_borde();
void ajustes_set_borde(bool si);

// Zona horaria POSIX (por defecto Europe/Madrid). Fase 6: se elige en Configuración → Hora.
const char *ajustes_zona_horaria();
bool ajustes_set_zona_horaria(const char *posix);   // false si no cabe o no se guarda

// Origen de la hora (Fase 6): 0 GPS (por defecto), 1 NTP, 2 Manual (net.h: OrigenHora).
uint8_t ajustes_origen_hora();
bool ajustes_set_origen_hora(uint8_t o);

// Pareja de micrófonos de la Grabadora (v0.7.10; grabadora.h, MicRuta): 0 = 1-2 (por defecto), 1 = 3-4. La cambia
// sola la Grabadora (o Diagnóstico) si por la elegida no llega nada. Clave "mic".
uint8_t ajustes_micro();
bool ajustes_set_micro(uint8_t ruta);

// Zumbido de la Grabadora (v0.7.11; grabadora.h, ZUM_MAX = 2): las frecuencias (Hz; 0 = ninguna) de los tonos fijos
// que la Grabadora quita con un filtro de muesca. Las mide y las guarda Diagnóstico («Micrófono: zumbido…»). No es
// sensible. Clave "zum".
void ajustes_zumbido(uint16_t hz[2]);
bool ajustes_set_zumbido(const uint16_t hz[2]);

// Idioma (V4; idioma.h). Clave "idioma". Sin elegir (no hay clave), la Bóveda va en español: la primera vez que
// arranca sin bóveda lo pregunta (y después, el teclado del ordenador); con una bóveda ya hecha se queda en español
// sin preguntar (ui_auth.cpp). Se cambia en Configuración → Idioma. No es sensible.
enum AjusteIdioma : uint8_t {
    AJ_IDIOMA_SIN_ELEGIR = 0,
    AJ_IDIOMA_ES = 1,
    AJ_IDIOMA_EN = 2,
};
// Lee solo el idioma: lo primero del arranque (main.cpp), para que la pantalla de arranque ya salga en su idioma.
// (ajustes_cargar() lo vuelve a leer con lo demás.)
void ajustes_cargar_idioma();
AjusteIdioma ajustes_idioma();
bool ajustes_set_idioma(AjusteIdioma idioma);   // false si no se guarda

// Teclado USB (V3): distribución (teclado_usb.h: 0 español, 1 inglés EE. UU.; la misma que tenga el
// ordenador), velocidad (0 normal, 1 lenta) y ritmo natural (V4; encendido por defecto). No es sensible.
// Clave "usb": bit 0 = distribución, bit 1 = lenta, bit 2 = SIN ritmo natural (así, quien ya tenía la clave de
// la V3 lo tiene encendido).
uint8_t ajustes_usb_dist();
uint8_t ajustes_usb_vel();
bool ajustes_usb_natural();
bool ajustes_set_usb(uint8_t dist, uint8_t vel, bool natural);

// (V8, 5.9) Copia de la clave pública X25519 de las grabaciones: se apunta al entrar con la contraseña (ya comprobada
// con la firma de la cabecera). La grabación rápida, sin contraseña, solo graba si la de la microSD coincide con
// esta. No es secreta. Clave "xpub". Se lee de la NVS cada vez (no se guarda en la RAM).
bool ajustes_xpub(uint8_t pub[32]);              // false si no hay ninguna apuntada
bool ajustes_set_xpub(const uint8_t pub[32]);    // (no escribe si ya es la misma)
