// prueba_versiones.cpp — Se ejecuta en la Raspberry Pi, NO en el T-Deck.
// Comprueba que la versión de ahora abre los datos de TODAS las versiones publicadas y los convierte sin perder
// nada. Cada bóveda de pruebas/versiones/datos/<versión>/ la creó el código de esa versión
// (pruebas/versiones/generar.sh) con datos FALSOS (pruebas/versiones/datos_falsos.h). Aquí, con el código de
// ahora: ajustes de la NVS, contraseña, código de recuperación, pregunta, base de datos (todo lo que esa versión
// guardaba), archivo, grabaciones (también la cortada por un corte de luz), guardar en el formato nuevo y volver
// a abrir, la copia de backup/ y, al final, el código de coacción.
// Uso: ./pruebas/prueba_versiones.sh
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <sys/random.h>
#include "../src/ajustes.h"
#include "../src/auth.h"
#include "../src/copia_antes.h"
#include "../src/version.h"
#include "../src/basedatos.h"
#include "../src/boveda.h"
#include "../src/crypto.h"
#include "../src/flujo.h"
#include "../src/memoria.h"
#include "../src/storage_seguro.h"
#include "versiones/datos_falsos.h"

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

// La "NVS": lo que guardó la versión antigua (nvs/*.nvs).
static std::string g_nvs;
static bool leer_bin(const char *nombre, void *d, size_t n)
{
    FILE *f = fopen((g_nvs + "/" + nombre).c_str(), "rb");
    if (!f) return false;
    size_t k = fread(d, 1, n, f);
    int extra = fgetc(f);
    fclose(f);
    return k == n && extra == EOF;   // del mismo tamaño exacto, como pide getBytesLength()
}
bool auth_nvs_leer_contadores(AuthContadores *c) { return leer_bin("auth.nvs", c, sizeof(*c)); }
bool auth_nvs_guardar_contadores(const AuthContadores &) { return true; }
bool auth_nvs_leer_config(AuthConfig *c) { return leer_bin("auth_cfg.nvs", c, sizeof(*c)); }
bool auth_nvs_guardar_config(const AuthConfig &) { return true; }
void auth_mac_equipo(uint8_t mac[6])
{
    static const uint8_t m[6] = {0x02, 0x00, 0x00, 0x00, 0x00, 0x01};
    memcpy(mac, m, 6);
}

static int g_fallos = 0, g_pruebas = 0;
static void comprobar(const char *nombre, bool ok)
{
    g_pruebas++;
    if (!ok) g_fallos++;
    printf("  %s %s\n", ok ? "OK  " : "MAL ", nombre);
}
static bool igual(const Texto &t, const char *s) { return !strcmp(t.c(), s); }

