// ui_interno.h — Piezas comunes de la interfaz, compartidas entre ui.cpp y las
// pantallas que viven en otros archivos (ui_cripto.cpp, ui_auth.cpp y las de las fases
// siguientes).
// Regla de accesibilidad: todo texto usa los papeles T_PEQ/T_NORMAL/
// T_CAMPO y va en columnas con scroll (cuerpo()); todo campo de texto, con crear_campo().
#pragma once
#include <lvgl.h>
#include "ajustes.h"

// Colores
#define C_FONDO      lv_color_hex(0x0E1217)
#define C_TARJETA    lv_color_hex(0x1B222C)
#define C_TARJETA_F  lv_color_hex(0x283445)
#define C_TEXTO      lv_color_hex(0xECEFF4)
#define C_TEXTO2     lv_color_hex(0x8A96A8)
#define C_AMBAR      lv_color_hex(0xFFB300)
#define C_TURQUESA   lv_color_hex(0x26C6DA)
#define C_GRIS_AZUL  lv_color_hex(0x90A4AE)
#define C_VIOLETA    lv_color_hex(0xB388FF)
#define C_VERDE      lv_color_hex(0x66BB6A)
#define C_ROJO       lv_color_hex(0xEF5350)

// Tamaño de letra (Accesibilidad): cada texto tiene un papel; su fuente depende del
// ajuste "normal" o "grande".
enum RolTexto : uint8_t { T_PEQ, T_NORMAL, T_CAMPO };
const lv_font_t *fuente(RolTexto r);
lv_coord_t alto_fila();

