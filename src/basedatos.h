// basedatos.h — Base de datos de la bóveda: notas, contraseñas y,
// desde la Fase 5 (versión 2), lo que guardan las Utilidades: notas por día del calendario,
// lugares del GPS, cuentas de los códigos TOTP y el historial de la calculadora. Desde la Fase 6
// (versión 3), las redes Wi-Fi autorizadas (con su contraseña: solo aquí, cifradas) y
// los ajustes del Wi-Fi y del tiempo. Desde la Fase 7 (versión 4), el índice de los archivos subidos
// por Transferir (7.1: en la tarjeta solo van ids al azar) y el certificado de su HTTPS (7.6).
// En la tarjeta es un JSON (ArduinoJson 7.4.3) DENTRO del contenedor cifrado
// /carpeta_segura/boveda.bvd (boveda.h: AES-256-GCM, escritura atómica y 3 copias).
// En la RAM, cada texto vive en memoria que se borra al liberarse (memoria.h), y todo texto
// que llega de la tarjeta se sanea (UTF-8 válido) antes de enseñarse.
// Orden alfabético en español (la ñ después de la n) y búsqueda sin tildes.
// Sin Arduino ni LVGL: se prueba en la Raspberry Pi (pruebas/prueba_bd.sh).
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <vector>
#include "memoria.h"   // VectorSeguro: las listas también van a la PSRAM
#include "utilidades.h"   // OpcionesGen (las opciones del generador)

// Versión 2 (Fase 5): añade "dias", "lugares", "totp" y "calc". Versión 3 (Fase 6): "redes" y "aj"
// (ajustes del Wi-Fi y del tiempo). Versión 4 (Fase 7): "arch" (archivos) y "web" (certificado de
// Transferir). Versión 5 (2026-12-06): cada contraseña dice si vino del CSV de Google
// ("g":1) o es suya. Se leen también las anteriores; un firmware viejo, al ver una más nueva, no abre ni
// escribe encima (BD_VERSION_NUEVA): no se pierde nada.
// También en la versión 5 (desde la 0.7.6): "gen", las opciones del generador de contraseñas (opcional: sin
// él, las de por defecto).
// Versión 6 (0.7.8, la Grabadora de voz): "grab", el índice de las grabaciones, y en "aj" su volumen ("gv") y
// la sensibilidad del micrófono ("gs"). Sube la versión para que un firmware anterior no abra la bóveda y, al
// guardar, se deje fuera el índice (las grabaciones se quedarían en la tarjeta sin nombre ni forma de oírlas).
// Versión 7 (0.7.12, V3: escribir por USB): cada contraseña puede llevar la nueva aún sin
// confirmar ("pp") y el historial de las antiguas ("h"). Sube la versión para que un firmware anterior no abra
// la bóveda ni, al guardar, deje fuera la pendiente y el historial.
#define BD_VERSION       7
#define BD_MAX_NOTAS     2000
#define BD_MAX_ENTRADAS  5000
// Caracteres como mucho (los campos no dejan escribir más; al cargar se recorta).
#define BD_MAX_TITULO      80
#define BD_MAX_TEXTO       4000
#define BD_MAX_WEB         200
#define BD_MAX_NOMBRE      60
#define BD_MAX_USUARIO     120
#define BD_MAX_CLAVE       120
#define BD_MAX_NOTA_CLAVE  500
#define BD_MAX_HISTORIAL   5     // contraseñas antiguas que se recuerdan de cada cuenta
// Utilidades (Fase 5)
#define BD_MAX_DIAS        3660
#define BD_MAX_LUGARES     300
#define BD_MAX_TOTP        100
#define BD_MAX_TEXTO_DIA   1000
#define BD_MAX_NOMBRE_UT   60
#define BD_MAX_SECRETO     128
#define BD_MAX_CALC        100   // operaciones del historial de la calculadora (las más viejas salen)
#define BD_MAX_EXPR        100   // caracteres de una operación (lo que deja escribir su campo)
#define BD_MAX_RESULTADO   40
#define BD_COLORES         8
// Wi-Fi (Fase 6)
#define BD_MAX_REDES       20    // = NET_MAX_REDES (net.h)
#define BD_MAX_SSID        32    // bytes (lo que admite el Wi-Fi)
#define BD_MAX_CLAVE_WIFI  64    // bytes (63 caracteres, o 64 cifras hexadecimales)
#define BD_SITIO_MAX       64   // bytes del "sitio" con que se agrupan las webs
// Transferir (Fase 7)
#define BD_MAX_ARCHIVOS    200
#define BD_MAX_NOMBRE_ARCH 80    // caracteres del nombre de un archivo
#define BD_ARCH_FID        16    // cifras hexadecimales del nombre en la tarjeta (64 bits al azar)
#define BD_MAX_WEB_B64     4096  // caracteres del certificado o de su clave (DER en base64)
// Grabadora de voz (0.7.8)
#define BD_MAX_GRABACIONES 200
#define BD_MAX_NOMBRE_GRAB 60    // caracteres del nombre de una grabación

