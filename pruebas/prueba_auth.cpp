// prueba_auth.cpp — Se ejecuta en la Raspberry Pi, NO en el T-Deck.
// Prueba la autenticación (src/auth.cpp, Fase 3) con el mismo código que el T-Deck:
// OpenSSL hace de mbedTLS (pruebas/mbedtls_pi/), la "tarjeta" es una carpeta temporal y
// la NVS está en memoria. Usa N = 2000 para ir rápido (el T-Deck calibra ~2,5 s).
// Solo datos falsos. Uso: ./pruebas/prueba_auth.sh
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <sys/random.h>
#include <sys/stat.h>
#include "../src/auth.h"
#include "../src/basedatos.h"
#include "../src/boveda.h"
#include "../src/crypto.h"
#include "../src/storage_seguro.h"

// --- Lo que en el T-Deck ponen crypto_esp.cpp, storage.cpp y auth_esp.cpp -------------
bool trng_llenar(void *buf, size_t n)
{
    uint8_t *p = (uint8_t *)buf;
    size_t hecho = 0;
    while (hecho < n) {
        ssize_t k = getrandom(p + hecho, n - hecho, 0);
        if (k <= 0) return false;
        hecho += (size_t)k;
    }
    return true;
}

uint32_t cripto_ms()
{
    timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint32_t)(ts.tv_sec * 1000 + ts.tv_nsec / 1000000);
}

void ss_bloquear() {}
void ss_desbloquear() {}

static AuthContadores g_cnt;
static bool g_hay_cnt = false, g_nvs_rota = false;
static AuthConfig g_cfg;
static bool g_hay_cfg = false;
static uint8_t g_mac[6] = {0x02, 0x00, 0x00, 0x00, 0x00, 0x01};   // MAC falsa

bool auth_nvs_leer_contadores(AuthContadores *c)
{
    if (!g_hay_cnt) return false;
    *c = g_cnt;
    return true;
}

bool auth_nvs_guardar_contadores(const AuthContadores &c)
{
    if (g_nvs_rota) return false;
    g_cnt = c;
    g_hay_cnt = true;
    return true;
}

bool auth_nvs_leer_config(AuthConfig *c)
{
    if (!g_hay_cfg) return false;
    *c = g_cfg;
    return true;
}

bool auth_nvs_guardar_config(const AuthConfig &c)
{
    if (g_nvs_rota) return false;
    g_cfg = c;
    g_hay_cfg = true;
    return true;
}

void auth_mac_equipo(uint8_t mac[6]) { memcpy(mac, g_mac, 6); }

// ------------------------------------------------------------------------------------------
static int g_fallos = 0, g_pruebas = 0;
static std::string g_raiz;

static void comprobar(const char *nombre, bool ok)
{
    g_pruebas++;
    if (!ok) g_fallos++;
    printf("  %s %s\n", ok ? "OK  " : "MAL ", nombre);
}

static bool existe_en_disco(const char *ruta)
{
    struct stat st;
    return stat((g_raiz + ruta).c_str(), &st) == 0;
}

static void escribir_en_disco(const char *ruta, const char *txt)
{
    FILE *f = fopen((g_raiz + ruta).c_str(), "wb");
    if (f) {
        fputs(txt, f);
        fclose(f);
    }
}

static const char *PWD = "caballo grapa batería correcta";
static const char *COA = "nube tigre lápiz otoño";
static const uint32_t N = 2000;

static ResultadoClave entrar(const char *pwd, bool vincular, bool *coaccion, bool *cab_ok, uint8_t dek[CLAVE_TAM])
{
    TrabajoEntrar t;
    memset(&t, 0, sizeof(t));
    snprintf(t.entrada, sizeof(t.entrada), "%s", pwd);
    t.vincular = vincular;
    auth_trabajo_entrar(&t);
    bool vacia = true;
    for (char ch : t.entrada) vacia = vacia && ch == 0;
    comprobar("  (la contraseña escrita se borra de la RAM)", vacia);
    if (coaccion) *coaccion = t.coaccion;
    if (cab_ok) *cab_ok = t.cabecera_ok;
    if (dek) memcpy(dek, t.dek, CLAVE_TAM);
    return t.res;
}

