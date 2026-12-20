// autoprueba.h — Pruebas de la Fase 2 que se ven en Configuración → Diagnóstico
// (y que la Raspberry Pi ejecuta igual con pruebas/prueba_cripto.sh):
//   - Cifrado: vectores de respuesta conocida (NIST para AES-256-GCM, RFC 7914 §11
//     para PBKDF2, RFC 5869 para HKDF, FIPS 180-2 y RFC 4231) y el TRNG (FIPS 140-2).
//   - PBKDF2: velocidad de este equipo y N para ~2,5 s.
//   - Bóveda de prueba en la SD con datos FALSOS: cabecera, contraseña, coacción,
//     recuperación, copias, escritura atómica, cortes de luz y destrucción. Todo en
//     /carpeta_segura/prueba_diag/, que se borra al terminar.
// Nada de esto se escribe en Serial ni muestra claves: solo "bien" o "mal".
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "textos.h"

enum : uint8_t {
    PR_LENTA = 1,     // tarda (PBKDF2): en el T-Deck va en la tarea de fondo
    PR_CRITICA = 2,   // si falla, las siguientes no tienen sentido (se omiten)
    PR_SIEMPRE = 4,   // se hace aunque se omitan las demás (limpieza)
};

struct Prueba {
    IdTexto nombre;   // en traducciones/textos.txt; se lee con texto_de()
    uint8_t flags;
    bool (*fn)(char *detalle, size_t n);   // true = correcta; 'detalle' = texto corto opcional
};

extern const Prueba PRUEBAS_CIFRADO[];
extern const size_t N_PRUEBAS_CIFRADO;
extern const Prueba PRUEBAS_PBKDF2[];
extern const size_t N_PRUEBAS_PBKDF2;
extern const Prueba PRUEBAS_BOVEDA[];
extern const size_t N_PRUEBAS_BOVEDA;

#define DIR_PRUEBA_BOVEDA "/carpeta_segura/prueba_diag"
// (PBKDF2_OBJETIVO_MS, el tiempo de ~2,5 s, está en crypto.h: lo usa también el asistente.)

// Si la prueba de la bóveda se interrumpe (salir de la pantalla), borra su carpeta.
void autoprueba_boveda_limpiar();

// Pruebas de la memoria (v0.4.3, solo en el T-Deck: autoprueba_memoria.cpp): LVGL en la
// PSRAM, RAM interna libre para el cifrado y la causa del fallo de la v0.4.2 reproducida.
extern const Prueba PRUEBAS_MEMORIA[];
extern const size_t N_PRUEBAS_MEMORIA;
// Lo mínimo de RAM interna libre desde el arranque que dice algo: si la prueba «Sin RAM
// interna…» ya la llenó a propósito, lo que había justo antes de la primera vez.
uint32_t memoria_minima_real(bool *llenada_a_proposito);

// Pruebas de las Utilidades (Fase 5):
//  - los cálculos (autoprueba_util.cpp, sin Arduino: también en la Pi con prueba_utilidades.sh);
//  - lo del aparato y las pantallas (ui_util.cpp: bóveda de prueba aparte, altavoz, batería…).
extern const Prueba PRUEBAS_UTILIDADES[];
extern const size_t N_PRUEBAS_UTILIDADES;
extern const Prueba PRUEBAS_UTIL_EQUIPO[];
extern const size_t N_PRUEBAS_UTIL_EQUIPO;
void ui_util_prueba_limpiar();   // si se interrumpen a mitad (devuelve tus datos, como la Fase 4)

// Letras y símbolos de la pantalla (v0.5.1; autoprueba_fuentes.cpp): que todo
// texto y símbolo de la interfaz esté en su fuente (si no, LVGL pinta un rectángulo).
extern const Prueba PRUEBAS_FUENTES[];
extern const size_t N_PRUEBAS_FUENTES;

// Bus compartido pantalla/microSD (v0.5.2; autoprueba_pantalla.cpp): tras usar la microSD, el bus
// se prepara para la pantalla antes de elegirla (si no, el primer dibujo se perdía y quedaban restos
// de la pantalla anterior).
extern const Prueba PRUEBAS_PANTALLA[];
extern const size_t N_PRUEBAS_PANTALLA;