// Texto que se borra de la RAM al cambiarlo o liberarlo. Vacío = sin memoria reservada.
class Texto {
public:
    Texto() = default;
    ~Texto() { liberar(); }
    Texto(const Texto &) = delete;
    Texto &operator=(const Texto &) = delete;
    Texto(Texto &&o) noexcept : p_(o.p_) { o.p_ = nullptr; }
    Texto &operator=(Texto &&o) noexcept;
    // Copia como mucho 'max_car' caracteres de 's' y la sanea (UTF-8 válido). false sin memoria.
    bool poner(const char *s, size_t max_car);
    const char *c() const { return p_ ? p_ : ""; }
    bool vacio() const { return !p_ || !p_[0]; }
    void liberar();

private:
    char *p_ = nullptr;
};

struct Nota {
    uint32_t id = 0;
    uint32_t mod = 0;     // hora Unix del último cambio (0 = sin hora fiable)
    uint8_t color = 0;    // 0..BD_COLORES-1
    Texto titulo, texto;
};

// De dónde viene una contraseña: dos grupos que no se mezclan en la lista.
//  - ORIGEN_MIA: las que escribe el usuario (en el T-Deck, en la web o desde el generador).
//  - ORIGEN_GOOGLE: las importadas del CSV de Google (csv_import). Se pueden borrar todas de golpe.
// Al abrir una base de datos de antes de la versión 5, todas pasan a ORIGEN_GOOGLE (hasta
// entonces venían del CSV; las propias se pasan a «Mías» con «Pasar a Mis contraseñas»).
enum OrigenEntrada : uint8_t { ORIGEN_MIA = 0, ORIGEN_GOOGLE = 1 };
#define BD_TODAS (-1)   // para las listas: las de los dos grupos

// Contraseña antigua de una cuenta (V3).
struct ClaveVieja {
    uint32_t fecha = 0;   // hora Unix de cuando se dejó de usar (0 = sin hora fiable)
    Texto clave;
};

// Una contraseña: web + usuario + contraseña (+ nombre y nota, opcionales). Las de la misma
// web (el mismo "sitio") se agrupan en la lista: varios usuarios por web.
// Desde la versión 7 (V3): 'pendiente' es la nueva de «Cambiar la contraseña en la web» mientras
// no se confirma (vacía = no hay cambio en marcha), e 'historial' las antiguas, la más reciente primero
// (BD_MAX_HISTORIAL como mucho).
struct Entrada {
    uint32_t id = 0;
    uint32_t mod = 0;
    uint8_t origen = ORIGEN_MIA;
    Texto web, nombre, usuario, clave, nota;
    Texto pendiente;
    VectorSeguro<ClaveVieja> historial;
};