static void preguntas_de_prueba(DatosPreguntas *p, bool minusculas)
{
    memset(p, 0, sizeof(*p));
    p->num = 2;
    p->minusculas = minusculas;
    snprintf(p->texto[0], sizeof(p->texto[0]), "¿Nombre de mi primera mascota?");
    snprintf(p->texto[1], sizeof(p->texto[1]), "¿Ciudad donde nací?");
    auth_normalizar_respuesta("  Ñandú   Pérez ", minusculas, p->respuesta[0], sizeof(p->respuesta[0]));
    auth_normalizar_respuesta("León", minusculas, p->respuesta[1], sizeof(p->respuesta[1]));
}

static bool pregunta(uint8_t i, const char *resp)
{
    TrabajoPregunta t;
    memset(&t, 0, sizeof(t));
    t.indice = i;
    snprintf(t.respuesta, sizeof(t.respuesta), "%s", resp);
    auth_trabajo_pregunta(&t);
    return t.ok;
}

static void textos()
{
    printf("Textos y retrasos\n");
    AuthConfig c = auth_config_defecto();
    static const uint32_t ESPERADO[] = {0, 1, 2, 5, 10, 30, 60, 120, 240, 480, 900, 900, 900};
    bool ok = true;
    for (uint16_t f = 0; f < 13; f++) ok = ok && auth_retraso_ms_cfg(f, c) == ESPERADO[f] * 1000u;
    comprobar("retrasos 0, 1, 2, 5, 10, 30 s y doblando hasta 15 min (5.2)", ok);
    c.retraso_max_s = 100;
    comprobar("el tope de los retrasos se puede cambiar",
              auth_retraso_ms_cfg(6, c) == 60000 && auth_retraso_ms_cfg(7, c) == 100000 &&
              auth_retraso_ms_cfg(500, c) == 100000);

    char o[64];
    comprobar("respuesta: espacios sobrantes fuera",
              auth_normalizar_respuesta("  Hola   Mundo \t", false, o, sizeof(o)) && !strcmp(o, "Hola Mundo"));
    comprobar("respuesta en minúsculas (también Á Ñ Ü)",
              auth_normalizar_respuesta("ÁRBOL Ñandú ÜBER x×", true, o, sizeof(o)) && !strcmp(o, "árbol ñandú über x×"));
    comprobar("respuesta solo con espacios: vacía", !auth_normalizar_respuesta("   ", true, o, sizeof(o)));
    char p[6];
    comprobar("respuesta que no cabe: se rechaza y se borra",
              !auth_normalizar_respuesta("demasiado larga", false, p, sizeof(p)) && p[0] == 0);
    comprobar("contraseña de 11 caracteres: corta", auth_validar_nueva("12345678901", "12345678901") == CLAVE_CORTA);
    comprobar("12 «ñ» son 12 caracteres (no 24 bytes)",
              auth_validar_nueva("ññññññññññññ", "ññññññññññññ") == CLAVE_VALIDA &&
              auth_validar_nueva("ñññññññññññ", "ñññññññññññ") == CLAVE_CORTA);
    comprobar("las dos contraseñas no coinciden", auth_validar_nueva(PWD, "caballo grapa") == CLAVE_NO_COINCIDEN);
    std::string larga(65, 'a');
    comprobar("contraseña de 65 caracteres: larga", auth_validar_nueva(larga.c_str(), larga.c_str()) == CLAVE_LARGA);
}

static void contador()
{
    printf("Contador de fallos en la NVS\n");
    g_hay_cnt = false;
    auth_iniciar();
    comprobar("sin nada en la NVS: 0 fallos y ninguna pregunta elegida",
              auth_contadores().fallos == 0 && auth_contadores().pregunta == 0xFF);
    bool ok = auth_contar_intento() && auth_contar_intento() && auth_contar_intento();
    comprobar("cada intento se guarda en la NVS ANTES de comprobarlo", ok && g_cnt.fallos == 3);
    auth_iniciar();   // como tras un reinicio
    comprobar("tras reiniciar sigue contando (3)", auth_contadores().fallos == 3);
    g_nvs_rota = true;
    comprobar("si la NVS no guarda, no se comprueba nada", !auth_contar_intento());
    g_nvs_rota = false;
    auth_intento_correcto();
    comprobar("contraseña correcta: a 0", g_cnt.fallos == 0 && auth_contadores().fallos == 0);
    auth_contar_intento();
    auth_deshacer_intento();
    comprobar("pregunta de vinculación bien: ese intento no cuenta", g_cnt.fallos == 0);
    g_hay_cfg = true;
    g_cfg = auth_config_defecto();
    g_cfg.limite_fallos = 200;   // fuera de rango
    g_cfg.bloqueo_s = 5;         // fuera de rango
    auth_iniciar();
    comprobar("ajustes fuera de rango en la NVS: se usan los de por defecto",
              auth_config().limite_fallos == 10 && auth_config().bloqueo_s == 300);
    g_hay_cfg = false;
    auth_iniciar();
}

