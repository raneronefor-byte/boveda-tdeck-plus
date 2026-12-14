// prueba_registro.cpp — Se ejecuta en la Raspberry Pi, NO en el T-Deck.
// Comprueba el registro de diagnóstico de la microSD (src/registro.cpp) y los textos de los
// errores técnicos (src/errores.cpp), con una carpeta temporal haciendo de tarjeta:
//   - una carpeta por versión, /boveda_diagnostico/vX.Y.Z/, y la versión en el nombre
//     (probarlo_todo_vX.Y.Z_001.txt…), cada prefijo por su lado; los de otras versiones no cuentan;
//   - el número sigue desde el apuntado (en el T-Deck, en la NVS) aunque se borren los de la tarjeta;
//   - añadir al final; nunca escribe fuera de su carpeta, nunca pisa ni borra nada;
//   - sin tarjeta no hace nada; con 999 archivos se para (no borra para hacer sitio);
//   - los textos: miles, memoria antes → después y errores con su código exacto.
// Uso: ./pruebas/prueba_registro.sh
#include <dirent.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <sys/random.h>
#include <sys/stat.h>
#include "../src/crypto.h"
#include "../src/errores.h"
#include "../src/idioma.h"
#include "../src/registro.h"
#include "../src/storage_seguro.h"
#include "../src/version.h"

// Lo que en el T-Deck ponen crypto_esp.cpp y storage.cpp (para enlazar storage_seguro.cpp).
void ss_bloquear() {}
void ss_desbloquear() {}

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

static int g_fallos = 0, g_pruebas = 0;

static void comprobar(const char *nombre, bool ok)
{
    g_pruebas++;
    if (!ok) g_fallos++;
    printf("  %s %s\n", ok ? "OK  " : "MAL ", nombre);
}

static std::string leer(const std::string &ruta)
{
    std::string s;
    FILE *f = fopen(ruta.c_str(), "rb");
    if (!f) return "(no existe)";
    char b[512];
    size_t k;
    while ((k = fread(b, 1, sizeof(b), f)) > 0) s.append(b, k);
    fclose(f);
    return s;
}

static int contar(const std::string &dir)
{
    DIR *d = opendir(dir.c_str());
    if (!d) return -1;
    int n = 0;
    struct dirent *e;
    while ((e = readdir(d)) != nullptr)
        if (strcmp(e->d_name, ".") && strcmp(e->d_name, "..")) n++;
    closedir(d);
    return n;
}

static bool existe(const std::string &r)
{
    struct stat st;
    return stat(r.c_str(), &st) == 0;
}