// Pantallas. Las nuevas se añaden al final (el número se guarda en el registro de fallos).
enum PantallaId : uint8_t {
    P_INICIO = 0, P_NOTAS, P_CLAVES, P_AJUSTES, P_USB, P_TECLADO, P_INFO,
    P_ARRANQUE, P_DIAG, P_DIAG_TECLAS, P_DIAG_REINICIO, P_ACCESIBILIDAD,
    P_DIAG_CIFRADO, P_DIAG_PBKDF2, P_DIAG_BOVEDA,
    P_UTILIDADES,
    // Acceso (Fase 3, ui_auth.cpp): se ven SIN haber entrado (pantalla_publica()).
    P_SIN_SD, P_CABECERA_MAL, P_BIENVENIDA, P_ASIS_CONTRASENA, P_ASIS_PREGUNTAS,
    P_ASIS_COACCION, P_ESPERA, P_ASIS_CODIGO, P_ASIS_CONFIRMAR, P_LOGIN, P_RECUPERAR,
    P_NUEVA_CONTRASENA, P_PREGUNTA, P_VINCULAR, P_REPARAR,
    // Notas y Contraseñas (Fase 4, ui_bd.cpp): P_NOTAS y P_CLAVES son las listas.
    P_NOTA, P_WEB, P_CUENTA,
    // Diagnóstico (ui_cripto.cpp): pruebas de la Fase 4 y «Probarlo todo».
    P_DIAG_FASE4, P_DIAG_TODO,
    // Diagnóstico: pruebas de la memoria (v0.4.3).
    P_DIAG_MEMORIA,
    // Utilidades (Fase 5, ui_util.cpp). P_UTILIDADES (arriba) es su lista.
    P_UT_CALC, P_UT_CAL, P_UT_DIA, P_UT_GPS, P_UT_LUGAR, P_UT_GEN, P_UT_TOTP, P_UT_TOTP_ED,
    P_UT_CRONO, P_UT_SOL, P_UT_EQUIPO, P_UT_LINTERNA, P_UT_AZAR,
    // Diagnóstico: pruebas de las Utilidades (Fase 5).
    P_DIAG_UTIL,
    // Configuración completa (Fase 6, ui_ajustes.cpp): Wi-Fi, hora, tiempo y seguridad.
    P_AJ_WIFI, P_AJ_BUSCAR, P_AJ_RED, P_AJ_HORA, P_AJ_ZONA, P_AJ_FECHA, P_AJ_TIEMPO,
    P_AJ_TIEMPO_LUGAR, P_AJ_SEGURIDAD, P_AJ_COMPROBAR, P_AJ_CONTRASENA, P_AJ_PREGUNTAS,
    P_AJ_COACCION, P_AJ_CODIGO, P_AJ_CODIGO_OK,
    // Diagnóstico: pruebas del Wi-Fi, la hora y el tiempo (Fase 6).
    P_DIAG_RED,
    // Transferir (Fase 7, ui_transferir.cpp). P_USB (arriba) es su pantalla de entrada («Transferir»).
    P_TR_WEB, P_AJ_CERT,
    // Diagnóstico: pruebas de Transferir (Fase 7).
    P_DIAG_WEB,
    // Transferir → «Archivos guardados»: la lista y leer uno.
    P_TR_ARCH, P_TR_VER,
    // Diagnóstico: pruebas del teclado en pantalla.
    P_DIAG_TP,
    // Utilidades → Grabadora de voz (0.7.8, ui_grabadora.cpp): grabar y la lista; escuchar una. Y sus pruebas.
    P_UT_GRAB, P_UT_GRAB_VER, P_DIAG_GRAB,
    // Escribir por USB como un teclado (V3 = 0.7.12): Configuración → Teclado USB y sus pruebas
    // (ui_usb.cpp); cambiar la contraseña de una web y las contraseñas antiguas (ui_bd.cpp).
    P_AJ_USB, P_DIAG_USB, P_CAMBIO, P_HISTORIAL,
    // El idioma (V4): las dos pantallas del primer arranque (ui_auth.cpp; se ven SIN haber entrado:
    // pantalla_publica()) y Configuración → Idioma (ui.cpp).
    P_IDIOMA_INICIAL, P_TECLADO_INICIAL, P_AJ_IDIOMA,
    // Diagnóstico: pruebas de los dos idiomas (V4, autoprueba_idioma.cpp).
    P_DIAG_IDIOMA,
    // Utilidades → «Teclado y ratón» (V6, ui_teclado_raton.cpp) y sus pruebas.
    P_UT_TR, P_DIAG_TR,
    // Diagnóstico: pruebas de «Utilidades sin bloqueo» (V7).
    P_DIAG_SB,
    // Acceso rápido desde la pantalla de la contraseña (V8, 5.9): la grabación rápida (ui_grabadora.cpp; se ve SIN
    // haber entrado: pantalla_publica()).
    P_GRAB_RAPIDA,
    // (V8) La bóveda de la tarjeta es de una versión más nueva (ui_auth.cpp; se ve SIN haber entrado).
    P_VERSION_NUEVA,
    // (V9, 6.8) Configuración → «Batería» (también desde Diagnóstico; ui_bateria.cpp).
    P_BATERIA,
    P_N
};

struct Pantalla {
    lv_obj_t *scr = nullptr;
    lv_group_t *grp = nullptr;
    PantallaId padre = P_INICIO;
    void (*al_mostrar)() = nullptr;
    void (*al_ocultar)() = nullptr;
    // Antes de salir hacia 'destino': false = no se sale (p. ej. "¿Guardar o descartar
    // cambios?" en un editor con cambios sin guardar).
    bool (*puede_salir)(PantallaId destino) = nullptr;
};

extern lv_style_t st_tarjeta, st_tarjeta_foco, st_fila_foco;

Pantalla &nueva_pantalla(PantallaId id, PantallaId padre);
// (V9, 6.8) Lo que ocupa el indicador de batería arriba a la derecha: las cabeceras le dejan ese sitio.
lv_coord_t ui_bateria_ancho();
Pantalla &pantalla(PantallaId id);
const char *nombre_pantalla(PantallaId id);   // "Calculadora"… (para los registros y las pruebas)

