// ui_transferir.cpp — Transferir (Fase 7): la parte web.
//   - Pantalla «Transferir» (el botón de abajo a la derecha del menú principal): la Web (la vía USB se descartó en
//     la V3: por el cable, el T-Deck es solo un teclado).
//   - Pantalla «Transferir por la web»: prepara en la tarea de fondo, con la radio APAGADA, el certificado (el
//     guardado cifrado en la bóveda o uno nuevo), el nombre y la clave del Wi-Fi, la contraseña web (nueva cada
//     vez) con su sal y su PBKDF2, y el código del QR de un solo uso; después enciende el punto de acceso y el
//     HTTPS (web_esp.cpp). Enseña los dos códigos QR (unirse al Wi-Fi / abrir la página ya identificada), la
//     contraseña web, la huella del certificado y un botón grande «Detener». Salir de la pantalla lo apaga.
//   - Atiende lo que pide el navegador (por el «puente» de web_esp.h): entrar (cuenta en el contador de 5.2,
//     con sus retrasos; pasado el límite se para y el T-Deck vuelve a su entrada), y con la sesión abierta, la
//     API de web.cpp sobre la base de datos de ui_bd.cpp (lo que cambia se guarda cifrado; si no se puede, se
//     deshace) y los archivos de texto (cifrados en <carpeta>/archivos/<id al azar>.bva).
//   - Configuración → «Transferir»: http (por defecto) o https, y el certificado de https
//     con la huella y «Crear un certificado nuevo».
//   - Transferir → «Archivos guardados»: la lista (nombre, tamaño y fecha) y leerlos en el
//     T-Deck.
// Nada de esto se escribe en Serial, y las claves se borran de la RAM al apagar.
#include <Arduino.h>
#include <lvgl.h>
#include <algorithm>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <utility>
#include "auth.h"
#include "basedatos.h"
#include "boveda.h"
#include "crypto.h"
#include "entrada.h"
#include "errores.h"
#include "memoria.h"
#include "net.h"
#include "registro.h"
#include "storage_seguro.h"
#include "grabadora.h"
#include "ui_interno.h"
#include "utf8.h"
#include "utilidades.h"
#include "web.h"
#include "web_esp.h"

#define ICO_TRANSFERIR "\xEF\x8D\xA2"   // f362 (flechas de ida y vuelta)

// =====================================================================================================
// Estado
// =====================================================================================================
enum EstadoTr : uint8_t {
    TR_PARADO = 0,
    TR_ESPERA_RED,       // el Wi-Fi está ocupado un momento (tiempo u hora): se espera a que termine
    TR_PREPARANDO,       // tarea de fondo: certificado, nombres y claves (radio APAGADA)
    TR_GUARDANDO_CERT,   // el certificado nuevo, a la bóveda (cifrado)
    TR_ENCENDIENDO,      // punto de acceso y HTTPS
    TR_ACTIVO,
    TR_APAGANDO,
};

// Lo que se prepara al encender (PSRAM, memoria que se borra al soltarla).
struct DatosTr {
    bool https;                   // el modo (Configuración → Transferir); con http no hay certificado
    CertWeb cert;                 // la clave privada se borra en cuanto el servidor tiene su copia
    bool cert_nuevo;
    bool ok;
    char error[96];
    char ssid[WEB_SSID_TXT], wpa[WEB_WPA_TXT], clave[WEB_CLAVE_TXT];
    uint8_t sal[HASH_TAM], hash[HASH_TAM];   // PBKDF2 de la contraseña web (con su sal)
    uint8_t qr[WEB_QR_TAM];
    bool qr_usado;                // (solo si no se pudo crear uno nuevo tras usarlo)
    // Comprobar una contraseña escrita en el navegador (tarea de fondo)
    char intento[WEB_CLAVE_NORM];
    bool intento_ok;
};

static EstadoTr s_tr = TR_PARADO;
static DatosTr *s_d = nullptr;
static uint32_t s_ticket = 0;            // trabajo de la tarea de fondo (preparar)
static bool s_parar = false;             // se pidió apagar mientras se preparaba
static bool s_prueba = false;            // lo encendió Diagnóstico (bóveda de prueba, contador de prueba)
static bool s_https = false;             // el modo de esta vez: http (por defecto) o https
static char s_motivo[160] = "";          // por qué se paró o no se encendió
static uint32_t s_t_espera_red = 0, s_t_inicio = 0, s_t_uso = 0;
static uint32_t s_espera_hasta = 0;      // retraso tras un fallo al entrar desde la web (5.2)
static uint16_t s_fallos_prueba = 0;     // en Diagnóstico: el contador de verdad (NVS) no se toca
static bool s_prueba_limite = false;     // en Diagnóstico: se habría bloqueado el T-Deck
static SesionWeb s_ses;
static uint32_t s_entradas = 0;          // veces que se entró desde el navegador (para la pantalla)
static bool s_cert_guardado = true;      // false: el certificado nuevo no se pudo guardar en la bóveda
static uint8_t s_huella[HASH_TAM];
static Texto s_cert_k_ant, s_cert_c_ant; // lo que había en la bóveda (para deshacer)
static bool s_cert_listo = false, s_cert_ok = false;

// La petición del navegador que se está atendiendo (una a la vez: el puente no deja pasar otra).
enum FasePet : uint8_t { FP_NADA = 0, FP_NUEVA, FP_LANZAR_COMPROBAR, FP_COMPROBANDO, FP_GUARDANDO };
static PeticionWeb *s_p = nullptr;
static FasePet s_fase = FP_NADA;
static uint32_t s_ticket_pet = 0;
static RespuestaWeb s_r;                 // la respuesta, mientras se guarda
static DeshacerWeb s_desh;
static char s_fid_nuevo[BD_ARCH_FID + 1] = "", s_fid_borrar[BD_ARCH_FID + 1] = "";

// Pantalla
static lv_obj_t *s_ini_estado = nullptr;
static lv_obj_t *s_w_estado = nullptr, *s_w_rueda = nullptr, *s_w_caja_qr = nullptr, *s_w_qr = nullptr;
static lv_obj_t *s_w_paso = nullptr, *s_w_qr_txt = nullptr, *s_w_cambiar = nullptr, *s_w_detener = nullptr;
static lv_obj_t *s_w_clave = nullptr, *s_w_huella = nullptr, *s_w_modo = nullptr, *s_w_consejo = nullptr;
static bool s_w_paso2 = false, s_w_auto = false;   // QR de la página / ya se cambió solo al conectarse el móvil
static int s_w_clientes = -1;
static uint32_t s_w_t = 0;
static char s_w_txt_ant[200] = "";

static void pintar_web();
static void detener(const char *motivo);
static void ir_archivos_cb(lv_event_t *);