// Copia de verdad (memoria nueva, que se borra al liberarse) de toda la entrada: para poder deshacer un cambio
// que se hace sobre la propia entrada. false sin memoria ('dst' puede quedar a medias: no usarla).
bool bd_copiar_entrada(Entrada &dst, const Entrada &src);
// Pone 'clave' la primera del historial de 'e' con su fecha. Si ya estaba, se quita la repetida; si pasan de
// BD_MAX_HISTORIAL, sale la más vieja. Una clave vacía no se apunta. false sin memoria (no cambia nada).
bool bd_historial_anadir(Entrada &e, const char *clave, uint32_t fecha);
// Para guardar una entrada editada ('nueva', hecha con lo que hay en el editor o en la web) en lugar de 'vieja':
// le copia (de verdad) la pendiente y el historial de 'vieja' y, si la contraseña cambió, apunta la antigua en el
// historial con la fecha 'ahora' («cualquier cambio de contraseña guarda la antigua», 6.3). Si la contraseña
// nueva es la pendiente, la pendiente se quita: ya está confirmada. 'vieja' no se toca (sirve para deshacer).
// false sin memoria (entonces no se debe guardar 'nueva').
bool bd_heredar(Entrada &nueva, const Entrada &vieja, uint32_t ahora);
// «Confirmar cambio» (6.3): la pendiente pasa a ser la contraseña y la antigua va al historial con la fecha
// 'ahora'. false si no hay pendiente o no hay memoria (entonces no cambia nada).
bool bd_confirmar_pendiente(Entrada &e, uint32_t ahora);

// Nota de un día del calendario (6.2.2).
struct NotaDia {
    uint32_t id = 0;
    uint32_t fecha = 0;   // AAAAMMDD
    uint32_t mod = 0;
    Texto texto;
};

// Lugar guardado (6.2.3): coordenadas en diezmillonésimas de grado (enteros: sin redondeos de
// coma flotante al pasar por el JSON).
struct Lugar {
    uint32_t id = 0;
    uint32_t mod = 0;
    int32_t lat_e7 = 0, lon_e7 = 0;
    Texto nombre;
};

// Cuenta de códigos de verificación (6.2.5). El secreto (base32) es tan delicado como una
// contraseña: solo vive en la bóveda cifrada y en memoria que se borra.
struct CuentaOtp {
    uint32_t id = 0;
    uint32_t mod = 0;
    uint8_t digitos = 6, periodo = 30, alg = 0;   // alg: 0 SHA-1, 1 SHA-256, 2 SHA-512
    Texto nombre, secreto;
};

// Una línea del historial de la calculadora (6.2.1): la operación y su resultado, tal cual se ven.
// Va cifrada en la bóveda: no se borra al bloquear ni al
// reiniciar, solo con «Borrar historial» (con confirmación).
struct OperacionCalc {
    Texto expr, res;
};

// Red Wi-Fi autorizada: el T-Deck solo se conecta a estas. La contraseña solo vive
// aquí (cifrada en la bóveda) y en memoria que se borra.
struct RedWifi {
    uint32_t id = 0;
    uint32_t mod = 0;
    Texto ssid, clave;   // clave vacía = red abierta
};

// Archivo de texto subido desde Transferir (7.6). El contenido va cifrado (contenedor CONT_ARCHIVO) en
// <carpeta de la bóveda>/archivos/<fid>.bva: en la tarjeta solo se ve ese id al azar; el nombre de
// verdad y el tamaño solo están aquí, dentro de la bóveda cifrada (7.1).
struct ArchivoBd {
    uint32_t id = 0;
    uint32_t mod = 0;
    uint32_t tam = 0;                 // bytes
    char fid[BD_ARCH_FID + 1] = "";   // 16 cifras hexadecimales en minúscula
    Texto nombre;
};
// ¿Es 'fid' un id de archivo válido (16 cifras hexadecimales en minúscula)?
bool bd_fid_valido(const char *fid);