// Bus compartido con la SD (v0.5.2, ver volcar() en ui.cpp). Con el bus tomado: deja el reloj en
// reposo como lo quiere la pantalla, sin nadie seleccionado. Lo usan el dibujo y su prueba.
void ui_preparar_bus_pantalla();
void ui_spi_pantalla(uint32_t *hz, uint8_t *modo);   // los ajustes del bus de la pantalla (TFT_eSPI)
struct InfoBusPantalla {
    uint32_t volcados;               // envíos de LVGL a la pantalla desde el arranque
    uint32_t preparados;             // veces que se preparó el bus antes de dibujar
    uint32_t volcados_al_preparar;   // cuántos envíos había al prepararlo la última vez
};
void ui_bus_info(InfoBusPantalla *i);
PantallaId pantalla_actual();
PantallaId pantalla_anterior();   // de dónde se vino a la actual
// Cambia de pantalla. Sin la sesión abierta solo se ven las pantallas del acceso: cualquier
// otra lleva a la de entrada (login, asistente…).
void mostrar(PantallaId id);
// Rehace todas las pantallas (en ui_loop, fuera de los eventos) y muestra 'destino'.
void pedir_reconstruccion(PantallaId destino, int foco);
// Cabecera con el botón Atrás (grande si así está en Accesibilidad) y el título.
// Devuelve el botón: se añade al grupo al final, para que el foco empiece en el contenido.
// 'titulo_out' (opcional) recibe la etiqueta del título, para cambiarlo después.
lv_obj_t *cabecera(Pantalla &p, const char *icono, const char *titulo, lv_color_t color,
                   lv_obj_t **titulo_out = nullptr);
// Columna con scroll bajo la cabecera. (Al abrir el teclado en pantalla, se le añade sitio abajo para que el
// campo pueda subir por encima del teclado; al cerrarlo, vuelve a como estaba.)
lv_obj_t *cuerpo(Pantalla &p, bool con_campos);
lv_obj_t *parrafo(lv_obj_t *padre, RolTexto rol, lv_color_t color, const char *txt);
lv_obj_t *boton_texto(lv_obj_t *padre, lv_group_t *g, const char *texto, lv_event_cb_t cb, void *dato = nullptr);
// TODOS los campos de texto se crean aquí: letra según el ajuste, ojo en
// las contraseñas e icono del teclado en pantalla. 'max' = caracteres como mucho (0 = sin límite).
// 'alto' > 0: campo de varias líneas de ese alto (Intro = salto de línea).
lv_obj_t *crear_campo(lv_obj_t *padre, lv_group_t *g, bool contrasena, const char *ayuda, uint32_t max = 0,
                      lv_coord_t alto = 0);
// Borra de la RAM lo escrito en un campo (contraseñas, respuestas…) y lo deja vacío.
void borrar_campo(lv_obj_t *ta);
// Pone un texto en un campo; en los de contraseña, sin que se vea nunca en claro (LVGL
// enseñaría el texto 1,5 s). Usar siempre esta, no lv_textarea_set_text.
void poner_en_campo(lv_obj_t *ta, const char *txt);
// Campo (hecho con crear_campo) de solo lectura (V3: la contraseña pendiente y las antiguas): se ve con el ojo,
// pero ninguna tecla lo cambia; sin el icono del teclado en pantalla; W/S pasan de largo y Retroceso es Atrás.
void campo_solo_lectura(lv_obj_t *ta);
// Lo mismo que el ojo (sin ojo también): a la vista, en varias líneas; oculta, en una línea con puntos.
void campo_ver_contrasena(lv_obj_t *ta, bool ver);