static TrabajoCrear g_crear;   // estático: es grande
static uint8_t g_priv_tmp[X25519_TAM];

static void crear_y_entrar()
{
    printf("Asistente, login, coacción y recuperación\n");
    comprobar("sin microSD", auth_arranque(false) == ARR_SIN_SD);
    comprobar("tarjeta vacía: asistente", auth_arranque(true) == ARR_SIN_BOVEDA);

    TrabajoCrear &t = g_crear;
    auth_crear_borrar(&t);
    snprintf(t.contrasena, sizeof(t.contrasena), "%s", PWD);
    snprintf(t.coaccion, sizeof(t.coaccion), "%s", COA);
    preguntas_de_prueba(&t.preg, true);
    t.iteraciones = N;
    auth_trabajo_crear(&t);
    comprobar("crear la bóveda (en la RAM)", t.ok && t.paso == t.pasos && t.pasos == 6);
    comprobar("código de recuperación de 25 caracteres en 5 grupos",
              strlen(t.codigo) == 29 && t.codigo[5] == '-' && t.codigo[23] == '-');
    comprobar("aún no se ha escrito nada en la tarjeta", !existe_en_disco("/carpeta_segura"));
    auth_trabajo_guardar_nueva(&t);
    comprobar("guardar la bóveda nueva (cabecera + copia)",
              t.ok && existe_en_disco("/carpeta_segura/claves.bvk") && existe_en_disco("/carpeta_segura/claves_copia.bvk"));
    uint8_t dek_creada[CLAVE_TAM];
    memcpy(dek_creada, t.dek, CLAVE_TAM);
    char codigo[CODIGO_REC_TXT];
    memcpy(codigo, t.codigo, sizeof(codigo));
    auth_trabajo_guardar_nueva(&t);
    comprobar("nunca se crea encima de otra bóveda", !t.ok && t.ya_habia);
    auth_crear_borrar(&t);

    comprobar("al arrancar: pedir la contraseña", auth_arranque(true) == ARR_LOGIN && auth_mac_coincide());
    bool coa = true, cab_ok = false;
    uint8_t dek[CLAVE_TAM];
    comprobar("entrar con la contraseña", entrar(PWD, false, &coa, &cab_ok, dek) == CLAVE_OK && !coa && cab_ok &&
                                         memcmp(dek, dek_creada, CLAVE_TAM) == 0);
    comprobar("una contraseña incorrecta no entra", entrar("caballo grapa batería correcto", false, &coa, nullptr, nullptr) == CLAVE_MAL && !coa);

    auth_abrir_sesion(dek);
    comprobar("sesión abierta con la DEK", auth_sesion_abierta() && memcmp(auth_dek(), dek_creada, CLAVE_TAM) == 0);
    auth_cerrar_sesion();
    comprobar("bloquear: la DEK fuera de la RAM", !auth_sesion_abierta() && auth_dek() == nullptr);

    // Preguntas (respuestas sin distinguir mayúsculas: se configuró así)
    comprobar("pregunta 1 con mayúsculas y espacios de más", pregunta(0, " ÑANDÚ  pérez"));
    comprobar("pregunta 2: las tildes cuentan", pregunta(1, "león") && !pregunta(1, "leon"));
    comprobar("respuesta incorrecta", !pregunta(0, "ñandú"));

    // Recuperación con el código en papel
    TrabajoRecuperar r;
    memset(&r, 0, sizeof(r));
    std::string escrito;
    for (const char *c = codigo; *c; c++) escrito += (*c == '-') ? ' ' : (char)tolower(*c);
    snprintf(r.codigo, sizeof(r.codigo), "%s", escrito.c_str());
    auth_trabajo_recuperar(&r);
    comprobar("recuperar con el código (en minúsculas y con espacios)",
              r.ok && r.cabecera_ok && memcmp(r.dek, dek_creada, CLAVE_TAM) == 0);
    memset(&r, 0, sizeof(r));
    snprintf(r.codigo, sizeof(r.codigo), "AAAAA-AAAAA-AAAAA-AAAAA-AAAAA");
    auth_trabajo_recuperar(&r);
    comprobar("un código equivocado no abre", !r.ok);

    // Contraseña nueva (tras recuperar): la coacción se vuelve a pedir (5.5)
    static TrabajoActualizar u;
    auth_actualizar_borrar(&u);
    u.con_contrasena = u.con_coaccion = true;
    snprintf(u.contrasena, sizeof(u.contrasena), "otra frase bastante larga");
    snprintf(u.coaccion, sizeof(u.coaccion), "otra frase bastante larga");
    memcpy(u.dek, dek_creada, CLAVE_TAM);
    auth_trabajo_actualizar(&u);
    comprobar("el código de coacción no puede ser la contraseña", !u.ok && u.coaccion_es_clave);
    comprobar("  (y la cabecera no ha cambiado)", entrar(PWD, false, nullptr, nullptr, nullptr) == CLAVE_OK);
    auth_actualizar_borrar(&u);
    u.con_contrasena = u.con_coaccion = true;
    snprintf(u.contrasena, sizeof(u.contrasena), "otra frase bastante larga");
    snprintf(u.coaccion, sizeof(u.coaccion), "%s", "coaccion nueva y larga");
    memcpy(u.dek, dek_creada, CLAVE_TAM);
    auth_trabajo_actualizar(&u);
    comprobar("contraseña nueva guardada", u.ok);
    comprobar("la contraseña vieja ya no entra", entrar(PWD, false, nullptr, nullptr, nullptr) == CLAVE_MAL);
    comprobar("el código de coacción viejo ya no hace nada", entrar(COA, false, &coa, nullptr, nullptr) == CLAVE_MAL && !coa);
    comprobar("la nueva entra con la MISMA DEK (los datos no se recifran)",
              entrar("otra frase bastante larga", false, &coa, &cab_ok, dek) == CLAVE_OK && cab_ok &&
              memcmp(dek, dek_creada, CLAVE_TAM) == 0);
    auth_actualizar_borrar(&u);

    // Vinculación (5.6)
    g_mac[5] = 0x99;
    comprobar("microSD en otro T-Deck: pregunta de vinculación", auth_arranque(true) == ARR_VINCULAR);
    uint8_t i = auth_pregunta_control();
    uint8_t j = auth_pregunta_control();
    auth_iniciar();
    comprobar("la pregunta elegida no cambia (ni al reiniciar)", i < 2 && i == j && auth_pregunta_control() == i);
    entrar("otra frase bastante larga", true, nullptr, &cab_ok, nullptr);
    comprobar("tras entrar, queda vinculada a este T-Deck", cab_ok && auth_arranque(true) == ARR_LOGIN);
    g_mac[5] = 0x01;
    entrar("otra frase bastante larga", true, nullptr, nullptr, nullptr);
    auth_intento_correcto();

    // Cabecera manipulada: se cambia el texto de una pregunta y se rehace la suma SHA-256.
    for (const char *nombre : {"/carpeta_segura/claves.bvk", "/carpeta_segura/claves_copia.bvk"}) {
        size_t n = 0;
        uint8_t *b = ss_leer(nombre, &n, CAB_TAM_MAX);
        if (b && (n == CAB_TAM || n == CAB_TAM_V2)) {   // (v1: suma en 872; v2, V8: en 964)
            b[264] = 'X';   // primera letra de la pregunta 1
            sha256(b, n - HASH_TAM, b + n - HASH_TAM);
            ss_escribir_atomico(nombre, b, n, nullptr, nullptr, 0);
        }
        free(b);
    }
    comprobar("cabecera manipulada: se carga (la suma cuadra)…", auth_arranque(true) == ARR_LOGIN);
    comprobar("…pero tras entrar, el HMAC lo descubre",
              entrar("otra frase bastante larga", false, nullptr, &cab_ok, dek) == CLAVE_OK && !cab_ok);
    auth_actualizar_borrar(&u);
    u.con_coaccion = u.con_preguntas = true;
    preguntas_de_prueba(&u.preg, false);
    snprintf(u.coaccion, sizeof(u.coaccion), "%s", COA);
    memcpy(u.dek, dek, CLAVE_TAM);
    auth_trabajo_actualizar(&u);
    comprobar("preguntas y coacción nuevas: la cabecera vuelve a cuadrar",
              u.ok && entrar("otra frase bastante larga", false, nullptr, &cab_ok, nullptr) == CLAVE_OK && cab_ok);
    comprobar("ahora las respuestas distinguen mayúsculas", pregunta(0, "Ñandú Pérez") && !pregunta(0, "ñandú pérez"));
    auth_actualizar_borrar(&u);

    // Fase 6: antes de un cambio en Configuración → Seguridad se comprueba la contraseña actual.
    uint8_t dek6[CLAVE_TAM];
    entrar("otra frase bastante larga", false, nullptr, nullptr, dek6);
    auth_abrir_sesion(dek6);
    static TrabajoComprobar tc;
    memset(&tc, 0, sizeof(tc));
    snprintf(tc.entrada, sizeof(tc.entrada), "otra frase bastante larga");
    auth_trabajo_comprobar(&tc);
    bool vacia = true;
    for (char ch : tc.entrada) vacia = vacia && ch == 0;
    comprobar("Configuración: la contraseña actual se reconoce (y lo escrito se borra)", tc.ok && vacia);
    snprintf(tc.entrada, sizeof(tc.entrada), "%s", COA);
    auth_trabajo_comprobar(&tc);
    comprobar("Configuración: el código de coacción no vale como contraseña…", !tc.ok);
    comprobar("  …y no destruye nada", existe_en_disco("/carpeta_segura/claves.bvk") && auth_arranque(true) == ARR_LOGIN &&
                                         entrar("otra frase bastante larga", false, nullptr, nullptr, nullptr) == CLAVE_OK);
    snprintf(tc.entrada, sizeof(tc.entrada), "otra frase bastante largo");
    auth_trabajo_comprobar(&tc);
    comprobar("Configuración: una contraseña equivocada no vale", !tc.ok);
    auth_cerrar_sesion();
    snprintf(tc.entrada, sizeof(tc.entrada), "otra frase bastante larga");
    auth_trabajo_comprobar(&tc);
    comprobar("Configuración: con la bóveda bloqueada no se comprueba nada", !tc.ok);
    cripto_borrar(dek6, sizeof(dek6));
}

