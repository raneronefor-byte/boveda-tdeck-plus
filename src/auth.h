// auth.h — Autenticación de la Bóveda: asistente inicial, login, contador
// de fallos en la NVS, retrasos, autodestrucción, coacción, vinculación al T-Deck,
// recuperación con el código en papel y la sesión (la DEK en la RAM).
//
// Sin Arduino ni LVGL: se prueba en la Raspberry Pi (pruebas/prueba_auth.sh). Lo propio
// del T-Deck (NVS con Preferences y la MAC de fábrica) está en auth_esp.cpp; las
// pantallas, en ui_auth.cpp.
//
// Los "trabajos" (auth_trabajo_*) son lentos a propósito (PBKDF2, ~2,5 s cada derivación):
// en el T-Deck se lanzan en la tarea de fondo con cripto_lanzar(). Uno cada vez.
// Nada de esto se escribe en Serial: ni contraseñas, ni respuestas, ni claves.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "boveda.h"

#define AUTH_MIN_CONTRASENA  12   // caracteres; también el código de coacción
#define AUTH_MAX_CONTRASENA  64   // caracteres (el campo no deja escribir más)
#define AUTH_TXT_MAX         (AUTH_MAX_CONTRASENA * 4 + 1)   // bytes UTF-8 + el 0 final
#define AUTH_MAX_RESPUESTA   48   // caracteres
#define AUTH_RESP_MAX        (AUTH_MAX_RESPUESTA * 4 + 1)
#define AUTH_MAX_PREGUNTA    60   // caracteres (y nunca más de CAB_TXT_PREGUNTA - 1 bytes)
#define AUTH_CODIGO_MAX      64   // lo que se teclea del código de recuperación (con guiones…)
// Dentro de /carpeta_segura: lo apartado tras la coacción, que se borra en segundo plano.
#define AUTH_CARPETA_BORRADO "borrando"

// --- Ajustes (NVS, nada secreto). Se cambian en Configuración → Seguridad (Fase 6). ----
struct AuthConfig {
    uint8_t version;
    uint8_t limite_fallos;       // 10: después, la pregunta de autodestrucción (5.2, 5.4)
    uint8_t intentos_pregunta;   // 1: respuestas que se pueden fallar en esa pregunta
    uint8_t reservado;
    uint16_t retraso_max_s;      // 900 = 15 min: tope de la serie 1, 2, 5, 10, 30 s, doblando
    uint16_t bloqueo_s;          // 300 = 5 min sin uso: bloqueo automático (5.7)
};

// --- Contador de fallos (NVS). Se guarda ANTES de comprobar cada intento (5.2). -------
struct AuthContadores {
    uint8_t version;
    uint8_t fallos_pregunta;     // respuestas falladas en la pregunta de autodestrucción
    uint8_t pregunta;            // pregunta elegida al azar para el control (0xFF = ninguna)
    uint8_t reservado;
    uint16_t fallos;             // intentos fallidos seguidos: contraseña, código y preguntas
};

// Implementadas en auth_esp.cpp (T-Deck: Preferences, namespace propio "boveda") y en la
// prueba de la Pi (en memoria).
bool auth_nvs_leer_contadores(AuthContadores *c);    // false si no hay nada guardado
bool auth_nvs_guardar_contadores(const AuthContadores &c);
bool auth_nvs_leer_config(AuthConfig *c);            // false si no hay nada guardado
bool auth_nvs_guardar_config(const AuthConfig &c);
void auth_mac_equipo(uint8_t mac[6]);                // MAC de fábrica de este T-Deck (leerla no quema nada)

