// web.h — Transferir por la web: todo lo que se CALCULA, sin Arduino ni LVGL, para
// probarlo en la Raspberry Pi (pruebas/prueba_web.sh) y en Diagnóstico.
//  - Nombres y claves al azar (a partir de bytes del TRNG que da quien llama): red Wi-Fi, clave WPA2,
//    contraseña web (nueva cada vez, decisión 2) y el código del QR de un solo uso.
//  - Lo que llevan los dos códigos QR (unirse al Wi-Fi y abrir la página ya identificada).
//  - Sesión (5 min sin uso) y tiempos del punto de acceso (10 min sin uso, 30 min como mucho).
//  - La API JSON de notas, contraseñas, archivos e importación del CSV de Google, sobre la BaseDatos
//    (lo que se cambia se puede deshacer si no se puede guardar en la tarjeta).
// Lo que es del aparato (Wi-Fi, HTTPS, tarjeta) está en web_esp.cpp y ui_transferir.cpp.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "basedatos.h"
#include "csv_import.h"

#define WEB_IP              "192.168.4.1"
#define WEB_SESION_MS       (5u * 60u * 1000u)    // la sesión web caduca a los 5 min sin uso
#define WEB_AP_INACTIVO_MS  (10u * 60u * 1000u)   // el punto de acceso se apaga a los 10 min sin uso...
#define WEB_AP_MAX_MS       (30u * 60u * 1000u)   // ...y a los 30 min como mucho
#define WEB_ARCHIVO_MAX     (64u * 1024u)         // archivos de texto de hasta 64 KB
#define WEB_CSV_MAX         (512u * 1024u)        // el CSV de Google (unas 4000 contraseñas)
#define WEB_JSON_MAX        (16u * 1024u)         // lo que manda el navegador al guardar una nota o contraseña
// PBKDF2 de la contraseña web (con su propia sal). Es nueva cada vez y al azar (80 bits): lo que frena
// a quien pruebe es eso y el contador de fallos de 5.2, no N (que solo la hace más lenta de probar).
#define WEB_PBKDF2_N        20000u

#define WEB_SESION_TAM  16   // bytes del código de la sesión (128 bits)
#define WEB_QR_TAM      16   // bytes del código del QR de un solo uso (128 bits)
#define WEB_SSID_AZAR   4    // bytes al azar para el nombre de la red (30 bits)
#define WEB_CLAVE_AZAR  10   // para la contraseña web (80 bits)

#define WEB_SSID_TXT    14   // "Boveda-K7P2QX"
#define WEB_WPA_TXT     64   // 5 palabras + número, como «Fácil de recordar» (utilidades.h: gen_facil; WPA2 admite 63)
#define WEB_CLAVE_TXT   20   // "abcd-efgh-ijkl-mnop"
#define WEB_CLAVE_NORM  17   // "abcdefghijklmnop"
#define WEB_QR_TXT      27   // 26 letras base32
#define WEB_SESION_TXT  33   // 32 cifras hexadecimales
#define WEB_HUELLA_TXT  96   // "AB:CD:…" (32 bytes)
#define WEB_QR_MAX      112  // lo que lleva un QR (con el 0 final; el del Wi-Fi, con la clave de palabras)

// --- Nombres y claves (base32 de la RFC 4648, sin 0, 1 ni 8: no se confunden con O, l ni B) ---------------
void web_ssid(const uint8_t azar[WEB_SSID_AZAR], char out[WEB_SSID_TXT]);
void web_clave_web(const uint8_t azar[WEB_CLAVE_AZAR], char out[WEB_CLAVE_TXT]);
// Lo que se escribe en el navegador: da igual mayúsculas, guiones y espacios (y 0/1/8 valen por o/l/b).
// false si no son 16 letras válidas.
bool web_clave_normalizar(const char *entrada, char out[WEB_CLAVE_NORM]);
void web_token_txt(const uint8_t token[WEB_QR_TAM], char out[WEB_QR_TXT]);
bool web_token_leer(const char *txt, uint8_t token[WEB_QR_TAM]);
void web_hex(const uint8_t *b, size_t n, char *out);              // minúsculas, con el 0 final (2n + 1)
bool web_hex_leer(const char *txt, uint8_t *b, size_t n);         // exactamente 2n cifras
// "AB:CD:…"; con 'por_linea' > 0, salto de línea cada 'por_linea' bytes (para la pantalla).
void web_huella_txt(const uint8_t h[32], char out[WEB_HUELLA_TXT], uint8_t por_linea);

