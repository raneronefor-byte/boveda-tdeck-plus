// ui_grabadora.cpp — Utilidades → Grabadora de voz (detalles del 2026-12-07).
//
//  - Grabar: la tecla del micrófono (en esta pantalla) o el botón grande empiezan y paran. Mientras graba, un aviso
//    rojo bien visible con el tiempo y el nivel. 16 kHz, mono, 16 bits; hasta 2 minutos (desde el 2026-12-12;
//    antes 5) o lo que quepa en la microSD (si no cabe entera, avisa y graba lo que quepa; si queda muy poco,
//    no empieza). Habla una sola pareja de micrófonos (audio_esp.cpp) y pasa por un filtro de graves de 80 Hz.
//  - El audio NUNCA va sin cifrar a la microSD: la tarea pequeña de audio_esp.cpp lo deja en un anillo de la PSRAM
//    y la tarea de fondo (crypto_esp.cpp) lo cifra por bloques de 8 KB (cifrado en flujo, 7.3, flujo.h) en
//    <carpeta de la bóveda>/grabaciones/<id al azar>.bvg. El nombre, la fecha y la duración van en el índice
//    cifrado de la base de datos (BaseDatos::grabaciones).
//  - Antes de escribir nada de audio, la grabación se apunta en el índice como «grabando». Si se va la luz, al
//    volver a abrir la bóveda se cierra con lo grabado hasta entonces (flujo_recuperar: bloques completos que
//    descifran + un bloque final nuevo, 7.3) y queda «recuperada». Cada ~1 s se sincroniza la tarjeta.
//  - Si se bloquea el T-Deck (a mano o por tiempo), se para y se guarda lo grabado. Salir de la pantalla, la
//    batería baja (menos de 3,4 V) o llegar al límite, también.
//  - Lista con fecha y duración; al abrir una: escuchar por el altavoz (pausa, ±10 s, volumen), renombrar y
//    borrar (borrado seguro: el archivo se sobrescribe con ceros antes de borrarlo, 7.5).
//  - Escuchar (v0.7.10: «que suene enseguida»): la tarea de fondo descifra la
//    grabación en una copia de la PSRAM MIENTRAS suena (unas 5 veces más deprisa de lo que suena; primero lo que
//    va a sonar). Empieza al momento, la pausa y ±10 s van al instante y, una vez entera, ya no lee la microSD.
//    Al terminar, al salir, al bloquear o al borrarla, la copia se pone a cero y se suelta. Si no cabe (o es de
//    las de antes, de más de 2 min), se descifra por trozos hacia un anillo, como antes. Si la voz se grabó
//    floja, se sube al escucharla (grabadora.h: nivel de la voz).
//  - La autodestrucción y la coacción las borran con todo /carpeta_segura/ (auth.cpp).
//  - En la web de Transferir se escuchan y se bajan como .wav (ui_transferir.cpp + grabadora_wav.cpp).
// Al final, las pruebas del aparato (Diagnóstico → «Grabadora» y «Probarlo todo»), con audio FALSO.
#include <Arduino.h>
#include <esp_heap_caps.h>
#include <lvgl.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <ArduinoJson.h>
#include "ajustes.h"
#include "auth.h"
#include "board.h"
#include "audio_esp.h"
#include "autoprueba.h"
#include "basedatos.h"
#include "boveda.h"
#include "crypto.h"
#include "entrada.h"
#include "flujo.h"
#include "grabadora.h"
#include "iconos.h"
#include "idioma.h"
#include "memoria.h"
#include "rapidas.h"
#include "storage_seguro.h"
#include "textos.h"
#include "ui_interno.h"
#include "utf8.h"
#include "utilidades.h"
#include "web.h"

LV_FONT_DECLARE(font_iconos_26);

#define ANILLO_GRAB   (256u * 1024u)   // 8 s: margen si la tarjeta se atasca o mientras se guarda el índice
#define ANILLO_REP    (1024u * 1024u)  // 32 s (V8): las largas se leen de la microSD con mucho margen por adelantado
#define REP_PREVIO    (3u * GRAB_BYTES_S)   // no empieza a sonar hasta tener 3 s (o el final)
#define REP_TROZO     (16u * FLUJO_BLOQUE)  // se vuelve a leer cuando caben 128 KB (4 s): trozos grandes
#define ESC_VUELTA    32u              // bloques como mucho por vuelta del escritor (luego deja pasar otros trabajos)
#define LUZ_APAGAR_MS 30000u           // grabando, la luz de la pantalla se apaga a los 30 s sin tocar nada (5.9)
#define RAP_OIR_MS    (2u * 60u * 1000u)   // la grabación rápida se puede oír justo después: hasta 2 min sin uso
#define GP_EMPIEZA_MAX_MS 150u           // (pruebas) desde la copia, sin nada que calcular: empieza antes
#define RAP_ID        0xFFFFFFFEu      // el «id» de la grabación rápida al escucharla (no está en el índice)
#define SYNC_CADA     4u               // bloques (~1 s): lo más que se pierde si se va la luz
#define BATERIA_MIN   3500u            // mV (V9: ya corregidos, bateria.h): por debajo se para y se guarda
#define SALTO_S       10               // ±10 s
#define COPIA_MARGEN  (1024u * 1024u)  // PSRAM que se deja libre además de la copia para escuchar
static const uint32_t SEMILLA_PRUEBA = 0x6A7B8C9Du;

// =====================================================================================================
// Estado
// =====================================================================================================
// Escritor: lo que comparte la pantalla con la tarea de fondo mientras graba.
struct Escritor {
    Flujo f;                                // subclave del archivo (se borra al terminar)
    char ruta[SS_RUTA_MAX];
    Anillo anillo;
    uint8_t *buf, *claro, *cif;             // PSRAM
    uint32_t limite;                        // bytes de audio como mucho (2 min o lo que quepa)
    volatile bool parar;                    // el micrófono ya está parado: terminar con lo que haya
    volatile bool cortar;                   // (pruebas) como si se fuera la luz: sin último bloque
    volatile bool lleno;                    // se llegó al límite
    volatile bool error;                    // la tarjeta falló
    volatile bool ok;                       // terminó bien (cerrado con su último bloque)
    volatile uint32_t escritos;             // bytes de audio ya cifrados en la tarjeta
    uint32_t repetidas;                     // (v0.7.11) escrituras que la tarjeta falló y salieron a la 2.ª
    // (V8) El escritor va por vueltas (ESC_VUELTA): entre una y otra la tarea de fondo puede hacer otros trabajos
    // (guardar una nota, entrar con la contraseña…), aunque la grabación dure 2 horas.
    SsArchivo *a;                           // el archivo abierto (solo la tarea de fondo)
    uint64_t pos;                           // por dónde va en la tarjeta
    uint32_t sin_sync;                      // bloques desde la última sincronización
    bool lanzado;                           // ya se apuntó en el índice (o es rápida): se puede escribir
    volatile bool fin;                      // terminó (bien o con error): no se vuelve a lanzar
};

enum FaseGrab : uint8_t { G_PARADA = 0, G_EMPEZANDO, G_GRABANDO, G_TERMINANDO, G_GUARDAR, G_GUARDANDO };
static FaseGrab s_fase = G_PARADA;
static uint32_t s_rec_id = 0, s_ticket_esc = 0, s_t_bateria = 0, s_t_pintado = 0;
static bool s_inicio_guardado = false, s_falso = false;
static uint32_t s_perdidos_fin = 0;
static AudioCalidad s_cal_grab = {}, s_cal_rep = {};   // cómo fue lo último que se grabó y lo último que sonó

// Reproductor. Dos maneras (v0.7.10): con la copia descifrada en la PSRAM (lo normal) o, si no cabe, descifrando
// por trozos hacia un anillo (Lector), como hasta la v0.7.9.
enum ModoRep : uint8_t { REP_COPIA = 0, REP_FLUJO };
struct Lector {
    Flujo f;
    char ruta[SS_RUTA_MAX];
    uint8_t dek[CLAVE_TAM];                 // copia para la tarea de fondo (se borra en cuanto abre)
    Anillo anillo;
    uint8_t *buf, *claro, *cif;
    uint32_t desde;                         // bloque por el que empieza
    volatile bool parar, error, fin;
    // (V8) Por vueltas, como el escritor: cada vez llena el anillo todo lo que puede y deja la tarea libre.
    SsArchivo *a;
    uint32_t llenos, resto, sig;            // bloques del archivo y el siguiente que se lee
    bool esperando;                         // aún no suena: espera a tener REP_PREVIO (o el final)
};
// La copia de la PSRAM: la llena la tarea de fondo (trabajo_copiar) mientras suena.
struct CopiaRep {
    CopiaAudio c;                           // datos (PSRAM), bloques hechos y por dónde va el altavoz
    LlenadoCopia *l;                        // el archivo abierto, mientras falten bloques (solo la tarea de fondo)
    char ruta[SS_RUTA_MAX];
    uint8_t dek[CLAVE_TAM];                 // solo hasta abrir el archivo (se borra entonces)
    uint32_t id;                            // de qué grabación es (0 = no hay copia)
    uint32_t tam;                           // bytes reservados (bloques enteros de 8 KB)
    volatile bool parar, ceder, error;      // ceder: dejar paso a un guardado de la base de datos (luego sigue)
};

// (V8, 5.9) La grabación rápida: desde la pantalla de la contraseña, sin la DEK, con la clave pública.
struct Rapida {
    bool activa;                            // la grabación en marcha es rápida (sin índice: va a rapidas/)
    bool suelta;                            // la grabación en marcha empezó con la bóveda abierta y se bloqueó
    char ruta_info[SS_RUTA_MAX];            // el nombre y la fecha de la rápida en marcha
    // La última grabada en esta pantalla: oírla justo después (con su subclave, solo esa) o descartarla.
    bool hay_ultima;
    char ruta_ultima[SS_RUTA_MAX], info_ultima[SS_RUTA_MAX];
    uint32_t bytes_ultima;
    uint16_t nivel_ultima;
    Flujo recordado;                        // su subclave (a cero al salir o a los RAP_OIR_MS sin uso)
    FlujoAyuda ayuda;                       // la de la bóveda + 'recordado'
    uint32_t t_uso;
    bool sin_cupo;                          // ya hay 10 rápidas o 2 horas: entra con la contraseña para grabar más
    uint32_t queda_s;                       // segundos que aún se pueden grabar sin contraseña
    bool falso;                             // (pruebas) audio falso y la luz no se apaga
    bool imp_prueba;                        // (pruebas) pasar a la Grabadora también en la bóveda de prueba
    // La luz de la pantalla (5.9)
    bool luz_apagada, tragando_toque, tragando_boton;
    // Pasar las rápidas a la Grabadora al entrar
    uint8_t imp_fase;
    uint32_t imp_id, t_imp;
    char imp_fid[RAP_FID + 1];
    // Pantalla
    lv_obj_t *aviso_rec, *rec_txt, *rec_nivel, *btn, *btn_ico, *btn_txt, *aviso, *info, *fila_ult, *escuchar,
        *descartar, *atras;
    // (V9) El atajo del micrófono: dos pulsaciones graban desde cualquier pantalla.
    uint8_t atajo_pend;      // 0 nada; 1 empezar en la Grabadora; 2 empezar una rápida (en cuanto se pueda)
    bool atajo_prueba;       // (pruebas) el atajo actúa aunque corra una prueba y sin cambiar de pantalla
    uint8_t atajo_ult;       // (pruebas) lo último que hizo el atajo (AtajoRes)
    uint32_t atajo_t, usb_t; // cuándo se pidió; la última vez que se vio escribiendo por USB
    lv_obj_t *nota;          // aviso corto encima de todo (con Transferir encendido no graba)
    uint32_t nota_t;
};

// (V8) La subclave de la grabación abierta en «Escuchar», preparada en segundo plano al abrir su pantalla: así
// empieza a sonar (y salta) sin calcular un X25519 (~170 ms en el T-Deck; flujo_abrir_memo). Solo la escriben y la
// leen los trabajos de la tarea de fondo (uno cada vez); la pantalla la borra cuando la tarea está libre: al salir de
// la grabación, al bloquear y al empezar y terminar las pruebas. Solo abre ESA grabación.
struct Llave {
    Flujo f;                   // a cero: ninguna
    volatile bool lista;
    uint32_t id;               // de qué grabación es (o cuál se está preparando)
    uint32_t quiero;           // la de la pantalla abierta (0: ninguna)
    uint32_t ticket;
    uint8_t dek[CLAVE_TAM];    // para el trabajo de fondo (a cero en cuanto la usa)
    char ruta[SS_RUTA_MAX];
};

// Todo lo de arriba, en la PSRAM (V8): en la RAM interna solo queda el puntero (sección 2).
struct EstadoGrabadora {
    Escritor esc;
    Lector rep;
    CopiaRep cp;
    Rapida rap;
    Llave llave;
};
static EstadoGrabadora *s_eg = nullptr;
static EstadoGrabadora &eg()
{
    if (!s_eg) {
        s_eg = (EstadoGrabadora *)mem_reservar(sizeof(EstadoGrabadora));   // a cero
        if (!s_eg) abort();   // (sin PSRAM al arrancar no hay nada que hacer: queda como fallo registrado)
    }
    return *s_eg;
}
#define s_esc (eg().esc)
#define s_rep (eg().rep)
#define s_cp (eg().cp)
#define s_rap (eg().rap)
#define s_llave (eg().llave)
static uint32_t s_cp_ticket = 0;
static bool s_cp_soltando = false;          // se suelta en cuanto termine el trabajo de fondo en marcha
static uint32_t s_cp_ceros = 0;             // (pruebas) bytes que quedaron a cero al soltar la última copia
static bool s_cp_mirar = false;             // (pruebas) comprobar byte a byte los ceros antes de soltarla
static bool s_forzar_flujo = false;         // (pruebas) escuchar por trozos aunque quepa la copia
static uint32_t s_rep_id = 0, s_rep_ticket = 0, s_rep_pos = 0, s_rep_bytes = 0, s_rep_inicio = 0;
static uint8_t s_rep_modo = REP_COPIA;
static bool s_rep_sonando = false, s_rep_datos_fin = false, s_rep_cerrando = false;
static bool s_rep_reanudar_pendiente = false;   // seguir sonando en cuanto la tarea de fondo suelte lo anterior
static bool s_rep_fin_ok = false;               // (pruebas) la última terminó entera, sin errores
static uint8_t s_rep_vol = GRAB_VOL_DEF;        // (V8) para empezar a sonar cuando el anillo tenga REP_PREVIO
static uint16_t s_rep_ganancia = 256;

// Recuperar (tras un corte de luz) y borrar (borrado seguro): un trabajo de fondo cada vez.
static uint32_t s_rc_id = 0, s_rc_ticket = 0, s_rc_t = 0;
static bool s_rc_hecho_alguna = false;
static char s_rc_ruta[SS_RUTA_MAX];
static uint8_t s_rc_dek[CLAVE_TAM];
static volatile ResultadoRecuperar s_rc_res = FR_ERROR_SD;
static volatile uint64_t s_rc_bytes = 0;

static uint32_t s_br_id = 0, s_br_ticket = 0, s_br_pendiente = 0;   // pendiente: en cuanto pare lo que suena
static char s_br_ruta[SS_RUTA_MAX];
static volatile uint8_t s_br_prog = 0;
// Cómo acabó el último borrado: no se borró (sigue en la tarjeta), borrada entera (con ceros) o borrada sin poder
// sobrescribirla entera (va cifrada). (V8: antes, «no se pudo» aunque el archivo ya no estuviera.)
enum : uint8_t { BR_NO = 0, BR_BIEN, BR_SIN_CEROS };
static volatile uint8_t s_br_ok = BR_NO;
static bool s_br_guardando = false;

static bool s_guardando_ajuste = false;     // volumen o sensibilidad cambiados, guardándose
static bool s_ajuste_pendiente = false;
static bool s_renombrando = false;
static bool s_micro_prueba = false;         // (pruebas) la tecla del micrófono cuenta como en su pantalla
static bool s_rc_prueba = false;            // (pruebas) en la bóveda de prueba, recuperar solo cuando se pide
static uint64_t s_libres_prueba = 0;        // (pruebas) espacio libre de mentira (0 = el de verdad)
static uint32_t s_limite_prueba = 0;        // (pruebas) límite de mentira en bytes (0 = 2 min)
static bool s_ruta_cambiada = false;        // (grabando) ya se cambió de pareja de micrófonos porque no llegaba nada
static bool s_aviso_mudo = false;           // (grabando) ya se avisó de que no llega sonido por ninguna
static uint8_t s_bateria_baja = 0;          // lecturas seguidas por debajo de BATERIA_MIN

// Pantallas
static lv_obj_t *s_g_aviso_rec, *s_g_rec_txt, *s_g_rec_nivel, *s_g_btn, *s_g_btn_ico, *s_g_btn_txt, *s_g_info, *s_g_aviso,
    *s_g_lista, *s_g_sens[GRAB_SENS_N], *s_g_sens_fila, *s_g_tit_lista;
static lv_obj_t *s_v_nombre, *s_v_sub, *s_v_tiempo, *s_v_barra, *s_v_play, *s_v_vol, *s_v_campo, *s_v_aviso, *s_v_atras10,
    *s_v_mas10, *s_v_borrar, *s_v_guardar_nombre;
static uint32_t s_v_id = 0;

static void ir(PantallaId id)
{
    if (!ui_bd_en_prueba()) mostrar(id);
}

static GrabacionBd *buscar(uint32_t id)
{
    BaseDatos *bd = ui_bd_datos();
    if (!bd || !id) return nullptr;
    int i = bd->indice_grabacion(id);
    return i < 0 ? nullptr : &bd->grabaciones[i];
}

static void quitar(uint32_t id)
{
    BaseDatos *bd = ui_bd_datos();
    int i = bd ? bd->indice_grabacion(id) : -1;
    if (i >= 0) bd->grabaciones.erase(bd->grabaciones.begin() + i);
}

void ui_grab_ruta(const char *fid, char *out, size_t n) { snprintf(out, n, "%s/grabaciones/%s.bvg", ui_bd_carpeta(), fid); }

// «7 dic 2026 18:30» (en inglés, «Dec 7, 2026 18:30») en hora local (o "" sin hora fiable).
static void fecha_txt(uint32_t unix, char *out, size_t n)
{
    out[0] = 0;
    if (!unix) return;
    time_t t = (time_t)unix;
    struct tm lt;
    localtime_r(&t, &lt);
    char f[32];
    idioma_fecha(f, sizeof(f), FECHA_CORTA_ANYO, lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday);
    snprintf(out, n, "%s %d:%02d", f, lt.tm_hour, lt.tm_min);
}

static void sub_txt(const GrabacionBd &g, char *out, size_t n)
{
    char f[40], d[16];
    fecha_txt(g.fecha, f, sizeof(f));
    grab_tiempo(grab_ms(g.bytes), d, sizeof(d));
    if (g.estado == GRAB_GRABANDO)
        snprintf(out, n, TXT(GRABANDO_SI_SE_CORTO_LA_LUZ_SE), f, f[0] ? " · " : "");
    else
        snprintf(out, n, "%s%s%s%s", f, f[0] ? " · " : "", d, g.recuperada ? TXT(RECUPERADA_TRAS_UN_CORTE) : "");
}

static bool grabando() { return s_fase == G_EMPEZANDO || s_fase == G_GRABANDO; }
bool ui_grab_ocupada()
{
    return s_fase != G_PARADA || s_rep_sonando || s_rep_cerrando || s_rep_ticket || s_rc_ticket || s_br_ticket ||
           s_br_pendiente || s_br_guardando || s_guardando_ajuste || s_renombrando || s_cp.id || s_cp_ticket ||
           s_cp_soltando;
}