// Pruebas de la Fase 4 (Notas y Contraseñas): están en ui_bd.cpp porque usan sus pantallas
// (solo en el T-Deck). Van en DIR_PRUEBA_BOVEDA "/fase4", con otra clave; tus datos se
// apartan en la RAM y vuelven intactos.
extern const Prueba PRUEBAS_FASE4[];
extern const size_t N_PRUEBAS_FASE4;
// Devuelve tus datos (si estaban apartados) y borra la carpeta de prueba. Se puede llamar
// siempre: al terminar, al salir de la pantalla a mitad o antes de empezar otra vez.
void ui_bd_prueba_limpiar();

// Wi-Fi, hora y tiempo (Fase 6):
//  - lo que se calcula (autoprueba_net.cpp, sin Arduino: también en la Pi con prueba_red.sh);
//  - lo del aparato (autoprueba_red_equipo.cpp: Wi-Fi apagado, TRNG y Wi-Fi, HTTPS sin red, NVS, buscar
//    redes y, si hay una red guardada cerca, la hora y el tiempo de verdad).
extern const Prueba PRUEBAS_RED[];
extern const size_t N_PRUEBAS_RED;
extern const Prueba PRUEBAS_RED_EQUIPO[];
extern const size_t N_PRUEBAS_RED_EQUIPO;
void red_prueba_limpiar();   // si se interrumpen a mitad: lo preparado, fuera de la RAM, y el Wi-Fi para

// Transferir por la web (Fase 7):
//  - lo que se calcula (autoprueba_web.cpp, sin Arduino: también en la Pi con prueba_web.sh): claves al azar,
//    códigos QR, sesión, tiempos, la API de notas/contraseñas/archivos y el CSV de Google;
//  - lo del aparato (autoprueba_web_equipo.cpp): certificado, generador con la radio encendida, y Transferir
//    de verdad (punto de acceso + HTTPS) con un «navegador» dentro del propio T-Deck sobre la bóveda de prueba.
extern const Prueba PRUEBAS_WEB[];
extern const size_t N_PRUEBAS_WEB;
extern const Prueba PRUEBAS_WEB_EQUIPO[];
extern const size_t N_PRUEBAS_WEB_EQUIPO;
void web_prueba_limpiar();   // si se interrumpen a mitad: Transferir apagado y tus datos de vuelta

// Teclado en pantalla (autoprueba_tp.cpp): cada tecla escribe lo que enseña,
// Retroceso borra la letra entera, capas, cerrar sin perder lo escrito, sin burbuja en las contraseñas y todos
// los campos del programa con su icono. Con LVGL de verdad (también en la Pi: prueba_teclado_pantalla.sh).
extern const Prueba PRUEBAS_TP[];
extern const size_t N_PRUEBAS_TP;

// Grabadora de voz (0.7.8):
//  - lo que no necesita el micrófono (autoprueba_grab.cpp, sin Arduino: también en la Pi con prueba_grabadora.sh):
//    cifrado en flujo (7.3) con audio FALSO, corte de luz, borrado seguro, .wav, límites, mezcla, volumen y anillo;
//    desde la 0.7.10, también el filtro de 80 Hz, el nivel, la copia para escuchar y la microSD por trozos;
//  - lo del aparato (ui_grabadora.cpp): grabar con audio falso por el camino de verdad (tarea, anillo, cifrado y
//    tarjeta), escuchar con copia en la PSRAM y sin ella (y que la copia se pone a cero), bloquear y cortar la luz
//    grabando, la lista, renombrar, borrar, la tecla del micrófono, los registros del ES7210, cada pareja de
//    micrófonos, el micrófono y el altavoz de verdad (sin guardar el sonido) y la RAM interna que usan mientras
//    suenan o graban.
extern const Prueba PRUEBAS_GRAB[];
extern const size_t N_PRUEBAS_GRAB;
void autoprueba_grab_limpiar();
extern const Prueba PRUEBAS_GRAB_EQUIPO[];
extern const size_t N_PRUEBAS_GRAB_EQUIPO;
void ui_grab_prueba_limpiar();   // si se interrumpen a mitad: micrófono y altavoz parados y tus datos de vuelta

