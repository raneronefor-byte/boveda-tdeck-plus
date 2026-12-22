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
#include "iconos.h"
#include "lv_mem_seguro.h"
#include "memoria.h"
#include "net.h"
#include "registro.h"
#include "textos.h"
#include "ui_interno.h"

namespace {
struct Seccion {
    IdTexto titulo;
    const char *codigo;   // de 2 a 4 letras: cada prueba sale como P-<código>-NN (NN = su número en la lista)
    const Prueba *lista;
    const size_t *n;
    void (*al_interrumpir)();   // limpieza si se sale a mitad (p. ej. borrar su carpeta)
};

const Seccion S_MEMORIA = {TX_MEMORIA_3, NO_T("MEM"), PRUEBAS_MEMORIA, &N_PRUEBAS_MEMORIA, nullptr};
const Seccion S_CIFRADO = {TX_PRUEBAS_DE_CIFRADO, NO_T("CIF"), PRUEBAS_CIFRADO, &N_PRUEBAS_CIFRADO, nullptr};
const Seccion S_PBKDF2 = {TX_VELOCIDAD_DE_PBKDF2, NO_T("PBK"), PRUEBAS_PBKDF2, &N_PRUEBAS_PBKDF2, nullptr};
const Seccion S_BOVEDA = {TX_BOVEDA_DE_PRUEBA, NO_T("BOV"), PRUEBAS_BOVEDA, &N_PRUEBAS_BOVEDA, autoprueba_boveda_limpiar};
const Seccion S_FASE4 = {TX_NOTAS_Y_CONTRASENAS, NO_T("BD"), PRUEBAS_FASE4, &N_PRUEBAS_FASE4, ui_bd_prueba_limpiar};
const Seccion SEC_MEMORIA[] = {S_MEMORIA};
const Seccion SEC_CIFRADO[] = {S_CIFRADO};
const Seccion SEC_PBKDF2[] = {S_PBKDF2};
const Seccion SEC_BOVEDA[] = {S_BOVEDA};
const Seccion S_UTIL = {TX_UTILIDADES_CALCULOS, NO_T("UTI"), PRUEBAS_UTILIDADES, &N_PRUEBAS_UTILIDADES, nullptr};
const Seccion S_UTIL_EQ = {TX_UTILIDADES_PANTALLAS_Y_APARATO, NO_T("UTE"), PRUEBAS_UTIL_EQUIPO, &N_PRUEBAS_UTIL_EQUIPO,
                           ui_util_prueba_limpiar};
const Seccion S_FUENTES = {TX_LETRAS_Y_SIMBOLOS_DE_LA_PANTALLA, NO_T("FUE"), PRUEBAS_FUENTES, &N_PRUEBAS_FUENTES, nullptr};
const Seccion S_PANTALLA = {TX_PANTALLA_Y_MICROSD_BUS, NO_T("PAN"), PRUEBAS_PANTALLA, &N_PRUEBAS_PANTALLA, nullptr};
const Seccion S_RED = {TX_WI_FI_HORA_Y_TIEMPO_CALCULOS, NO_T("RED"), PRUEBAS_RED, &N_PRUEBAS_RED, nullptr};
const Seccion S_RED_EQ = {TX_WI_FI_HORA_Y_TIEMPO_EN_EL_T_DECK, NO_T("REE"), PRUEBAS_RED_EQUIPO, &N_PRUEBAS_RED_EQUIPO, red_prueba_limpiar};
const Seccion S_WEB = {TX_TRANSFERIR_CALCULOS_Y_PAGINA, NO_T("WEB"), PRUEBAS_WEB, &N_PRUEBAS_WEB, nullptr};
const Seccion S_WEB_EQ = {TX_TRANSFERIR_EN_EL_T_DECK_WI_FI, NO_T("WEE"), PRUEBAS_WEB_EQUIPO, &N_PRUEBAS_WEB_EQUIPO,
                          web_prueba_limpiar};
const Seccion S_TP = {TX_TECLADO_EN_PANTALLA, NO_T("TP"), PRUEBAS_TP, &N_PRUEBAS_TP, nullptr};
const Seccion S_GRAB = {TX_GRABADORA_CIFRADO_Y_CALCULOS, NO_T("GRA"), PRUEBAS_GRAB, &N_PRUEBAS_GRAB, autoprueba_grab_limpiar};
const Seccion S_GRAB_EQ = {TX_GRABADORA_EN_EL_T_DECK_AUDIO, NO_T("GRE"), PRUEBAS_GRAB_EQUIPO, &N_PRUEBAS_GRAB_EQUIPO,
                           ui_grab_prueba_limpiar};
const Seccion S_USB = {TX_TECLADO_USB_CON_UN_ORDENADOR_DE, NO_T("USB"), PRUEBAS_USB, &N_PRUEBAS_USB, ui_usb_prueba_limpiar};
const Seccion S_TR = {TX_TECLADO_Y_RATON_LOGICA, NO_T("TR"), PRUEBAS_TR, &N_PRUEBAS_TR, nullptr};
const Seccion S_TR_EQ = {TX_TECLADO_Y_RATON_EN_EL_T_DECK, NO_T("TRE"), PRUEBAS_TR_EQUIPO, &N_PRUEBAS_TR_EQUIPO,
                         ui_tr_prueba_limpiar};
const Seccion S_SB = {TX_SB_SECCION_REGLAS, NO_T("SB"), PRUEBAS_SB, &N_PRUEBAS_SB, nullptr};
const Seccion S_SB_EQ = {TX_SB_SECCION_EQUIPO, NO_T("SBE"), PRUEBAS_SB_EQUIPO, &N_PRUEBAS_SB_EQUIPO,
                         ui_util_sb_prueba_limpiar};
const Seccion SEC_SB[] = {S_SB, S_SB_EQ};
const Seccion SEC_FASE4[] = {S_FASE4};
const Seccion SEC_UTIL[] = {S_UTIL, S_UTIL_EQ, S_FUENTES, S_PANTALLA};
const Seccion SEC_RED[] = {S_RED, S_RED_EQ};
const Seccion SEC_WEB[] = {S_WEB, S_WEB_EQ};
const Seccion SEC_TP[] = {S_TP};
const Seccion SEC_GRAB[] = {S_GRAB, S_GRAB_EQ};
const Seccion SEC_USB[] = {S_USB};
const Seccion SEC_TR[] = {S_TR, S_TR_EQ};
const Seccion S_IDIOMA = {TX_IDIOMA_DOS_IDIOMAS, NO_T("IDI"), PRUEBAS_IDIOMA, &N_PRUEBAS_IDIOMA, nullptr};
const Seccion SEC_IDIOMA[] = {S_IDIOMA};
const Seccion SEC_TODO[] = {S_MEMORIA, S_CIFRADO, S_PBKDF2, S_BOVEDA, S_FASE4, S_UTIL, S_UTIL_EQ, S_GRAB, S_GRAB_EQ,
                            S_RED, S_RED_EQ, S_WEB, S_WEB_EQ, S_TP, S_USB, S_TR, S_TR_EQ, S_SB, S_SB_EQ, S_IDIOMA,
                            S_FUENTES, S_PANTALLA};

struct Ejecutor {
    PantallaId id;
    const Seccion *secs;
    size_t nsecs;
    const char *icono;
    IdTexto titulo, explicacion;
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
    uint16_t fallos[3];   // las 3 primeras que fallaron (sección × 256 + número): al terminar se dicen arriba
};

// Lo fijo de cada pantalla de Diagnóstico va en la flash (E_FIJO, const) y la tabla con su estado, E, en la PSRAM
// (regla de memoria): hasta la v0.7.11 eran 3,4 KB de RAM interna. Se reserva una vez, en la primera
// crear_pantallas_cripto() (V3).
struct EjecutorFijo {
    PantallaId id;
    const Seccion *secs;
    size_t nsecs;
    const char *icono;
    IdTexto titulo, explicacion;
};
#define SECS(x) x, sizeof(x) / sizeof(x[0])
const EjecutorFijo E_FIJO[] = {
    {P_DIAG_TODO, SECS(SEC_TODO), LV_SYMBOL_PLAY, TX_PROBARLO_TODO,
     TX_HACE_SEGUIDAS_TODAS_LAS_PRUEBAS},
    {P_DIAG_MEMORIA, SECS(SEC_MEMORIA), LV_SYMBOL_DRIVE, TX_MEMORIA_3,
     TX_COMPRUEBA_QUE_LA_PANTALLA_USA_LA},
    {P_DIAG_CIFRADO, SECS(SEC_CIFRADO), ICO_CANDADO, TX_PRUEBAS_DE_CIFRADO,
     TX_COMPRUEBA_QUE_AES_256_GCM_SHA},
    {P_DIAG_PBKDF2, SECS(SEC_PBKDF2), ICO_CANDADO, TX_VELOCIDAD_DE_PBKDF2,
     TX_MIDE_CUANTAS_ITERACIONES_DE},
    {P_DIAG_BOVEDA, SECS(SEC_BOVEDA), ICO_SD, TX_BOVEDA_DE_PRUEBA,
     TX_CREA_UNA_BOVEDA_CON_DATOS_FALSOS},
    {P_DIAG_FASE4, SECS(SEC_FASE4), ICO_NOTA, TX_NOTAS_Y_CONTRASENAS,
     TX_USA_LAS_PANTALLAS_DE_VERDAD},
    {P_DIAG_UTIL, SECS(SEC_UTIL), ICO_UTIL, TX_UTILIDADES,
     TX_PRIMERO_LOS_CALCULOS_CON},
    {P_DIAG_RED, SECS(SEC_RED), LV_SYMBOL_WIFI, TX_WI_FI_HORA_Y_TIEMPO,
     TX_PRIMERO_LOS_CALCULOS_CON_2},
    {P_DIAG_WEB, SECS(SEC_WEB), LV_SYMBOL_UPLOAD, TX_TRANSFERIR_POR_LA_WEB,
     TX_PRIMERO_LOS_CALCULOS_NOMBRES_Y},
    {P_DIAG_TP, SECS(SEC_TP), LV_SYMBOL_KEYBOARD, TX_TECLADO_EN_PANTALLA,
     TX_EN_UNOS_CAMPOS_DE_PRUEBA_QUE_NO},
    {P_DIAG_GRAB, SECS(SEC_GRAB), LV_SYMBOL_AUDIO, TX_GRABADORA_DE_VOZ,
     TX_PRIMERO_EL_CIFRADO_POR_TROZOS},
    {P_DIAG_USB, SECS(SEC_USB), LV_SYMBOL_USB, TX_TECLADO_USB,
     TX_PRIMERO_LO_QUE_EL_T_DECK_LE_DICE},
    {P_DIAG_TR, SECS(SEC_TR), LV_SYMBOL_KEYBOARD, TX_TECLADO_Y_RATON,
     TX_PRIMERO_LA_LOGICA_TR},
    {P_DIAG_SB, SECS(SEC_SB), LV_SYMBOL_LIST, TX_SB_PRUEBAS_TITULO, TX_SB_PRUEBAS_EXPLICACION},
    {P_DIAG_IDIOMA, SECS(SEC_IDIOMA), LV_SYMBOL_LIST, TX_IDIOMA_DOS_IDIOMAS,
     TX_COMPRUEBA_QUE_CADA_TEXTO_ESTA_EN},
};
const size_t N_E = sizeof(E_FIJO) / sizeof(E_FIJO[0]);
Ejecutor *E = nullptr;   // N_E, en la PSRAM
Ejecutor *s_activo = nullptr;
}
bool ui_diag_en_marcha() { return s_activo != nullptr; }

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
    size_t u = registro_cabecera(s_reg_txt, REG_TXT, TXT(REGISTRO_DE_PROBARLO_TODO));
    poner(u, REG_TXT, TXT(PRUEBAS_MEMORIA_CIFRADO_PBKDF2),
          (unsigned)total(e));
    s_err_inicio = err_ultimo();
    s_reservas_inicio = err_reservas_fallidas();
    s_reg = registro_nuevo_contado("probarlo_todo", s_reg_txt, s_reg_ruta, sizeof(s_reg_ruta)) != 0;
}

