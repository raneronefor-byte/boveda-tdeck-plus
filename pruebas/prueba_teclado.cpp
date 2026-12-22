// prueba_teclado.cpp — Se ejecuta en la Raspberry Pi, NO en el T-Deck.
// Simula pulsaciones en la matriz del teclado (una lectura cada 20 ms, como en el
// T-Deck) y comprueba lo que produce src/teclado.cpp: toques, pulsación larga,
// combinaciones de siempre, teclas persistentes, filtro de repeticiones y tecla muerta.
// Uso: ./pruebas/prueba_teclado.sh
#include <cstdio>
#include <cstring>
#include <string>
#include "../src/teclado.h"

static std::u32string g_sal;
static int g_luz = 0;
static int g_fallos = 0, g_pruebas = 0;
static void f_tecla(uint32_t k) { g_sal.push_back((char32_t)k); }
static void f_luz() { g_luz++; }
static const SalidaTeclado S = {f_tecla, nullptr, f_luz};
// Con avisos (la tecla del micrófono solo llega como aviso RES_MICRO, nunca como letra).
static int g_micros = 0;
static void f_evento(uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint32_t res)
{
    if (res == RES_MICRO) g_micros++;
}
static const SalidaTeclado S_EV = {f_tecla, f_evento, f_luz};
static const SalidaTeclado *g_s = &S;

static uint8_t g_m[KB_COLS];
static uint32_t g_t = 1000;
static ConfigAcc g_acc;

static void defecto()
{
    g_acc = ConfigAcc{1, 1, 1, 1, 1, 1, 0, 1, 600, 0};
    teclado_reiniciar();
    for (int m = 0; m < MOD_N; m++) teclado_set_estado_mod((Modificador)m, MOD_LIBRE);
    memset(g_m, 0, sizeof(g_m));
    g_sal.clear();
    g_luz = 0;
    g_t += 5000;
}

static void leer() { teclado_raw(g_m, g_t, g_acc, *g_s); }
static void esperar(uint32_t ms)
{
    uint32_t fin = g_t + ms;
    while (g_t < fin) {
        g_t += 20;
        if (g_t > fin) g_t = fin;
        leer();
    }
}

struct Pos { uint8_t c, r; };
static const Pos MAYUS = {1, 6}, ALT = {0, 4}, SYM = {0, 2}, INTRO = {3, 3}, BORRAR = {4, 3};
static Pos L(char letra)
{
    Pos p{0, 0};
    teclado_posicion(letra, &p.c, &p.r);
    return p;
}
static void pulsar(Pos p) { g_m[p.c] |= (1 << p.r); esperar(20); }
static void soltar(Pos p) { g_m[p.c] &= ~(1 << p.r); esperar(20); }
static void toque(Pos p, uint32_t ms = 60) { pulsar(p); esperar(ms); soltar(p); esperar(40); }
static void mantener(Pos p, uint32_t ms) { pulsar(p); esperar(ms); soltar(p); esperar(40); }

static std::string utf8(const std::u32string &s)
{
    std::string o;
    for (char32_t c : s) {
        if (c < 0x20) { char b[8]; snprintf(b, sizeof(b), "<%u>", (unsigned)c); o += b; }
        else if (c < 0x80) o += (char)c;
        else if (c < 0x800) { o += (char)(0xC0 | (c >> 6)); o += (char)(0x80 | (c & 0x3F)); }
        else { o += (char)(0xE0 | (c >> 12)); o += (char)(0x80 | ((c >> 6) & 0x3F)); o += (char)(0x80 | (c & 0x3F)); }
    }
    return o;
}

static void comprobar(const char *nombre, const std::u32string &esperado)
{
    g_pruebas++;
    bool ok = g_sal == esperado;
    if (!ok) g_fallos++;
    printf("%s %-58s -> «%s»%s%s%s\n", ok ? "  OK " : "  MAL", nombre, utf8(g_sal).c_str(),
           ok ? "" : "  (esperaba «", ok ? "" : utf8(esperado).c_str(), ok ? "" : "»)");
}

static void comprobar_si(const char *nombre, bool cond)
{
    g_pruebas++;
    if (!cond) g_fallos++;
    printf("%s %s\n", cond ? "  OK " : "  MAL", nombre);
}