// =====================================================================================================
// Piezas
// =====================================================================================================
static void ver(lv_obj_t *o, bool si)
{
    if (!o) return;
    if (si) lv_obj_clear_flag(o, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
}

static void pintar(lv_obj_t *l, lv_color_t c, const char *t)
{
    if (!l) return;
    lv_obj_set_style_text_color(l, c, 0);
    if (strcmp(lv_label_get_text(l), t) != 0) lv_label_set_text(l, t);
}

static bool despues(uint32_t a, uint32_t b) { return (int32_t)(a - b) > 0; }

static void texto_boton(lv_obj_t *b, const char *t)
{
    if (!b) return;
    lv_obj_t *l = lv_obj_get_child(b, 0);
    if (strcmp(lv_label_get_text(l), t) != 0) lv_label_set_text(l, t);
}

// El código QR solo se rehace si cambia lo que lleva (se compara su SHA-256, no el texto: lleva claves).
static uint8_t s_qr_huella[HASH_TAM];
static void poner_qr(const char *q)
{
    if (!s_w_qr) return;
    if (!q[0]) q = "-";
    uint8_t h[HASH_TAM];
    if (sha256(q, strlen(q), h) && cripto_iguales(h, s_qr_huella, HASH_TAM)) return;
    memcpy(s_qr_huella, h, HASH_TAM);
    lv_qrcode_update(s_w_qr, q, (uint32_t)strlen(q));
}

static void ruta_archivo(const char *fid, char *out, size_t n)
{
    snprintf(out, n, "%s/archivos/%s.bva", ui_bd_carpeta(), fid);
}

// --- Contador de intentos (5.2): el de la NVS; en Diagnóstico, uno de prueba ----------------------------------
static bool contar_intento()
{
    if (s_prueba) {
        s_fallos_prueba++;
        return true;
    }
    return auth_contar_intento();
}
static uint16_t fallos() { return s_prueba ? s_fallos_prueba : auth_contadores().fallos; }
static bool limite_superado() { return fallos() >= auth_config().limite_fallos; }
static void intento_correcto()
{
    if (s_prueba) s_fallos_prueba = 0;
    else auth_intento_correcto();
}

// =====================================================================================================
// Responder al navegador
// =====================================================================================================
static void enviar(RespuestaWeb &r, bool texto = false)
{
    if (!s_p) {
        web_respuesta_soltar(r);
        return;
    }
    PeticionWeb &p = *s_p;
    p.estado = r.estado;
    p.resp = r.cuerpo;   // (web_esp.cpp lo borra y lo libera tras enviarlo; nullptr = «sin memoria»)
    p.n_resp = r.n;
    p.texto = texto;
    r.cuerpo = nullptr;
    r.n = 0;
    s_p = nullptr;
    s_fase = FP_NADA;
    web_srv_responder();
}

static void enviar_error(int estado, const char *m)
{
    RespuestaWeb r;
    web_error(r, estado, m);
    enviar(r);
}

// El servidor pasa una petición (en la tarea de la pantalla, desde web_srv_bucle).
static void atender(PeticionWeb &p)
{
    s_p = &p;
    s_fase = FP_NUEVA;
    s_t_uso = millis();
}

// --- Entrar --------------------------------------------------------------------------------------------------
static void nuevo_qr()
{
    if (!s_d) return;
    uint8_t q[WEB_QR_TAM];
    if (trng_llenar(q, sizeof(q))) {
        memcpy(s_d->qr, q, sizeof(q));
        s_d->qr_usado = false;
    } else {
        s_d->qr_usado = true;   // el usado no vuelve a valer
    }
    cripto_borrar(q, sizeof(q));
    pintar_web();
}

static void resultado_entrar(bool ok, bool qr)
{
    if (s_tr != TR_ACTIVO) {
        enviar_error(503, "Transferir se está apagando.");
        return;
    }
    if (ok) {
        uint8_t tok[WEB_SESION_TAM];
        if (!trng_llenar(tok, sizeof(tok))) {
            enviar_error(503, "El generador aleatorio del T-Deck no responde: vuelve a intentarlo.");
            return;
        }
        intento_correcto();
        s_espera_hasta = 0;
        web_sesion_abrir(s_ses, tok, millis());   // (si había otra sesión, se cierra: una a la vez)
        RespuestaWeb r;
        web_entrar_ok(r, tok);
        cripto_borrar(tok, sizeof(tok));
        enviar(r);
        s_entradas++;
        entrada_marcar_actividad();
        pintar_web();
        return;
    }
    uint16_t f = fallos(), lim = auth_config().limite_fallos;
    if (f >= lim) {
        // 5.4: se para Transferir y el T-Deck vuelve a su entrada; la pregunta de
        // seguridad solo se contesta en el T-Deck.
        enviar_error(403, "Demasiados fallos: Transferir se ha parado y el T-Deck ha vuelto a su pantalla de entrada.");
        detener("Demasiados fallos al entrar desde el navegador.");
        if (s_prueba) s_prueba_limite = true;
        else ui_auth_bloquear("Demasiados fallos al entrar desde el navegador (Transferir).");
        return;
    }
    s_espera_hasta = millis() + auth_retraso_ms(f);
    RespuestaWeb r;
    web_entrar_mal(r, qr, f, lim);
    enviar(r);
    pintar_web();
}

static void trabajo_comprobar(void *arg)
{
    DatosTr &d = *(DatosTr *)arg;
    uint8_t h[HASH_TAM];
    d.intento_ok = pbkdf2_sha256(d.intento, strlen(d.intento), d.sal, sizeof(d.sal), WEB_PBKDF2_N, h, sizeof(h)) &&
                   cripto_iguales(h, d.hash, sizeof(h));
    cripto_borrar(h, sizeof(h));
    cripto_borrar(d.intento, sizeof(d.intento));
}

static void entrar(PeticionWeb &p)
{
    uint32_t ahora = millis();
    if (s_espera_hasta && despues(s_espera_hasta, ahora)) {
        RespuestaWeb r;
        web_espera(r, s_espera_hasta - ahora);
        enviar(r);
        return;
    }
    if (limite_superado()) {   // (no debería pasar: el T-Deck ya estaría en la pregunta)
        resultado_entrar(false, false);
        return;
    }
    uint8_t qr[WEB_QR_TAM];
    bool valido = false;
    TipoEntrar t = web_entrar_leer(p.cuerpo, p.n, s_d->intento, qr, &valido);
    if (t == ENT_MAL) {
        cripto_borrar(s_d->intento, sizeof(s_d->intento));
        enviar_error(400, "Los datos llegaron mal: vuelve a intentarlo.");
        return;
    }
    // 5.2: el intento se cuenta y se guarda ANTES de comprobar nada.
    if (!contar_intento()) {
        cripto_borrar(qr, sizeof(qr));
        cripto_borrar(s_d->intento, sizeof(s_d->intento));
        registro_error_grave("No se pudo guardar el contador de intentos en la NVS (Transferir)", err_ultimo());
        enviar_error(500, "El T-Deck no pudo guardar el contador de intentos: no se comprueba nada.");
        return;
    }
    if (t == ENT_QR) {
        bool ok = valido && !s_d->qr_usado && cripto_iguales(qr, s_d->qr, WEB_QR_TAM);
        cripto_borrar(qr, sizeof(qr));
        cripto_borrar(s_d->intento, sizeof(s_d->intento));
        if (ok) nuevo_qr();   // de un solo uso: el de la pantalla cambia
        resultado_entrar(ok, true);
        return;
    }
    cripto_borrar(qr, sizeof(qr));
    if (!valido) {   // (no tiene el formato: no hace falta calcular nada, pero cuenta igual)
        cripto_borrar(s_d->intento, sizeof(s_d->intento));
        resultado_entrar(false, false);
        return;
    }
    s_fase = FP_LANZAR_COMPROBAR;   // PBKDF2 en la tarea de fondo (procesar_peticion)
}

// --- Archivos (su contenido va cifrado en la tarjeta; el índice con los nombres, en la base de datos) ---------
static void bajar(BaseDatos &bd, PeticionWeb &p)
{
    int i = bd.indice_archivo(web_query_id(p.query));
    if (i < 0) {
        enviar_error(404, "Ese archivo ya no existe.");
        return;
    }
    const ArchivoBd &a = bd.archivos[i];
    char ruta[SS_RUTA_MAX];
    ruta_archivo(a.fid, ruta, sizeof(ruta));
    size_t n = 0;
    uint8_t tipo = 0, origen = 0;
    uint8_t *c = datos_cargar(ruta, ui_bd_dek(), &n, &tipo, &origen);
    if (!c || tipo != CONT_ARCHIVO) {
        if (c) {
            cripto_borrar(c, n);
            free(c);
        }
        enviar_error(500, "No se pudo leer ese archivo de la microSD (¿dañado?).");
        return;
    }
    RespuestaWeb r;
    r.cuerpo = (char *)mem_reservar(n + 1);
    if (r.cuerpo) {
        memcpy(r.cuerpo, c, n);
        r.cuerpo[n] = 0;
        r.n = n;
        r.estado = 200;
    } else {
        r.estado = 503;
    }
    cripto_borrar(c, n);
    free(c);
    web_disposicion(a.nombre.c(), p.disposicion, sizeof(p.disposicion));
    enviar(r, true);
}

// Una grabación de voz como .wav (0.7.8): la pantalla solo la abre (y comprueba que es de esta
// bóveda); la tarea del servidor la va descifrando bloque a bloque mientras la envía (web_esp.cpp, por trozos).
static size_t trozo_wav(void *ctx, const uint8_t **datos, bool *error) { return wav_trozo((LectorWav *)ctx, datos, error); }
static void fin_wav(void *ctx) { wav_cerrar((LectorWav *)ctx); }

static void bajar_grabacion(BaseDatos &bd, PeticionWeb &p)
{
    int i = bd.indice_grabacion(web_query_id(p.query));
    if (i < 0 || bd.grabaciones[i].estado != GRAB_LISTA) {
        enviar_error(404, "Esa grabación ya no existe (o aún se está grabando).");
        return;
    }
    const GrabacionBd &g = bd.grabaciones[i];
    char ruta[SS_RUTA_MAX];
    ui_grab_ruta(g.fid, ruta, sizeof(ruta));
    uint32_t audio = 0;
    LectorWav *l = wav_abrir(ruta, ui_bd_dek(), &audio);
    if (!l) {
        enviar_error(500, "No se pudo leer esa grabación de la microSD (¿dañada?).");
        return;
    }
    char nombre[BD_MAX_NOMBRE_GRAB * 4 + 8];
    snprintf(nombre, sizeof(nombre), "%s.wav", g.nombre.c());
    web_disposicion(nombre, p.disposicion, sizeof(p.disposicion));
    cripto_borrar(nombre, sizeof(nombre));
    p.trozo = trozo_wav;
    p.fin = fin_wav;
    p.ctx = l;
    p.tipo = "audio/wav";
    RespuestaWeb r;
    r.estado = 200;   // (sin cuerpo: va por trozos)
    enviar(r);
}

static void borrar_subido()
{
    if (!s_fid_nuevo[0]) return;
    char ruta[SS_RUTA_MAX];
    ruta_archivo(s_fid_nuevo, ruta, sizeof(ruta));
    ss_borrar(ruta);
    s_fid_nuevo[0] = 0;
}

// --- Guardar lo cambiado (cifrado y atómico, con sus copias: el mismo guardado que Notas) --------------------
static void deshacer_cb()
{
    BaseDatos *bd = ui_bd_datos();
    if (bd) web_deshacer(*bd, s_desh);
}

static void guardado_cb(bool ok)
{
    if (ok) {
        if (s_fid_borrar[0]) {   // el archivo borrado ya no está en el índice guardado: fuera de la tarjeta
            char ruta[SS_RUTA_MAX];
            ruta_archivo(s_fid_borrar, ruta, sizeof(ruta));
            ss_borrar(ruta);
        }
        s_fid_nuevo[0] = 0;
    } else {
        borrar_subido();   // (su línea del índice ya se deshizo)
        web_error(s_r, 500, "No se pudo guardar en la microSD: no ha cambiado nada. Revisa la tarjeta.");
    }
    s_fid_borrar[0] = 0;
    web_olvidar(s_desh);
    enviar(s_r);
    pintar_web();
}

static void guardar(RespuestaWeb &r)
{
    web_respuesta_soltar(s_r);
    s_r = r;   // (se queda el cuerpo)
    r.cuerpo = nullptr;
    r.n = 0;
    if (!ui_bd_guardar_util(deshacer_cb, guardado_cb)) {
        deshacer_cb();
        borrar_subido();
        s_fid_borrar[0] = 0;
        web_olvidar(s_desh);
        web_respuesta_soltar(s_r);
        enviar_error(503, "El T-Deck está ocupado guardando: vuelve a intentarlo.");
        return;
    }
    s_fase = FP_GUARDANDO;
}

static void subir(BaseDatos &bd, PeticionWeb &p)
{
    char nombre[BD_MAX_NOMBRE_ARCH * 4 + 1];
    const char *datos = nullptr, *error = nullptr;
    size_t nd = 0;
    if (!web_subida_leer(p.cuerpo, p.n, nombre, sizeof(nombre), &datos, &nd, &error)) {
        enviar_error(400, error ? error : "Ese archivo no se puede subir.");
        return;
    }
    if (bd.archivos.size() >= BD_MAX_ARCHIVOS) {
        enviar_error(409, "Ya hay 200 archivos en la bóveda: borra alguno antes.");
        return;
    }
    uint8_t f[BD_ARCH_FID / 2];
    if (!trng_llenar(f, sizeof(f))) {
        enviar_error(503, "El generador aleatorio del T-Deck no responde: vuelve a intentarlo.");
        return;
    }
    web_hex(f, sizeof(f), s_fid_nuevo);
    char dir[SS_RUTA_MAX], ruta[SS_RUTA_MAX];
    snprintf(dir, sizeof(dir), "%s/archivos", ui_bd_carpeta());
    ruta_archivo(s_fid_nuevo, ruta, sizeof(ruta));
    if (!ss_crear_carpeta(dir) || !datos_guardar_copias(ruta, ui_bd_dek(), CONT_ARCHIVO, datos, nd, 0)) {
        ss_borrar(ruta);
        s_fid_nuevo[0] = 0;
        if (!s_prueba) registro_error_grave("No se pudo guardar un archivo subido por Transferir", err_ultimo());
        enviar_error(500, "No se pudo guardar el archivo en la microSD.");
        return;
    }
    if (!web_archivo_anadir(bd, nombre, (uint32_t)nd, s_fid_nuevo, ui_bd_ahora(), s_desh)) {
        borrar_subido();
        enviar_error(503, "No hay memoria en el T-Deck para añadirlo.");
        return;
    }
    RespuestaWeb r;
    if (!web_ok(r, bd.archivos[bd.archivos.size() - 1].id)) {
        deshacer_cb();
        borrar_subido();
        web_olvidar(s_desh);
        enviar(r);
        return;
    }
    guardar(r);
}

// --- Una petición, paso a paso ----------------------------------------------------------------------------------
static void procesar_peticion()
{
    if (!s_p) return;
    PeticionWeb &p = *s_p;
    switch (s_fase) {
    case FP_GUARDANDO: return;   // (guardado_cb responde)
    case FP_COMPROBANDO:
        if (!cripto_terminado(s_ticket_pet)) return;
        {
            bool ok = s_d->intento_ok;
            s_d->intento_ok = false;
            resultado_entrar(ok, false);
        }
        return;
    case FP_LANZAR_COMPROBAR:
        if (s_tr != TR_ACTIVO) {
            cripto_borrar(s_d->intento, sizeof(s_d->intento));
            enviar_error(503, "Transferir se está apagando.");
            return;
        }
        s_ticket_pet = cripto_lanzar_n(trabajo_comprobar, s_d);   // (0: la tarea de fondo está ocupada; luego)
        if (s_ticket_pet) s_fase = FP_COMPROBANDO;
        return;
    case FP_NUEVA: break;
    default: return;
    }
    if (s_tr != TR_ACTIVO) {
        enviar_error(503, "Transferir se está apagando.");
        return;
    }
    if (p.post && !strcmp(p.ruta, "/api/entrar")) {
        entrar(p);
        return;
    }
    if (ui_bd_ocupada()) return;   // se espera a que termine de guardar (o de abrir)
    // Lo demás, con la sesión abierta (y cuenta como uso del T-Deck para el bloqueo automático, 5.7).
    EstadoSesion es = p.con_token ? web_sesion_comprobar(s_ses, p.token, millis()) : SES_NINGUNA;
    if (es != SES_VALIDA) {
        enviar_error(401, es == SES_CADUCADA ? "La sesión ha caducado (5 min sin usarla): vuelve a entrar."
                                             : "Entra primero (contraseña web o código QR del T-Deck).");
        pintar_web();
        return;
    }
    entrada_marcar_actividad();
    if (p.post && !strcmp(p.ruta, "/api/salir")) {
        web_sesion_cerrar(s_ses);
        RespuestaWeb r;
        web_ok(r);
        enviar(r);
        pintar_web();
        return;
    }
    BaseDatos *bd = ui_bd_datos();
    if (!bd) {
        enviar_error(503, ui_bd_por_que_no());
        return;
    }
    if (!strcmp(p.ruta, "/api/archivo")) {
        if (p.post) subir(*bd, p);
        else bajar(*bd, p);
        return;
    }
    if (!p.post && !strcmp(p.ruta, "/api/grabacion")) {
        bajar_grabacion(*bd, p);
        return;
    }
    PeticionApi pa = {p.post, p.ruta, p.query, p.cuerpo, p.n, ui_bd_ahora()};
    RespuestaWeb r;
    if (web_api(*bd, pa, r, s_desh) == API_RESPONDER) {
        enviar(r);
        return;
    }
    s_fid_borrar[0] = 0;
    if (s_desh.op == OW_ARCH_BORRADO) snprintf(s_fid_borrar, sizeof(s_fid_borrar), "%s", s_desh.arch.fid);
    guardar(r);
}

// =====================================================================================================
// Encender y apagar
// =====================================================================================================
static void trabajo_preparar(void *arg)
{
    // Tarea de fondo, con la radio APAGADA: todo lo aleatorio sale del TRNG.
    DatosTr &d = *(DatosTr *)arg;
    d.ok = false;
    if (d.https && !(d.cert.n_cert && web_cert_comprobar(&d.cert))) {
        if (!web_cert_crear(&d.cert)) {
            snprintf(d.error, sizeof(d.error), "No se pudo crear el certificado del HTTPS.");
            return;
        }
        d.cert_nuevo = true;
    }
    uint8_t a[WEB_SSID_AZAR + WEB_WPA_AZAR + WEB_CLAVE_AZAR];
    char norm[WEB_CLAVE_NORM];
    bool ok = trng_llenar(a, sizeof(a)) && trng_llenar(d.sal, sizeof(d.sal)) && trng_llenar(d.qr, sizeof(d.qr));
    if (ok) {
        web_ssid(a, d.ssid);
        web_clave_wpa(a + WEB_SSID_AZAR, d.wpa);
        web_clave_web(a + WEB_SSID_AZAR + WEB_WPA_AZAR, d.clave);
        ok = web_clave_normalizar(d.clave, norm) &&
             pbkdf2_sha256(norm, strlen(norm), d.sal, sizeof(d.sal), WEB_PBKDF2_N, d.hash, sizeof(d.hash));
    }
    cripto_borrar(a, sizeof(a));
    cripto_borrar(norm, sizeof(norm));
    if (!ok) {
        snprintf(d.error, sizeof(d.error), "El generador aleatorio (TRNG) o PBKDF2 no responden.");
        return;
    }
    d.ok = true;
}

static void limpiar()
{
    web_sesion_cerrar(s_ses);
    net_soltar();
    if (s_d) mem_liberar(s_d);   // (se borra entero: claves, sal, código del QR…)
    s_d = nullptr;
    s_tr = TR_PARADO;
    s_parar = false;
    s_ticket = 0;
    s_espera_hasta = 0;
    s_cert_k_ant = Texto();
    s_cert_c_ant = Texto();
    pintar_web();
}

static void fallar(const char *m)
{
    snprintf(s_motivo, sizeof(s_motivo), "%s", m && m[0] ? m : "No se pudo encender.");
    limpiar();
}

static void encender_servidor()
{
    ConfigServidor c;
    memset(&c, 0, sizeof(c));
    snprintf(c.ssid, sizeof(c.ssid), "%s", s_d->ssid);
    snprintf(c.wpa, sizeof(c.wpa), "%s", s_d->wpa);
    c.https = s_https;
    c.cert = s_https ? &s_d->cert : nullptr;
    bool ok = web_srv_encender(c);
    cripto_borrar(&c, sizeof(c));
    // El servidor tiene su copia de la clave privada: la nuestra, fuera de la RAM.
    cripto_borrar(s_d->cert.clave, sizeof(s_d->cert.clave));
    s_d->cert.n_clave = 0;
    if (!ok) {
        fallar("No se pudo lanzar el servidor (¿falta memoria?).");
        return;
    }
    s_tr = TR_ENCENDIENDO;
    pintar_web();
}

static void cert_deshacer()
{
    BaseDatos *bd = ui_bd_datos();
    if (!bd) return;
    bd->web_clave = std::move(s_cert_k_ant);
    bd->web_cert = std::move(s_cert_c_ant);
}

static void cert_guardado(bool ok)
{
    s_cert_ok = ok;
    s_cert_listo = true;
}

// Empieza (en ui_loop o en la prueba). false si no se puede (y 's_motivo' dice por qué). El modo (http o
// https) es el de Configuración → Transferir; las pruebas lo eligen ellas (modo_prueba: 0 = http, 1 = https).
static bool empezar(bool prueba, int modo_prueba = -1)
{
    if (s_tr != TR_PARADO) return true;
    s_motivo[0] = 0;
    BaseDatos *bd = ui_bd_datos();
    if (!bd || ui_bd_ocupada()) {
        snprintf(s_motivo, sizeof(s_motivo), "%s", bd ? "La bóveda está guardando: vuelve a intentarlo." : ui_bd_por_que_no());
        return false;
    }
    s_d = (DatosTr *)mem_reservar(sizeof(DatosTr));
    if (!s_d) {
        err_apuntar(ERR_MEMORIA, "Transferir: datos (PSRAM)", (int32_t)sizeof(DatosTr), MALLOC_CAP_SPIRAM);
        snprintf(s_motivo, sizeof(s_motivo), "No hay memoria.");
        return false;
    }
    memset(s_d, 0, sizeof(*s_d));
    s_https = modo_prueba >= 0 ? modo_prueba == 1 : bd->web_https != 0;
    s_d->https = s_https;
    memset(s_huella, 0, sizeof(s_huella));
    // Con https, el certificado guardado en la bóveda (se comprueba en la tarea de fondo; si no vale, se crea
    // otro). Con http no hace falta.
    if (s_https && !bd->web_cert.vacio() && !bd->web_clave.vacio()) {
        if (!web_b64_decodificar(bd->web_clave.c(), s_d->cert.clave, sizeof(s_d->cert.clave), &s_d->cert.n_clave) ||
            !web_b64_decodificar(bd->web_cert.c(), s_d->cert.cert, sizeof(s_d->cert.cert), &s_d->cert.n_cert))
            cripto_borrar(&s_d->cert, sizeof(s_d->cert));
    }
    s_prueba = prueba;
    s_prueba_limite = false;
    s_fallos_prueba = 0;
    s_parar = false;
    s_entradas = 0;
    s_cert_guardado = true;
    s_espera_hasta = 0;
    s_ticket = 0;
    s_w_paso2 = s_w_auto = false;
    s_w_clientes = -1;
    web_sesion_cerrar(s_ses);
    s_t_espera_red = millis();
    s_tr = TR_ESPERA_RED;   // primero, el Wi-Fi para nosotros solos (net_reservar)
    pintar_web();
    return true;
}

static void detener(const char *motivo)
{
    if (motivo && motivo[0] && !s_motivo[0]) snprintf(s_motivo, sizeof(s_motivo), "%s", motivo);
    web_sesion_cerrar(s_ses);   // la sesión web se cierra al momento
    switch (s_tr) {
    case TR_ESPERA_RED: limpiar(); break;
    case TR_PREPARANDO:
    case TR_GUARDANDO_CERT: s_parar = true; break;   // se espera a que termine lo de la tarea de fondo
    case TR_ENCENDIENDO:
    case TR_ACTIVO:
        web_srv_apagar();
        s_tr = TR_APAGANDO;
        break;
    default: break;
    }
    pintar_web();
}

static void procesar_arranque()
{
    uint32_t ahora = millis();
    switch (s_tr) {
    case TR_ESPERA_RED:
        if (net_reservar()) {
            s_tr = TR_PREPARANDO;
            s_ticket = 0;
        } else if (ahora - s_t_espera_red > 60000) {
            fallar("El Wi-Fi sigue ocupado (el tiempo o la hora): vuelve a intentarlo en un momento.");
            return;
        }
        pintar_web();
        break;
    case TR_PREPARANDO:
        if (!s_ticket) {
            s_ticket = cripto_lanzar_n(trabajo_preparar, s_d);   // (0: la tarea de fondo está ocupada; luego)
            return;
        }
        if (!cripto_terminado(s_ticket)) return;
        s_ticket = 0;
        if (s_parar) {
            limpiar();
            return;
        }
        if (!s_d->ok) {
            fallar(s_d->error);
            return;
        }
        if (s_https) memcpy(s_huella, s_d->cert.huella, sizeof(s_huella));
        if (s_https && s_d->cert_nuevo) {
            // El certificado se guarda cifrado en la bóveda (siempre la misma huella).
            BaseDatos *bd = ui_bd_datos();
            s_cert_listo = s_cert_ok = false;
            if (bd) {
                s_cert_k_ant = std::move(bd->web_clave);
                s_cert_c_ant = std::move(bd->web_cert);
            }
            if (bd && web_cert_a_bd(s_d->cert, *bd) && ui_bd_guardar_util(cert_deshacer, cert_guardado)) {
                s_tr = TR_GUARDANDO_CERT;
                pintar_web();
                return;
            }
            cert_deshacer();
            s_cert_guardado = false;   // vale para esta vez; la próxima tendrá otra huella
        }
        encender_servidor();
        break;
    case TR_GUARDANDO_CERT:
        if (!s_cert_listo) return;
        s_cert_guardado = s_cert_ok;
        s_cert_k_ant = Texto();
        s_cert_c_ant = Texto();
        if (s_parar) {
            limpiar();
            return;
        }
        encender_servidor();
        break;
    case TR_ENCENDIENDO:
        if (web_srv_estado() == SRV_ENCENDIDO) {
            s_tr = TR_ACTIVO;
            s_t_inicio = s_t_uso = ahora;
            pintar_web();
        } else if (web_srv_estado() == SRV_APAGADO) {
            fallar(web_srv_error());
        }
        break;
    case TR_ACTIVO: {
        if (web_srv_estado() != SRV_ENCENDIDO) {   // (no debería pasar)
            detener("El servidor se apagó solo.");
            return;
        }
        uint32_t ult = web_srv_ult_peticion();
        if (despues(s_t_uso, ult)) ult = s_t_uso;
        MotivoApagado m = web_ap_apagar(s_t_inicio, ult, ahora);
        if (m == WA_INACTIVO) detener("Se apagó solo: 10 min sin usarlo.");
        else if (m == WA_MAXIMO) detener("Se apagó solo: lleva encendido 30 min (el máximo).");
        break;
    }
    case TR_APAGANDO:
        // Se espera a que el servidor esté apagado y a que se conteste lo que estaba a medias (guardar o
        // comprobar una contraseña; lo demás se contesta enseguida con 503).
        if (web_srv_estado() == SRV_APAGADO && !s_p) limpiar();
        break;
    default: break;
    }
}

// Todo lo que avanza solo: peticiones del navegador, encender/apagar y tiempos. Sin LVGL (salvo pintar_web, que
// no hace nada si la pantalla no está creada).
static void procesar()
{
    if (s_tr == TR_PARADO && !s_p) return;
    web_srv_bucle(atender);
    procesar_peticion();
    procesar_arranque();
}

// =====================================================================================================
// Pantallas
// =====================================================================================================
static void ir_web_cb(lv_event_t *)
{
    if (s_tr == TR_PARADO && !empezar(false)) {
        pintar(s_ini_estado, C_ROJO, s_motivo);
        return;
    }
    pintar(s_ini_estado, C_TEXTO2, "");
    mostrar(P_TR_WEB);
}

static void crear_inicio_transferir()
{
    Pantalla &p = nueva_pantalla(P_USB, P_INICIO);
    lv_obj_t *atras = cabecera(p, ICO_TRANSFERIR, "Transferir", C_VIOLETA);
    lv_obj_t *c = cuerpo(p, false);
    parrafo(c, T_NORMAL, C_TEXTO, "Pasa notas, contraseñas y archivos de texto entre el T-Deck y tu móvil u ordenador.");
    lv_obj_t *b = boton_texto(c, p.grp, LV_SYMBOL_WIFI "  Por la web (Wi-Fi)", ir_web_cb);
    lv_obj_set_width(b, LV_PCT(100));
    lv_obj_set_height(b, alto_fila() + 8);
    parrafo(c, T_PEQ, C_TEXTO2,
            "El T-Deck crea su propia red Wi-Fi y una página solo para ti (http o https: se elige en "
            "Configuración → Transferir). Con el T-Deck desbloqueado y en tu mano; si sales de la pantalla, se "
            "apaga.");
    s_ini_estado = parrafo(c, T_NORMAL, C_ROJO, "");
    lv_obj_t *ba = boton_texto(c, p.grp, LV_SYMBOL_FILE "  Archivos guardados", ir_archivos_cb);
    lv_obj_set_width(ba, LV_PCT(100));
    lv_obj_set_height(ba, alto_fila() + 8);
    parrafo(c, T_PEQ, C_TEXTO2, "Los archivos de texto que subiste desde el móvil: su lista y leerlos aquí.");
    // (La vía USB, el T-Deck como pendrive, se descartó en la V3: por el cable, el T-Deck es solo un teclado.)
    parrafo(c, T_PEQ, C_TEXTO2,
            LV_SYMBOL_USB "  Por el cable USB, el T-Deck es solo un teclado: en cada contraseña guardada puede escribir el "
            "usuario y la contraseña en el ordenador (Configuración → Teclado USB).");
    lv_group_add_obj(p.grp, atras);
}

static void cambiar_cb(lv_event_t *)
{
    s_w_paso2 = !s_w_paso2;
    s_w_auto = true;   // (ya no se cambia solo)
    pintar_web();
}

static void detener_cb(lv_event_t *)
{
    if (s_tr == TR_PARADO) {
        if (!empezar(false)) pintar_web();
        return;
    }
    s_motivo[0] = 0;
    detener("Detenido.");
}

static void al_ocultar_web()
{
    // Solo funciona con la pantalla a la vista (en la mano del usuario): al salir, se apaga.
    if (s_tr != TR_PARADO && !s_prueba) detener("Detenido al salir de la pantalla.");
}

static void al_mostrar_web()
{
    s_w_txt_ant[0] = 0;
    pintar_web();
}

static void crear_web()
{
    Pantalla &p = nueva_pantalla(P_TR_WEB, P_USB);
    lv_obj_t *atras = cabecera(p, LV_SYMBOL_WIFI, "Transferir por la web", C_VIOLETA);
    lv_obj_t *c = cuerpo(p, false);

    lv_obj_t *fe = lv_obj_create(c);   // estado + ruedecita
    lv_obj_remove_style_all(fe);
    lv_obj_set_size(fe, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(fe, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(fe, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(fe, 8, 0);
    lv_obj_clear_flag(fe, LV_OBJ_FLAG_SCROLLABLE);
    s_w_rueda = lv_spinner_create(fe, 1000, 60);
    lv_obj_set_size(s_w_rueda, 26, 26);
    lv_obj_set_style_arc_width(s_w_rueda, 4, LV_PART_MAIN);
    lv_obj_set_style_arc_width(s_w_rueda, 4, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(s_w_rueda, C_VIOLETA, LV_PART_INDICATOR);
    lv_obj_clear_flag(s_w_rueda, LV_OBJ_FLAG_CLICKABLE);
    s_w_estado = parrafo(fe, T_NORMAL, C_TEXTO2, "");
    lv_obj_set_width(s_w_estado, 0);
    lv_obj_set_flex_grow(s_w_estado, 1);

    // El código QR (sobre blanco, con margen: así lo lee bien la cámara) y lo que hay que hacer.
    lv_obj_t *fq = lv_obj_create(c);
    lv_obj_remove_style_all(fq);
    lv_obj_set_size(fq, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(fq, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(fq, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_column(fq, 8, 0);
    lv_obj_clear_flag(fq, LV_OBJ_FLAG_SCROLLABLE);
    s_w_caja_qr = lv_obj_create(fq);
    lv_obj_remove_style_all(s_w_caja_qr);
    lv_obj_set_size(s_w_caja_qr, 160, 160);
    lv_obj_set_style_bg_color(s_w_caja_qr, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(s_w_caja_qr, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(s_w_caja_qr, 6, 0);
    lv_obj_clear_flag(s_w_caja_qr, LV_OBJ_FLAG_SCROLLABLE);
    s_w_qr = lv_qrcode_create(s_w_caja_qr, 144, lv_color_black(), lv_color_white());
    lv_obj_center(s_w_qr);
    lv_obj_t *col = lv_obj_create(fq);
    lv_obj_remove_style_all(col);
    lv_obj_set_height(col, LV_SIZE_CONTENT);
    lv_obj_set_width(col, 0);
    lv_obj_set_flex_grow(col, 1);
    lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(col, 4, 0);
    lv_obj_clear_flag(col, LV_OBJ_FLAG_SCROLLABLE);
    s_w_paso = parrafo(col, T_NORMAL, C_AMBAR, "");
    s_w_qr_txt = parrafo(col, T_PEQ, C_TEXTO, "");

    lv_obj_t *fb = lv_obj_create(c);   // botones grandes
    lv_obj_remove_style_all(fb);
    lv_obj_set_size(fb, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(fb, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_style_pad_all(fb, 4, 0);
    lv_obj_set_style_pad_column(fb, 8, 0);
    lv_obj_set_style_pad_row(fb, 6, 0);
    lv_obj_clear_flag(fb, LV_OBJ_FLAG_SCROLLABLE);
    s_w_cambiar = boton_texto(fb, p.grp, "", cambiar_cb);
    lv_obj_set_height(s_w_cambiar, alto_fila() + 6);
    lv_obj_set_flex_grow(s_w_cambiar, 1);
    s_w_detener = boton_texto(fb, p.grp, "", detener_cb);
    lv_obj_set_height(s_w_detener, alto_fila() + 6);
    lv_obj_set_flex_grow(s_w_detener, 1);
    lv_obj_set_style_bg_color(s_w_detener, lv_color_hex(0x3A1D1D), 0);
    lv_obj_set_style_border_color(s_w_detener, C_ROJO, 0);
    lv_obj_set_style_border_width(s_w_detener, 2, 0);
    lv_obj_set_style_text_color(lv_obj_get_child(s_w_detener, 0), C_ROJO, 0);

    s_w_clave = parrafo(c, T_NORMAL, C_TEXTO, "");
    s_w_huella = parrafo(c, T_PEQ, C_TEXTO2, "");
    s_w_modo = parrafo(c, T_PEQ, C_TEXTO2, "");
    s_w_consejo = parrafo(c, T_PEQ, C_TEXTO2, "");
    lv_group_add_obj(p.grp, atras);
    p.al_mostrar = al_mostrar_web;
    p.al_ocultar = al_ocultar_web;
    s_w_txt_ant[0] = 0;
    memset(s_qr_huella, 0, sizeof(s_qr_huella));
}

static void duracion(uint32_t ms, char *b, size_t n)
{
    uint32_t s = (ms + 999u) / 1000u;
    snprintf(b, n, "%u:%02u", (unsigned)(s / 60u), (unsigned)(s % 60u));
}

// El modo que hay puesto en Configuración → Transferir (http si no hay bóveda abierta).
static bool modo_guardado()
{
    BaseDatos *bd = ui_bd_datos();
    return bd && bd->web_https;
}

// El modo y los consejos (cambian con el modo: el aviso del certificado solo sale con https).
static void pintar_modo(bool https)
{
    pintar(s_w_modo, https ? C_TEXTO2 : C_AMBAR,
           https ? "Modo: https (se cambia en Configuración → Transferir). La página va cifrada con el certificado "
                   "de este T-Deck."
                 : "Modo: http (se cambia en Configuración → Transferir). Lo que viaja solo lo protege la clave "
                   "del Wi-Fi: que nadie vea esta pantalla ni le haga una foto.");
    pintar(s_w_consejo, C_TEXTO2,
           https ? "Si el móvil no abre la página: quita un momento los datos móviles (el móvil cree que esta red "
                   "no tiene Internet) y vuelve a leer el código. El navegador dirá que el certificado no es de "
                   "confianza: es normal (lo ha creado este T-Deck). Comprueba que la huella es la de arriba y "
                   "acepta. La sesión se cierra a los 5 min sin usarla; Transferir se apaga a los 10 min sin "
                   "usarlo y a los 30 min como mucho."
                 : "Si el móvil no abre la página: quita un momento los datos móviles (el móvil cree que esta red "
                   "no tiene Internet) y vuelve a leer el código. Junto a la dirección, el navegador pondrá «No "
                   "seguro»: con http es normal. La sesión se cierra a los 5 min sin usarla; Transferir se apaga "
                   "a los 10 min sin usarlo y a los 30 min como mucho.");
}

// Pone en la pantalla lo que toca (si cambió). La contraseña y las claves solo con Transferir encendido.
static void pintar_web()
{
    if (!s_w_estado) return;
    pintar_modo(s_tr == TR_PARADO ? modo_guardado() : s_https);
    bool activo = s_tr == TR_ACTIVO;
    bool preparando = s_tr == TR_ESPERA_RED || s_tr == TR_PREPARANDO || s_tr == TR_GUARDANDO_CERT ||
                      s_tr == TR_ENCENDIENDO || s_tr == TR_APAGANDO;
    ver(s_w_rueda, preparando);
    char t[200];
    lv_color_t col = C_TEXTO2;
    uint32_t ahora = millis();
    switch (s_tr) {
    case TR_PARADO:
        snprintf(t, sizeof(t), "Apagado. %s", s_motivo[0] ? s_motivo : "");
        col = s_motivo[0] ? C_AMBAR : C_TEXTO2;
        break;
    case TR_ESPERA_RED: snprintf(t, sizeof(t), "Esperando a que el Wi-Fi termine (tiempo u hora)…"); break;
    case TR_PREPARANDO:
        snprintf(t, sizeof(t), "%s", s_https ? "Preparando el certificado y las claves (unos segundos; la primera vez, más)…"
                                             : "Preparando las claves (unos segundos)…");
        break;
    case TR_GUARDANDO_CERT: snprintf(t, sizeof(t), "Guardando el certificado en la bóveda (cifrado)…"); break;
    case TR_ENCENDIENDO:
        snprintf(t, sizeof(t), "Encendiendo el Wi-Fi propio y la página (%s)…", s_https ? "https" : "http");
        break;
    case TR_APAGANDO: snprintf(t, sizeof(t), "Apagando…"); break;
    case TR_ACTIVO: {
        uint32_t ult = web_srv_ult_peticion();
        if (despues(s_t_uso, ult)) ult = s_t_uso;
        char d[16];
        duracion(web_ap_quedan_ms(s_t_inicio, ult, ahora), d, sizeof(d));
        int cl = web_srv_clientes();
        const char *ses = s_ses.abierta ? "navegador dentro" : (cl > 0 ? "móvil conectado" : "esperando al móvil");
        char f[48] = "";
        if (fallos()) snprintf(f, sizeof(f), " · fallos: %u de %u", (unsigned)fallos(), (unsigned)auth_config().limite_fallos);
        snprintf(t, sizeof(t), "Encendido · %s · se apaga en %s%s", ses, d, f);
        col = C_VERDE;
        break;
    }
    }
    if (strcmp(t, s_w_txt_ant) != 0) {
        snprintf(s_w_txt_ant, sizeof(s_w_txt_ant), "%s", t);
        pintar(s_w_estado, col, t);
    }

    // El QR, la contraseña y la huella: solo encendido.
    ver(s_w_caja_qr, activo);
    ver(s_w_cambiar, activo);
    texto_boton(s_w_detener, s_tr == TR_PARADO ? LV_SYMBOL_PLAY "  Encender" : LV_SYMBOL_STOP "  Detener");
    if (!activo || !s_d) {
        pintar(s_w_paso, C_AMBAR, "");
        pintar(s_w_qr_txt, C_TEXTO, "");
        pintar(s_w_clave, C_TEXTO, "");
        pintar(s_w_huella, C_TEXTO2, "");
        poner_qr("");   // (el código del Wi-Fi o de la página, fuera de la pantalla)
        return;
    }
    char q[WEB_QR_MAX] = "", tq[WEB_QR_TXT];
    char txt[160];
    if (!s_w_paso2) {
        web_qr_wifi(s_d->ssid, s_d->wpa, q, sizeof(q));
        pintar(s_w_paso, C_AMBAR, "Paso 1: únete a su Wi-Fi");
        snprintf(txt, sizeof(txt), "Lee el código con la cámara del móvil.\nRed: %s\nClave: %s", s_d->ssid, s_d->wpa);
        pintar(s_w_qr_txt, C_TEXTO, txt);
        texto_boton(s_w_cambiar, "Paso 2  " LV_SYMBOL_RIGHT);
    } else {
        if (!s_d->qr_usado) {
            web_token_txt(s_d->qr, tq);
            web_qr_pagina(tq, s_https, q, sizeof(q));
            cripto_borrar(tq, sizeof(tq));
        }
        pintar(s_w_paso, C_AMBAR, "Paso 2: abre la página");
        if (s_d->qr_usado) {
            snprintf(txt, sizeof(txt), "Este código ya se usó. Escribe la contraseña web en la página:\n%s",
                     web_direccion(s_https));
        } else {
            snprintf(txt, sizeof(txt), "Lee este código: abre la página ya identificada (sirve una sola vez).\n"
                                       "O escribe en el navegador:\n%s",
                     web_direccion(s_https));
        }
        pintar(s_w_qr_txt, C_TEXTO, txt);
        texto_boton(s_w_cambiar, LV_SYMBOL_LEFT "  Paso 1");
    }
    poner_qr(q);
    cripto_borrar(q, sizeof(q));
    snprintf(txt, sizeof(txt), "Contraseña web (si no usas el código):\n%s", s_d->clave);
    pintar(s_w_clave, C_TEXTO, txt);
    cripto_borrar(txt, sizeof(txt));
    if (!s_https) {   // con http no hay certificado
        pintar(s_w_huella, C_TEXTO2, "");
        return;
    }
    char h[WEB_HUELLA_TXT], ht[WEB_HUELLA_TXT + 120];
    web_huella_txt(s_huella, h, 8);
    snprintf(ht, sizeof(ht), "Huella del certificado (SHA-256; compárala con la del navegador):\n%s%s", h,
             s_cert_guardado ? "" : "\nNo se pudo guardar en la bóveda: la próxima vez tendrá otra.");
    pintar(s_w_huella, C_TEXTO2, ht);
}

// Cada medio segundo: el estado (tiempo que queda) y, si el móvil se acaba de conectar, el paso 2.
static void refrescar_web()
{
    if (pantalla_actual() != P_TR_WEB) return;
    uint32_t ahora = millis();
    if (ahora - s_w_t < 500) return;
    s_w_t = ahora;
    if (s_tr == TR_ACTIVO) {
        int cl = web_srv_clientes();
        if (cl > 0 && s_w_clientes == 0 && !s_w_paso2 && !s_w_auto) {
            s_w_paso2 = true;   // el móvil ya está en la red: toca abrir la página
            s_w_auto = true;
        }
        s_w_clientes = cl;
    }
    pintar_web();
}

// --- Configuración → Transferir: http o https, y el certificado (el de https) ---------------------------------
static lv_obj_t *s_c_huella = nullptr, *s_c_estado = nullptr, *s_c_btn = nullptr;
static uint32_t s_c_confirmar = 0, s_c_ticket = 0;
static CertWeb *s_c_cert = nullptr;
static bool s_c_ok = false, s_c_creando = false, s_c_guardando = false;
static Texto s_c_k_ant, s_c_c_ant;
static lv_obj_t *s_c_modo_btn = nullptr, *s_c_modo_txt = nullptr;
static bool s_c_modo_guardando = false, s_c_modo_ok = false;
static uint8_t s_c_modo_ant = 0;

static void c_pintar_modo()
{
    BaseDatos *bd = ui_bd_datos();
    bool https = bd && bd->web_https;
    texto_boton(s_c_modo_btn, https ? LV_SYMBOL_LOOP "  Página: https (pulsa para http)"
                                    : LV_SYMBOL_LOOP "  Página: http (pulsa para https)");
    pintar(s_c_modo_txt, C_TEXTO2,
           https ? "https: la página va cifrada con el certificado de abajo. El navegador avisa de que no es de "
                   "confianza (lo ha creado este T-Deck): se compara la huella y se acepta."
                 : "http (lo de siempre): sin certificado ni aviso del navegador. Lo que viaja (contraseñas "
                   "incluidas) solo lo protege la clave del Wi-Fi de Transferir: es nueva cada vez y solo sale en "
                   "la pantalla del T-Deck, pero quien la vea podría leerlo todo estando cerca.");
}

static void c_modo_deshacer()
{
    BaseDatos *bd = ui_bd_datos();
    if (bd) bd->web_https = s_c_modo_ant;
}

static void c_modo_guardado(bool ok)
{
    s_c_modo_guardando = false;
    s_c_modo_ok = ok;
    BaseDatos *bd = ui_bd_datos();
    bool https = bd && bd->web_https;
    pintar(s_c_estado, ok ? C_VERDE : C_ROJO,
           ok ? (https ? "Guardado: la próxima vez, https." : "Guardado: la próxima vez, http.")
              : "No se pudo guardar en la microSD: se queda como estaba.");
    c_pintar_modo();
}

// Cambia el modo y lo guarda (cifrado). false si ahora no se puede (y lo dice en la pantalla).
static bool modo_cambiar(bool https)
{
    BaseDatos *bd = ui_bd_datos();
    const char *no = nullptr;
    if (s_tr != TR_PARADO) no = "Detén Transferir primero.";
    else if (s_c_creando || s_c_guardando || s_c_modo_guardando) no = "Espera a que termine lo de antes.";
    else if (!bd) no = ui_bd_por_que_no();
    else if (ui_bd_ocupada()) no = "La bóveda está guardando: vuelve a intentarlo.";
    if (no) {
        pintar(s_c_estado, C_AMBAR, no);
        return false;
    }
    s_c_modo_ant = bd->web_https;
    bd->web_https = https ? 1 : 0;
    s_c_modo_ok = false;
    if (!ui_bd_guardar_util(c_modo_deshacer, c_modo_guardado)) {
        c_modo_deshacer();
        pintar(s_c_estado, C_ROJO, "No se pudo guardar: se queda como estaba.");
        return false;
    }
    s_c_modo_guardando = true;
    pintar(s_c_estado, C_AMBAR, "Guardando en la bóveda (cifrado)…");
    c_pintar_modo();
    return true;
}

static void c_modo_cb(lv_event_t *)
{
    BaseDatos *bd = ui_bd_datos();
    modo_cambiar(!(bd && bd->web_https));
}

static void c_pintar_huella()
{
    BaseDatos *bd = ui_bd_datos();
    char t[WEB_HUELLA_TXT + 80];
    if (!bd) {
        snprintf(t, sizeof(t), "%s", ui_bd_por_que_no());
    } else if (bd->web_cert.vacio()) {
        snprintf(t, sizeof(t), "Aún no hay certificado: se crea la primera vez que uses Transferir con https.");
    } else {
        uint8_t *der = (uint8_t *)mem_reservar(CERT_DER_MAX);
        size_t n = 0;
        uint8_t h[HASH_TAM];
        char ht[WEB_HUELLA_TXT];
        if (der && web_b64_decodificar(bd->web_cert.c(), der, CERT_DER_MAX, &n) && sha256(der, n, h)) {
            web_huella_txt(h, ht, 8);
            snprintf(t, sizeof(t), "Huella (SHA-256):\n%s", ht);
        } else {
            snprintf(t, sizeof(t), "El certificado guardado no se puede leer: se creará otro al usar https.");
        }
        mem_liberar(der);
    }
    pintar(s_c_huella, C_TEXTO, t);
}

static void c_al_mostrar()
{
    c_pintar_modo();
    s_c_confirmar = 0;
    lv_label_set_text(lv_obj_get_child(s_c_btn, 0), LV_SYMBOL_REFRESH "  Crear un certificado nuevo");
    if (!s_c_creando && !s_c_guardando && !s_c_modo_guardando) pintar(s_c_estado, C_TEXTO2, "");
    c_pintar_huella();
}

static void c_trabajo(void *arg)
{
    CertWeb *c = (CertWeb *)arg;
    s_c_ok = web_cert_crear(c);
}

static void c_deshacer()
{
    BaseDatos *bd = ui_bd_datos();
    if (!bd) return;
    bd->web_clave = std::move(s_c_k_ant);
    bd->web_cert = std::move(s_c_c_ant);
}

static void c_guardado(bool ok)
{
    s_c_guardando = false;
    s_c_k_ant = Texto();
    s_c_c_ant = Texto();
    pintar(s_c_estado, ok ? C_VERDE : C_ROJO,
           ok ? "Certificado nuevo guardado (cifrado). La próxima vez, el navegador avisará otra vez: compara la "
                "huella nueva y acepta."
              : "No se pudo guardar en la microSD: se queda el de antes.");
    c_pintar_huella();
}

static void c_nuevo_cb(lv_event_t *)
{
    if (s_c_creando || s_c_guardando || s_c_modo_guardando) return;
    if (s_tr != TR_PARADO) {
        pintar(s_c_estado, C_AMBAR, "Detén Transferir primero.");
        return;
    }
    if (!ui_bd_datos() || ui_bd_ocupada()) {
        pintar(s_c_estado, C_AMBAR, ui_bd_datos() ? "La bóveda está guardando: vuelve a intentarlo." : ui_bd_por_que_no());
        return;
    }
    if (!s_c_confirmar || millis() - s_c_confirmar > 5000) {   // se pide pulsar dos veces
        s_c_confirmar = millis();
        lv_label_set_text(lv_obj_get_child(s_c_btn, 0), LV_SYMBOL_WARNING "  ¿Seguro? Pulsa otra vez");
        return;
    }
    s_c_confirmar = 0;
    lv_label_set_text(lv_obj_get_child(s_c_btn, 0), LV_SYMBOL_REFRESH "  Crear un certificado nuevo");
    if (!s_c_cert) s_c_cert = (CertWeb *)mem_reservar(sizeof(CertWeb));
    if (!s_c_cert) {
        pintar(s_c_estado, C_ROJO, "No hay memoria.");
        return;
    }
    s_c_ok = false;
    s_c_ticket = cripto_lanzar_n(c_trabajo, s_c_cert);
    if (!s_c_ticket) {
        pintar(s_c_estado, C_AMBAR, "El T-Deck está ocupado: vuelve a intentarlo en un momento.");
        return;
    }
    s_c_creando = true;
    pintar(s_c_estado, C_AMBAR, "Creando el certificado (unos segundos)…");
}

static void c_loop()
{
    if (!s_c_creando || !cripto_terminado(s_c_ticket)) return;
    s_c_creando = false;
    BaseDatos *bd = ui_bd_datos();
    if (!s_c_ok || !bd) {
        pintar(s_c_estado, C_ROJO, "No se pudo crear el certificado: se queda el de antes.");
    } else {
        s_c_k_ant = std::move(bd->web_clave);
        s_c_c_ant = std::move(bd->web_cert);
        if (web_cert_a_bd(*s_c_cert, *bd) && ui_bd_guardar_util(c_deshacer, c_guardado)) {
            s_c_guardando = true;
            pintar(s_c_estado, C_AMBAR, "Guardando en la bóveda (cifrado)…");
        } else {
            c_deshacer();
            pintar(s_c_estado, C_ROJO, "No se pudo guardar: se queda el de antes.");
        }
    }
    mem_liberar(s_c_cert);   // (la clave privada nueva, fuera de la RAM: ya está en la bóveda)
    s_c_cert = nullptr;
}

static void crear_cert()
{
    Pantalla &p = nueva_pantalla(P_AJ_CERT, P_AJUSTES);
    lv_obj_t *atras = cabecera(p, ICO_TRANSFERIR, "Transferir", C_GRIS_AZUL);
    lv_obj_t *c = cuerpo(p, false);
    // El modo (http por defecto, https si se elige aquí).
    s_c_modo_btn = boton_texto(c, p.grp, "", c_modo_cb);
    lv_obj_set_width(s_c_modo_btn, LV_PCT(100));
    lv_obj_set_height(s_c_modo_btn, alto_fila() + 6);
    s_c_modo_txt = parrafo(c, T_PEQ, C_TEXTO2, "");
    s_c_estado = parrafo(c, T_NORMAL, C_TEXTO2, "");
    // El certificado (solo se usa con https).
    parrafo(c, T_NORMAL, C_TEXTO, "Certificado (para https)");
    parrafo(c, T_PEQ, C_TEXTO2,
            "Lo crea este T-Deck la primera vez que se usa https y se guarda cifrado en la bóveda: el navegador "
            "ve siempre la misma huella.");
    s_c_huella = parrafo(c, T_NORMAL, C_TEXTO, "");
    s_c_btn = boton_texto(c, p.grp, LV_SYMBOL_REFRESH "  Crear un certificado nuevo", c_nuevo_cb);
    lv_obj_set_width(s_c_btn, LV_PCT(100));
    lv_obj_set_height(s_c_btn, alto_fila() + 6);
    parrafo(c, T_PEQ, C_TEXTO2,
            "Crea uno nuevo solo si crees que alguien ha copiado la bóveda y su contraseña. Después, el navegador "
            "avisará otra vez la primera vez que entres.");
    lv_group_add_obj(p.grp, atras);
    p.al_mostrar = c_al_mostrar;
}

// --- Transferir → «Archivos guardados»: la lista y leerlos --------------------
// Los archivos están cifrados en la microSD (<carpeta>/archivos/<id>.bva); se descifran solo para leerlos y el
// texto se borra de la RAM al salir del lector (lv_obj_clean: la memoria de LVGL se pone a cero al soltarla).
// El texto se parte en trozos cortos que se pueden enfocar: W/S, Espacio o la bola avanzan de trozo en trozo
// (la pantalla se desplaza sola) sin saltarse nada.
static const size_t TROZO_VER = TR_TROZO_VER;   // (ui_interno.h)
static lv_obj_t *s_a_info = nullptr, *s_a_lista = nullptr, *s_v_col = nullptr, *s_a_atras = nullptr, *s_v_atras = nullptr;
static uint32_t s_v_trozos = 0;

static void texto_bytes(uint32_t b, char *out, size_t n)
{
    if (b < 1024) snprintf(out, n, "%u bytes", (unsigned)b);
    else texto_tamano(b, out, n);
}

static void texto_fecha_arch(uint32_t t, char *out, size_t n)
{
    static const char *const MES[12] = {"ene", "feb", "mar", "abr", "may", "jun",
                                        "jul", "ago", "sep", "oct", "nov", "dic"};
    if (!t) {
        snprintf(out, n, "sin fecha");
        return;
    }
    time_t tt = (time_t)t;
    struct tm lt;
    localtime_r(&tt, &lt);
    snprintf(out, n, "%d %s %d, %02d:%02d", lt.tm_mday, MES[lt.tm_mon % 12], lt.tm_year + 1900, lt.tm_hour, lt.tm_min);
}

// "12 KB · 5 dic 2026, 14:03"
static void texto_info_arch(const ArchivoBd &a, char *out, size_t n)
{
    char t[24], f[40];
    texto_bytes(a.tam, t, sizeof(t));
    texto_fecha_arch(a.mod, f, sizeof(f));
    snprintf(out, n, "%s · %s", t, f);
}

// El nombre, saneado (lo que viene de fuera pasa por utf8_sanear antes de mostrarse).
static void nombre_saneado(const ArchivoBd &a, char *out, size_t n)
{
    snprintf(out, n, "%s", a.nombre.c());
    utf8_sanear(out);
}

static void abrir_archivo_cb(lv_event_t *e);

// «Atrás» al final del recorrido del foco (como en las demás pantallas) y el foco en lo primero.
static void foco_al_principio(lv_group_t *g, lv_obj_t *atras, lv_obj_t *primero)
{
    if (atras) {
        lv_group_remove_obj(atras);
        lv_group_add_obj(g, atras);
    }
    if (primero) lv_group_focus_obj(primero);
    else if (atras) lv_group_focus_obj(atras);
}

// La lista, en el mismo orden que en la página (por nombre, sin mayúsculas ni tildes).
static size_t a_rellenar()
{
    if (!s_a_lista) return 0;
    lv_obj_clean(s_a_lista);
    BaseDatos *bd = ui_bd_datos();
    if (!bd) {
        pintar(s_a_info, C_AMBAR, ui_bd_por_que_no());
        return 0;
    }
    if (bd->archivos.empty()) {
        foco_al_principio(pantalla(P_TR_ARCH).grp, s_a_atras, nullptr);
        pintar(s_a_info, C_TEXTO2,
               "Aún no hay archivos. Súbelos desde el móvil: Transferir → Por la web (Wi-Fi) → pestaña Archivos "
               "(.txt, .md y .csv, hasta 64 KB).");
        return 0;
    }
    VectorSeguro<uint16_t> idx;
    idx.reserve(bd->archivos.size());
    for (size_t i = 0; i < bd->archivos.size(); i++) idx.push_back((uint16_t)i);
    static char ka[BD_MAX_NOMBRE_ARCH * 4 + 8], kb[BD_MAX_NOMBRE_ARCH * 4 + 8];
    std::sort(idx.begin(), idx.end(), [&](uint16_t a, uint16_t b) {
        bd_clave_orden(bd->archivos[a].nombre.c(), ka, sizeof(ka));
        bd_clave_orden(bd->archivos[b].nombre.c(), kb, sizeof(kb));
        int c = strcmp(ka, kb);
        return c ? c < 0 : bd->archivos[a].id < bd->archivos[b].id;
    });
    char t[96];
    snprintf(t, sizeof(t), "%u %s, cifrados en la microSD. Pulsa uno para leerlo.", (unsigned)idx.size(),
             idx.size() == 1 ? "archivo" : "archivos");
    pintar(s_a_info, C_TEXTO2, t);
    lv_group_t *g = pantalla(P_TR_ARCH).grp;
    static char nom[BD_MAX_NOMBRE_ARCH * 4 + 1];
    lv_obj_t *primero = nullptr;
    for (uint16_t i : idx) {
        const ArchivoBd &a = bd->archivos[i];
        lv_obj_t *b = lv_btn_create(s_a_lista);
        lv_obj_set_size(b, LV_PCT(100), LV_SIZE_CONTENT);
        lv_obj_set_style_bg_color(b, C_TARJETA, 0);
        lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
        lv_obj_set_style_shadow_width(b, 0, 0);
        lv_obj_set_style_radius(b, 6, 0);
        lv_obj_set_style_pad_all(b, 8, 0);
        lv_obj_set_style_pad_row(b, 2, 0);
        lv_obj_set_flex_flow(b, LV_FLEX_FLOW_COLUMN);
        lv_obj_add_style(b, &st_fila_foco, LV_STATE_FOCUSED);
        lv_obj_add_style(b, &st_fila_foco, LV_STATE_FOCUS_KEY);
        nombre_saneado(a, nom, sizeof(nom));
        parrafo(b, T_NORMAL, C_TEXTO, nom);
        texto_info_arch(a, t, sizeof(t));
        parrafo(b, T_PEQ, C_TEXTO2, t);
        lv_obj_add_event_cb(b, abrir_archivo_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)a.id);
        lv_group_add_obj(g, b);
        if (!primero) primero = b;
    }
    cripto_borrar(nom, sizeof(nom));
    foco_al_principio(g, s_a_atras, primero);
    lv_obj_scroll_to_y(lv_obj_get_parent(s_a_lista), 0, LV_ANIM_OFF);
    return idx.size();
}

// Siguiente trozo desde 'i': líneas enteras mientras quepan en TROZO_VER bytes; una línea más larga se parte
// por un espacio (o, si no hay, en el límite de un carácter UTF-8). '*fin': dónde acaba el texto del trozo
// (sin el salto de línea); devuelve dónde empieza el siguiente.
static size_t trozo_siguiente(const char *b, size_t len, size_t i, size_t *fin)
{
    size_t f = i, sig = i;
    while (sig < len) {
        const char *nl = (const char *)memchr(b + sig, '\n', len - sig);
        size_t fl = nl ? (size_t)(nl - b) : len;   // la línea [sig, fl)
        if (fl - i <= TROZO_VER) {                   // cabe entera en este trozo
            f = fl;
            sig = nl ? fl + 1 : len;
            continue;
        }
        if (sig == i) {   // es la primera del trozo y no cabe: se parte
            size_t c = i + TROZO_VER, e = c;
            while (e > i + TROZO_VER / 2 && b[e] != ' ') e--;
            if (b[e] == ' ' && e > i + TROZO_VER / 2) c = e + 1;
            while (c > i + 1 && ((uint8_t)b[c] & 0xC0) == 0x80) c--;
            f = sig = c;
        }
        break;
    }
    *fin = f;
    return sig;
}

static void v_vaciar()
{
    if (s_v_col) lv_obj_clean(s_v_col);   // (el texto descifrado, fuera de la RAM)
    s_v_trozos = 0;
}

// Descifra y enseña un archivo. false si no se pudo (y lo dice en la pantalla).
static bool ver_archivo(uint32_t id)
{
    v_vaciar();
    if (!s_v_col) return false;
    BaseDatos *bd = ui_bd_datos();
    int i = bd ? bd->indice_archivo(id) : -1;
    if (i < 0) {
        parrafo(s_v_col, T_NORMAL, C_ROJO, bd ? "Ese archivo ya no existe." : ui_bd_por_que_no());
        return false;
    }
    const ArchivoBd &a = bd->archivos[i];
    char t[96];
    static char nom[BD_MAX_NOMBRE_ARCH * 4 + 1];
    nombre_saneado(a, nom, sizeof(nom));
    parrafo(s_v_col, T_NORMAL, C_VIOLETA, nom);
    cripto_borrar(nom, sizeof(nom));
    texto_info_arch(a, t, sizeof(t));
    parrafo(s_v_col, T_PEQ, C_TEXTO2, t);
    char ruta[SS_RUTA_MAX];
    ruta_archivo(a.fid, ruta, sizeof(ruta));
    size_t n = 0;
    uint8_t tipo = 0, origen = 0;
    uint8_t *c = datos_cargar(ruta, ui_bd_dek(), &n, &tipo, &origen);
    if (!c || tipo != CONT_ARCHIVO) {
        if (c) {
            cripto_borrar(c, n);
            free(c);
        }
        parrafo(s_v_col, T_NORMAL, C_ROJO, "No se pudo leer de la microSD (¿dañado?).");
        return false;
    }
    char *b = (char *)mem_reservar(n + 1);
    if (!b) {
        cripto_borrar(c, n);
        free(c);
        err_apuntar(ERR_MEMORIA, "Leer un archivo (PSRAM)", (int32_t)(n + 1), MALLOC_CAP_SPIRAM);
        parrafo(s_v_col, T_NORMAL, C_ROJO, "No hay memoria para abrirlo.");
        return false;
    }
    memcpy(b, c, n);
    b[n] = 0;
    cripto_borrar(c, n);
    free(c);
    utf8_sanear(b);            // (devuelve cuántos bytes ha reparado, NO la longitud: fallo de la v0.7.2)
    size_t len = strlen(b);    // (lo saneado nunca es más largo)
    if (!len) parrafo(s_v_col, T_NORMAL, C_TEXTO2, "(vacío)");
    lv_group_t *g = pantalla(P_TR_VER).grp;
    lv_obj_t *primero = nullptr;
    for (size_t k = 0; k < len;) {
        size_t fin = k;
        size_t sig = trozo_siguiente(b, len, k, &fin);
        char guardado = b[fin];
        b[fin] = 0;
        lv_obj_t *l = parrafo(s_v_col, T_NORMAL, C_TEXTO, b + k);
        b[fin] = guardado;
        lv_obj_add_style(l, &st_fila_foco, LV_STATE_FOCUS_KEY);
        lv_obj_set_style_pad_left(l, 6, 0);
        lv_group_add_obj(g, l);
        if (!primero) primero = l;
        s_v_trozos++;
        k = sig > k ? sig : len;   // (siempre avanza)
    }
    mem_liberar(b);   // (se borra al soltarlo)
    foco_al_principio(g, s_v_atras, primero);
    lv_obj_scroll_to_y(s_v_col, 0, LV_ANIM_OFF);
    return true;
}

static void abrir_archivo_cb(lv_event_t *e)
{
    ver_archivo((uint32_t)(uintptr_t)lv_event_get_user_data(e));
    mostrar(P_TR_VER);
}

// (La lista se rehace cada vez que se muestra. No se vacía al ocultarla: al pulsar una fila se sale de aquí
// dentro del evento de esa misma fila, y borrarla ahí colgaría LVGL. Al bloquear se rehacen las pantallas.)
static void a_al_mostrar() { a_rellenar(); }
static void v_al_ocultar() { v_vaciar(); }

static void ir_archivos_cb(lv_event_t *) { mostrar(P_TR_ARCH); }

static void crear_archivos()
{
    Pantalla &p = nueva_pantalla(P_TR_ARCH, P_USB);
    lv_obj_t *atras = cabecera(p, LV_SYMBOL_FILE, "Archivos guardados", C_VIOLETA);
    s_a_atras = atras;
    lv_obj_t *c = cuerpo(p, false);
    s_a_info = parrafo(c, T_PEQ, C_TEXTO2, "");
    s_a_lista = lv_obj_create(c);
    lv_obj_remove_style_all(s_a_lista);
    lv_obj_set_size(s_a_lista, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(s_a_lista, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(s_a_lista, 4, 0);   // sitio para el marco de foco
    lv_obj_set_style_pad_row(s_a_lista, 6, 0);
    lv_obj_clear_flag(s_a_lista, LV_OBJ_FLAG_SCROLLABLE);
    lv_group_add_obj(p.grp, atras);
    p.al_mostrar = a_al_mostrar;

    Pantalla &v = nueva_pantalla(P_TR_VER, P_TR_ARCH);
    lv_obj_t *atras2 = cabecera(v, LV_SYMBOL_FILE, "Leer un archivo", C_VIOLETA);
    s_v_atras = atras2;
    s_v_col = cuerpo(v, false);
    lv_group_add_obj(v.grp, atras2);
    v.al_ocultar = v_al_ocultar;
    s_v_trozos = 0;
}

// =====================================================================================================
// Lo que se llama desde fuera (ui_interno.h)
// =====================================================================================================
void crear_pantallas_transferir()
{
    crear_inicio_transferir();
    crear_web();
    crear_cert();
    crear_archivos();
}

void ui_transferir_loop()
{
    procesar();
    refrescar_web();
    c_loop();
}

bool ui_transferir_activo() { return s_tr != TR_PARADO; }

void ui_transferir_al_bloquear()
{
    // 5.7: si el T-Deck se bloquea, la sesión web se cierra al momento.
    web_sesion_cerrar(s_ses);
    if (s_tr != TR_PARADO) detener("El T-Deck se ha bloqueado.");
}

bool ui_transferir_listo_para_bloquear()
{
    if (s_tr != TR_PARADO) detener("El T-Deck se ha bloqueado.");
    return s_tr == TR_PARADO && !s_c_creando && !s_c_guardando && !s_c_modo_guardando;
}

void ui_transferir_cerrar()
{
    // (solo se llama con todo apagado: ui_transferir_listo_para_bloquear)
    web_sesion_cerrar(s_ses);
    web_respuesta_soltar(s_r);
    web_olvidar(s_desh);
    cripto_borrar(s_huella, sizeof(s_huella));
    if (s_c_cert) mem_liberar(s_c_cert);
    s_c_cert = nullptr;
    s_c_k_ant = Texto();
    s_c_c_ant = Texto();
    s_motivo[0] = 0;
    s_prueba = false;
}

// =====================================================================================================
// Para las pruebas de Diagnóstico (autoprueba_web_equipo.cpp): la misma pantalla y el mismo servidor, sobre la
// bóveda de prueba de ui_bd.cpp y con un contador de fallos de prueba (el de la NVS no se toca).
// =====================================================================================================
void ui_transferir_prueba_paso()
{
    procesar();
    ui_bd_paso();
}

bool ui_transferir_prueba_en_marcha() { return s_prueba && s_tr != TR_PARADO; }

bool ui_transferir_prueba_encender(char *d, size_t n, bool https)
{
    if (!ui_bd_en_prueba()) {
        snprintf(d, n, "la bóveda de prueba no está preparada");
        return false;
    }
    if (s_tr != TR_PARADO) {
        snprintf(d, n, "Transferir ya estaba encendido (¿la pantalla de Transferir abierta?)");
        return false;
    }
    if (!empezar(true, https ? 1 : 0)) {
        snprintf(d, n, "no empieza: %s", s_motivo);
        return false;
    }
    uint32_t t0 = millis();
    while (s_tr != TR_ACTIVO && s_tr != TR_PARADO && millis() - t0 < 90000) {
        ui_transferir_prueba_paso();
        vTaskDelay(pdMS_TO_TICKS(5));
    }
    if (s_tr != TR_ACTIVO) {
        if (s_tr != TR_PARADO) detener("prueba: no encendió a tiempo");
        snprintf(d, n, "no se encendió: %s", s_motivo[0] ? s_motivo : "más de 90 s");
        return false;
    }
    if (s_https)
        snprintf(d, n, "https encendido en %u ms (certificado %s)", (unsigned)(millis() - t0),
                 s_d->cert_nuevo ? "nuevo, guardado en la bóveda de prueba" : "de la bóveda de prueba");
    else
        snprintf(d, n, "http encendido en %u ms (sin certificado)", (unsigned)(millis() - t0));
    return true;
}

bool ui_transferir_prueba_modo(bool https, char *d, size_t n)
{
    if (!modo_cambiar(https)) {   // lo mismo que el botón de Configuración → Transferir
        snprintf(d, n, "no deja cambiarlo: %s", lv_label_get_text(s_c_estado));
        return false;
    }
    uint32_t t0 = millis();
    while (s_c_modo_guardando && millis() - t0 < 30000) {
        ui_bd_paso();
        vTaskDelay(pdMS_TO_TICKS(5));
    }
    if (s_c_modo_guardando || !s_c_modo_ok) {
        snprintf(d, n, "no se guardó en la bóveda");
        return false;
    }
    return true;
}

size_t ui_transferir_prueba_lista(char *primero, size_t n)
{
    size_t k = a_rellenar();
    primero[0] = 0;
    if (k && s_a_lista && lv_obj_get_child_cnt(s_a_lista)) {
        lv_obj_t *fila = lv_obj_get_child(s_a_lista, 0);
        snprintf(primero, n, "%s", lv_label_get_text(lv_obj_get_child(fila, 0)));
    }
    return k;
}

char *ui_transferir_prueba_ver(uint32_t id, size_t *n, uint32_t *trozos, size_t *mayor, bool *utf8_ok)
{
    *n = 0;
    *trozos = 0;
    *mayor = 0;
    *utf8_ok = true;
    if (!ver_archivo(id) || !s_v_col) return nullptr;
    // Los dos primeros son el nombre y el tamaño; después, los trozos del texto.
    uint32_t hijos = lv_obj_get_child_cnt(s_v_col);
    size_t total = 0;
    for (uint32_t i = 2; i < hijos; i++) total += strlen(lv_label_get_text(lv_obj_get_child(s_v_col, (int32_t)i)));
    char *out = (char *)mem_reservar(total + 1);
    if (!out) return nullptr;
    size_t u = 0;
    for (uint32_t i = 2; i < hijos; i++) {
        const char *t = lv_label_get_text(lv_obj_get_child(s_v_col, (int32_t)i));
        if (!utf8_valido(t)) *utf8_ok = false;   // (un trozo que parte una letra en dos)
        size_t k = strlen(t);
        memcpy(out + u, t, k);
        u += k;
        if (k > *mayor) *mayor = k;
    }
    out[u] = 0;
    *n = u;
    *trozos = s_v_trozos;
    return out;
}

uint32_t ui_transferir_prueba_cerrar_ver()
{
    v_vaciar();
    return s_v_col ? lv_obj_get_child_cnt(s_v_col) : 0;
}

bool ui_transferir_prueba_apagar(char *d, size_t n)
{
    if (s_tr != TR_PARADO) detener("prueba terminada");
    uint32_t t0 = millis();
    while (s_tr != TR_PARADO && millis() - t0 < 30000) {
        ui_transferir_prueba_paso();
        vTaskDelay(pdMS_TO_TICKS(5));
    }
    s_prueba = false;
    if (s_tr != TR_PARADO) {
        snprintf(d, n, "no se apagó en 30 s");
        return false;
    }
    snprintf(d, n, "apagado en %u ms", (unsigned)(millis() - t0));
    return true;
}

const char *ui_transferir_prueba_clave() { return s_d && s_tr == TR_ACTIVO ? s_d->clave : ""; }

bool ui_transferir_prueba_qr(char *out, size_t n)
{
    if (!s_d || s_tr != TR_ACTIVO || s_d->qr_usado || n < WEB_QR_TXT) return false;
    web_token_txt(s_d->qr, out);
    return true;
}

bool ui_transferir_prueba_cert_pem(char *out, size_t n) { return s_d && web_cert_pem(s_d->cert, out, n); }

bool ui_transferir_prueba_huella(uint8_t h[32])
{
    memcpy(h, s_huella, HASH_TAM);
    return s_tr == TR_ACTIVO;
}

void ui_transferir_prueba_fallos(uint16_t f)
{
    s_fallos_prueba = f;
    s_espera_hasta = 0;
}

uint16_t ui_transferir_prueba_fallos_ahora() { return s_fallos_prueba; }
bool ui_transferir_prueba_limite() { return s_prueba_limite; }

void ui_transferir_prueba_envejecer_sesion()
{
    if (s_ses.abierta) s_ses.ult_uso = millis() - WEB_SESION_MS - 1000u;
}

uint32_t ui_transferir_prueba_espera_ms()
{
    uint32_t a = millis();
    return s_espera_hasta && despues(s_espera_hasta, a) ? s_espera_hasta - a : 0;
}

bool ui_transferir_prueba_sesion_abierta() { return s_ses.abierta; }

void ui_transferir_prueba_limpiar()
{
    if (s_tr != TR_PARADO) {
        char d[64];
        ui_transferir_prueba_apagar(d, sizeof(d));
    }
    s_prueba = false;
    s_prueba_limite = false;
    s_fallos_prueba = 0;
    s_motivo[0] = 0;
}