// Justo antes de cada prueba: memoria, último error y (para el registro de fallos) su código y su nombre.
static void reg_antes(const char *cod, const char *nombre)
{
    char b[64];
    snprintf(b, sizeof(b), "%s %s", cod, nombre);
    diag_marcar_prueba(b);
    s_err0 = err_ultimo();
    if (s_reg) registro_memoria(&s_mem0);
}

// Justo después (antes de añadir su fila, para que la memoria de la fila no cuente).
static void reg_prueba(int estado, const char *cod, const char *nombre, const char *detalle, uint32_t ms, bool hecha)
{
    diag_marcar_prueba(nullptr);
    if (!s_reg || !s_reg_txt) return;
    size_t u = 0;
    s_reg_txt[0] = 0;
    const char *marca = estado > 0 ? TXT(BIEN_2) : (estado == 0 ? TXT(MAL) : TXT(OMITIDA));
    // (nombre y detalle con registro_legible: los símbolos de LVGL, como el ✓ del teclado, no se ven en un .txt)
    poner(u, REG_TXT, "%s%s ", marca, cod);
    if (u < REG_TXT) u += registro_legible(s_reg_txt + u, REG_TXT - u, nombre);
    if (hecha) poner(u, REG_TXT, NO_T("  (%lu ms)"), (unsigned long)ms);
    poner(u, REG_TXT, "\n");
    if (detalle && detalle[0]) {
        poner(u, REG_TXT, TXT(DETALLE));
        if (u < REG_TXT) u += registro_legible(s_reg_txt + u, REG_TXT - u, detalle);
        poner(u, REG_TXT, "\n");
    }
    if (hecha) {
        MemoriaLibre m1;
        registro_memoria(&m1);
        poner(u, REG_TXT, TXT(MEMORIA_4));
        if (u < REG_TXT) u += registro_texto_memoria(s_reg_txt + u, REG_TXT - u, s_mem0, &m1);
        poner(u, REG_TXT, "\n");
        uint32_t ult = err_ultimo();
        if (ult != s_err0) {
            if (estado == 0) {   // falló: todos sus errores técnicos, con el código exacto
                if (u < REG_TXT) u += registro_texto_errores(s_reg_txt + u, REG_TXT - u, s_err0, "          ");
            } else {
                poner(u, REG_TXT, TXT(ERRORES_TECNICOS_APUNTADOS),
                      (unsigned long)(ult - s_err0));
            }
        }
    }
    reg_anadir();
}

