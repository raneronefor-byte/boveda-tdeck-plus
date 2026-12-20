// prueba_memoria.cpp — Se ejecuta en la Raspberry Pi, NO en el T-Deck.
// Comprueba la memoria que se borra al liberarse: src/lv_mem_seguro.c (la de LVGL) y
// src/memoria.cpp (la de la base de datos):
//   - que NUNCA se escribe fuera de lo pedido;
//   - que al liberar un bloque, todo lo que había está a cero;
//   - que al crecer o encoger no se pierde nada.
// Imita el montón del ESP32 con CONFIG_HEAP_POISONING_LIGHT: una marca delante y otra
// detrás de lo pedido (y algo de holgura), que se comprueban al liberar. En el ESP32, una
// marca pisada reinicia el chip: así falló la v0.4.0 (pantalla en negro). La primera
// prueba repite el método de la v0.4.0 y tiene que DETECTAR ese fallo.
// Uso: ./pruebas/prueba_memoria.sh
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <initializer_list>
#include <sys/random.h>
#include "../include/lv_mem_seguro.h"
#include "../src/crypto.h"
#include "../src/memoria.h"
#include "prueba_memoria_monton.h"

// --- Lo que en el T-Deck pone crypto_esp.cpp (crypto.cpp lo necesita para enlazar) ----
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

// --- Montón con marcas de control ---------------------------------------------------------
// [tamaño pedido (8)][marca de delante (4)][relleno (4)][datos n][marca de detrás (4)][holgura 24]
// La holgura imita lo que sobra del bloque y el principio del bloque siguiente: también se
// vigila (la v0.4.0 escribía ahí 8 bytes de más).
static const uint32_t MARCA_INI = 0xABBA1234u, MARCA_FIN = 0xBAAD5678u;
static const size_t DELANTE = 16, HOLGURA = 24;
static int g_rotos = 0, g_sin_borrar = 0, g_vivos = 0;
static bool g_exigir_ceros = true;

void *prueba_malloc(size_t n)
{
    uint8_t *b = (uint8_t *)malloc(DELANTE + n + 4 + HOLGURA);
    if (!b) return nullptr;
    memcpy(b, &n, sizeof(n));
    memcpy(b + 8, &MARCA_INI, 4);
    memset(b + 12, 0, 4);   // relleno; el byte 12 dice de dónde salió (LVGL: 'P' o 'I')
    uint8_t *d = b + DELANTE;
    memset(d, 0xCC, n);   // basura, como la memoria reutilizada
    memcpy(d + n, &MARCA_FIN, 4);
    memset(d + n + 4, 0x5A, HOLGURA);
    g_vivos++;
    return d;
}

static bool marcas_bien(uint8_t *d, size_t *n)
{
    uint8_t *b = d - DELANTE;
    uint32_t ini, fin;
    memcpy(n, b, sizeof(*n));
    memcpy(&ini, b + 8, 4);
    memcpy(&fin, d + *n, 4);
    bool ok = ini == MARCA_INI && fin == MARCA_FIN;
    for (size_t i = 0; i < HOLGURA; i++) ok = ok && d[*n + 4 + i] == 0x5A;
    return ok;
}

void prueba_free(void *p)
{
    if (!p) return;
    uint8_t *d = (uint8_t *)p;
    size_t n = 0;
    if (!marcas_bien(d, &n)) {
        g_rotos++;
    } else if (g_exigir_ceros) {
        for (size_t i = 0; i < n; i++)
            if (d[i]) {
                g_sin_borrar++;
                break;
            }
    }
    g_vivos--;
    free(d - DELANTE);
}

// PSRAM y RAM interna (para LVGL), como en el T-Deck. g_psram_llena simula la PSRAM sin sitio.
static bool g_psram_llena = false;

static void *reservar_en(size_t n, uint8_t sitio)
{
    uint8_t *d = (uint8_t *)prueba_malloc(n);
    if (d) d[12 - (ptrdiff_t)DELANTE] = sitio;
    return d;
}