// --- Teclado en pantalla (ui_teclado_pantalla.cpp) ----------
// El de LVGL (lv_keyboard) con los colores del tema, en la mitad de abajo de la pantalla; sustituye al botón «Ñ á».
#define TP_ALTO   120              // la mitad de abajo (la pantalla tiene 240 de alto)
#define TP_ARRIBA (240 - TP_ALTO)  // dónde empieza el teclado
// Marcas en los objetos (LVGL deja 4 libres para el programa):
#define FLAG_CAMPO      LV_OBJ_FLAG_USER_1   // campo hecho con crear_campo (la prueba lo comprueba)
// (FLAG_CONTRASENA = LV_OBJ_FLAG_USER_2, en entrada.h: campo de contraseña)
#define FLAG_ICONO_TP   LV_OBJ_FLAG_USER_3   // el icono de teclado de un campo
// (FLAG_SOLO_LEER = LV_OBJ_FLAG_USER_4, en entrada.h: campo de solo lectura, ver campo_solo_lectura)
enum CapaTp : uint8_t { TP_MIN, TP_MAY, TP_SIM, TP_ENE, TP_CAPAS };   // minúsculas, mayúsculas, 1#, «ñá»
void tp_crear();                                            // una vez, en la capa de encima
void tp_idioma();                                           // al cambiar de idioma: la tecla Bloq Mayús
void tp_preparar_campo(lv_obj_t *fila, lv_obj_t *ta, bool contrasena);   // desde crear_campo
void tp_ver_campo(lv_obj_t *ta, bool ver);   // contraseña a la vista (varias líneas) u oculta (una línea)
void tp_abrir(lv_obj_t *ta);                                // (el icono; también sigue al foco)
void tp_cerrar();                                           // lo escrito se queda
bool tp_abierto();
lv_obj_t *tp_destino();                                     // el campo en el que escribe (o nullptr)
void tp_loop(lv_obj_t *foco_texto);                         // sigue al foco, Bloq Mayús y toques fuera
// Atrás, Salir (Alt+C), deslizar hacia abajo… con el teclado abierto: lo cierran. true = ya está atendida
// (la pulsación larga de la bola lo cierra y además va al menú: false).
bool tp_atender(uint8_t accion);
// Para las pruebas (autoprueba_tp.cpp)
lv_obj_t *tp_teclado();                                     // el lv_keyboard
bool tp_pulsar(uint16_t id);                                // lo mismo que tocar esa tecla
uint8_t tp_capa();
void tp_poner_capa(uint8_t capa);
void tp_sincronizar_mayus();                                // la capa sigue al Bloq Mayús
bool tp_toque_cierra(lv_point_t p);                         // ¿tocar ahí lo cierra?
const lv_font_t *tp_fuente_tecla(const char *txt, bool burbuja, lv_coord_t ancho);   // ancho: el de la tecla
lv_obj_t *tp_icono_de(lv_obj_t *ta);                        // el icono de un campo (o nullptr)

// Pantallas de Diagnóstico de la Fase 2 (ui_cripto.cpp)
void crear_pantallas_cripto();
void ui_cripto_loop();   // avanza las pruebas en marcha (se llama en cada vuelta de ui_loop)

