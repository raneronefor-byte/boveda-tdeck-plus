// auth.cpp — Autenticación de la Bóveda (ver auth.h).
// Sin Arduino ni LVGL: se prueba también en la Raspberry Pi (pruebas/prueba_auth.sh).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "auth.h"
#include "copia_antes.h"
#include "basedatos.h"
#include "crypto.h"
#include "memoria.h"
#include "storage_seguro.h"
#include "utf8.h"

static const uint8_t VERSION_CONFIG = 1, VERSION_CONTADORES = 1;
static const char RUTA_BORRADO[] = CARPETA_SEGURA "/" AUTH_CARPETA_BORRADO;
// La carpeta de la "Bóveda de prueba" de Diagnóstico (DIR_PRUEBA_BOVEDA en autoprueba.h).
static const char NOMBRE_PRUEBA_DIAG[] = "prueba_diag";
static const char RUTA_PRUEBA_DIAG[] = CARPETA_SEGURA "/prueba_diag";

static AuthConfig s_cfg;
static AuthContadores s_cnt;
static bool s_iniciado = false;

// La cabecera de la tarjeta (no es secreta: está en la SD) y una copia de trabajo (la pila de la tarea de fondo es
// pequeña; un trabajo cada vez). En la PSRAM (V8: crece con el par X25519, sección 2): un solo puntero fijo.
struct CabsAuth {
    CabeceraClaves cab, tmp;
};
static CabsAuth *s_cabs = nullptr;
static CabsAuth &cabs()
{
    if (!s_cabs) {
        s_cabs = (CabsAuth *)mem_reservar(sizeof(CabsAuth));   // a cero
        if (!s_cabs) abort();   // (sin 2 KB de PSRAM al arrancar no hay nada que hacer: queda como fallo registrado)
    }
    return *s_cabs;
}
#define s_cab (cabs().cab)
#define s_tmp_cab (cabs().tmp)
static bool s_cab_cargada = false;
static bool s_sesion = false;
static uint8_t s_dek[CLAVE_TAM];      // la DEK, solo con la sesión abierta

// --- Estado ----------------------------------------------------------------------------
AuthConfig auth_config_defecto()
{
    AuthConfig c;
    memset(&c, 0, sizeof(c));
    c.version = VERSION_CONFIG;
    c.limite_fallos = 10;
    c.intentos_pregunta = 1;
    c.retraso_max_s = 900;     // 15 min
    c.bloqueo_s = 300;         // 5 min (5.7)
    return c;
}

static AuthContadores contadores_cero()
{
    AuthContadores c;
    memset(&c, 0, sizeof(c));
    c.version = VERSION_CONTADORES;
    c.pregunta = 0xFF;
    return c;
}

static bool limite_valido(uint8_t v) { return v >= 1 && v <= 50; }
static bool intentos_validos(uint8_t v) { return v >= 1 && v <= 5; }
static bool retraso_valido(uint16_t v) { return v >= 30 && v <= 3600; }
static bool bloqueo_valido(uint16_t v) { return v >= 30 && v <= 3600; }

bool auth_config_valida(const AuthConfig &c)
{
    return limite_valido(c.limite_fallos) && intentos_validos(c.intentos_pregunta) && retraso_valido(c.retraso_max_s) &&
           bloqueo_valido(c.bloqueo_s);
}

void auth_iniciar()
{
    s_cfg = auth_config_defecto();
    AuthConfig c;
    if (auth_nvs_leer_config(&c) && c.version == VERSION_CONFIG) {
        // Lo que esté fuera de rango (NVS tocada a mano) se queda con el valor por defecto.
        if (limite_valido(c.limite_fallos)) s_cfg.limite_fallos = c.limite_fallos;
        if (intentos_validos(c.intentos_pregunta)) s_cfg.intentos_pregunta = c.intentos_pregunta;
        if (retraso_valido(c.retraso_max_s)) s_cfg.retraso_max_s = c.retraso_max_s;
        if (bloqueo_valido(c.bloqueo_s)) s_cfg.bloqueo_s = c.bloqueo_s;
    }
    s_cnt = contadores_cero();
    AuthContadores k;
    if (auth_nvs_leer_contadores(&k) && k.version == VERSION_CONTADORES) s_cnt = k;
    s_iniciado = true;
}