static const Prueba &actual(const Ejecutor &e) { return e.secs[e.s].lista[e.i]; }

// «P-CIF-03»: el código de una prueba, igual en los dos idiomas (su sección y su número en la lista). Va delante
// de su nombre en el informe, en las filas que fallan, en «Falló: …» y en la prueba en marcha de fallo_NNN.txt.
static void codigo_prueba(const Ejecutor &e, size_t s, size_t i, char (&out)[12])
{
    snprintf(out, sizeof(out), NO_T("P-%s-%02u"), e.secs[s].codigo, (unsigned)(i + 1));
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
    poner(u, REG_TXT, TXT(RESULTADO), resultado);
    poner(u, REG_TXT, TXT(DURACION_S), (unsigned long)((millis() - e.t_inicio) / 1000));
    MemoriaLibre m;
    registro_memoria(&m);
    poner(u, REG_TXT, TXT(MEMORIA_AL_TERMINAR));
    if (u < REG_TXT) u += registro_texto_memoria(s_reg_txt + u, REG_TXT - u, m, nullptr);
    char a[24];
    bool llenada = false;
    memoria_minima_real(&llenada);
    poner(u, REG_TXT, TXT(RAM_INTERNA_LO_MINIMO_QUE_HA_2),
          registro_miles(m.interna_minima, a, sizeof(a)),
          llenada ? TXT(SIN_CONTAR_LA_PRUEBA_SIN_RAM) : "");
    LvMemUso lv;
    lv_mem_seguro_uso(&lv);
    char b1[24], b2[24];
    poner(u, REG_TXT, TXT(LVGL_B_EN_PSRAM_BLOQUES_B_EN_RAM_2),
          registro_miles((uint32_t)lv.bytes_psram, b1, sizeof(b1)), (unsigned long)lv.bloques_psram,
          registro_miles((uint32_t)lv.bytes_interna, b2, sizeof(b2)), (unsigned long)lv.bloques_interna);
    poner(u, REG_TXT, TXT(DURANTE_PROBARLO_TODO_ERRORES),
          (unsigned long)(err_ultimo() - s_err_inicio), (unsigned long)(err_reservas_fallidas() - s_reservas_inicio));
    reg_anadir();
}