// Acceso a la bóveda, Fase 3 (ui_auth.cpp)
void crear_pantallas_auth();
void ui_auth_loop();                    // trabajos en marcha, esperas y bloqueo automático
PantallaId ui_auth_entrada();           // tras el arranque: asistente, login, pregunta…
PantallaId ui_auth_raiz();              // la pantalla de entrada actual (sin leer la SD)
bool pantalla_publica(PantallaId id);   // se puede ver sin haber entrado
bool ui_auth_rapida_disponible();       // (V8, 5.9) hay clave pública y coincide con la de la NVS
void ui_grab_rapida_abrir();            // (V8) abre la grabación rápida (desde la pantalla de la contraseña)
void ui_tr_abrir_desde_login();         // (V8) abre «Teclado y ratón» desde la pantalla de la contraseña
bool ui_tr_desde_login();               // (V8) «Teclado y ratón» está abierto desde la pantalla de la contraseña
void ui_auth_bloquear(const char *motivo);   // borra la DEK y vuelve al login (5.7)
bool ui_auth_bloqueo_pendiente();            // se pidió bloquear y aún no se ha hecho (espera a guardados)
// «Utilidades sin bloqueo» (V7, sin_bloqueo.h): con la opción encendida, el bloqueo automático en Utilidades cierra
// la bóveda «por detrás» (la DEK y los datos fuera de la RAM) y se sigue allí sin contraseña.
bool ui_auth_cerrada_detras();               // cerrada por detrás (o simulándolo en Diagnóstico)
bool ui_auth_simulando_cerrada();            // Diagnóstico: las Utilidades se portan como cerrada (nada se cierra)
void ui_auth_prueba_cerrada(bool si);        // (pruebas) empezar o acabar la simulación
// Se quiere abrir 'querida' (o algo de ella que necesita lo guardado): la pantalla de la contraseña de siempre, con
// «Volver a Utilidades»; al acertar, se vuelve allí (sb_volver_tras_clave). Sin efecto si no está cerrada por detrás.
void ui_auth_pedir_contrasena(PantallaId querida);
// (pruebas) ¿la pantalla de la contraseña enseña «Volver a Utilidades» y «Bloquear del todo»? Lo deja como estaba.
bool ui_auth_prueba_login(bool cerrada, bool *ver_volver, bool *ver_bloquear);

// Notas y Contraseñas, Fase 4 (ui_bd.cpp)
void crear_pantallas_bd();
void ui_bd_loop();                   // trabajos (cargar, guardar), búsqueda y avisos
void ui_bd_abrir();                  // tras entrar: lee la base de datos de la tarjeta
void ui_bd_cerrar();                 // al bloquear: todo fuera de la RAM
bool ui_bd_listo_para_bloquear();    // false mientras guarda (también lo que se editaba)
bool ui_bd_util_libre();             // «Utilidades sin bloqueo» encendida (la de tu bóveda, también en las pruebas)
bool ui_bd_poner_util_libre(bool si, void (*listo)(bool ok));   // cambiarla y guardarla (cifrada)

// Utilidades, Fase 5 (ui_util.cpp)
void crear_pantallas_util();
void ui_util_loop();                 // relojes, avisos del temporizador, altavoz, refrescos
bool ui_util_listo_para_bloquear();  // false mientras guarda lo que se escribía en una utilidad
void ui_util_cerrar();               // al bloquear: lo de las utilidades fuera de la RAM
void ui_util_al_cerrar_detras();     // (V7) antes de cerrar por detrás: aparta, oculta, la contraseña del Generador
void ui_util_olvidar_cerrada();      // (V7) bloqueada del todo: la contraseña apartada y el historial en memoria, a cero
bool ui_prueba_avisos(char *d, size_t n);   // (ui.cpp) tocar los avisos Mayús/Alt/Sym los fija y los quita
// «Sugerir contraseña» del editor de contraseñas (ui_bd.cpp) y «Otro tipo» de «Cambiar la contraseña» (V3): el
// panel del generador de Utilidades dentro de otra pantalla, en el contenedor 'c'. «Usar esta» llama a 'usar' con
// la contraseña. Hay dos: SUG_EDITOR y SUG_CAMBIO.
enum : uint8_t { SUG_EDITOR = 1, SUG_CAMBIO = 2 };
void ui_util_sugerir_crear(uint8_t cual, Pantalla &p, lv_obj_t *c, void (*usar)(const char *clave));
bool ui_util_sugerir_abrir(uint8_t cual);        // pinta las opciones, genera una y pone el foco en «Usar esta»
void ui_util_sugerir_cerrar(uint8_t cual);       // borra lo generado
const char *ui_util_sugerir_clave(uint8_t cual); // (pruebas) lo que hay en su campo
lv_obj_t *ui_util_sugerir_boton_usar(uint8_t cual);
lv_obj_t *ui_util_sugerir_boton_modo(uint8_t cual, uint8_t modo);   // (pruebas) «Contraseña» / «Fácil de recordar»

