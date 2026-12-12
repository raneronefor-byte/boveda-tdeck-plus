// prueba_registro.cpp — Se ejecuta en la Raspberry Pi, NO en el T-Deck.
// Comprueba el registro de diagnóstico de la microSD (src/registro.cpp) y los textos de los
// errores técnicos (src/errores.cpp), con una carpeta temporal haciendo de tarjeta:
//   - archivos numerados en /boveda_diagnostico/ (001, 002…), cada prefijo por su lado;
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
#include "../src/registro.h"
#include "../src/storage_seguro.h"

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

int main(int argc, char **argv)
{
    if (argc < 2) {
        printf("uso: prueba <carpeta que hace de tarjeta>\n");
        return 2;
    }
    const std::string raiz = argv[1];
    const std::string dir = raiz + DIR_REGISTRO;
    printf("Registro de diagnóstico en la microSD (/boveda_diagnostico/)\n");

    // Sin tarjeta montada: nada.
    ss_fijar_raiz("");
    char ruta[REGISTRO_RUTA_MAX];
    comprobar("sin tarjeta no escribe nada", !registro_nuevo("probarlo_todo", "x", ruta, sizeof(ruta)) && !existe(dir));
    comprobar("sin tarjeta no añade nada", !registro_anadir((raiz + "/x.txt").c_str(), "x"));

    // Archivos numerados.
    ss_fijar_raiz(raiz.c_str());
    // Un archivo del usuario en la raíz (como los de M5Launcher): no se toca.
    FILE *f = fopen((raiz + "/launcher.bin").c_str(), "w");
    fputs("no tocar", f);
    fclose(f);
    bool a = registro_nuevo("probarlo_todo", "Cabecera\n", ruta, sizeof(ruta));
    std::string r1 = ruta;
    bool b = registro_nuevo("probarlo_todo", "Otra\n", ruta, sizeof(ruta));
    std::string r2 = ruta;
    bool c = registro_nuevo("fallo", "Fallo\n", ruta, sizeof(ruta));
    std::string r3 = ruta;
    comprobar("crea la carpeta y numera: probarlo_todo_001, _002 y fallo_001",
              a && b && c && r1 == dir + "/probarlo_todo_001.txt" && r2 == dir + "/probarlo_todo_002.txt" &&
                  r3 == dir + "/fallo_001.txt" && leer(r1) == "Cabecera\n" && leer(r3) == "Fallo\n");
    comprobar("nombre para la pantalla", !strcmp(registro_nombre(r2.c_str()), "probarlo_todo_002.txt"));

    // Añadir al final.
    bool an = registro_anadir(r1.c_str(), "[BIEN] prueba 1\n") && registro_anadir(r1.c_str(), "[MAL] prueba 2\n");
    comprobar("añade al final sin borrar lo de antes", an && leer(r1) == "Cabecera\n[BIEN] prueba 1\n[MAL] prueba 2\n");

    // Nunca fuera de su carpeta.
    int antes = contar(raiz);
    bool fuera = registro_anadir((raiz + "/launcher.bin").c_str(), "x") ||
                 registro_anadir((raiz + "/carpeta_segura/x.txt").c_str(), "x") ||
                 registro_anadir((dir + "/../launcher.bin").c_str(), "x") ||
                 registro_anadir((dir + "/sub/x.txt").c_str(), "x") || registro_anadir(dir.c_str(), "x") ||
                 registro_anadir((dir + "/").c_str(), "x");
    comprobar("nunca escribe fuera de /boveda_diagnostico/ (ni sube con ..)",
              !fuera && leer(raiz + "/launcher.bin") == "no tocar" && contar(raiz) == antes);
    comprobar("prefijos raros no valen (/, . o vacío)",
              !registro_nuevo("../x", "x", ruta, sizeof(ruta)) && !registro_nuevo("a.b", "x", ruta, sizeof(ruta)) &&
                  !registro_nuevo("", "x", ruta, sizeof(ruta)));

    // Con 999 se para: no pisa ni borra nada para hacer sitio.
    bool relleno = true;
    for (int i = 3; i <= 999 && relleno; i++) {
        char n[32];
        snprintf(n, sizeof(n), "/probarlo_todo_%03d.txt", i);
        FILE *g = fopen((dir + n).c_str(), "w");   // (ruta entera: la de la Pi es larga)
        relleno = g != nullptr;
        if (g) {
            fputs("viejo", g);
            fclose(g);
        }
    }
    comprobar("(preparar 997 archivos viejos en la carpeta)", relleno && contar(dir) == 999 + 1);
    int con999 = contar(dir);
    bool lleno = !registro_nuevo("probarlo_todo", "nuevo", ruta, sizeof(ruta));
    comprobar("con 999 archivos se para sin borrar ni pisar nada",
              lleno && contar(dir) == con999 && leer(dir + "/probarlo_todo_999.txt") == "viejo" &&
                  leer(r1).find("Cabecera") == 0);
    comprobar("los demás prefijos siguen (error_001)", registro_nuevo("error", "e", ruta, sizeof(ruta)) &&
                                                          std::string(ruta) == dir + "/error_001.txt");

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

    // Errores con su código exacto.
    uint32_t desde = err_ultimo();
    err_apuntar(ERR_MEMORIA, "heap_caps_malloc", 24, 1u << 3);
    err_apuntar(ERR_MBEDTLS, "gcm_cifrar: mbedtls_gcm_setkey", -1);
    err_apuntar(ERR_MBEDTLS, "pbkdf2: mbedtls_md_setup", -0x5180);
    err_apuntar(ERR_ERRNO, "sd: escribir", 28);
    char e[2000];
    registro_texto_errores(e, sizeof(e), desde, "  ");
    comprobar("errores con su código exacto (memoria DMA, -1, -0x5180, errno 28)",
              strstr(e, "heap_caps_malloc: no hubo 24 bytes de RAM interna para DMA") &&
                  strstr(e, "mbedtls_gcm_setkey: -0x0001") && strstr(e, "pbkdf2: mbedtls_md_setup: -0x5180 (MD_ALLOC_FAILED") &&
                  strstr(e, "sd: escribir: errno 28 (ENOSPC") && err_reservas_fallidas() == 1);
    for (int i = 0; i < 20; i++) err_apuntar(ERR_OTRO, "relleno", i + 1);
    registro_texto_errores(e, sizeof(e), desde, "");
    comprobar("si hubo más de 16, dice cuántos ya no se recuerdan y enseña los 16 últimos",
              strstr(e, "(8 errores anteriores ya no se recuerdan") && strstr(e, "relleno (código 20)") &&
                  !strstr(e, "heap_caps_malloc"));
    registro_texto_errores(e, sizeof(e), err_ultimo(), "");
    comprobar("sin errores nuevos, nada", e[0] == 0);

    printf("\n%s: %d pruebas, %d fallos\n", g_fallos ? "HAY FALLOS" : "TODO BIEN", g_pruebas, g_fallos);
    return g_fallos ? 1 : 0;
}
