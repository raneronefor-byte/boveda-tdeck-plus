// prueba_copia.cpp — Se ejecuta en la Raspberry Pi, NO en el T-Deck.
// Hace el .tar de «Descargar copia de seguridad» (src/copia_tar.cpp) de una bóveda FALSA en una carpeta temporal
// que hace de tarjeta, por trozos como en el T-Deck, y lo deja en un archivo para que pruebas/prueba_copia.sh lo
// compruebe con el tarfile de Python (cabeceras, contenido y MANIFIESTO.txt).
// Uso: prueba_copia <carpeta-tarjeta> <salida-completa.tar> <salida-sin-grabaciones.tar>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <string>
#include <sys/random.h>
#include "../src/copia_tar.h"
#include "../src/storage_seguro.h"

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

static bool archivo(const char *ruta, size_t n)
{
    std::string d(n, '\0');
    trng_llenar(&d[0], n);
    SsArchivo *a = ss_abrir(ruta, SS_CREAR);
    bool ok = a && (n == 0 || ss_escribir(a, d.data(), n));
    return ss_cerrar(a) && ok;
}

static bool excluir(const char *rel) { return !strcmp(rel, "grabaciones/g_en_marcha.bva"); }

static bool hacer(const char *salida, bool sin_grab, uint64_t *esperado, uint64_t *escrito, uint32_t *archivos)
{
    CopiaTar *c = copia_tar_abrir(CARPETA_SEGURA, sin_grab, excluir, 1766300000u);
    if (!c) return false;
    *esperado = copia_tar_bytes(c);
    *archivos = copia_tar_archivos(c);
    FILE *f = fopen(salida, "wb");
    bool ok = f != nullptr, error = false;
    *escrito = 0;
    const uint8_t *d;
    size_t n;
    while (ok && (n = copia_tar_trozo(c, &d, &error)) > 0) {
        ok = fwrite(d, 1, n, f) == n && n <= 4096;
        *escrito += n;
    }
    if (f) fclose(f);
    copia_tar_cerrar(c);
    return ok && !error;
}

int main(int argc, char **argv)
{
    // (para pruebas/prueba_lector.sh) prueba_copia --hacer <tarjeta> <salida.tar>: la copia de una bóveda que ya
    // está en <tarjeta>/carpeta_segura, hecha con este mismo código.
    if (argc == 4 && !strcmp(argv[1], "--hacer")) {
        uint64_t esp = 0, esc = 0;
        uint32_t n = 0;
        if (!ss_fijar_raiz(argv[2])) return 2;
        return hacer(argv[3], false, &esp, &esc, &n) && esp == esc ? 0 : 1;
    }
    if (argc != 4 || !ss_fijar_raiz(argv[1])) {
        fprintf(stderr, "uso: prueba_copia <tarjeta> <completa.tar> <sin_grabaciones.tar>\n");
        return 2;
    }
    printf("Copia de seguridad (.tar) de una bóveda FALSA:\n");
    bool ok = ss_crear_carpeta(CARPETA_SEGURA "/backup") && ss_crear_carpeta(CARPETA_SEGURA "/archivos") &&
              ss_crear_carpeta(CARPETA_SEGURA "/grabaciones") && ss_crear_carpeta(CARPETA_SEGURA "/rapidas") &&
              ss_crear_carpeta(CARPETA_SEGURA "/antes/backup") && ss_crear_carpeta(CARPETA_SEGURA "/prueba_diag") &&
              ss_crear_carpeta(CARPETA_SEGURA "/borrando");
    ok = ok && archivo(CARPETA_SEGURA "/claves.bvk", 300) && archivo(CARPETA_SEGURA "/claves_copia.bvk", 300) &&
         archivo(CARPETA_SEGURA "/boveda.bvd", 9000) && archivo(CARPETA_SEGURA "/formato.txt", 0) &&
         archivo(CARPETA_SEGURA "/backup/boveda.bvd.1", 8192) && archivo(CARPETA_SEGURA "/archivos/a1b2c3.bva", 512) &&
         archivo(CARPETA_SEGURA "/grabaciones/g1.bva", 70000) &&
         archivo(CARPETA_SEGURA "/grabaciones/g_en_marcha.bva", 1000) &&
         archivo(CARPETA_SEGURA "/rapidas/r1.bva", 5000) && archivo(CARPETA_SEGURA "/antes/claves.bvk", 300) &&
         archivo(CARPETA_SEGURA "/antes/backup/boveda.bvd.1", 100) &&
         archivo(CARPETA_SEGURA "/prueba_diag/x.bvd", 10) && archivo(CARPETA_SEGURA "/borrando/y.bvd", 10);
    // Un guardado a medias (.tmp) no entra.
    FILE *t = fopen((std::string(argv[1]) + CARPETA_SEGURA "/boveda.bvd.tmp").c_str(), "wb");
    if (t) {
        fputs("medias", t);
        fclose(t);
    }
    comprobar("se crea la bóveda falsa", ok && t);

    uint64_t esp = 0, esc = 0;
    uint32_t n = 0;
    comprobar("copia completa: se hace sin errores, en trozos de 4 KB como mucho", hacer(argv[2], false, &esp, &esc, &n));
    comprobar("copia completa: mide lo anunciado", esp == esc && esc % 512 == 0);
    comprobar("copia completa: 10 archivos (sin .tmp, prueba_diag, borrando ni la grabación en marcha)", n == 10);
    comprobar("sin grabaciones: se hace sin errores", hacer(argv[3], true, &esp, &esc, &n));
    comprobar("sin grabaciones: mide lo anunciado", esp == esc && esc % 512 == 0);
    comprobar("sin grabaciones: 8 archivos", n == 8);

    // Sin la carpeta, no hay copia.
    comprobar("sin la carpeta de la bóveda no hace nada", copia_tar_abrir("/no_existe", false, nullptr, 0) == nullptr);
    printf("%s: %d de %d\n", g_fallos ? "FALLA" : "TODO BIEN", g_pruebas - g_fallos, g_pruebas);
    return g_fallos ? 1 : 0;
}