// Configuración completa, Fase 6 (ui_ajustes.cpp)
#include "net.h"
void crear_pantallas_ajustes();
void ui_ajustes_loop();                  // trabajos de Seguridad, resultados del Wi-Fi, refrescos
void ui_ajustes_cerrar();                // al bloquear: apaga el Wi-Fi y borra lo de estas pantallas
bool ui_ajustes_listo_para_bloquear();   // false mientras guarda algo de la bóveda o la cabecera
void ui_ajustes_inicio_visto();          // se ve la pantalla principal: ¿toca actualizar el tiempo?
// El tiempo para la pantalla principal (icono, grados y una línea: «Nubes · 18:30» o por qué no hay).
struct TiempoInicio {
    bool hay;
    IconoTiempo ico;
    int grados;
    char linea[64];   // (cabe entero lo más largo: nunca se corta a medio carácter)
};
void ui_ajustes_tiempo(TiempoInicio *t);
const char *ui_ajustes_sin_hora();       // qué se espera para tener hora (según el origen elegido)

// Lo que ui_bd.cpp da a las Utilidades: la misma base de datos y el mismo guardado cifrado.
struct BaseDatos;
BaseDatos *ui_bd_datos();            // nullptr si no está lista (cerrada, abriéndose o dañada)
const char *ui_bd_por_que_no();      // por qué no está lista, para enseñarlo
bool ui_bd_ocupada();                // guardando o abriendo
uint32_t ui_bd_ahora();              // hora Unix si es válida (0 si no)
// Guarda con un cambio ya hecho en la RAM; si no se puede, 'deshacer' lo quita. 'listo' avisa al
// terminar. false si no se puede empezar (entonces quien llama deshace su cambio).
bool ui_bd_guardar_util(void (*deshacer)(), void (*listo)(bool ok));
// Transferir (Fase 7): la DEK y la carpeta de la bóveda en uso (en Diagnóstico, las de la bóveda de prueba).
// Los archivos subidos van en <carpeta>/archivos/. nullptr si no hay sesión.
const uint8_t *ui_bd_dek();
// (V8) la pública de las grabaciones de la bóveda en uso; false si no tiene (cabecera v1)
bool ui_bd_publica(uint8_t pub[32]);
struct FlujoAyuda;
const FlujoAyuda *ui_bd_ayuda_flujo();
const char *ui_bd_carpeta();
// Editor de una contraseña nueva con 'clave' ya puesta (generador); Atrás vuelve a 'volver'.
bool ui_bd_nueva_cuenta_con_clave(const char *clave, PantallaId volver);
// Bóveda de prueba de Diagnóstico (las mismas piezas que las pruebas de la Fase 4).
bool ui_bd_prueba_preparar(char *d, size_t n);
bool ui_bd_prueba_esperar(char *d, size_t n);
bool ui_bd_prueba_recargar(char *d, size_t n);
bool ui_bd_prueba_devolver(char *d, size_t n);
bool ui_bd_en_prueba();
bool ui_bd_prueba_campo_clave_es(const char *clave);
void ui_bd_paso();   // lanza y recoge los guardados pendientes (para las pruebas que no pasan por ui_loop)
bool ui_bd_prueba_archivo_tiene(const char *claro, bool *tiene);   // ¿se lee 'claro' sin cifrar en la tarjeta?
void ui_bd_prueba_cerrar_editor();

// (V9, 6.8) La pantalla «Batería» (ui_bateria.cpp).
void crear_pantalla_bateria();
void ui_bateria_loop();   // la pinta cada segundo mientras se ve