// Fase 6: ajustes de seguridad (límite de fallos, retrasos, bloqueo) guardados en la NVS.
static void ajustes_seguridad()
{
    printf("Ajustes de seguridad (Configuración, Fase 6)\n");
    AuthConfig c = auth_config();
    c.limite_fallos = 15;
    c.intentos_pregunta = 2;
    c.retraso_max_s = 1800;
    c.bloqueo_s = 600;
    comprobar("se guardan", auth_set_config(c) && g_hay_cfg);
    auth_iniciar();   // como tras reiniciar: se leen de la NVS
    const AuthConfig &l = auth_config();
    comprobar("tras reiniciar siguen ahí", l.limite_fallos == 15 && l.intentos_pregunta == 2 && l.retraso_max_s == 1800 &&
                                         l.bloqueo_s == 600);
    AuthConfig m = auth_config();
    m.bloqueo_s = 5;
    comprobar("unos ajustes imposibles no se guardan (y nada cambia)", !auth_set_config(m) && auth_config().bloqueo_s == 600);
    g_nvs_rota = true;
    m = auth_config();
    m.limite_fallos = 5;
    comprobar("si la NVS falla, no cambia nada", !auth_set_config(m) && auth_config().limite_fallos == 15);
    g_nvs_rota = false;
    comprobar("volver a los de por defecto", auth_set_config(auth_config_defecto()) && auth_config().limite_fallos == 10);
}