// Una fila de resultado: enfocable (con la bola o W/S se recorren y la lista se desplaza).
static void anadir_fila(Ejecutor &e, int estado, const char *nombre, const char *detalle, uint32_t ms,
                        const char *cod = nullptr)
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
    const char *marca = estado > 0 ? NO_T("#66BB6A " LV_SYMBOL_OK "#")
                      : estado == 0 ? NO_T("#EF5350 " LV_SYMBOL_CLOSE "#") : NO_T("#8A96A8 -#");
    char t[320];
    size_t u = cod ? snprintf(t, sizeof(t), "%s %s %s", marca, cod, nombre)
                   : snprintf(t, sizeof(t), "%s %s", marca, nombre);
    if (detalle && detalle[0] && u < sizeof(t))
        u += snprintf(t + u, sizeof(t) - u, NO_T("\n      #8A96A8 %s#"), detalle);
    if (ms >= 300 && u < sizeof(t)) {
        char s[16];
        texto_ms(ms, s, sizeof(s));
        snprintf(t + u, sizeof(t) - u, NO_T("  #8A96A8 (%s)#"), s);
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
    if (e.mal) snprintf(t, sizeof(t), TXT(MAL_2), pct, e.mal);
    else snprintf(t, sizeof(t), TXT(DE), pct, hechas, n);
    lv_label_set_text(e.porcentaje, t);
    lv_obj_clear_flag(e.fila_prog, LV_OBJ_FLAG_HIDDEN);
}