void *prueba_malloc_psram(size_t n) { return g_psram_llena ? nullptr : reservar_en(n, 'P'); }
void *prueba_malloc_interna(size_t n) { return reservar_en(n, 'I'); }
int prueba_es_psram(const void *p) { return ((const uint8_t *)p)[12 - (ptrdiff_t)DELANTE] == 'P'; }

void *prueba_realloc(void *p, size_t n)
{
    if (!p) return prueba_malloc(n);
    size_t viejo = 0;
    marcas_bien((uint8_t *)p, &viejo);
    void *q = prueba_malloc(n);
    if (q) memcpy(q, p, viejo < n ? viejo : n);
    bool z = g_exigir_ceros;
    g_exigir_ceros = false;
    prueba_free(p);
    g_exigir_ceros = z;
    return q;
}

// ------------------------------------------------------------------------------------------
static int g_fallos = 0, g_pruebas = 0;

static void comprobar(const char *nombre, bool ok)
{
    g_pruebas++;
    if (!ok) g_fallos++;
    printf("  %s %s\n", ok ? "OK  " : "MAL ", nombre);
}

// El método de la v0.4.0: borrar "el tamaño del bloque" que da el montón (en el ESP32,
// heap_caps_get_allocated_size, que cuenta el bloque entero con sus marcas) desde el dato.
static void liberar_como_v040(void *p)
{
    size_t n = 0;
    marcas_bien((uint8_t *)p, &n);
    size_t bloque_entero = n + 4 + DELANTE;   // lo que cuenta el montón (sin la holgura)
    memset(p, 0, bloque_entero);
    prueba_free(p);
}

struct Vivo {
    uint8_t *p;
    size_t n;
    uint8_t semilla;
};

static bool contenido_bien(const Vivo &v, size_t hasta)
{
    for (size_t i = 0; i < hasta; i++)
        if (v.p[i] != (uint8_t)(v.semilla + i)) return false;
    return true;
}

static void rellenar(Vivo &v)
{
    for (size_t i = 0; i < v.n; i++) v.p[i] = (uint8_t)(v.semilla + i);
}

static size_t tam_al_azar()
{
    int r = rand() % 100;
    if (r < 70) return 1 + rand() % 64;      // lo normal en LVGL: bloques pequeños
    if (r < 95) return 1 + rand() % 4000;    // textos de notas
    return 1 + rand() % 70000;               // grandes
}

// Miles de operaciones al azar con un juego de funciones de memoria.
template <typename R, typename L, typename D>
static void a_lo_loco(const char *quien, R reservar, L liberar, D redimensionar, bool encoge_en_sitio)
{
    const int MAX = 200;
    Vivo v[MAX] = {};
    bool contenido = true, alineado = true, cola_a_cero = true;
    srand(12345);
    for (int op = 0; op < 60000; op++) {
        int i = rand() % MAX;
        int que = rand() % 3;
        if (!v[i].p && que != 0) que = 0;
        if (que == 0 && !v[i].p) {
            v[i].n = tam_al_azar();
            v[i].p = (uint8_t *)reservar(v[i].n);
            v[i].semilla = (uint8_t)rand();
            alineado = alineado && ((uintptr_t)v[i].p % 4 == 0);
            rellenar(v[i]);
        } else if (que == 1 && v[i].p) {
            size_t nuevo = (rand() % 2) ? tam_al_azar() : v[i].n / (1 + rand() % 4) + 1;
            uint8_t *q = (uint8_t *)redimensionar(v[i].p, nuevo);
            size_t comun = nuevo < v[i].n ? nuevo : v[i].n;
            Vivo w = {q, nuevo, v[i].semilla};
            contenido = contenido && q && contenido_bien(w, comun);
            // Encogido en su sitio: lo que sobra tiene que haber quedado a cero.
            if (encoge_en_sitio && q == v[i].p && nuevo < v[i].n)
                for (size_t k = nuevo; k < v[i].n; k++) cola_a_cero = cola_a_cero && q[k] == 0;
            v[i] = w;
            v[i].semilla = (uint8_t)rand();
            rellenar(v[i]);
        } else if (v[i].p) {
            liberar(v[i].p);
            v[i].p = nullptr;
        }
    }
    for (int i = 0; i < MAX; i++)
        if (v[i].p) liberar(v[i].p);
    char t[160];
    snprintf(t, sizeof(t), "%s: 60 000 operaciones al azar, nada escrito fuera de lo pedido", quien);
    comprobar(t, g_rotos == 0);
    snprintf(t, sizeof(t), "%s: todo a cero al liberar", quien);
    comprobar(t, g_sin_borrar == 0);
    snprintf(t, sizeof(t), "%s: al crecer o encoger no se pierde nada", quien);
    comprobar(t, contenido && cola_a_cero);
    snprintf(t, sizeof(t), "%s: bloques alineados y ninguno olvidado", quien);
    comprobar(t, alineado && g_vivos == 0);
}