// ¿Está todo lo que guardaba una base de datos de la versión 'v'?
static bool bd_completa(const BaseDatos &bd, int v, const char **que, bool cortada_cerrada = false)
{
#define MIRA(cond, txt) do { if (!(cond)) { *que = txt; return false; } } while (0)
    MIRA(bd.notas.size() == 2, "notas");
    MIRA(igual(bd.notas[0].titulo, VF_NOTA1_T) && igual(bd.notas[0].texto, VF_NOTA1_X) && bd.notas[0].color == 3 &&
             bd.notas[0].mod == 1000, "nota 1");
    MIRA(igual(bd.notas[1].titulo, VF_NOTA2_T) && igual(bd.notas[1].texto, VF_NOTA2_X), "nota 2");
    MIRA(bd.entradas.size() == 2, "contraseñas");
    const Entrada &m = bd.entradas[0], &g = bd.entradas[1];
    MIRA(igual(m.web, VF_MIA_WEB) && igual(m.nombre, VF_MIA_NOMBRE) && igual(m.usuario, VF_MIA_USU) &&
             igual(m.clave, VF_MIA_CLAVE) && igual(m.nota, VF_MIA_NOTA) && m.origen == ORIGEN_MIA, "contraseña «Mía»");
    MIRA(igual(g.web, VF_GOO_WEB) && igual(g.usuario, VF_GOO_USU) && igual(g.clave, VF_GOO_CLAVE) &&
             g.origen == ORIGEN_GOOGLE, "contraseña «Google»");
    if (v >= 7) {
        MIRA(igual(m.pendiente, VF_PENDIENTE), "contraseña pendiente");
        MIRA(m.historial.size() == 2 && igual(m.historial[0].clave, VF_VIEJA1) && m.historial[0].fecha == 1710000000u &&
                 igual(m.historial[1].clave, VF_VIEJA2), "historial");
    } else {
        MIRA(m.pendiente.vacio() && m.historial.empty(), "sin pendiente ni historial");
    }
    MIRA(bd.dias.size() == 1 && bd.dias[0].fecha == VF_DIA && igual(bd.dias[0].texto, VF_DIA_X), "nota de día");
    MIRA(bd.lugares.size() == 1 && bd.lugares[0].lat_e7 == VF_LAT && bd.lugares[0].lon_e7 == VF_LON &&
             igual(bd.lugares[0].nombre, VF_LUGAR), "lugar");
    MIRA(bd.totp.size() == 1 && bd.totp[0].digitos == 8 && bd.totp[0].periodo == 60 && bd.totp[0].alg == 1 &&
             igual(bd.totp[0].nombre, VF_OTP_NOMBRE) && igual(bd.totp[0].secreto, VF_OTP_SEC), "cuenta OTP");
    MIRA(bd.calc.size() == 1 && igual(bd.calc[0].expr, VF_CALC_E) && igual(bd.calc[0].res, VF_CALC_R), "calculadora");
    MIRA(bd.redes.size() == 1 && igual(bd.redes[0].ssid, VF_RED_SSID) && igual(bd.redes[0].clave, VF_RED_CLAVE),
         "red Wi-Fi");
    MIRA(bd.wifi_preguntar == 1 && bd.tiempo_lugar == bd.lugares[0].id, "ajustes del Wi-Fi y del tiempo");
    MIRA(igual(bd.web_clave, VF_WEB_CLAVE) && igual(bd.web_cert, VF_WEB_CERT) && bd.web_https == 1, "Transferir");
    MIRA(bd.web_aprobar == 0, "entrar en la web: con contraseña, como antes (V5)");
    MIRA(bd.gen.frase == 1 && bd.gen.largo == VF_GEN_LARGO && bd.gen.simbolos == GEN_SIM_MIOS &&
             !strcmp(bd.gen.mios, VF_GEN_MIOS) && bd.gen.palabras == 5 && bd.gen.sep == '.', "opciones del generador");
    MIRA(bd.archivos.size() == 1 && !strcmp(bd.archivos[0].fid, VF_ARCH_FID) &&
             igual(bd.archivos[0].nombre, VF_ARCH_NOMBRE) && bd.archivos[0].tam == strlen(VF_ARCH_TXT), "archivo");
    if (v >= 6) {
        MIRA(bd.grab_vol == 8 && bd.grab_sens == 2, "volumen y micrófono de la grabadora");
        MIRA(bd.grabaciones.size() == 2, "grabaciones");
        const GrabacionBd &a = bd.grabaciones[0], &b = bd.grabaciones[1];
        MIRA(!strcmp(a.fid, VF_GRAB_FID) && igual(a.nombre, VF_GRAB_NOMBRE) && a.bytes == VF_GRAB_BYTES &&
                 a.estado == GRAB_LISTA && a.fecha == VF_GRAB_FECHA && a.nivel == VF_GRAB_NIVEL, "grabación");
        if (cortada_cerrada)
            MIRA(!strcmp(b.fid, VF_GRAB_FID2) && b.estado == GRAB_LISTA && b.recuperada == 1 &&
                     b.bytes == 2 * FLUJO_BLOQUE, "grabación cortada, ya cerrada");
        else
            MIRA(!strcmp(b.fid, VF_GRAB_FID2) && b.estado == GRAB_GRABANDO, "grabación cortada");
    } else {
        MIRA(bd.grabaciones.empty() && bd.grab_vol == 6 && bd.grab_sens == 1, "sin grabaciones (de antes)");
    }
    // El próximo id no puede repetir uno que ya existe.
    uint32_t mx = bd.archivos[0].id;
    for (const GrabacionBd &x : bd.grabaciones) mx = x.id > mx ? x.id : mx;
    MIRA(bd.siguiente > mx, "próximo id");
    return true;
#undef MIRA
}