// Transferir, Fase 7 (ui_transferir.cpp): la parte web.
void crear_pantallas_transferir();
void ui_transferir_loop();                 // peticiones del navegador, encender/apagar, tiempos y pantalla
bool ui_transferir_activo();               // encendido (o encendiéndose o apagándose)
bool ui_transferir_copia_en_marcha();     // se está descargando la copia de seguridad: no se guarda nada
bool ui_diag_en_marcha();                  // (ui_cripto.cpp) corre una prueba de Diagnóstico
void ui_nota(const char *t);              // (ui_grabadora.cpp) aviso corto encima de todo, unos segundos
void ui_transferir_al_bloquear();          // 5.7: la sesión web se cierra al momento y se pide apagar
bool ui_transferir_listo_para_bloquear();  // pide apagar; true cuando ya está apagado del todo
void ui_transferir_cerrar();               // al bloquear: lo de Transferir fuera de la RAM

// Grabadora de voz (0.7.8, ui_grabadora.cpp). Se llama desde ui_util.cpp.
void crear_pantallas_grab();
void ui_grab_loop();                       // escribir, parar, recuperar tras un corte, escuchar, borrar
bool ui_grab_listo_para_bloquear();        // para y guarda lo grabado; true cuando ya no queda nada a medias
void ui_grab_cerrar();                     // al bloquear: lo de estas pantallas fuera de la RAM
bool ui_grab_ocupada();                    // grabando, sonando, guardando, recuperando o borrando
bool ui_grab_sigue_grabando();             // (V8) graba (o termina de escribir) aunque se bloquee: a la rápida
// Dónde va el audio cifrado de una grabación: <carpeta de la bóveda>/grabaciones/<fid>.bvg
void ui_grab_ruta(const char *fid, char *out, size_t n);
// Para las pruebas de Diagnóstico (autoprueba_web_equipo.cpp): bóveda de prueba de ui_bd.cpp y contador de
// fallos de prueba (el de la NVS no se toca; pasado el límite, se para pero no se bloquea).
bool ui_transferir_prueba_encender(char *d, size_t n, bool https);   // con el modo que elige la prueba
bool ui_transferir_prueba_aprobar(bool si);   // entrar aprobando (sí) o con contraseña, en la sesión de prueba
bool ui_transferir_prueba_apr_panel(char *txt, size_t n);   // el panel «¿Dejar entrar?» se ve (foco en «No») y su texto
bool ui_transferir_prueba_apr_responder(bool si);   // pulsa «Sí» o «No» en el panel
bool ui_transferir_prueba_usb(uint8_t cual, uint16_t *recibidas, uint16_t *esperadas, bool *intro);   // botones USB
bool ui_transferir_prueba_en_marcha();     // lo encendió una prueba (el Wi-Fi está reservado para ella)
bool ui_transferir_prueba_modo(bool https, char *d, size_t n);       // como el botón de Configuración (y guarda)
size_t ui_transferir_prueba_lista(char *primero, size_t n);         // rehace «Archivos guardados»: cuántos y el 1.º
// Abre un archivo en el lector: devuelve sus trozos seguidos (sin los saltos de línea donde se partió; memoria
// que se borra, soltarla con mem_liberar), cuántos trozos y el mayor (bytes). nullptr si no se pudo abrir.
#define TR_TROZO_VER 200   // bytes de texto por trozo del lector (unas 5 líneas; 7 con la letra grande)
char *ui_transferir_prueba_ver(uint32_t id, size_t *n, uint32_t *trozos, size_t *mayor, bool *utf8_ok);
bool ui_transferir_prueba_txt(uint32_t id, char *d, size_t n);   // un .txt subido por la web, escrito por USB
uint32_t ui_transferir_prueba_cerrar_ver();  // cierra el lector: lo que queda dentro (0 = nada)
bool ui_transferir_prueba_apagar(char *d, size_t n);
void ui_transferir_prueba_paso();          // lo que haría ui_loop: atender al navegador y guardar
const char *ui_transferir_prueba_clave();  // la contraseña web, como sale en la pantalla
bool ui_transferir_prueba_qr(char *out, size_t n);       // el código del QR de la página (27 bytes)
bool ui_transferir_prueba_cert_pem(char *out, size_t n);
bool ui_transferir_prueba_huella(uint8_t h[32]);
void ui_transferir_prueba_fallos(uint16_t fallos);       // y sin esperas
uint16_t ui_transferir_prueba_fallos_ahora();
bool ui_transferir_prueba_limite();        // se pasó el límite (en la prueba no se bloquea el T-Deck)
void ui_transferir_prueba_envejecer_sesion();            // como si llevase más de 5 min sin usarse
uint32_t ui_transferir_prueba_espera_ms();
bool ui_transferir_prueba_sesion_abierta();
void ui_transferir_prueba_limpiar();

