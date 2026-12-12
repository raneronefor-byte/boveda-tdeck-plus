// prueba_utf8.cpp — Se ejecuta en la Raspberry Pi, NO en el T-Deck.
// Usa el código real de LVGL 8.4 (lib/lvgl/src/misc/lv_txt.c) para:
//   1) reproducir el cuelgue de la ñ de la Fase 1 (insertar 0xF1 y borrarlo);
//   2) comprobar la corrección (insertar los bytes UTF-8 empaquetados);
//   3) comprobar utf8_sanear() con textos mal formados y con textos aleatorios.
// Uso: ./pruebas/prueba_utf8.sh
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sys/wait.h>
#include <unistd.h>
#include "../src/utf8.h"
#include "misc/lv_txt.h"

static int s_fallos = 0;
#define COMPROBAR(cond, msg)                                         \
    do {                                                             \
        if (!(cond)) { printf("  FALLO: %s\n", msg); s_fallos++; }   \
    } while (0)

static void hex(const char *t)
{
    for (const unsigned char *p = (const unsigned char *)t; *p; ++p) printf("%02X ", *p);
}

// Lo mismo que hace lv_textarea_add_char(): el uint32_t se copia tal cual a memoria.
static void insertar_como_lvgl(char *buf, uint32_t pos_caracter, uint32_t c)
{
    uint32_t u32_buf[2] = {c, 0};
    _lv_txt_ins(buf, pos_caracter, (const char *)u32_buf);
}

// Lo que hace lv_textarea_del_char(): borra 1 carácter delante del cursor.
static void borrar_como_lvgl(char *buf, uint32_t cursor)
{
    _lv_txt_cut(buf, cursor - 1, 1);
}

static void prueba_fallo_antiguo()
{
    printf("1) Fallo antiguo: insertar 0xF1 (número de la ñ) y borrarlo\n");
    fflush(stdout);
    pid_t pid = fork();
    if (pid == 0) {
        alarm(5);                                  // si se queda en bucle, se corta a los 5 s
        char *t = (char *)calloc(1, 2);            // como LVGL: memoria justa para el texto
        insertar_como_lvgl(t, 0, 0xF1);
        printf("   texto tras insertar: ");
        hex(t);
        printf("(1 byte; LVGL cree que empieza un carácter de 4)\n");
        fflush(stdout);
        borrar_como_lvgl(t, 1);
        printf("   borrar terminó sin fallar (inesperado)\n");
        _exit(0);
    }
    int st = 0;
    waitpid(pid, &st, 0);
    if (WIFSIGNALED(st)) {
        int s = WTERMSIG(st);
        printf("   REPRODUCIDO: al borrar, el proceso muere con la señal %d (%s)\n", s,
               s == SIGSEGV ? "escritura fuera de la memoria" : s == SIGALRM ? "bucle sin fin" : "otra");
    } else {
        printf("   no se reprodujo\n");
        s_fallos++;
    }
}

static void prueba_correccion()
{
    printf("2) Corrección: insertar los bytes UTF-8 empaquetados\n");
    COMPROBAR(utf8_empaquetar_lvgl(0xF1) == 0xB1C3, "ñ debe empaquetarse como 0xB1C3");
    COMPROBAR(utf8_empaquetar_lvgl('a') == 'a', "ASCII no cambia");
    COMPROBAR(utf8_empaquetar_lvgl(0x20AC) == 0xAC82E2, "€ debe ser E2 82 AC");

    char *t = (char *)calloc(1, 64);
    insertar_como_lvgl(t, 0, utf8_empaquetar_lvgl(0xF1));
    printf("   ñ insertada: ");
    hex(t);
    printf("\n");
    COMPROBAR(strcmp(t, "ñ") == 0, "el texto debe ser exactamente ñ (C3 B1)");
    borrar_como_lvgl(t, 1);
    COMPROBAR(t[0] == 0, "Retroceso debe borrar los 2 bytes");
    printf("   tras Retroceso: %s\n", t[0] == 0 ? "vacío (bien)" : "NO vacío");

    // Todas las letras españolas, una detrás de otra, y borrado desde el final.
    const uint32_t cps[] = {0xF1, 0xD1, 0xE1, 0xE9, 0xED, 0xF3, 0xFA, 0xC1, 0xC9, 0xCD,
                            0xD3, 0xDA, 0xFC, 0xDC, 0xBF, 0xA1, 0xB0, 0x20AC, 0x2026};
    const size_t n = sizeof(cps) / sizeof(cps[0]);
    memset(t, 0, 64);
    for (size_t i = 0; i < n; i++) insertar_como_lvgl(t, (uint32_t)i, utf8_empaquetar_lvgl(cps[i]));
    printf("   texto: %s\n", t);
    COMPROBAR(strcmp(t, "ñÑáéíóúÁÉÍÓÚüÜ¿¡°€…") == 0, "texto con todas las letras");
    COMPROBAR(utf8_valido(t), "el texto debe ser UTF-8 válido");
    for (size_t quedan = n; quedan > 0; quedan--) {
        borrar_como_lvgl(t, (uint32_t)quedan);
        COMPROBAR(utf8_valido(t), "tras cada Retroceso el texto sigue siendo válido");
        COMPROBAR(utf8_longitud(t) == quedan - 1, "cada Retroceso borra exactamente 1 carácter");
    }
    COMPROBAR(t[0] == 0, "al final queda vacío");
    free(t);
}