static void asegurar_iniciado()
{
    if (!s_iniciado) auth_iniciar();
}

const AuthConfig &auth_config()
{
    asegurar_iniciado();
    return s_cfg;
}

const uint8_t AUTH_OPC_LIMITE[] = {5, 10, 15, 20};
const uint8_t AUTH_OPC_INTENTOS[] = {1, 2, 3};
const uint16_t AUTH_OPC_RETRASO[] = {60, 300, 900, 1800, 3600};
const uint16_t AUTH_OPC_BLOQUEO[] = {60, 120, 300, 600, 900, 1800};
const size_t AUTH_N_OPC_LIMITE = sizeof(AUTH_OPC_LIMITE) / sizeof(AUTH_OPC_LIMITE[0]);
const size_t AUTH_N_OPC_INTENTOS = sizeof(AUTH_OPC_INTENTOS) / sizeof(AUTH_OPC_INTENTOS[0]);
const size_t AUTH_N_OPC_RETRASO = sizeof(AUTH_OPC_RETRASO) / sizeof(AUTH_OPC_RETRASO[0]);
const size_t AUTH_N_OPC_BLOQUEO = sizeof(AUTH_OPC_BLOQUEO) / sizeof(AUTH_OPC_BLOQUEO[0]);

bool auth_set_config(const AuthConfig &c)
{
    asegurar_iniciado();
    AuthConfig n = c;
    n.version = VERSION_CONFIG;
    n.reservado = 0;
    if (!auth_config_valida(n) || !auth_nvs_guardar_config(n)) return false;
    s_cfg = n;
    return true;
}

const AuthContadores &auth_contadores()
{
    asegurar_iniciado();
    return s_cnt;
}

uint32_t auth_retraso_ms_cfg(uint16_t fallos, const AuthConfig &c)
{
    static const uint16_t SERIE[] = {0, 1, 2, 5, 10, 30};   // segundos
    uint32_t s;
    if (fallos < sizeof(SERIE) / sizeof(SERIE[0])) {
        s = SERIE[fallos];
    } else {
        s = 30;   // y luego doblando
        for (uint16_t i = 5; i < fallos && s < c.retraso_max_s; i++) s *= 2;
    }
    if (s > c.retraso_max_s) s = c.retraso_max_s;
    return s * 1000u;
}

uint32_t auth_retraso_ms(uint16_t fallos) { return auth_retraso_ms_cfg(fallos, auth_config()); }

static bool guardar_contadores() { return auth_nvs_guardar_contadores(s_cnt); }

bool auth_contar_intento()
{
    asegurar_iniciado();
    if (s_cnt.fallos < 0xFFFF) s_cnt.fallos++;
    return guardar_contadores();
}

void auth_intento_correcto()
{
    asegurar_iniciado();
    s_cnt = contadores_cero();
    guardar_contadores();
}

void auth_deshacer_intento()
{
    asegurar_iniciado();
    if (s_cnt.fallos) s_cnt.fallos--;
    guardar_contadores();
}

bool auth_limite_superado()
{
    asegurar_iniciado();
    return s_cnt.fallos >= s_cfg.limite_fallos;
}

bool auth_contar_intento_pregunta()
{
    asegurar_iniciado();
    if (s_cnt.fallos_pregunta < 0xFF) s_cnt.fallos_pregunta++;
    return guardar_contadores();
}

bool auth_pregunta_agotada()
{
    asegurar_iniciado();
    return s_cnt.fallos_pregunta >= s_cfg.intentos_pregunta;
}

uint8_t auth_intentos_pregunta_quedan()
{
    asegurar_iniciado();
    return auth_pregunta_agotada() ? 0 : (uint8_t)(s_cfg.intentos_pregunta - s_cnt.fallos_pregunta);
}

void auth_reiniciar_contadores() { auth_intento_correcto(); }