// Grabación de voz. El audio va cifrado en flujo (7.3, flujo.h) en
// <carpeta de la bóveda>/grabaciones/<fid>.bvg; el nombre, la fecha y la duración solo están aquí.
// GRAB_GRABANDO: se está grabando (se guarda así al empezar). Si al abrir la bóveda sigue así es que se cortó
// la luz: se cierra con lo grabado hasta entonces (7.3) y queda «recuperada».
enum EstadoGrab : uint8_t { GRAB_LISTA = 0, GRAB_GRABANDO = 1 };
struct GrabacionBd {
    uint32_t id = 0;
    uint32_t fecha = 0;               // hora Unix del principio (0 = sin hora fiable)
    uint32_t bytes = 0;               // bytes de audio (16 kHz, 16 bits: 32 000 por segundo)
    uint8_t estado = GRAB_LISTA;
    uint8_t recuperada = 0;           // 1 = se cerró tras un corte de luz
    uint16_t nivel = 0;               // nivel de la voz al grabar (grabadora.h, v0.7.10; 0 = de antes: tal cual)
    char fid[BD_ARCH_FID + 1] = "";
    Texto nombre;
};

struct BaseDatos {
    VectorSeguro<Nota> notas;
    VectorSeguro<Entrada> entradas;
    VectorSeguro<NotaDia> dias;
    VectorSeguro<Lugar> lugares;
    VectorSeguro<CuentaOtp> totp;
    VectorSeguro<OperacionCalc> calc;   // la más vieja primero
    VectorSeguro<RedWifi> redes;        // Fase 6
    VectorSeguro<ArchivoBd> archivos;   // Fase 7 (Transferir)
    VectorSeguro<GrabacionBd> grabaciones;   // 0.7.8 (Grabadora), la más vieja primero
    // Certificado del HTTPS de Transferir (7.6): clave privada y certificado en DER, en base64. Vacíos =
    // aún no hay (se crea al encender Transferir o en Configuración → Seguridad).
    Texto web_clave, web_cert;
    // Transferir (7.6): 0 = http (por defecto), 1 = https.
    uint8_t web_https = 0;
    // Cómo se entra en la web de Transferir: 0 = con contraseña (y QR), 1 = aprobando en el T-Deck.
    // Va en "aj" como "wa" (opcional: sin él, con contraseña). No sube la versión: un firmware anterior lo ignora y,
    // si guarda, solo vuelve a «con contraseña».
    uint8_t web_aprobar = 0;
    // «Utilidades sin bloqueo» (V7): 1 = pasado el bloqueo automático en Utilidades, la bóveda se cierra por detrás
    // y se sigue allí sin contraseña. En "aj" como "ul" (opcional: sin él, apagada; no sube la versión).
    uint8_t util_libre = 0;
    uint8_t wifi_preguntar = 0;         // 1 = preguntar antes de conectarse (si no, se conecta solo)
    uint32_t tiempo_lugar = 0;          // 0 = la posición del GPS; si no, el id de un lugar guardado
    // Opciones del generador (Utilidades, «Sugerir» y la web): se guardan con
    // lo siguiente que se guarde.
    OpcionesGen gen;
    // Grabadora (0.7.8): volumen del altavoz (0..10) y sensibilidad del micrófono (0 baja, 1 media, 2 alta).
    uint8_t grab_vol = 6, grab_sens = 1;
    uint32_t siguiente = 1;   // próximo id
    void vaciar();            // todo fuera de la RAM (borrado)
    uint32_t nuevo_id();
    int indice_nota(uint32_t id) const;      // -1 si no está
    int indice_entrada(uint32_t id) const;
    int indice_dia(uint32_t fecha) const;      // por fecha (AAAAMMDD): una nota por día
    int indice_lugar(uint32_t id) const;
    int indice_totp(uint32_t id) const;
    int indice_red(uint32_t id) const;
    int indice_red_ssid(const char *ssid) const;   // por nombre (-1 si no está)
    int indice_archivo(uint32_t id) const;
    int indice_grabacion(uint32_t id) const;
};

// Añade una operación al final del historial de la calculadora; si ya había BD_MAX_CALC, sale la
// más vieja. false si falta algo o no hay memoria (entonces no cambia nada).
bool bd_anadir_calc(BaseDatos &bd, const char *expr, const char *res);
// Lo mismo en cualquier lista (V7: el historial solo en memoria, con la bóveda cerrada por detrás).
bool bd_anadir_calc_en(VectorSeguro<OperacionCalc> &v, const char *expr, const char *res);