static void parar(Ejecutor &e)
{
    s_activo = nullptr;
    diag_marcar_prueba(nullptr);
    girando_quitar(e);
    lv_obj_clear_state(e.btn, LV_STATE_DISABLED);
    lv_label_set_text(e.btn_txt, TXT(REPETIR));
}

static void terminar(Ejecutor &e)
{
    parar(e);
    char t[400];
    unsigned n = (unsigned)total(e);
    char r[96];
    if (e.mal == 0 && e.omitidas == 0) {
        snprintf(t, sizeof(t), TXT(TODO_BIEN_DE), e.bien, n);
        snprintf(r, sizeof(r), TXT(TODO_BIEN_DE_2), e.bien, n);
        ver_estado(e, C_VERDE, t);
        progreso(e, C_VERDE);
    } else {
        // Arriba, qué pruebas fallaron (las X rojas pueden quedar muy abajo en la lista; en la v0.7.3, en la 171).
        size_t u = (size_t)snprintf(t, sizeof(t), TXT(HAY_FALLOS_DE_BIEN), e.bien, n);
        for (int k = 0; k < e.mal && k < 3 && u < sizeof(t); k++) {
            size_t s = e.fallos[k] >> 8, i = e.fallos[k] & 0xFF;
            char cod[12];
            codigo_prueba(e, s, i, cod);
            u += (size_t)snprintf(t + u, sizeof(t) - u, NO_T("%s%s «%s»"), k ? "; " : TXT(FALLO), cod,
                                  texto_de(e.secs[s].lista[i].nombre));
        }
        if (e.mal > 3 && u < sizeof(t)) u += (size_t)snprintf(t + u, sizeof(t) - u, TXT(Y_MAS), e.mal - 3);
        if (e.omitidas && u < sizeof(t)) u += (size_t)snprintf(t + u, sizeof(t) - u, TXT(SIN_HACER), e.omitidas);
        if (u < sizeof(t)) snprintf(t + u, sizeof(t) - u, TXT(ABAJO_CON_UNA_ROJA));
        snprintf(r, sizeof(r), TXT(HAY_FALLOS_DE_BIEN_MAL_OMITIDAS), e.bien, n, e.mal, e.omitidas);
        ver_estado(e, C_ROJO, t);
        progreso(e, C_ROJO);
    }
    // Dónde quedó el registro (solo «Probarlo todo»): la última fila de la lista.
    if (e.id == P_DIAG_TODO) {
        reg_fin(e, r);
        if (s_reg) {
            anadir_fila(e, -1, TXT(REGISTRO_GUARDADO_EN_LA_MICROSD), registro_en_tarjeta(s_reg_ruta), 0);
        } else {
            anadir_fila(e, -1, TXT(NO_SE_PUDO_GUARDAR_EL_REGISTRO), TXT(ESTA_LA_TARJETA_PUESTA), 0);
        }
        s_reg = false;
    }
}


