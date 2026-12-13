// ui_cripto.cpp — Configuración → Diagnóstico: las pruebas automáticas.
//   - Memoria: LVGL en la PSRAM y RAM interna libre para el cifrado.         (v0.4.3)
//   - Pruebas de cifrado: vectores NIST/RFC y TRNG (FIPS 140-2).            (Fase 2)
//   - Velocidad de PBKDF2: N para ~2,5 s en este T-Deck.                      (Fase 2)
//   - Bóveda de prueba en la SD (datos FALSOS, se borra al terminar).         (Fase 2)
//   - Notas y Contraseñas: bóveda de prueba aparte, tus datos no se tocan.    (Fase 4)
//   - Utilidades: los cálculos (también en la Pi) y las pantallas sobre la    (Fase 5)
//     bóveda de prueba aparte, el altavoz, la batería y la microSD.
//   - Wi-Fi, hora y tiempo: los cálculos (también en la Pi) y el aparato     (Fase 6)
//     (apagado, generador aleatorio, HTTPS sin red, NVS, buscar redes y, con una red guardada
//     cerca, la hora y el tiempo de verdad con coordenadas falsas).
//   - «Probarlo todo»: todas las anteriores seguidas. Desde la v0.4.3 guarda además un
//     registro en la microSD (/boveda_diagnostico/probarlo_todo_NNN.txt, registro.h): cada
//     prueba con su resultado, sus códigos de error exactos y la memoria libre antes y después.
// Cada pantalla tiene una o varias secciones (listas de pruebas). Si falla un paso
// crítico, se omite el resto de SU sección (menos la limpieza, que se hace siempre).
// Las pruebas lentas (PBKDF2) van en la tarea de fondo (crypto_esp.cpp): la pantalla
// sigue viva. Solo se muestra "bien" o "mal": nunca claves ni datos descifrados.
#include <Arduino.h>
#include <esp_heap_caps.h>
#include <lvgl.h>
#include <new>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "autoprueba.h"
#include "crypto.h"
#include "diag.h"
#include "errores.h"
#include "lv_mem_seguro.h"
#include "memoria.h"
#include "net.h"
#include "registro.h"
#include "ui_interno.h"

#define ICO_CANDADO "\xEF\x80\xA3"   // f023
#define ICO_SD      "\xEF\x9F\x82"   // f7c2
#define ICO_NOTA    "\xEF\x89\x89"   // f249
#define ICO_UTIL_D  "\xEF\x95\x92"   // f552 (el de Utilidades)

