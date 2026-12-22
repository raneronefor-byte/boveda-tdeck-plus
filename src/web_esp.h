// web_esp.h — Lo de Transferir por la web que es del aparato: el certificado del HTTPS,
// el punto de acceso Wi-Fi propio y el servidor HTTPS. Lo que se calcula está en web.h (probado en la Pi);
// lo que se enseña y la bóveda, en ui_transferir.cpp.
//
// Tareas:
//  - «control» (núcleo 1): enciende y apaga, en este orden:
//      1. semilla del generador (cripto_drbg_armar) con la radio APAGADA;
//      2. solo con https: búferes grandes de mbedTLS a la PSRAM (decisión técnica);
//      3. cripto_aviso_wifi(true), WiFi.persistent(false), punto de acceso WPA2 con 1 conexión como mucho;
//      4. servidor web: http en el puerto 80 (lo de por defecto) o https en
//         el 443 (TLS de esp-tls con nuestra copia del certificado y la clave);
//    y al apagar, al revés: servidor, radio, memoria de mbedTLS, generador; la clave se borra de la RAM.
//  - «httpd» (núcleo 1): atiende al navegador. La página sale de la memoria del programa; lo de la bóveda
//    pasa por el «puente» a la tarea de la pantalla (la base de datos solo se toca allí).
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "basedatos.h"
#include "web.h"

// --- Certificado (ECDSA P-256, autofirmado para 192.168.4.1) ------------------------------------------------
#define CERT_CLAVE_MAX 256
#define CERT_DER_MAX   1024
struct CertWeb {
    uint8_t clave[CERT_CLAVE_MAX];   // clave privada (DER): memoria que se borra
    size_t n_clave;
    uint8_t cert[CERT_DER_MAX];      // certificado (DER)
    size_t n_cert;
    uint8_t huella[32];              // SHA-256 del certificado (la que enseña el navegador)
};
// Clave nueva y certificado autofirmado (CN y SAN 192.168.4.1; SAN también como nombre DNS, para quien no
// mire las IP). Usa el TRNG: con la radio apagada (en la tarea de fondo). 'c' en memoria que se borra.
bool web_cert_crear(CertWeb *c);
// ¿Se leen los dos, la clave es la del certificado (P-256) y vale para 192.168.4.1? Calcula la huella.
bool web_cert_comprobar(CertWeb *c);
bool web_cert_de_bd(const BaseDatos &bd, CertWeb *c);   // base64 de la bóveda -> DER (y comprobar)
bool web_cert_a_bd(const CertWeb &c, BaseDatos &bd);    // false sin memoria (bd sin tocar)
// Certificado en PEM (para que el «navegador» de las pruebas lo use como raíz). false si no cabe.
bool web_cert_pem(const CertWeb &c, char *out, size_t n);

// --- Servidor --------------------------------------------------------------------------------------------
enum EstadoServidor : uint8_t { SRV_APAGADO = 0, SRV_ENCENDIENDO, SRV_ENCENDIDO, SRV_APAGANDO };
struct ConfigServidor {
    char ssid[WEB_SSID_TXT];
    char wpa[WEB_WPA_TXT];
    bool https;            // false: http (puerto 80, sin certificado); true: https (443)
    const CertWeb *cert;   // solo con https; se copia al encender
};
bool web_srv_encender(const ConfigServidor &c);   // false si ya está encendido o no se puede lanzar
void web_srv_apagar();                            // pide apagar (no espera: mirar web_srv_estado())
EstadoServidor web_srv_estado();
const char *web_srv_error();                      // por qué no se encendió ("" si bien)
uint32_t web_srv_ult_peticion();                  // millis() de la última petición del navegador
uint32_t web_srv_peticiones();                    // cuántas desde que se encendió
int web_srv_clientes();                           // móviles conectados al punto de acceso
enum EstadoAp : uint8_t { AP_NADIE = 0, AP_SIN_DIRECCION, AP_LISTO };
EstadoAp web_srv_ap(int *rssi = nullptr);         // ¿quien se ha conectado tiene ya su dirección? (y su señal, dBm)
// 20 s conectado y sin dirección (se dice una vez): 1 = su petición no llega; 2 = llega, pero no acepta la respuesta.
uint8_t web_srv_aviso_ap();
uint32_t web_srv_dhcp_directas();                 // respuestas DHCP directas enviadas desde que se encendió
uint32_t web_srv_interna_min();                   // RAM interna libre mínima desde que se encendió
uint32_t web_srv_interna_antes();                 // RAM interna libre justo antes de encender
uint32_t web_srv_pila_control_min();              // pila libre mínima (bytes) de la tarea que enciende y apaga
uint32_t web_srv_pila_httpd_min();                // y de la que atiende al navegador (0 = no atendió nada)

// --- Puente con la tarea de la pantalla -------------------------------------------------------------------
struct PeticionWeb {
    bool post;
    char ruta[48];
    char query[96];
    bool con_token;
    uint8_t token[WEB_SESION_TAM];
    char *cuerpo;    // memoria que se borra, con un 0 al final (nullptr si no hay)
    size_t n;
    // La respuesta (la rellena la pantalla):
    int estado;
    char *resp;      // memoria que se borra (mem_reservar); nullptr = «sin memoria»
    size_t n_resp;
    bool texto;      // true: text/plain (un archivo que se baja); false: JSON
    char disposicion[480];   // Content-Disposition ("" = ninguna)
    // Respuesta por trozos (una grabación en .wav, 0.7.8): si 'trozo' no es nullptr, en vez de 'resp' la tarea del
    // servidor pide trozos (0 = fin) y los envía según llegan (sin tener nunca el archivo entero en la RAM). Al
    // terminar, o si no se llega a enviar, llama a 'fin' (que borra de la RAM la subclave y lo descifrado).
    size_t (*trozo)(void *ctx, const uint8_t **datos, bool *error);
    void (*fin)(void *ctx);
    void *ctx;
    const char *tipo;   // tipo del contenido de los trozos ("audio/wav")
};
// La pantalla atiende una petición: rellena la respuesta y llama a web_srv_responder() (enseguida o cuando
// termine de guardar). Hasta entonces no llega otra.
typedef void (*AtenderWeb)(PeticionWeb &p);
void web_srv_bucle(AtenderWeb atender);   // en cada vuelta de la tarea de la pantalla
void web_srv_responder();
bool web_srv_atendiendo();                // hay una petición a medias (p. ej. guardando)