static void coaccion()
{
    printf("Coacción (5.5)\n");
    ss_crear_carpeta("/carpeta_segura/backup");
    ss_crear_carpeta("/carpeta_segura/archivos");
    escribir_en_disco("/carpeta_segura/boveda.bvd", "datos cifrados de mentira");
    escribir_en_disco("/carpeta_segura/backup/boveda.bvd.1", "copia de mentira");
    escribir_en_disco("/carpeta_segura/archivos/0a1b2c", "archivo de mentira");
    // Algo de una coacción anterior con el mismo nombre (se renombra con un número).
    ss_crear_carpeta("/carpeta_segura/borrando");
    escribir_en_disco("/carpeta_segura/borrando/boveda.bvd", "resto de antes");
    escribir_en_disco("/fuera.txt", "otro archivo de la tarjeta");

    auth_arranque(true);
    std::string antes;
    {
        size_t n = 0;
        uint8_t *b = ss_leer("/carpeta_segura/claves.bvk", &n, CAB_TAM_MAX);
        if (b) antes.assign((const char *)b, n);
        free(b);
    }
    bool coa = false, cab_ok = false;
    uint8_t dek[CLAVE_TAM];
    ResultadoClave r = entrar(COA, false, &coa, &cab_ok, dek);
    comprobar("con el código de coacción parece que se entra (CLAVE_OK)", r == CLAVE_OK && coa && cab_ok);
    std::string despues;
    {
        size_t n = 0;
        uint8_t *b = ss_leer("/carpeta_segura/claves.bvk", &n, CAB_TAM_MAX);
        if (b) despues.assign((const char *)b, n);
        free(b);
    }
    comprobar("la cabecera de verdad ya no existe (hay otra, nueva)", !despues.empty() && despues != antes);
    comprobar("(V8) la bóveda vacía lleva su propio par X25519, nuevo",
              cab_tiene_x25519(auth_cabecera()) && cab_x25519_privada(auth_cabecera(), dek, g_priv_tmp) &&
                  (antes.size() != CAB_TAM_V2 || memcmp(antes.data() + 840, auth_cabecera().x_pub, X25519_TAM) != 0));
    comprobar("lo demás se ha apartado para borrarlo",
              !existe_en_disco("/carpeta_segura/boveda.bvd") && !existe_en_disco("/carpeta_segura/backup") &&
              existe_en_disco("/carpeta_segura/borrando/boveda.bvd.1") && existe_en_disco("/carpeta_segura/borrando/archivos") &&
              auth_hay_apartado());
    TrabajoBorrar b;
    auth_trabajo_borrar_apartado(&b);
    comprobar("y se borra (en el T-Deck, en segundo plano)", b.ok && !auth_hay_apartado());
    comprobar("fuera de /carpeta_segura no se toca nada", existe_en_disco("/fuera.txt"));
    comprobar("tras reiniciar, el código de coacción abre la bóveda VACÍA",
              auth_arranque(true) == ARR_LOGIN && entrar(COA, false, &coa, &cab_ok, nullptr) == CLAVE_OK && !coa && cab_ok);
    comprobar("la contraseña de verdad ya no abre nada", entrar("otra frase bastante larga", false, nullptr, nullptr, nullptr) == CLAVE_MAL);
    comprobar("la bóveda vacía tiene las mismas preguntas", auth_cabecera().num_preguntas == 2 && pregunta(0, "Ñandú Pérez"));
    TrabajoRecuperar rr;
    memset(&rr, 0, sizeof(rr));
    snprintf(rr.codigo, sizeof(rr.codigo), "AAAAA-AAAAA-AAAAA-AAAAA-AAAAA");
    auth_trabajo_recuperar(&rr);
    comprobar("y ningún código de recuperación la abre", !rr.ok);
}

