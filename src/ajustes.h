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

// Zona horaria POSIX (por defecto Europe/Madrid). Fase 6: se elige en Configuración → Hora.
const char *ajustes_zona_horaria();
bool ajustes_set_zona_horaria(const char *posix);   // false si no cabe o no se guarda

// Origen de la hora (Fase 6): 0 GPS (por defecto), 1 NTP, 2 Manual (net.h: OrigenHora).
uint8_t ajustes_origen_hora();
bool ajustes_set_origen_hora(uint8_t o);