// Escribir por USB como un teclado (V3 = 0.7.12; ui_usb.cpp): que el T-Deck solo se presenta como
// teclado (y nadie puede reiniciarlo ni ponerlo en modo descarga por el cable) y la escritura con un «ordenador de
// mentira»: las teclas, nunca Intro, el Tab, Bloq Mayús, cancelar, quitar el cable, la cuenta atrás, bloqueada, la
// memoria y los ajustes. Las pruebas nunca escriben en el ordenador de verdad. (En la Pi, además, las teclas contra
// las distribuciones de Linux, Windows y Android: pruebas/prueba_teclado_usb.sh.)
extern const Prueba PRUEBAS_USB[];
extern const size_t N_PRUEBAS_USB;
// Teclado y ratón (V6):
//  - la lógica (autoprueba_tr.cpp, sin Arduino: también en la Pi con prueba_teclado_raton.sh): teclas, modificadores
//    de una vez, ratón con aceleración, clic, arrastrar, «Clic derecho», «Desplazar» y soltar todo;
//  - la pantalla y el aparato (ui_teclado_raton.cpp): el modo de las teclas y la bola, el envío libre solo con la
//    pantalla abierta, salir, bloquear, quitar el cable y la memoria. Siempre con un ordenador de mentira.
extern const Prueba PRUEBAS_TR[];
extern const size_t N_PRUEBAS_TR;
extern const Prueba PRUEBAS_TR_EQUIPO[];
extern const size_t N_PRUEBAS_TR_EQUIPO;
void ui_tr_prueba_limpiar();   // si se interrumpen a mitad: la pantalla cerrada y el ordenador de verdad otra vez
bool ui_tr_prueba_cerrar_detras(char *d, size_t n);   // (V7) al cerrarse por detrás suelta todo y sigue
// «Utilidades sin bloqueo» (V7):
//  - las reglas (autoprueba_sb.cpp, sin Arduino: también en la Pi con prueba_sin_bloqueo.sh): qué se abre sin
//    contraseña, cuándo se cierra por detrás, a dónde se va y se vuelve, la opción en la bóveda y el historial en memoria;
//  - en el aparato (ui_util.cpp), simulando la bóveda cerrada: calculadora, Generador (oculta y USB), la pantalla de la
//    contraseña y «Teclado y ratón». Datos falsos y el ordenador de mentira.
extern const Prueba PRUEBAS_SB[];
extern const size_t N_PRUEBAS_SB;
extern const Prueba PRUEBAS_SB_EQUIPO[];
extern const size_t N_PRUEBAS_SB_EQUIPO;
void ui_util_sb_prueba_limpiar();   // si se interrumpen a mitad: sin simular, el ordenador de verdad otra vez
// Los dos idiomas (V4; sin Arduino: también en la Pi): textos, huecos, códigos, fechas y números.
extern const Prueba PRUEBAS_IDIOMA[];
extern const size_t N_PRUEBAS_IDIOMA;
void ui_usb_prueba_limpiar();   // si se interrumpen a mitad: nada escribiendo y el ordenador de verdad otra vez
// Para las pruebas de Notas y Contraseñas (ui_bd.cpp), con un «ordenador de mentira» (nunca el de verdad):
bool ui_usb_prueba_mentira(bool poner);         // true: uno nuevo, conectado y a cero; false: el de verdad otra vez
bool ui_usb_prueba_terminar(uint32_t max_ms);   // sin esperar la cuenta atrás, escribe hasta acabar (true = acabó)
uint16_t ui_usb_prueba_recibido(int *pos_tab, uint8_t *tabs, bool *intro);   // teclas que le llegaron y dónde va el Tab
void ui_usb_prueba_txt_recibido(uint32_t *teclas, uint32_t *intros, uint32_t *tabs, bool *intro_malo);   // de un .txt
const char *ui_usb_prueba_aviso();      // el texto de la pregunta de antes de escribir (nullptr si no la hay)
const char *ui_usb_prueba_boton_si();   // y lo que dice su botón de escribir
bool ui_usb_prueba_si();                // lo pulsa (true = empieza la cuenta atrás)