uint8_t auth_pregunta_control()
{
    asegurar_iniciado();
    uint8_t n = s_cab_cargada ? s_cab.num_preguntas : 0;
    if (n == 0) return 0xFF;
    if (s_cnt.pregunta < n) return s_cnt.pregunta;
    uint8_t r = 0;
    if (!trng_llenar(&r, 1)) r = 0;
    s_cnt.pregunta = (uint8_t)(r % n);
    guardar_contadores();
    return s_cnt.pregunta;
}

// --- Arranque ------------------------------------------------------------------------------
static bool hay_archivo_cabecera()
{
    const char *nombres[2] = {ARCHIVO_CLAVES, ARCHIVO_CLAVES_COPIA};
    for (int i = 0; i < 2; i++) {
        char r[SS_RUTA_MAX], t[SS_RUTA_MAX];
        snprintf(r, sizeof(r), "%s/%s", CARPETA_SEGURA, nombres[i]);
        if (ss_existe(r)) return true;
        if (ss_ruta_tmp(r, t, sizeof(t)) && ss_existe(t)) return true;
    }
    return false;
}

bool auth_version_nueva(uint8_t *cab, uint8_t *datos)
{
    uint8_t vc = cab_version_en_tarjeta(CARPETA_SEGURA), fc = 0, fd = 0;
    bool fmt = formato_leer(CARPETA_SEGURA, &fc, &fd);
    if (fc > vc) vc = fc;
    if (cab) *cab = vc;
    if (datos) *datos = fmt ? fd : 0;
    return vc > CAB_VERSION_MAX || (fmt && fd > BD_VERSION);
}

EstadoArranque auth_arranque(bool sd_lista)
{
    auth_iniciar();
    s_cab_cargada = false;
    if (!sd_lista) return ARR_SIN_SD;
    // Se falló la pregunta de autodestrucción y el borrado no terminó (se cortó la luz,
    // o se apagó a mitad de comprobar la última respuesta): se termina ahora.
    if (auth_pregunta_agotada()) return ARR_BORRADO_PENDIENTE;
    uint8_t origen = 0;
    if (cab_cargar(CARPETA_SEGURA, &s_cab, &origen)) {
        s_cab_cargada = true;
        if (auth_limite_superado()) return ARR_PREGUNTA;
        if (!auth_mac_coincide()) return ARR_VINCULAR;
        return ARR_LOGIN;
    }
    memset(&s_cab, 0, sizeof(s_cab));
    // (V8) De una versión más nueva (p. ej. tras volver a esta sin la copia de la bóveda): se dice tal cual.
    if (auth_version_nueva(nullptr, nullptr)) return ARR_VERSION_NUEVA;
    // Sin cabecera válida: si hay archivos de cabecera o datos, NO se empieza de cero sin
    // preguntar (quizá el usuario tiene una copia de la carpeta en el ordenador).
    static const char *const IGNORAR[2] = {AUTH_CARPETA_BORRADO, NOMBRE_PRUEBA_DIAG};
    if (hay_archivo_cabecera() || ss_contar_entradas(CARPETA_SEGURA, IGNORAR, 2) > 0) return ARR_CABECERA_MAL;
    return ARR_SIN_BOVEDA;
}

const CabeceraClaves &auth_cabecera() { return s_cab; }

bool auth_mac_coincide()
{
    uint8_t m[6];
    auth_mac_equipo(m);
    return s_cab_cargada && memcmp(m, s_cab.mac, 6) == 0;
}

// --- Sesión ----------------------------------------------------------------------------------
bool auth_sesion_abierta() { return s_sesion; }

const uint8_t *auth_dek() { return s_sesion ? s_dek : nullptr; }

void auth_abrir_sesion(const uint8_t dek[CLAVE_TAM])
{
    memcpy(s_dek, dek, CLAVE_TAM);
    s_sesion = true;
}

void auth_cerrar_sesion()
{
    cripto_borrar(s_dek, sizeof(s_dek));
    s_sesion = false;
}

// --- Textos ------------------------------------------------------------------------------------
size_t auth_caracteres(const char *utf8) { return utf8 ? utf8_longitud(utf8) : 0; }