namespace {
struct Seccion {
    const char *titulo;
    const Prueba *lista;
    const size_t *n;
    void (*al_interrumpir)();   // limpieza si se sale a mitad (p. ej. borrar su carpeta)
};

const Seccion S_MEMORIA = {"Memoria", PRUEBAS_MEMORIA, &N_PRUEBAS_MEMORIA, nullptr};
const Seccion S_CIFRADO = {"Pruebas de cifrado", PRUEBAS_CIFRADO, &N_PRUEBAS_CIFRADO, nullptr};
const Seccion S_PBKDF2 = {"Velocidad de PBKDF2", PRUEBAS_PBKDF2, &N_PRUEBAS_PBKDF2, nullptr};
const Seccion S_BOVEDA = {"Bóveda de prueba", PRUEBAS_BOVEDA, &N_PRUEBAS_BOVEDA, autoprueba_boveda_limpiar};
const Seccion S_FASE4 = {"Notas y Contraseñas", PRUEBAS_FASE4, &N_PRUEBAS_FASE4, ui_bd_prueba_limpiar};
const Seccion SEC_MEMORIA[] = {S_MEMORIA};
const Seccion SEC_CIFRADO[] = {S_CIFRADO};
const Seccion SEC_PBKDF2[] = {S_PBKDF2};
const Seccion SEC_BOVEDA[] = {S_BOVEDA};
const Seccion S_UTIL = {"Utilidades: cálculos", PRUEBAS_UTILIDADES, &N_PRUEBAS_UTILIDADES, nullptr};
const Seccion S_UTIL_EQ = {"Utilidades: pantallas y aparato", PRUEBAS_UTIL_EQUIPO, &N_PRUEBAS_UTIL_EQUIPO,
                           ui_util_prueba_limpiar};
const Seccion S_FUENTES = {"Letras y símbolos de la pantalla", PRUEBAS_FUENTES, &N_PRUEBAS_FUENTES, nullptr};
const Seccion S_PANTALLA = {"Pantalla y microSD (bus compartido)", PRUEBAS_PANTALLA, &N_PRUEBAS_PANTALLA, nullptr};
const Seccion S_RED = {"Wi-Fi, hora y tiempo: cálculos", PRUEBAS_RED, &N_PRUEBAS_RED, nullptr};
const Seccion S_RED_EQ = {"Wi-Fi, hora y tiempo en el T-Deck", PRUEBAS_RED_EQUIPO, &N_PRUEBAS_RED_EQUIPO, red_prueba_limpiar};
const Seccion S_WEB = {"Transferir: cálculos y página", PRUEBAS_WEB, &N_PRUEBAS_WEB, nullptr};
const Seccion S_WEB_EQ = {"Transferir en el T-Deck (Wi-Fi propio y HTTPS)", PRUEBAS_WEB_EQUIPO, &N_PRUEBAS_WEB_EQUIPO,
                          web_prueba_limpiar};
const Seccion S_TP = {"Teclado en pantalla", PRUEBAS_TP, &N_PRUEBAS_TP, nullptr};
const Seccion S_GRAB = {"Grabadora: cifrado y cálculos", PRUEBAS_GRAB, &N_PRUEBAS_GRAB, autoprueba_grab_limpiar};
const Seccion S_GRAB_EQ = {"Grabadora en el T-Deck (audio falso)", PRUEBAS_GRAB_EQUIPO, &N_PRUEBAS_GRAB_EQUIPO,
                           ui_grab_prueba_limpiar};
const Seccion S_USB = {"Teclado USB (con un ordenador de mentira)", PRUEBAS_USB, &N_PRUEBAS_USB, ui_usb_prueba_limpiar};
const Seccion SEC_FASE4[] = {S_FASE4};
const Seccion SEC_UTIL[] = {S_UTIL, S_UTIL_EQ, S_FUENTES, S_PANTALLA};
const Seccion SEC_RED[] = {S_RED, S_RED_EQ};
const Seccion SEC_WEB[] = {S_WEB, S_WEB_EQ};
const Seccion SEC_TP[] = {S_TP};
const Seccion SEC_GRAB[] = {S_GRAB, S_GRAB_EQ};
const Seccion SEC_USB[] = {S_USB};
const Seccion SEC_TODO[] = {S_MEMORIA, S_CIFRADO, S_PBKDF2, S_BOVEDA, S_FASE4, S_UTIL, S_UTIL_EQ, S_GRAB, S_GRAB_EQ,
                            S_RED, S_RED_EQ, S_WEB, S_WEB_EQ, S_TP, S_USB, S_FUENTES, S_PANTALLA};

struct Ejecutor {
    PantallaId id;
    const Seccion *secs;
    size_t nsecs;
    const char *icono, *titulo, *explicacion;
    // estado de la ejecución
    bool esperando, anunciada, omitir, cabecera;
    size_t s, i;   // sección y prueba en marcha
    int bien, mal, omitidas;
    uint32_t t_prueba, t_estado, ticket, t_inicio;
    volatile bool res;
    char detalle[160];
    // objetos de la pantalla
    lv_group_t *grp;
    lv_obj_t *btn, *btn_txt, *fila_btn, *girando, *estado, *filas;   // girando: solo con pruebas en marcha
    lv_obj_t *fila_prog, *barra, *porcentaje;   // barra de progreso y «37 % (62 de 168)»
    const char *fallos[3];   // nombres de las 3 primeras que fallaron: al terminar se dicen arriba (v0.7.4)
};

// Lo fijo de cada pantalla de Diagnóstico va en la flash (E_FIJO, const) y la tabla con su estado, E, en la PSRAM
// (regla de memoria): hasta la v0.7.11 eran 3,4 KB de RAM interna. Se reserva una vez, en la primera
// crear_pantallas_cripto() (V3).
struct EjecutorFijo {
    PantallaId id;
    const Seccion *secs;
    size_t nsecs;
    const char *icono, *titulo, *explicacion;
};
#define SECS(x) x, sizeof(x) / sizeof(x[0])
const EjecutorFijo E_FIJO[] = {
    {P_DIAG_TODO, SECS(SEC_TODO), LV_SYMBOL_PLAY, "Probarlo todo",
     "Hace seguidas TODAS las pruebas de Diagnóstico: memoria, cifrado, PBKDF2, bóveda de prueba, Notas "
     "y Contraseñas, Utilidades (suenan unos pitidos), la Grabadora (con audio falso; al final se oye un "
     "tono corto), Wi-Fi, hora y tiempo (si hay una red guardada cerca, "
     "se conecta un momento), Transferir (enciende un momento el Wi-Fi propio, con https y con http), el "
     "teclado en pantalla (se ve abrirse un instante), el teclado USB (con un ordenador de mentira: no escribe nada en el "
     "ordenador), las letras de todas las pantallas y el bus que comparten la pantalla y la "
     "microSD. Con datos falsos, en carpetas de prueba que se borran al terminar: tus datos no se tocan. "
     "Tarda unos cinco minutos; al final debe salir «TODO BIEN». El resultado se guarda también en la "
     "microSD, en /boveda_diagnostico/ (sin ningún dato tuyo)."},
    {P_DIAG_MEMORIA, SECS(SEC_MEMORIA), LV_SYMBOL_DRIVE, "Memoria",
     "Comprueba que la pantalla usa la PSRAM y que queda RAM interna libre para el cifrado por "
     "hardware. Después la llena un instante a propósito para ver que el cifrado avisa (la causa del "
     "fallo de la v0.4.2) y que al soltarla vuelve a funcionar. Tarda un segundo."},
    {P_DIAG_CIFRADO, SECS(SEC_CIFRADO), ICO_CANDADO, "Pruebas de cifrado",
     "Comprueba que AES-256-GCM, SHA-256, HMAC, PBKDF2 y HKDF dan exactamente los resultados "
     "publicados (NIST y RFC) y que el generador aleatorio (TRNG) funciona. Tarda unos segundos."},
    {P_DIAG_PBKDF2, SECS(SEC_PBKDF2), ICO_CANDADO, "Velocidad de PBKDF2",
     "Mide cuántas iteraciones de PBKDF2 por segundo hace este T-Deck y qué N hace falta para que "
     "abrir la bóveda tarde unos 2,5 s. Tarda unos 5 s."},
    {P_DIAG_BOVEDA, SECS(SEC_BOVEDA), ICO_SD, "Bóveda de prueba",
     "Crea una bóveda con datos FALSOS en /carpeta_segura/prueba_diag/, la abre, la daña a propósito, "
     "simula cortes de luz y la destruye. Al final la borra: no toca nada más de la tarjeta."},
    {P_DIAG_FASE4, SECS(SEC_FASE4), ICO_NOTA, "Notas y Contraseñas",
     "Usa las pantallas de verdad sobre una bóveda de prueba APARTE (otra carpeta, otra clave): notas, "
     "orden, búsqueda, editar, contraseñas, ojo, reinicio, cortes de luz, bloqueo, archivo dañado y "
     "memoria. Tus notas y contraseñas se apartan y vuelven intactas. Tarda menos de un minuto."},
    {P_DIAG_UTIL, SECS(SEC_UTIL), ICO_UTIL_D, "Utilidades",
     "Primero los cálculos con resultados conocidos (calculadora, festivos, distancias, sol, códigos de "
     "verificación de la RFC 6238, generador). Después las pantallas de verdad sobre la bóveda de prueba "
     "APARTE: calculadora (atajos e historial cifrado), nota del día, lugar con un GPS de mentira, cuenta "
     "de códigos, dados, temporizador (suenan unos pitidos), altavoz, batería y microSD. Tus datos se "
     "apartan y vuelven intactos. Al final, que todas las letras y símbolos de todas las pantallas tienen "
     "dibujo (sin rectángulos) y que, tras usar la microSD, la pantalla se dibuja entera (sin restos de la "
     "anterior). Tarda unos 20 segundos."},
    {P_DIAG_RED, SECS(SEC_RED), LV_SYMBOL_WIFI, "Wi-Fi, hora y tiempo",
     "Primero los cálculos con resultados conocidos (iconos del tiempo, coordenadas redondeadas, respuesta de "
     "Open-Meteo, paquetes de hora por Internet, zonas horarias y cambio de hora, elegir red, ajustes de "
     "seguridad). Después, en el aparato: que el Wi-Fi está apagado, que con él encendido no se usa el "
     "generador aleatorio, el certificado de Open-Meteo sin red, los ajustes en la NVS y buscar redes dos "
     "veces (se apaga solo y no guarda nada en la NVS). Si hay una red guardada cerca, se conecta un momento "
     "para pedir la hora y el tiempo con coordenadas FALSAS (Madrid): no cambia tu reloj ni tu tiempo. Nunca "
     "se enseña el nombre ni la contraseña de ninguna red. Tarda menos de un minuto."},
    {P_DIAG_WEB, SECS(SEC_WEB), LV_SYMBOL_UPLOAD, "Transferir por la web",
     "Primero los cálculos (nombres y claves al azar, códigos QR, sesión de 5 min, tiempos de 10 y 30 min, la "
     "lectura del CSV de Google y la API) y que la página no guarda nada en el navegador. Después, en el "
     "aparato: crea un certificado, comprueba el generador aleatorio con la radio encendida y enciende "
     "Transferir DE VERDAD, con el Wi-Fi propio y https, sobre una bóveda de prueba APARTE. Un «navegador» "
     "dentro del propio T-Deck entra con la contraseña mal, con el código QR y con la contraseña bien; crea "
     "notas y contraseñas, sube, baja y borra un archivo, importa un CSV falso, comprueba que nada queda sin "
     "cifrar en la tarjeta, que la sesión caduca y que bloquear la cierra. Después cambia a http (lo de por "
     "defecto), entra otra vez, sube un texto largo y lo lee con «Archivos guardados» del T-Deck. Al final lo "
     "apaga y comprueba que no queda nada encendido y que a sus tareas les sobró memoria. Tus datos se apartan "
     "y vuelven intactos; los fallos usan un contador de prueba: el tuyo no cambia. Tarda uno o dos minutos."},
    {P_DIAG_TP, SECS(SEC_TP), LV_SYMBOL_KEYBOARD, "Teclado en pantalla",
     "En unos campos de PRUEBA que no se ven: que el teclado ocupa la mitad de abajo con sus 4 capas, que "
     "cada tecla escribe lo que enseña (también ñ, Ñ, tildes, ¿ ¡ € °), que Retroceso borra la letra entera, "
     "que < y > mueven el cursor, ABC, abc, 1#, ñá y Bloq Mayús, que Intro, " LV_SYMBOL_OK ", la X, Alt+C, Atrás, deslizar "
     "hacia abajo y tocar fuera lo cierran sin perder lo escrito, que en las contraseñas no sale la burbuja y "
     "que todas las letras de las teclas tienen dibujo. Después recorre TODOS los campos del programa: cada "
     "uno tiene su icono, y al abrir el teclado el campo sube y se ve; al cerrarlo, todo vuelve a su sitio. "
     "Lo que tienen escrito tus campos no se toca. Tarda un par de segundos."},
    {P_DIAG_GRAB, SECS(SEC_GRAB), LV_SYMBOL_AUDIO, "Grabadora de voz",
     "Primero el cifrado por trozos con audio FALSO en una carpeta de prueba: que se descifra igual, que no se "
     "lee nada en claro, que no se repite ningún nonce, que detecta trozos cambiados, quitados o en otro orden, "
     "que tras un corte de luz se recupera lo grabado, el borrado seguro, el .wav, los filtros (graves y zumbido), "
     "que si la tarjeta falla una vez se repite sin perder nada y los cálculos. Después las "
     "pantallas de verdad sobre la bóveda de prueba APARTE, siempre con audio falso: grabar con el aviso rojo, "
     "escuchar (con la copia de la PSRAM: que empiece enseguida, pausa, saltos; y sin ella, por trozos), que la "
     "copia se ponga a cero al salir, bloquear y borrar, la tecla del micrófono, poco espacio y el límite de 2 "
     "minutos, bloquear y cortar la luz mientras graba, renombrar, borrar y la autodestrucción. Al escuchar, la "
     "pantalla se redibuja entera sin parar y no debe perderse ni un trozo de sonido. Al final, los registros del "
     "micrófono (que el chip los acepta y, si se pueden leer, que la ganancia queda bien), cada pareja de "
     "micrófonos por separado (medio segundo cada una), que Baja y Alta cambian el nivel de verdad, el zumbido "
     "(2 segundos en silencio: si se oye un tono fijo, se quita de las grabaciones siguientes), el micrófono de "
     "verdad 3 segundos con la pantalla y la "
     "microSD trabajando a la vez (no se guarda nada: solo se cuentan los trozos perdidos) y un tono corto por el "
     "altavoz, para ver que no hay cortes y que usan poca RAM interna y la sueltan al parar. Tus grabaciones se "
     "apartan y vuelven intactas. Tarda menos de un minuto."},
    {P_DIAG_USB, SECS(SEC_USB), LV_SYMBOL_USB, "Teclado USB",
     "Primero, lo que el T-Deck le dice al ordenador que es: solo un teclado (303A:4004), sin puerto serie ni pendrive "
     "ni nada más, con un número de serie fijo (no la MAC), y que los cables USB del chip van al teclado y no al USB de "
     "fábrica (así ningún ordenador puede reiniciarlo ni ponerlo en modo descarga). Después, la escritura con un "
     "ORDENADOR DE MENTIRA dentro del propio T-Deck (nunca escribe nada en tu ordenador): que cada letra pulsa la tecla "
     "que debe en español y en inglés (EE. UU.), que nunca pulsa Intro, que el Tab solo va entre el usuario y la "
     "contraseña, que lo que no existe en la distribución no se escribe, que el Bloq Mayús del ordenador se quita y se "
     "vuelve a poner, cancelar, quitar el cable, la cuenta atrás (sale un momento encima), con la bóveda bloqueada, los "
     "botones en gris sin ordenador, que lo que se escribe va a la PSRAM y se borra, y los ajustes. Tarda unos segundos."},
};
const size_t N_E = sizeof(E_FIJO) / sizeof(E_FIJO[0]);
Ejecutor *E = nullptr;   // N_E, en la PSRAM
Ejecutor *s_activo = nullptr;
}