int main()
{
    printf("Memoria que se borra al liberarse (con marcas de control como en el ESP32)\n");

    // 1) El método de la v0.4.0 tiene que romper las marcas (así se reiniciaba el T-Deck).
    g_rotos = 0;
    for (size_t n : {5u, 8u, 13u, 64u}) liberar_como_v040(prueba_malloc(n));
    comprobar("el método de la v0.4.0 pisa las marcas (reproduce la pantalla negra)", g_rotos == 4);
    g_rotos = g_sin_borrar = 0;
    g_vivos = 0;

    // 2) LVGL (lv_mem_seguro.c).
    a_lo_loco("LVGL", lv_mem_seguro_reservar, lv_mem_seguro_liberar, lv_mem_seguro_redimensionar, true);
    g_rotos = g_sin_borrar = 0;

    // 2b) Dónde va la memoria de LVGL y sus contadores (incidencia de la v0.4.2: LVGL llenaba
    //     la RAM interna y el cifrado por DMA se quedaba sin memoria).
    LvMemUso u;
    lv_mem_seguro_uso(&u);
    comprobar("LVGL: tras las 60 000 operaciones los contadores vuelven a cero (nada olvidado)",
              u.bytes_psram == 0 && u.bloques_psram == 0 && u.bytes_interna == 0 && u.bloques_interna == 0 &&
                  u.pico_psram > 0 && u.pico_interna == 0);
    void *b[50];
    size_t total = 0;
    for (int i = 0; i < 50; i++) {
        b[i] = lv_mem_seguro_reservar(10 + i);
        total += 10 + i;
    }
    lv_mem_seguro_uso(&u);
    bool todo_psram = u.bloques_psram == 50 && u.bytes_psram == total && u.bloques_interna == 0 && u.bytes_interna == 0;
    for (int i = 0; i < 50; i++) todo_psram = todo_psram && b[i] && prueba_es_psram((uint8_t *)b[i] - 4);
    comprobar("LVGL: con PSRAM libre, todo va a la PSRAM y nada a la RAM interna (arreglo de la v0.4.3)", todo_psram);
    void *e0 = b[0];
    b[0] = lv_mem_seguro_redimensionar(b[0], 5);      // 10 -> 5: encoge en su sitio
    b[1] = lv_mem_seguro_redimensionar(b[1], 3000);   // 11 -> 3000: se muda
    total = total - 10 + 5 - 11 + 3000;
    lv_mem_seguro_uso(&u);
    comprobar("LVGL: al encoger o crecer, los contadores siguen cuadrando",
              b[0] == e0 && b[1] && u.bytes_psram == total && u.bloques_psram == 50 && u.bloques_interna == 0);
    g_psram_llena = true;
    void *x = lv_mem_seguro_reservar(100);
    lv_mem_seguro_uso(&u);
    bool a_interna = x && !prueba_es_psram((uint8_t *)x - 4) && u.bloques_interna == 1 && u.bytes_interna == 100 &&
                     u.pico_interna == 100;
    g_psram_llena = false;
    lv_mem_seguro_liberar(x);
    for (int i = 0; i < 50; i++) lv_mem_seguro_liberar(b[i]);
    lv_mem_seguro_uso(&u);
    comprobar("LVGL: con la PSRAM llena pasa a la RAM interna y lo cuenta; al liberar, todo a cero",
              a_interna && u.bytes_psram == 0 && u.bloques_psram == 0 && u.bytes_interna == 0 &&
                  u.bloques_interna == 0 && g_rotos == 0 && g_sin_borrar == 0 && g_vivos == 0);

    // 3) Base de datos (memoria.cpp).
    a_lo_loco("Base de datos", mem_reservar, mem_liberar, mem_redimensionar, false);

    // 3b) VectorSeguro (las listas de la bóveda, v0.4.3+): en la memoria segura (PSRAM en el
    //     T-Deck); al crecer, cada copia vieja se borra, y al soltarlo, también.
    g_rotos = g_sin_borrar = 0;
    int vivos0 = g_vivos;
    {
        VectorSeguro<uint32_t> v;
        for (uint32_t i = 0; i < 5000; i++) v.push_back(0xA5A5A5A5u ^ i);
        bool bien = v.size() == 5000 && v[4999] == (0xA5A5A5A5u ^ 4999u) &&
                    mem_tamano(v.data()) >= 5000 * sizeof(uint32_t);
        comprobar("VectorSeguro: 5000 datos, en la memoria segura (mem_reservar)", bien);
    }
    comprobar("VectorSeguro: cada copia vieja al crecer, y al final todo, a cero al soltarse",
              g_sin_borrar == 0 && g_rotos == 0 && g_vivos == vivos0);

    // 4) Casos sueltos de LVGL.
    void *p = lv_mem_seguro_reservar(10);
    void *q = lv_mem_seguro_redimensionar(p, 0);
    comprobar("LVGL: redimensionar a 0 libera (y devuelve nada)", q == nullptr && g_vivos == 0);
    comprobar("LVGL: redimensionar «nada» reserva", (q = lv_mem_seguro_redimensionar(nullptr, 7)) != nullptr);
    lv_mem_seguro_liberar(q);
    lv_mem_seguro_liberar(nullptr);
    comprobar("LVGL: liberar «nada» no hace nada", g_vivos == 0 && g_rotos == 0);

    // 5) mem_reservar entrega la memoria a cero aunque el montón la dé con basura (0xCC): la v0.7.15 se
    //    colgaba al arrancar por leer un campo de una reserva sin rellenar.
    {
        bool cero = true;
        for (size_t n : {1u, 16u, 333u, 5000u}) {
            uint8_t *b = (uint8_t *)mem_reservar(n);
            for (size_t i = 0; b && i < n; i++) cero = cero && b[i] == 0;
            cero = cero && b;
            memset(b, 0xEE, n);
            mem_liberar(b);
        }
        uint8_t *b = (uint8_t *)mem_reservar(64);
        memset(b, 0xEE, 64);
        b = (uint8_t *)mem_redimensionar(b, 200);
        bool resto = b != nullptr;
        for (size_t i = 64; b && i < 200; i++) resto = resto && b[i] == 0;
        mem_liberar(b);
        comprobar("mem_reservar entrega la memoria a cero (y al crecer, lo nuevo también)", cero && resto);
    }

    printf("\n%s: %d pruebas, %d fallos\n", g_fallos ? "HAY FALLOS" : "TODO BIEN", g_pruebas, g_fallos);
    return g_fallos ? 1 : 0;
}