bool auth_normalizar_respuesta(const char *in, bool minusculas, char *out, size_t n)
{
    if (!in || !out || n == 0) return false;
    size_t u = 0;
    bool espacio = false;
    for (const unsigned char *p = (const unsigned char *)in; *p; p++) {
        unsigned char ch = *p;
        if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') {
            espacio = (u > 0);   // los del principio no cuentan; los de en medio, uno
            continue;
        }
        if (espacio) {
            if (u + 1 >= n) goto no_cabe;
            out[u++] = ' ';
            espacio = false;
        }
        if (minusculas) {
            if (ch >= 'A' && ch <= 'Z') {
                ch = (unsigned char)(ch + 32);
            } else if (ch == 0xC3 && p[1] >= 0x80 && p[1] <= 0x9E && p[1] != 0x97) {
                // U+00C0..U+00DE (menos el signo ×): Á É Í Ó Ú Ü Ñ… -> á é í ó ú ü ñ…
                if (u + 2 >= n) goto no_cabe;
                out[u++] = (char)0xC3;
                out[u++] = (char)(p[1] + 0x20);
                p++;
                continue;
            }
        }
        if (u + 1 >= n) goto no_cabe;
        out[u++] = (char)ch;
    }
    out[u] = 0;
    return u > 0;
no_cabe:
    cripto_borrar(out, n);
    return false;
}

ErrorClave auth_validar_nueva(const char *clave, const char *repetida)
{
    size_t n = auth_caracteres(clave);
    if (n < AUTH_MIN_CONTRASENA) return CLAVE_CORTA;
    if (n > AUTH_MAX_CONTRASENA || strlen(clave) >= AUTH_TXT_MAX) return CLAVE_LARGA;
    if (!repetida || strcmp(clave, repetida) != 0) return CLAVE_NO_COINCIDEN;
    return CLAVE_VALIDA;
}

// --- Trabajos ----------------------------------------------------------------------------------
// Pregunta i: texto, sal nueva y hash = PBKDF2(respuesta ya normalizada, su sal, N).
static bool poner_pregunta(CabeceraClaves *c, uint8_t i, const char *texto, const char *resp)
{
    uint8_t h[HASH_TAM];
    bool ok = cab_preparar_pregunta(c, i, texto) && cab_derivar(*c, c->pregunta[i].sal, resp, strlen(resp), h);
    if (ok) cab_fijar_respuesta(c, i, h);
    cripto_borrar(h, sizeof(h));
    return ok;
}

static bool poner_preguntas(CabeceraClaves *c, const DatosPreguntas &p, volatile uint8_t *paso)
{
    if (p.num < 1 || p.num > CAB_MAX_PREGUNTAS) return false;
    memset(c->pregunta, 0, sizeof(c->pregunta));
    c->num_preguntas = 0;
    if (p.minusculas) c->opciones |= CAB_OPC_MINUSCULAS;
    else c->opciones &= (uint8_t)~CAB_OPC_MINUSCULAS;
    for (uint8_t i = 0; i < p.num; i++) {
        if (paso) *paso = (uint8_t)(*paso + 1);
        if (!p.texto[i][0] || !p.respuesta[i][0] || !poner_pregunta(c, i, p.texto[i], p.respuesta[i]))
            return false;
    }
    return true;
}

static bool crear(TrabajoCrear *t, uint8_t k[CLAVE_TAM], char norm[CODIGO_REC_NORM])
{
    uint32_t n = t->iteraciones;
    t->paso = 1;
    if (!n && !pbkdf2_calibrar(PBKDF2_OBJETIVO_MS, &t->iter_por_s, &n)) return false;
    // El código de coacción tiene que ser distinto de la contraseña (5.5).
    if (!t->contrasena[0] || strcmp(t->contrasena, t->coaccion) == 0) return false;
    if (!cab_nueva(&t->cab, n)) return false;
    uint8_t mac[6];
    auth_mac_equipo(mac);
    cab_poner_mac(&t->cab, mac);
    if (!trng_llenar(t->dek, CLAVE_TAM)) return false;
    if (!cab_poner_x25519(&t->cab, t->dek)) return false;   // (V8) el par de las grabaciones, desde el principio
    if (!codigo_rec_generar(t->codigo) || !codigo_rec_normalizar(t->codigo, norm)) return false;
    t->paso = 2;
    if (!cab_derivar(t->cab, t->cab.sal_m, t->contrasena, strlen(t->contrasena), k) ||
        !cab_envolver_maestra(&t->cab, k, t->dek))
        return false;
    t->paso = 3;
    if (!cab_derivar(t->cab, t->cab.sal_r, norm, strlen(norm), k) || !cab_envolver_recuperacion(&t->cab, k, t->dek))
        return false;
    if (t->coaccion[0]) {
        t->paso = 4;
        if (!cab_derivar(t->cab, t->cab.sal_m, t->coaccion, strlen(t->coaccion), k) || !cab_poner_coaccion(&t->cab, k))
            return false;
    }
    return poner_preguntas(&t->cab, t->preg, &t->paso);
}