// --- Códigos QR -------------------------------------------------------------------------------------------
// "WIFI:T:WPA;S:<red>;P:<clave>;;" (con \ delante de \ ; , : y "). false si no cabe.
bool web_qr_wifi(const char *ssid, const char *clave, char *out, size_t n);
// "http://192.168.4.1/#t=<código>" (o https://, según el modo): tras '#', el navegador no lo manda en la
// petición ni lo deja en el Referer; la página lo lee, entra con él una vez y lo quita de la barra de direcciones.
bool web_qr_pagina(const char token_txt[WEB_QR_TXT], bool https, char *out, size_t n);
// La dirección para escribirla a mano: "http://192.168.4.1" o "https://192.168.4.1".
const char *web_direccion(bool https);

// --- Base64 (el certificado se guarda así en la bóveda) ------------------------------------------------------
size_t web_b64_tam(size_t n);                                         // letras (sin el 0 final)
bool web_b64_codificar(const uint8_t *in, size_t n, char *out, size_t max);   // con el 0 final
bool web_b64_decodificar(const char *in, uint8_t *out, size_t max, size_t *n);

// --- Cabecera Authorization: "Bearer <32 cifras hex>" ---------------------------------------------------------
bool web_bearer(const char *cabecera, uint8_t token[WEB_SESION_TAM]);

// --- Sesión y tiempos ---------------------------------------------------------------------------------------
struct SesionWeb {
    bool abierta = false;
    uint8_t token[WEB_SESION_TAM] = {0};
    uint32_t ult_uso = 0;   // ms
};
enum EstadoSesion : uint8_t { SES_VALIDA = 0, SES_NINGUNA, SES_CADUCADA, SES_OTRA };
// Comprueba el código (en tiempo constante) y la caducidad. Si vale, cuenta como uso. Si caducó, la cierra.
EstadoSesion web_sesion_comprobar(SesionWeb &s, const uint8_t token[WEB_SESION_TAM], uint32_t ahora_ms);
void web_sesion_abrir(SesionWeb &s, const uint8_t token[WEB_SESION_TAM], uint32_t ahora_ms);
void web_sesion_cerrar(SesionWeb &s);                                  // borra el código
uint32_t web_sesion_quedan_ms(const SesionWeb &s, uint32_t ahora_ms);  // 0 si cerrada o caducada

enum MotivoApagado : uint8_t { WA_SEGUIR = 0, WA_INACTIVO, WA_MAXIMO };
MotivoApagado web_ap_apagar(uint32_t inicio_ms, uint32_t ult_uso_ms, uint32_t ahora_ms);
uint32_t web_ap_quedan_ms(uint32_t inicio_ms, uint32_t ult_uso_ms, uint32_t ahora_ms);

// --- Respuestas ---------------------------------------------------------------------------------------------
struct RespuestaWeb {
    int estado = 200;
    char *cuerpo = nullptr;   // memoria que se borra al soltarla (lleva datos descifrados)
    size_t n = 0;
};
void web_respuesta_soltar(RespuestaWeb &r);
bool web_error(RespuestaWeb &r, int estado, const char *msg);   // {"error":"…"}
bool web_ok(RespuestaWeb &r, uint32_t id = 0);                   // {"ok":true[,"id":N]}

// --- Deshacer (si la tarjeta no deja guardar, la RAM vuelve a como estaba) ------------------------------------
enum OpWeb : uint8_t {
    OW_NADA = 0, OW_NOTA_NUEVA, OW_NOTA_CAMBIO, OW_NOTA_BORRADA, OW_ENT_NUEVA, OW_ENT_CAMBIO, OW_ENT_BORRADA,
    OW_CSV, OW_ARCH_NUEVO, OW_ARCH_BORRADO
};
struct DeshacerWeb {
    OpWeb op = OW_NADA;
    size_t idx = 0;          // posición de lo cambiado o borrado; en las altas, cuántas había antes
    uint32_t siguiente = 1;  // bd.siguiente antes del cambio
    Nota nota;
    Entrada ent;
    ArchivoBd arch;          // el borrado (su fid dice qué archivo quitar de la tarjeta tras guardar)
};
void web_deshacer(BaseDatos &bd, DeshacerWeb &d);
void web_olvidar(DeshacerWeb &d);   // guardado bien: fuera de la RAM lo que se guardaba para deshacer