// Escribir por USB como un teclado (V3 = 0.7.12, ui_usb.cpp). La cuenta atrás de 3 s y la escritura
// van en una capa encima de todo: cualquier tecla, la bola, tocar la pantalla, bloquear o quitar el cable la
// cancelan. Nunca pulsa Intro; el Tab solo va entre el usuario y la contraseña (o entre la nueva y la nueva).
enum ResUsb : uint8_t {
    RU_HECHO = 0,   // escrito entero
    RU_CANCELADO,   // una tecla, la bola, un toque, Atrás…
    RU_FALLO,       // se quitó el cable, el ordenador no respondió o no se pudo quitar su Bloq Mayús
    RU_NO_EMPEZO,   // no se escribió nada: sin ordenador, bloqueada, letras imposibles, vacío, demasiado largo…
};
// Escribe 'a' y, si 'tras_tab' no es nullptr, un Tab y 'tras_tab' (usuario + Tab + contraseña; nueva + Tab + nueva).
// 'titulo' sale arriba en la capa («Escribir la contraseña»). 'fin' recibe el resultado y un texto para enseñarlo
// (también si no empezó). false si no empezó (entonces ya llamó a 'fin').
bool ui_usb_escribir(const char *a, const char *tras_tab, const char *titulo, void (*fin)(ResUsb r, const char *txt));
// Escribir un .txt: 'n' bytes de texto UTF-8 (se copian a la PSRAM al empezar y se borran al
// acabar). Cada salto de línea se escribe con Intro (la única excepción). Antes avisa de poner el cursor en un editor
// vacío y dice cuánto tardará; si son más de 5 minutos (o lleva signos dudosos), pide confirmación. Cuenta atrás de
// 5 s y el progreso mientras escribe. Lo paran lo mismo que en ui_usb_escribir (y bloquear el T-Deck).
bool ui_usb_escribir_txt(const char *txt, size_t n, const char *titulo, void (*fin)(ResUsb r, const char *txt));
bool ui_usb_activo();                  // la capa está abierta (aviso de signos, cuenta atrás o escribiendo)
bool ui_usb_atender(uint8_t accion);   // con la capa abierta: Atrás, Salir, la bola larga… cancelan (true = atendida)
void ui_usb_cancelar();                // sin avisar a nadie: al bloquear y al rehacer las pantallas
void ui_usb_loop();
bool ui_usb_conectado();               // hay un ordenador (lo ha reconocido y no está dormido)
void crear_pantallas_usb();            // la capa y Configuración → Teclado USB
// Los botones de escribir: grises sin ordenador y en color con él (ui_usb_loop los repinta). Y el icono USB de la
// cabecera ('titulo' = la etiqueta del título de cabecera(): se estrecha para dejarle sitio a la derecha).
void ui_usb_boton(lv_obj_t *b);
void ui_usb_icono_cabecera(lv_obj_t *titulo);

// Utilidades → «Teclado y ratón» (V6, ui_teclado_raton.cpp): el T-Deck como teclado y ratón del ordenador.
void crear_pantallas_tr();
void ui_tr_al_bloquear();   // 5.7: sale del modo y suelta todo lo pulsado en el ordenador
bool ui_tr_activo();        // la pantalla está abierta y el modo encendido