enum ResultadoBd : uint8_t { BD_OK = 0, BD_JSON_MAL, BD_VERSION_NUEVA, BD_SIN_MEMORIA, BD_DEMASIADOS };
// Reemplaza lo que haya en 'bd' (si falla, 'bd' queda vacía).
ResultadoBd bd_desde_json(BaseDatos &bd, const char *json, size_t n);
// El JSON, en memoria segura (mem_liberar tras usarlo). nullptr si no hay memoria.
char *bd_a_json(const BaseDatos &bd, size_t *n);

// --- Orden y búsqueda -------------------------------------------------------------------
// Clave para ordenar: minúsculas, sin tildes, la ñ después de la n y sin signos al principio
// ("¡Ojo!" va con la o).
void bd_clave_orden(const char *s, char *out, size_t n);
// Texto para buscar: minúsculas, sin tildes y la ñ como n (se encuentra escribiendo sin ñ).
void bd_plegar(const char *s, char *out, size_t n);
// ¿'texto' (tal cual) contiene 'buscado' (ya pasado por bd_plegar)? "" coincide siempre.
bool bd_contiene(const char *texto, const char *buscado);
// Sitio de una web, para agruparlas: "https://www.Google.com/x" -> "google.com".
void bd_sitio(const char *web, char *out, size_t n);
// Título que se enseña de una nota: el título, la primera línea del texto o "(sin título)".
void bd_titulo_nota(const Nota &x, char *out, size_t n);

// Notas que coinciden con 'buscado' (plegado; "" = todas), en orden alfabético.
void bd_lista_notas(const BaseDatos &bd, const char *buscado, VectorSeguro<uint16_t> &out);

struct Sitio {
    uint16_t primero, n;          // en 'orden': sus entradas (ordenadas por usuario)
    char sitio[BD_SITIO_MAX];     // "google.com"
    char nombre[BD_SITIO_MAX];    // lo que se enseña: el nombre de una de sus entradas o el sitio
    char clave[BD_SITIO_MAX];     // para ordenar
};
// Webs que coinciden con 'buscado', en orden alfabético. Se busca en el nombre, la web, el
// usuario y la nota; nunca en la contraseña. 'orden' = las entradas del grupo, agrupadas.
// 'origen': ORIGEN_MIA u ORIGEN_GOOGLE (solo las de ese grupo) o BD_TODAS.
void bd_lista_sitios(const BaseDatos &bd, const char *buscado, VectorSeguro<uint16_t> &orden,
                     VectorSeguro<Sitio> &sitios, int origen = BD_TODAS);
// Cuántas contraseñas hay de un grupo (o BD_TODAS).
size_t bd_contar_entradas(const BaseDatos &bd, int origen);
// ¿Hay alguna del grupo 'origen' (o BD_TODAS) en ese sitio («google.com», de bd_sitio)?
bool bd_sitio_tiene(const BaseDatos &bd, const char *sitio, int origen);

// Quitar de golpe todas las de un grupo («Borrar todas las de Google») y poder deshacerlo si no se
// pudo guardar. Las quitadas van a 'quitadas' con su posición; el resto no cambia de orden.
struct EntradaQuitada {
    uint32_t idx = 0;   // dónde estaba en bd.entradas
    Entrada e;
};
// Devuelve cuántas quitó. (Sin memoria se para, como todo VectorSeguro: memoria.h.)
size_t bd_quitar_grupo(BaseDatos &bd, uint8_t origen, VectorSeguro<EntradaQuitada> &quitadas);
// Las vuelve a poner donde estaban (deshacer) y vacía 'quitadas'.
void bd_devolver_grupo(BaseDatos &bd, VectorSeguro<EntradaQuitada> &quitadas);
// ¿Hay ya otra entrada (que no sea 'salvo_id') con el mismo sitio y el mismo usuario?
bool bd_duplicada(const BaseDatos &bd, const char *web, const char *usuario, uint32_t salvo_id);
// Borra de la RAM una lista de sitios (lleva nombres de webs) y la vacía.
void bd_borrar_sitios(VectorSeguro<Sitio> &sitios);