static void autodestruccion()
{
    printf("Límite de fallos y autodestrucción (5.4)\n");
    auth_intento_correcto();
    for (int k = 0; k < 10; k++) auth_contar_intento();
    comprobar("10 fallos: toca la pregunta", auth_limite_superado() && auth_arranque(true) == ARR_PREGUNTA);
    auth_contar_intento_pregunta();
    comprobar("respuesta fallada (guardada antes de comprobar): borrado pendiente",
              auth_pregunta_agotada() && auth_arranque(true) == ARR_BORRADO_PENDIENTE);
    TrabajoBorrar b;
    auth_trabajo_autodestruir(&b);
    auth_reiniciar_contadores();
    comprobar("borrado: /carpeta_segura ya no existe", b.ok && !existe_en_disco("/carpeta_segura"));
    comprobar("el resto de la tarjeta sigue igual", existe_en_disco("/fuera.txt"));
    comprobar("después: asistente", auth_arranque(true) == ARR_SIN_BOVEDA);

    printf("Cabecera que falta o está dañada\n");
    ss_crear_carpeta("/carpeta_segura/borrando");
    ss_crear_carpeta("/carpeta_segura/prueba_diag");
    comprobar("solo restos sin valor (borrando, prueba_diag): asistente", auth_arranque(true) == ARR_SIN_BOVEDA);
    escribir_en_disco("/carpeta_segura/boveda.bvd", "datos sin cabecera");
    comprobar("datos sin cabecera: NO se empieza de cero sin preguntar", auth_arranque(true) == ARR_CABECERA_MAL);
    escribir_en_disco("/carpeta_segura/claves.bvk", "dañada");
    comprobar("cabecera dañada", auth_arranque(true) == ARR_CABECERA_MAL);

    // (V8) Tras volver a una versión anterior sin la copia, la V7 decía «dañada» y ofrecía «Empezar de cero». Ahora:
    // de una versión más nueva se dice tal cual (sin ese botón); dañada de verdad, como siempre.
    printf("Bóveda de una versión más nueva\n");
    escribir_en_disco("/carpeta_segura/claves.bvk", "BVDK\x02 conocida pero dañada");
    comprobar("cabecera de una versión conocida pero dañada: dañada", auth_arranque(true) == ARR_CABECERA_MAL);
    escribir_en_disco("/carpeta_segura/claves.bvk", "BVDK\x03 de una versión futura");
    uint8_t vc = 0, vd = 0;
    comprobar("cabecera de una versión que esta no conoce: «más nueva», no «dañada»",
              auth_arranque(true) == ARR_VERSION_NUEVA && auth_version_nueva(&vc, &vd) && vc == 3 && vd == 0);
    remove((g_raiz + "/carpeta_segura/claves.bvk").c_str());
    char ft[FORMATO_TAM_MAX];
    size_t fn = formato_texto(CAB_VERSION_MAX, BD_VERSION + 1, ft, sizeof(ft));
    escribir_en_disco("/carpeta_segura/formato.txt", std::string(ft, fn).c_str());
    comprobar("sin cabecera y formato.txt con datos más nuevos: «más nueva»",
              auth_arranque(true) == ARR_VERSION_NUEVA && auth_version_nueva(&vc, &vd) && vd == BD_VERSION + 1);
    fn = formato_texto(CAB_VERSION_MAX, BD_VERSION, ft, sizeof(ft));
    escribir_en_disco("/carpeta_segura/formato.txt", std::string(ft, fn).c_str());
    comprobar("sin cabecera y formato.txt de esta versión: dañada (como siempre)", auth_arranque(true) == ARR_CABECERA_MAL);
    escribir_en_disco("/carpeta_segura/formato.txt", "cualquier cosa");
    comprobar("formato.txt que no se entiende: no cuenta", auth_arranque(true) == ARR_CABECERA_MAL);
    {
        uint8_t c = 0, d = 0;
        bool ida = formato_texto(2, 7, ft, sizeof(ft)) > 0 && formato_entender(ft, strlen(ft), &c, &d) && c == 2 && d == 7;
        comprobar("formato.txt: se escribe y se lee igual; lo de otro programa no", ida && !formato_entender("BOVEDA", 6, &c, &d) &&
                  !formato_entender("hola\ncabecera 2\ndatos 7\n", 24, &c, &d));
        comprobar("formato_guardar: lo escribe y luego lo lee igual",
                  formato_guardar("/carpeta_segura", 2, 7) && formato_leer("/carpeta_segura", &c, &d) && c == 2 && d == 7);
    }
    auth_trabajo_autodestruir(&b);
    comprobar("«Empezar de cero» borra solo /carpeta_segura",
              b.ok && !existe_en_disco("/carpeta_segura") && existe_en_disco("/fuera.txt"));
    remove((g_raiz + "/fuera.txt").c_str());
    comprobar("la \"tarjeta\" queda como estaba", !existe_en_disco("/carpeta_segura") && !existe_en_disco("/fuera.txt"));
}

