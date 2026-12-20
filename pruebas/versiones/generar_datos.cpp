// generar_datos.cpp — Se ejecuta en la Raspberry Pi, NO en el T-Deck.
// Se compila con el código (src/) de UNA versión publicada y crea, con ese mismo código, una bóveda de prueba con
// datos FALSOS (datos_falsos.h): cabecera de claves (contraseña, código de recuperación, coacción y una pregunta),
// base de datos con todo lo que esa versión sabe guardar, un archivo, grabaciones (desde la V1) y los ajustes de la
// NVS. La usa pruebas/versiones/generar.sh; luego pruebas/prueba_versiones.sh la abre con el código de ahora.
// Uso: generar <carpeta de salida>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <sys/random.h>
#include "ajustes.h"
#include "auth.h"
#include "basedatos.h"
#include "boveda.h"
#include "crypto.h"
#include "memoria.h"
#include "storage_seguro.h"
#if BD_VERSION >= 6
#include "flujo.h"
#endif
#ifdef CAB_VERSION_X25519   // (V8)
#include "rapidas.h"
#endif
#include "datos_falsos.h"

// --- Lo que en el T-Deck ponen crypto_esp.cpp, storage.cpp y auth_esp.cpp ----------------------------------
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

static std::string g_sal;   // carpeta de salida
static void guardar_bytes(const char *nombre, const void *d, size_t n)
{
    std::string r = g_sal + "/nvs/" + nombre;
    FILE *f = fopen(r.c_str(), "wb");
    if (!f || fwrite(d, 1, n, f) != n) { fprintf(stderr, "no se pudo escribir %s\n", r.c_str()); exit(1); }
    fclose(f);
}
bool auth_nvs_leer_contadores(AuthContadores *) { return false; }
bool auth_nvs_guardar_contadores(const AuthContadores &c) { guardar_bytes("auth.nvs", &c, sizeof(c)); return true; }
bool auth_nvs_leer_config(AuthConfig *) { return false; }
bool auth_nvs_guardar_config(const AuthConfig &c) { guardar_bytes("auth_cfg.nvs", &c, sizeof(c)); return true; }
void auth_mac_equipo(uint8_t mac[6])
{
    static const uint8_t m[6] = {0x02, 0x00, 0x00, 0x00, 0x00, 0x01};   // MAC falsa
    memcpy(mac, m, 6);
}

static void mal(const char *que)
{
    fprintf(stderr, "MAL: %s\n", que);
    exit(1);
}
static void poner(Texto &t, const char *s) { if (!t.poner(s, 100000)) mal("sin memoria"); }

static TrabajoCrear g_crear;   // estático: es grande