void auth_trabajo_crear(void *arg)
{
    TrabajoCrear *t = (TrabajoCrear *)arg;
    t->ok = false;
    t->paso = 0;
    t->pasos = (uint8_t)(3 + (t->coaccion[0] ? 1 : 0) + t->preg.num);
    uint8_t k[CLAVE_TAM];
    char norm[CODIGO_REC_NORM];
    bool ok = crear(t, k, norm);
    cripto_borrar(k, sizeof(k));
    cripto_borrar(norm, sizeof(norm));
    if (!ok) {
        cripto_borrar(t->dek, sizeof(t->dek));
        cripto_borrar(t->codigo, sizeof(t->codigo));
        cripto_borrar(&t->cab, sizeof(t->cab));
    }
    t->ok = ok;
}

void auth_trabajo_guardar_nueva(void *arg)
{
    TrabajoCrear *t = (TrabajoCrear *)arg;
    t->ok = false;
    // Nunca encima de otra bóveda (p. ej. si se cambió la microSD durante el asistente).
    t->ya_habia = hay_archivo_cabecera();
    if (t->ya_habia) return;
    // Restos sin valor: lo apartado tras una coacción y una prueba de Diagnóstico cortada.
    ss_borrar_arbol(RUTA_BORRADO);
    ss_borrar_arbol(RUTA_PRUEBA_DIAG);
    if (!cab_guardar(CARPETA_SEGURA, &t->cab, t->dek)) return;
    s_cab = t->cab;
    s_cab_cargada = true;
    t->ok = true;
}

void auth_crear_borrar(TrabajoCrear *t) { cripto_borrar(t, sizeof(*t)); }

// Vinculación (5.6): la MAC de este T-Deck en la cabecera (tras entrar con la contraseña).
static void vincular(const uint8_t dek[CLAVE_TAM])
{
    uint8_t mac[6];
    auth_mac_equipo(mac);
    s_tmp_cab = s_cab;
    cab_poner_mac(&s_tmp_cab, mac);
    if (cab_guardar(CARPETA_SEGURA, &s_tmp_cab, dek)) s_cab = s_tmp_cab;
    cripto_borrar(&s_tmp_cab, sizeof(s_tmp_cab));
}

// V8: el par X25519 de las grabaciones. Las bóvedas de antes (cabecera v1) lo reciben al entrar la primera vez: la
// cabecera pasa a la versión 2 (con ella, la V7 ya no abre la bóveda: 7.1). Si no se puede guardar, sigue como
// estaba (se volverá a intentar la próxima vez) y sin grabar con clave pública.
static void asegurar_x25519(const uint8_t dek[CLAVE_TAM])
{
    if (cab_tiene_x25519(s_cab)) return;
    s_tmp_cab = s_cab;
    if (cab_poner_x25519(&s_tmp_cab, dek) && cab_guardar(CARPETA_SEGURA, &s_tmp_cab, dek)) s_cab = s_tmp_cab;
    cripto_borrar(&s_tmp_cab, sizeof(s_tmp_cab));
}

// V9 (7.1): justo antes de convertir los datos a un formato nuevo (antes de escribir nada), la copia de antes. Si no
// se puede hacer, esta vez no se convierte la cabecera (se volverá a intentar la próxima).
static uint8_t copia_antes_de_convertir()
{
    if (!antes_hace_falta(CARPETA_SEGURA)) return ANTES_NADA;
    return antes_copiar(CARPETA_SEGURA) ? ANTES_HECHA : ANTES_FALLO;
}