static bool escribir_archivo(const std::string &r, const char *texto)
{
    FILE *f = fopen(r.c_str(), "w");
    if (!f) return false;
    bool ok = fputs(texto, f) >= 0;
    return fclose(f) == 0 && ok;
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        printf("uso: prueba <carpeta que hace de tarjeta>\n");
        return 2;
    }
    const std::string raiz = argv[1];
    const std::string base = raiz + DIR_REGISTRO;            // /boveda_diagnostico
    const std::string dir = base + "/v" BOVEDA_VERSION;      // la carpeta de esta versión
    const std::string v = "_v" BOVEDA_VERSION "_";           // la versión en el nombre
    printf("Registro de diagnóstico en la microSD (/boveda_diagnostico/v%s/)\n", BOVEDA_VERSION);

    // Sin tarjeta montada: nada.
    ss_fijar_raiz("");
    char ruta[REGISTRO_RUTA_MAX];
    comprobar("sin tarjeta no escribe nada", !registro_nuevo("probarlo_todo", "x", ruta, sizeof(ruta)) && !existe(base));
    comprobar("sin tarjeta no añade nada", !registro_anadir((raiz + "/x.txt").c_str(), "x"));

    // Archivos numerados, en la carpeta de esta versión.
    ss_fijar_raiz(raiz.c_str());
    // Un archivo del usuario en la raíz (como los de M5Launcher): no se toca.
    escribir_archivo(raiz + "/launcher.bin", "no tocar");
    // Informes de antes: sueltos (como los de antes de la V4) y en la carpeta de otra versión.
    mkdir(base.c_str(), 0775);
    mkdir((base + "/v0.0.1").c_str(), 0775);
    escribir_archivo(base + "/probarlo_todo_007.txt", "de antes");
    escribir_archivo(base + "/v0.0.1/probarlo_todo_v0.0.1_005.txt", "de otra versión");
    unsigned a = registro_nuevo("probarlo_todo", "Cabecera\n", ruta, sizeof(ruta));
    std::string r1 = ruta;
    unsigned b = registro_nuevo("probarlo_todo", "Otra\n", ruta, sizeof(ruta));
    std::string r2 = ruta;
    unsigned c = registro_nuevo("fallo", "Fallo\n", ruta, sizeof(ruta));
    std::string r3 = ruta;
    comprobar("carpeta de la versión y versión en el nombre: probarlo_todo_v…_001, _002 y fallo_v…_001",
              a == 1 && b == 2 && c == 1 && r1 == dir + "/probarlo_todo" + v + "001.txt" &&
                  r2 == dir + "/probarlo_todo" + v + "002.txt" && r3 == dir + "/fallo" + v + "001.txt" &&
                  leer(r1) == "Cabecera\n" && leer(r3) == "Fallo\n");
    comprobar("los informes de antes y de otras versiones no cuentan ni se tocan",
              leer(base + "/probarlo_todo_007.txt") == "de antes" &&
                  leer(base + "/v0.0.1/probarlo_todo_v0.0.1_005.txt") == "de otra versión" &&
                  contar(base + "/v0.0.1") == 1);
    comprobar("nombre para la pantalla", registro_nombre(r2.c_str()) == "probarlo_todo" + v + "002.txt");
    comprobar("ruta como se ve en la tarjeta: /boveda_diagnostico/v…/probarlo_todo_v…_002.txt",
              registro_en_tarjeta(r2.c_str()) == DIR_REGISTRO "/v" BOVEDA_VERSION "/probarlo_todo" + v + "002.txt");

    // El número apuntado (en el T-Deck, en la NVS): sigue subiendo aunque se borren los de la tarjeta.
    unsigned d = registro_nuevo("fallo", "F\n", ruta, sizeof(ruta), 41);
    std::string r4 = ruta;
    unsigned e5 = registro_nuevo("fallo", "G\n", ruta, sizeof(ruta), 3);
    std::string r5 = ruta;
    comprobar("sigue desde el número apuntado (41 → 042) y, si en la carpeta hay uno mayor, desde ese (043)",
              d == 42 && r4 == dir + "/fallo" + v + "042.txt" && e5 == 43 && r5 == dir + "/fallo" + v + "043.txt" &&
                  leer(r3) == "Fallo\n");
    uint32_t ap = registro_apunte(42);
    comprobar("lo apuntado: la misma versión sigue; otra versión o un número raro vuelven a 0",
              registro_desde_apunte(ap) == 42 && registro_desde_apunte(0) == 0 &&
                  registro_desde_apunte(ap ^ 0x10000u) == 0 && registro_desde_apunte((ap & 0xFFFF0000u) | 1000u) == 0 &&
                  registro_desde_apunte(registro_apunte(999)) == 999);

    // Añadir al final.
    bool an = registro_anadir(r1.c_str(), "[BIEN] prueba 1\n") && registro_anadir(r1.c_str(), "[MAL] prueba 2\n");
    comprobar("añade al final sin borrar lo de antes", an && leer(r1) == "Cabecera\n[BIEN] prueba 1\n[MAL] prueba 2\n");

    // Nunca fuera de su carpeta.
    int antes = contar(raiz);
    bool fuera = registro_anadir((raiz + "/launcher.bin").c_str(), "x") ||
                 registro_anadir((raiz + "/carpeta_segura/x.txt").c_str(), "x") ||
                 registro_anadir((dir + "/../probarlo_todo_007.txt").c_str(), "x") ||
                 registro_anadir((base + "/probarlo_todo_007.txt").c_str(), "x") ||
                 registro_anadir((base + "/v0.0.1/probarlo_todo_v0.0.1_005.txt").c_str(), "x") ||
                 registro_anadir((dir + "/sub/x.txt").c_str(), "x") || registro_anadir(dir.c_str(), "x") ||
                 registro_anadir((dir + "/").c_str(), "x");
    comprobar("solo añade dentro de la carpeta de su versión (ni arriba, ni en otra versión, ni sube con ..)",
              !fuera && leer(raiz + "/launcher.bin") == "no tocar" && contar(raiz) == antes &&
                  leer(base + "/probarlo_todo_007.txt") == "de antes" &&
                  leer(base + "/v0.0.1/probarlo_todo_v0.0.1_005.txt") == "de otra versión");
    comprobar("prefijos raros no valen (/, . o vacío)",
              !registro_nuevo("../x", "x", ruta, sizeof(ruta)) && !registro_nuevo("a.b", "x", ruta, sizeof(ruta)) &&
                  !registro_nuevo("", "x", ruta, sizeof(ruta)));

    // Un archivo con el nombre de la carpeta de la versión: no se toca ni se escribe nada.
    const std::string raiz2 = raiz + "/otra_tarjeta";
    mkdir(raiz2.c_str(), 0775);
    mkdir((raiz2 + DIR_REGISTRO).c_str(), 0775);
    escribir_archivo(raiz2 + DIR_REGISTRO "/v" BOVEDA_VERSION, "soy un archivo");
    ss_fijar_raiz(raiz2.c_str());
    comprobar("si hay un archivo con el nombre de la carpeta, no escribe nada",
              !registro_nuevo("probarlo_todo", "x", ruta, sizeof(ruta)) &&
                  leer(raiz2 + DIR_REGISTRO "/v" BOVEDA_VERSION) == "soy un archivo" &&
                  contar(raiz2 + DIR_REGISTRO) == 1);
    ss_fijar_raiz(raiz.c_str());

    // Con 999 se para: no pisa ni borra nada para hacer sitio.
    int al_empezar = contar(dir);
    bool relleno = true;
    for (int i = 3; i <= 999 && relleno; i++) {
        char n[48];
        snprintf(n, sizeof(n), "/probarlo_todo%s%03d.txt", v.c_str(), i);
        relleno = escribir_archivo(dir + n, "viejo");   // (ruta entera: la de la Pi es larga)
    }
    comprobar("(preparar 997 archivos viejos en la carpeta)", relleno && contar(dir) == al_empezar + 997);
    int con999 = contar(dir);
    bool lleno = !registro_nuevo("probarlo_todo", "nuevo", ruta, sizeof(ruta));
    comprobar("con 999 archivos se para sin borrar ni pisar nada",
              lleno && contar(dir) == con999 && leer(dir + "/probarlo_todo" + v + "999.txt") == "viejo" &&
                  leer(r1).find("Cabecera") == 0);
    comprobar("con 999 apuntados también se para", !registro_nuevo("error", "e", ruta, sizeof(ruta), 999) &&
                                                       contar(dir) == con999);
    comprobar("los demás prefijos siguen (error_v…_001)", registro_nuevo("error", "e", ruta, sizeof(ruta)) == 1 &&
                                                             std::string(ruta) == dir + "/error" + v + "001.txt");

    // Textos.
    char t[600];
    comprobar("miles con espacio: 165 432 y 7 654 321",
              !strcmp(registro_miles(165432, t, sizeof(t)), "165 432") &&
                  !strcmp(registro_miles(7654321, t, sizeof(t)), "7 654 321") && !strcmp(registro_miles(999, t, sizeof(t)), "999"));
    MemoriaLibre m0 = {165432, 110592, 100000, 150000, 7654321, 7340032};
    MemoriaLibre m1 = {165100, 110592, 99000, 150000, 7654000, 7340032};
    registro_texto_memoria(t, sizeof(t), m0, &m1);
    comprobar("memoria antes → después (interna, bloque, DMA y PSRAM)",
              strstr(t, "RAM interna libre 165 432 → 165 100 B") && strstr(t, "para DMA 100 000 → 99 000") &&
                  strstr(t, "PSRAM libre 7 654 321 → 7 654 000 B"));
    char peq[40];
    size_t k = registro_texto_memoria(peq, sizeof(peq), m0, &m1);
    comprobar("un texto que no cabe se corta sin pasarse", k < sizeof(peq) && strlen(peq) == k);
    // Los símbolos de LVGL (iconos que en un archivo de texto no se ven), con palabras; lo demás, igual.
    k = registro_legible(t, sizeof(t), "Intro, \xEF\x80\x8C y cerrar: \xEF\xA2\xA2 \xEF\x95\x9A \xEF\x80\x8D "
                                       "\xEF\x81\x93\xEF\x81\x94 \xEF\x84\x9C \xEF\x80\x81 ñá€ − ok");
    comprobar("símbolos de LVGL con palabras en el registro (✓ ↵ ⌫ X < > teclado y otros)",
              !strcmp(t, "Intro, [OK] y cerrar: [Intro] [borrar] [X] [<][>] [teclado] [símbolo] ñá€ − ok") &&
                  k == strlen(t));
    k = registro_legible(peq, 8, "ab\xEF\x80\x8C" "cd");   // [OK] no cabe entero: se corta antes (el texto va partido: «\x8Ccd» sería un solo número)
    size_t k2 = registro_legible(peq + 10, 5, "abcñ");   // la ñ (2 bytes) no cabe: no se parte
    comprobar("símbolos: se corta sin pasarse ni partir una letra",
              !strcmp(peq, "ab[OK]c") && k == 7 && !strcmp(peq + 10, "abc") && k2 == 3 &&
                  registro_legible(peq, sizeof(peq), "x\xC3") == 2 && registro_legible(peq, 1, "abc") == 0 && !peq[0]);

    // Errores con su código exacto y, delante, el de la Bóveda (E-…), igual en los dos idiomas.
    uint32_t desde = err_ultimo();
    err_apuntar(ERR_MEMORIA, TX_RESERVA_DE_MEMORIA, 24, 1u << 3);
    err_apuntar(ERR_MBEDTLS, TX_GCM_CIFRAR_MBEDTLS_GCM_SETKEY, -1);
    err_apuntar(ERR_MBEDTLS, TX_PBKDF2_MBEDTLS_MD_SETUP, -0x5180);
    err_apuntar(ERR_ERRNO, TX_SD_ESCRIBIR, 28);
    char e[2000];
    registro_texto_errores(e, sizeof(e), desde, "  ");
    comprobar("errores con su código exacto (memoria DMA, -1, -0x5180, errno 28)",
              strstr(e, "E-MEM-01 reserva de memoria: no hubo 24 bytes de RAM interna para DMA") &&
                  strstr(e, "E-CIF-11 gcm_cifrar: mbedtls_gcm_setkey: -0x0001") &&
                  strstr(e, "E-CIF-04 pbkdf2: mbedtls_md_setup: -0x5180 (MD_ALLOC_FAILED") &&
                  strstr(e, "E-SD-04 sd: escribir: errno 28 (ENOSPC") && err_reservas_fallidas() == 1);
    for (int i = 0; i < 20; i++) err_apuntar(ERR_OTRO, TX_TRNG_LLENAR_SIN_INICIAR, i + 1);
    registro_texto_errores(e, sizeof(e), desde, "");
    comprobar("si hubo más de 16, dice cuántos ya no se recuerdan y enseña los 16 últimos",
              strstr(e, "(8 errores anteriores ya no se recuerdan") &&
                  strstr(e, "E-TRNG-01 trng_llenar: sin iniciar (código 20)") && !strstr(e, "E-MEM-01"));
    // En inglés: el mismo código y el texto traducido al escribirlo (aunque se apuntara en español).
    idioma_poner(IDIOMA_EN);
    registro_texto_errores(e, sizeof(e), desde, "");
    comprobar("en inglés, el mismo código delante y el texto traducido al escribirlo",
              strstr(e, "E-TRNG-01 trng_llenar: not started (code 20)") != nullptr);
    idioma_poner(IDIOMA_ES);
    registro_texto_errores(e, sizeof(e), err_ultimo(), "");
    comprobar("sin errores nuevos, nada", e[0] == 0);

    printf("\n%s: %d pruebas, %d fallos\n", g_fallos ? "HAY FALLOS" : "TODO BIEN", g_pruebas, g_fallos);
    return g_fallos ? 1 : 0;
}