// =====================================================================================================
// Piezas de la pantalla
// =====================================================================================================
static void aviso(lv_obj_t *l, lv_color_t col, const char *t)
{
    if (!l) return;
    lv_obj_set_style_text_color(l, col, 0);
    lv_label_set_text(l, t);
    if (t[0]) lv_obj_clear_flag(l, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(l, LV_OBJ_FLAG_HIDDEN);
}

// El aviso de la Grabadora y, si está, el de la grabación rápida (V8): la grabación puede seguir en cualquiera.
static void aviso_g(lv_color_t col, const char *t)
{
    aviso(s_g_aviso, col, t);
    if (s_eg) aviso(s_rap.aviso, col, t);
}

static lv_obj_t *fila_botones(lv_obj_t *c)
{
    lv_obj_t *f = lv_obj_create(c);
    lv_obj_remove_style_all(f);
    lv_obj_set_size(f, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(f, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(f, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(f, 4, 0);
    lv_obj_set_style_pad_column(f, 6, 0);
    lv_obj_set_style_pad_row(f, 6, 0);
    lv_obj_clear_flag(f, LV_OBJ_FLAG_SCROLLABLE);
    return f;
}

static lv_obj_t *boton(lv_obj_t *fila, lv_group_t *g, const char *t, lv_event_cb_t cb, void *dato, bool crece = true)
{
    lv_obj_t *b = boton_texto(fila, g, t, cb, dato);
    lv_obj_set_height(b, alto_fila() + 2);
    lv_obj_set_style_pad_hor(b, 8, 0);
    if (crece) lv_obj_set_flex_grow(b, 1);
    return b;
}

static void texto_boton(lv_obj_t *b, const char *t)
{
    if (b) lv_label_set_text(lv_obj_get_child(b, 0), t);
}

// Diálogo «¿Borrar?» / «¿Guardar o descartar cambios?» (encima de la pantalla de escuchar)
static lv_obj_t *s_dlg_fondo, *s_dlg_txt, *s_dlg_btn[3];
static void (*s_dlg_acc[3])();
static bool s_dlg_abierto = false;
static lv_group_t *s_grp_dlg = nullptr;

static void dlg_cerrar()
{
    if (!s_dlg_abierto) return;
    s_dlg_abierto = false;
    if (s_dlg_fondo) lv_obj_add_flag(s_dlg_fondo, LV_OBJ_FLAG_HIDDEN);
    if (s_grp_dlg) lv_group_remove_all_objs(s_grp_dlg);
    if (!ui_bd_en_prueba()) entrada_set_grupo(pantalla(pantalla_actual()).grp);
}

static void dlg_cb(lv_event_t *e)
{
    int i = (int)(uintptr_t)lv_event_get_user_data(e);
    if (!s_dlg_abierto || i < 0 || i > 2) return;
    void (*a)() = s_dlg_acc[i];
    dlg_cerrar();
    if (a) a();
}

static void dlg_crear(Pantalla &p)
{
    s_dlg_abierto = false;
    s_dlg_fondo = lv_obj_create(p.scr);
    lv_obj_remove_style_all(s_dlg_fondo);
    lv_obj_set_size(s_dlg_fondo, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(s_dlg_fondo, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(s_dlg_fondo, LV_OPA_70, 0);
    lv_obj_add_flag(s_dlg_fondo, LV_OBJ_FLAG_HIDDEN);
    lv_obj_t *t = lv_obj_create(s_dlg_fondo);
    lv_obj_remove_style_all(t);
    lv_obj_set_size(t, 296, LV_SIZE_CONTENT);
    lv_obj_center(t);
    lv_obj_set_style_bg_color(t, C_TARJETA, 0);
    lv_obj_set_style_bg_opa(t, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(t, 12, 0);
    lv_obj_set_style_pad_all(t, 10, 0);
    lv_obj_set_style_pad_row(t, 8, 0);
    lv_obj_set_flex_flow(t, LV_FLEX_FLOW_COLUMN);
    s_dlg_txt = parrafo(t, T_NORMAL, C_TEXTO, "");
    for (int i = 0; i < 3; i++) {
        s_dlg_btn[i] = boton_texto(t, nullptr, "", dlg_cb, (void *)(uintptr_t)i);
        lv_obj_set_width(s_dlg_btn[i], LV_PCT(100));
        lv_obj_set_height(s_dlg_btn[i], alto_fila() + 2);
    }
}

static void dlg_abrir(const char *texto, const char *b0, void (*a0)(), const char *b1, void (*a1)(), const char *b2,
                      void (*a2)())
{
    const char *b[3] = {b0, b1, b2};
    void (*a[3])() = {a0, a1, a2};
    lv_label_set_text(s_dlg_txt, texto);
    lv_group_remove_all_objs(s_grp_dlg);
    for (int i = 0; i < 3; i++) {
        s_dlg_acc[i] = a[i];
        if (b[i]) {
            texto_boton(s_dlg_btn[i], b[i]);
            lv_obj_clear_flag(s_dlg_btn[i], LV_OBJ_FLAG_HIDDEN);
            lv_group_add_obj(s_grp_dlg, s_dlg_btn[i]);
        } else {
            lv_obj_add_flag(s_dlg_btn[i], LV_OBJ_FLAG_HIDDEN);
        }
    }
    // (V8) Encima de la pantalla en la que se esté: la de escuchar o la de la grabación rápida.
    if (!ui_bd_en_prueba() && lv_obj_get_parent(s_dlg_fondo) != pantalla(pantalla_actual()).scr)
        lv_obj_set_parent(s_dlg_fondo, pantalla(pantalla_actual()).scr);
    lv_obj_clear_flag(s_dlg_fondo, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(s_dlg_fondo);
    if (!ui_bd_en_prueba()) entrada_set_grupo(s_grp_dlg);
    lv_group_focus_obj(s_dlg_btn[0]);
    s_dlg_abierto = true;
}

// =====================================================================================================
// Grabar
// =====================================================================================================
static void soltar_escritor()
{
    if (s_esc.buf) {
        memset(s_esc.buf, 0, ANILLO_GRAB);   // era sonido: a cero (7.5)
        free(s_esc.buf);
    }
    if (s_esc.claro) cripto_borrar(s_esc.claro, FLUJO_BLOQUE);
    free(s_esc.claro);
    free(s_esc.cif);
    if (s_esc.a) ss_cerrar(s_esc.a);   // (solo si no llegó a terminar; ya sin trabajo de fondo en marcha)
    flujo_borrar(&s_esc.f);
    memset(static_cast<void *>(&s_esc), 0, sizeof(s_esc));   // (todo a cero; el anillo se vuelve a preparar con anillo_preparar)
}

// Tarea de fondo: cifra el anillo por bloques de 8 KB y los escribe; sincroniza cada ~1 s. (V8) Por vueltas: escribe
// lo que haya (ESC_VUELTA bloques como mucho) y vuelve; grab_paso la lanza otra vez cuando hay un bloque entero.
static void escritor_acabar(Escritor &e, bool error)
{
    if (error) e.error = true;
    if (e.a) {
        bool cerrado = ss_cerrar(e.a);
        e.a = nullptr;
        if (!error && e.ok && !cerrado) {
            e.ok = false;
            e.error = true;
        }
    }
    e.fin = true;
}

static void trabajo_escribir(void *)
{
    Escritor &e = s_esc;
    if (e.fin) return;
    if (!e.a) {
        e.ok = false;
        e.a = ss_abrir(e.ruta, SS_CREAR);
        // (v0.7.11) Cada escritura sabe dónde va ('pos'): si la tarjeta falla una vez, se repite ahí (ss_anadir).
        if (!e.a || !ss_anadir(e.a, 0, e.f.cab, CONT_CAB, &e.repetidas) ||
            !ss_sincronizar_en(e.a, CONT_CAB, &e.repetidas)) {
            escritor_acabar(e, true);
            return;
        }
        e.pos = CONT_CAB;
        e.sin_sync = 0;
    }
    uint32_t hechos = 0;
    for (;;) {
        if (e.cortar) {   // (pruebas) lo escrito se queda, sin último bloque: como un corte de luz
            escritor_acabar(e, false);
            break;
        }
        uint32_t hay = anillo_lleno(&e.anillo), queda = e.limite - e.escritos;
        if (hay >= FLUJO_BLOQUE && queda >= FLUJO_BLOQUE) {
            if (hechos >= ESC_VUELTA) break;   // deja pasar a otros trabajos; sigue en la vuelta siguiente
            anillo_sacar(&e.anillo, e.claro, FLUJO_BLOQUE);
            if (!flujo_cifrar(&e.f, e.claro, FLUJO_BLOQUE, false, e.cif) ||
                !ss_anadir(e.a, e.pos, e.cif, FLUJO_BLOQUE_CIF, &e.repetidas)) {
                escritor_acabar(e, true);
                break;
            }
            e.pos += FLUJO_BLOQUE_CIF;
            e.escritos += FLUJO_BLOQUE;
            hechos++;
            if (++e.sin_sync >= SYNC_CADA) {
                e.sin_sync = 0;
                if (!ss_sincronizar_en(e.a, e.pos, &e.repetidas)) {
                    escritor_acabar(e, true);
                    break;
                }
            }
            continue;
        }
        if (queda < FLUJO_BLOQUE && hay >= queda) e.lleno = true;   // la pantalla para el micrófono
        if (e.parar) {
            // El micrófono ya está parado (mic_parar espera a su tarea): lo que hay en el anillo es todo. Se vuelve
            // a mirar por si llegó algo entre la cuenta de arriba y la parada.
            hay = anillo_lleno(&e.anillo);
            if (hay >= FLUJO_BLOQUE && queda >= FLUJO_BLOQUE) continue;   // aún quedan bloques enteros
            // Lo que quede (menos de un bloque, sin pasar del límite) va en el último.
            uint32_t k = (hay < queda ? hay : queda) & ~1u;
            anillo_sacar(&e.anillo, e.claro, k);
            while (anillo_lleno(&e.anillo)) anillo_sacar(&e.anillo, e.cif, FLUJO_BLOQUE);   // lo que pasa del límite
            if (!flujo_cifrar(&e.f, e.claro, k, true, e.cif) || !ss_anadir(e.a, e.pos, e.cif, k + TAG_TAM, &e.repetidas)) {
                escritor_acabar(e, true);
                break;
            }
            e.escritos += k;
            e.ok = true;
            escritor_acabar(e, false);
            break;
        }
        break;   // nada entero por ahora: grab_paso la vuelve a lanzar
    }
    cripto_borrar(e.claro, FLUJO_BLOQUE);
}

static void pintar_grab();
static void pintar_lista();

static void deshacer_inicio() { quitar(s_rec_id); }

static void guardado_inicio(bool ok)
{
    if (s_fase != G_EMPEZANDO && s_fase != G_TERMINANDO) return;
    if (!ok) {
        mic_parar();
        soltar_escritor();
        s_fase = G_PARADA;
        s_rec_id = 0;
        aviso_g(C_ROJO, TXT(NO_SE_PUDO_GUARDAR_EN_LA_MICROSD_5));
        pintar_grab();
        pintar_lista();
        return;
    }
    s_inicio_guardado = true;   // ui_grab_loop lanza el escritor
}

static uint16_t s_pico_vista = 0;

// Empieza a grabar. 'falso' (pruebas): audio falso en vez del micrófono.
static bool grab_empezar(bool falso)
{
    if (s_fase != G_PARADA || s_rep_sonando || s_rep_cerrando || s_rep_ticket || s_rc_ticket || s_br_ticket ||
        s_cp.id || s_cp_ticket || s_cp_soltando) {
        aviso_g(C_AMBAR, TXT(UN_MOMENTO_ESTA_TERMINANDO_OTRA));
        return false;
    }
    BaseDatos *bd = ui_bd_datos();
    if (!bd) {
        aviso_g(C_AMBAR, ui_bd_por_que_no());
        return false;
    }
    if (ui_bd_ocupada() || cripto_ocupado()) {
        aviso_g(C_AMBAR, TXT(GUARDANDO_VUELVE_A_INTENTARLO_EN));
        return false;
    }
    if (bd->grabaciones.size() >= BD_MAX_GRABACIONES) {
        aviso_g(C_ROJO, TXT(YA_HAY_200_GRABACIONES_BORRA));
        return false;
    }
    uint64_t libres = s_libres_prueba;
    if (!libres && !ss_espacio_libre(&libres)) {
        aviso_g(C_ROJO, TXT(NO_SE_PUEDE_LEER_EL_ESPACIO));
        return false;
    }
    uint32_t seg = grab_segundos_posibles(libres);
    if (seg < GRAB_MIN_S) {
        aviso_g(C_ROJO, TXT(QUEDA_MUY_POCO_ESPACIO_EN_LA));
        return false;
    }
    memset(static_cast<void *>(&s_esc), 0, sizeof(s_esc));
    s_esc.buf = (uint8_t *)mem_datos(ANILLO_GRAB);
    s_esc.claro = (uint8_t *)mem_datos(FLUJO_BLOQUE);
    s_esc.cif = (uint8_t *)mem_datos(FLUJO_BLOQUE_CIF);
    if (!s_esc.buf || !s_esc.claro || !s_esc.cif || !anillo_preparar(&s_esc.anillo, s_esc.buf, ANILLO_GRAB)) {
        soltar_escritor();
        aviso_g(C_ROJO, TXT(NO_HAY_MEMORIA_PSRAM_PARA_GRABAR));
        return false;
    }
    uint8_t r[8];
    char fid[BD_ARCH_FID + 1];
    char carpeta[SS_RUTA_MAX];
    // (V8) Con la clave pública de la bóveda (modo 2): así sigue grabando aunque se bloquee (5.7). Solo si la bóveda
    // aún no la tiene (no se pudo guardar la cabecera nueva), con la DEK, como antes.
    uint8_t pub[X25519_TAM];
    bool con_pub = ui_bd_publica(pub);
    bool nuevo = con_pub ? flujo_nuevo_publica(&s_esc.f, pub, CONT_GRABACION)
                         : flujo_nuevo(&s_esc.f, ui_bd_dek(), CONT_GRABACION);
    if (!trng_llenar(r, sizeof(r)) || !nuevo) {
        soltar_escritor();
        aviso_g(C_ROJO, TXT(EL_GENERADOR_ALEATORIO_NO_2));
        return false;
    }
    for (int i = 0; i < 8; i++) snprintf(fid + 2 * i, 3, "%02x", r[i]);
    ui_grab_ruta(fid, s_esc.ruta, sizeof(s_esc.ruta));
    snprintf(carpeta, sizeof(carpeta), "%s/grabaciones", ui_bd_carpeta());
    if (!ss_crear_carpeta(carpeta)) {
        soltar_escritor();
        aviso_g(C_ROJO, TXT(NO_SE_PUDO_CREAR_LA_CARPETA_DE));
        return false;
    }
    s_esc.limite = (seg >= GRAB_MAX_S ? GRAB_MAX_BYTES : seg * GRAB_BYTES_S) & ~1u;
    if (s_limite_prueba && s_limite_prueba < s_esc.limite) s_esc.limite = s_limite_prueba & ~1u;
    mic_poner_ruta(ajustes_micro());   // la pareja de micrófonos que funcionó la última vez (v0.7.10)
    uint16_t zum[ZUM_MAX];
    ajustes_zumbido(zum);              // los tonos fijos que midió Diagnóstico (v0.7.11; ninguno = sin filtro)
    mic_poner_zumbido(zum);
    if (!mic_empezar(&s_esc.anillo, bd->grab_sens, falso, SEMILLA_PRUEBA)) {
        soltar_escritor();
        char t[120];
        snprintf(t, sizeof(t), TXT(NO_SE_PUEDE_GRABAR), audio_error());
        aviso_g(C_ROJO, t);
        return false;
    }
    // Se apunta en el índice cifrado ANTES de escribir audio: si se va la luz, se sabe qué cerrar (7.3).
    GrabacionBd g;
    g.id = bd->nuevo_id();
    g.fecha = ui_bd_ahora();
    g.estado = GRAB_GRABANDO;
    memcpy(g.fid, fid, sizeof(g.fid));
    char nombre[64];
    if (g.fecha) {
        time_t t = (time_t)g.fecha;
        struct tm lt;
        localtime_r(&t, &lt);
        grab_nombre(nombre, sizeof(nombre), (uint8_t)lt.tm_mday, (uint8_t)(lt.tm_mon + 1), (uint8_t)lt.tm_hour,
                    (uint8_t)lt.tm_min, 0);
    } else {
        grab_nombre(nombre, sizeof(nombre), 0, 0, 0, 0, (uint32_t)bd->grabaciones.size() + 1);
    }
    if (!g.nombre.poner(nombre, BD_MAX_NOMBRE_GRAB)) {
        mic_parar();
        soltar_escritor();
        aviso_g(C_ROJO, TXT(NO_HAY_MEMORIA_PARA_GRABAR));
        return false;
    }
    s_rec_id = g.id;
    bd->grabaciones.push_back(std::move(g));
    if (!ui_bd_guardar_util(deshacer_inicio, guardado_inicio)) {
        deshacer_inicio();
        mic_parar();
        soltar_escritor();
        s_rec_id = 0;
        aviso_g(C_ROJO, TXT(NO_SE_PUDO_GUARDAR_EN_LA_MICROSD_5));
        return false;
    }
    s_fase = G_EMPEZANDO;
    s_inicio_guardado = false;
    s_ticket_esc = 0;
    s_rap.activa = s_rap.suelta = false;
    s_falso = falso;
    s_t_bateria = millis();
    s_bateria_baja = 0;
    s_perdidos_fin = 0;
    s_pico_vista = 0;
    s_ruta_cambiada = false;
    s_aviso_mudo = false;
    if (seg < GRAB_MAX_S) {
        char t[120], d[16];
        grab_tiempo(seg * 1000u, d, sizeof(d));
        snprintf(t, sizeof(t), TXT(POCO_ESPACIO_EN_LA_MICROSD_SOLO), d);
        aviso_g(C_AMBAR, t);
    } else {
        aviso_g(C_TEXTO2, "");
    }
    pintar_grab();
    return true;
}

// Para el micrófono y apunta cómo fue (sonido perdido o saturado, para el aviso de después).
static void parar_micro()
{
    s_perdidos_fin = mic_perdidos();
    mic_parar();
    audio_calidad(&s_cal_grab);
}

// Para de grabar y guarda lo grabado (en segundo plano). 'motivo': por qué ("" = lo pidió el usuario).
static void grab_parar(const char *motivo)
{
    if (!grabando()) return;
    parar_micro();
    s_esc.parar = true;
    // (Si el escritor aún no ha empezado, al lanzarlo verá 'parar' y terminará enseguida con lo que haya.)
    s_fase = G_TERMINANDO;
    if (motivo && motivo[0]) aviso_g(C_AMBAR, motivo);
    pintar_grab();
}

static void deshacer_fin()
{
    GrabacionBd *g = buscar(s_rec_id);
    if (g) g->estado = GRAB_GRABANDO;   // como sigue en la tarjeta: al volver a entrar se arregla (7.3)
}

static void guardado_fin(bool ok)
{
    GrabacionBd *g = buscar(s_rec_id);
    char d[16] = "", t[160];
    if (g) grab_tiempo(grab_ms(g->bytes), d, sizeof(d));
    if (ok) {
        // Cómo fue (v0.7.9, para averiguar el «se oye entrecortado»): trozos perdidos y sonido en el tope.
        const AudioCalidad &c = s_cal_grab;
        bool saturado = c.muestras && (uint64_t)c.saturadas * 200u > c.muestras;   // más del 0,5 %
        char x[110] = "";
        if (s_perdidos_fin)
            snprintf(x, sizeof(x), TXT(OJO_LA_MICROSD_IBA_LENTA_Y_SE));
        else if (c.cortes)
            snprintf(x, sizeof(x), TXT(OJO_SE_PERDIERON_TROCITOS_DE), (unsigned long)c.cortes);
        else if (!s_falso)
            snprintf(x, sizeof(x), TXT(SIN_CORTES));
        snprintf(t, sizeof(t), TXT(GRABACION_GUARDADA), d, x,
                 saturado ? TXT(EL_SONIDO_LLEGO_AL_TOPE_SONARA) : "");
        aviso_g((s_perdidos_fin || c.cortes || saturado) ? C_AMBAR : C_VERDE, t);
    } else {
        aviso_g(C_AMBAR, TXT(LA_GRABACION_ESTA_EN_LA_MICROSD));
        s_rc_t = millis();
    }
    soltar_escritor();
    s_fase = G_PARADA;
    s_rec_id = 0;
    s_ticket_esc = 0;
    pintar_grab();
    pintar_lista();
}

static void pintar_rap();
static void rap_olvidar_ultima();
static void rap_medir();

static void escritor_terminado()
{
    // (V8, 5.9) La rápida: no hay índice. Su subclave se queda (solo abre ESA grabación) para oírla justo después.
    if (s_rap.activa) {
        s_rap.activa = false;
        rap_olvidar_ultima();
        char d[16] = "", t[160];
        grab_tiempo(grab_ms(s_esc.escritos), d, sizeof(d));
        if (s_esc.ok) {
            s_rap.hay_ultima = true;
            snprintf(s_rap.ruta_ultima, sizeof(s_rap.ruta_ultima), "%s", s_esc.ruta);
            snprintf(s_rap.info_ultima, sizeof(s_rap.info_ultima), "%s", s_rap.ruta_info);
            s_rap.bytes_ultima = s_esc.escritos;
            s_rap.nivel_ultima = mic_nivel();
            memcpy(static_cast<void *>(&s_rap.recordado), &s_esc.f, sizeof(Flujo));
            s_rap.ayuda.privada = ui_bd_ayuda_flujo() ? ui_bd_ayuda_flujo()->privada : nullptr;
            s_rap.ayuda.recordado = &s_rap.recordado;
            flujo_fijar_ayuda(&s_rap.ayuda);
            s_rap.t_uso = millis();
            snprintf(t, sizeof(t), TXT(RAPIDA_GUARDADA), d);
            aviso_g(C_VERDE, t);
        } else {
            // Lo grabado se queda (cifrado) y se cierra al entrar con la contraseña, como tras un corte de luz.
            aviso_g(C_ROJO, TXT(LA_MICROSD_FALLO_AL_GUARDAR_EL));
        }
        soltar_escritor();
        s_fase = G_PARADA;
        s_ticket_esc = 0;
        pintar_grab();
        return;
    }
    GrabacionBd *g = buscar(s_rec_id);
    if (s_esc.ok && g) {
        g->estado = GRAB_LISTA;
        g->bytes = s_esc.escritos;
        g->nivel = mic_nivel();   // para subirla al escucharla si se grabó floja (v0.7.10)
        s_fase = G_GUARDAR;   // (se guarda en cuanto ui_bd esté libre)
        return;
    }
    if (!ui_bd_datos()) {
        // (V8, 5.7) Siguió grabando con la bóveda bloqueada: en el índice sigue «grabando» y se cierra al volver a
        // entrar (7.3); queda en la lista de la Grabadora.
        aviso_g(s_esc.ok ? C_VERDE : C_ROJO, s_esc.ok ? TXT(RAPIDA_GUARDADA_AL_ENTRAR) : TXT(LA_MICROSD_FALLO_AL_GUARDAR_EL));
        s_rap.suelta = false;
        soltar_escritor();
        s_fase = G_PARADA;
        s_rec_id = 0;
        s_ticket_esc = 0;
        pintar_grab();
        return;
    }
    // La tarjeta falló a mitad: la grabación sigue «grabando» en el índice; se cierra con lo que haya (7.3).
    aviso_g(C_ROJO, TXT(LA_MICROSD_FALLO_AL_GUARDAR_EL));
    soltar_escritor();
    s_fase = G_PARADA;
    s_rec_id = 0;
    s_ticket_esc = 0;
    s_rc_t = 0;   // intentar cerrarla enseguida
    pintar_grab();
    pintar_lista();
}

static void alternar_grabacion()
{
    if (grabando()) grab_parar("");
    else if (s_fase == G_PARADA) grab_empezar(ui_bd_en_prueba());   // (las pruebas, siempre con audio falso)
}

static void grabar_cb(lv_event_t *) { alternar_grabacion(); }

// =====================================================================================================
// Recuperar tras un corte de luz (7.3) — en segundo plano, una cada vez
// =====================================================================================================
static void trabajo_recuperar(void *)
{
    uint64_t b = 0;
    ResultadoRecuperar r = flujo_recuperar(s_rc_ruta, s_rc_dek, CONT_GRABACION, &b);
    cripto_borrar(s_rc_dek, sizeof(s_rc_dek));
    // Sin cabecera entera o de otra bóveda: no queda nada que oír. El archivo, fuera (con ceros).
    if (r == FR_SIN_CABECERA || r == FR_DANADO) ss_borrar_seguro(s_rc_ruta);
    s_rc_bytes = b;
    s_rc_res = r;
}

// Lanza la recuperación de la primera «grabando» que haya (que no sea la que se graba ahora).
static bool recuperar_siguiente()
{
    if (s_fase != G_PARADA || s_rep_sonando || s_rep_cerrando || s_rep_ticket || s_rc_ticket || s_br_ticket ||
        s_br_guardando || s_cp.id || s_cp_ticket || s_cp_soltando || cripto_ocupado() || ui_bd_ocupada())
        return false;
    BaseDatos *bd = ui_bd_datos();
    if (!bd) return false;
    for (const GrabacionBd &g : bd->grabaciones) {
        if (g.estado != GRAB_GRABANDO) continue;
        const uint8_t *dek = ui_bd_dek();
        if (!dek) return false;
        s_rc_id = g.id;
        ui_grab_ruta(g.fid, s_rc_ruta, sizeof(s_rc_ruta));
        memcpy(s_rc_dek, dek, CLAVE_TAM);
        s_rc_res = FR_ERROR_SD;
        s_rc_ticket = cripto_lanzar_n(trabajo_recuperar, nullptr);
        if (!s_rc_ticket) cripto_borrar(s_rc_dek, sizeof(s_rc_dek));
        return s_rc_ticket != 0;
    }
    return false;
}

static void recuperado_guardado(bool) { pintar_lista(); }

static void recuperacion_terminada()
{
    s_rc_ticket = 0;
    s_rc_hecho_alguna = true;
    GrabacionBd *g = buscar(s_rc_id);
    ResultadoRecuperar r = s_rc_res;
    if (!g) return;
    if (r == FR_ERROR_SD) {   // se vuelve a intentar dentro de un rato (o al volver a entrar)
        s_rc_t = millis();
        return;
    }
    if (r == FR_COMPLETO || r == FR_CERRADO) {
        g->estado = GRAB_LISTA;
        g->bytes = s_rc_bytes > 0xFFFFFFFFull ? 0xFFFFFFFFu : (uint32_t)s_rc_bytes;
        g->recuperada = r == FR_CERRADO ? 1 : g->recuperada;
    } else {
        quitar(s_rc_id);   // no quedó nada que oír
    }
    // Si no se puede guardar ahora, lo de la tarjeta sigue «grabando» y se repetirá: el resultado es el mismo.
    if (!ui_bd_guardar_util(nullptr, recuperado_guardado)) s_rc_t = millis();
    pintar_lista();
}

// =====================================================================================================
// Escuchar
// =====================================================================================================
static void soltar_lector()
{
    if (s_rep.buf) {
        memset(s_rep.buf, 0, ANILLO_REP);
        free(s_rep.buf);
    }
    if (s_rep.claro) cripto_borrar(s_rep.claro, FLUJO_BLOQUE);
    free(s_rep.claro);
    free(s_rep.cif);
    if (s_rep.a) ss_cerrar(s_rep.a);   // (ya sin trabajo de fondo en marcha)
    flujo_borrar(&s_rep.f);
    cripto_borrar(&s_rep, sizeof(s_rep));
}

// Tarea de fondo: descifra bloque a bloque y lo pasa al anillo (la tarea pequeña lo lleva al altavoz). (V8) Por
// vueltas: llena el anillo (1 MB, 32 s) todo lo que puede, en trozos grandes, y deja la tarea libre; rep_paso la
// vuelve a lanzar cuando caben REP_TROZO más. Así las grabaciones largas suenan sin tirones aunque la pantalla use el
// bus de la microSD, y entre vuelta y vuelta se puede guardar la base de datos.
// --- La subclave preparada (V8) -----------------------------------------------------------------------------
static const Flujo *llave_memo() { return s_eg && s_llave.lista ? &s_llave.f : nullptr; }

// Tarea de fondo: abre la cabecera de la grabación y guarda su subclave (lo que cuesta el X25519).
static void trabajo_llave(void *)
{
    Llave &k = s_llave;
    SsArchivo *a = ss_abrir(k.ruta, SS_LEER);
    uint8_t cab[CONT_CAB], tipo = 0;
    Flujo f;
    bool ok = a && ss_leer_en(a, 0, cab, CONT_CAB) == CONT_CAB && flujo_abrir(&f, k.dek, cab, &tipo) &&
              tipo == CONT_GRABACION;
    ss_cerrar(a);
    cripto_borrar(k.dek, sizeof(k.dek));
    if (ok) {
        memcpy(static_cast<void *>(&k.f), &f, sizeof(Flujo));
        __sync_synchronize();
        k.lista = true;
    }
    flujo_borrar(&f);
}

// A cero ya (solo con la tarea de fondo libre: nadie la está usando).
static void llave_olvidar_ya()
{
    flujo_borrar(&s_llave.f);
    s_llave.lista = false;
    s_llave.id = 0;
}

// Desde grab_paso: suelta la que ya no hace falta y prepara la de la grabación abierta.
static void llave_paso()
{
    if (!s_eg) return;
    Llave &k = s_llave;
    if (k.ticket && cripto_terminado(k.ticket)) k.ticket = 0;
    if (k.ticket || cripto_ocupado()) return;   // (un trabajo de fondo la puede estar usando)
    if (k.id && k.id != k.quiero) llave_olvidar_ya();
    if (!k.quiero || k.id == k.quiero) return;   // ya está (o ya se intentó: si no se pudo, se calcula al sonar)
    GrabacionBd *g = buscar(k.quiero);
    const uint8_t *dek = ui_bd_dek();
    if (!g || g->estado != GRAB_LISTA || !dek || ui_bd_ocupada()) return;
    ui_grab_ruta(g->fid, k.ruta, sizeof(k.ruta));
    memcpy(k.dek, dek, CLAVE_TAM);
    k.id = k.quiero;
    k.ticket = cripto_lanzar_n(trabajo_llave, nullptr);
    if (!k.ticket) {
        cripto_borrar(k.dek, sizeof(k.dek));
        k.id = 0;
    }
}

static void lector_acabar(Lector &l, bool error)
{
    if (error) l.error = true;
    ss_cerrar(l.a);
    l.a = nullptr;
    flujo_borrar(&l.f);
    l.fin = true;
}

static void trabajo_reproducir(void *)
{
    Lector &l = s_rep;
    if (l.fin) return;
    if (!l.a) {
        l.error = false;
        l.a = ss_abrir(l.ruta, SS_LEER);
        uint8_t cab[CONT_CAB], tipo = 0;
        bool ok = l.a && ss_leer_en(l.a, 0, cab, CONT_CAB) == CONT_CAB &&
                  flujo_abrir_memo(&l.f, l.dek, cab, &tipo, llave_memo()) &&
                  tipo == CONT_GRABACION && flujo_medir(ss_tam_abierto(l.a), &l.llenos, &l.resto);
        cripto_borrar(l.dek, sizeof(l.dek));
        if (!ok) {
            lector_acabar(l, true);
            return;
        }
        l.sig = l.desde;
    }
    while (!l.parar && l.sig <= l.llenos && anillo_libre(&l.anillo) >= FLUJO_BLOQUE) {
        size_t n = 0;
        if (!flujo_leer_bloque(l.a, &l.f, l.sig, l.llenos, l.resto, l.cif, l.claro, &n)) {
            lector_acabar(l, true);   // 7.3: si falla una etiqueta, se aborta
            cripto_borrar(l.claro, FLUJO_BLOQUE);
            return;
        }
        anillo_meter(&l.anillo, l.claro, (uint32_t)n);   // (cabe: se miró antes de leer)
        l.sig++;
    }
    cripto_borrar(l.claro, FLUJO_BLOQUE);
    if (l.parar || l.sig > l.llenos) lector_acabar(l, false);
}

// --- Copia descifrada en la PSRAM (v0.7.10) -------------------------------------------------------------------
// Tarea de fondo: descifra en la copia los bloques que faltan, primero los que van a sonar (copia_siguiente). Si
// la pantalla pide 'ceder' (hay que guardar la base de datos), sale y deja el archivo abierto: copia_paso la
// vuelve a lanzar después y sigue donde iba.
static void trabajo_copiar(void *)
{
    CopiaRep &k = s_cp;
    if (!k.l) {
        uint32_t bytes = 0;
        k.l = llenado_abrir(k.ruta, k.dek, &bytes, llave_memo());
        cripto_borrar(k.dek, sizeof(k.dek));
        if (!k.l || bytes != k.c.n) {
            llenado_cerrar(k.l);
            k.l = nullptr;
            k.error = true;
            return;
        }
    }
    while (!k.parar && !k.ceder) {
        int r = llenado_paso(k.l, &k.c);
        if (r < 0) {
            k.error = true;   // 7.3: un bloque que no descifra (o la tarjeta falla): se aborta
            break;
        }
        if (r == 0) break;   // entera
    }
    if (k.error || k.parar || copia_completa(&k.c)) {
        llenado_cerrar(k.l);
        k.l = nullptr;
    }
}

// Suelta la copia ahora mismo (sin trabajo de fondo en marcha): a cero y fuera.
static void copia_soltar_ya()
{
    llenado_cerrar(s_cp.l);
    uint32_t ceros = 0;
    if (s_cp.c.datos) {
        memset(s_cp.c.datos, 0, s_cp.tam);   // era sonido descifrado: a cero (7.5)
        if (s_cp_mirar) {                    // (pruebas) se comprueba, byte a byte
            const uint32_t *w = (const uint32_t *)s_cp.c.datos;
            for (uint32_t i = 0; i < s_cp.tam / 4u; i++)
                if (w[i] == 0) ceros += 4;
        } else {
            ceros = s_cp.tam;
        }
        free(s_cp.c.datos);
    }
    cripto_borrar(static_cast<void *>(&s_cp), sizeof(s_cp));   // (también la DEK si no llegó a abrir el archivo)
    s_cp_ceros = ceros;
}

// Pide soltar la copia: al momento o, si la tarea de fondo la está llenando, en cuanto pare (copia_paso).
static void copia_soltar()
{
    if (s_cp_ticket) {
        s_cp.parar = true;
        s_cp_soltando = true;
    } else if (s_cp.id || s_cp.c.datos) {
        copia_soltar_ya();
    }
}

// Reserva la copia de la grabación 'id' y empieza a llenarla por 'pos'. false si no conviene o no cabe: entonces se
// escucha por trozos (las de más de 2 min, o con la PSRAM muy ocupada).
static bool copia_crear(uint32_t id, const char *ruta, uint32_t bytes, const uint8_t *dek, uint32_t pos)
{
    if (s_forzar_flujo || !bytes || bytes > COPIA_MAX_BYTES || s_cp.id || s_cp_ticket || s_cp_soltando) return false;
    if (!dek) return false;
    uint32_t tam = (bytes / COPIA_BLOQUE + 1u) * COPIA_BLOQUE;   // bloques enteros (el último también cabe)
    if (heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM) < (size_t)tam + COPIA_MARGEN) return false;
    uint8_t *d = (uint8_t *)mem_datos(tam);
    if (!d) return false;
    cripto_borrar(static_cast<void *>(&s_cp), sizeof(s_cp));
    if (!copia_preparar(&s_cp.c, d, bytes)) {
        free(d);
        return false;
    }
    s_cp.tam = tam;
    s_cp.id = id;
    snprintf(s_cp.ruta, sizeof(s_cp.ruta), "%s", ruta);
    memcpy(s_cp.dek, dek, CLAVE_TAM);
    s_cp.c.leyendo.store(pos);
    // Si la tarea de fondo está ocupada (guardando), copia_paso la lanza en cuanto quede libre.
    if (!cripto_ocupado() && !ui_bd_ocupada()) s_cp_ticket = cripto_lanzar_n(trabajo_copiar, nullptr);
    return true;
}

// Desde grab_paso: termina de soltarla, cede el turno a los guardados y relanza el trabajo si falta algo.
static void copia_paso()
{
    if (s_cp_ticket && cripto_terminado(s_cp_ticket)) s_cp_ticket = 0;
    if (s_cp_soltando && !s_cp_ticket) {
        s_cp_soltando = false;
        copia_soltar_ya();
    }
    if (!s_cp.id || s_cp_soltando) return;
    if (s_cp_ticket) {
        if (ui_bd_ocupada()) s_cp.ceder = true;   // que pase el guardado de la base de datos (luego sigue)
        return;
    }
    if (s_cp.error || s_cp.parar || copia_completa(&s_cp.c) || cripto_ocupado() || ui_bd_ocupada()) return;
    s_cp.ceder = false;
    s_cp_ticket = cripto_lanzar_n(trabajo_copiar, nullptr);
}

static void pintar_ver();

// (V8) Dónde se ven los avisos de lo que suena: la pantalla de escuchar o la de la grabación rápida.
static lv_obj_t *aviso_rep() { return s_rep_id == RAP_ID ? s_rap.aviso : s_v_aviso; }

// La DEK para oír la grabación rápida: ninguna (se abre con su subclave, flujo.h 'recordado'). En la flash.
static const uint8_t DEK_NINGUNA[CLAVE_TAM] = {0};

// Empieza a sonar la grabación 'id' (en 'ruta', 'bytes' de audio) por el byte 'pos'.
static bool rep_empezar_ruta(uint32_t id, const char *ruta, uint32_t bytes, uint16_t nivel, uint8_t vol,
                             const uint8_t *dek, uint32_t pos)
{
    s_rep_id = id;   // (para aviso_rep)
    if (s_fase != G_PARADA || s_rep_sonando || s_rep_cerrando || s_rep_ticket || s_br_ticket || s_cp_soltando) {
        aviso(aviso_rep(), C_AMBAR, TXT(UN_MOMENTO_ESTA_TERMINANDO_OTRA));
        return false;
    }
    if (pos >= bytes) pos = 0;
    pos &= ~1u;
    uint16_t ganancia = grab_ganancia_escucha(nivel);
    if (s_cp.id && (s_cp.id != id || s_cp.error)) copia_soltar();   // la de otra (o una que falló): fuera
    if (s_cp_soltando) {   // (la tarea de fondo aún la estaba llenando: en cuanto pare)
        s_rep_pos = pos;
        s_rep_reanudar_pendiente = true;
        return true;
    }
    // a) Con la copia de la PSRAM: la que ya hay de esta grabación, o una nueva (solo las de hasta 2 min).
    if ((s_cp.id == id && !s_cp.error) || copia_crear(id, ruta, bytes, dek, pos)) {
        s_cp.c.leyendo.store(pos);
        if (!voz_empezar_copia(&s_cp.c, pos, vol, ganancia)) {
            char t[120];
            snprintf(t, sizeof(t), TXT(NO_SE_PUEDE_ESCUCHAR), audio_error());
            aviso(aviso_rep(), C_ROJO, t);
            return false;
        }
        s_rep_modo = REP_COPIA;
    } else {
        // b) Leyendo la microSD por trozos grandes, hacia un anillo grande (V8): empieza a sonar con REP_PREVIO.
        if (cripto_ocupado()) {
            aviso(aviso_rep(), C_AMBAR, TXT(UN_MOMENTO_ESTA_TERMINANDO_OTRA));
            return false;
        }
        if (!dek) return false;
        memset(static_cast<void *>(&s_rep), 0, sizeof(s_rep));
        s_rep.buf = (uint8_t *)mem_datos(ANILLO_REP);
        s_rep.claro = (uint8_t *)mem_datos(FLUJO_BLOQUE);
        s_rep.cif = (uint8_t *)mem_datos(FLUJO_BLOQUE_CIF);
        if (!s_rep.buf || !s_rep.claro || !s_rep.cif || !anillo_preparar(&s_rep.anillo, s_rep.buf, ANILLO_REP)) {
            soltar_lector();
            aviso(aviso_rep(), C_ROJO, TXT(NO_HAY_MEMORIA_PSRAM_PARA));
            return false;
        }
        snprintf(s_rep.ruta, sizeof(s_rep.ruta), "%s", ruta);
        memcpy(s_rep.dek, dek, CLAVE_TAM);
        uint32_t total_bloques = bytes / FLUJO_BLOQUE, bloque = pos / FLUJO_BLOQUE;
        s_rep.desde = bloque > total_bloques ? total_bloques : bloque;
        s_rep.esperando = true;   // rep_paso empieza a sonar con REP_PREVIO en el anillo (o al llegar al final)
        s_rep_ticket = cripto_lanzar_n(trabajo_reproducir, nullptr);
        if (!s_rep_ticket) {
            soltar_lector();
            aviso(aviso_rep(), C_AMBAR, TXT(UN_MOMENTO_LA_TAREA_DE_FONDO));
            return false;
        }
        s_rep_vol = vol;
        s_rep_ganancia = ganancia;
        s_rep_modo = REP_FLUJO;
        s_rep_inicio = s_rep.desde * FLUJO_BLOQUE;
    }
    s_rep_pos = pos;
    s_rep_bytes = bytes;
    s_rep_sonando = true;
    s_rep_datos_fin = false;
    s_rep_fin_ok = false;
    aviso(aviso_rep(), C_TEXTO2, "");
    pintar_ver();
    pintar_rap();
    return true;
}

static bool rep_empezar(uint32_t id, uint32_t pos)
{
    if (id == RAP_ID) {   // (V8) la grabación rápida que se acaba de hacer
        if (!s_rap.hay_ultima) return false;
        s_rap.t_uso = millis();
        return rep_empezar_ruta(RAP_ID, s_rap.ruta_ultima, s_rap.bytes_ultima, s_rap.nivel_ultima, GRAB_VOL_DEF,
                                DEK_NINGUNA, pos);
    }
    GrabacionBd *g = buscar(id);
    BaseDatos *bd = ui_bd_datos();
    if (!g || !bd || g->estado != GRAB_LISTA) return false;
    char ruta[SS_RUTA_MAX];
    ui_grab_ruta(g->fid, ruta, sizeof(ruta));
    return rep_empezar_ruta(id, ruta, g->bytes, g->nivel, bd->grab_vol, ui_bd_dek(), pos);
}

static uint32_t rep_pos_bytes()
{
    uint32_t p = s_rep_pos;
    if (s_rep_sonando)
        p = s_rep_modo == REP_COPIA ? voz_posicion() : s_rep_inicio + (s_rep.esperando ? 0u : audio_bytes());
    return p > s_rep_bytes ? s_rep_bytes : p;
}

// Para lo que suena; 'al_final': empezará otra vez por el principio y la copia se suelta (a cero). En la pausa la
// copia se queda. Lo de la lectura por trozos se suelta cuando su tarea de fondo termine (rep_paso).
static void rep_parar(bool al_final)
{
    if (!s_rep_sonando) return;
    uint32_t pos = rep_pos_bytes();
    voz_parar();
    s_rep_sonando = false;
    if (s_rep_modo == REP_FLUJO) {
        s_rep.parar = true;
        s_rep_cerrando = true;
    }
    s_rep_pos = al_final ? 0 : (pos & ~1u);
    if (al_final) copia_soltar();
    pintar_ver();
    pintar_rap();
}

// (V8) Leyendo de la microSD: empieza a sonar cuando el anillo tiene REP_PREVIO (o ya está todo).
static void rep_empezar_voz()
{
    s_rep.esperando = false;
    if (!voz_empezar(&s_rep.anillo, s_rep_vol, s_rep_ganancia)) {
        s_rep.parar = true;
        s_rep_cerrando = true;
        s_rep_sonando = false;
        char t[120];
        snprintf(t, sizeof(t), TXT(NO_SE_PUEDE_ESCUCHAR), audio_error());
        aviso(aviso_rep(), C_ROJO, t);
        pintar_ver();
    }
}

static void rep_paso()
{
    llave_paso();
    copia_paso();
    if (s_rep_ticket && cripto_terminado(s_rep_ticket)) s_rep_ticket = 0;
    if (s_rep_sonando && s_rep_modo == REP_FLUJO) {
        if (s_rep.fin && !s_rep_ticket) {   // ya leyó todo (o falló)
            if (s_rep.error) {
                rep_parar(false);
                aviso(aviso_rep(), C_ROJO, TXT(ESTA_GRABACION_ESTA_DANADA_A));
            } else if (!s_rep_datos_fin) {
                if (s_rep.esperando) rep_empezar_voz();   // (era corta: ya está toda en el anillo)
                if (s_rep_sonando) {
                    voz_fin_datos();   // cuando suene lo último, termina
                    s_rep_datos_fin = true;
                }
            }
        } else if (!s_rep_ticket && !s_rep.fin && !s_rep.parar && !cripto_ocupado() &&
                   anillo_libre(&s_rep.anillo) >= REP_TROZO) {
            s_rep_ticket = cripto_lanzar_n(trabajo_reproducir, nullptr);   // otro trozo grande
        }
        if (s_rep_sonando && s_rep.esperando && anillo_lleno(&s_rep.anillo) >= REP_PREVIO) rep_empezar_voz();
    }
    if (s_rep_sonando) {
        if (s_rep_id == RAP_ID) s_rap.t_uso = millis();   // (5.9) oírla cuenta como uso: no caduca a mitad
        if (s_rep_modo == REP_COPIA && s_cp.error) {
            rep_parar(false);
            copia_soltar();
            aviso(aviso_rep(), C_ROJO, TXT(ESTA_GRABACION_ESTA_DANADA_UN));
        } else if ((s_rep_modo == REP_COPIA || s_rep_datos_fin) && voz_terminada()) {
            s_rep_fin_ok = true;
            audio_calidad(&s_cal_rep);
            rep_parar(true);
            char t[120];
            if (s_cal_rep.cortes || s_cal_rep.vacios) {
                snprintf(t, sizeof(t), TXT(AL_SONAR_SE_CORTO_VECES_SIN),
                         (unsigned long)s_cal_rep.cortes, (unsigned long)s_cal_rep.vacios);
                aviso(aviso_rep(), C_AMBAR, t);
            } else {
                aviso(aviso_rep(), C_VERDE, TXT(HA_SONADO_ENTERA_SIN_CORTES));
            }
        } else if (!(s_rep_modo == REP_FLUJO && s_rep.esperando) && !voz_activa()) {
            rep_parar(false);   // (lo cortó un aviso, p. ej. la alarma del temporizador)
        }
    }
    if (s_rep_cerrando && !s_rep_ticket) {
        s_rep_cerrando = false;
        soltar_lector();
        pintar_ver();
    }
    if (s_rep_reanudar_pendiente && !s_rep_cerrando && !s_rep_ticket && !s_cp_soltando && !s_llave.ticket) {
        s_rep_reanudar_pendiente = false;
        rep_empezar(s_rep_id, s_rep_pos);
        pintar_ver();
    }
}

// =====================================================================================================
// Borrar (borrado seguro) y renombrar
// =====================================================================================================
// Lo que cuenta es si el archivo ya no está; si no se pudo sobrescribir entero, se dice (va cifrado igual).
static uint8_t borrar_archivo(const char *ruta, volatile uint8_t *prog)
{
    bool entero = ss_borrar_seguro(ruta, prog);
    if (ss_existe(ruta)) return BR_NO;
    return entero ? BR_BIEN : BR_SIN_CEROS;
}
static void trabajo_borrar(void *) { s_br_ok = borrar_archivo(s_br_ruta, &s_br_prog); }
// (V8) «Descartar» la grabación rápida: el audio y su archivo de nombre y fecha.
static void trabajo_borrar_rap(void *)
{
    uint8_t r = borrar_archivo(s_rap.ruta_ultima, &s_br_prog);
    // Su nombre y fecha, también (si el audio ya no está, sin él no sirve de nada; si sigue, se queda con él).
    if (r != BR_NO && ss_existe(s_rap.info_ultima) && borrar_archivo(s_rap.info_ultima, nullptr) == BR_SIN_CEROS)
        r = BR_SIN_CEROS;
    s_br_ok = r;
}

static void borrado_guardado(bool ok)
{
    s_br_guardando = false;
    aviso_g(ok && s_br_ok == BR_BIEN ? C_VERDE : C_AMBAR,
          !ok                     ? TXT(GRABACION_BORRADA_DE_LA_MICROSD)
          : s_br_ok == BR_BIEN    ? TXT(GRABACION_BORRADA_SOBRESCRITA)
                                  : TXT(BORRADA_SIN_SOBRESCRIBIR_ENTERA));
    pintar_lista();
}

static bool borrar_empezar(uint32_t id)
{
    GrabacionBd *g = buscar(id);
    if (!g || s_br_ticket || s_br_guardando || s_fase != G_PARADA) return false;
    s_br_pendiente = 0;
    if (s_rep_id == id) {
        s_rep_reanudar_pendiente = false;
        rep_parar(false);
    }
    if (s_cp.id == id) copia_soltar();   // su copia descifrada, a cero (v0.7.10)
    if (s_rep_cerrando || s_rep_ticket || s_cp_ticket || s_cp_soltando || cripto_ocupado() || ui_bd_ocupada()) {
        s_br_pendiente = id;   // se borra en cuanto termine lo que está en marcha (grab_paso)
        aviso(s_v_aviso, C_AMBAR, TXT(BORRANDO_EN_UN_MOMENTO));
        return true;
    }
    ui_grab_ruta(g->fid, s_br_ruta, sizeof(s_br_ruta));
    s_br_prog = 0;
    s_br_ok = BR_NO;
    s_br_id = id;
    s_br_ticket = cripto_lanzar_n(trabajo_borrar, nullptr);
    if (!s_br_ticket) return false;
    aviso(s_v_aviso, C_AMBAR, TXT(BORRANDO_DE_FORMA_SEGURA));
    return true;
}

static void borrar_paso()
{
    if (s_br_pendiente && !s_br_ticket && !s_rep_cerrando && !s_rep_ticket && !s_cp_ticket && !s_cp_soltando &&
        !cripto_ocupado() && !ui_bd_ocupada())
        borrar_empezar(s_br_pendiente);
    if (!s_br_ticket) return;
    if (!cripto_terminado(s_br_ticket)) {
        static uint32_t t = 0;
        lv_obj_t *l = s_br_id == RAP_ID ? s_rap.aviso : s_v_aviso;
        if (l && millis() - t > 300) {
            t = millis();
            char x[80];
            snprintf(x, sizeof(x), TXT(BORRANDO_DE_FORMA_SEGURA_2), (unsigned)s_br_prog);
            aviso(l, C_AMBAR, x);
        }
        return;
    }
    s_br_ticket = 0;
    if (s_br_id == RAP_ID) {   // (V8) la rápida: no está en el índice
        s_br_id = 0;
        rap_olvidar_ultima();
        aviso(s_rap.aviso, s_br_ok == BR_BIEN ? C_VERDE : s_br_ok == BR_SIN_CEROS ? C_AMBAR : C_ROJO,
              s_br_ok == BR_BIEN        ? TXT(RAPIDA_DESCARTADA)
              : s_br_ok == BR_SIN_CEROS ? TXT(BORRADA_SIN_SOBRESCRIBIR_ENTERA)
                                        : TXT(RAPIDA_NO_SE_PUDO_DESCARTAR));
        rap_medir();
        pintar_rap();
        return;
    }
    if (s_br_ok == BR_NO) {
        aviso(s_v_aviso, C_ROJO, TXT(NO_SE_PUDO_BORRAR_DE_LA_MICROSD));
        return;
    }
    // El archivo ya no está: fuera del índice (así nunca queda un archivo sin nombre en la tarjeta).
    quitar(s_br_id);
    if (s_v_id == s_br_id) s_v_id = 0;
    s_br_guardando = ui_bd_guardar_util(nullptr, borrado_guardado);
    if (!s_br_guardando) borrado_guardado(false);
    ir(P_UT_GRAB);
}

static void borrar_si() { borrar_empezar(s_v_id); }

static void borrar_cb(lv_event_t *)
{
    GrabacionBd *g = buscar(s_v_id);
    if (!g) return;
    char t[BD_MAX_NOMBRE_GRAB * 4 + 120];
    snprintf(t, sizeof(t), TXT(BORRAR_SE_SOBRESCRIBE_CON_CEROS), g->nombre.c());
    dlg_abrir(t, TXT(BORRAR_4), borrar_si, TXT(CANCELAR_2), nullptr, nullptr, nullptr);
}

static Texto s_nombre_antes;
static void deshacer_nombre()
{
    GrabacionBd *g = buscar(s_v_id);
    if (g) g->nombre.poner(s_nombre_antes.c(), BD_MAX_NOMBRE_GRAB);
}

static void renombrado(bool ok)
{
    s_renombrando = false;
    s_nombre_antes.liberar();
    aviso(s_v_aviso, ok ? C_VERDE : C_ROJO, ok ? TXT(NOMBRE_GUARDADO) : TXT(NO_SE_PUDO_GUARDAR_EL_NOMBRE_EN));
    pintar_ver();
    pintar_lista();
}

static bool nombre_cambiado()
{
    GrabacionBd *g = buscar(s_v_id);
    return g && s_v_campo && strcmp(lv_textarea_get_text(s_v_campo), g->nombre.c()) != 0;
}

static bool guardar_nombre()
{
    GrabacionBd *g = buscar(s_v_id);
    if (!g || s_renombrando) return false;
    const char *t = lv_textarea_get_text(s_v_campo);
    bool vacio = true;
    for (const char *p = t; *p; p++)
        if (*p != ' ') vacio = false;
    if (vacio) {
        aviso(s_v_aviso, C_AMBAR, TXT(ESCRIBE_UN_NOMBRE));
        return false;
    }
    if (!s_nombre_antes.poner(g->nombre.c(), BD_MAX_NOMBRE_GRAB) || !g->nombre.poner(t, BD_MAX_NOMBRE_GRAB)) return false;
    if (!ui_bd_guardar_util(deshacer_nombre, renombrado)) {
        deshacer_nombre();
        s_nombre_antes.liberar();
        aviso(s_v_aviso, C_AMBAR, TXT(GUARDANDO_OTRA_COSA_VUELVE_A));
        return false;
    }
    s_renombrando = true;
    return true;
}

static void guardar_nombre_cb(lv_event_t *) { guardar_nombre(); }

// Volumen y sensibilidad: van en la bóveda cifrada (con lo siguiente que se guarde, o al salir).
static void ajuste_guardado(bool) { s_guardando_ajuste = false; }
// Se guardan al salir de la Grabadora o antes de bloquear ('ya'), no en cada pulsación (menos escrituras).
static void guardar_ajuste_si_toca(bool ya)
{
    PantallaId a = pantalla_actual();
    if (!ya && !ui_bd_en_prueba() && (a == P_UT_GRAB || a == P_UT_GRAB_VER)) return;
    if (!s_ajuste_pendiente || s_guardando_ajuste || ui_bd_ocupada() || cripto_ocupado() || s_fase != G_PARADA ||
        s_rep_sonando || s_rep_ticket || s_cp_ticket)
        return;
    s_ajuste_pendiente = false;
    s_guardando_ajuste = ui_bd_guardar_util(nullptr, ajuste_guardado);
}

// =====================================================================================================
// Pantalla «Grabadora» (grabar y lista)
// =====================================================================================================
static uint32_t s_espacio_seg = 0;
static bool s_espacio_sabido = false;

static void medir_espacio()
{
    uint64_t libres = 0;
    s_espacio_sabido = ss_espacio_libre(&libres);
    s_espacio_seg = s_espacio_sabido ? grab_segundos_posibles(libres) : 0;
}

static void pintar_grab()
{
    if (!s_g_btn) {
        pintar_rap();
        return;
    }
    bool g = grabando(), terminando = s_fase == G_TERMINANDO || s_fase == G_GUARDAR || s_fase == G_GUARDANDO;
    if (g) lv_obj_clear_flag(s_g_aviso_rec, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(s_g_aviso_rec, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(s_g_btn_txt, g ? TXT(PARAR_Y_GUARDAR) : terminando ? TXT(GUARDANDO_2) : TXT(GRABAR));
    lv_label_set_text(s_g_btn_ico, g ? LV_SYMBOL_STOP : ICO_MICRO);
    lv_obj_set_style_text_font(s_g_btn_ico, g ? fuente(T_CAMPO) : &font_iconos_26, 0);
    lv_obj_set_style_bg_color(s_g_btn, g ? C_ROJO : lv_color_hex(0xB71C1C), 0);
    if (s_g_lista) {
        if (g || terminando) {
            lv_obj_add_flag(s_g_lista, LV_OBJ_FLAG_HIDDEN);
            lv_obj_add_flag(s_g_tit_lista, LV_OBJ_FLAG_HIDDEN);
            lv_obj_add_flag(s_g_sens_fila, LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_clear_flag(s_g_lista, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(s_g_tit_lista, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(s_g_sens_fila, LV_OBJ_FLAG_HIDDEN);
        }
    }
    BaseDatos *bd = ui_bd_datos();
    for (uint8_t i = 0; i < GRAB_SENS_N; i++) {
        if (!s_g_sens[i]) continue;
        if (bd && bd->grab_sens == i) lv_obj_add_state(s_g_sens[i], LV_STATE_CHECKED);
        else lv_obj_clear_state(s_g_sens[i], LV_STATE_CHECKED);
    }
    char t[200], d[16];
    if (!g && !terminando) {
        if (!s_espacio_sabido) snprintf(t, sizeof(t), TXT(TECLA_DEL_MICROFONO_EMPIEZA_Y_2));
        else if (s_espacio_seg < GRAB_MIN_S)
            snprintf(t, sizeof(t), TXT(TECLA_DEL_MICROFONO_EMPIEZA_Y_3));
        else {
            grab_tiempo(s_espacio_seg * 1000u, d, sizeof(d));
            if (s_espacio_seg >= GRAB_MAX_S)
                snprintf(t, sizeof(t), TXT(TECLA_DEL_MICROFONO_EMPIEZA_Y_4));
            else
                snprintf(t, sizeof(t), TXT(TECLA_DEL_MICROFONO_EMPIEZA_Y_5), d);
        }
        lv_label_set_text(s_g_info, t);
    } else {
        lv_label_set_text(s_g_info, TXT(CIFRADO_MIENTRAS_GRABA_BLOQUEAR));
    }
    pintar_rap();
}

static void pintar_progreso_en(lv_obj_t *txt, lv_obj_t *nivel, const char *t, int v)
{
    if (!txt || !nivel) return;
    if (strcmp(lv_label_get_text(txt), t) != 0) lv_label_set_text(txt, t);   // (una vez por segundo)
    if (lv_bar_get_value(nivel) != v) lv_bar_set_value(nivel, v, LV_ANIM_OFF);
}

static void pintar_progreso_grab()
{
    if (!grabando() || (!s_g_rec_txt && !(s_eg && s_rap.rec_txt))) return;
    char t[80], a[16], b[16];
    uint32_t bytes = audio_bytes();
    if (bytes > s_esc.limite) bytes = s_esc.limite;
    grab_tiempo(grab_ms(bytes), a, sizeof(a));
    grab_tiempo(grab_ms(s_esc.limite), b, sizeof(b));
    snprintf(t, sizeof(t), TXT(GRABANDO_TIEMPO), a, b);
    uint16_t p = mic_tomar_pico();
    // Nivel en escala de decibelios: de -60 dBFS (nada) a 0 dBFS (tope).
    int v = 0;
    if (p > 32) v = (int)(100.0f + 100.0f / 60.0f * 20.0f * log10f((float)p / 32768.0f));
    if (v < 0) v = 0;
    if (v > 100) v = 100;
    pintar_progreso_en(s_g_rec_txt, s_g_rec_nivel, t, v);
    pintar_progreso_en(s_rap.rec_txt, s_rap.rec_nivel, t, v);   // (V8) y en la grabación rápida
    // (El aviso ya no parpadea, v0.7.9: al usuario no le gustaba. Es rojo fijo.)
}

static void abrir_cb(lv_event_t *e)
{
    uint32_t id = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    if (!buscar(id)) return;
    s_v_id = id;
    ir(P_UT_GRAB_VER);
}

static lv_obj_t *fila_grab(lv_obj_t *cont, lv_group_t *g, const GrabacionBd &x)
{
    lv_obj_t *b = lv_btn_create(cont);
    lv_obj_remove_style_all(b);
    lv_obj_set_size(b, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_style_min_height(b, alto_fila() + 8, 0);
    lv_obj_set_style_bg_color(b, C_TARJETA, 0);
    lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(b, 8, 0);
    lv_obj_set_style_pad_ver(b, 6, 0);
    lv_obj_set_style_pad_left(b, 8, 0);
    lv_obj_set_style_pad_right(b, 6, 0);
    lv_obj_set_style_pad_column(b, 10, 0);
    lv_obj_set_style_bg_color(b, C_TARJETA_F, LV_STATE_PRESSED);
    lv_obj_add_style(b, &st_fila_foco, LV_STATE_FOCUSED);
    lv_obj_add_style(b, &st_fila_foco, LV_STATE_FOCUS_KEY);
    lv_obj_set_flex_flow(b, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(b, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_t *i = lv_label_create(b);
    lv_obj_set_style_text_font(i, &font_iconos_26, 0);
    lv_obj_set_style_text_color(i, x.estado == GRAB_GRABANDO ? C_AMBAR : C_ROJO, 0);
    lv_obj_set_width(i, 32);
    lv_obj_set_style_text_align(i, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(i, ICO_MICRO);
    lv_obj_t *col = lv_obj_create(b);
    lv_obj_remove_style_all(col);
    lv_obj_set_height(col, LV_SIZE_CONTENT);
    lv_obj_set_flex_grow(col, 1);
    lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(col, 2, 0);
    lv_obj_clear_flag(col, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(col, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *l = lv_label_create(col);
    lv_obj_set_width(l, LV_PCT(100));
    lv_label_set_long_mode(l, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(l, fuente(T_NORMAL), 0);
    lv_obj_set_style_text_color(l, C_TEXTO, 0);
    lv_label_set_text(l, x.nombre.c());
    lv_obj_t *s = lv_label_create(col);
    lv_obj_set_width(s, LV_PCT(100));
    lv_label_set_long_mode(s, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(s, fuente(T_PEQ), 0);
    lv_obj_set_style_text_color(s, C_TEXTO2, 0);
    char t[200];
    sub_txt(x, t, sizeof(t));
    lv_label_set_text(s, t);
    if (x.estado == GRAB_LISTA) lv_obj_add_event_cb(b, abrir_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)x.id);
    lv_group_add_obj(g, b);
    return b;
}

static lv_obj_t *s_g_atras = nullptr;

static void pintar_lista()
{
    if (!s_g_lista) return;
    Pantalla &p = pantalla(P_UT_GRAB);
    // Las filas salen del grupo de foco y se vuelven a poner (el botón Atrás, al final).
    uint32_t n = lv_obj_get_child_cnt(s_g_lista);
    for (uint32_t i = 0; i < n; i++) lv_group_remove_obj(lv_obj_get_child(s_g_lista, (int32_t)i));
    lv_obj_clean(s_g_lista);
    if (s_g_atras) lv_group_remove_obj(s_g_atras);
    BaseDatos *bd = ui_bd_datos();
    if (!bd) {
        parrafo(s_g_lista, T_PEQ, C_TEXTO2, ui_bd_por_que_no());
    } else if (bd->grabaciones.empty()) {
        parrafo(s_g_lista, T_PEQ, C_TEXTO2, TXT(AUN_NO_HAY_GRABACIONES));
    } else {
        for (size_t i = bd->grabaciones.size(); i-- > 0;) fila_grab(s_g_lista, p.grp, bd->grabaciones[i]);
    }
    if (s_g_atras) lv_group_add_obj(p.grp, s_g_atras);
}

static void sens_cb(lv_event_t *e)
{
    uint8_t s = (uint8_t)(uintptr_t)lv_event_get_user_data(e);
    BaseDatos *bd = ui_bd_datos();
    if (!bd || grabando() || s >= GRAB_SENS_N) return;
    if (bd->grab_sens != s) {
        bd->grab_sens = s;
        s_ajuste_pendiente = true;
    }
    pintar_grab();
}

static bool grab_puede_salir(PantallaId)
{
    // Salir de la pantalla mientras graba: se para y se guarda (en segundo plano).
    if (grabando()) grab_parar("");
    return true;
}

static void al_mostrar_grab()
{
    medir_espacio();
    if (s_fase == G_PARADA) aviso_g(C_TEXTO2, "");
    pintar_grab();
    pintar_lista();
}

static void crear_grab()
{
    Pantalla &p = nueva_pantalla(P_UT_GRAB, P_UTILIDADES);
    s_g_atras = cabecera(p, ICO_MICRO, TXT(GRABADORA), C_ROJO);
    lv_obj_t *c = cuerpo(p, false);
    // Aviso rojo grande mientras graba.
    s_g_aviso_rec = lv_obj_create(c);
    lv_obj_remove_style_all(s_g_aviso_rec);
    lv_obj_set_size(s_g_aviso_rec, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_style_bg_color(s_g_aviso_rec, C_ROJO, 0);
    lv_obj_set_style_bg_opa(s_g_aviso_rec, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(s_g_aviso_rec, 10, 0);
    lv_obj_set_style_pad_all(s_g_aviso_rec, 8, 0);
    lv_obj_set_style_pad_row(s_g_aviso_rec, 6, 0);
    lv_obj_set_flex_flow(s_g_aviso_rec, LV_FLEX_FLOW_COLUMN);
    lv_obj_clear_flag(s_g_aviso_rec, LV_OBJ_FLAG_SCROLLABLE);
    s_g_rec_txt = lv_label_create(s_g_aviso_rec);
    lv_obj_set_width(s_g_rec_txt, LV_PCT(100));
    lv_obj_set_style_text_font(s_g_rec_txt, fuente(T_CAMPO), 0);
    lv_obj_set_style_text_color(s_g_rec_txt, lv_color_white(), 0);
    lv_obj_set_style_text_align(s_g_rec_txt, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(s_g_rec_txt, TXT(GRABANDO_0_00));
    s_g_rec_nivel = lv_bar_create(s_g_aviso_rec);
    lv_obj_set_size(s_g_rec_nivel, LV_PCT(100), 12);
    lv_bar_set_range(s_g_rec_nivel, 0, 100);
    lv_obj_set_style_bg_color(s_g_rec_nivel, lv_color_hex(0x4A0D0D), 0);
    lv_obj_set_style_bg_color(s_g_rec_nivel, lv_color_white(), LV_PART_INDICATOR);
    lv_obj_add_flag(s_g_aviso_rec, LV_OBJ_FLAG_HIDDEN);
    // Botón grande: Grabar / Parar y guardar
    s_g_btn = lv_btn_create(c);
    lv_obj_set_size(s_g_btn, LV_PCT(100), alto_fila() + 18);
    lv_obj_set_style_radius(s_g_btn, 12, 0);
    lv_obj_set_flex_flow(s_g_btn, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(s_g_btn, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(s_g_btn, 10, 0);
    lv_obj_add_style(s_g_btn, &st_tarjeta_foco, LV_STATE_FOCUS_KEY);
    s_g_btn_ico = lv_label_create(s_g_btn);
    lv_obj_set_style_text_font(s_g_btn_ico, &font_iconos_26, 0);
    lv_obj_set_style_text_color(s_g_btn_ico, lv_color_white(), 0);
    lv_label_set_text(s_g_btn_ico, ICO_MICRO);
    s_g_btn_txt = lv_label_create(s_g_btn);
    lv_obj_set_style_text_font(s_g_btn_txt, fuente(T_CAMPO), 0);
    lv_obj_set_style_text_color(s_g_btn_txt, lv_color_white(), 0);
    lv_label_set_text(s_g_btn_txt, TXT(GRABAR));
    lv_obj_add_event_cb(s_g_btn, grabar_cb, LV_EVENT_CLICKED, nullptr);
    lv_group_add_obj(p.grp, s_g_btn);
    s_g_aviso = parrafo(c, T_NORMAL, C_TEXTO2, "");
    lv_obj_add_flag(s_g_aviso, LV_OBJ_FLAG_HIDDEN);
    s_g_info = parrafo(c, T_PEQ, C_TEXTO2, "");
    // Sensibilidad del micrófono
    s_g_sens_fila = fila_botones(c);
    lv_obj_t *ls = lv_label_create(s_g_sens_fila);
    lv_obj_set_style_text_font(ls, fuente(T_PEQ), 0);
    lv_obj_set_style_text_color(ls, C_TEXTO2, 0);
    lv_label_set_text(ls, TXT(MICROFONO_2));
    static lv_style_t st_marcado;
    static bool estilo = false;
    if (!estilo) {
        lv_style_init(&st_marcado);
        lv_style_set_bg_color(&st_marcado, lv_color_hex(0x00838F));
        lv_style_set_text_color(&st_marcado, lv_color_white());
        estilo = true;
    }
    for (uint8_t i = 0; i < GRAB_SENS_N; i++) {
        s_g_sens[i] = boton(s_g_sens_fila, p.grp, grab_sens_texto(i), sens_cb, (void *)(uintptr_t)i);
        lv_obj_add_flag(s_g_sens[i], LV_OBJ_FLAG_CHECKABLE);
        lv_obj_add_style(s_g_sens[i], &st_marcado, LV_STATE_CHECKED);
    }
    s_g_tit_lista = parrafo(c, T_NORMAL, C_TURQUESA, TXT(GRABACIONES));
    s_g_lista = lv_obj_create(c);
    lv_obj_remove_style_all(s_g_lista);
    lv_obj_set_size(s_g_lista, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(s_g_lista, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(s_g_lista, 6, 0);
    lv_obj_clear_flag(s_g_lista, LV_OBJ_FLAG_SCROLLABLE);
    lv_group_add_obj(p.grp, s_g_atras);
    p.al_mostrar = al_mostrar_grab;
    p.puede_salir = grab_puede_salir;
}

// =====================================================================================================
// Pantalla «Escuchar» (una grabación)
// =====================================================================================================
static void pintar_ver()
{
    if (!s_v_nombre) return;
    GrabacionBd *g = buscar(s_v_id);
    if (!g) {
        lv_label_set_text(s_v_nombre, TXT(YA_NO_ESTA));
        return;
    }
    lv_label_set_text(s_v_nombre, g->nombre.c());
    char t[200], a[16], b[16];
    sub_txt(*g, t, sizeof(t));
    lv_label_set_text(s_v_sub, t);
    uint32_t pos = (s_rep_id == s_v_id) ? rep_pos_bytes() : 0;
    grab_tiempo(grab_ms(pos), a, sizeof(a));
    grab_tiempo(grab_ms(g->bytes), b, sizeof(b));
    snprintf(t, sizeof(t), "%s / %s", a, b);
    lv_label_set_text(s_v_tiempo, t);
    lv_bar_set_value(s_v_barra, g->bytes ? (int32_t)((uint64_t)pos * 1000u / g->bytes) : 0, LV_ANIM_OFF);
    bool suena = (s_rep_sonando || s_rep_reanudar_pendiente) && s_rep_id == s_v_id;
    texto_boton(s_v_play, suena ? TXT(PAUSA) : TXT(ESCUCHAR));
    BaseDatos *bd = ui_bd_datos();
    snprintf(t, sizeof(t), TXT(VOLUMEN), bd ? (unsigned)bd->grab_vol : 0u);
    lv_label_set_text(s_v_vol, t);
}

// Escuchar / Pausa. Si la tarea de fondo aún está soltando lo anterior, sigue en cuanto termine.
static void rep_pedir(uint32_t id, uint32_t pos)
{
    s_rep_id = id;
    s_rep_pos = pos;
    // (Si su subclave se está preparando, espera a que acabe: así no se calcula dos veces.)
    if (s_rep_cerrando || s_rep_ticket || s_cp_soltando || (s_eg && s_llave.ticket)) s_rep_reanudar_pendiente = true;
    else rep_empezar(id, pos);
}

static void play_cb(lv_event_t *)
{
    GrabacionBd *g = buscar(s_v_id);
    if (!g) return;
    bool mia = s_rep_id == s_v_id;
    if (mia && (s_rep_sonando || s_rep_reanudar_pendiente)) {   // pausa: se recuerda por dónde iba
        s_rep_reanudar_pendiente = false;
        rep_parar(false);
        pintar_ver();
        return;
    }
    if (s_rep_sonando) rep_parar(false);
    s_rep_bytes = g->bytes;
    rep_pedir(s_v_id, mia ? s_rep_pos : 0);
    pintar_ver();
}

// ±'seg' segundos. Con la copia y sonando, salta sin parar (al momento si esa parte ya está descifrada); por trozos
// para y vuelve a empezar en el bloque de allí.
static void saltar(int seg)
{
    GrabacionBd *g = buscar(s_v_id);
    if (!g) return;
    bool mia = s_rep_id == s_v_id;
    int64_t nuevo = (int64_t)(mia ? rep_pos_bytes() : 0) + (int64_t)seg * (int64_t)GRAB_BYTES_S;
    if (nuevo < 0) nuevo = 0;
    if (nuevo > (int64_t)g->bytes) nuevo = g->bytes;
    uint32_t np = (uint32_t)nuevo & ~1u;
    if (mia && s_rep_sonando && s_rep_modo == REP_COPIA) {
        voz_ir_a(np);
        s_rep_pos = np;
        pintar_ver();
        return;
    }
    bool sonaba = (s_rep_sonando || s_rep_reanudar_pendiente) && mia;
    if (s_rep_sonando) rep_parar(false);
    s_rep_reanudar_pendiente = false;
    s_rep_id = s_v_id;
    s_rep_pos = np;
    s_rep_bytes = g->bytes;
    if (sonaba) rep_pedir(s_v_id, s_rep_pos);
    pintar_ver();
}

static void vol_cb(lv_event_t *e)
{
    int paso = (int)(intptr_t)lv_event_get_user_data(e);
    BaseDatos *bd = ui_bd_datos();
    if (!bd) return;
    int v = (int)bd->grab_vol + paso;
    if (v < 0) v = 0;
    if (v > (int)GRAB_VOL_MAX) v = GRAB_VOL_MAX;
    if (v != bd->grab_vol) {
        bd->grab_vol = (uint8_t)v;
        s_ajuste_pendiente = true;   // (se guarda cifrado al terminar de escuchar)
    }
    if (s_rep_sonando) voz_volumen(bd->grab_vol);
    pintar_ver();
}

static void atras10_cb(lv_event_t *) { saltar(-SALTO_S); }
static void mas10_cb(lv_event_t *) { saltar(SALTO_S); }

// «¿Guardar o descartar cambios?» al salir con el nombre cambiado.
static PantallaId s_v_destino = P_UT_GRAB;
static void ver_guardar_y_salir()
{
    if (guardar_nombre()) ir(s_v_destino);
}

static void ver_descartar_y_salir()
{
    GrabacionBd *g = buscar(s_v_id);
    poner_en_campo(s_v_campo, g ? g->nombre.c() : "");
    ir(s_v_destino);
}

static bool ver_puede_salir(PantallaId destino)
{
    if (s_renombrando || !nombre_cambiado()) return true;
    s_v_destino = destino;
    dlg_abrir(TXT(GUARDAR_O_DESCARTAR_CAMBIOS_HAS), TXT(GUARDAR),
              ver_guardar_y_salir, TXT(DESCARTAR), ver_descartar_y_salir, TXT(SEGUIR_AQUI), nullptr);
    return false;
}

static void al_mostrar_ver()
{
    GrabacionBd *g = buscar(s_v_id);
    if (s_rep_id != s_v_id) {   // otra grabación: lo que sonaba se para y esta empieza por el principio
        s_rep_reanudar_pendiente = false;
        rep_parar(false);
        copia_soltar();
        s_rep_id = s_v_id;
        s_rep_pos = 0;
    }
    s_rep_bytes = g ? g->bytes : 0;
    poner_en_campo(s_v_campo, g ? g->nombre.c() : "");
    aviso(s_v_aviso, C_TEXTO2, "");
    s_llave.quiero = s_v_id;   // (V8) su subclave, preparándose ya: al pulsar «Escuchar» suena enseguida
    llave_paso();
    pintar_ver();
}

static void al_ocultar_ver()
{
    s_llave.quiero = 0;   // (V8) su subclave, a cero en cuanto la tarea de fondo quede libre (llave_paso)
    s_rep_reanudar_pendiente = false;
    rep_parar(false);   // (se recuerda por dónde iba)
    copia_soltar();     // al salir, la copia descifrada a cero
    dlg_cerrar();
    borrar_campo(s_v_campo);
}

static void crear_ver()
{
    Pantalla &p = nueva_pantalla(P_UT_GRAB_VER, P_UT_GRAB);
    lv_obj_t *atras = cabecera(p, ICO_MICRO, TXT(ESCUCHAR_2), C_ROJO);
    lv_obj_t *c = cuerpo(p, true);
    s_v_nombre = lv_label_create(c);
    lv_obj_set_width(s_v_nombre, LV_PCT(100));
    lv_label_set_long_mode(s_v_nombre, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(s_v_nombre, fuente(T_CAMPO), 0);
    lv_obj_set_style_text_color(s_v_nombre, C_TEXTO, 0);
    lv_label_set_text(s_v_nombre, "");
    s_v_sub = parrafo(c, T_PEQ, C_TEXTO2, "");
    s_v_barra = lv_bar_create(c);
    lv_obj_set_size(s_v_barra, LV_PCT(100), 10);
    lv_bar_set_range(s_v_barra, 0, 1000);
    lv_obj_set_style_bg_color(s_v_barra, C_TARJETA_F, 0);
    lv_obj_set_style_bg_color(s_v_barra, C_ROJO, LV_PART_INDICATOR);
    s_v_tiempo = parrafo(c, T_NORMAL, C_TEXTO, "0:00 / 0:00");
    lv_obj_set_style_text_align(s_v_tiempo, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_t *f = fila_botones(c);
    s_v_atras10 = boton(f, p.grp, LV_SYMBOL_PREV " 10 s", atras10_cb, nullptr);
    s_v_play = boton(f, p.grp, TXT(ESCUCHAR), play_cb, nullptr);
    s_v_mas10 = boton(f, p.grp, "10 s " LV_SYMBOL_NEXT, mas10_cb, nullptr);
    f = fila_botones(c);
    boton(f, p.grp, LV_SYMBOL_MINUS, vol_cb, (void *)(intptr_t)-1);
    s_v_vol = lv_label_create(f);
    lv_obj_set_style_text_font(s_v_vol, fuente(T_NORMAL), 0);
    lv_obj_set_style_text_color(s_v_vol, C_TEXTO, 0);
    lv_obj_set_style_text_align(s_v_vol, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_flex_grow(s_v_vol, 2);
    lv_label_set_text(s_v_vol, TXT(VOLUMEN_2));
    boton(f, p.grp, LV_SYMBOL_PLUS, vol_cb, (void *)(intptr_t)1);
    s_v_aviso = parrafo(c, T_NORMAL, C_TEXTO2, "");
    lv_obj_add_flag(s_v_aviso, LV_OBJ_FLAG_HIDDEN);
    parrafo(c, T_PEQ, C_TEXTO2, TXT(NOMBRE));
    s_v_campo = crear_campo(c, p.grp, false, TXT(NOMBRE_DE_LA_GRABACION), BD_MAX_NOMBRE_GRAB);
    s_v_guardar_nombre = boton_texto(c, p.grp, TXT(GUARDAR_NOMBRE), guardar_nombre_cb);
    lv_obj_set_width(s_v_guardar_nombre, LV_PCT(100));
    lv_obj_set_height(s_v_guardar_nombre, alto_fila() + 2);
    s_v_borrar = boton_texto(c, p.grp, TXT(BORRAR_BORRADO_SEGURO), borrar_cb);
    lv_obj_set_width(s_v_borrar, LV_PCT(100));
    lv_obj_set_height(s_v_borrar, alto_fila() + 2);
    lv_obj_set_style_bg_color(s_v_borrar, lv_color_hex(0x8E1B1B), 0);
    lv_group_add_obj(p.grp, atras);
    dlg_crear(p);
    p.al_mostrar = al_mostrar_ver;
    p.al_ocultar = al_ocultar_ver;
    p.puede_salir = ver_puede_salir;
}

// =====================================================================================================
// Bucle (desde ui_util_loop) y bloqueo
// =====================================================================================================
static uint32_t s_t_rc_mira = 0, s_t_ver = 0;

// =====================================================================================================
// Grabación rápida (V8): desde la pantalla de la contraseña, sin escribirla
//  - Un botón grande para grabar y parar, el tiempo y el nivel. Va con la clave pública de la bóveda (no hace falta
//    la DEK) a <carpeta>/rapidas/: el audio y un archivo pequeño con el nombre y la fecha (rapidas.h).
//  - Sin entrar con la contraseña, como mucho 10 grabaciones o 2 horas en total.
//  - Al parar: «Escuchar» (con la subclave de ESE archivo, solo mientras no se salga de la pantalla y hasta 2 min
//    sin uso; oírla cuenta como uso) y «Descartar» (borrado seguro, con pregunta, solo de la que se acaba de grabar).
//  - Aquí también se sigue la grabación de la Grabadora que estaba en marcha cuando se bloqueó (5.7).
//  - Al entrar con la contraseña, las rápidas pasan solas a la lista de la Grabadora (rap_importar_paso).
// =====================================================================================================
static void rap_carpeta(char *out, size_t n) { snprintf(out, n, "%s/rapidas", ui_bd_carpeta()); }

// --- La luz de la pantalla: grabando, se apaga a los 30 s (aquí y en la Grabadora) ---------------------------
static void luz_encender()
{
    if (!s_eg || !s_rap.luz_apagada) return;
    s_rap.luz_apagada = false;
    board_set_brightness(16);
}

bool luz_tragar(FuenteLuz f, bool pulsado)
{
    if (!s_eg) return false;
    Rapida &r = s_rap;
    bool *trag = f == LUZ_TOQUE ? &r.tragando_toque : f == LUZ_BOTON ? &r.tragando_boton : nullptr;
    if (trag && *trag) {   // (la pulsación que la encendió, hasta que se suelta)
        if (!pulsado) *trag = false;
        return true;
    }
    if (!r.luz_apagada || !pulsado) return false;
    luz_encender();
    if (trag) *trag = true;
    return true;
}

static void luz_paso()
{
    if (!grabando() || ui_bd_en_prueba() || s_rap.falso) {
        luz_encender();   // al parar, vuelve
        return;
    }
    if (!s_rap.luz_apagada && millis() - entrada_ultima_actividad() > LUZ_APAGAR_MS) {
        s_rap.luz_apagada = true;
        board_set_brightness(0);
    }
}

// --- Oír justo después -------------------------------------------------------------------------------------
// La subclave y la copia para oírla, a cero: ya solo se oye entrando con la contraseña.
static void rap_olvidar_ultima()
{
    if (!s_eg) return;
    Rapida &r = s_rap;
    if (s_rep_id == RAP_ID) {
        s_rep_reanudar_pendiente = false;
        rep_parar(true);   // (también suelta su copia, a cero)
    }
    if (s_cp.id == RAP_ID) copia_soltar();
    flujo_fijar_ayuda(ui_bd_ayuda_flujo());
    flujo_borrar(&r.recordado);
    cripto_borrar(&r.ayuda, sizeof(r.ayuda));
    r.hay_ultima = false;
    r.bytes_ultima = 0;
    r.nivel_ultima = 0;
    r.ruta_ultima[0] = r.info_ultima[0] = 0;
}

// Cuánto queda sin contraseña (10 grabaciones o 2 horas en total).
static void rap_medir()
{
    char car[SS_RUTA_MAX];
    rap_carpeta(car, sizeof(car));
    RapCuenta c;
    uint64_t q = rap_contar(car, &c) ? rap_queda(c) : 0;
    s_rap.queda_s = (uint32_t)(q / GRAB_BYTES_S);
    s_rap.sin_cupo = s_rap.queda_s < GRAB_MIN_S;
}

// Empieza una grabación rápida. 'falso' (pruebas): audio falso en vez del micrófono.
static bool rap_empezar(bool falso)
{
    Rapida &r = s_rap;
    if (s_fase != G_PARADA || s_rep_sonando || s_rep_cerrando || s_rep_ticket || s_rc_ticket || s_br_ticket ||
        s_cp_ticket || s_cp_soltando || cripto_ocupado()) {
        aviso(r.aviso, C_AMBAR, TXT(UN_MOMENTO_ESTA_TERMINANDO_OTRA));
        return false;
    }
    // La pública de la microSD tiene que ser la que apuntó este T-Deck al entrar (5.9): si no, no graba y lo dice.
    uint8_t pub[X25519_TAM];
    if (!(ui_bd_en_prueba() || ui_auth_rapida_disponible()) || !ui_bd_publica(pub)) {
        aviso(r.aviso, C_ROJO, TXT(RAPIDA_CLAVE_NO_COINCIDE));
        return false;
    }
    rap_medir();
    if (r.sin_cupo) {
        aviso(r.aviso, C_AMBAR, TXT(RAPIDA_ENTRA_PARA_GRABAR_MAS));
        pintar_rap();
        return false;
    }
    uint64_t libres = s_libres_prueba;
    if (!libres && !ss_espacio_libre(&libres)) {
        aviso(r.aviso, C_ROJO, TXT(NO_SE_PUEDE_LEER_EL_ESPACIO));
        return false;
    }
    uint32_t seg = grab_segundos_posibles(libres);
    if (seg < GRAB_MIN_S) {
        aviso(r.aviso, C_ROJO, TXT(QUEDA_MUY_POCO_ESPACIO_EN_LA));
        return false;
    }
    if (seg > r.queda_s) seg = r.queda_s;
    rap_olvidar_ultima();   // (la anterior ya no se oye ni se descarta desde aquí)
    memset(static_cast<void *>(&s_esc), 0, sizeof(s_esc));
    s_esc.buf = (uint8_t *)mem_datos(ANILLO_GRAB);
    s_esc.claro = (uint8_t *)mem_datos(FLUJO_BLOQUE);
    s_esc.cif = (uint8_t *)mem_datos(FLUJO_BLOQUE_CIF);
    if (!s_esc.buf || !s_esc.claro || !s_esc.cif || !anillo_preparar(&s_esc.anillo, s_esc.buf, ANILLO_GRAB)) {
        soltar_escritor();
        aviso(r.aviso, C_ROJO, TXT(NO_HAY_MEMORIA_PSRAM_PARA_GRABAR));
        return false;
    }
    uint8_t x[8];
    char fid[RAP_FID + 1], car[SS_RUTA_MAX];
    if (!trng_llenar(x, sizeof(x)) || !flujo_nuevo_publica(&s_esc.f, pub, CONT_GRABACION)) {
        soltar_escritor();
        aviso(r.aviso, C_ROJO, TXT(EL_GENERADOR_ALEATORIO_NO_2));
        return false;
    }
    for (int i = 0; i < 8; i++) snprintf(fid + 2 * i, 3, "%02x", x[i]);
    rap_carpeta(car, sizeof(car));
    if (!ss_crear_carpeta(car) || !rap_rutas(car, fid, s_esc.ruta, r.ruta_info, SS_RUTA_MAX)) {
        soltar_escritor();
        aviso(r.aviso, C_ROJO, TXT(NO_SE_PUDO_CREAR_LA_CARPETA_DE));
        return false;
    }
    // El nombre y la fecha, cifrados con la pública, ANTES del audio (si se va la luz, se sabe de quién es).
    uint32_t fecha = ui_bd_ahora();
    char nombre[RAP_NOMBRE_MAX];
    if (fecha) {
        time_t t = (time_t)fecha;
        struct tm lt;
        localtime_r(&t, &lt);
        grab_nombre(nombre, sizeof(nombre), (uint8_t)lt.tm_mday, (uint8_t)(lt.tm_mon + 1), (uint8_t)lt.tm_hour,
                    (uint8_t)lt.tm_min, 0);
    } else {
        snprintf(nombre, sizeof(nombre), "%s", TXT(RAPIDA_NOMBRE_SIN_HORA));
    }
    if (!rap_info_escribir(r.ruta_info, pub, fecha, nombre)) {
        soltar_escritor();
        aviso(r.aviso, C_ROJO, TXT(NO_SE_PUDO_GUARDAR_EN_LA_MICROSD_5));
        return false;
    }
    s_esc.limite = (seg * GRAB_BYTES_S) & ~1u;
    if (s_limite_prueba && s_limite_prueba < s_esc.limite) s_esc.limite = s_limite_prueba & ~1u;
    mic_poner_ruta(ajustes_micro());
    uint16_t zum[ZUM_MAX];
    ajustes_zumbido(zum);
    mic_poner_zumbido(zum);
    // (La sensibilidad elegida va cifrada en la bóveda: aquí, la de por defecto.)
    if (!mic_empezar(&s_esc.anillo, GRAB_SENS_DEF, falso, SEMILLA_PRUEBA)) {
        ss_borrar_seguro(r.ruta_info);
        soltar_escritor();
        char t[120];
        snprintf(t, sizeof(t), TXT(NO_SE_PUEDE_GRABAR), audio_error());
        aviso(r.aviso, C_ROJO, t);
        return false;
    }
    r.activa = true;
    r.suelta = false;
    s_rec_id = 0;
    s_fase = G_EMPEZANDO;
    s_inicio_guardado = true;   // (sin índice: el escritor empieza ya)
    s_ticket_esc = 0;
    s_falso = falso;
    s_t_bateria = millis();
    s_bateria_baja = 0;
    s_perdidos_fin = 0;
    s_pico_vista = 0;
    s_ruta_cambiada = false;
    s_aviso_mudo = false;
    aviso(r.aviso, C_TEXTO2, "");
    pintar_grab();
    return true;
}

// --- Pasar las rápidas a la Grabadora al entrar con la contraseña --------------------------------------------
// Una cada vez: se apunta en el índice como «grabando» (con el nombre y la fecha de su archivo) → se guarda → el audio
// pasa a grabaciones/ → su archivo de nombre y fecha se borra (borrado seguro). La recuperación de siempre (7.3) la
// cierra después con su duración. Si se va la luz a mitad, se termina la vez siguiente (no se duplica: por su id).
enum : uint8_t { IMP_NADA = 0, IMP_GUARDANDO, IMP_MOVER };

static void imp_deshacer() { quitar(s_rap.imp_id); }

static void imp_guardado(bool ok)
{
    s_rap.imp_fase = ok ? IMP_MOVER : IMP_NADA;
    s_rap.t_imp = millis();
}

static GrabacionBd *buscar_fid(const char *fid)
{
    BaseDatos *bd = ui_bd_datos();
    if (!bd) return nullptr;
    for (GrabacionBd &g : bd->grabaciones)
        if (strcmp(g.fid, fid) == 0) return &g;
    return nullptr;
}

static void rap_importar_paso()
{
    Rapida &r = s_rap;
    if (ui_bd_en_prueba() ? !r.imp_prueba : !auth_sesion_abierta()) {
        if (r.imp_fase == IMP_MOVER) r.imp_fase = IMP_NADA;   // (se termina la vez siguiente)
        return;
    }
    BaseDatos *bd = ui_bd_datos();
    if (!bd || r.imp_fase == IMP_GUARDANDO || ui_bd_ocupada() || cripto_ocupado()) return;
    char car[SS_RUTA_MAX], ra[SS_RUTA_MAX], ri[SS_RUTA_MAX], dest[SS_RUTA_MAX];
    rap_carpeta(car, sizeof(car));
    if (r.imp_fase == IMP_MOVER) {
        r.imp_fase = IMP_NADA;
        rap_rutas(car, r.imp_fid, ra, ri, sizeof(ra));
        ui_grab_ruta(r.imp_fid, dest, sizeof(dest));
        char gr[SS_RUTA_MAX];
        snprintf(gr, sizeof(gr), "%s/grabaciones", ui_bd_carpeta());
        bool ok = ss_crear_carpeta(gr) && (!ss_existe(ra) || ss_mover(ra, dest));
        if (ok && ss_existe(ri)) ss_borrar_seguro(ri);
        s_rc_t = 0;   // que la recuperación la cierre enseguida (con su duración)
        pintar_lista();
        return;
    }
    if (millis() - r.t_imp < 2000) return;
    r.t_imp = millis();
    if (!ss_existe(car)) return;
    char fids[4][RAP_FID + 1];
    int n = rap_listar(car, fids, 4);
    for (int i = 0; i < n; i++) {
        const char *fid = fids[i];
        rap_rutas(car, fid, ra, ri, sizeof(ra));
        if (!ss_existe(ra)) {   // sin audio no hay nada que oír: fuera su nombre
            ss_borrar_seguro(ri);
            continue;
        }
        snprintf(r.imp_fid, sizeof(r.imp_fid), "%s", fid);
        if (buscar_fid(fid)) {   // ya está en el índice (se fue la luz antes de moverla)
            r.imp_fase = IMP_MOVER;
            return;
        }
        if (bd->grabaciones.size() >= BD_MAX_GRABACIONES) return;   // (ya hay 200: se queda en rapidas/)
        GrabacionBd g;
        g.id = bd->nuevo_id();
        g.estado = GRAB_GRABANDO;
        memcpy(g.fid, fid, sizeof(g.fid));
        char nombre[RAP_NOMBRE_MAX];
        uint32_t fecha = 0;
        if (!rap_info_leer(ri, ui_bd_dek(), &fecha, nombre, sizeof(nombre)))
            snprintf(nombre, sizeof(nombre), "%s", TXT(RAPIDA_NOMBRE_SIN_HORA));
        utf8_sanear(nombre);
        g.fecha = fecha;
        if (!g.nombre.poner(nombre, BD_MAX_NOMBRE_GRAB)) return;
        r.imp_id = g.id;
        bd->grabaciones.push_back(std::move(g));
        if (ui_bd_guardar_util(imp_deshacer, imp_guardado)) {
            r.imp_fase = IMP_GUARDANDO;
        } else {
            imp_deshacer();
        }
        return;
    }
}

static void rap_paso()
{
    Rapida &r = s_rap;
    // Oír la última caduca a los 2 min sin uso (oírla cuenta como uso).
    if (r.hay_ultima && !(s_rep_sonando && s_rep_id == RAP_ID) && s_br_id != RAP_ID &&
        millis() - r.t_uso > RAP_OIR_MS) {
        rap_olvidar_ultima();
        aviso(r.aviso, C_TEXTO2, TXT(RAPIDA_YA_NO_SE_PUEDE_OIR));
        pintar_rap();
    }
    rap_importar_paso();
}

// --- La pantalla ---------------------------------------------------------------------------------------------
static void pintar_rap()
{
    if (!s_eg || !s_rap.btn) return;
    Rapida &r = s_rap;
    bool g = grabando(), terminando = s_fase == G_TERMINANDO || s_fase == G_GUARDAR || s_fase == G_GUARDANDO;
    if (g) lv_obj_clear_flag(r.aviso_rec, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(r.aviso_rec, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(r.btn_txt, g ? TXT(PARAR_Y_GUARDAR) : terminando ? TXT(GUARDANDO_2) : TXT(GRABAR));
    lv_label_set_text(r.btn_ico, g ? LV_SYMBOL_STOP : ICO_MICRO);
    lv_obj_set_style_text_font(r.btn_ico, g ? fuente(T_CAMPO) : &font_iconos_26, 0);
    bool gris = !g && !terminando && r.sin_cupo;
    lv_obj_set_style_bg_color(r.btn, gris ? C_TARJETA : g ? C_ROJO : lv_color_hex(0xB71C1C), 0);
    if (gris) lv_obj_add_state(r.btn, LV_STATE_DISABLED);
    else lv_obj_clear_state(r.btn, LV_STATE_DISABLED);
    bool ult = r.hay_ultima && !g && !terminando;
    if (ult) lv_obj_clear_flag(r.fila_ult, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(r.fila_ult, LV_OBJ_FLAG_HIDDEN);
    texto_boton(r.escuchar, (s_rep_id == RAP_ID && s_rep_sonando) ? TXT(PAUSA) : TXT(ESCUCHAR));
    char t[200], d[16];
    if (g && r.suelta) {
        snprintf(t, sizeof(t), "%s", TXT(RAPIDA_INFO_SUELTA));
    } else if (g || terminando) {
        snprintf(t, sizeof(t), "%s", TXT(RAPIDA_INFO_GRABANDO));
    } else if (r.sin_cupo) {
        snprintf(t, sizeof(t), "%s", TXT(RAPIDA_ENTRA_PARA_GRABAR_MAS));
    } else {
        grab_tiempo(r.queda_s * 1000u, d, sizeof(d));
        snprintf(t, sizeof(t), TXT(RAPIDA_INFO), d);
    }
    lv_label_set_text(r.info, t);
}

static void rap_boton_cb(lv_event_t *)
{
    if (grabando()) grab_parar("");
    else if (s_fase == G_PARADA) rap_empezar(s_rap.falso || ui_bd_en_prueba());
}

static void rap_escuchar_cb(lv_event_t *)
{
    if (!s_rap.hay_ultima) return;
    s_rap.t_uso = millis();
    if (s_rep_id == RAP_ID && (s_rep_sonando || s_rep_reanudar_pendiente)) {   // pausa
        s_rep_reanudar_pendiente = false;
        rep_parar(false);
        return;
    }
    if (s_rep_sonando) rep_parar(false);
    rep_empezar(RAP_ID, s_rep_id == RAP_ID ? s_rep_pos : 0);
}

static void rap_descartar_si()
{
    Rapida &r = s_rap;
    if (!r.hay_ultima || s_br_ticket || s_fase != G_PARADA) return;
    if (s_rep_id == RAP_ID) {
        s_rep_reanudar_pendiente = false;
        rep_parar(true);
    }
    if (s_cp.id == RAP_ID) copia_soltar();
    if (s_rep_cerrando || s_rep_ticket || s_cp_ticket || s_cp_soltando || cripto_ocupado()) {
        aviso(r.aviso, C_AMBAR, TXT(UN_MOMENTO_ESTA_TERMINANDO_OTRA));
        return;
    }
    s_br_prog = 0;
    s_br_ok = BR_NO;
    s_br_id = RAP_ID;
    s_br_ticket = cripto_lanzar_n(trabajo_borrar_rap, nullptr);
    if (!s_br_ticket) {
        s_br_id = 0;
        return;
    }
    aviso(r.aviso, C_AMBAR, TXT(BORRANDO_DE_FORMA_SEGURA));
}

static void rap_descartar_cb(lv_event_t *)
{
    if (!s_rap.hay_ultima) return;
    s_rap.t_uso = millis();
    dlg_abrir(TXT(RAPIDA_DESCARTAR_PREGUNTA), TXT(RAPIDA_DESCARTAR), rap_descartar_si, TXT(CANCELAR_2), nullptr,
              nullptr, nullptr);
}

static bool rap_puede_salir(PantallaId)
{
    // Mientras graba (o se guarda o se borra) no se sale: la grabación es de esta pantalla.
    if (ui_grab_sigue_grabando() || s_br_id == RAP_ID) {
        aviso(s_rap.aviso, C_AMBAR, TXT(RAPIDA_PARA_PRIMERO));
        return false;
    }
    return true;
}

static void rap_al_mostrar()
{
    pantalla(P_GRAB_RAPIDA).padre = ui_auth_raiz();   // Atrás: a la pantalla de la contraseña (o la pregunta)
    rap_medir();
    if (s_fase == G_PARADA && !s_rap.hay_ultima) aviso(s_rap.aviso, C_TEXTO2, "");
    pintar_rap();
    pintar_progreso_grab();
}

static void rap_al_ocultar()
{
    if (s_dlg_abierto) dlg_cerrar();
    rap_olvidar_ultima();   // al salir, su subclave y la copia para oírla, a cero (5.9)
    aviso(s_rap.aviso, C_TEXTO2, "");
}

static void crear_rap()
{
    Rapida &r = s_rap;
    Pantalla &p = nueva_pantalla(P_GRAB_RAPIDA, P_LOGIN);
    r.atras = cabecera(p, ICO_MICRO, TXT(RAPIDA_TITULO), C_ROJO);
    lv_obj_t *c = cuerpo(p, false);
    r.aviso_rec = lv_obj_create(c);
    lv_obj_remove_style_all(r.aviso_rec);
    lv_obj_set_size(r.aviso_rec, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_style_bg_color(r.aviso_rec, C_ROJO, 0);
    lv_obj_set_style_bg_opa(r.aviso_rec, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(r.aviso_rec, 10, 0);
    lv_obj_set_style_pad_all(r.aviso_rec, 8, 0);
    lv_obj_set_style_pad_row(r.aviso_rec, 6, 0);
    lv_obj_set_flex_flow(r.aviso_rec, LV_FLEX_FLOW_COLUMN);
    lv_obj_clear_flag(r.aviso_rec, LV_OBJ_FLAG_SCROLLABLE);
    r.rec_txt = lv_label_create(r.aviso_rec);
    lv_obj_set_width(r.rec_txt, LV_PCT(100));
    lv_obj_set_style_text_font(r.rec_txt, fuente(T_CAMPO), 0);
    lv_obj_set_style_text_color(r.rec_txt, lv_color_white(), 0);
    lv_obj_set_style_text_align(r.rec_txt, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(r.rec_txt, TXT(GRABANDO_0_00));
    r.rec_nivel = lv_bar_create(r.aviso_rec);
    lv_obj_set_size(r.rec_nivel, LV_PCT(100), 12);
    lv_bar_set_range(r.rec_nivel, 0, 100);
    lv_obj_set_style_bg_color(r.rec_nivel, lv_color_hex(0x4A0D0D), 0);
    lv_obj_set_style_bg_color(r.rec_nivel, lv_color_white(), LV_PART_INDICATOR);
    lv_obj_add_flag(r.aviso_rec, LV_OBJ_FLAG_HIDDEN);
    r.btn = lv_btn_create(c);
    lv_obj_set_size(r.btn, LV_PCT(100), alto_fila() + 30);
    lv_obj_set_style_radius(r.btn, 12, 0);
    lv_obj_set_flex_flow(r.btn, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(r.btn, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(r.btn, 10, 0);
    lv_obj_add_style(r.btn, &st_tarjeta_foco, LV_STATE_FOCUS_KEY);
    r.btn_ico = lv_label_create(r.btn);
    lv_obj_set_style_text_font(r.btn_ico, &font_iconos_26, 0);
    lv_obj_set_style_text_color(r.btn_ico, lv_color_white(), 0);
    lv_label_set_text(r.btn_ico, ICO_MICRO);
    r.btn_txt = lv_label_create(r.btn);
    lv_obj_set_style_text_font(r.btn_txt, fuente(T_CAMPO), 0);
    lv_obj_set_style_text_color(r.btn_txt, lv_color_white(), 0);
    lv_label_set_text(r.btn_txt, TXT(GRABAR));
    lv_obj_add_event_cb(r.btn, rap_boton_cb, LV_EVENT_CLICKED, nullptr);
    lv_group_add_obj(p.grp, r.btn);
    r.aviso = parrafo(c, T_NORMAL, C_TEXTO2, "");
    lv_obj_add_flag(r.aviso, LV_OBJ_FLAG_HIDDEN);
    r.fila_ult = fila_botones(c);
    r.escuchar = boton(r.fila_ult, p.grp, TXT(ESCUCHAR), rap_escuchar_cb, nullptr);
    r.descartar = boton(r.fila_ult, p.grp, TXT(RAPIDA_DESCARTAR), rap_descartar_cb, nullptr);
    lv_obj_add_flag(r.fila_ult, LV_OBJ_FLAG_HIDDEN);
    r.info = parrafo(c, T_PEQ, C_TEXTO2, "");
    lv_group_add_obj(p.grp, r.atras);
    p.al_mostrar = rap_al_mostrar;
    p.al_ocultar = rap_al_ocultar;
    p.puede_salir = rap_puede_salir;
}

void ui_grab_rapida_abrir() { mostrar(P_GRAB_RAPIDA); }

// =====================================================================================================
// (V9) El atajo del micrófono: dos pulsaciones seguidas graban desde cualquier pantalla
//  - Con la bóveda abierta, a la Grabadora; en la pantalla de la contraseña (sin escribirla) o con la bóveda
//    cerrada por detrás, a «Grabación rápida» (con sus límites). Grabando, otras dos paran (también con la luz
//    apagada: la primera solo la enciende).
//  - En la Grabadora y en «Grabación rápida» una pulsación sola ya empieza y para: allí la pareja no hace más.
//  - Con Transferir encendido no graba y lo dice; escribiendo por USB, cancela la escritura y no graba; mientras
//    corre una prueba de Diagnóstico, nada. Si suena una grabación, se para y empieza a grabar.
// =====================================================================================================
enum AtajoRes : uint8_t { AT_NADA = 0, AT_GRABADORA, AT_RAPIDA, AT_PARA, AT_USB, AT_TRANSFERIR, AT_NO_PUEDE };

static void nota_mostrar(const char *t)
{
    Rapida &r = s_rap;
    if (!r.nota) {
        r.nota = lv_label_create(lv_layer_top());
        lv_obj_set_width(r.nota, 280);
        lv_label_set_long_mode(r.nota, LV_LABEL_LONG_WRAP);
        lv_obj_set_style_bg_color(r.nota, C_TARJETA, 0);
        lv_obj_set_style_bg_opa(r.nota, LV_OPA_COVER, 0);
        lv_obj_set_style_border_color(r.nota, C_AMBAR, 0);
        lv_obj_set_style_border_width(r.nota, 2, 0);
        lv_obj_set_style_radius(r.nota, 8, 0);
        lv_obj_set_style_pad_all(r.nota, 10, 0);
        lv_obj_set_style_text_color(r.nota, C_TEXTO, 0);
        lv_obj_set_style_text_font(r.nota, fuente(T_NORMAL), 0);
        lv_obj_clear_flag(r.nota, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_align(r.nota, LV_ALIGN_CENTER, 0, 0);
    }
    lv_label_set_text(r.nota, t);
    lv_obj_clear_flag(r.nota, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(r.nota);
    r.nota_t = millis() | 1u;
}

void ui_nota(const char *t)
{
    if (s_eg) nota_mostrar(t);
}

static void nota_paso()
{
    Rapida &r = s_rap;
    if (r.nota && r.nota_t && millis() - r.nota_t > 3500) {
        r.nota_t = 0;
        lv_obj_add_flag(r.nota, LV_OBJ_FLAG_HIDDEN);
    }
}

static AtajoRes atajo_micro(bool primera_tragada)
{
    Rapida &r = s_rap;
    if (!r.atajo_prueba && (ui_bd_en_prueba() || ui_diag_en_marcha())) return AT_NADA;
    PantallaId a = pantalla_actual();
    bool en_grab = !r.atajo_prueba && (a == P_UT_GRAB || a == P_GRAB_RAPIDA);
    if (en_grab && (!primera_tragada || s_dlg_abierto)) return AT_NADA;   // (la primera ya empezó o paró)
    if (grabando()) {
        grab_parar("");
        return AT_PARA;
    }
    if (en_grab) return AT_NADA;
    if (ui_usb_activo() || (r.usb_t && millis() - r.usb_t < 1500)) {   // (la primera ya la canceló)
        ui_usb_cancelar();
        r.usb_t = 0;
        return AT_USB;
    }
    if (ui_transferir_activo()) {
        nota_mostrar(TXT(ATAJO_CON_TRANSFERIR));
        return AT_TRANSFERIR;
    }
    bool abierta = auth_sesion_abierta();
    bool rapida = !abierta && ui_auth_rapida_disponible() &&
                  (a == P_LOGIN || a == P_UT_TR || ui_auth_cerrada_detras() || r.atajo_prueba);
    if (!abierta && !rapida) return AT_NO_PUEDE;   // (el asistente, la pregunta de seguridad, la espera…)
    // Lo que suena se para (y su copia se suelta: la grabación necesita la memoria).
    if (s_rep_sonando) rep_parar(true);
    else if (s_cp.id && !s_cp_soltando) copia_soltar();
    r.atajo_pend = abierta ? 1 : 2;
    r.atajo_t = millis();
    luz_encender();
    if (!r.atajo_prueba) mostrar(abierta ? P_UT_GRAB : P_GRAB_RAPIDA);
    return abierta ? AT_GRABADORA : AT_RAPIDA;
}

// Empieza en cuanto se pueda (lo que sonaba tarda un momento en soltarse). Si no se llegó a la pantalla (un editor
// con cambios sin guardar preguntó antes), no graba.
static void atajo_paso()
{
    Rapida &r = s_rap;
    if (!r.atajo_pend) return;
    PantallaId quiere = r.atajo_pend == 1 ? P_UT_GRAB : P_GRAB_RAPIDA;
    if (!r.atajo_prueba && pantalla_actual() != quiere) {
        r.atajo_pend = 0;
        return;
    }
    bool libre = s_fase == G_PARADA && !s_rep_sonando && !s_rep_cerrando && !s_rep_ticket && !s_rc_ticket &&
                 !s_br_ticket && !s_cp.id && !s_cp_ticket && !s_cp_soltando && !cripto_ocupado() &&
                 (quiere == P_GRAB_RAPIDA || !ui_bd_ocupada());
    if (!libre && millis() - r.atajo_t < 5000) return;
    uint8_t cual = r.atajo_pend;
    r.atajo_pend = 0;
    if (cual == 1) grab_empezar(r.atajo_prueba);   // (si aún no se puede, lo dice en la pantalla)
    else rap_empezar(r.atajo_prueba);
}

static void micro_paso()
{
    Rapida &r = s_rap;
    if (ui_usb_activo()) r.usb_t = millis() | 1u;
    bool trag = false;
    uint8_t dobles = entrada_tomar_micro_doble(&trag);
    uint8_t solas = entrada_tomar_micro();
    // Una pulsación sola: en la Grabadora y en «Grabación rápida», empezar o parar (en las demás, nada).
    if (solas && !s_dlg_abierto) {
        PantallaId a = pantalla_actual();
        if (s_micro_prueba || (!ui_bd_en_prueba() && a == P_UT_GRAB)) {
            alternar_grabacion();
        } else if (!ui_bd_en_prueba() && a == P_GRAB_RAPIDA) {
            if (grabando()) grab_parar("");
            else if (s_fase == G_PARADA) rap_empezar(false);
        }
    }
    if (dobles) r.atajo_ult = atajo_micro(trag);
    atajo_paso();
    nota_paso();
}

static void grab_paso()
{
    // 1. La tecla del micrófono: una pulsación en las pantallas de grabar; dos, el atajo desde cualquiera.
    micro_paso();
    // 2. En cuanto la grabación está apuntada en el índice cifrado (la rápida no lo necesita), empieza a escribir el
    //    audio. (V8) El escritor va por vueltas: se vuelve a lanzar cada vez que hay un bloque entero (o hay que
    //    terminar), y entre vuelta y vuelta la tarea de fondo queda libre para otros trabajos.
    if (s_ticket_esc && cripto_terminado(s_ticket_esc)) s_ticket_esc = 0;
    if (s_inicio_guardado && (s_fase == G_EMPEZANDO || s_fase == G_TERMINANDO)) {
        s_inicio_guardado = false;
        s_esc.lanzado = true;
        if (s_fase == G_EMPEZANDO) s_fase = G_GRABANDO;
        pintar_grab();
    }
    if (s_esc.lanzado && !s_esc.fin && !s_ticket_esc &&
        (!s_esc.a || s_esc.parar || s_esc.cortar || anillo_lleno(&s_esc.anillo) >= FLUJO_BLOQUE))
        s_ticket_esc = cripto_lanzar_n(trabajo_escribir, nullptr);   // (si está ocupada, a la vuelta siguiente)
    // 3. Mientras graba: tarjeta, límite, batería y el aviso de la pantalla.
    if (s_fase == G_GRABANDO) {
        if (s_esc.fin) {   // el escritor paró solo: la tarjeta falló
            parar_micro();
            s_fase = G_TERMINANDO;
        } else if (s_esc.lleno) {
            grab_parar(s_esc.limite >= GRAB_MAX_BYTES ? TXT(YA_VAN_2_HORAS_LO_MAXIMO_SE_HA)
                       : s_rap.activa             ? TXT(RAPIDA_LIMITE_PARADA)
                                                  : TXT(NO_CABE_MAS_EN_LA_MICROSD_SE_HA));
        } else if (!s_falso && millis() - s_t_bateria > 10000) {
            s_t_bateria = millis();
            uint32_t mv = 0;
            if (bateria_leer_mv(&mv) && mv < BATERIA_MIN) {
                if (++s_bateria_baja >= 3) grab_parar(TXT(BATERIA_MUY_BAJA_SE_HA_PARADO_Y));
            } else {
                s_bateria_baja = 0;
            }
        }
        // Por la pareja de micrófonos elegida no llega nada (0,3 s de ceros exactos): se cambia a la otra sin
        // parar, y se recuerda para la próxima vez (v0.7.10). Si tampoco llega nada por la otra, se avisa.
        if (grabando() && !s_falso && mic_sin_senal()) {
            if (!s_ruta_cambiada) {
                s_ruta_cambiada = true;
                uint8_t otra = mic_ruta() == MIC_RUTA_12 ? MIC_RUTA_34 : MIC_RUTA_12;
                if (mic_cambiar_ruta(otra)) ajustes_set_micro(otra);
            } else if (!s_aviso_mudo) {
                s_aviso_mudo = true;
                aviso_g(C_ROJO, TXT(NO_LLEGA_SONIDO_DEL_MICROFONO));
            }
        }
        if (grabando() && millis() - s_t_pintado > 250) {
            s_t_pintado = millis();
            pintar_progreso_grab();
        }
    }
    // 4. Parada: cuando el escritor termina, se apunta como lista (en cuanto se pueda guardar).
    if (s_fase == G_TERMINANDO && s_esc.fin && !s_ticket_esc) escritor_terminado();
    // (V8, 5.9) La luz de la pantalla, la grabación rápida (oírla caduca) y pasar las rápidas a la Grabadora.
    luz_paso();
    rap_paso();
    if (s_fase == G_GUARDAR && !ui_bd_ocupada() && !cripto_ocupado() &&
        ui_bd_guardar_util(deshacer_fin, guardado_fin))
        s_fase = G_GUARDANDO;
    // 5. Las que se quedaron «grabando» (se fue la luz): se cierran con lo grabado, una cada vez (7.3).
    if (s_rc_ticket && cripto_terminado(s_rc_ticket)) recuperacion_terminada();
    bool rc_permitido = ui_bd_en_prueba() ? s_rc_prueba : true;
    if (rc_permitido && !s_rc_ticket && (!s_rc_t || millis() - s_rc_t > 60000) && millis() - s_t_rc_mira > 1000) {
        s_t_rc_mira = millis();
        recuperar_siguiente();
    }
    // 6. Escuchar, borrar y guardar el volumen o la sensibilidad.
    rep_paso();
    borrar_paso();
    guardar_ajuste_si_toca(false);
    if (s_rep_sonando && s_v_nombre && millis() - s_t_ver > 250) {
        s_t_ver = millis();
        pintar_ver();
    }
}

void ui_grab_loop() { grab_paso(); }

// (V8, 5.7) Al bloquear, la grabación NO se para: va con la clave pública y no necesita la DEK. Solo se espera a lo
// que sí la necesita (apuntarla en el índice, guardarla al terminar, escuchar, borrar…).
static bool ocupada_para_bloquear()
{
    bool fase = s_fase == G_EMPEZANDO || s_fase == G_GUARDAR || s_fase == G_GUARDANDO ||
                (s_fase == G_TERMINANDO && !s_esc.lanzado);   // (aún apuntándose en el índice)
    return fase || s_rep_sonando || s_rep_cerrando || s_rep_ticket || s_rc_ticket || s_br_ticket || s_br_pendiente ||
           s_br_guardando || s_guardando_ajuste || s_renombrando || s_cp.id || s_cp_ticket || s_cp_soltando ||
           s_rap.imp_fase != 0 || s_llave.ticket || s_llave.id;
}

bool ui_grab_sigue_grabando() { return s_eg && (grabando() || s_fase == G_TERMINANDO); }

bool ui_grab_listo_para_bloquear()
{
    s_llave.quiero = 0;   // (V8) la subclave preparada, a cero antes de borrar la DEK (llave_paso)
    s_rep_reanudar_pendiente = false;
    rep_parar(false);
    copia_soltar();   // la copia descifrada, a cero antes de borrar la DEK
    if (s_dlg_abierto) dlg_cerrar();
    grab_paso();
    guardar_ajuste_si_toca(true);   // el volumen o la sensibilidad cambiados, si se puede
    // Lo que aún se guarda, se recupera o se borra termina antes de que se borre la DEK.
    if (ocupada_para_bloquear()) return false;
    // La que sigue grabando ya no tiene índice hasta que se vuelva a entrar (escritor_terminado).
    if (ui_grab_sigue_grabando() && !s_rap.activa) s_rap.suelta = true;
    return true;
}

void ui_grab_cerrar()
{
    // Al bloquear (ya parado todo): fuera de la RAM lo de estas pantallas (las pantallas se rehacen después).
    dlg_cerrar();
    if (s_v_campo && lv_obj_is_valid(s_v_campo)) borrar_campo(s_v_campo);
    if (s_g_lista && lv_obj_is_valid(s_g_lista)) lv_obj_clean(s_g_lista);
    s_nombre_antes.liberar();
    s_v_id = s_rep_id = s_rep_pos = s_rep_bytes = 0;
    s_rep_reanudar_pendiente = false;
    s_ajuste_pendiente = false;
    s_br_pendiente = 0;
    s_rc_t = 0;   // al volver a entrar se mira enseguida si hay alguna por cerrar
    cripto_borrar(s_rc_dek, sizeof(s_rc_dek));
    if (s_eg) cripto_borrar(static_cast<void *>(&s_llave), sizeof(Llave));   // (V8; ya sin trabajos en marcha)
}

void crear_pantallas_grab()
{
    if (!s_grp_dlg) s_grp_dlg = lv_group_create();
    s_dlg_abierto = false;
    crear_grab();
    crear_ver();
    crear_rap();   // (V8, 5.9)
    pintar_grab();
}

// =====================================================================================================
// Pruebas automáticas del aparato (Diagnóstico → «Grabadora de voz» y «Probarlo todo»)
// Usan las pantallas de verdad (sin enseñarlas) con audio FALSO (grab_muestra_falsa) en la bóveda de prueba de la
// Fase 4: otra carpeta y otra clave; tus datos se apartan en la RAM y vuelven intactos. Las cuatro últimas usan el
// micrófono y el altavoz de verdad sin guardar el sonido: leen los registros del ES7210 y miden lo que llega por
// cada pareja, el ritmo y la RAM interna (lo que entra por el micrófono se queda en la PSRAM y se pone a cero;
// como mucho se guarda en la NVS qué pareja usar, si la puesta está muda y la otra no).
// =====================================================================================================
__attribute__((format(printf, 3, 4))) static bool mal_g(char *d, size_t n, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(d, n, fmt, ap);
    va_end(ap);
    return false;
}

static bool s_apartado_grab = false;
static uint32_t s_pr_id = 0;   // la grabación de «Grabar 1,5 s» (la usan las siguientes)

// Carga de prueba (v0.7.9): la pantalla se redibuja ENTERA cada 100 ms (mucho más que al grabar de verdad, que solo
// cambia el aviso). Si así no se pierde ni un trozo de sonido, el uso normal tampoco.
static bool s_carga = false;
static uint32_t s_t_carga = 0;
static void carga_pantalla()
{
    if (!s_carga || millis() - s_t_carga < 100) return;
    s_t_carga = millis();
    lv_obj_invalidate(lv_scr_act());
    lv_refr_now(nullptr);
}

static void paso_prueba()
{
    ui_bd_paso();
    grab_paso();
    carga_pantalla();
    vTaskDelay(pdMS_TO_TICKS(5));
}

template <class F> static bool pasos_hasta(F cond, uint32_t ms)
{
    uint32_t t0 = millis();
    while (!cond()) {
        if (millis() - t0 > ms) return false;
        paso_prueba();
    }
    return true;
}

static void pasos_durante(uint32_t ms)
{
    uint32_t t0 = millis();
    while (millis() - t0 < ms) paso_prueba();
}

static size_t ram_interna() { return heap_caps_get_free_size(MALLOC_CAP_INTERNAL); }

// Lo que hubiera a medias se para; nada se queda grabando o sonando.
static void parar_todo_prueba()
{
    s_carga = false;
    s_micro_prueba = s_rc_prueba = false;
    if (s_eg) {
        s_rap.atajo_prueba = false;
        s_rap.atajo_pend = 0;
        s_rap.usb_t = 0;
    }
    s_libres_prueba = 0;
    s_limite_prueba = 0;
    s_forzar_flujo = false;
    if (grabando()) grab_parar("");
    s_rep_reanudar_pendiente = false;
    rep_parar(false);
    copia_soltar();
    pasos_hasta([] { return !ui_grab_ocupada(); }, 30000);
    s_cp_mirar = false;
    dlg_cerrar();
}

static void restaurar_grab()
{
    parar_todo_prueba();
    if (s_v_campo) borrar_campo(s_v_campo);
    s_v_id = s_rep_id = s_rep_pos = s_rep_bytes = 0;
    s_pr_id = 0;
    s_rc_t = 0;
    aviso_g(C_TEXTO2, "");
    aviso(s_v_aviso, C_TEXTO2, "");
}

void ui_grab_prueba_limpiar()
{
    if (s_eg) {   // (V8) la subclave preparada de una grabación de prueba, fuera
        s_llave.quiero = 0;
        if (!cripto_ocupado()) {
            s_llave.ticket = 0;
            llave_olvidar_ya();
        }
    }
    if (s_apartado_grab) {
        restaurar_grab();
        s_apartado_grab = false;
    }
    ui_bd_prueba_limpiar();
    ss_borrar_arbol(DIR_PRUEBA_BOVEDA "/grab_destruir");
    pintar_lista();
}

static bool gp_preparar(char *d, size_t n)
{
    if (s_apartado_grab) ui_grab_prueba_limpiar();   // restos de una prueba cortada
    // Si estabas grabando o escuchando algo, primero se para y se guarda (en tu bóveda).
    if (grabando()) grab_parar("");
    s_rep_reanudar_pendiente = false;
    rep_parar(false);
    if (!pasos_hasta([] { return !ui_grab_ocupada() && !ui_bd_ocupada() && !cripto_ocupado(); }, 30000))
        return mal_g(d, n, TXT(LA_GRABADORA_SIGUE_OCUPADA));
    s_llave.quiero = 0;   // (V8) ninguna subclave de tus grabaciones durante la prueba
    s_llave.ticket = 0;
    llave_olvidar_ya();
    if (!ui_bd_prueba_preparar(d, n)) return false;
    s_apartado_grab = true;
    s_v_id = s_rep_id = s_rep_pos = s_rep_bytes = 0;
    s_pr_id = 0;
    BaseDatos *bd = ui_bd_datos();
    if (!bd) return mal_g(d, n, TXT(LA_BOVEDA_DE_PRUEBA_NO_ESTA_2));
    bd->grab_vol = 0;   // el audio falso no se oye
    bd->grab_sens = GRAB_SENS_DEF;
    snprintf(d, n, TXT(BOVEDA_DE_PRUEBA_EN), ui_bd_carpeta());
    return true;
}

template <bool (*prueba)(char *, size_t)> static bool en_prueba_g(char *d, size_t n)
{
    if (!ui_bd_en_prueba() || !s_apartado_grab || !ui_bd_datos())
        return mal_g(d, n, TXT(LA_PRUEBA_SE_CORTO_SE_BLOQUEO_LA));
    bool ok = prueba(d, n);
    parar_todo_prueba();
    if (ok && ui_grab_ocupada()) ok = mal_g(d, n, TXT(AL_TERMINAR_LA_GRABADORA_SE));
    return ok;
}

// Graba 'ms' de audio falso como con «Grabar» y «Parar y guardar». '*id' = la grabación.
static bool grabar_falso(uint32_t ms, uint32_t *id, char *d, size_t n)
{
    if (!grab_empezar(true)) return mal_g(d, n, TXT(NO_EMPIEZA_A_GRABAR), lv_label_get_text(s_g_aviso));
    uint32_t rid = s_rec_id;
    if (!pasos_hasta([] { return s_fase == G_GRABANDO; }, 10000))
        return mal_g(d, n, TXT(NO_LLEGA_A_GRABAR_PASO), (int)s_fase);
    pasos_durante(ms);
    grab_parar("");
    if (!pasos_hasta([] { return s_fase == G_PARADA; }, 20000))
        return mal_g(d, n, TXT(NO_TERMINA_DE_GUARDAR_PASO), (int)s_fase);
    GrabacionBd *g = buscar(rid);
    if (!g) return mal_g(d, n, TXT(NO_ESTA_EN_LA_LISTA_2));
    if (g->estado != GRAB_LISTA) return mal_g(d, n, TXT(SIGUE_GRABANDO_EN_LA_LISTA));
    *id = rid;
    return true;
}

// Descifra la grabación como .wav (lo mismo que se baja desde la web) y compara la cabecera y CADA muestra con
// el audio falso que se grabó.
static bool comprobar_wav(uint32_t id, char *d, size_t n)
{
    GrabacionBd *g = buscar(id);
    if (!g) return mal_g(d, n, TXT(LA_GRABACION_NO_ESTA_EN_LA_LISTA));
    char ruta[SS_RUTA_MAX];
    ui_grab_ruta(g->fid, ruta, sizeof(ruta));
    uint32_t bytes = 0;
    LectorWav *l = wav_abrir(ruta, ui_bd_dek(), &bytes);
    if (!l) return mal_g(d, n, TXT(EL_WAV_NO_SE_ABRE_NO_DESCIFRA_O));
    if (bytes != g->bytes) {
        wav_cerrar(l);
        return mal_g(d, n, TXT(LA_LISTA_DICE_BYTES_Y_EL_ARCHIVO), (unsigned long)g->bytes, (unsigned long)bytes);
    }
    uint8_t cab[GRAB_WAV_CAB], bajo = 0;
    bool hay_bajo = false, error = false, iguales = true;
    uint32_t muestra = 0, mala = 0;
    uint64_t total = 0;
    const uint8_t *p = nullptr;
    size_t k;
    while ((k = wav_trozo(l, &p, &error)) > 0) {
        for (size_t i = 0; i < k; i++, total++) {
            if (total < GRAB_WAV_CAB) {
                cab[total] = p[i];
                continue;
            }
            if (!hay_bajo) {
                bajo = p[i];
                hay_bajo = true;
                continue;
            }
            hay_bajo = false;
            int16_t m = (int16_t)(uint16_t)(bajo | ((uint16_t)p[i] << 8));
            if (iguales && m != grab_muestra_falsa(muestra, SEMILLA_PRUEBA)) {
                iguales = false;
                mala = muestra;
            }
            muestra++;
        }
    }
    wav_cerrar(l);
    if (error) return mal_g(d, n, TXT(UN_BLOQUE_NO_DESCIFRA_A_PARTIR), (unsigned long)total);
    if (total != GRAB_WAV_CAB + (uint64_t)bytes)
        return mal_g(d, n, TXT(EL_WAV_TIENE_BYTES_Y_DEBERIA), (unsigned long)total,
                     (unsigned long)(GRAB_WAV_CAB + bytes));
    uint8_t esperada[GRAB_WAV_CAB];
    grab_cabecera_wav(esperada, bytes);
    if (memcmp(cab, esperada, GRAB_WAV_CAB) != 0) return mal_g(d, n, TXT(LA_CABECERA_DEL_WAV_NO_ES_LA));
    if (!iguales) return mal_g(d, n, TXT(LA_MUESTRA_NO_ES_LA_QUE_SE_GRABO), (unsigned long)mala);
    return true;
}

static bool contiene(const uint8_t *h, size_t nh, const uint8_t *a, size_t na)
{
    for (size_t i = 0; i + na <= nh; i++)
        if (h[i] == a[0] && memcmp(h + i, a, na) == 0) return true;
    return false;
}

// (V8) Abre la pantalla de escuchar como al tocar la grabación y espera a que su subclave esté preparada (en el
// T-Deck, un X25519: ~170 ms; la persona tarda más en pulsar «Escuchar»). true si quedó preparada para ESA.
static bool ver_abrir_prueba()
{
    al_mostrar_ver();
    pasos_hasta([] { return !s_llave.ticket && s_llave.id == s_v_id; }, 3000);
    return s_llave.lista && s_llave.id == s_v_id;
}

// --- 1. Grabar 1,5 s ---------------------------------------------------------------------------------------------
static bool gp_grabar(char *d, size_t n)
{
    BaseDatos *bd = ui_bd_datos();
    size_t n0 = bd->grabaciones.size();
    if (!grab_empezar(true)) return mal_g(d, n, TXT(NO_EMPIEZA_A_GRABAR), lv_label_get_text(s_g_aviso));
    uint32_t rid = s_rec_id;
    if (!pasos_hasta([] { return s_fase == G_GRABANDO; }, 10000))
        return mal_g(d, n, TXT(NO_LLEGA_A_GRABAR_PASO), (int)s_fase);
    // Ya está apuntada como «grabando» (por si se va la luz) y el aviso rojo se ve.
    GrabacionBd *g = buscar(rid);
    bool apuntada = g && g->estado == GRAB_GRABANDO;
    pasos_durante(600);
    pintar_progreso_grab();
    bool aviso_visto = !lv_obj_has_flag(s_g_aviso_rec, LV_OBJ_FLAG_HIDDEN) &&
                       !strncmp(lv_label_get_text(s_g_rec_txt), TXT(GRABANDO), strlen(TXT(GRABANDO)));
    bool boton_parar = !strcmp(lv_label_get_text(s_g_btn_txt), TXT(PARAR_Y_GUARDAR));
    pasos_durante(900);
    grab_parar("");
    if (!pasos_hasta([] { return s_fase == G_PARADA; }, 20000))
        return mal_g(d, n, TXT(NO_TERMINA_DE_GUARDAR_PASO), (int)s_fase);
    if (!apuntada) return mal_g(d, n, TXT(MIENTRAS_GRABA_NO_ESTA_APUNTADA));
    if (!aviso_visto) return mal_g(d, n, TXT(MIENTRAS_GRABA_NO_SE_VE_EL_AVISO));
    if (!boton_parar) return mal_g(d, n, TXT(MIENTRAS_GRABA_EL_BOTON_NO_DICE));
    if (!lv_obj_has_flag(s_g_aviso_rec, LV_OBJ_FLAG_HIDDEN)) return mal_g(d, n, TXT(AL_PARAR_SIGUE_EL_AVISO_GRABANDO));
    if (bd->grabaciones.size() != n0 + 1) return mal_g(d, n, TXT(HAY_GRABACIONES_NUEVAS_EN_VEZ_DE),
                                                       (unsigned)(bd->grabaciones.size() - n0));
    g = buscar(rid);
    if (!g || g->estado != GRAB_LISTA) return mal_g(d, n, TXT(NO_QUEDA_COMO_GUARDADA_EN_LA));
    if (g->bytes < 45000 || g->bytes > 5u * GRAB_BYTES_S || (g->bytes & 1))
        return mal_g(d, n, TXT(TIENE_BYTES_DE_AUDIO_ESPERABA_1), (unsigned long)g->bytes);
    if (s_perdidos_fin) return mal_g(d, n, TXT(SE_PERDIERON_BYTES_DE_AUDIO), (unsigned long)s_perdidos_fin);
    char ruta[SS_RUTA_MAX];
    ui_grab_ruta(g->fid, ruta, sizeof(ruta));
    long tam = ss_tamano(ruta);
    if (tam < 0 || (uint64_t)tam != flujo_tam(g->bytes))
        return mal_g(d, n, TXT(EL_ARCHIVO_MIDE_BYTES_Y_DEBERIA), tam, (unsigned long)flujo_tam(g->bytes));
    // En la microSD no se lee el sonido: 32 muestras seguidas del audio falso no aparecen en el archivo.
    size_t nl = 0;
    uint8_t *arch = ss_leer(ruta, &nl, 1024u * 1024u);
    if (!arch) return mal_g(d, n, TXT(NO_SE_PUEDE_LEER_EL_ARCHIVO));
    uint8_t claro[64];
    for (uint32_t i = 0; i < 32; i++) {
        int16_t m = grab_muestra_falsa(1000 + i, SEMILLA_PRUEBA);
        claro[2 * i] = (uint8_t)(m & 0xFF);
        claro[2 * i + 1] = (uint8_t)((uint16_t)m >> 8);
    }
    bool cab_ok = nl >= CONT_CAB && !memcmp(arch, NO_T("BVDA"), 4) && arch[5] == CONT_GRABACION;
    bool en_claro = contiene(arch, nl, claro, sizeof(claro));
    free(arch);
    if (!cab_ok) return mal_g(d, n, TXT(LA_CABECERA_DEL_ARCHIVO_NO_ES_LA));
    if (en_claro) return mal_g(d, n, TXT(EL_SONIDO_SE_LEE_SIN_CIFRAR_EN));
    if (!comprobar_wav(rid, d, n)) return false;
    s_pr_id = rid;
    char t[16];
    grab_tiempo(grab_ms(g->bytes), t, sizeof(t));
    snprintf(d, n, TXT(CIFRADOS_EN_BLOQUES_AVISO_ROJO), t,
             (unsigned long)(g->bytes / FLUJO_BLOQUE + 1));
    return true;
}

// --- 2. Escuchar ---------------------------------------------------------------------------------------------------
static bool gp_escuchar(char *d, size_t n)
{
    GrabacionBd *g = buscar(s_pr_id);
    if (!g) return mal_g(d, n, TXT(FALTA_LA_GRABACION_DE_LA_PRUEBA));
    uint32_t bytes = g->bytes;
    s_v_id = s_pr_id;   // como al abrirla en la lista
    if (!ver_abrir_prueba()) return mal_g(d, n, TXT(GP_LLAVE_NO_SE_PREPARA));
    size_t r0 = ram_interna();
    uint32_t t0 = millis();
    play_cb(nullptr);
    if (!s_rep_sonando) return mal_g(d, n, TXT(NO_EMPIEZA_A_SONAR), lv_label_get_text(s_v_aviso));
    if (s_rep_modo != REP_COPIA || !s_cp.id) return mal_g(d, n, TXT(NO_USA_LA_COPIA_DE_LA_PSRAM_NO));
    if (!strstr(lv_label_get_text(lv_obj_get_child(s_v_play, 0)), TXT(PAUSA_2)))
        return mal_g(d, n, TXT(MIENTRAS_SUENA_EL_BOTON_NO_DICE));
    // Que suene enseguida: el primer sonido sale antes de medio segundo.
    if (!pasos_hasta([] { return audio_bytes() > 0; }, 500)) return mal_g(d, n, TXT(TARDA_MAS_DE_0_5_S_EN_EMPEZAR_A));
    uint32_t t_empieza = millis() - t0;
    // (V8) Y sin calcular nada al pulsar: con la subclave preparada, como en la V7 (unos 55 ms). Un solo X25519 en
    // medio ya serían 170 ms más (así falló la V8 de la huella 6536b85d: dos, 390 ms).
    if (t_empieza > GP_EMPIEZA_MAX_MS) return mal_g(d, n, TXT(GP_TARDA_EN_EMPEZAR), (unsigned long)t_empieza);
    pasos_durante(450);
    uint32_t pos = rep_pos_bytes();
    play_cb(nullptr);   // Pausa
    if (s_rep_sonando) return mal_g(d, n, TXT(PAUSA_NO_PARA));
    if (!s_cp.id) return mal_g(d, n, TXT(CON_LA_PAUSA_SE_SUELTA_LA_COPIA));
    uint32_t pausa = s_rep_pos;
    if (pausa > pos + 2048u || pausa + 8192u < pos)
        return mal_g(d, n, TXT(LA_PAUSA_NO_RECUERDA_POR_DONDE), (unsigned long)pausa,
                     (unsigned long)pos);
    s_carga = true;     // sigue por donde iba, hasta el final, con la pantalla redibujándose entera
    play_cb(nullptr);
    if (!pasos_hasta([] { return !s_rep_sonando && !s_rep_reanudar_pendiente && !ui_grab_ocupada(); },
                     bytes / 32u + 8000u))
        return mal_g(d, n, TXT(NO_TERMINA_DE_SONAR));
    s_carga = false;
    if (!s_rep_fin_ok) return mal_g(d, n, TXT(NO_LLEGA_AL_FINAL), lv_label_get_text(s_v_aviso));
    if (s_cal_rep.cortes || s_cal_rep.vacios)
        return mal_g(d, n, TXT(AL_SONAR_SE_CORTO_VECES_SIN_2), (unsigned long)s_cal_rep.cortes,
                     (unsigned long)s_cal_rep.vacios);
    if (s_rep_pos != 0) return mal_g(d, n, TXT(AL_TERMINAR_NO_VUELVE_AL));
    if (s_cp.id) return mal_g(d, n, TXT(AL_TERMINAR_NO_SE_SUELTA_LA));
    long fuga = (long)r0 - (long)ram_interna();
    al_ocultar_ver();
    if (fuga > 1024) return mal_g(d, n, TXT(TRAS_ESCUCHAR_FALTAN_B_DE_RAM), fuga);
    snprintf(d, n, TXT(EMPIEZA_EN_MS_ENTERA_SIN_CORTES), (unsigned long)t_empieza, (unsigned long)pausa);
    return true;
}

// --- 2b. Escuchar sin copia (como las de más de 2 min): por trozos de la microSD ------------------------------------
static bool gp_escuchar_flujo(char *d, size_t n)
{
    GrabacionBd *g = buscar(s_pr_id);
    if (!g) return mal_g(d, n, TXT(FALTA_LA_GRABACION_DE_LA_PRIMERA));
    uint32_t bytes = g->bytes;
    s_forzar_flujo = true;
    s_v_id = s_pr_id;
    ver_abrir_prueba();
    play_cb(nullptr);
    if (!s_rep_sonando) return mal_g(d, n, TXT(NO_EMPIEZA_A_SONAR), lv_label_get_text(s_v_aviso));
    if (s_rep_modo != REP_FLUJO || s_cp.id) return mal_g(d, n, TXT(USA_LA_COPIA_AUNQUE_SE_PIDIO_SIN));
    s_carga = true;
    if (!pasos_hasta([] { return !s_rep_sonando && !s_rep_cerrando && !s_rep_ticket && !s_rep_reanudar_pendiente; },
                     bytes / 32u + 8000u))
        return mal_g(d, n, TXT(NO_TERMINA_DE_SONAR));
    s_carga = false;
    s_forzar_flujo = false;
    if (!s_rep_fin_ok) return mal_g(d, n, TXT(NO_LLEGA_AL_FINAL), lv_label_get_text(s_v_aviso));
    if (s_cal_rep.cortes || s_cal_rep.vacios)
        return mal_g(d, n, TXT(AL_SONAR_SE_CORTO_VECES_SIN_2), (unsigned long)s_cal_rep.cortes,
                     (unsigned long)s_cal_rep.vacios);
    if (s_rep_pos != 0) return mal_g(d, n, TXT(AL_TERMINAR_NO_VUELVE_AL));
    al_ocultar_ver();
    snprintf(d, n, TXT(SIN_COPIA_COMO_LAS_GRABACIONES));
    return true;
}

// Crea en la bóveda de prueba una grabación de 'bytes' bytes de audio falso (cifrada igual que al grabar) sin
// esperar a grabarla. Solo en la lista de la RAM: la prueba la borra al terminar. '*id' = la grabación.
static bool crear_falsa(uint32_t bytes, uint32_t *id, char *ruta, size_t nr, char *d, size_t n)
{
    BaseDatos *bd = ui_bd_datos();
    const uint8_t *dek = ui_bd_dek();
    uint8_t r[8];
    char fid[BD_ARCH_FID + 1], carpeta[SS_RUTA_MAX];
    if (!bd || !dek || !trng_llenar(r, sizeof(r))) return mal_g(d, n, TXT(LA_BOVEDA_DE_PRUEBA_NO_ESTA_2));
    for (int i = 0; i < 8; i++) snprintf(fid + 2 * i, 3, "%02x", r[i]);
    ui_grab_ruta(fid, ruta, nr);
    snprintf(carpeta, sizeof(carpeta), "%s/grabaciones", ui_bd_carpeta());
    uint8_t *claro = (uint8_t *)mem_datos(FLUJO_BLOQUE), *cif = (uint8_t *)mem_datos(FLUJO_BLOQUE_CIF);
    Flujo f;
    uint8_t pub[X25519_TAM];   // (V8) como las de verdad: con la clave pública de la bóveda
    bool ok = claro && cif && ss_crear_carpeta(carpeta) &&
              (ui_bd_publica(pub) ? flujo_nuevo_publica(&f, pub, CONT_GRABACION) : flujo_nuevo(&f, dek, CONT_GRABACION));
    SsArchivo *a = ok ? ss_abrir(ruta, SS_CREAR) : nullptr;
    ok = a && ss_escribir(a, f.cab, CONT_CAB);
    for (uint32_t hecho = 0; ok;) {
        uint32_t k = bytes - hecho;
        bool ultimo = k < FLUJO_BLOQUE;
        if (!ultimo) k = FLUJO_BLOQUE;
        for (uint32_t j = 0; j < k / 2; j++) {
            uint16_t m = (uint16_t)grab_muestra_falsa(hecho / 2 + j, SEMILLA_PRUEBA);
            claro[2 * j] = (uint8_t)m;
            claro[2 * j + 1] = (uint8_t)(m >> 8);
        }
        ok = flujo_cifrar(&f, claro, k, ultimo, cif) && ss_escribir(a, cif, k + TAG_TAM);
        hecho += k;
        if (ultimo) break;
    }
    flujo_borrar(&f);
    ok = ss_cerrar(a) && ok;
    if (claro) cripto_borrar(claro, FLUJO_BLOQUE);
    free(claro);
    free(cif);
    if (!ok) return mal_g(d, n, TXT(NO_SE_PUDO_ESCRIBIR_LA_GRABACION));
    GrabacionBd g;
    g.id = bd->nuevo_id();
    g.fecha = ui_bd_ahora();
    g.bytes = bytes;
    g.estado = GRAB_LISTA;
    memcpy(g.fid, fid, sizeof(g.fid));
    if (!g.nombre.poner(TXT(PRUEBA_LARGA), BD_MAX_NOMBRE_GRAB)) return mal_g(d, n, TXT(SIN_MEMORIA));
    *id = g.id;
    bd->grabaciones.push_back(std::move(g));
    return true;
}

// --- 2c. Una de 8 s: empieza enseguida mientras se descifra, salta atrás al momento y no se corta ---------------
static bool gp_escuchar_larga(char *d, size_t n)
{
    const uint32_t BYTES = 8u * GRAB_BYTES_S + 1234u;   // 8 s y un trozo (el último bloque, a medias)
    uint32_t id = 0;
    char ruta[SS_RUTA_MAX];
    if (!crear_falsa(BYTES, &id, ruta, sizeof(ruta), d, n)) return false;
    struct Limpia {   // pase lo que pase: parado, sin copia, y fuera de la lista y de la tarjeta al terminar
        uint32_t id;
        const char *ruta;
        ~Limpia()
        {
            s_carga = false;
            s_rep_reanudar_pendiente = false;
            rep_parar(false);
            copia_soltar();
            pasos_hasta([] { return !ui_grab_ocupada(); }, 10000);   // (nada leyendo el archivo)
            if (s_v_id == id) s_v_id = 0;
            if (s_rep_id == id) s_rep_id = s_rep_pos = 0;
            quitar(id);
            ss_borrar_seguro(ruta);
        }
    } limpia{id, ruta};
    s_v_id = id;
    if (!ver_abrir_prueba()) return mal_g(d, n, TXT(GP_LLAVE_NO_SE_PREPARA));
    size_t r0 = ram_interna();
    uint32_t t0 = millis();
    s_carga = true;   // la pantalla, redibujándose entera todo el rato
    play_cb(nullptr);
    if (!s_rep_sonando || s_rep_modo != REP_COPIA) return mal_g(d, n, TXT(NO_EMPIEZA_A_SONAR_CON_LA_COPIA),
                                                                 lv_label_get_text(s_v_aviso));
    if (!pasos_hasta([] { return audio_bytes() > 0; }, 500)) return mal_g(d, n, TXT(TARDA_MAS_DE_0_5_S_EN_EMPEZAR_A));
    uint32_t t_empieza = millis() - t0, t_entera = 0;
    bool igual = true;
    auto mirar = [&]() {   // en cuanto está entera en la PSRAM: cada muestra, la que se grabó
        if (t_entera || !s_cp.id || !copia_completa(&s_cp.c)) return;
        t_entera = millis() - t0;
        const int16_t *m = (const int16_t *)s_cp.c.datos;
        for (uint32_t i = 0; igual && i < BYTES / 2; i++) igual = m[i] == grab_muestra_falsa(i, SEMILLA_PRUEBA);
    };
    // 1,5 s sonando (mientras, se va descifrando el resto) y luego −10 s: vuelve al principio sin parar.
    while (millis() - t0 < 1500) {
        paso_prueba();
        mirar();
    }
    saltar(-SALTO_S);
    if (!s_rep_sonando) return mal_g(d, n, TXT(EL_SALTO_ATRAS_PARA_EL_SONIDO));
    if (rep_pos_bytes() > 4096u) return mal_g(d, n, TXT(N_10_S_NO_VUELVE_AL_PRINCIPIO_BYTE), (unsigned long)rep_pos_bytes());
    while (s_rep_sonando && millis() - t0 < 20000) {
        paso_prueba();
        mirar();
    }
    s_carga = false;
    if (!igual) return mal_g(d, n, TXT(LO_DESCIFRADO_EN_LA_PSRAM_NO_ES));
    if (!pasos_hasta([] { return !s_rep_sonando && !ui_grab_ocupada(); }, 5000)) return mal_g(d, n, TXT(NO_TERMINA_DE_SONAR));
    if (!s_rep_fin_ok) return mal_g(d, n, TXT(NO_LLEGA_AL_FINAL), lv_label_get_text(s_v_aviso));
    if (!t_entera) return mal_g(d, n, TXT(LA_COPIA_NO_LLEGA_A_ESTAR_ENTERA));
    if (s_cal_rep.cortes || s_cal_rep.vacios)
        return mal_g(d, n, TXT(AL_SONAR_SE_CORTO_VECES_SIN_2), (unsigned long)s_cal_rep.cortes,
                     (unsigned long)s_cal_rep.vacios);
    long fuga = (long)r0 - (long)ram_interna();
    al_ocultar_ver();
    if (fuga > 1024) return mal_g(d, n, TXT(TRAS_ESCUCHAR_FALTAN_B_DE_RAM), fuga);
    snprintf(d, n, TXT(N_8_S_EMPIEZA_EN_MS_DESCIFRADA), (unsigned long)t_empieza, (unsigned long)t_entera);
    return true;
}

// --- 2c bis (V8). Una de más de 2 min: sin copia, leyendo la microSD por trozos grandes, sin un solo corte ---------
static bool gp_escuchar_muy_larga(char *d, size_t n)
{
    const uint32_t BYTES = (COPIA_MAX_S + 5u) * GRAB_BYTES_S + 777u;   // 2 min 5 s: no cabe en la copia
    uint32_t id = 0;
    char ruta[SS_RUTA_MAX];
    if (!crear_falsa(BYTES, &id, ruta, sizeof(ruta), d, n)) return false;
    struct Limpia {
        uint32_t id;
        const char *ruta;
        ~Limpia()
        {
            s_carga = false;
            s_rep_reanudar_pendiente = false;
            rep_parar(false);
            copia_soltar();
            pasos_hasta([] { return !ui_grab_ocupada(); }, 10000);
            if (s_v_id == id) s_v_id = 0;
            if (s_rep_id == id) s_rep_id = s_rep_pos = 0;
            quitar(id);
            ss_borrar_seguro(ruta);
        }
    } limpia{id, ruta};
    s_v_id = id;
    if (!ver_abrir_prueba()) return mal_g(d, n, TXT(GP_LLAVE_NO_SE_PREPARA));
    size_t r0 = ram_interna();
    // Desde 12 s antes del final (así también se ve que termina bien), con la pantalla redibujándose entera todo
    // el rato (la pantalla y la microSD comparten el bus: eso daba los tirones de la V1).
    uint32_t desde = (BYTES - 12u * GRAB_BYTES_S) & ~1u;
    s_carga = true;
    uint32_t t0 = millis();
    if (!rep_empezar(id, desde) || s_rep_modo != REP_FLUJO)
        return mal_g(d, n, TXT(NO_EMPIEZA_LEYENDO_LA_MICROSD), lv_label_get_text(s_v_aviso));
    if (!pasos_hasta([] { return !s_rep.esperando && audio_bytes() > 0; }, 3000))
        return mal_g(d, n, TXT(TARDA_MAS_DE_3_S_EN_EMPEZAR));
    uint32_t t_empieza = millis() - t0;
    while (s_rep_sonando && millis() - t0 < 25000) paso_prueba();
    s_carga = false;
    if (!pasos_hasta([] { return !s_rep_sonando && !ui_grab_ocupada(); }, 5000)) return mal_g(d, n, TXT(NO_TERMINA_DE_SONAR));
    if (!s_rep_fin_ok) return mal_g(d, n, TXT(NO_LLEGA_AL_FINAL), lv_label_get_text(s_v_aviso));
    if (s_cal_rep.cortes || s_cal_rep.vacios)
        return mal_g(d, n, TXT(AL_SONAR_SE_CORTO_VECES_SIN_2), (unsigned long)s_cal_rep.cortes,
                     (unsigned long)s_cal_rep.vacios);
    long fuga = (long)r0 - (long)ram_interna();
    al_ocultar_ver();
    if (fuga > 1024) return mal_g(d, n, TXT(TRAS_ESCUCHAR_FALTAN_B_DE_RAM), fuga);
    snprintf(d, n, TXT(LARGA_DE_LA_MICROSD_BIEN), (unsigned long)t_empieza);
    return true;
}

// (Pruebas) Alarga un archivo hasta 'bytes' (más o menos) con trozos de relleno al final: para borrar uno largo sin
// esperar a grabarlo. No se oye (no es cifrado en flujo válido): solo se borra.
static bool alargar_prueba(const char *ruta, uint32_t bytes)
{
    const size_t TROZO = 64u * 1024u;
    uint8_t *x = (uint8_t *)mem_datos(TROZO);
    SsArchivo *a = x ? ss_abrir(ruta, SS_MODIFICAR) : nullptr;
    bool ok = a != nullptr;
    if (x) memset(x, 0x5A, TROZO);
    for (uint64_t pos = a ? ss_tam_abierto(a) : 0; ok && pos < bytes; pos += TROZO) ok = ss_escribir_en(a, pos, x, TROZO);
    ok = ss_cerrar(a) && ok;
    free(x);
    return ok;
}

// --- 2c ter (V8). La grabación rápida (5.9): sin índice, oírla solo con su subclave, «Descartar» y pasar a la lista
static void fid_de_ruta(const char *ruta, char fid[RAP_FID + 1])
{
    const char *b = strrchr(ruta, '/');
    b = b ? b + 1 : ruta;
    snprintf(fid, RAP_FID + 1, "%.*s", RAP_FID, b);
}

static bool gp_rapida(char *d, size_t n)
{
    Rapida &r = s_rap;
    struct Limpia {
        ~Limpia()
        {
            ui_auth_prueba_cerrada(false);
            s_rap.imp_prueba = false;
            s_rc_prueba = false;
            if (grabando()) grab_parar("");
            pasos_hasta([] { return s_fase == G_PARADA && !s_br_ticket; }, 15000);
            rap_olvidar_ultima();
        }
    } limpia;
    size_t r0 = ram_interna();
    // 1. Grabar, sin índice (la bóveda podría estar bloqueada).
    if (!rap_empezar(true)) return mal_g(d, n, TXT(NO_EMPIEZA), lv_label_get_text(r.aviso));
    char ruta[SS_RUTA_MAX], info[SS_RUTA_MAX], fid[RAP_FID + 1];
    snprintf(ruta, sizeof(ruta), "%s", s_esc.ruta);
    snprintf(info, sizeof(info), "%s", r.ruta_info);
    fid_de_ruta(ruta, fid);
    if (!pasos_hasta([] { return s_fase == G_GRABANDO; }, 10000)) return mal_g(d, n, TXT(NO_LLEGA_A_GRABAR));
    if (!pasos_hasta([] { return s_esc.escritos >= 4u * FLUJO_BLOQUE; }, 15000))
        return mal_g(d, n, TXT(NO_ESCRIBE_EN_LA_MICROSD));
    grab_parar("");
    if (!pasos_hasta([] { return s_fase == G_PARADA; }, 15000)) return mal_g(d, n, TXT(NO_TERMINA_DE_GUARDAR));
    uint32_t bytes = r.bytes_ultima;
    if (!r.hay_ultima || bytes < 4u * FLUJO_BLOQUE) return mal_g(d, n, TXT(RAPIDA_P_NO_QUEDA_PARA_OIR));
    if (buscar_fid(fid)) return mal_g(d, n, TXT(RAPIDA_P_VA_AL_INDICE));
    uint32_t fecha = 0;
    char nombre[RAP_NOMBRE_MAX];
    if (!rap_info_leer(info, ui_bd_dek(), &fecha, nombre, sizeof(nombre))) return mal_g(d, n, TXT(RAPIDA_P_NOMBRE));
    // 2. Oírla justo después con la bóveda «cerrada»: solo con la subclave de ESE archivo.
    ui_auth_prueba_cerrada(true);
    if (!rep_empezar(RAP_ID, 0)) return mal_g(d, n, TXT(RAPIDA_P_NO_SE_OYE), lv_label_get_text(r.aviso));
    uint32_t t0 = millis();
    while (s_rep_sonando && millis() - t0 < 20000) paso_prueba();
    if (!pasos_hasta([] { return !s_rep_sonando && !ui_grab_ocupada(); }, 5000) || !s_rep_fin_ok ||
        s_cal_rep.cortes || s_cal_rep.vacios)
        return mal_g(d, n, TXT(RAPIDA_P_NO_SE_OYE), lv_label_get_text(r.aviso));
    // 3. Olvidada (al salir o a los 2 min): sin la DEK ya no se abre.
    rap_olvidar_ultima();
    uint8_t cab[CONT_CAB];
    SsArchivo *a = ss_abrir(ruta, SS_LEER);
    bool leida = a && ss_leer_en(a, 0, cab, CONT_CAB) == CONT_CAB;
    ss_cerrar(a);
    Flujo fx;
    bool abre = leida && flujo_abrir(&fx, nullptr, cab, nullptr);
    flujo_borrar(&fx);
    if (!leida || abre || rep_empezar(RAP_ID, 0)) return mal_g(d, n, TXT(RAPIDA_P_SE_ABRE_SIN_CLAVE));
    ui_auth_prueba_cerrada(false);
    // 4. Otra, y «Descartar»: borra esa y solo esa.
    if (!rap_empezar(true)) return mal_g(d, n, TXT(NO_EMPIEZA), lv_label_get_text(r.aviso));
    if (!pasos_hasta([] { return s_fase == G_GRABANDO; }, 10000)) return mal_g(d, n, TXT(NO_LLEGA_A_GRABAR));
    pasos_durante(700);
    grab_parar("");
    if (!pasos_hasta([] { return s_fase == G_PARADA; }, 15000)) return mal_g(d, n, TXT(NO_TERMINA_DE_GUARDAR));
    char ruta2[SS_RUTA_MAX], info2[SS_RUTA_MAX];
    snprintf(ruta2, sizeof(ruta2), "%s", r.ruta_ultima);
    snprintf(info2, sizeof(info2), "%s", r.info_ultima);
    // (V8) Larga (de más de 2 min en la tarjeta: miles de trozos al sobrescribirla) y con la tarjeta fallando dos veces
    // mientras: se repite y se borra entera, con su aviso verde. (Así falló la V8 de la huella 6536b85d: E-AUD-16.)
    if (!alargar_prueba(ruta2, (COPIA_MAX_S + 5u) * GRAB_BYTES_S)) return mal_g(d, n, TXT(NO_SE_PUDO_ESCRIBIR_LA_GRABACION));
    ss_prueba_fallar(2);
    rap_descartar_si();
    bool fin = pasos_hasta([] { return !s_br_ticket && s_br_id != RAP_ID; }, 120000);
    ss_prueba_fallar(0);
    if (!fin || ss_existe(ruta2) || ss_existe(info2)) return mal_g(d, n, TXT(RAPIDA_P_DESCARTAR_NO_BORRA));
    if (strcmp(lv_label_get_text(r.aviso), TXT(RAPIDA_DESCARTADA)) != 0)
        return mal_g(d, n, TXT(RAPIDA_P_DESCARTAR_AVISO), lv_label_get_text(r.aviso));
    if (!ss_existe(ruta) || !ss_existe(info)) return mal_g(d, n, TXT(RAPIDA_P_DESCARTAR_BORRA_OTRA));
    // Con la tarjeta fallando siempre al sobrescribir: se borra igual y lo dice tal cual (E-AUD-18), nunca «No se pudo».
    if (!rap_empezar(true)) return mal_g(d, n, TXT(NO_EMPIEZA), lv_label_get_text(r.aviso));
    if (!pasos_hasta([] { return s_fase == G_GRABANDO; }, 10000)) return mal_g(d, n, TXT(NO_LLEGA_A_GRABAR));
    pasos_durante(500);
    grab_parar("");
    if (!pasos_hasta([] { return s_fase == G_PARADA; }, 15000)) return mal_g(d, n, TXT(NO_TERMINA_DE_GUARDAR));
    snprintf(ruta2, sizeof(ruta2), "%s", r.ruta_ultima);
    snprintf(info2, sizeof(info2), "%s", r.info_ultima);
    ss_prueba_fallar(1000000);
    rap_descartar_si();
    fin = pasos_hasta([] { return !s_br_ticket && s_br_id != RAP_ID; }, 30000);
    ss_prueba_fallar(0);
    if (!fin || ss_existe(ruta2) || ss_existe(info2)) return mal_g(d, n, TXT(RAPIDA_P_DESCARTAR_NO_BORRA));
    if (strcmp(lv_label_get_text(r.aviso), TXT(BORRADA_SIN_SOBRESCRIBIR_ENTERA)) != 0)
        return mal_g(d, n, TXT(RAPIDA_P_DESCARTAR_AVISO), lv_label_get_text(r.aviso));
    if (!ss_existe(ruta) || !ss_existe(info)) return mal_g(d, n, TXT(RAPIDA_P_DESCARTAR_BORRA_OTRA));
    // 5. Al entrar con la contraseña, pasa sola a la lista de la Grabadora (con su nombre y su duración).
    r.imp_prueba = true;
    s_rc_prueba = true;
    s_rc_t = 0;
    s_t_rc_mira = 0;
    r.t_imp = 0;
    t0 = millis();
    GrabacionBd *g = nullptr;
    while (millis() - t0 < 20000) {
        paso_prueba();
        g = buscar_fid(fid);
        if (g && g->estado == GRAB_LISTA && !s_rc_ticket && !ui_bd_ocupada() && r.imp_fase == IMP_NADA) break;
    }
    r.imp_prueba = false;
    s_rc_prueba = false;
    g = buscar_fid(fid);
    if (!g || g->estado != GRAB_LISTA) return mal_g(d, n, TXT(RAPIDA_P_NO_PASA));
    if (strcmp(g->nombre.c(), nombre) != 0 || g->bytes != bytes || g->fecha != fecha)
        return mal_g(d, n, TXT(RAPIDA_P_NOMBRE_O_DURACION));
    if (ss_existe(ruta) || ss_existe(info)) return mal_g(d, n, TXT(RAPIDA_P_SE_QUEDA));
    if (!comprobar_wav(g->id, d, n)) return false;
    long fuga = (long)r0 - (long)ram_interna();
    if (fuga > 1024) return mal_g(d, n, TXT(TRAS_ESCUCHAR_FALTAN_B_DE_RAM), fuga);
    char t[16];
    grab_tiempo(grab_ms(bytes), t, sizeof(t));
    snprintf(d, n, TXT(RAPIDA_P_BIEN), t);
    return true;
}

// --- 2c quater (V8). La luz al grabar: la primera tecla, toque o movimiento solo la enciende ----------------------
static bool gp_luz(char *d, size_t n)
{
    Rapida &r = s_rap;
    struct Limpia {
        ~Limpia()
        {
            luz_encender();
            s_rap.tragando_toque = s_rap.tragando_boton = false;
        }
    } limpia;
    luz_encender();
    if (luz_tragar(LUZ_TECLA, true) || luz_tragar(LUZ_TOQUE, true) || luz_tragar(LUZ_TOQUE, false))
        return mal_g(d, n, TXT(LUZ_P_CON_LUZ));
    r.luz_apagada = true;   // (como tras 30 s grabando sin tocar nada)
    if (!luz_tragar(LUZ_TECLA, true) || r.luz_apagada) return mal_g(d, n, TXT(LUZ_P_TECLA));
    if (luz_tragar(LUZ_TECLA, true)) return mal_g(d, n, TXT(LUZ_P_SEGUNDA));
    const FuenteLuz F[2] = {LUZ_TOQUE, LUZ_BOTON};
    for (FuenteLuz f : F) {
        r.luz_apagada = true;
        bool a = luz_tragar(f, true), b = luz_tragar(f, true), c = luz_tragar(f, false), e = luz_tragar(f, true);
        if (!a || !b || !c || e || r.luz_apagada) return mal_g(d, n, TXT(LUZ_P_TOQUE), (int)f);
        luz_tragar(f, false);
    }
    r.luz_apagada = true;
    if (!luz_tragar(LUZ_MOVER, true) || r.luz_apagada) return mal_g(d, n, TXT(LUZ_P_MOVER));
    snprintf(d, n, "%s", TXT(LUZ_P_BIEN));
    return true;
}

// --- 2d. La copia descifrada se pone a cero al salir, al bloquear y al borrar --------------------------------------
static bool gp_copia_cero(char *d, size_t n)
{
    if (!buscar(s_pr_id)) return mal_g(d, n, TXT(FALTA_LA_GRABACION_DE_LA_PRIMERA));
    size_t libre0 = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
    s_cp_mirar = true;   // al soltarla se cuentan, byte a byte, los ceros
    // a) Salir de la pantalla mientras suena.
    s_v_id = s_pr_id;
    ver_abrir_prueba();
    play_cb(nullptr);
    if (!s_rep_sonando || !s_cp.id) return mal_g(d, n, TXT(NO_SUENA_CON_LA_COPIA), lv_label_get_text(s_v_aviso));
    uint32_t tam = s_cp.tam;
    pasos_durante(300);
    s_cp_ceros = 0;
    al_ocultar_ver();
    if (!pasos_hasta([] { return !ui_grab_ocupada(); }, 5000)) return mal_g(d, n, TXT(AL_SALIR_LA_COPIA_NO_SE_SUELTA));
    if (s_cp_ceros != tam)
        return mal_g(d, n, TXT(AL_SALIR_LA_COPIA_NO_QUEDA_A), (unsigned long)s_cp_ceros,
                     (unsigned long)tam);
    // b) Bloquear con la copia en pausa.
    ver_abrir_prueba();
    play_cb(nullptr);
    pasos_durante(300);
    play_cb(nullptr);   // pausa: la copia se queda
    if (s_rep_sonando || !s_cp.id) return mal_g(d, n, TXT(EN_LA_PAUSA_NO_SE_QUEDA_LA_COPIA));
    s_cp_ceros = 0;
    uint32_t t0 = millis();
    bool listo = false;
    while (!(listo = ui_grab_listo_para_bloquear()) && millis() - t0 < 5000) paso_prueba();
    if (!listo || s_cp.id) return mal_g(d, n, TXT(AL_BLOQUEAR_LA_COPIA_NO_SE));
    if (s_cp_ceros != tam)
        return mal_g(d, n, TXT(AL_BLOQUEAR_LA_COPIA_NO_QUEDA_A), (unsigned long)s_cp_ceros,
                     (unsigned long)tam);
    // c) Borrar la grabación que está sonando.
    uint32_t id2 = 0;
    if (!grabar_falso(1200, &id2, d, n)) return false;
    s_v_id = id2;
    ver_abrir_prueba();
    play_cb(nullptr);
    if (!s_rep_sonando || !s_cp.id) return mal_g(d, n, TXT(LA_SEGUNDA_NO_SUENA_CON_LA_COPIA));
    uint32_t tam2 = s_cp.tam;
    s_cp_ceros = 0;
    borrar_empezar(id2);
    if (!pasos_hasta([] { return !s_br_ticket && !s_br_guardando && !s_br_pendiente && !s_cp.id; }, 30000))
        return mal_g(d, n, TXT(EL_BORRADO_NO_TERMINA));
    if (s_cp_ceros != tam2)
        return mal_g(d, n, TXT(AL_BORRARLA_LA_COPIA_NO_QUEDA_A), (unsigned long)s_cp_ceros,
                     (unsigned long)tam2);
    if (buscar(id2)) return mal_g(d, n, TXT(LA_GRABACION_BORRADA_SIGUE_EN_LA));
    s_cp_mirar = false;
    size_t libre1 = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
    if (libre1 + 65536u < libre0)
        return mal_g(d, n, TXT(FALTAN_B_DE_PSRAM_TRAS_SOLTAR), (long)libre0 - (long)libre1);
    snprintf(d, n, TXT(A_CERO_COMPROBADO_BYTE_A_BYTE), (unsigned long)tam);
    return true;
}

// --- 3. El .wav de la web ------------------------------------------------------------------------------------------
static bool gp_wav(char *d, size_t n)
{
    GrabacionBd *g = buscar(s_pr_id);
    if (!g) return mal_g(d, n, TXT(FALTA_LA_GRABACION_DE_LA_PRUEBA));
    if (!comprobar_wav(s_pr_id, d, n)) return false;
    snprintf(d, n, TXT(WAV_DE_BYTES_16_KHZ_MONO),
             (unsigned long)(g->bytes + GRAB_WAV_CAB));
    return true;
}

// --- 4. La tecla del micrófono -------------------------------------------------------------------------------------
static bool gp_tecla(char *d, size_t n)
{
    BaseDatos *bd = ui_bd_datos();
    size_t n0 = bd->grabaciones.size();
    entrada_simular_micro();   // fuera de la pantalla de la Grabadora: nada
    pasos_durante(100);
    if (s_fase != G_PARADA) return mal_g(d, n, TXT(FUERA_DE_LA_GRABADORA_LA_TECLA));
    s_micro_prueba = true;   // como si se viera la pantalla de la Grabadora
    entrada_simular_micro();
    if (!pasos_hasta([] { return s_fase == G_GRABANDO; }, 10000))
        return mal_g(d, n, TXT(LA_TECLA_NO_EMPIEZA_A_GRABAR), lv_label_get_text(s_g_aviso));
    pasos_durante(700);
    entrada_simular_micro();
    if (!pasos_hasta([] { return s_fase == G_PARADA; }, 20000)) return mal_g(d, n, TXT(LA_TECLA_NO_PARA_LA_GRABACION));
    s_micro_prueba = false;
    if (bd->grabaciones.size() != n0 + 1) return mal_g(d, n, TXT(NO_APARECE_LA_GRABACION_NUEVA_EN));
    GrabacionBd &g = bd->grabaciones.back();
    if (g.estado != GRAB_LISTA || g.bytes < 16000) return mal_g(d, n, TXT(LA_GRABACION_NO_SE_GUARDO_BIEN));
    char t[16];
    grab_tiempo(grab_ms(g.bytes), t, sizeof(t));
    snprintf(d, n, TXT(EMPIEZA_Y_PARA_CON_LA_TECLA), t);
    return true;
}

// --- 4b. (V9) El atajo: dos pulsaciones graban, una no; otras dos paran -----------------------------------------
static void pulsar_micro(uint32_t t)
{
    entrada_simular_micro_tecla(t);
    pasos_durante(60);
}

static bool gp_atajo(char *d, size_t n)
{
    Rapida &r = s_rap;
    BaseDatos *bd = ui_bd_datos();
    size_t n0 = bd->grabaciones.size();
    entrada_tomar_micro_doble(nullptr);   // (lo que hubiera de antes)
    entrada_tomar_micro();
    r.atajo_prueba = true;   // sin cambiar de pantalla, aunque corra esta prueba
    r.atajo_ult = AT_NADA;
    // a) Una sola, y dos separadas por más de medio segundo: nada.
    uint32_t t = millis();
    pulsar_micro(t);
    pasos_durante(300);
    pulsar_micro(t + 900);
    pasos_durante(300);
    if (s_fase != G_PARADA || r.atajo_ult != AT_NADA) return mal_g(d, n, TXT(ATAJO_P_UNA));
    // b) Escribiendo por USB: las dos cancelan y no graban.
    r.usb_t = millis() | 1u;
    t = millis() + 2000;   // (lejos de las de antes)
    pulsar_micro(t);
    pulsar_micro(t + 250);
    if (s_fase != G_PARADA || r.atajo_ult != AT_USB) return mal_g(d, n, TXT(ATAJO_P_USB));
    // c) Dos seguidas: graba.
    t += 2000;
    pulsar_micro(t);
    pulsar_micro(t + 250);
    if (r.atajo_ult != AT_GRABADORA || !pasos_hasta([] { return s_fase == G_GRABANDO; }, 10000))
        return mal_g(d, n, TXT(ATAJO_P_NO_GRABA), lv_label_get_text(s_g_aviso));
    pasos_durante(700);
    // d) Otras dos: para.
    t = millis();
    pulsar_micro(t);
    pulsar_micro(t + 300);
    if (r.atajo_ult != AT_PARA || !pasos_hasta([] { return s_fase == G_PARADA; }, 20000))
        return mal_g(d, n, TXT(ATAJO_P_NO_PARA));
    r.atajo_prueba = false;
    if (bd->grabaciones.size() != n0 + 1 || bd->grabaciones.back().estado != GRAB_LISTA)
        return mal_g(d, n, TXT(NO_APARECE_LA_GRABACION_NUEVA_EN));
    snprintf(d, n, TXT(ATAJO_P_BIEN));
    return true;
}

// --- 5. Poco espacio y límite --------------------------------------------------------------------------------------
static bool gp_espacio(char *d, size_t n)
{
    BaseDatos *bd = ui_bd_datos();
    size_t n0 = bd->grabaciones.size();
    // a) Casi llena (caben 5 s): no empieza y lo dice.
    s_libres_prueba = GRAB_MARGEN_SD + 5ull * 32064u;
    if (grab_empezar(true)) return mal_g(d, n, TXT(CON_LA_MICROSD_CASI_LLENA_SE));
    if (!strstr(lv_label_get_text(s_g_aviso), TXT(MUY_POCO_ESPACIO)))
        return mal_g(d, n, TXT(CON_LA_MICROSD_CASI_LLENA_NO), lv_label_get_text(s_g_aviso));
    if (bd->grabaciones.size() != n0) return mal_g(d, n, TXT(CON_LA_MICROSD_CASI_LLENA_APUNTA));
    // b) Mucho sitio: hasta 2 minutos, sin aviso.
    s_libres_prueba = 1024ull * 1024u * 1024u;
    if (!grab_empezar(true)) return mal_g(d, n, TXT(CON_1_GB_LIBRE_NO_EMPIEZA), lv_label_get_text(s_g_aviso));
    uint32_t lim = s_esc.limite;
    bool callado = lv_obj_has_flag(s_g_aviso, LV_OBJ_FLAG_HIDDEN);
    grab_parar("");   // (antes de que empiece a escribir: también se guarda)
    if (!pasos_hasta([] { return s_fase == G_PARADA; }, 20000)) return mal_g(d, n, TXT(NO_TERMINA_DE_GUARDAR));
    if (lim != GRAB_MAX_BYTES) return mal_g(d, n, TXT(CON_1_GB_LIBRE_EL_LIMITE_ES), (unsigned long)lim);
    if (!callado) return mal_g(d, n, TXT(CON_1_GB_LIBRE_AVISA_DE_POCO));
    // c) Caben 40 s: avisa y graba solo eso.
    s_libres_prueba = GRAB_MARGEN_SD + 40ull * 32064u;
    if (!grab_empezar(true)) return mal_g(d, n, TXT(CON_40_S_LIBRES_NO_EMPIEZA), lv_label_get_text(s_g_aviso));
    lim = s_esc.limite;
    bool avisa = strstr(lv_label_get_text(s_g_aviso), TXT(SOLO_CABEN_0_40)) != nullptr;
    grab_parar("");
    if (!pasos_hasta([] { return s_fase == G_PARADA; }, 20000)) return mal_g(d, n, TXT(NO_TERMINA_DE_GUARDAR));
    s_libres_prueba = 0;
    if (lim != 40u * GRAB_BYTES_S) return mal_g(d, n, TXT(CON_40_S_LIBRES_EL_LIMITE_ES), (unsigned long)lim);
    if (!avisa) return mal_g(d, n, TXT(CON_40_S_LIBRES_NO_AVISA), lv_label_get_text(s_g_aviso));
    // d) Al llegar al límite se para sola y guarda justo hasta ahí.
    s_limite_prueba = 40000;   // 1,25 s
    if (!grab_empezar(true)) return mal_g(d, n, TXT(NO_EMPIEZA), lv_label_get_text(s_g_aviso));
    uint32_t rid = s_rec_id;
    if (!pasos_hasta([] { return s_fase == G_PARADA; }, 20000)) return mal_g(d, n, TXT(NO_SE_PARA_SOLA_AL_LLEGAR_AL));
    s_limite_prueba = 0;
    GrabacionBd *g = buscar(rid);
    if (!g || g->estado != GRAB_LISTA) return mal_g(d, n, TXT(AL_LLEGAR_AL_LIMITE_NO_SE_GUARDA));
    if (g->bytes != 40000) return mal_g(d, n, TXT(AL_LLEGAR_AL_LIMITE_GUARDA_BYTES), (unsigned long)g->bytes);
    if (!comprobar_wav(rid, d, n)) return false;
    snprintf(d, n, TXT(CASI_LLENA_AVISA_Y_NO_GRABA_CON));
    return true;
}

// --- 6. Bloquear mientras graba ------------------------------------------------------------------------------------
static bool gp_bloquear(char *d, size_t n)
{
    if (!grab_empezar(true)) return mal_g(d, n, TXT(NO_EMPIEZA), lv_label_get_text(s_g_aviso));
    uint32_t rid = s_rec_id;
    if (!pasos_hasta([] { return s_fase == G_GRABANDO; }, 10000)) return mal_g(d, n, TXT(NO_LLEGA_A_GRABAR));
    pasos_durante(800);
    // (V8) Va con la clave pública de la bóveda (modo 2): no necesita la DEK para seguir.
    uint8_t cab[CONT_CAB];
    SsArchivo *a = ss_abrir(s_esc.ruta, SS_LEER);
    bool modo2 = a && ss_leer_en(a, 0, cab, CONT_CAB) == CONT_CAB && flujo_modo(cab) == FLUJO_MODO_PUBLICA;
    ss_cerrar(a);
    if (!modo2) return mal_g(d, n, TXT(NO_VA_CON_LA_CLAVE_PUBLICA));
    // Lo que hace el bloqueo (a mano o por tiempo) antes de borrar la DEK: esperar a que esté lista. (V8, 5.7) La
    // grabación NO se para.
    uint32_t t0 = millis();
    bool listo = false;
    while (!(listo = ui_grab_listo_para_bloquear()) && millis() - t0 < 20000) paso_prueba();
    if (!listo) return mal_g(d, n, TXT(EL_BLOQUEO_SE_QUEDA_ESPERANDO_A));
    if (!grabando() || !ui_grab_sigue_grabando()) return mal_g(d, n, TXT(AL_BLOQUEAR_SE_PARA_LA_GRABACION));
    // Con la bóveda «cerrada» (simulada: sin índice), sigue escribiendo en la tarjeta.
    struct Abierta {
        ~Abierta() { ui_auth_prueba_cerrada(false); }
    } abierta;
    ui_auth_prueba_cerrada(true);
    uint32_t antes = s_esc.escritos;
    if (!pasos_hasta([antes] { return s_esc.escritos >= antes + 2u * FLUJO_BLOQUE; }, 10000))
        return mal_g(d, n, TXT(CON_LA_BOVEDA_CERRADA_NO_SIGUE));
    grab_parar("");
    if (!pasos_hasta([] { return s_fase == G_PARADA; }, 15000)) return mal_g(d, n, TXT(NO_TERMINA_DE_GUARDAR));
    ui_auth_prueba_cerrada(false);
    // Sigue «grabando» en el índice: al volver a entrar se cierra entera (7.3), con la privada de la bóveda.
    GrabacionBd *g = buscar(rid);
    if (!g || g->estado != GRAB_GRABANDO) return mal_g(d, n, TXT(TRAS_EL_CORTE_NO_ESTA_COMO));
    s_rc_prueba = true;
    s_rc_t = 0;
    s_t_rc_mira = 0;
    t0 = millis();
    while (millis() - t0 < 20000) {
        paso_prueba();
        g = buscar(rid);
        if (!g || (g->estado == GRAB_LISTA && !s_rc_ticket && !ui_bd_ocupada())) break;
    }
    s_rc_prueba = false;
    g = buscar(rid);
    if (!g || g->estado != GRAB_LISTA || g->bytes < 16000 || g->recuperada) return mal_g(d, n, TXT(AL_BLOQUEAR_NO_SE_GUARDA_LO));
    if (!comprobar_wav(rid, d, n)) return false;
    if (!ui_bd_prueba_recargar(d, n)) return false;   // ¿y en la tarjeta?
    g = buscar(rid);
    if (!g || g->estado != GRAB_LISTA) return mal_g(d, n, TXT(TRAS_RELEER_LA_BASE_DE_DATOS_NO));
    char t[16];
    grab_tiempo(grab_ms(g->bytes), t, sizeof(t));
    snprintf(d, n, TXT(AL_BLOQUEAR_SIGUE_GRABANDO), t);
    return true;
}

// --- 7. Corte de luz mientras graba --------------------------------------------------------------------------------
static bool gp_corte(char *d, size_t n)
{
    if (!grab_empezar(true)) return mal_g(d, n, TXT(NO_EMPIEZA), lv_label_get_text(s_g_aviso));
    uint32_t rid = s_rec_id;
    char ruta[SS_RUTA_MAX];
    snprintf(ruta, sizeof(ruta), "%s", s_esc.ruta);
    if (!pasos_hasta([] { return s_fase == G_GRABANDO; }, 10000)) return mal_g(d, n, TXT(NO_LLEGA_A_GRABAR));
    if (!pasos_hasta([] { return s_esc.escritos >= 6u * FLUJO_BLOQUE; }, 15000))
        return mal_g(d, n, TXT(NO_ESCRIBE_EN_LA_MICROSD));
    // Se va la luz: no llega nada más a la tarjeta (ni el último bloque) y la lista sigue diciendo «grabando».
    // (Sin dar pasos mientras: la pantalla no debe enterarse, como si se hubiera apagado.)
    s_esc.cortar = true;
    mic_parar();
    uint32_t t0 = millis();
    // (V8: el escritor va por vueltas; si hay una en marcha, se espera a que acabe)
    while (s_ticket_esc && !cripto_terminado(s_ticket_esc) && millis() - t0 < 10000) vTaskDelay(pdMS_TO_TICKS(5));
    if (s_ticket_esc && !cripto_terminado(s_ticket_esc)) return mal_g(d, n, TXT(EL_ESCRITOR_NO_PARA));
    uint32_t escritos = s_esc.escritos;
    soltar_escritor();
    s_fase = G_PARADA;
    s_rec_id = 0;
    s_ticket_esc = 0;
    s_inicio_guardado = false;
    // Y un bloque a medio escribir al final, como si se cortara en mitad de una escritura.
    const size_t N_MEDIO = 3000;
    uint8_t *medio = (uint8_t *)mem_datos(N_MEDIO);   // PSRAM (antes, 3 KB fijos en la RAM interna)
    if (!medio) return mal_g(d, n, TXT(SIN_MEMORIA));
    for (size_t i = 0; i < N_MEDIO; i++) medio[i] = (uint8_t)(i * 37u + 11u);
    SsArchivo *a = ss_abrir(ruta, SS_MODIFICAR);
    bool ok = a && ss_escribir_en(a, ss_tam_abierto(a), medio, N_MEDIO);
    ss_cerrar(a);
    free(medio);
    if (!ok) return mal_g(d, n, TXT(NO_SE_PUDO_PREPARAR_EL_CORTE_EN));
    // Al volver: se lee otra vez la base de datos de la tarjeta.
    if (!ui_bd_prueba_recargar(d, n)) return false;
    GrabacionBd *g = buscar(rid);
    if (!g || g->estado != GRAB_GRABANDO) return mal_g(d, n, TXT(TRAS_EL_CORTE_NO_ESTA_COMO));
    s_rc_prueba = true;
    s_rc_t = 0;
    s_t_rc_mira = 0;
    t0 = millis();
    while (millis() - t0 < 20000) {
        paso_prueba();
        g = buscar(rid);
        if (!g || (g->estado == GRAB_LISTA && !s_rc_ticket && !ui_bd_ocupada())) break;
    }
    s_rc_prueba = false;
    g = buscar(rid);
    if (!g) return mal_g(d, n, TXT(LA_GRABACION_CORTADA_SE_BORRO_EN));
    if (g->estado != GRAB_LISTA) return mal_g(d, n, TXT(LA_GRABACION_CORTADA_NO_SE));
    if (!g->recuperada) return mal_g(d, n, TXT(NO_QUEDA_MARCADA_COMO_RECUPERADA));
    if (g->bytes != escritos)
        return mal_g(d, n, TXT(RECUPERA_BYTES_Y_HABIA_ENTEROS), (unsigned long)g->bytes, (unsigned long)escritos);
    if (!comprobar_wav(rid, d, n)) return false;
    if (!ui_bd_prueba_recargar(d, n)) return false;
    g = buscar(rid);
    if (!g || g->estado != GRAB_LISTA || !g->recuperada) return mal_g(d, n, TXT(LO_RECUPERADO_NO_SE_GUARDO_EN_LA));
    char t[16];
    grab_tiempo(grab_ms(g->bytes), t, sizeof(t));
    snprintf(d, n, TXT(SE_CERRO_CON_LO_GRABADO_BLOQUES), t,
             (unsigned long)(g->bytes / FLUJO_BLOQUE));
    return true;
}

// --- 8. Renombrar y borrar -----------------------------------------------------------------------------------------
static void dlg_elegir(int i)
{
    void (*a)() = (i >= 0 && i < 3) ? s_dlg_acc[i] : nullptr;
    dlg_cerrar();
    if (a) a();
}

static bool gp_renombrar_borrar(char *d, size_t n)
{
    uint32_t id = s_pr_id;
    GrabacionBd *g = buscar(id);
    if (!g) return mal_g(d, n, TXT(FALTA_LA_GRABACION_DE_LA_PRIMERA));
    s_v_id = id;
    ver_abrir_prueba();
    static const char NUEVO[] = NO_T("Reunión del año: ñandú, ¿sí?");
    poner_en_campo(s_v_campo, NUEVO);
    if (!nombre_cambiado()) return mal_g(d, n, TXT(NO_NOTA_QUE_EL_NOMBRE_HA));
    // Salir con el nombre cambiado: «¿Guardar o descartar cambios?»; «Descartar» deja el de antes.
    if (ver_puede_salir(P_UT_GRAB) || !s_dlg_abierto) return mal_g(d, n, TXT(SALE_SIN_PREGUNTAR_GUARDAR_O));
    dlg_elegir(1);
    g = buscar(id);
    if (!g || strcmp(lv_textarea_get_text(s_v_campo), g->nombre.c()) != 0)
        return mal_g(d, n, TXT(DESCARTAR_NO_DEJA_EL_NOMBRE_DE));
    // «Guardar» en la misma pregunta.
    poner_en_campo(s_v_campo, NUEVO);
    if (ver_puede_salir(P_UT_GRAB) || !s_dlg_abierto) return mal_g(d, n, TXT(LA_SEGUNDA_VEZ_SALE_SIN));
    dlg_elegir(0);
    if (!pasos_hasta([] { return !s_renombrando; }, 10000)) return mal_g(d, n, TXT(EL_NOMBRE_NO_TERMINA_DE));
    g = buscar(id);
    if (!g || strcmp(g->nombre.c(), NUEVO) != 0) return mal_g(d, n, TXT(GUARDAR_NO_CAMBIA_EL_NOMBRE));
    if (!ui_bd_prueba_recargar(d, n)) return false;
    g = buscar(id);
    if (!g || strcmp(g->nombre.c(), NUEVO) != 0) return mal_g(d, n, TXT(EL_NOMBRE_NUEVO_NO_LLEGO_A_LA));
    // Borrar (borrado seguro), con su pregunta.
    char ruta[SS_RUTA_MAX];
    ui_grab_ruta(g->fid, ruta, sizeof(ruta));
    s_v_id = id;
    borrar_cb(nullptr);
    if (!s_dlg_abierto || !strstr(lv_label_get_text(s_dlg_txt), "ceros")) return mal_g(d, n, TXT(BORRAR_NO_PREGUNTA_ANTES));
    dlg_elegir(0);
    if (!pasos_hasta([] { return !s_br_ticket && !s_br_guardando; }, 60000)) return mal_g(d, n, TXT(EL_BORRADO_NO_TERMINA));
    if (ss_existe(ruta)) return mal_g(d, n, TXT(EL_ARCHIVO_SIGUE_EN_LA_MICROSD));
    if (buscar(id)) return mal_g(d, n, TXT(SIGUE_EN_LA_LISTA));
    if (!ui_bd_prueba_recargar(d, n)) return false;
    if (buscar(id)) return mal_g(d, n, TXT(TRAS_RELEER_LA_BASE_DE_DATOS));
    s_pr_id = 0;
    snprintf(d, n, TXT(NOMBRE_CON_N_Y_TILDES_GUARDADO));
    return true;
}

// --- 9. Autodestrucción y coacción ---------------------------------------------------------------------------------
// Las grabaciones están DENTRO de la carpeta de la bóveda (la tuya: /carpeta_segura/grabaciones/). La
// autodestrucción borra esa carpeta entera y la coacción la aparta y la borra (auth.cpp): aquí se hace lo mismo con
// una copia en una carpeta de prueba.
static bool gp_destruir(char *d, size_t n)
{
    BaseDatos *bd = ui_bd_datos();
    const GrabacionBd *g = nullptr;
    for (const GrabacionBd &x : bd->grabaciones)
        if (x.estado == GRAB_LISTA) g = &x;
    if (!g) return mal_g(d, n, TXT(NO_QUEDA_NINGUNA_GRABACION_DE));
    char ruta[SS_RUTA_MAX];
    ui_grab_ruta(g->fid, ruta, sizeof(ruta));
    size_t lc = strlen(ui_bd_carpeta());
    if (strncmp(ruta, ui_bd_carpeta(), lc) != 0 || ruta[lc] != '/')
        return mal_g(d, n, TXT(LA_GRABACION_NO_ESTA_DENTRO_DE));
    size_t nl = 0;
    uint8_t *datos = ss_leer(ruta, &nl, 1024u * 1024u);
    if (!datos) return mal_g(d, n, TXT(NO_SE_PUEDE_LEER_LA_GRABACION));
    static const char DIR[] = DIR_PRUEBA_BOVEDA "/grab_destruir";
    static const char COPIA[] = DIR_PRUEBA_BOVEDA "/grab_destruir/grabaciones/0123456789abcdef.bvg";
    static const char APARTADA[] = DIR_PRUEBA_BOVEDA "/grab_destruir/borrando/grabaciones/0123456789abcdef.bvg";
    bool ok = true;
    for (int vez = 0; vez < 2 && ok; vez++) {
        ss_borrar_arbol(DIR);
        SsArchivo *a = ss_crear_carpeta(DIR_PRUEBA_BOVEDA "/grab_destruir/grabaciones") ? ss_abrir(COPIA, SS_CREAR) : nullptr;
        bool escrito = a && ss_escribir(a, datos, nl);
        if (!ss_cerrar(a) || !escrito) {
            ok = mal_g(d, n, TXT(NO_SE_PUDO_PREPARAR_LA_COPIA_DE));
            break;
        }
        if (vez == 0) {   // autodestrucción: la carpeta entera
            if (!ss_borrar_arbol(DIR) || ss_existe(COPIA) || ss_existe(DIR))
                ok = mal_g(d, n, TXT(AL_BORRAR_LA_CARPETA_DE_LA));
        } else {          // coacción: se aparta al momento y se borra después
            if (!ss_apartar(DIR, "borrando") || ss_existe(COPIA) || !ss_existe(APARTADA))
                ok = mal_g(d, n, TXT(AL_APARTAR_LA_CARPETA_DE_LA));
            else if (!ss_borrar_arbol(DIR_PRUEBA_BOVEDA "/grab_destruir/borrando") || ss_existe(APARTADA))
                ok = mal_g(d, n, TXT(AL_BORRAR_LO_APARTADO_QUEDA_LA));
        }
    }
    free(datos);
    ss_borrar_arbol(DIR);
    if (ok && ss_existe(DIR)) ok = mal_g(d, n, TXT(NO_SE_PUDO_BORRAR_LA_CARPETA_DE));
    if (ok) snprintf(d, n, TXT(ESTAN_DENTRO_DE_LA_CARPETA_DE_LA));
    return ok;
}

// --- 10. Micrófonos: cada pareja por separado (v0.7.10) ----------------------------------------------------------
static uint8_t *s_pr_buf = nullptr;   // anillo de las últimas pruebas (PSRAM; a cero al terminar)
#define PR_ANILLO (64u * 1024u)

static int dbfs(double rms) { return rms >= 1.0 ? (int)lround(20.0 * log10(rms / 32768.0)) : -96; }

// Lo que llega por un canal: ¿algo distinto de cero?, ruido (dBFS, sin la continua) y saltos imposibles para un
// micrófono (más de 8192 de una muestra a la siguiente: bits que se pisan).
struct Canal {
    bool vivo;
    int db;
    uint32_t saltos;
};

static void medir_canal(const int16_t *est, uint32_t tramas, int c, Canal *r)
{
    double suma = 0, suma2 = 0;
    uint32_t saltos = 0, no_cero = 0;
    for (uint32_t i = 0; i < tramas; i++) {
        int32_t x = est[2 * i + c];
        if (x) no_cero++;
        suma += x;
        suma2 += (double)x * x;
        if (i && abs(x - (int32_t)est[2 * (i - 1) + c]) > 8192) saltos++;
    }
    double media = tramas ? suma / tramas : 0, var = tramas ? suma2 / tramas - media * media : 0;
    r->vivo = no_cero > tramas / 100u;
    r->db = dbfs(var > 0 ? sqrt(var) : 0);
    r->saltos = saltos;
}

// 0,6 s de la pareja 'ruta' (sin los primeros 0,15 s, mientras arranca). false si no empieza.
static bool pareja_medida(uint8_t ruta, Canal *l, Canal *r)
{
    Anillo a;
    if (!anillo_preparar(&a, s_pr_buf, PR_ANILLO)) return false;
    if (!mic_empezar_crudo(&a, GRAB_SENS_DEF, ruta)) return false;
    pasos_durante(150);
    anillo_sacar(&a, s_pr_buf + PR_ANILLO / 2, anillo_lleno(&a));   // (lo del arranque, fuera; cabe de sobra)
    pasos_durante(600);
    mic_parar();
    uint32_t bytes = anillo_lleno(&a) & ~3u;
    if (bytes > PR_ANILLO / 2) bytes = PR_ANILLO / 2;
    int16_t *est = (int16_t *)(s_pr_buf + PR_ANILLO / 2);
    anillo_sacar(&a, est, bytes);
    medir_canal(est, bytes / 4, 0, l);
    medir_canal(est, bytes / 4, 1, r);
    return bytes >= 16000u;   // (al menos 0,25 s)
}

// --- 10 b. Registros del ES7210 (v0.7.10; desde la v0.7.11, con el driver de Espressif) ---------------------------
// Desde la v0.7.11 todo se ESCRIBE ENTERO, sin leer antes: lo que importa es que el chip confirme (ACK) cada escritura.
// Además se mira si se puede leer (la identificación, 0x3D y 0x3E, es siempre 72 10): sin los relojes del I2S, con
// ellos y con un STOP en medio (en la v0.7.10 daba «60 00»). Si se puede, lo leído tiene que ser lo escrito: la
// ganancia de cada entrada con cada pareja (bit 4: entrada elegida; bits 3..0: ganancia) y, solo para verlo, el 0x12
// (la otra salida en alta impedancia; si no se queda, se graba igual, con las dos salidas). Si no se puede leer, pasa
// igual: la ganancia es la escrita. Enseña siempre lo leído y lo escrito.
static void hex_lista(const int16_t *v, size_t k, char *t, size_t nt)
{
    size_t p = 0;
    t[0] = 0;
    for (size_t i = 0; i < k && p + 4 <= nt; i++) {
        if (v[i] < 0 || v[i] > 255) snprintf(t + p, nt - p, i ? " --" : "--");
        else snprintf(t + p, nt - p, i ? " %02X" : "%02X", (unsigned)v[i]);
        p = strlen(t);
    }
}

static void hex_lista8(const uint8_t *v, size_t k, char *t, size_t nt)
{
    int16_t w[4];
    for (size_t i = 0; i < k && i < 4; i++) w[i] = v[i];
    hex_lista(w, k < 4 ? k : 4, t, nt);
}

static bool gp_registros(char *d, size_t n)
{
    if (!mic_presente()) return mal_g(d, n, TXT(EL_MICROFONO_ES7210_NO_RESPONDE_2));
    s_pr_buf = (uint8_t *)mem_datos(PR_ANILLO);
    if (!s_pr_buf) return mal_g(d, n, TXT(NO_HAY_PSRAM_PARA_LA_PRUEBA));
    Es7210Lectura l[MIC_RUTA_N];
    const char *falla = nullptr;
    uint8_t r_falla = 0;
    for (uint8_t r = 0; r < MIC_RUTA_N && !falla; r++) {
        Anillo a;
        if (!anillo_preparar(&a, s_pr_buf, PR_ANILLO) || !mic_empezar_crudo(&a, GRAB_SENS_DEF, r)) {
            falla = audio_error()[0] ? audio_error() : TXT(NO_EMPIEZA_2);
            r_falla = r;
            break;
        }
        pasos_durante(30);
        mic_parar();
        mic_lectura(&l[r]);
    }
    memset(s_pr_buf, 0, PR_ANILLO);   // (lo poco que entró era sonido de verdad: a cero)
    free(s_pr_buf);
    s_pr_buf = nullptr;
    if (falla) return mal_g(d, n, TXT(CON_LA_PAREJA_EL_MICROFONO_NO), grab_ruta_texto(r_falla), falla);
    char is[8], ic[8], ip[8];
    hex_lista(l[0].id_sin, 2, is, sizeof(is));
    hex_lista(l[0].id_con, 2, ic, sizeof(ic));
    hex_lista(l[0].id_stop, 2, ip, sizeof(ip));
    unsigned esc = 0, sin_ack = 0;
    for (uint8_t r = 0; r < MIC_RUTA_N; r++) {
        esc += l[r].escrituras;
        sin_ack += l[r].sin_ack;
    }
    if (sin_ack) return mal_g(d, n, TXT(EL_CHIP_NO_CONFIRMO_DE), sin_ack, esc, is, ic, ip);
    char ge[16];
    hex_lista8(l[0].ganancia_esc, 4, ge, sizeof(ge));
    if (l[0].forma == 0) {
        snprintf(d, n, TXT(NO_SE_LEE_ID_CON_RELOJ_CON_STOP), is, ic, ip, esc, ge, (unsigned)l[0].reg12);
        return true;
    }
    // Se puede leer: con cada pareja (de la forma que funcione), la ganancia leída tiene que ser la escrita.
    unsigned vistas = 0;
    bool se_queda = true;
    for (uint8_t r = 0; r < MIC_RUTA_N; r++) {
        if (!l[r].forma) continue;   // (si con esta pareja no se pudo leer, no se compara)
        vistas++;
        for (uint8_t i = 0; i < 4; i++)
            if (l[r].ganancia[i] != l[r].ganancia_esc[i]) {
                char gl[16], gw[16];
                hex_lista(l[r].ganancia, 4, gl, sizeof(gl));
                hex_lista8(l[r].ganancia_esc, 4, gw, sizeof(gw));
                return mal_g(d, n, TXT(PAREJA_GANANCIA_LEIDA_ESCRITA_ID),
                             grab_ruta_texto(r), gl, gw, is, ic, ip);
            }
        if (l[r].reg12_leido != l[r].reg12) se_queda = false;
    }
    snprintf(d, n, TXT(SE_LEE_ID_GANANCIA_BIEN_EN),
             l[0].forma == 1 ? TXT(CON_RELOJ) : TXT(CON_STOP), is, ic, ip, ge, vistas, se_queda ? TXT(BIEN) : TXT(NO_SE_QUEDA), esc);
    return true;
}

// --- 10 c. Baja y Alta (v0.7.11, «Baja/Media/Alta funcionando de verdad») ------------------------------------------
// El ruido de la sala con Baja y con Alta, dos veces cada una y alternando (por si cambia el ruido): con Alta tiene
// que llegar al menos 6 dB más fuerte (las ganancias son 12 y 33 dB: unos 21 dB más). Si no, la ganancia no se aplica.
// dB de cada ganancia del ES7210: 3 dB por paso hasta 11 (33 dB); 12 = 34,5, 13 = 36 y 14 = 37,5 (sin el medio dB).
static int gan_db(uint8_t g) { return g <= 11 ? 3 * g : (g == 12 ? 34 : g == 13 ? 36 : 37); }

// 0,5 s con la sensibilidad 'sens' (sin los primeros 0,2 s y sin filtros de zumbido): nivel en dBFS.
static bool nivel_medido(uint8_t sens, int *db)
{
    Anillo a;
    if (!anillo_preparar(&a, s_pr_buf, PR_ANILLO)) return false;
    const uint16_t sin_zum[ZUM_MAX] = {0, 0};
    mic_poner_ruta(ajustes_micro());
    mic_poner_zumbido(sin_zum);
    if (!mic_empezar(&a, sens, false, 0)) return false;
    pasos_durante(200);
    anillo_sacar(&a, s_pr_buf + PR_ANILLO / 2, anillo_lleno(&a));   // (lo del arranque, fuera; cabe de sobra)
    pasos_durante(500);
    mic_parar();
    uint32_t bytes = anillo_lleno(&a) & ~1u;
    if (bytes > PR_ANILLO / 2) bytes = PR_ANILLO / 2;
    int16_t *m = (int16_t *)(s_pr_buf + PR_ANILLO / 2);
    anillo_sacar(&a, m, bytes);
    double suma2 = 0;
    for (uint32_t i = 0; i < bytes / 2; i++) suma2 += (double)m[i] * m[i];
    *db = dbfs(bytes >= 2 ? sqrt(suma2 / (bytes / 2)) : 0);
    return bytes >= 8000u;   // (al menos 0,25 s)
}

static bool gp_ganancia(char *d, size_t n)
{
    if (!mic_presente()) return mal_g(d, n, TXT(EL_MICROFONO_ES7210_NO_RESPONDE_2));
    s_pr_buf = (uint8_t *)mem_datos(PR_ANILLO);
    if (!s_pr_buf) return mal_g(d, n, TXT(NO_HAY_PSRAM_PARA_LA_PRUEBA));
    const uint8_t BAJA = 0, ALTA = GRAB_SENS_N - 1;
    int b1 = 0, a1 = 0, b2 = 0, a2 = 0;
    bool ok = nivel_medido(BAJA, &b1) && nivel_medido(ALTA, &a1) && nivel_medido(BAJA, &b2) && nivel_medido(ALTA, &a2);
    memset(s_pr_buf, 0, PR_ANILLO);   // era sonido de verdad: a cero (7.5)
    free(s_pr_buf);
    s_pr_buf = nullptr;
    if (!ok) return mal_g(d, n, TXT(EL_MICROFONO_NO_EMPIEZA_O_NO), audio_error());
    int dif = (a1 + a2 - b1 - b2) / 2, gb = gan_db(grab_ganancia(BAJA)), ga = gan_db(grab_ganancia(ALTA));
    if (dif < 6)
        return mal_g(d, n, TXT(CON_ALTA_LLEGA_SOLO_DB_MAS_QUE), dif, b1, b2, a1, a2, gb, ga);
    snprintf(d, n, TXT(BAJA_DBFS_ALTA_DBFS_ALTA_LLEGA), b1, b2, a1, a2,
             dif, gb, ga);
    return true;
}

// --- 10 d. Zumbido (v0.7.11; el usuario, 2026-12-12: «quitar el zumbido si se puede») ----------------------------------
// 2 s del silencio de la sala con Alta (con ella se oía), sin filtros de muesca. Los tonos fijos que sobresalen 12 dB
// o más en las dos mitades (como mucho 2) se guardan en la NVS y la Grabadora los quita desde la siguiente grabación.
// Antes de guardarlos, se graba 1 s con los filtros y se comprueba que ya no sobresalen. Sin tonos fijos, se borran
// los que hubiera guardados. Si se habla durante la prueba, puede no encontrarlos (la voz cambia; un zumbido, no).
#define ZUM_GRAB_MS 2000u

// Graba 'ms' (sin los primeros 0,2 s) con Alta y los filtros 'zum' en 'm' (hasta 'max' muestras; '*k' = cuántas).
static bool grabar_silencio(uint32_t ms, const uint16_t zum[ZUM_MAX], int16_t *m, size_t max, size_t *k)
{
    Anillo a;
    *k = 0;
    if (!anillo_preparar(&a, s_pr_buf, PR_ANILLO)) return false;
    mic_poner_ruta(ajustes_micro());
    mic_poner_zumbido(zum);
    if (!mic_empezar(&a, GRAB_SENS_N - 1, false, 0)) return false;
    pasos_durante(200);
    anillo_sacar(&a, m, anillo_lleno(&a));   // lo del arranque, fuera (0,2 s caben en 'm' de sobra)
    size_t hecho = 0;
    uint32_t t0 = millis();
    bool seguir = true;
    while (seguir) {
        seguir = millis() - t0 < ms;
        if (!seguir) mic_parar();   // (lo último que quedó en el anillo se saca abajo)
        else paso_prueba();
        uint32_t hay = anillo_lleno(&a) & ~1u, cabe = (uint32_t)((max - hecho) * 2u);
        if (hay > cabe) hay = cabe;
        anillo_sacar(&a, m + hecho, hay);
        hecho += hay / 2u;
    }
    *k = hecho;
    return !mic_activo();
}

static bool gp_zumbido(char *d, size_t n)
{
    if (!mic_presente()) return mal_g(d, n, TXT(EL_MICROFONO_ES7210_NO_RESPONDE_2));
    const size_t MAXM = (size_t)GRAB_HZ * ZUM_GRAB_MS / 1000u;   // 32 000 muestras (64 KB)
    s_pr_buf = (uint8_t *)mem_datos(PR_ANILLO);
    int16_t *m = (int16_t *)mem_datos(MAXM * 2u);
    void *trabajo = mem_datos(zum_trabajo_bytes());
    float *esp = (float *)mem_datos(3u * ZUM_BINS * sizeof(float));
    auto soltar = [&]() {   // era sonido de verdad: a cero (7.5)
        if (s_pr_buf) memset(s_pr_buf, 0, PR_ANILLO);
        if (m) memset(m, 0, MAXM * 2u);
        free(s_pr_buf);
        free(m);
        free(trabajo);
        free(esp);
        s_pr_buf = nullptr;
    };
    if (!s_pr_buf || !m || !trabajo || !esp) {
        soltar();
        return mal_g(d, n, TXT(NO_HAY_PSRAM_PARA_LA_PRUEBA));
    }
    float *da = esp, *db2 = esp + ZUM_BINS, *dc = esp + 2u * ZUM_BINS;
    const uint16_t ninguno[ZUM_MAX] = {0, 0};
    size_t k = 0;
    ZumTono t[3];
    size_t nt = 0;
    bool ok = grabar_silencio(ZUM_GRAB_MS, ninguno, m, MAXM, &k) && k >= MAXM * 9u / 10u &&
              zum_espectro(m, k / 2u, da, trabajo) && zum_espectro(m + k / 2u, k - k / 2u, db2, trabajo);
    if (ok) nt = zum_buscar(da, db2, 3.0f, t, 3);   // (también los flojos: para decir cuál es el que más sobresale)
    if (!ok) {
        soltar();
        return mal_g(d, n, TXT(NO_SE_PUDO_GRABAR_EL_SILENCIO), (unsigned)k, audio_error());
    }
    uint16_t hz[ZUM_MAX] = {0, 0};
    size_t nq = 0;
    while (nq < nt && nq < ZUM_MAX && t[nq].db >= ZUM_UMBRAL_DB) {   // (t va del que más sobresale al que menos)
        hz[nq] = (uint16_t)lroundf(t[nq].hz);
        nq++;
    }
    if (!nq) {
        bool g = ajustes_set_zumbido(hz);   // (sin tonos: fuera los que hubiera guardados)
        soltar();
        if (!g) return mal_g(d, n, TXT(NO_SE_PUDO_GUARDAR_EN_LA_NVS));
        if (nt)
            snprintf(d, n, TXT(SIN_TONOS_FIJOS_EL_QUE_MAS_HZ_DB),
                     (int)lroundf(t[0].hz), (int)lroundf(t[0].db), (int)ZUM_UMBRAL_DB);
        else snprintf(d, n, TXT(SIN_TONOS_FIJOS_NO_HACE_FALTA));
        return true;
    }
    // Con los filtros puestos: ¿ya no sobresalen?
    size_t k2 = 0;
    ok = grabar_silencio(1000, hz, m, MAXM, &k2) && k2 >= GRAB_HZ * 9u / 10u && zum_espectro(m, k2, dc, trabajo);
    int antes[ZUM_MAX] = {0, 0}, despues[ZUM_MAX] = {0, 0};
    bool quita = ok;
    for (size_t i = 0; i < nq; i++) {
        antes[i] = (int)lroundf(t[i].db);
        despues[i] = ok ? (int)lroundf(zum_sobresale_hz(dc, (float)hz[i])) : 0;
        if (despues[i] >= 6) quita = false;
    }
    char txt[ZUM_MAX][32];
    for (size_t i = 0; i < ZUM_MAX; i++) {
        txt[i][0] = 0;
        if (i < nq) snprintf(txt[i], sizeof(txt[i]), NO_T("%u Hz +%d→+%d dB"), (unsigned)hz[i], antes[i], despues[i]);
    }
    if (!ok) {
        soltar();
        return mal_g(d, n, TXT(NO_SE_PUDO_GRABAR_CON_EL_FILTRO), txt[0], nq > 1 ? ", " : "", txt[1], audio_error());
    }
    if (!quita) {   // no se guarda: un filtro que no lo quita no sirve
        soltar();
        return mal_g(d, n, TXT(TONO_FIJO_EL_FILTRO_NO_LO_QUITA), txt[0], nq > 1 ? ", " : "", txt[1]);
    }
    bool g = ajustes_set_zumbido(hz);
    soltar();
    if (!g) return mal_g(d, n, TXT(NO_SE_PUDO_GUARDAR_EN_LA_NVS));
    if (nq > 1) snprintf(d, n, TXT(N_2_TONOS_FIJOS_CON_EL_FILTRO), txt[0], txt[1]);
    else snprintf(d, n, TXT(N_1_TONO_FIJO_CON_EL_FILTRO), txt[0]);
    return true;
}

static bool gp_micros(char *d, size_t n)
{
    if (!mic_presente()) return mal_g(d, n, TXT(EL_MICROFONO_ES7210_NO_RESPONDE_2));
    s_pr_buf = (uint8_t *)mem_datos(PR_ANILLO);
    if (!s_pr_buf) return mal_g(d, n, TXT(NO_HAY_PSRAM_PARA_LA_PRUEBA));
    Canal c[MIC_RUTA_N][2];
    bool ok[MIC_RUTA_N];
    const char *por_que[MIC_RUTA_N];   // (el de cada pareja: audio_error() solo guarda el último)
    for (uint8_t r = 0; r < MIC_RUTA_N; r++) {
        ok[r] = pareja_medida(r, &c[r][0], &c[r][1]);
        por_que[r] = audio_error()[0] ? audio_error() : TXT(LLEGO_MENOS_DE_0_25_S_DE_SONIDO);
    }
    memset(s_pr_buf, 0, PR_ANILLO);   // era sonido de verdad: a cero (7.5)
    free(s_pr_buf);
    s_pr_buf = nullptr;
    for (uint8_t r = 0; r < MIC_RUTA_N; r++)
        if (!ok[r]) return mal_g(d, n, TXT(LA_PAREJA_NO_EMPIEZA_O_NO_LLEGA), grab_ruta_texto(r), por_que[r]);
    // Elige: la que estaba, si por ella llega algo; si no, la otra. (Sin hablar no se sabe cuál oye mejor.)
    bool vivo12 = c[0][0].vivo || c[0][1].vivo, vivo34 = c[1][0].vivo || c[1][1].vivo;
    uint8_t antes = ajustes_micro(), elegida = antes;
    if (antes == MIC_RUTA_12 && !vivo12 && vivo34) elegida = MIC_RUTA_34;
    if (antes == MIC_RUTA_34 && !vivo34 && vivo12) elegida = MIC_RUTA_12;
    if (elegida != antes) ajustes_set_micro(elegida);
    char t[MIC_RUTA_N][40];
    for (uint8_t r = 0; r < MIC_RUTA_N; r++) {
        const Canal &x = c[r][0], &y = c[r][1];
        if (!x.vivo && !y.vivo) snprintf(t[r], sizeof(t[r]), TXT(MUDOS), grab_ruta_texto(r));
        else if (x.saltos + y.saltos)
            snprintf(t[r], sizeof(t[r]), TXT(DB_SALTOS), grab_ruta_texto(r), x.vivo ? x.db : -96,
                     y.vivo ? y.db : -96, (unsigned long)(x.saltos + y.saltos));
        else snprintf(t[r], sizeof(t[r]), NO_T("%s: %d/%d dB"), grab_ruta_texto(r), x.vivo ? x.db : -96, y.vivo ? y.db : -96);
    }
    if (!vivo12 && !vivo34) return mal_g(d, n, TXT(NO_LLEGA_NADA_POR_NINGUNA_PAREJA), t[0], t[1]);
    snprintf(d, n, TXT(SE_USA_LA), t[0], t[1], t[2], grab_ruta_texto(elegida));
    return true;
}

// --- 11. Micrófono de verdad ---------------------------------------------------------------------------------------
// 'carga': como al grabar de verdad pero más: la pantalla se redibuja entera cada 100 ms y se escriben en la microSD
// bloques de 8 KB cada 250 ms (de relleno, en la carpeta de prueba). Dura 'ms'.
static bool mic_medido(uint32_t ms, bool carga, uint32_t *bps, size_t *antes, size_t *durante, size_t *despues,
                       uint16_t *pico, AudioCalidad *cal, bool *sd_ok)
{
    Anillo a;
    if (!anillo_preparar(&a, s_pr_buf, PR_ANILLO)) return false;
    char ruta[SS_RUTA_MAX];
    snprintf(ruta, sizeof(ruta), "%s/carga_prueba.bin", ui_bd_carpeta());
    SsArchivo *f = nullptr;
    uint8_t *relleno = (uint8_t *)mem_datos(FLUJO_BLOQUE_CIF);   // (también de cubo para vaciar el anillo)
    *sd_ok = true;
    if (!relleno) return false;
    if (carga) {
        f = ss_abrir(ruta, SS_CREAR);
        if (!f) *sd_ok = false;
        for (uint32_t i = 0; i < FLUJO_BLOQUE_CIF; i++) relleno[i] = (uint8_t)(i * 7u + 3u);
    }
    *antes = ram_interna();
    mic_poner_ruta(ajustes_micro());
    uint16_t zum[ZUM_MAX];
    ajustes_zumbido(zum);   // (como al grabar de verdad)
    mic_poner_zumbido(zum);
    if (!mic_empezar(&a, GRAB_SENS_DEF, false, 0)) {
        ss_cerrar(f);
        free(relleno);
        if (carga) ss_borrar(ruta);
        return false;
    }
    uint8_t *tira = (uint8_t *)mem_datos(1024);   // PSRAM (antes, 1 KB fijo en la RAM interna)
    uint32_t t0 = millis(), b1 = 0, t1 = 0, t_sd = 0;
    *durante = *antes;
    mic_tomar_pico();
    s_carga = carga;
    while (millis() - t0 < ms) {
        if (tira)
            while (anillo_sacar(&a, tira, 1024) > 0) {
            }
        uint32_t t = millis() - t0;
        if (!t1 && t >= 300) {
            t1 = millis();
            b1 = audio_bytes();
            *durante = ram_interna();
        }
        if (f && millis() - t_sd >= 250) {
            t_sd = millis();
            if (!ss_escribir(f, relleno, FLUJO_BLOQUE_CIF) || !ss_sincronizar(f)) *sd_ok = false;
        }
        carga_pantalla();
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    s_carga = false;
    uint32_t b2 = audio_bytes(), t2 = millis();
    *pico = mic_tomar_pico();
    mic_parar();
    audio_calidad(cal);
    if (tira) {
        while (anillo_sacar(&a, tira, 1024) > 0) {
        }
        memset(tira, 0, 1024);
        free(tira);
    }
    memset(s_pr_buf, 0, PR_ANILLO);   // era sonido de verdad: a cero (7.5)
    if (f && !ss_cerrar(f)) *sd_ok = false;
    free(relleno);
    if (carga) ss_borrar(ruta);
    *despues = ram_interna();
    *bps = (t2 > t1) ? (uint32_t)((uint64_t)(b2 - b1) * 1000u / (t2 - t1)) : 0;
    return !mic_activo();
}

static bool gp_microfono(char *d, size_t n)
{
    if (!mic_presente()) return mal_g(d, n, TXT(EL_MICROFONO_ES7210_NO_RESPONDE_2));
    s_pr_buf = (uint8_t *)mem_datos(PR_ANILLO);
    if (!s_pr_buf) return mal_g(d, n, TXT(NO_HAY_PSRAM_PARA_LA_PRUEBA));
    uint32_t v1 = 0, v2 = 0;
    size_t a1, u1, d1, a2, u2, d2;
    uint16_t p1 = 0, p2 = 0;
    AudioCalidad c1 = {}, c2 = {};
    bool sd1 = true, sd2 = true;
    // 1.ª vez: 3 s con carga (pantalla entera y microSD); 2.ª: 1 s sin carga, para ver que la RAM interna vuelve.
    bool ok1 = mic_medido(3000, true, &v1, &a1, &u1, &d1, &p1, &c1, &sd1);
    bool ok2 = ok1 && mic_medido(1000, false, &v2, &a2, &u2, &d2, &p2, &c2, &sd2);
    free(s_pr_buf);
    s_pr_buf = nullptr;
    if (!ok1) return mal_g(d, n, TXT(EL_MICROFONO_NO_EMPIEZA_O_NO_2), audio_error());
    if (!ok2) return mal_g(d, n, TXT(LA_SEGUNDA_VEZ_EL_MICROFONO), audio_error());
    if (!sd1) return mal_g(d, n, TXT(NO_SE_PUDO_ESCRIBIR_EN_LA));
    if (c1.cortes) return mal_g(d, n, TXT(CON_LA_PANTALLA_Y_LA_MICROSD),
                                (unsigned long)c1.cortes);
    if (c2.cortes) return mal_g(d, n, TXT(SE_PERDIERON_TROZOS_DE_SONIDO), (unsigned long)c2.cortes);
    if (v1 < GRAB_BYTES_S * 98u / 100u || v1 > GRAB_BYTES_S * 102u / 100u)
        return mal_g(d, n, TXT(LLEGAN_BYTES_POR_SEGUNDO_EN_VEZ), (unsigned long)v1);
    long usa = (long)a2 - (long)u2, fija = (long)a1 - (long)d1, fuga = (long)a2 - (long)d2;
    if (usa > 7168) return mal_g(d, n, TXT(MIENTRAS_GRABA_USA_B_DE_RAM), usa);
    if (fija > 1024) return mal_g(d, n, TXT(TRAS_GRABAR_LA_PRIMERA_VEZ), fija);
    if (fuga > 128) return mal_g(d, n, TXT(CADA_VEZ_QUE_GRABA_SE_QUEDA_B_DE), fuga);
    uint16_t p = p1 > p2 ? p1 : p2;
    int db = p > 0 ? (int)lroundf(20.0f * log10f((float)p / 32768.0f)) : -96;
    uint32_t sat_mil = c1.muestras ? (uint32_t)((uint64_t)c1.saturadas * 1000u / c1.muestras) : 0;
    // (Corto: el registro guarda 160 bytes de detalle; en la v0.7.9 se perdía el final.)
    snprintf(d, n, TXT(B_S_0_CORTES_CON_CARGA_RAM),
             (unsigned long)v1, usa, (unsigned long)audio_pila_min(), db, (unsigned long)sat_mil,
             grab_ruta_texto(mic_ruta()));
    return true;
}

// --- 12. Altavoz de verdad (la voz de la Grabadora) ----------------------------------------------------------------
// 0,5 s de un tono suave de 440 Hz a volumen bajo: por el anillo (como al escuchar por trozos) o desde una copia
// en la PSRAM (como al escuchar normalmente). Cuenta los cortes hasta el último trozo (v0.7.10).
static bool voz_medida(bool copia, size_t *antes, size_t *durante, size_t *despues, uint32_t *ms, AudioCalidad *cal)
{
    const uint32_t MUESTRAS = 8000;
    int16_t *tono = (int16_t *)(s_pr_buf + PR_ANILLO / 2);   // 16 KB, en la segunda mitad del búfer de la prueba
    for (uint32_t i = 0; i < MUESTRAS; i++)
        tono[i] = (int16_t)(6000.0f * sinf(2.0f * 3.14159265f * 440.0f * (float)i / (float)GRAB_HZ));
    Anillo a;
    CopiaAudio c;
    if (copia) {
        if (!copia_preparar(&c, (uint8_t *)tono, MUESTRAS * 2)) return false;
        for (uint32_t b = 0; b < c.bloques; b++) copia_marcar(&c, b);
    } else {
        if (!anillo_preparar(&a, s_pr_buf, PR_ANILLO / 2)) return false;
        anillo_meter(&a, tono, MUESTRAS * 2);
    }
    *antes = ram_interna();
    if (copia ? !voz_empezar_copia(&c, 0, 3, 256) : !voz_empezar(&a, 3)) return false;
    uint32_t t0 = millis();
    vTaskDelay(pdMS_TO_TICKS(150));
    *durante = ram_interna();
    if (!copia) voz_fin_datos();   // (lo que queda en el anillo sigue contando: v0.7.10)
    s_carga = true;   // con la pantalla redibujándose entera
    while (!voz_terminada() && millis() - t0 < 3000) {
        carga_pantalla();
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    s_carga = false;
    *ms = millis() - t0;
    bool fin = voz_terminada();
    voz_parar();
    audio_calidad(cal);
    memset(s_pr_buf, 0, PR_ANILLO);
    *despues = ram_interna();
    return fin && !voz_activa();
}

static bool gp_altavoz(char *d, size_t n)
{
    s_pr_buf = (uint8_t *)mem_datos(PR_ANILLO);
    if (!s_pr_buf) return mal_g(d, n, TXT(NO_HAY_PSRAM_PARA_LA_PRUEBA));
    size_t a1, u1, d1, a2, u2, d2;
    uint32_t m1 = 0, m2 = 0;
    AudioCalidad c1 = {}, c2 = {};
    bool ok1 = voz_medida(false, &a1, &u1, &d1, &m1, &c1);
    bool ok2 = ok1 && voz_medida(true, &a2, &u2, &d2, &m2, &c2);
    free(s_pr_buf);
    s_pr_buf = nullptr;
    if (!ok1) return mal_g(d, n, TXT(EL_ALTAVOZ_NO_SUENA_O_NO_TERMINA), audio_error());
    if (!ok2) return mal_g(d, n, TXT(DESDE_LA_COPIA_EL_ALTAVOZ_FALLA), audio_error());
    long usa = (long)a2 - (long)u2, fija = (long)a1 - (long)d1, fuga = (long)a2 - (long)d2;
    if (usa > 7168) return mal_g(d, n, TXT(MIENTRAS_SUENA_USA_B_DE_RAM), usa);
    if (fija > 1024) return mal_g(d, n, TXT(TRAS_SONAR_LA_PRIMERA_VEZ_FALTAN), fija);
    if (fuga > 128) return mal_g(d, n, TXT(CADA_VEZ_QUE_SUENA_SE_QUEDA_B_DE), fuga);
    if (m1 < 400 || m1 > 2000 || m2 < 400 || m2 > 2000)
        return mal_g(d, n, TXT(N_0_5_S_DE_SONIDO_TARDAN_MS_ANILLO), (unsigned long)m1,
                     (unsigned long)m2);
    if (c1.cortes + c1.vacios) return mal_g(d, n, TXT(POR_EL_ANILLO_EL_SONIDO_SE_CORTO),
                                            (unsigned long)(c1.cortes + c1.vacios));
    if (c2.cortes + c2.vacios) return mal_g(d, n, TXT(DESDE_LA_COPIA_EL_SONIDO_SE),
                                            (unsigned long)(c2.cortes + c2.vacios));
    snprintf(d, n, TXT(N_0_5_S_ENTEROS_EN_MS_ANILLO_Y_MS), (unsigned long)m1, (unsigned long)m2, usa);
    return true;
}

static bool gp_devolver(char *d, size_t n)
{
    if (s_apartado_grab) {
        restaurar_grab();
        s_apartado_grab = false;
    }
    bool ok = ui_bd_prueba_devolver(d, n);
    ss_borrar_arbol(DIR_PRUEBA_BOVEDA "/grab_destruir");
    pintar_lista();
    return ok;
}

const Prueba PRUEBAS_GRAB_EQUIPO[] = {
    {TX_APARTAR_TUS_DATOS_Y_PREPARAR_LA, PR_CRITICA, gp_preparar},
    {TX_GRABAR_1_5_S_DE_AUDIO_FALSO, 0, en_prueba_g<gp_grabar>},
    {TX_ESCUCHAR_ENTERA_SIN_CORTES_PAUSA, 0, en_prueba_g<gp_escuchar>},
    {TX_ESCUCHAR_SIN_COPIA_POR_TROZOS_DE, 0, en_prueba_g<gp_escuchar_flujo>},
    {TX_ESCUCHAR_8_S_EMPIEZA_ENSEGUIDA, 0, en_prueba_g<gp_escuchar_larga>},
    {TX_ESCUCHAR_MAS_DE_2_MIN_LEYENDO, 0, en_prueba_g<gp_escuchar_muy_larga>},
    {TX_GRABACION_RAPIDA_PRUEBA, 0, en_prueba_g<gp_rapida>},
    {TX_LUZ_AL_GRABAR_PRUEBA, 0, en_prueba_g<gp_luz>},
    {TX_LA_COPIA_DESCIFRADA_A_CERO_AL, 0, en_prueba_g<gp_copia_cero>},
    {TX_EL_WAV_DE_LA_WEB_CABECERA_Y_CADA, 0, en_prueba_g<gp_wav>},
    {TX_TECLA_DEL_MICROFONO_EMPIEZA_Y, 0, en_prueba_g<gp_tecla>},
    {TX_ATAJO_P_NOMBRE, 0, en_prueba_g<gp_atajo>},
    {TX_POCO_ESPACIO_EN_LA_MICROSD_Y, 0, en_prueba_g<gp_espacio>},
    {TX_BLOQUEAR_MIENTRAS_GRABA_SE, 0, en_prueba_g<gp_bloquear>},
    {TX_CORTE_DE_LUZ_MIENTRAS_GRABA_SE, 0, en_prueba_g<gp_corte>},
    {TX_RENOMBRAR_Y_BORRAR_BORRADO, 0, en_prueba_g<gp_renombrar_borrar>},
    {TX_AUTODESTRUCCION_Y_COACCION_LAS, 0, en_prueba_g<gp_destruir>},
    {TX_MICROFONO_REGISTROS_DEL_ES7210, 0, en_prueba_g<gp_registros>},
    {TX_MICROFONOS_CADA_PAREJA_POR, 0, en_prueba_g<gp_micros>},
    {TX_MICROFONO_BAJA_Y_ALTA_CAMBIAN_EL, 0, en_prueba_g<gp_ganancia>},
    {TX_MICROFONO_ZUMBIDO_2_S_EN, 0, en_prueba_g<gp_zumbido>},
    {TX_MICROFONO_DE_VERDAD_16_KHZ_SIN, 0, en_prueba_g<gp_microfono>},
    {TX_ALTAVOZ_DE_VERDAD_SIN_CORTES_RAM, 0, en_prueba_g<gp_altavoz>},
    {TX_DEVOLVER_TUS_DATOS_Y_BORRAR_LA, PR_SIEMPRE, gp_devolver},
};
const size_t N_PRUEBAS_GRAB_EQUIPO = sizeof(PRUEBAS_GRAB_EQUIPO) / sizeof(PRUEBAS_GRAB_EQUIPO[0]);