// V8: ¿la privada de las grabaciones se abre con esta DEK y da la pública de la cabecera? (Sin par, nada que mirar.)
static bool x25519_ok(const CabeceraClaves &c, const uint8_t dek[CLAVE_TAM])
{
    if (!cab_tiene_x25519(c)) return true;
    uint8_t p[X25519_TAM];
    bool ok = cab_x25519_privada(c, dek, p);
    cripto_borrar(p, sizeof(p));
    return ok;
}

// V8, al reparar una cabecera manipulada: si el par X25519 no cuadra (alguien cambió la pública), se prueba con la
// copia de la pública que apuntó este T-Deck en la NVS ('conocida'). Si tampoco, el par se cambia por uno nuevo (las
// grabaciones con el par de antes ya no se podían abrir): así nunca se graba hacia una pública que no es la suya.
static bool reparar_x25519(CabeceraClaves *c, const uint8_t dek[CLAVE_TAM], const uint8_t *conocida, bool *nuevo)
{
    *nuevo = false;
    if (x25519_ok(*c, dek)) return true;
    if (conocida) {
        uint8_t antes[X25519_TAM];
        memcpy(antes, c->x_pub, X25519_TAM);
        memcpy(c->x_pub, conocida, X25519_TAM);
        if (x25519_ok(*c, dek)) return true;
        memcpy(c->x_pub, antes, X25519_TAM);
    }
    *nuevo = true;
    return cab_poner_x25519(c, dek);
}

// Coacción (5.5 y D3). Primero se destruyen las cabeceras (sobrescritas con el TRNG): sin
// ellas, nada de lo que hay se puede descifrar. Después se aparta todo lo demás (renombrar
// es instantáneo; se borra en segundo plano) y se crea una bóveda VACÍA con la misma pinta
// (misma N, misma sal maestra y mismas preguntas) que se abre con el código de coacción.
// Así parece que el acceso fue correcto, también si luego se reinicia el T-Deck.
static void boveda_vacia(const uint8_t k[CLAVE_TAM], uint8_t dek[CLAVE_TAM])
{
    s_tmp_cab = s_cab;
    cab_destruir(CARPETA_SEGURA);
    antes_destruir_claves(CARPETA_SEGURA);   // (V9) la de la copia de antes de cambiar de formato, también
    ss_apartar(CARPETA_SEGURA, AUTH_CARPETA_BORRADO);

    CabeceraClaves &n = s_tmp_cab;
    n.generacion = 0;
    uint8_t mac[6];
    auth_mac_equipo(mac);
    cab_poner_mac(&n, mac);
    // La ranura de recuperación queda inservible (la bóveda vacía no tiene código en papel).
    // (V8) Con su propio par X25519 nuevo (el de antes se va con la DEK de antes).
    bool ok = trng_llenar(dek, CLAVE_TAM) && cab_nueva_sal_recuperacion(&n) &&
              trng_llenar(n.nonce_r, NONCE_TAM) && trng_llenar(n.dek_r, CLAVE_TAM) &&
              trng_llenar(n.tag_r, TAG_TAM) && cab_quitar_coaccion(&n) && cab_envolver_maestra(&n, k, dek) &&
              cab_poner_x25519(&n, dek);
    if (ok) ok = cab_guardar(CARPETA_SEGURA, &n, dek);
    // La cabecera de antes desaparece también de la RAM.
    cripto_borrar(&s_cab, sizeof(s_cab));
    s_cab = n;
    s_cab_cargada = ok;
    cripto_borrar(&s_tmp_cab, sizeof(s_tmp_cab));
}