// --- Estado ----------------------------------------------------------------------------
void auth_iniciar();                       // lee la NVS (ajustes y contadores)
const AuthConfig &auth_config();
const AuthContadores &auth_contadores();
AuthConfig auth_config_defecto();
// ¿Valen estos ajustes? (los mismos límites con que se leen de la NVS)
bool auth_config_valida(const AuthConfig &c);
// Los cambia y los guarda en la NVS (Configuración → Seguridad). false si no valen o no se guardan
// (entonces no cambia nada).
bool auth_set_config(const AuthConfig &c);
// Lo que se puede elegir en Configuración → Seguridad (Fase 6). Todos valen (auth_config_valida; lo
// comprueba Diagnóstico).
extern const uint8_t AUTH_OPC_LIMITE[];     // fallos: 5, 10, 15, 20
extern const uint8_t AUTH_OPC_INTENTOS[];   // respuestas en la pregunta de autodestrucción: 1, 2, 3
extern const uint16_t AUTH_OPC_RETRASO[];   // retraso máximo (s): 1, 5, 15, 30 y 60 min
extern const uint16_t AUTH_OPC_BLOQUEO[];   // bloqueo automático (s): 1, 2, 5, 10, 15 y 30 min
extern const size_t AUTH_N_OPC_LIMITE, AUTH_N_OPC_INTENTOS, AUTH_N_OPC_RETRASO, AUTH_N_OPC_BLOQUEO;

// Retraso antes del siguiente intento según los fallos seguidos (5.2): 0, 1, 2, 5, 10 y
// 30 s, y luego doblando hasta 'retraso_max_s'. Sin RTC, tras un reinicio se aplica entero.
uint32_t auth_retraso_ms(uint16_t fallos);
uint32_t auth_retraso_ms_cfg(uint16_t fallos, const AuthConfig &c);

// Antes de comprobar una contraseña, un código de recuperación o una respuesta: fallos + 1
// y GUARDADO en la NVS. Si no se pudo guardar, devuelve false y NO hay que comprobar nada
// (así cortar la corriente no evita el conteo).
bool auth_contar_intento();
void auth_intento_correcto();              // contraseña o código bien: todo a 0
void auth_deshacer_intento();              // pregunta de vinculación bien: ese intento no cuenta
bool auth_limite_superado();               // fallos >= límite: toca la pregunta de 5.4
// Pregunta de autodestrucción: intento + 1 y guardado ANTES de comprobar (como arriba).
bool auth_contar_intento_pregunta();
bool auth_pregunta_agotada();              // ya no quedan intentos: borrado criptográfico
uint8_t auth_intentos_pregunta_quedan();
void auth_reiniciar_contadores();          // respuesta correcta, bóveda nueva o tras el borrado
// La pregunta del control (autodestrucción o vinculación) se elige al azar UNA vez y se
// guarda en la NVS: reiniciar no deja elegir otra. 0xFF si la cabecera no tiene preguntas.
uint8_t auth_pregunta_control();

// --- Arranque: por dónde empezar ---------------------------------------------------------
enum EstadoArranque : uint8_t {
    ARR_SIN_SD = 0,          // no hay microSD
    ARR_BORRADO_PENDIENTE,   // se falló la pregunta y no terminó el borrado (corte de luz)
    ARR_SIN_BOVEDA,          // no hay bóveda: asistente inicial
    ARR_CABECERA_MAL,        // falta la cabecera de claves o está dañada (y hay datos)
    ARR_PREGUNTA,            // límite de fallos superado: pregunta de autodestrucción
    ARR_VINCULAR,            // la bóveda es de otro T-Deck: pregunta de vinculación (5.6)
    ARR_LOGIN,               // pedir la contraseña
    ARR_VERSION_NUEVA,       // (V8) la bóveda es de una versión de Bóveda más nueva: decirlo, sin «Empezar de cero»
};
// Lee la NVS, carga la cabecera de la tarjeta (auth_cabecera) y decide.
EstadoArranque auth_arranque(bool sd_lista);
// (V8) ¿La bóveda de la tarjeta es de una versión más nueva que esta? (cabecera de claves de una versión que esta no
// conoce, o formato.txt con una cabecera o unos datos más nuevos). 'cab' y 'datos': lo que dice (0 si no lo dice).
bool auth_version_nueva(uint8_t *cab, uint8_t *datos);
const CabeceraClaves &auth_cabecera();
bool auth_mac_coincide();                  // la cabecera es de este T-Deck