static void apuntar(Ejecutor &e, bool bien, const char *detalle, uint32_t ms)
{
    const Prueba &p = actual(e);
    char cod[12];
    codigo_prueba(e, e.s, e.i, cod);
    reg_prueba(bien ? 1 : 0, cod, texto_de(p.nombre), detalle, ms, true);   // antes de la fila: su memoria no cuenta
    anadir_fila(e, bien ? 1 : 0, texto_de(p.nombre), detalle, ms, bien ? nullptr : cod);   // el código, si falla
    if (bien) {
        e.bien++;
    } else {
        if (e.mal < 3) e.fallos[e.mal] = (uint16_t)((e.s << 8) | (e.i & 0xFF));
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
    for (uint16_t &f : e->fallos) f = 0;
    e->t_inicio = millis();
    s_activo = e;
    lv_obj_add_state(e->btn, LV_STATE_DISABLED);
    girando_crear(*e);
    progreso(*e, C_TURQUESA);   // 0 %
    ver_estado(*e, C_AMBAR, TXT(EMPEZANDO));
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
                snprintf(t, sizeof(t), TXT(PROBANDO), texto_de(actual(*e).nombre), s);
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
            ver_estado(*e, C_AMBAR, TXT(LA_BOVEDA_SE_ESTA_BLOQUEANDO_LAS));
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
        anadir_titulo(*e, texto_de(e->secs[e->s].titulo));
        reg_seccion(texto_de(e->secs[e->s].titulo));
        e->cabecera = true;
        return;
    }
    const Prueba &p = actual(*e);
    if (e->omitir && !(p.flags & PR_SIEMPRE)) {
        char cod[12];
        codigo_prueba(*e, e->s, e->i, cod);
        reg_prueba(-1, cod, texto_de(p.nombre), TXT(OMITIDA_FALLO_UN_PASO_ANTERIOR), 0, false);
        anadir_fila(*e, -1, texto_de(p.nombre), TXT(OMITIDA_FALLO_UN_PASO_ANTERIOR), 0);
        e->omitidas++;
        e->i++;
        progreso(*e, C_ROJO);
        return;
    }
    if (!e->anunciada) {   // primero se ve el nombre; la prueba va en la vuelta siguiente
        char t[200];
        snprintf(t, sizeof(t), TXT(PROBANDO_2), texto_de(p.nombre));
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
            ver_estado(*e, C_AMBAR, TXT(ESPERANDO_A_QUE_EL_WI_FI_TERMINE));
        }
        return;
    }
    if (p.flags & PR_LENTA) {
        if (cripto_ocupado()) return;   // la tarea de fondo aún termina algo de antes
        e->detalle[0] = 0;
        char cod[12];
        codigo_prueba(*e, e->s, e->i, cod);
        reg_antes(cod, texto_de(p.nombre));
        e->t_prueba = e->t_estado = millis();
        e->ticket = cripto_lanzar_n(trabajo, e);
        if (e->ticket) e->esperando = true;
        return;
    }
    char det[sizeof(e->detalle)] = "";
    char cod[12];
    codigo_prueba(*e, e->s, e->i, cod);
    reg_antes(cod, texto_de(p.nombre));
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
    ver_estado(*e, C_AMBAR, TXT(INTERRUMPIDA_SALISTE_DE_LA));
    if (s_reg && s_reg_txt) {
        size_t u = 0;
        poner(u, REG_TXT, TXT(INTERRUMPIDA_SE_SALIO_DE_LA),
              e->bien, e->mal, e->omitidas);
        reg_anadir();
    }
    s_reg = false;
}

static void crear(Ejecutor &e)
{
    Pantalla &p = nueva_pantalla(e.id, P_DIAG);
    e.grp = p.grp;
    lv_obj_t *atras = cabecera(p, e.icono, texto_de(e.titulo), C_GRIS_AZUL);
    lv_obj_t *c = cuerpo(p, false);
    parrafo(c, T_PEQ, C_TEXTO2, texto_de(e.explicacion));

    lv_obj_t *fila = lv_obj_create(c);
    lv_obj_remove_style_all(fila);
    lv_obj_set_size(fila, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(fila, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(fila, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(fila, 4, 0);   // sitio para el marco de foco
    lv_obj_set_style_pad_column(fila, 14, 0);
    lv_obj_clear_flag(fila, LV_OBJ_FLAG_SCROLLABLE);
    e.btn = boton_texto(fila, p.grp, TXT(EMPEZAR), empezar_cb, &e);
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
    lv_label_set_text(e.porcentaje, TXT(N_0_0_DE_0));
    lv_obj_add_flag(e.fila_prog, LV_OBJ_FLAG_HIDDEN);

    e.estado = parrafo(c, T_NORMAL, C_TEXTO2, TXT(PULSA_EMPEZAR));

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
            poner(u, REG_TXT, TXT(INTERRUMPIDA_SE_REHICIERON_LAS));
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