void auth_trabajo_entrar(void *arg)
{
    TrabajoEntrar *t = (TrabajoEntrar *)arg;
    t->res = CLAVE_MAL;
    t->coaccion = false;
    t->cabecera_ok = false;
    t->antes = ANTES_NADA;
    uint8_t k[CLAVE_TAM];
    // UNA sola derivación por intento (5.5): sirve para la contraseña y para la coacción.
    bool ok = s_cab_cargada && cab_derivar(s_cab, s_cab.sal_m, t->entrada, strlen(t->entrada), k);
    cripto_borrar(t->entrada, sizeof(t->entrada));
    if (ok) {
        ResultadoClave r = cab_abrir(s_cab, k, t->dek);
        if (r == CLAVE_COACCION) {
            t->coaccion = true;
            boveda_vacia(k, t->dek);
            t->cabecera_ok = true;
            r = CLAVE_OK;   // nada lo delata
        } else if (r == CLAVE_OK) {
            t->cabecera_ok = cab_comprobar_hmac(s_cab, t->dek) && x25519_ok(s_cab, t->dek);
            t->antes = t->cabecera_ok ? copia_antes_de_convertir() : (uint8_t)ANTES_NADA;
            if (t->cabecera_ok && t->vincular) vincular(t->dek);
            if (t->cabecera_ok && t->antes != ANTES_FALLO) asegurar_x25519(t->dek);
        }
        t->res = r;
    }
    cripto_borrar(k, sizeof(k));
}

void auth_trabajo_recuperar(void *arg)
{
    TrabajoRecuperar *t = (TrabajoRecuperar *)arg;
    t->ok = t->cabecera_ok = false;
    t->antes = ANTES_NADA;
    char norm[CODIGO_REC_NORM];
    uint8_t k[CLAVE_TAM];
    bool ok = s_cab_cargada && codigo_rec_normalizar(t->codigo, norm) &&
              cab_derivar(s_cab, s_cab.sal_r, norm, strlen(norm), k);
    cripto_borrar(t->codigo, sizeof(t->codigo));
    if (ok && cab_abrir_recuperacion(s_cab, k, t->dek)) {
        t->ok = true;
        t->cabecera_ok = cab_comprobar_hmac(s_cab, t->dek) && x25519_ok(s_cab, t->dek);
        t->antes = t->cabecera_ok ? copia_antes_de_convertir() : (uint8_t)ANTES_NADA;
        if (t->cabecera_ok && t->antes != ANTES_FALLO) asegurar_x25519(t->dek);
    } else {
        cripto_borrar(t->dek, sizeof(t->dek));
    }
    cripto_borrar(norm, sizeof(norm));
    cripto_borrar(k, sizeof(k));
}

void auth_trabajo_pregunta(void *arg)
{
    TrabajoPregunta *t = (TrabajoPregunta *)arg;
    t->ok = false;
    char norm[AUTH_RESP_MAX];
    uint8_t h[HASH_TAM];
    bool minus = (s_cab.opciones & CAB_OPC_MINUSCULAS) != 0;
    if (s_cab_cargada && t->indice < s_cab.num_preguntas &&
        auth_normalizar_respuesta(t->respuesta, minus, norm, sizeof(norm)) &&
        cab_derivar(s_cab, s_cab.pregunta[t->indice].sal, norm, strlen(norm), h))
        t->ok = cab_comprobar_respuesta(s_cab, t->indice, h);
    cripto_borrar(t->respuesta, sizeof(t->respuesta));
    cripto_borrar(norm, sizeof(norm));
    cripto_borrar(h, sizeof(h));
}

bool auth_aplicar_cambios(CabeceraClaves *cp, TrabajoActualizar *t)
{
    CabeceraClaves &c = *cp;
    t->coaccion_es_clave = false;
    uint8_t k[CLAVE_TAM], prueba[CLAVE_TAM];
    char norm[CODIGO_REC_NORM];
    bool ok = true;
    if (t->con_contrasena) {
        // Sal maestra nueva: la DEK se vuelve a envolver; los datos no se recifran (4).
        ok = cab_nueva_sal_maestra(&c) &&   // también quita la coacción: depende de la sal
             cab_derivar(c, c.sal_m, t->contrasena, strlen(t->contrasena), k) &&
             cab_envolver_maestra(&c, k, t->dek);
    }
    if (ok && t->con_coaccion) {
        if (t->coaccion[0]) {
            ok = cab_derivar(c, c.sal_m, t->coaccion, strlen(t->coaccion), k);
            // Distinto de la contraseña maestra (5.5): si con él se abre la bóveda, no vale.
            if (ok && cab_abrir(c, k, prueba) == CLAVE_OK) {
                t->coaccion_es_clave = true;
                ok = false;
            }
            ok = ok && cab_poner_coaccion(&c, k);
        } else {
            ok = cab_quitar_coaccion(&c);
        }
    }
    if (ok && t->con_preguntas) ok = poner_preguntas(&c, t->preg, nullptr);
    if (ok && t->con_codigo) {
        // Código de recuperación nuevo (5.3): sal nueva y otra copia de la DEK envuelta con él. La
        // copia del código anterior queda sustituida: ese código deja de valer.
        ok = codigo_rec_normalizar(t->codigo, norm) && cab_nueva_sal_recuperacion(&c) &&
             cab_derivar(c, c.sal_r, norm, strlen(norm), k) && cab_envolver_recuperacion(&c, k, t->dek);
    }
    cripto_borrar(k, sizeof(k));
    cripto_borrar(prueba, sizeof(prueba));
    cripto_borrar(norm, sizeof(norm));
    return ok;
}