static size_t total(const Ejecutor &e)
{
    size_t t = 0;
    for (size_t k = 0; k < e.nsecs; k++) t += *e.secs[k].n;
    return t;
}

static void texto_ms(uint32_t ms, char *b, size_t n)
{
    snprintf(b, n, "%lu,%lu s", (unsigned long)(ms / 1000), (unsigned long)(ms % 1000 / 100));
}

// ---------------------------------------------------------------------------------------------
// Registro de «Probarlo todo» en la microSD (registro.h).
// Se escribe prueba a prueba (si el chip se reinicia a mitad, lo de antes ya está en la tarjeta,
// y el registro de fallos dirá qué prueba estaba en marcha). Nunca datos del usuario.
// ---------------------------------------------------------------------------------------------
static bool s_reg = false;                  // se está escribiendo el registro de esta ejecución
static char s_reg_ruta[REGISTRO_RUTA_MAX];
static char *s_reg_txt = nullptr;           // texto de cada prueba (en la PSRAM)
static const size_t REG_TXT = 4096;
static MemoriaLibre s_mem0;                 // memoria justo antes de la prueba en marcha
static uint32_t s_err0 = 0, s_err_inicio = 0, s_reservas_inicio = 0;

__attribute__((format(printf, 3, 4))) static void poner(size_t &u, size_t n, const char *fmt, ...)
{
    if (!s_reg_txt || u >= n) return;
    va_list ap;
    va_start(ap, fmt);
    int k = vsnprintf(s_reg_txt + u, n - u, fmt, ap);
    va_end(ap);
    if (k > 0) u = (u + (size_t)k < n) ? u + (size_t)k : n - 1;
}