int main(int argc, char **argv)
{
    if (argc != 2) mal("uso: generar <carpeta>");
    g_sal = argv[1];
    std::string tarjeta = g_sal + "/tarjeta";
    if (system(("mkdir -p '" + tarjeta + "' '" + g_sal + "/nvs'").c_str()) != 0) mal("mkdir");
    if (!ss_fijar_raiz(tarjeta.c_str())) mal("ss_fijar_raiz");

    // 1. La bóveda, con el asistente de esa versión.
    TrabajoCrear &t = g_crear;
    auth_crear_borrar(&t);
    snprintf(t.contrasena, sizeof(t.contrasena), "%s", VF_CONTRASENA);
    snprintf(t.coaccion, sizeof(t.coaccion), "%s", VF_COACCION);
    t.preg.num = 1;
    t.preg.minusculas = true;
    snprintf(t.preg.texto[0], sizeof(t.preg.texto[0]), "%s", VF_PREGUNTA);
    if (!auth_normalizar_respuesta(VF_RESPUESTA, true, t.preg.respuesta[0], sizeof(t.preg.respuesta[0])))
        mal("normalizar");
    t.iteraciones = VF_ITERACIONES;
    auth_trabajo_crear(&t);
    if (!t.ok) mal("crear");
    auth_trabajo_guardar_nueva(&t);
    if (!t.ok) mal("guardar la bóveda");
    uint8_t dek[CLAVE_TAM];
    memcpy(dek, t.dek, CLAVE_TAM);
    {
        FILE *f = fopen((g_sal + "/codigo.txt").c_str(), "w");
        if (!f) mal("codigo.txt");
        fprintf(f, "%s\n", t.codigo);
        fclose(f);
    }
    auth_crear_borrar(&t);

    // 2. La base de datos.
    BaseDatos bd;
    Nota n1, n2;
    n1.id = bd.nuevo_id(); n1.mod = 1000; n1.color = 3;
    poner(n1.titulo, VF_NOTA1_T); poner(n1.texto, VF_NOTA1_X);
    n2.id = bd.nuevo_id(); n2.mod = 1001; n2.color = 0;
    poner(n2.titulo, VF_NOTA2_T);
    bd.notas.push_back(std::move(n1));
    bd.notas.push_back(std::move(n2));

    Entrada mia, goo;
    mia.id = bd.nuevo_id(); mia.mod = 2000; mia.origen = ORIGEN_MIA;
    poner(mia.web, VF_MIA_WEB); poner(mia.nombre, VF_MIA_NOMBRE); poner(mia.usuario, VF_MIA_USU);
    poner(mia.clave, VF_MIA_CLAVE); poner(mia.nota, VF_MIA_NOTA);
#if BD_VERSION >= 7
    poner(mia.pendiente, VF_PENDIENTE);
    if (!bd_historial_anadir(mia, VF_VIEJA2, 1700000000u) || !bd_historial_anadir(mia, VF_VIEJA1, 1710000000u))
        mal("historial");
#endif
    goo.id = bd.nuevo_id(); goo.mod = 2001; goo.origen = ORIGEN_GOOGLE;
    poner(goo.web, VF_GOO_WEB); poner(goo.usuario, VF_GOO_USU); poner(goo.clave, VF_GOO_CLAVE);
    bd.entradas.push_back(std::move(mia));
    bd.entradas.push_back(std::move(goo));

    NotaDia d;
    d.id = bd.nuevo_id(); d.fecha = VF_DIA; d.mod = 3000;
    poner(d.texto, VF_DIA_X);
    bd.dias.push_back(std::move(d));
    Lugar l;
    l.id = bd.nuevo_id(); l.mod = 3001; l.lat_e7 = VF_LAT; l.lon_e7 = VF_LON;
    poner(l.nombre, VF_LUGAR);
    uint32_t id_lugar = l.id;
    bd.lugares.push_back(std::move(l));
    CuentaOtp o;
    o.id = bd.nuevo_id(); o.mod = 3002; o.digitos = 8; o.periodo = 60; o.alg = 1;
    poner(o.nombre, VF_OTP_NOMBRE); poner(o.secreto, VF_OTP_SEC);
    bd.totp.push_back(std::move(o));
    if (!bd_anadir_calc(bd, VF_CALC_E, VF_CALC_R)) mal("calc");
    RedWifi r;
    r.id = bd.nuevo_id(); r.mod = 3003;
    poner(r.ssid, VF_RED_SSID); poner(r.clave, VF_RED_CLAVE);
    bd.redes.push_back(std::move(r));
    bd.wifi_preguntar = 1;
    bd.tiempo_lugar = id_lugar;
    poner(bd.web_clave, VF_WEB_CLAVE); poner(bd.web_cert, VF_WEB_CERT);
    bd.web_https = 1;
    bd.gen.frase = 1;   // frase de palabras (GEN_MODO_FRASE; en la v0.7.7, «frase» era 0/1)
    bd.gen.largo = VF_GEN_LARGO;
    bd.gen.simbolos = GEN_SIM_MIOS;
    snprintf(bd.gen.mios, sizeof(bd.gen.mios), "%s", VF_GEN_MIOS);
    bd.gen.palabras = 5;
    bd.gen.sep = '.';

    // Un archivo de texto de Transferir.
    ArchivoBd a;
    a.id = bd.nuevo_id(); a.mod = 4000; a.tam = (uint32_t)strlen(VF_ARCH_TXT);
    snprintf(a.fid, sizeof(a.fid), "%s", VF_ARCH_FID);
    poner(a.nombre, VF_ARCH_NOMBRE);
    bd.archivos.push_back(std::move(a));
    if (!ss_crear_carpeta("/carpeta_segura/archivos")) mal("carpeta archivos");
    if (!datos_guardar("/carpeta_segura/archivos/" VF_ARCH_FID ".bva", dek, CONT_ARCHIVO, VF_ARCH_TXT,
                       strlen(VF_ARCH_TXT)))
        mal("guardar el archivo");

#if BD_VERSION >= 6
    // Grabaciones: una entera y otra que se quedó «grabando» (corte de luz).
    bd.grab_vol = 8;
    bd.grab_sens = 2;
    if (!ss_crear_carpeta("/carpeta_segura/grabaciones")) mal("carpeta grabaciones");
#ifdef CAB_VERSION_X25519
    // (V8) Las grabaciones van con la clave pública de la cabecera v2.
    uint8_t pub[X25519_TAM];
    {
        CabeceraClaves cab;
        if (!cab_cargar(CARPETA_SEGURA, &cab, nullptr) || !cab_tiene_x25519(cab)) mal("cabecera v2");
        memcpy(pub, cab.x_pub, X25519_TAM);
    }
    if (!ss_crear_carpeta(RAP_CARPETA)) mal("carpeta rapidas");
    for (int k = 0; k < 4; k++) {   // 0 y 1: las de la Grabadora; 2 y 3: las rápidas
#else
    for (int k = 0; k < 2; k++) {
#endif
        bool cortada = k == 1 || k == 3;
        std::string ruta = tarjeta + "/carpeta_segura/grabaciones/" + (k == 0 ? VF_GRAB_FID : VF_GRAB_FID2) + ".bvg";
        unsigned total = k == 0 ? VF_GRAB_BYTES : VF_GRAB_BYTES2;
        Flujo fl;
#ifdef CAB_VERSION_X25519
        if (k >= 2) {
            const char *fid = k == 2 ? VF_RAP_FID : VF_RAP_FID2;
            ruta = tarjeta + RAP_CARPETA + "/" + fid + ".bvg";
            total = k == 2 ? VF_RAP_BYTES : VF_RAP_BYTES2;
            if (k == 2) {
                std::string info = std::string(RAP_CARPETA) + "/" + fid + ".bvi";
                if (!rap_info_escribir(info.c_str(), pub, VF_RAP_FECHA, VF_RAP_NOMBRE)) mal("rap_info_escribir");
            }
        }
        if (!flujo_nuevo_publica(&fl, pub, CONT_GRABACION)) mal("flujo_nuevo_publica");
#else
        if (!flujo_nuevo(&fl, dek, CONT_GRABACION)) mal("flujo_nuevo");
#endif
        if (k < 2) {
        GrabacionBd g;
        g.id = bd.nuevo_id();
        g.fecha = VF_GRAB_FECHA + k;
        g.bytes = k == 0 ? VF_GRAB_BYTES : 0;
        g.estado = k == 0 ? GRAB_LISTA : GRAB_GRABANDO;
        g.nivel = VF_GRAB_NIVEL;
        snprintf(g.fid, sizeof(g.fid), "%s", k == 0 ? VF_GRAB_FID : VF_GRAB_FID2);
        poner(g.nombre, VF_GRAB_NOMBRE);
        bd.grabaciones.push_back(std::move(g));
        }

        FILE *f = fopen(ruta.c_str(), "wb");
        if (!f) mal("abrir la grabación");
        fwrite(fl.cab, 1, CONT_CAB, f);
        static uint8_t claro[FLUJO_BLOQUE], cif[FLUJO_BLOQUE_CIF];
        unsigned hecho = 0;
        for (;;) {
            unsigned n = total - hecho >= FLUJO_BLOQUE ? FLUJO_BLOQUE : total - hecho;
            for (unsigned i = 0; i < n; i++) claro[i] = vf_audio(hecho + i);
            bool ultimo = n < FLUJO_BLOQUE;
            if (ultimo && cortada) {
                // El corte: el último bloque se quedó a medio escribir (sin cerrar).
                if (!flujo_cifrar(&fl, claro, FLUJO_BLOQUE, false, cif)) mal("flujo_cifrar");
                fwrite(cif, 1, 100, f);
                break;
            }
            if (!flujo_cifrar(&fl, claro, n, ultimo, cif)) mal("flujo_cifrar");
            fwrite(cif, 1, n + TAG_TAM, f);
            hecho += n;
            if (ultimo) break;
        }
        flujo_borrar(&fl);
        fclose(f);
    }
#endif

    // Dos guardados: así hay también una copia en backup/.
    for (int vez = 0; vez < 2; vez++) {
        size_t n = 0;
        char *j = bd_a_json(bd, &n);
        if (!j || !datos_guardar("/carpeta_segura/boveda.bvd", dek, CONT_BASE_DATOS, j, n)) mal("guardar la base");
        mem_liberar(j);
    }
    bd.vaciar();

    // 3. Ajustes de la NVS: los de autenticación, con el código de esa versión (los guarda por los sustitutos
    // de arriba); los de accesibilidad, tal cual los guarda ajustes.cpp (la estructura entera, versión 1).
    auth_iniciar();
    AuthConfig c = auth_config();
    c.limite_fallos = VF_LIMITE;
    c.bloqueo_s = VF_BLOQUEO_S;
    if (!auth_set_config(c)) mal("auth_set_config");
    for (int i = 0; i < VF_FALLOS; i++) auth_contar_intento();
    ConfigAcc acc = {1, 0, 1, 0, 1, 1, 1, 2, 800, 150};
    guardar_bytes("acc.nvs", &acc, sizeof(acc));
    cripto_borrar(dek, sizeof(dek));
    printf("Bóveda de prueba creada (base de datos versión %d)\n", BD_VERSION);
    return 0;
}