// --- Sesión ------------------------------------------------------------------------------
bool auth_sesion_abierta();
const uint8_t *auth_dek();                 // nullptr con la sesión cerrada
void auth_abrir_sesion(const uint8_t dek[CLAVE_TAM]);
void auth_cerrar_sesion();                 // borra la DEK de la RAM (bloqueo, 5.7)

// --- Textos -------------------------------------------------------------------------------
size_t auth_caracteres(const char *utf8);
// Respuesta normalizada (5.3): sin espacios al principio ni al final, los de en medio de
// uno en uno y, si 'minusculas', todo en minúsculas (también Á É Í Ó Ú Ü Ñ).
// false si queda vacía o no cabe en 'out'.
bool auth_normalizar_respuesta(const char *in, bool minusculas, char *out, size_t n);

enum ErrorClave : uint8_t {
    CLAVE_VALIDA = 0,
    CLAVE_CORTA,             // menos de AUTH_MIN_CONTRASENA caracteres
    CLAVE_LARGA,             // más de AUTH_MAX_CONTRASENA caracteres
    CLAVE_NO_COINCIDEN,      // la repetición no es igual
};
ErrorClave auth_validar_nueva(const char *clave, const char *repetida);

// --- Trabajos (tarea de fondo) -----------------------------------------------------------
struct DatosPreguntas {
    uint8_t num;                                     // 1..3
    bool minusculas;                                 // respuestas sin distinguir mayúsculas
    char texto[CAB_MAX_PREGUNTAS][CAB_TXT_PREGUNTA];
    char respuesta[CAB_MAX_PREGUNTAS][AUTH_RESP_MAX];   // YA normalizadas
};

// Asistente inicial: lo calcula todo en la RAM (no escribe en la tarjeta).
struct TrabajoCrear {
    // entrada
    char contrasena[AUTH_TXT_MAX];
    char coaccion[AUTH_TXT_MAX];         // "" = sin código de coacción
    DatosPreguntas preg;
    uint32_t iteraciones;                // 0 = calibrar para ~2,5 s (las pruebas fijan otra N)
    // salida
    volatile uint8_t paso, pasos;        // progreso para la pantalla
    bool ok;
    uint32_t iter_por_s;
    char codigo[CODIGO_REC_TXT];         // código de recuperación: se enseña UNA vez
    CabeceraClaves cab;
    uint8_t dek[CLAVE_TAM];
    // guardar
    bool ya_habia;                       // al guardar había ya una bóveda: no se toca
};
void auth_trabajo_crear(void *t);          // TrabajoCrear
void auth_trabajo_guardar_nueva(void *t);  // TrabajoCrear ya calculado -> tarjeta
void auth_crear_borrar(TrabajoCrear *t);   // borra de la RAM contraseñas, código y claves

// Un intento de contraseña. K = PBKDF2(entrada, sal maestra) UNA vez (5.5):
//  - desenvuelve la DEK          -> CLAVE_OK
//  - es el código de coacción    -> se destruyen las cabeceras, se aparta el resto para
//    borrarlo en segundo plano y se crea una bóveda vacía que se abre con ese código.
//    También devuelve CLAVE_OK (con la DEK de la bóveda vacía): nada lo delata.
//  - nada                         -> CLAVE_MAL
struct TrabajoEntrar {
    char entrada[AUTH_TXT_MAX];          // se borra en cuanto se usa
    bool vincular;                       // tras entrar, poner la MAC de este T-Deck (5.6)
    ResultadoClave res;
    bool coaccion;                       // (solo para saber qué limpiar después)
    uint8_t cabecera_ok : 1;             // el HMAC de la cabecera cuadra (nadie la tocó)
    uint8_t antes : 2;                   // (V9) copia antes de cambiar de formato: AuthAntes (mismo byte)
    uint8_t dek[CLAVE_TAM];
};
void auth_trabajo_entrar(void *t);
// (V9, 7.1) Al entrar, antes de escribir nada: si la bóveda es de un formato más viejo, la copia de antes.
enum AuthAntes : uint8_t { ANTES_NADA = 0, ANTES_HECHA, ANTES_FALLO };