// --- La API (todo menos entrar/salir y subir/bajar el contenido de un archivo, que son del aparato) ---------
struct PeticionApi {
    bool post;
    const char *ruta;     // "/api/notas"
    const char *query;    // "id=12" ("" si no hay)
    const char *cuerpo;   // JSON (o el CSV en /api/csv)
    size_t n;
    uint32_t ahora_unix;  // 0 si la hora no es fiable
};
enum ResultadoApi : uint8_t { API_RESPONDER = 0, API_GUARDAR };
// API_GUARDAR: 'bd' ha cambiado y 'r' lleva la respuesta para cuando se guarde; si no se puede guardar,
// web_deshacer(bd, d) y responder un error.
ResultadoApi web_api(BaseDatos &bd, const PeticionApi &p, RespuestaWeb &r, DeshacerWeb &d);
uint32_t web_query_id(const char *query);   // "id=12" -> 12 (0 si no hay)

// --- Archivos ----------------------------------------------------------------------------------------------
// Cuerpo de una subida: el nombre del archivo, un salto de línea y el contenido. Comprueba el nombre
// (1 a 80 caracteres, sin / \ ni caracteres de control, terminado en .txt, .md o .csv), el tamaño (hasta
// 64 KB) y que sea texto (UTF-8 válido y sin ceros). 'error' explica por qué no (para el navegador).
bool web_subida_leer(const char *cuerpo, size_t n, char *nombre, size_t n_nombre, const char **datos, size_t *n_datos,
                     const char **error);
// Añade al índice (con su deshacer). false si no caben más (BD_MAX_ARCHIVOS) o no hay memoria.
bool web_archivo_anadir(BaseDatos &bd, const char *nombre, uint32_t tam, const char *fid, uint32_t ahora_unix,
                        DeshacerWeb &d);
// Cabecera Content-Disposition para bajarlo: attachment; filename="…"; filename*=UTF-8''…
void web_disposicion(const char *nombre, char *out, size_t n);

// --- Entrar (/api/entrar) -------------------------------------------------------------------------------------
// Cuerpo: {"clave":"…"} (la contraseña web) o {"qr":"…"} (el código del QR de un solo uso).
// ENT_MAL: no se entiende (400, no cuenta como intento). Con ENT_CLAVE/ENT_QR, 'valido' = false si no tiene
// el formato (16 letras base32 / 26 letras): cuenta como intento fallido igual (no se compara nada).
enum TipoEntrar : uint8_t { ENT_MAL = 0, ENT_CLAVE, ENT_QR };
TipoEntrar web_entrar_leer(const char *cuerpo, size_t n, char clave[WEB_CLAVE_NORM], uint8_t qr[WEB_QR_TAM],
                           bool *valido);
bool web_entrar_ok(RespuestaWeb &r, const uint8_t token[WEB_SESION_TAM]);   // {"token":"<hex>","sesion_s":300}
// 401 {"error":"Contraseña incorrecta (fallos: 2 de 10).","fallos":2,"limite":10}
bool web_entrar_mal(RespuestaWeb &r, bool qr, uint16_t fallos, uint16_t limite);
// 429 {"error":"Espera 5 s para volver a intentarlo.","espera_s":5}
bool web_espera(RespuestaWeb &r, uint32_t ms);