static bool cargar_bd(const char *ruta, const uint8_t dek[CLAVE_TAM], BaseDatos &bd, int *v)
{
    size_t n = 0;
    uint8_t tipo = 0, origen = 0;
    uint8_t *claro = datos_cargar(ruta, dek, &n, &tipo, &origen);
    if (!claro) return false;
    *v = 0;
    if (n > 6 && !memcmp(claro, "{\"v\":", 5)) *v = atoi((const char *)claro + 5);
    bool ok = tipo == CONT_BASE_DATOS && bd_desde_json(bd, (const char *)claro, n) == BD_OK;
    cripto_borrar(claro, n);
    free(claro);
    return ok;
}

// (V8) Las grabaciones con clave pública (modo 2) se abren con la privada de la bóveda abierta, como en el T-Deck.
static bool privada_bov(const uint8_t dek[CLAVE_TAM], uint8_t priv[X25519_TAM], uint8_t pub[X25519_TAM])
{
    if (!cab_tiene_x25519(auth_cabecera()) || !cab_x25519_privada(auth_cabecera(), dek, priv)) return false;
    memcpy(pub, auth_cabecera().x_pub, X25519_TAM);
    return true;
}
static const FlujoAyuda AYUDA_BOV = {privada_bov, nullptr};

// Lee una grabación entera y la compara con el audio falso. 'n' = bytes de claro.
// V9: los archivos que se copian antes de cambiar de formato, tal como estaban (formato.txt: si existía).
struct Original {
    const char *nombre;
    uint8_t *d;
    size_t n;
    bool hay;
};
static const char *const NOMBRES_ORIG[] = {"claves.bvk", "claves_copia.bvk", "boveda.bvd", "backup/boveda.bvd.1",
                                           "backup/boveda.bvd.2", "backup/boveda.bvd.3", "formato.txt"};
static const size_t N_ORIG = sizeof(NOMBRES_ORIG) / sizeof(NOMBRES_ORIG[0]);

static void leer_originales(Original *o)
{
    for (size_t i = 0; i < N_ORIG; i++) {
        char r[SS_RUTA_MAX];
        snprintf(r, sizeof(r), "%s/%s", CARPETA_SEGURA, NOMBRES_ORIG[i]);
        o[i].nombre = NOMBRES_ORIG[i];
        o[i].hay = ss_existe(r);
        o[i].d = o[i].hay ? ss_leer(r, &o[i].n, 16u << 20) : nullptr;
    }
}

// ¿Están en 'dir' igual que eran? (formato.txt se llama formato_original.txt en la copia; lo que no había, no está)
static bool iguales_en(const Original *o, const char *dir)
{
    bool copia = strstr(dir, "/antes") != nullptr;
    for (size_t i = 0; i < N_ORIG; i++) {
        char r[SS_RUTA_MAX];
        const char *nom = (copia && !strcmp(o[i].nombre, "formato.txt")) ? "formato_original.txt" : o[i].nombre;
        snprintf(r, sizeof(r), "%s/%s", dir, nom);
        if (!o[i].hay) {
            if (ss_existe(r)) return false;
            continue;
        }
        size_t n = 0;
        uint8_t *d = ss_leer(r, &n, 16u << 20);
        bool ok = d && n == o[i].n && !memcmp(d, o[i].d, n);
        free(d);
        if (!ok) {
            printf("    (distinto: %s)\n", r);
            return false;
        }
    }
    return true;
}