static void reg_anadir()
{
    if (s_reg && !registro_anadir(s_reg_ruta, s_reg_txt)) s_reg = false;   // sin tarjeta: se deja
}

static void reg_empezar(const Ejecutor &e)
{
    s_reg = false;
    s_reg_ruta[0] = 0;
    if (e.id != P_DIAG_TODO) return;   // solo «Probarlo todo»
    if (!s_reg_txt) s_reg_txt = (char *)heap_caps_malloc(REG_TXT, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!s_reg_txt) return;
    size_t u = registro_cabecera(s_reg_txt, REG_TXT, "registro de «Probarlo todo»");
    poner(u, REG_TXT, "Pruebas: %u (memoria, cifrado, PBKDF2, bóveda de prueba, Notas y Contraseñas, Utilidades, "
                      "Grabadora, Wi-Fi, Transferir, teclado en pantalla, teclado USB, letras de la pantalla y bus "
                      "pantalla/microSD)\n",
          (unsigned)total(e));
    s_err_inicio = err_ultimo();
    s_reservas_inicio = err_reservas_fallidas();
    s_reg = registro_nuevo("probarlo_todo", s_reg_txt, s_reg_ruta, sizeof(s_reg_ruta));
}

// Justo antes de cada prueba: memoria, último error y (para el registro de fallos) su nombre.
static void reg_antes(const char *nombre)
{
    diag_marcar_prueba(nombre);
    s_err0 = err_ultimo();
    if (s_reg) registro_memoria(&s_mem0);
}