// V8: el par X25519 de las grabaciones. Una bóveda nueva lo trae; una de antes (cabecera v1) lo recibe al entrar
// (la cabecera pasa a la v2 y la DEK sigue abriéndose igual); la coacción hace uno nuevo.
static void par_x25519()
{
    printf("Par X25519 de las grabaciones (V8)\n");
    // Una bóveda «de antes»: cabecera v1 hecha a mano con la misma contraseña.
    ss_borrar_arbol("/carpeta_segura");
    ss_crear_carpeta("/carpeta_segura");
    CabeceraClaves c;
    uint8_t k[CLAVE_TAM], dek[CLAVE_TAM], otra[CLAVE_TAM], priv[X25519_TAM];
    bool ok = cab_nueva(&c, N) && trng_llenar(dek, CLAVE_TAM) && cab_derivar(c, c.sal_m, PWD, strlen(PWD), k) &&
              cab_envolver_maestra(&c, k, dek);
    cab_poner_mac(&c, g_mac);
    ok = ok && cab_guardar("/carpeta_segura", &c, dek) && ss_tamano("/carpeta_segura/claves.bvk") == CAB_TAM;
    comprobar("una bóveda de antes (cabecera v1, 904 bytes)", ok && auth_arranque(true) == ARR_LOGIN &&
                                                                 !cab_tiene_x25519(auth_cabecera()));
    bool cab_ok = false;
    ok = entrar(PWD, false, nullptr, &cab_ok, otra) == CLAVE_OK && cab_ok && memcmp(otra, dek, CLAVE_TAM) == 0;
    auth_intento_correcto();
    comprobar("al entrar, la cabecera pasa a la v2 (996 bytes, también la copia) con su par",
              ok && cab_tiene_x25519(auth_cabecera()) && ss_tamano("/carpeta_segura/claves.bvk") == CAB_TAM_V2 &&
                  ss_tamano("/carpeta_segura/claves_copia.bvk") == CAB_TAM_V2 &&
                  cab_x25519_privada(auth_cabecera(), dek, priv));
    uint8_t pub[X25519_TAM];
    memcpy(pub, auth_cabecera().x_pub, X25519_TAM);
    ok = auth_arranque(true) == ARR_LOGIN && cab_tiene_x25519(auth_cabecera()) &&
         memcmp(auth_cabecera().x_pub, pub, X25519_TAM) == 0 &&
         entrar(PWD, false, nullptr, &cab_ok, otra) == CLAVE_OK && cab_ok &&
         memcmp(auth_cabecera().x_pub, pub, X25519_TAM) == 0;
    auth_intento_correcto();
    comprobar("tras reiniciar: la misma pública, y entrar otra vez no la cambia", ok);
    // Otra pública puesta en la tarjeta (con la suma rehecha): la firma lo descubre al entrar.
    for (const char *nombre : {"/carpeta_segura/claves.bvk", "/carpeta_segura/claves_copia.bvk"}) {
        size_t n = 0;
        uint8_t *b = ss_leer(nombre, &n, CAB_TAM_MAX);
        if (b && n == CAB_TAM_V2) {
            b[840] ^= 0x40;
            sha256(b, n - HASH_TAM, b + n - HASH_TAM);
            ss_escribir_atomico(nombre, b, n, nullptr, nullptr, 0);
        }
        free(b);
    }
    ok = auth_arranque(true) == ARR_LOGIN && entrar(PWD, false, nullptr, &cab_ok, otra) == CLAVE_OK && !cab_ok &&
         !cab_x25519_privada(auth_cabecera(), dek, priv);
    auth_intento_correcto();
    comprobar("pública cambiada en la microSD: al entrar, la firma no cuadra (aviso)", ok);
    cripto_borrar(priv, sizeof(priv));
    cripto_borrar(dek, sizeof(dek));
    cripto_borrar(otra, sizeof(otra));
    cripto_borrar(k, sizeof(k));
    ss_borrar_arbol("/carpeta_segura");
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        printf("Uso: prueba_auth <carpeta temporal>\n");
        return 2;
    }
    g_raiz = argv[1];
    if (!ss_fijar_raiz(argv[1])) {
        printf("La carpeta temporal tiene una ruta demasiado larga: %s\n", argv[1]);
        return 2;
    }
    textos();
    contador();
    crear_y_entrar();
    ajustes_seguridad();
    coaccion();
    autodestruccion();
    par_x25519();
    printf("\n%s: %d pruebas, %d fallos\n", g_fallos ? "HAY FALLOS" : "TODO BIEN", g_pruebas, g_fallos);
    return g_fallos ? 1 : 0;
}