struct TrabajoRecuperar {
    char codigo[AUTH_CODIGO_MAX];        // tal como se tecleó
    bool ok;
    uint8_t cabecera_ok : 1;
    uint8_t antes : 2;                   // (V9) AuthAntes (mismo byte que cabecera_ok)
    uint8_t dek[CLAVE_TAM];
};
void auth_trabajo_recuperar(void *t);

struct TrabajoPregunta {
    uint8_t indice;
    char respuesta[AUTH_RESP_MAX];       // tal como se tecleó (se normaliza aquí)
    bool ok;
};
void auth_trabajo_pregunta(void *t);

// Cambiar la cabecera con la DEK ya abierta: contraseña nueva (tras el código de
// recuperación o desde Configuración), coacción (se rehace siempre que cambia la contraseña,
// 5.5), preguntas nuevas (cabecera manipulada o Configuración), código de recuperación nuevo
// (Configuración, Fase 6) y la MAC de este T-Deck.
struct TrabajoActualizar {
    bool con_contrasena, con_coaccion, con_preguntas, con_codigo;
    char contrasena[AUTH_TXT_MAX];
    char coaccion[AUTH_TXT_MAX];         // "" = quitar el código de coacción
    DatosPreguntas preg;
    char codigo[CODIGO_REC_TXT];         // el código de recuperación nuevo (ya enseñado y comprobado)
    uint8_t dek[CLAVE_TAM];
    bool ok;
    bool coaccion_es_clave;              // el código de coacción abre la bóveda: no vale
    // (V8) La pública de las grabaciones que apuntó este T-Deck (NVS "xpub"), para reparar una cabecera a la que
    // le cambiaron la pública. x25519_nuevo: no se pudo y el par se cambió por uno nuevo.
    bool con_xpub;
    uint8_t xpub[32];
    bool x25519_nuevo;
};
void auth_trabajo_actualizar(void *t);
void auth_actualizar_borrar(TrabajoActualizar *t);
// Lo mismo, sobre una cabecera en la RAM y sin guardarla (lo usan el trabajo de arriba y las
// pruebas, con una cabecera de prueba). No pone la MAC.
bool auth_aplicar_cambios(CabeceraClaves *c, TrabajoActualizar *t);

// Comprobar la contraseña maestra con la sesión abierta, antes de un cambio de seguridad en
// Configuración (Fase 6). Cuenta como intento (5.2): quien llama hace auth_contar_intento()
// ANTES y auth_intento_correcto() si sale bien. El código de coacción aquí NO vale (no abre la
// sesión de verdad) y no destruye nada: es una contraseña incorrecta más.
struct TrabajoComprobar {
    char entrada[AUTH_TXT_MAX];          // se borra en cuanto se usa
    bool ok;
};
void auth_trabajo_comprobar(void *t);
// El núcleo, sobre una cabecera cualquiera: ¿'entrada' desenvuelve exactamente 'dek_sesion'?
bool auth_comprobar_en(const CabeceraClaves &c, const char *entrada, const uint8_t dek_sesion[CLAVE_TAM]);

// Borrado criptográfico (5.4): cabeceras sobrescritas con el TRNG y /carpeta_segura borrada.
// También para "Empezar de cero" con la cabecera dañada. Nada fuera de /carpeta_segura.
struct TrabajoBorrar { bool ok; };
void auth_trabajo_autodestruir(void *t);
// Lo apartado por la coacción (/carpeta_segura/borrando), en segundo plano.
void auth_trabajo_borrar_apartado(void *t);
bool auth_hay_apartado();