// Justo después (antes de añadir su fila, para que la memoria de la fila no cuente).
static void reg_prueba(int estado, const char *nombre, const char *detalle, uint32_t ms, bool hecha)
{
    diag_marcar_prueba(nullptr);
    if (!s_reg || !s_reg_txt) return;
    size_t u = 0;
    s_reg_txt[0] = 0;
    const char *marca = estado > 0 ? "[BIEN]    " : (estado == 0 ? "[MAL]     " : "[OMITIDA] ");
    // (nombre y detalle con registro_legible: los símbolos de LVGL, como el ✓ del teclado, no se ven en un .txt)
    poner(u, REG_TXT, "%s", marca);
    if (u < REG_TXT) u += registro_legible(s_reg_txt + u, REG_TXT - u, nombre);
    if (hecha) poner(u, REG_TXT, "  (%lu ms)", (unsigned long)ms);
    poner(u, REG_TXT, "\n");
    if (detalle && detalle[0]) {
        poner(u, REG_TXT, "          detalle: ");
        if (u < REG_TXT) u += registro_legible(s_reg_txt + u, REG_TXT - u, detalle);
        poner(u, REG_TXT, "\n");
    }
    if (hecha) {
        MemoriaLibre m1;
        registro_memoria(&m1);
        poner(u, REG_TXT, "          memoria: ");
        if (u < REG_TXT) u += registro_texto_memoria(s_reg_txt + u, REG_TXT - u, s_mem0, &m1);
        poner(u, REG_TXT, "\n");
        uint32_t ult = err_ultimo();
        if (ult != s_err0) {
            if (estado == 0) {   // falló: todos sus errores técnicos, con el código exacto
                if (u < REG_TXT) u += registro_texto_errores(s_reg_txt + u, REG_TXT - u, s_err0, "          ");
            } else {
                poner(u, REG_TXT, "          (errores técnicos apuntados durante la prueba: %lu; la prueba salió bien)\n",
                      (unsigned long)(ult - s_err0));
            }
        }
    }
    reg_anadir();
}

static void reg_seccion(const char *titulo)
{
    if (!s_reg || !s_reg_txt) return;
    size_t u = 0;
    poner(u, REG_TXT, "\n== %s\n", titulo);
    reg_anadir();
}

static void reg_fin(const Ejecutor &e, const char *resultado)
{
    if (!s_reg || !s_reg_txt) return;
    size_t u = 0;
    s_reg_txt[0] = 0;
    poner(u, REG_TXT, "\n== Resultado: %s\n", resultado);
    poner(u, REG_TXT, "Duración: %lu s\n", (unsigned long)((millis() - e.t_inicio) / 1000));
    MemoriaLibre m;
    registro_memoria(&m);
    poner(u, REG_TXT, "Memoria al terminar: ");
    if (u < REG_TXT) u += registro_texto_memoria(s_reg_txt + u, REG_TXT - u, m, nullptr);
    char a[24];
    bool llenada = false;
    memoria_minima_real(&llenada);
    poner(u, REG_TXT, "\nRAM interna: lo mínimo que ha quedado libre desde el arranque: %s B%s\n",
          registro_miles(m.interna_minima, a, sizeof(a)),
          llenada ? " (sin contar la prueba «Sin RAM interna…», que la llena a propósito)" : "");
    LvMemUso lv;
    lv_mem_seguro_uso(&lv);
    char b1[24], b2[24];
    poner(u, REG_TXT, "LVGL: %s B en PSRAM (%lu bloques) · %s B en RAM interna (%lu bloques)\n",
          registro_miles((uint32_t)lv.bytes_psram, b1, sizeof(b1)), (unsigned long)lv.bloques_psram,
          registro_miles((uint32_t)lv.bytes_interna, b2, sizeof(b2)), (unsigned long)lv.bloques_interna);
    poner(u, REG_TXT, "Durante «Probarlo todo»: %lu errores técnicos apuntados (muchos los provocan las pruebas "
          "a propósito) y %lu reservas de memoria fallidas\n",
          (unsigned long)(err_ultimo() - s_err_inicio), (unsigned long)(err_reservas_fallidas() - s_reservas_inicio));
    reg_anadir();
}