int main()
{
    printf("Teclado: toques, pulsación larga y combinaciones\n");
    defecto(); toque(L('n'));                                    comprobar("toque n", U"n");
    defecto(); pulsar(L('n')); esperar(660);
    comprobar("mantener n 0,6 s: la ñ sale sin soltar", U"ñ");
    soltar(L('n')); esperar(40);                                 comprobar("... y al soltar no sale nada más", U"ñ");
    defecto(); mantener(L('n'), 2000);                           comprobar("mantener n 2 s: una sola ñ", U"ñ");
    defecto(); pulsar(ALT); pulsar(L('n'));
    comprobar("Alt mantenido + n: ñ en el acto", U"ñ");
    soltar(L('n')); soltar(ALT); esperar(40); toque(L('a'));   comprobar("... y Alt no se queda activo", U"ña");
    defecto(); toque(L('e')); toque(L('i')); toque(L('o')); toque(L('u')); toque(L('a'));
    comprobar("toques e i o u a", U"eioua");
    defecto(); mantener(L('a'), 700); mantener(L('e'), 700); mantener(L('i'), 700);
    mantener(L('o'), 700); mantener(L('u'), 700);              comprobar("mantener a e i o u", U"áéíóú");
    defecto(); pulsar(L('a')); esperar(40); pulsar(L('n')); esperar(40); soltar(L('a')); esperar(40);
    soltar(L('n')); esperar(40);                                comprobar("teclas solapadas a+n (escritura rápida)", U"an");
    defecto(); toque(INTRO); toque(BORRAR);                     comprobar("Intro y Retroceso", U"\x0a\x08");

    printf("Teclas persistentes\n");
    defecto(); toque(ALT); toque(L('n')); toque(L('n'));        comprobar("toque Alt, n, n: solo la primera es ñ", U"ñn");
    defecto(); toque(ALT); pulsar(L('a'));                      comprobar("toque Alt + a: á sin esperar", U"á");
    defecto(); toque(MAYUS); toque(L('a')); toque(L('a'));      comprobar("toque Mayús, a, a", U"Aa");
    defecto(); toque(MAYUS); mantener(L('n'), 700);             comprobar("toque Mayús + mantener n", U"Ñ");
    defecto(); toque(MAYUS); esperar(80); toque(MAYUS);
    comprobar_si("doble toque Mayús = BLOQ MAYÚS", teclado_estado_mod(MOD_MAYUS) == MOD_FIJO);
    toque(L('h')); toque(L('o')); toque(L('l')); toque(L('a')); comprobar("... escribe en mayúsculas", U"HOLA");
    mantener(L('n'), 700);                                      comprobar("... y mantener n da Ñ", U"HOLAÑ");
    toque(MAYUS); toque(L('a'));                                comprobar("otro toque quita el Bloq Mayús", U"HOLAÑa");
    defecto(); toque(MAYUS); esperar(800); toque(MAYUS);
    comprobar_si("dos toques lentos de Mayús: se cancela", teclado_estado_mod(MOD_MAYUS) == MOD_LIBRE);
    defecto(); mantener(MAYUS, 1200);
    comprobar_si("mantener Mayús sola mucho rato no la activa", teclado_estado_mod(MOD_MAYUS) == MOD_LIBRE);
    defecto(); pulsar(MAYUS); mantener(L('a'), 700); soltar(MAYUS); esperar(40);
    comprobar("Mayús mantenida + mantener a", U"Á");
    comprobar_si("... y Mayús no se queda activa", teclado_estado_mod(MOD_MAYUS) == MOD_LIBRE);
    defecto(); toque(ALT); toque(MAYUS); toque(L('n'));          comprobar("toque Alt, toque Mayús, n", U"Ñ");
    defecto(); toque(SYM); toque(L('v')); toque(SYM); mantener(L('v'), 700);
    toque(SYM); toque(L('b')); toque(SYM); mantener(L('b'), 700);
    comprobar("Sym+v, Sym+v larga, Sym+b, Sym+b larga", U"?¿!¡");
    defecto(); toque(SYM); esperar(80); toque(SYM); toque(L('w')); toque(L('e')); toque(L('r'));
    comprobar("Sym fijo: números", U"123");
    // Tocar el aviso de la pantalla: de una vez → fijo; fijo → se quita.
    defecto(); toque(SYM); teclado_aviso_tocado(MOD_SYM);
    comprobar_si("toque Sym + tocar el aviso «Sym» = SYM FIJO", teclado_estado_mod(MOD_SYM) == MOD_FIJO);
    toque(L('w')); toque(L('e')); toque(L('r'));                 comprobar("... números sin mantener Sym", U"123");
    teclado_aviso_tocado(MOD_SYM); toque(L('w'));                comprobar("tocar «SYM FIJO» lo quita", U"123w");
    defecto(); toque(MAYUS); teclado_aviso_tocado(MOD_MAYUS); toque(L('o')); toque(L('k'));
    comprobar("toque Mayús + tocar el aviso = BLOQ MAYÚS", U"OK");
    defecto(); toque(ALT); teclado_aviso_tocado(MOD_ALT); toque(L('a')); toque(L('e'));
    comprobar("toque Alt + tocar el aviso = ALT FIJO (á é)", U"áé");
    teclado_aviso_tocado(MOD_ALT); toque(L('a'));                comprobar("tocar «ALT FIJO» lo quita", U"áéa");
    defecto(); teclado_aviso_tocado(MOD_SYM);
    comprobar_si("tocar sin aviso (Sym suelto) no hace nada", teclado_estado_mod(MOD_SYM) == MOD_LIBRE);
    defecto(); toque(ALT); toque(L('c'));                        comprobar("toque Alt + c = Salir", U"\x1b");
    defecto(); pulsar(ALT); toque(L('w')); soltar(ALT);          comprobar("Alt mantenido + w = foco anterior", U"\x0b");
    defecto(); pulsar(ALT); toque(L('s')); soltar(ALT);          comprobar("Alt mantenido + s = foco siguiente", U"\x09");
    defecto(); pulsar(ALT); toque(L('a')); toque(L('e')); toque(L('i')); toque(L('o')); toque(L('u'));
    soltar(ALT);                                                 comprobar("Alt mantenido + a e i o u (tildes)", U"áéíóú");
    defecto(); toque(ALT); toque(L('b'));
    comprobar_si("toque Alt + b: luz del teclado (nosotros)", g_luz == 1 && g_sal.empty());
    defecto(); pulsar(ALT); toque(L('b')); soltar(ALT);
    comprobar_si("Alt mantenido + b: la luz la cambia el teclado, no nosotros", g_luz == 0 && g_sal.empty());

    printf("Opciones desactivadas y filtro de repeticiones\n");
    defecto(); g_acc.persistentes = 0; toque(MAYUS); toque(L('a')); pulsar(MAYUS); toque(L('a')); soltar(MAYUS);
    comprobar("sin persistentes: toque Mayús no vale, mantenida sí", U"aA");
    defecto(); g_acc.pulsacion_larga = 0; pulsar(L('n'));        comprobar("sin pulsación larga: n sale al pulsar", U"n");
    esperar(800); soltar(L('n')); esperar(40);                   comprobar("... y mantenerla no da ñ", U"n");
    defecto(); g_acc.rebote_ms = 250;
    toque(L('l'), 40); esperar(20); toque(L('l'), 40); esperar(400); toque(L('l'), 40);
    comprobar("ignorar repeticiones (0,25 s): l, l rápida, l", U"ll");
    defecto(); g_acc.rebote_ms = 400; toque(MAYUS, 40); toque(MAYUS, 40);
    comprobar_si("el filtro no rompe el doble toque de Mayús", teclado_estado_mod(MOD_MAYUS) == MOD_FIJO);

    printf("Modo tecla muerta (firmware antiguo del teclado)\n");
    auto bytes = [](const char *b) { for (; *b; b++) { g_t += 300; teclado_byte((uint8_t)*b, g_t, g_acc, S); } };
    defecto(); bytes("$n$a$e$?$!");                              comprobar("$n $a $e $? $!", U"ñáé¿¡");
    defecto(); bytes("$$a$x");                                   comprobar("$$ = $ y $x = $x", U"$a$x");
    defecto(); bytes("\x0c");                                    comprobar("Alt+C (0x0C) = Salir", U"\x1b");
    defecto(); teclado_set_estado_mod(MOD_MAYUS, MOD_FIJO); bytes("a$n");
    comprobar("Bloq Mayús de la capa «ñá»: a, $n", U"AÑ");

    printf("Gestos con el dedo (Atrás y cerrar el teclado en pantalla)\n");
    const int Z = 120;   // el teclado en pantalla empieza en y = 120
    comprobar_si("a la derecha 40 px: Atrás", gesto_en_curso(40, 5, 60, 0) == GESTO_ATRAS);
    comprobar_si("... y cuenta al soltar con 80 px, no con 50", gesto_completo(GESTO_ATRAS, 80, 5) && !gesto_completo(GESTO_ATRAS, 50, 5));
    comprobar_si("a la derecha en diagonal: nada", gesto_en_curso(40, 30, 60, 0) == GESTO_NADA);
    comprobar_si("abajo 25 px sobre el teclado: cerrarlo", gesto_en_curso(3, 25, 150, Z) == GESTO_BAJAR_TECLADO);
    comprobar_si("... y cuenta al soltar con 35 px, no con 25", gesto_completo(GESTO_BAJAR_TECLADO, 3, 35) && !gesto_completo(GESTO_BAJAR_TECLADO, 3, 25));
    comprobar_si("abajo 25 px por encima del teclado: nada", gesto_en_curso(3, 25, 100, Z) == GESTO_NADA);
    comprobar_si("abajo con el teclado cerrado: nada", gesto_en_curso(3, 40, 150, 0) == GESTO_NADA);
    comprobar_si("abajo solo 15 px (tecla un poco torcida): nada", gesto_en_curso(2, 15, 150, Z) == GESTO_NADA);
    comprobar_si("abajo en diagonal: nada", gesto_en_curso(20, 25, 150, Z) == GESTO_NADA);
    comprobar_si("hacia arriba sobre el teclado: nada", gesto_en_curso(0, -40, 200, Z) == GESTO_NADA);

    printf("Tecla del micrófono (Grabadora, 0.7.8)\n");
    {
        const Pos MIC = {0, 6};
        g_s = &S_EV;
        defecto(); g_micros = 0; toque(MIC);
        comprobar_si("toque del micrófono: un aviso y ninguna letra", g_micros == 1 && g_sal.empty());
        defecto(); g_micros = 0; toque(MIC); toque(MIC); toque(L('a'));
        comprobar_si("dos toques: dos avisos; las letras siguen igual", g_micros == 2 && g_sal == U"a");
        defecto(); g_micros = 0; pulsar(SYM); toque(MIC); soltar(SYM);
        comprobar_si("Sym + micrófono: el 0 de siempre, sin aviso", g_micros == 0 && g_sal == U"0");
        defecto(); g_micros = 0; pulsar(SYM); toque(MIC); toque(MIC); soltar(SYM);
        comprobar_si("Sym + micrófono dos veces: «00», sin aviso (no graba)", g_micros == 0 && g_sal == U"00");
        g_s = &S;
    }

    printf("Atajo del micrófono: dos pulsaciones (V9)\n");
    {
        MicDoble m = {0, 0, 0};
        bool trag = true;
        bool sola = mic_doble_pulsar(m, 1000, false);
        comprobar_si("una pulsación: cuenta como sola y no es pareja", sola && mic_doble_tomar(m, &trag) == 0);
        bool otra = mic_doble_pulsar(m, 1300, false);
        comprobar_si("dos en 0,3 s: una pareja; la segunda no cuenta como sola",
                     !otra && mic_doble_tomar(m, &trag) == 1 && !trag);
        comprobar_si("recogida la pareja, no queda nada", mic_doble_tomar(m, &trag) == 0);
        m = MicDoble{0, 0, 0};
        mic_doble_pulsar(m, 5000, false);
        sola = mic_doble_pulsar(m, 5600, false);
        comprobar_si("dos separadas 0,6 s: no son pareja (dos solas)", sola && mic_doble_tomar(m, &trag) == 0);
        m = MicDoble{0, 0, 0};
        mic_doble_pulsar(m, 9000, false);
        mic_doble_pulsar(m, 9200, false);
        sola = mic_doble_pulsar(m, 9400, false);
        comprobar_si("tres seguidas: una pareja y la tercera empieza otra", sola && mic_doble_tomar(m, &trag) == 1);
        m = MicDoble{0, 0, 0};
        sola = mic_doble_pulsar(m, 20000, true);
        mic_doble_pulsar(m, 20300, false);
        comprobar_si("luz apagada: la primera solo la enciende y las dos paran (pareja con la primera tragada)",
                     !sola && mic_doble_tomar(m, &trag) == 1 && trag);
        m = MicDoble{0, 0, 0};
        mic_doble_pulsar(m, 0xFFFFFF00u, false);
        mic_doble_pulsar(m, 0x00000080u, false);   // (el reloj da la vuelta entre las dos)
        comprobar_si("también cuando el reloj da la vuelta", mic_doble_tomar(m, &trag) == 1);
    }

    printf("\n%s: %d pruebas, %d fallos\n", g_fallos ? "HAY FALLOS" : "TODO BIEN", g_pruebas, g_fallos);
    return g_fallos ? 1 : 0;
}