static void prueba_sanear()
{
    printf("3) Reparar textos mal formados\n");
    struct { const char *entrada, *esperado; } casos[] = {
        {"\xF1", "?"},                       // el byte del fallo
        {"a\xC3", "a?"},                     // carácter cortado al final
        {"\xE2\x82", "??"},                  // 3 bytes cortado
        {"\xC0\xAF", "??"},                  // sobrelarga
        {"\xED\xA0\x80", "???"},             // sustituto UTF-16
        {"\xF4\x90\x80\x80", "????"},        // por encima de U+10FFFF
        {"ñ\xFF" "b", "ñ?b"},
        {"Año ¿Qué tal?", "Año ¿Qué tal?"},  // texto bueno: no se toca
    };
    for (auto &c : casos) {
        char b[32];
        strcpy(b, c.entrada);
        utf8_sanear(b);
        bool ok = strcmp(b, c.esperado) == 0 && utf8_valido(b);
        if (!ok) { printf("  FALLO con "); hex(c.entrada); printf("-> "); hex(b); printf("\n"); s_fallos++; }
    }

    // Textos aleatorios: tras repararlos, LVGL nunca debe salirse del texto al borrar.
    srand(1234);
    const int N = 200000;
    for (int k = 0; k < N; k++) {
        char b[24];
        int len = rand() % 20;
        for (int i = 0; i < len; i++) {
            int r = rand() % 4;
            b[i] = (char)(r == 0 ? 0x20 + rand() % 0x5F : 0x80 + rand() % 0x80);
        }
        b[len] = 0;
        utf8_sanear(b);
        if (!utf8_valido(b)) { s_fallos++; printf("  FALLO: aleatorio no válido tras reparar\n"); break; }
        size_t chars = utf8_longitud(b);
        for (size_t quedan = chars; quedan > 0; quedan--) {
            size_t total = strlen(b);
            uint32_t pos = _lv_txt_encoded_get_byte_id(b, (uint32_t)(quedan - 1));
            uint32_t tam = _lv_txt_encoded_get_byte_id(&b[pos], 1);
            if (pos + tam > total) { s_fallos++; printf("  FALLO: LVGL se saldría del texto\n"); k = N; break; }
            _lv_txt_cut(b, (uint32_t)(quedan - 1), 1);
        }
        if (k < N && b[0] != 0) { s_fallos++; printf("  FALLO: no quedó vacío\n"); break; }
    }
    printf("   %d textos aleatorios reparados y borrados carácter a carácter\n", N);

    // Codificar y volver a leer con el decodificador de LVGL.
    for (uint32_t cp = 1; cp < 0x30000; cp += 7) {
        char b[5] = {0};
        if (!utf8_codificar(cp, b)) continue;
        uint32_t i = 0;
        if (_lv_txt_encoded_next(b, &i) != cp) { s_fallos++; printf("  FALLO: U+%04X\n", (unsigned)cp); break; }
    }
}

int main()
{
    prueba_fallo_antiguo();
    prueba_correccion();
    prueba_sanear();
    printf("\n%s (%d fallos)\n", s_fallos ? "HAY FALLOS" : "TODO BIEN", s_fallos);
    return s_fallos ? 1 : 0;
}