void auth_trabajo_actualizar(void *arg)
{
    TrabajoActualizar *t = (TrabajoActualizar *)arg;
    t->ok = false;
    t->coaccion_es_clave = false;
    s_tmp_cab = s_cab;
    CabeceraClaves &c = s_tmp_cab;
    bool ok = s_cab_cargada && auth_aplicar_cambios(&c, t) &&
              reparar_x25519(&c, t->dek, t->con_xpub ? t->xpub : nullptr, &t->x25519_nuevo);
    if (ok) {
        uint8_t mac[6];
        auth_mac_equipo(mac);
        cab_poner_mac(&c, mac);
        ok = cab_guardar(CARPETA_SEGURA, &c, t->dek);
    }
    if (ok) s_cab = c;
    cripto_borrar(&s_tmp_cab, sizeof(s_tmp_cab));
    // (V9, 7.1) La copia de antes de cambiar de formato lleva la DEK envuelta con la contraseña y el código de
    // entonces: al cambiar cualquiera de los dos, fuera (borrado seguro).
    if (ok && (t->con_contrasena || t->con_codigo)) antes_borrar(CARPETA_SEGURA);
    t->ok = ok;
}

bool auth_comprobar_en(const CabeceraClaves &c, const char *entrada, const uint8_t dek_sesion[CLAVE_TAM])
{
    uint8_t k[CLAVE_TAM], dek[CLAVE_TAM];
    bool ok = entrada && entrada[0] && cab_derivar(c, c.sal_m, entrada, strlen(entrada), k) &&
              cab_abrir(c, k, dek) == CLAVE_OK && cripto_iguales(dek, dek_sesion, CLAVE_TAM);
    cripto_borrar(k, sizeof(k));
    cripto_borrar(dek, sizeof(dek));
    return ok;
}

void auth_trabajo_comprobar(void *arg)
{
    TrabajoComprobar *t = (TrabajoComprobar *)arg;
    t->ok = s_sesion && s_cab_cargada && auth_comprobar_en(s_cab, t->entrada, s_dek);
    cripto_borrar(t->entrada, sizeof(t->entrada));
}

void auth_actualizar_borrar(TrabajoActualizar *t) { cripto_borrar(t, sizeof(*t)); }

void auth_trabajo_autodestruir(void *arg)
{
    TrabajoBorrar *t = (TrabajoBorrar *)arg;
    // 5.4: primero las cabeceras de claves (y sus copias), sobrescritas con el TRNG;
    // después, toda /carpeta_segura. Nada de fuera de esa carpeta.
    bool a = cab_destruir(CARPETA_SEGURA);
    a = antes_destruir_claves(CARPETA_SEGURA) && a;   // (V9) también la de la copia de antes de cambiar de formato
    bool b = ss_borrar_arbol(CARPETA_SEGURA);
    cripto_borrar(&s_cab, sizeof(s_cab));
    s_cab_cargada = false;
    if (t) t->ok = a && b;
}

bool auth_hay_apartado() { return ss_existe(RUTA_BORRADO); }

void auth_trabajo_borrar_apartado(void *arg)
{
    TrabajoBorrar *t = (TrabajoBorrar *)arg;
    bool ok = ss_borrar_arbol(RUTA_BORRADO);
    if (t) t->ok = ok;
}