static bool leer_grabacion(const char *ruta, const uint8_t dek[CLAVE_TAM], uint64_t *n)
{
    *n = 0;
    SsArchivo *a = ss_abrir(ruta, SS_LEER);
    if (!a) return false;
    uint8_t cab[CONT_CAB];
    Flujo f;
    uint32_t llenos = 0, resto = 0;
    uint8_t tipo = 0;
    static uint8_t cif[FLUJO_BLOQUE_CIF], claro[FLUJO_BLOQUE];
    bool ok = ss_leer_en(a, 0, cab, CONT_CAB) == CONT_CAB && flujo_abrir(&f, dek, cab, &tipo) &&
              tipo == CONT_GRABACION && flujo_medir(ss_tam_abierto(a), &llenos, &resto);
    for (uint32_t i = 0; ok && i <= llenos; i++) {
        size_t k = 0;
        ok = flujo_leer_bloque(a, &f, i, llenos, resto, cif, claro, &k);
        for (size_t j = 0; ok && j < k; j++) ok = claro[j] == vf_audio((unsigned)(*n + j));
        *n += k;
    }
    flujo_borrar(&f);
    ss_cerrar(a);
    return ok;
}

static void probar(const char *version, const char *carpeta)
{
    printf("Datos de la %s\n", version);
    std::string base = carpeta;
    g_nvs = base + "/nvs";
    if (!ss_fijar_raiz((base + "/tarjeta").c_str())) {
        comprobar("la «tarjeta» de prueba", false);
        return;
    }
    char codigo[64] = "";
    FILE *fc = fopen((base + "/codigo.txt").c_str(), "r");
    if (fc) {
        if (!fgets(codigo, sizeof(codigo), fc)) codigo[0] = 0;
        fclose(fc);
    }
    codigo[strcspn(codigo, "\r\n")] = 0;

    // NVS
    auth_iniciar();
    comprobar("NVS: límite de fallos y bloqueo automático", auth_config().limite_fallos == VF_LIMITE &&
                                                               auth_config().bloqueo_s == VF_BLOQUEO_S);
    comprobar("NVS: el contador de fallos sigue (3)", auth_contadores().fallos == VF_FALLOS);
    ConfigAcc acc;
    comprobar("NVS: accesibilidad (mismo tamaño y versión 1, como la lee ajustes.cpp)",
              leer_bin("acc.nvs", &acc, sizeof(acc)) && acc.version == 1 && acc.persistentes == 0 &&
                  acc.teclado_pantalla == 0 && acc.vel_bola == 2 && acc.larga_ms == 800 && acc.rebote_ms == 150);

    // Cabecera de claves
    comprobar("al arrancar: pide la contraseña (y es de este T-Deck)", auth_arranque(true) == ARR_LOGIN &&
                                                                           auth_mac_coincide());
    // V9 (7.1): lo que hay ahora, para comparar con la copia de antes de cambiar de formato.
    const bool convierte = antes_hace_falta(CARPETA_SEGURA);
    const uint8_t cab_antes = cab_version_en_tarjeta(CARPETA_SEGURA);
    Original orig[N_ORIG];
    leer_originales(orig);
    TrabajoEntrar te;
    memset(&te, 0, sizeof(te));
    snprintf(te.entrada, sizeof(te.entrada), "%s", "Contrasena-Que-No-Es-1");
    auth_trabajo_entrar(&te);
    comprobar("una contraseña mala no abre (ni es la coacción)", te.res == CLAVE_MAL && !te.coaccion);
    memset(&te, 0, sizeof(te));
    snprintf(te.entrada, sizeof(te.entrada), "%s", VF_CONTRASENA);
    auth_trabajo_entrar(&te);
    comprobar("la contraseña abre la bóveda (cabecera intacta)", te.res == CLAVE_OK && !te.coaccion && te.cabecera_ok);
    {
        AntesInfo ai;
        bool hay = antes_hay(CARPETA_SEGURA, &ai);
        if (convierte)
            comprobar("V9: antes de convertir, la copia de antes (cabecera, base de datos y backup/ iguales)",
                      te.antes == ANTES_HECHA && hay && ai.cab == cab_antes &&
                          !strcmp(ai.hecha_por, BOVEDA_VERSION) && iguales_en(orig, "/carpeta_segura/antes"));
        else
            comprobar("V9: ya tiene el formato de ahora: no hace falta la copia de antes", te.antes == ANTES_NADA && !hay);
    }
    uint8_t dek[CLAVE_TAM];
    memcpy(dek, te.dek, CLAVE_TAM);
    cripto_borrar(&te, sizeof(te));
    // V8: al entrar, la cabecera pasa a la versión 2, con el par X25519 de las grabaciones (firmado con la DEK).
    {
        uint8_t priv[X25519_TAM];
        CabeceraClaves enla;
        bool v2 = cab_tiene_x25519(auth_cabecera()) && cab_x25519_privada(auth_cabecera(), dek, priv);
        bool tarjeta = cab_cargar(CARPETA_SEGURA, &enla, nullptr) && enla.version == CAB_VERSION_X25519 &&
                       cab_comprobar_hmac(enla, dek) &&
                       cripto_iguales(enla.x_pub, auth_cabecera().x_pub, X25519_TAM);
        cripto_borrar(priv, sizeof(priv));
        comprobar("V8: la cabecera pasa a la versión 2 con el par de las grabaciones (también en la tarjeta)",
                  v2 && tarjeta);
    }
    TrabajoRecuperar tr;
    memset(&tr, 0, sizeof(tr));
    snprintf(tr.codigo, sizeof(tr.codigo), "%s", codigo);
    auth_trabajo_recuperar(&tr);
    comprobar("el código de recuperación abre la misma bóveda", tr.ok && tr.cabecera_ok &&
                                                                    cripto_iguales(tr.dek, dek, CLAVE_TAM));
    cripto_borrar(&tr, sizeof(tr));
    TrabajoPregunta tp;
    memset(&tp, 0, sizeof(tp));
    tp.indice = 0;
    snprintf(tp.respuesta, sizeof(tp.respuesta), "%s", "  Azul   FALSO ");
    auth_trabajo_pregunta(&tp);
    comprobar("la pregunta de seguridad (mayúsculas: dan igual)", tp.ok);
    cripto_borrar(&tp, sizeof(tp));

    // Base de datos
    BaseDatos bd;
    int v = 0;
    const char *que = "";
    bool ok = cargar_bd("/carpeta_segura/boveda.bvd", dek, bd, &v);
    comprobar("la base de datos se abre", ok);
    char txt[160];
    snprintf(txt, sizeof(txt), "está todo lo que guardaba (base de datos versión %d)", v);
    ok = ok && bd_completa(bd, v, &que);
    if (!ok && *que) snprintf(txt + strlen(txt), sizeof(txt) - strlen(txt), ": falta o cambió «%s»", que);
    comprobar(txt, ok);

    // Archivo
    size_t n = 0;
    uint8_t tipo = 0, origen = 0;
    uint8_t *claro = datos_cargar("/carpeta_segura/archivos/" VF_ARCH_FID ".bva", dek, &n, &tipo, &origen);
    comprobar("el archivo de Transferir se lee igual", claro && tipo == CONT_ARCHIVO && n == strlen(VF_ARCH_TXT) &&
                                                          !memcmp(claro, VF_ARCH_TXT, n));
    free(claro);

    // Grabaciones
    if (v >= 6) {
        flujo_fijar_ayuda(&AYUDA_BOV);
        uint64_t q = 0;
        comprobar("la grabación se escucha entera", leer_grabacion("/carpeta_segura/grabaciones/" VF_GRAB_FID ".bvg",
                                                                   dek, &q) && q == VF_GRAB_BYTES);
        const char *r2 = "/carpeta_segura/grabaciones/" VF_GRAB_FID2 ".bvg";
        ResultadoRecuperar rr = flujo_recuperar(r2, dek, CONT_GRABACION, &q);
        comprobar("la grabación cortada se cierra con lo grabado (2 bloques)", rr == FR_CERRADO &&
                                                                               q == 2 * FLUJO_BLOQUE);
        comprobar("  y después se escucha", leer_grabacion(r2, dek, &q) && q == 2 * FLUJO_BLOQUE);
        if (bd.grabaciones.size() == 2) {
            bd.grabaciones[1].estado = GRAB_LISTA;
            bd.grabaciones[1].recuperada = 1;
            bd.grabaciones[1].bytes = (uint32_t)q;
        }
        flujo_fijar_ayuda(nullptr);
    }

    // Guardar con el formato de ahora y volver a abrir
    size_t nj = 0;
    char *j = bd_a_json(bd, &nj);
    ok = j && datos_guardar("/carpeta_segura/boveda.bvd", dek, CONT_BASE_DATOS, j, nj);
    mem_liberar(j);
    comprobar("se guarda con el formato de ahora", ok);
    BaseDatos bd2;
    int v2 = 0;
    ok = cargar_bd("/carpeta_segura/boveda.bvd", dek, bd2, &v2) && v2 == BD_VERSION && bd_completa(bd2, v, &que, true);
    snprintf(txt, sizeof(txt), "y al volver a abrirla (versión %d) sigue todo", BD_VERSION);
    comprobar(txt, ok);
    BaseDatos bd3;
    int v3 = 0;
    ok = cargar_bd("/carpeta_segura/backup/boveda.bvd.1", dek, bd3, &v3) && v3 == v && bd_completa(bd3, v, &que);
    comprobar("la copia de backup/ (la de antes de convertirla) también se abre", ok);
    bd.vaciar();
    bd2.vaciar();
    bd3.vaciar();

    // V9 (7.1): «Preparar para volver a la versión anterior» deja la bóveda como estaba; al entrar otra vez, convierte
    // otra vez y hace otra copia.
    if (convierte) {
        comprobar("V9: volver a la versión anterior deja la cabecera, la base de datos y formato.txt como estaban",
                  antes_restaurar(CARPETA_SEGURA) && iguales_en(orig, CARPETA_SEGURA) &&
                      cab_version_en_tarjeta(CARPETA_SEGURA) == cab_antes && !antes_hay(CARPETA_SEGURA, nullptr));
        auth_cerrar_sesion();
        auth_iniciar();
        auth_arranque(true);
        memset(&te, 0, sizeof(te));
        snprintf(te.entrada, sizeof(te.entrada), "%s", VF_CONTRASENA);
        auth_trabajo_entrar(&te);
        comprobar("  y al entrar otra vez convierte otra vez (con otra copia)",
                  te.res == CLAVE_OK && te.cabecera_ok && te.antes == ANTES_HECHA &&
                      cab_version_en_tarjeta(CARPETA_SEGURA) == CAB_VERSION_MAX && iguales_en(orig, "/carpeta_segura/antes"));
        cripto_borrar(&te, sizeof(te));
    }

    // Coacción, al final (destruye la bóveda de esta copia)
    memset(&te, 0, sizeof(te));
    snprintf(te.entrada, sizeof(te.entrada), "%s", VF_COACCION);
    auth_trabajo_entrar(&te);
    comprobar("el código de coacción de esa versión sigue funcionando", te.res == CLAVE_OK && te.coaccion &&
                                                                          !cripto_iguales(te.dek, dek, CLAVE_TAM));
    if (convierte)
        comprobar("V9: la coacción destruye también la cabecera de la copia de antes",
                  !ss_existe("/carpeta_segura/antes/claves.bvk") &&
                      !ss_existe("/carpeta_segura/" AUTH_CARPETA_BORRADO "/antes/claves.bvk") &&
                      !ss_existe("/carpeta_segura/" AUTH_CARPETA_BORRADO "/antes/claves_copia.bvk"));
    cripto_borrar(&te, sizeof(te));
    cripto_borrar(dek, sizeof(dek));
    auth_cerrar_sesion();
}

int main(int argc, char **argv)
{
    // Uso: prueba <versión> <carpeta copiada> [<versión> <carpeta> ...]
    if (argc < 3 || (argc - 1) % 2) {
        fprintf(stderr, "uso: prueba <versión> <carpeta> ...\n");
        return 2;
    }
    for (int i = 1; i + 1 < argc; i += 2) probar(argv[i], argv[i + 1]);
    printf("\n%s: %d de %d\n", g_fallos ? "FALLA" : "TODO BIEN", g_pruebas - g_fallos, g_pruebas);
    return g_fallos ? 1 : 0;
}