// --- Entrar aprobando en el T-Deck -------------------------------------------------------------
// El navegador pide permiso (/api/pedir) y recibe un código de petición y un número de 4 cifras; el T-Deck enseña
// el mismo número con «¿Dejar entrar? Sí / No». El navegador pregunta cada segundo (/api/pedido) hasta saberlo.
// Una petición a la vez; caduca a los WEB_APR_CADUCA_MS y vale una sola vez. WEB_APR_MAX_RECHAZOS «No» seguidos:
// no se aceptan peticiones durante WEB_APR_BLOQUEO_MS.
#define WEB_APR_CADUCA_MS    (60u * 1000u)
#define WEB_APR_MAX_RECHAZOS 3
#define WEB_APR_BLOQUEO_MS   (5u * 60u * 1000u)
#define WEB_APR_AZAR         (WEB_SESION_TAM + 4)   // bytes al azar de una petición: su código y el número
enum EstadoApr : uint8_t { APR_NINGUNA = 0, APR_ESPERA, APR_APROBADA, APR_RECHAZADA };
struct Aprobacion {
    EstadoApr estado = APR_NINGUNA;
    uint8_t id[WEB_SESION_TAM] = {};   // código de la petición (lo guarda el navegador)
    uint16_t numero = 0;               // 0..9999 (se enseña con 4 cifras)
    uint32_t desde_ms = 0;
    uint8_t rechazos = 0;              // «No» seguidos
    uint32_t bloqueo_hasta = 0;        // 0 = sin bloqueo
};
enum ResPedir : uint8_t { PEDIR_OK = 0, PEDIR_OCUPADO, PEDIR_BLOQUEADO };
// Nueva petición con 'azar' (WEB_APR_AZAR bytes del generador). PEDIR_BLOQUEADO: '*espera_ms' lo que falta.
ResPedir web_apr_pedir(Aprobacion &a, const uint8_t azar[WEB_APR_AZAR], uint32_t ahora, uint32_t *espera_ms);
// La que está esperando la respuesta del T-Deck (false si no hay o ya caducó: entonces se olvida).
bool web_apr_pendiente(Aprobacion &a, uint32_t ahora);
// «Sí» o «No» en el T-Deck. false si ya no había ninguna esperando.
bool web_apr_responder(Aprobacion &a, bool si, uint32_t ahora);
// Lo que pregunta el navegador con su código. APR_APROBADA solo se devuelve UNA vez (luego se olvida: hay que
// abrir la sesión en ese momento); APR_RECHAZADA, también una vez. APR_NINGUNA: no es la suya, caducó o ya se usó.
EstadoApr web_apr_consultar(Aprobacion &a, const uint8_t id[WEB_SESION_TAM], uint32_t ahora);
void web_apr_olvidar(Aprobacion &a);   // al apagar Transferir (deja el bloqueo a cero también)
// Cuerpo de /api/pedido: {"pide":"<32 cifras hex>"}. false si no se entiende.
bool web_apr_leer(const char *cuerpo, size_t n, uint8_t id[WEB_SESION_TAM]);
// 200 {"pide":"<hex>","numero":"0427","caduca_s":60}
bool web_apr_respuesta_pedir(RespuestaWeb &r, const Aprobacion &a);
// 200 {"espera":true} mientras el T-Deck no responde.
bool web_apr_respuesta_espera(RespuestaWeb &r);
// 200 {"aprobar":true|false}: cómo se entra en este T-Deck (lo pregunta la página al abrirse; no hace falta sesión).
bool web_respuesta_modo(RespuestaWeb &r, bool aprobar);

// --- Respuesta DHCP directa ----------------------------------------------------------------------------------
// El servidor DHCP de ESP-IDF contesta en difusión, y por radio la difusión va sin confirmar ni repetir: si el
// aparato no la oye, se queda sin dirección. La misma respuesta se envía además directa a quien la pidió (con
// confirmación y repeticiones, como el resto). 'marco' tiene DHCP_CABECERAS bytes libres y detrás la respuesta de
// 'n' bytes: rellena las cabeceras Ethernet, IP y UDP. false si no es una respuesta DHCP a una dirección Ethernet.
#define DHCP_CABECERAS 42
bool web_dhcp_marco(uint8_t *marco, size_t n, const uint8_t mac_ap[6], const uint8_t ip_ap[4]);

// --- La página (web/index.html, app.js y estilo.css, metidas en el programa por web/generar_web.py) ---------
// "/", "/index.html", "/app.js" y "/estilo.css" -> sus bytes y su tipo. nullptr si no existe (web_pagina.cpp).
const uint8_t *web_archivo_pagina(const char *ruta, size_t *n, const char **tipo);