// Una fila de resultado: enfocable (con la bola o W/S se recorren y la lista se desplaza).
static void anadir_fila(Ejecutor &e, int estado, const char *nombre, const char *detalle, uint32_t ms)
{
    lv_obj_t *f = lv_obj_create(e.filas);
    lv_obj_remove_style_all(f);
    lv_obj_set_size(f, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_style_pad_ver(f, 3, 0);
    lv_obj_set_style_pad_left(f, 6, 0);
    lv_obj_add_style(f, &st_fila_foco, LV_STATE_FOCUSED);
    lv_obj_add_style(f, &st_fila_foco, LV_STATE_FOCUS_KEY);
    lv_obj_clear_flag(f, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *l = lv_label_create(f);
    lv_obj_set_width(l, LV_PCT(100));
    lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(l, fuente(T_PEQ), 0);
    lv_label_set_recolor(l, true);
    const char *marca = estado > 0 ? "#66BB6A " LV_SYMBOL_OK "#"
                      : estado == 0 ? "#EF5350 " LV_SYMBOL_CLOSE "#" : "#8A96A8 -#";
    char t[320];
    size_t u = snprintf(t, sizeof(t), "%s %s", marca, nombre);
    if (detalle && detalle[0] && u < sizeof(t))
        u += snprintf(t + u, sizeof(t) - u, "\n      #8A96A8 %s#", detalle);
    if (ms >= 300 && u < sizeof(t)) {
        char s[16];
        texto_ms(ms, s, sizeof(s));
        snprintf(t + u, sizeof(t) - u, "  #8A96A8 (%s)#", s);
    }
    lv_label_set_text(l, t);
    lv_group_add_obj(e.grp, f);
}

// Título de sección (solo en «Probarlo todo»).
static void anadir_titulo(Ejecutor &e, const char *titulo)
{
    lv_obj_t *l = lv_label_create(e.filas);
    lv_obj_set_width(l, LV_PCT(100));
    lv_obj_set_style_text_font(l, fuente(T_NORMAL), 0);
    lv_obj_set_style_text_color(l, C_TURQUESA, 0);
    lv_obj_set_style_pad_top(l, 6, 0);
    lv_label_set_text(l, titulo);
}

static void ver_estado(Ejecutor &e, lv_color_t color, const char *txt)
{
    lv_obj_set_style_text_color(e.estado, color, 0);
    lv_label_set_text(e.estado, txt);
}

// El circulito de carga (v0.4.5). Antes se creaba al hacer la pantalla y se ocultaba al parar:
// en el T-Deck, al terminar «Probarlo todo» se quedaba dibujado y quieto hasta desplazar la
// lista (en la Pi, con LVGL y una pantalla igual, sí se borra: lo distinto en el aparato es que
// justo entonces se escribe el registro en la microSD, por el mismo bus SPI que la pantalla).
// Ahora solo existe mientras hay pruebas en marcha: se crea al empezar y se borra del todo al
// parar (con su animación, que antes seguía girando oculta), y la pantalla entera se vuelve a
// dibujar un momento después, cuando ya se ha escrito en la tarjeta.
static uint32_t s_redibujar_en = 0;   // millis() del redibujado pendiente (0 = ninguno)

static void girando_crear(Ejecutor &e)
{
    if (e.girando || !e.fila_btn) return;
    e.girando = lv_spinner_create(e.fila_btn, 1000, 60);
    lv_obj_set_size(e.girando, 30, 30);
    lv_obj_set_style_arc_width(e.girando, 4, LV_PART_MAIN);
    lv_obj_set_style_arc_width(e.girando, 4, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(e.girando, C_TURQUESA, LV_PART_INDICATOR);
    lv_obj_clear_flag(e.girando, LV_OBJ_FLAG_CLICKABLE);
}

static void girando_quitar(Ejecutor &e)
{
    if (!e.girando) return;
    lv_obj_del(e.girando);   // también borra su animación y marca su sitio para redibujarlo
    e.girando = nullptr;
    s_redibujar_en = millis() + 150;
    if (!s_redibujar_en) s_redibujar_en = 1;
}

// Barra de progreso y porcentaje: las pruebas hechas (bien, mal u omitidas) de todas las de la lista. La línea
// ámbar de la prueba en marcha (e.estado) sigue igual, debajo.
static void progreso(Ejecutor &e, lv_color_t color)
{
    if (!e.barra) return;
    unsigned n = (unsigned)total(e), hechas = (unsigned)(e.bien + e.mal + e.omitidas);
    if (hechas > n) hechas = n;
    unsigned pct = n ? (hechas * 100u) / n : 100u;
    lv_bar_set_value(e.barra, (int32_t)pct, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(e.barra, color, LV_PART_INDICATOR);
    char t[48];
    // Con fallos, «· 1 mal» en vez de «(177 de 177)»: el usuario leyó «177 de 177» como «todo bien» (v0.7.3).
    if (e.mal) snprintf(t, sizeof(t), "%u %% · %d mal", pct, e.mal);
    else snprintf(t, sizeof(t), "%u %% (%u de %u)", pct, hechas, n);
    lv_label_set_text(e.porcentaje, t);
    lv_obj_clear_flag(e.fila_prog, LV_OBJ_FLAG_HIDDEN);
}

static void parar(Ejecutor &e)
{
    s_activo = nullptr;
    diag_marcar_prueba(nullptr);
    girando_quitar(e);
    lv_obj_clear_state(e.btn, LV_STATE_DISABLED);
    lv_label_set_text(e.btn_txt, LV_SYMBOL_REFRESH "  Repetir");
}

static void terminar(Ejecutor &e)
{
    parar(e);
    char t[400];
    unsigned n = (unsigned)total(e);
    char r[96];
    if (e.mal == 0 && e.omitidas == 0) {
        snprintf(t, sizeof(t), LV_SYMBOL_OK "  TODO BIEN: %d de %u", e.bien, n);
        snprintf(r, sizeof(r), "TODO BIEN: %d de %u", e.bien, n);
        ver_estado(e, C_VERDE, t);
        progreso(e, C_VERDE);
    } else {
        // Arriba, qué pruebas fallaron (las X rojas pueden quedar muy abajo en la lista; en la v0.7.3, en la 171).
        size_t u = (size_t)snprintf(t, sizeof(t), LV_SYMBOL_WARNING "  HAY FALLOS: %d de %u bien.", e.bien, n);
        for (int k = 0; k < e.mal && k < 3 && e.fallos[k] && u < sizeof(t); k++)
            u += (size_t)snprintf(t + u, sizeof(t) - u, "%s«%s»", k ? "; " : " Falló: ", e.fallos[k]);
        if (e.mal > 3 && u < sizeof(t)) u += (size_t)snprintf(t + u, sizeof(t) - u, " y %d más", e.mal - 3);
        if (e.omitidas && u < sizeof(t)) u += (size_t)snprintf(t + u, sizeof(t) - u, " (%d sin hacer)", e.omitidas);
        if (u < sizeof(t)) snprintf(t + u, sizeof(t) - u, ". Abajo, con una " LV_SYMBOL_CLOSE " roja.");
        snprintf(r, sizeof(r), "HAY FALLOS: %d de %u bien (%d mal, %d omitidas)", e.bien, n, e.mal, e.omitidas);
        ver_estado(e, C_ROJO, t);
        progreso(e, C_ROJO);
    }
    // Dónde quedó el registro (solo «Probarlo todo»): la última fila de la lista.
    if (e.id == P_DIAG_TODO) {
        reg_fin(e, r);
        char ruta[80];
        if (s_reg) {
            snprintf(ruta, sizeof(ruta), "%s/%s", DIR_REGISTRO, registro_nombre(s_reg_ruta));
            anadir_fila(e, -1, "Registro guardado en la microSD:", ruta, 0);
        } else {
            anadir_fila(e, -1, "No se pudo guardar el registro en la microSD", "¿está la tarjeta puesta?", 0);
        }
        s_reg = false;
    }
}

static const Prueba &actual(const Ejecutor &e) { return e.secs[e.s].lista[e.i]; }

static void apuntar(Ejecutor &e, bool bien, const char *detalle, uint32_t ms)
{
    const Prueba &p = actual(e);
    reg_prueba(bien ? 1 : 0, p.nombre, detalle, ms, true);   // antes de la fila: su memoria no cuenta
    anadir_fila(e, bien ? 1 : 0, p.nombre, detalle, ms);
    if (bien) {
        e.bien++;
    } else {
        if (e.mal < 3) e.fallos[e.mal] = p.nombre;
        e.mal++;
        if (p.flags & PR_CRITICA) e.omitir = true;
    }
    e.i++;
    e.anunciada = false;
    progreso(e, e.mal ? C_ROJO : C_TURQUESA);
}

// En la tarea de fondo (núcleo 1): solo cálculo, nada de LVGL.
static void trabajo(void *arg)
{
    Ejecutor *e = (Ejecutor *)arg;
    char det[sizeof(e->detalle)] = "";
    bool r = actual(*e).fn(det, sizeof(det));
    memcpy(e->detalle, det, sizeof(det));
    e->res = r;
}

static void empezar(Ejecutor *e)
{
    if (s_activo) return;
    lv_obj_clean(e->filas);   // también los quita del grupo de foco
    e->esperando = e->anunciada = e->omitir = e->cabecera = false;
    e->s = e->i = 0;
    e->bien = e->mal = e->omitidas = 0;
    for (const char *&f : e->fallos) f = nullptr;
    e->t_inicio = millis();
    s_activo = e;
    lv_obj_add_state(e->btn, LV_STATE_DISABLED);
    girando_crear(*e);
    progreso(*e, C_TURQUESA);   // 0 %
    ver_estado(*e, C_AMBAR, "Empezando…");
    reg_empezar(*e);   // «Probarlo todo»: /boveda_diagnostico/probarlo_todo_NNN.txt
}

static void empezar_cb(lv_event_t *ev) { empezar((Ejecutor *)lv_event_get_user_data(ev)); }

void ui_cripto_loop()
{
    if (s_redibujar_en && (int32_t)(millis() - s_redibujar_en) >= 0) {
        s_redibujar_en = 0;
        lv_obj_invalidate(lv_scr_act());   // la pantalla entera, una vez (ver girando_quitar)
    }
    Ejecutor *e = s_activo;
    if (!e) return;
    uint32_t ahora = millis();
    if (e->esperando) {
        if (!cripto_terminado(e->ticket)) {
            if (ahora - e->t_estado >= 200) {
                e->t_estado = ahora;
                char s[16], t[200];
                texto_ms(ahora - e->t_prueba, s, sizeof(s));
                snprintf(t, sizeof(t), "Probando: %s…  %s", actual(*e).nombre, s);
                ver_estado(*e, C_AMBAR, t);
            }
            return;
        }
        e->esperando = false;
        apuntar(*e, e->res, e->detalle, ahora - e->t_prueba);
        return;
    }
    // Bloqueo pedido (a mano o por tiempo): no se empieza ninguna prueba más. Al bloquear se rehacen las
    // pantallas y crear_pantallas_cripto() limpia lo de las pruebas (tus datos de vuelta, carpetas fuera).
    if (ui_auth_bloqueo_pendiente()) {
        if (ahora - e->t_estado >= 500) {
            e->t_estado = ahora;
            ver_estado(*e, C_AMBAR, "La bóveda se está bloqueando: las pruebas se paran.");
        }
        return;
    }
    // Siguiente sección: lo omitido por un fallo crítico solo vale dentro de su sección.
    while (e->s < e->nsecs && e->i >= *e->secs[e->s].n) {
        e->s++;
        e->i = 0;
        e->omitir = e->cabecera = false;
    }
    if (e->s >= e->nsecs) {
        terminar(*e);
        return;
    }
    if (e->nsecs > 1 && !e->cabecera) {
        anadir_titulo(*e, e->secs[e->s].titulo);
        reg_seccion(e->secs[e->s].titulo);
        e->cabecera = true;
        return;
    }
    const Prueba &p = actual(*e);
    if (e->omitir && !(p.flags & PR_SIEMPRE)) {
        reg_prueba(-1, p.nombre, "omitida (falló un paso anterior)", 0, false);
        anadir_fila(*e, -1, p.nombre, "omitida (falló un paso anterior)", 0);
        e->omitidas++;
        e->i++;
        progreso(*e, C_ROJO);
        return;
    }
    if (!e->anunciada) {   // primero se ve el nombre; la prueba va en la vuelta siguiente
        char t[200];
        snprintf(t, sizeof(t), "Probando: %s…", p.nombre);
        ver_estado(*e, C_AMBAR, t);
        e->anunciada = true;
        return;
    }
    if (net_ocupado() && !ui_transferir_prueba_en_marcha()) {
        // (Fase 6) El Wi-Fi está encendido un momento (el tiempo o la hora, al ver el menú principal):
        // mientras tanto el generador aleatorio no se usa. Se espera a que termine.
        // (Fase 7) Salvo si lo tiene la propia prueba de Transferir: entonces el generador es el de la radio
        // encendida (sembrado con el TRNG antes) y esperar aquí la dejaría parada para siempre (v0.7.0).
        if (ahora - e->t_estado >= 500) {
            e->t_estado = ahora;
            ver_estado(*e, C_AMBAR, "Esperando a que el Wi-Fi termine (tiempo u hora)…");
        }
        return;
    }
    if (p.flags & PR_LENTA) {
        if (cripto_ocupado()) return;   // la tarea de fondo aún termina algo de antes
        e->detalle[0] = 0;
        reg_antes(p.nombre);
        e->t_prueba = e->t_estado = millis();
        e->ticket = cripto_lanzar_n(trabajo, e);
        if (e->ticket) e->esperando = true;
        return;
    }
    char det[sizeof(e->detalle)] = "";
    reg_antes(p.nombre);
    uint32_t t0 = millis();
    bool r = p.fn(det, sizeof(det));
    apuntar(*e, r, det, millis() - t0);
}

static void interrumpir(Ejecutor &e)
{
    // De la última sección a la primera: así la de Notas y Contraseñas termina sus guardados
    // (y te devuelve tus datos) antes de que se borre la carpeta de prueba de encima.
    for (size_t k = e.nsecs; k-- > 0;)
        if (e.secs[k].al_interrumpir) e.secs[k].al_interrumpir();
}

// Al salir de la pantalla a mitad: se para (lo que esté en la tarea de fondo termina
// solo y se ignora) y se limpia lo de las pruebas (carpetas de prueba, tus datos de vuelta).
static void al_ocultar_pruebas()
{
    Ejecutor *e = s_activo;
    if (!e) return;
    parar(*e);
    interrumpir(*e);
    ver_estado(*e, C_AMBAR, "Interrumpida: saliste de la pantalla.");
    if (s_reg && s_reg_txt) {
        size_t u = 0;
        poner(u, REG_TXT, "\n== Interrumpida: se salió de la pantalla a mitad (%d bien, %d mal, %d omitidas)\n",
              e->bien, e->mal, e->omitidas);
        reg_anadir();
    }
    s_reg = false;
}

static void crear(Ejecutor &e)
{
    Pantalla &p = nueva_pantalla(e.id, P_DIAG);
    e.grp = p.grp;
    lv_obj_t *atras = cabecera(p, e.icono, e.titulo, C_GRIS_AZUL);
    lv_obj_t *c = cuerpo(p, false);
    parrafo(c, T_PEQ, C_TEXTO2, e.explicacion);

    lv_obj_t *fila = lv_obj_create(c);
    lv_obj_remove_style_all(fila);
    lv_obj_set_size(fila, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(fila, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(fila, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(fila, 4, 0);   // sitio para el marco de foco
    lv_obj_set_style_pad_column(fila, 14, 0);
    lv_obj_clear_flag(fila, LV_OBJ_FLAG_SCROLLABLE);
    e.btn = boton_texto(fila, p.grp, LV_SYMBOL_PLAY "  Empezar", empezar_cb, &e);
    lv_obj_set_height(e.btn, alto_fila() + 4);   // grande, para los pulgares
    e.btn_txt = lv_obj_get_child(e.btn, 0);
    e.fila_btn = fila;
    e.girando = nullptr;   // se crea al empezar (girando_crear)

    // Barra de progreso + porcentaje (oculta hasta empezar).
    e.fila_prog = lv_obj_create(c);
    lv_obj_remove_style_all(e.fila_prog);
    lv_obj_set_size(e.fila_prog, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(e.fila_prog, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(e.fila_prog, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_hor(e.fila_prog, 4, 0);
    lv_obj_set_style_pad_column(e.fila_prog, 10, 0);
    lv_obj_clear_flag(e.fila_prog, LV_OBJ_FLAG_SCROLLABLE);
    e.barra = lv_bar_create(e.fila_prog);
    lv_obj_set_height(e.barra, 16);
    lv_obj_set_flex_grow(e.barra, 1);
    lv_bar_set_range(e.barra, 0, 100);
    lv_obj_set_style_bg_color(e.barra, C_TARJETA_F, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(e.barra, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(e.barra, 8, LV_PART_MAIN);
    lv_obj_set_style_radius(e.barra, 8, LV_PART_INDICATOR);
    lv_obj_set_style_anim_time(e.barra, 0, LV_PART_MAIN);
    lv_obj_clear_flag(e.barra, LV_OBJ_FLAG_CLICKABLE);
    e.porcentaje = lv_label_create(e.fila_prog);
    lv_obj_set_style_text_font(e.porcentaje, fuente(T_NORMAL), 0);
    lv_obj_set_style_text_color(e.porcentaje, C_TEXTO, 0);
    lv_label_set_text(e.porcentaje, "0 % (0 de 0)");
    lv_obj_add_flag(e.fila_prog, LV_OBJ_FLAG_HIDDEN);

    e.estado = parrafo(c, T_NORMAL, C_TEXTO2, "Pulsa Empezar.");

    e.filas = lv_obj_create(c);
    lv_obj_remove_style_all(e.filas);
    lv_obj_set_size(e.filas, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(e.filas, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(e.filas, 2, 0);
    lv_obj_clear_flag(e.filas, LV_OBJ_FLAG_SCROLLABLE);

    lv_group_add_obj(p.grp, atras);
    p.al_ocultar = al_ocultar_pruebas;
}

void crear_pantallas_cripto()
{
    // Al rehacer las pantallas (tamaño de letra, bloqueo) no puede quedar nada en marcha.
    if (s_activo) {
        interrumpir(*s_activo);
        if (s_reg && s_reg_txt) {
            size_t u = 0;
            poner(u, REG_TXT, "\n== Interrumpida: se rehicieron las pantallas (bloqueo o tamaño de letra)\n");
            reg_anadir();
        }
    }
    s_reg = false;
    diag_marcar_prueba(nullptr);
    s_activo = nullptr;
    if (!E) {   // la primera vez: la tabla, en la PSRAM (ver E_FIJO)
        E = (Ejecutor *)mem_reservar(N_E * sizeof(Ejecutor));
        if (!E) abort();   // sin memoria al arrancar: fallo registrado (como los errores de LVGL), no un cuelgue
        for (size_t k = 0; k < N_E; k++) {
            new (&E[k]) Ejecutor();   // todo a cero
            const EjecutorFijo &f = E_FIJO[k];
            E[k].id = f.id;
            E[k].secs = f.secs;
            E[k].nsecs = f.nsecs;
            E[k].icono = f.icono;
            E[k].titulo = f.titulo;
            E[k].explicacion = f.explicacion;
        }
    }
    for (size_t k = 0; k < N_E; k++) crear(E[k]);
}
