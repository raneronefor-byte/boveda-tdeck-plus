// utilidades.h — Lógica de las 9 utilidades de la Fase 5. Sin Arduino ni
// LVGL: se prueba en la Raspberry Pi (pruebas/prueba_utilidades.sh) y Diagnóstico repite las
// mismas pruebas en el T-Deck (autoprueba_util.cpp). Las pantallas están en ui_util.cpp y lo
// propio del aparato (altavoz, batería, linterna) en utilidades_esp.cpp.
// Todo lo que sale "al azar" (generador, dados, moneda) viene del TRNG (trng_llenar).
#pragma once
#include <stddef.h>
#include <stdint.h>

// --- Azar sin sesgo (TRNG) ------------------------------------------------------------------------
// Número al azar en [0, n) con muestreo por rechazo (sin sesgo aunque n no sea potencia de 2).
// Usa una reserva de bytes del TRNG que se borra tras usarla (azar_borrar). false si el TRNG falla.
bool azar_menor(uint32_t n, uint32_t *r);
void azar_borrar();   // pone a cero la reserva (al terminar de generar)

// --- 1. Calculadora -------------------------------------------------------------------------------
// Evalúa una expresión: + - * / × ÷ ^ (potencia, por la derecha), paréntesis, % (por ciento),
// ! (factorial), menos delante, funciones sqrt √ sin cos tan asin acos atan log (base 10) ln exp
// abs y las constantes pi π e. Decimales con coma o con punto. 'grados': ángulos en grados.
// false con 'error' explicado en el idioma elegido (p. ej. "división por cero" · "division by zero").
bool calc_evaluar(const char *expr, bool grados, double *res, char *error, size_t n);
// Resultado con el separador decimal del idioma y como mucho 10 cifras significativas ("0,3333333333",
// "1,5e20" · "0.3333333333", "1.5e20").
void calc_formatear(double v, char *out, size_t n);

// --- 2. Calendario --------------------------------------------------------------------------------
bool cal_bisiesto(int y);
int cal_dias_mes(int y, int m);                 // m = 1..12
int cal_dia_semana(int y, int m, int d);        // 0 = lunes … 6 = domingo
void cal_pascua(int y, int *m, int *d);         // Domingo de Resurrección (calendario gregoriano)
// Fiesta nacional de España (las 10 del BOE), o nullptr: Año Nuevo, Epifanía del Señor, Viernes
// Santo, Fiesta del Trabajo, Asunción de la Virgen, Fiesta Nacional de España, Todos los Santos,
// Día de la Constitución, Inmaculada Concepción y Navidad.
const char *cal_festivo(int y, int m, int d);
const char *cal_nombre_mes(int m);              // "enero"… · "January"… (según el idioma)
const char *cal_nombre_dia(int dia_semana);     // "lunes"… · "Monday"… (0 = lunes)
uint32_t cal_fecha(int y, int m, int d);        // AAAAMMDD (así se guardan las notas por día)
bool cal_desde_fecha(uint32_t f, int *y, int *m, int *d);
void cal_sumar_dias(int *y, int *m, int *d, int dias);

// --- 3. GPS: distancias y direcciones ----------------------------------------------------------------
double geo_distancia_m(double lat1, double lon1, double lat2, double lon2);   // haversine
double geo_rumbo(double lat1, double lon1, double lat2, double lon2);         // 0..360 (0 = norte)
const char *geo_cardinal(double grados);        // N NE E SE S SO O NO · N NE E SE S SW W NW
void geo_texto_distancia(double m, char *out, size_t n);   // "850 m", "12,3 km", "505 km"
void geo_texto_coord(double lat, double lon, char *out, size_t n);   // "40,41680° N  3,70380° O" · "40.41680° N  3.70380° W"
// Lee una coordenada escrita a mano: "40.4168", "40,4168", "-3,7038", "3,7038 O", "40.4 N".
bool geo_leer(const char *s, bool es_latitud, double *v);

// --- 4. Generador de contraseñas y frases ----------------------------------------------------------------
enum : uint8_t { GEN_MAYUS = 1, GEN_MINUS = 2, GEN_CIFRAS = 4, GEN_SIMBOLOS = 8 };
#define GEN_LARGO_MIN 8
#define GEN_LARGO_MAX 64
#define GEN_PALABRAS_MIN 3
#define GEN_PALABRAS_MAX 12
#define GEN_SIMBOLOS_TODOS "!#$%&*+-=?@_.:"   // los de «Todos»
// Contraseña de 'largo' caracteres con al menos uno de cada juego elegido. 'sin_parecidos'
// quita 0 O o 1 l I. 'simbolos': los del juego GEN_SIMBOLOS (nullptr = GEN_SIMBOLOS_TODOS).
// 'out' necesita largo + 1 bytes. false si el TRNG falla o no hay juegos.
bool gen_clave(char *out, size_t largo, uint8_t juegos, bool sin_parecidos, const char *simbolos = nullptr);
double gen_bits_clave(size_t largo, uint8_t juegos, bool sin_parecidos, const char *simbolos = nullptr);
size_t gen_alfabeto(uint8_t juegos, bool sin_parecidos, char *out, size_t n,
                    const char *simbolos = nullptr);   // los caracteres posibles
// Frase de 'palabras' palabras en el idioma de la Bóveda (gen_palabras(): español sin tildes ni ñ, o inglés; se
// teclean en cualquier teclado), separadas por 'sep'; con 'mayus', la primera letra de cada una en mayúscula; con
// 'numero', dos cifras al final. false si no cabe en 'n' o el TRNG falla.
bool gen_frase(char *out, size_t n, int palabras, char sep, bool mayus, bool numero);
double gen_bits_frase(int palabras, bool numero);
// «Fácil de recordar» [V3]: GEN_FACIL_PALABRAS palabras con la
// primera letra en mayúscula, separadas por puntos, y dos cifras al final (como Caballo.Puerta.Nube.Lento.Mar.27, o
// en inglés Horse.Door.Cloud.Slow.Sea.27). Solo letras, cifras y puntos: sale igual con teclado español o inglés.
// Con 2048 palabras (las dos listas), 61,6 bits.
#define GEN_FACIL_PALABRAS 5
bool gen_facil(char *out, size_t n);
bool gen_facil_valida(const char *f);   // ¿es como Caballo.Puerta.Nube.Lento.Mar.27, con palabras de la lista?
double gen_bits_facil();
const char *gen_fuerza(double bits);   // "débil", "aceptable", "fuerte", "muy fuerte" (en el idioma elegido)

// Opciones del generador: las mismas en Utilidades → Generador, en «Sugerir»
// del editor de contraseñas y en la web de Transferir. Se recuerdan dentro de la bóveda cifrada
// (BaseDatos::gen, "gen" en el JSON). Símbolos: ninguno, solo - y _, todos (GEN_SIMBOLOS_TODOS) o los que
// escriba el usuario ('mios': solo signos ASCII, sin letras, cifras, espacios ni repetidos).
enum : uint8_t { GEN_SIM_NINGUNO = 0, GEN_SIM_GUIONES = 1, GEN_SIM_TODOS = 2, GEN_SIM_MIOS = 3 };
#define GEN_MIOS_MAX 32      // (hay 32 signos ASCII: caben todos)
#define GEN_SALIDA_MAX (GEN_LARGO_MAX + 160)   // bytes para lo generado (contraseña o frase)
// Qué se genera (OpcionesGen::frase): contraseña, frase de palabras (solo en Utilidades) o «Fácil de recordar»
// (V3: en Utilidades, en «Sugerir» y en «Generar nueva»; la web no la cambia, pero hace contraseñas).
enum : uint8_t { GEN_MODO_CLAVE = 0, GEN_MODO_FRASE = 1, GEN_MODO_FACIL = 2 };
struct OpcionesGen {
    uint8_t frase = GEN_MODO_CLAVE;                        // GEN_MODO_*
    uint8_t largo = 20;                                    // GEN_LARGO_MIN..GEN_LARGO_MAX
    uint8_t juegos = GEN_MAYUS | GEN_MINUS | GEN_CIFRAS;   // letras y cifras (al menos uno); los símbolos, aparte
    uint8_t simbolos = GEN_SIM_TODOS;
    char mios[GEN_MIOS_MAX + 1] = "-_.!";
    uint8_t sin_parecidos = 0;
    uint8_t palabras = 6;                                  // GEN_PALABRAS_MIN..GEN_PALABRAS_MAX
    char sep = '-';                                        // '-', ' ', '.' o '_'
    uint8_t mayus = 0, numero = 0;                         // de la frase
};
// Deja las opciones dentro de lo posible (lo que llega de la tarjeta o del navegador).
void gen_opciones_arreglar(OpcionesGen &o);
bool gen_opciones_iguales(const OpcionesGen &a, const OpcionesGen &b);
// Solo los símbolos válidos de 'in' (ver arriba), como mucho GEN_MIOS_MAX. Devuelve cuántos.
size_t gen_simbolos_limpiar(const char *in, char *out, size_t n);
// Los símbolos que usan las opciones ("" = ninguno). 'buf': GEN_MIOS_MAX + 1 bytes.
const char *gen_simbolos_de(const OpcionesGen &o, char *buf, size_t n);
// nullptr si se puede generar; si no, por qué (para enseñarlo).
const char *gen_opciones_problema(const OpcionesGen &o);
// Contraseña (o frase) según las opciones. 'out': GEN_SALIDA_MAX bytes. false si el TRNG falla o hay un
// problema con las opciones (gen_opciones_problema).
bool gen_con_opciones(char *out, size_t n, const OpcionesGen &o);
double gen_bits_opciones(const OpcionesGen &o);
extern const char *const PALABRAS_ES[];
extern const uint16_t N_PALABRAS_ES;
// La lista inglesa (V4): la de BIP-0039 tal cual (licencia MIT; src/palabras_en.cpp).
extern const char *const PALABRAS_EN[];
extern const uint16_t N_PALABRAS_EN;
// La lista del idioma de la Bóveda: las frases y «Fácil de recordar» salen en ese idioma (las dos tienen 2048).
const char *const *gen_palabras(uint16_t *n);

// --- 5. Códigos de verificación (TOTP, RFC 6238; HOTP, RFC 4226) ------------------------------------------
enum AlgOtp : uint8_t { OTP_SHA1 = 0, OTP_SHA256 = 1, OTP_SHA512 = 2 };
// Base32 (RFC 4648): mayúsculas o minúsculas, con o sin '=' y sin contar espacios ni guiones.
bool otp_base32(const char *s, uint8_t *out, size_t max, size_t *n);
bool otp_hotp(const uint8_t *clave, size_t nclave, uint64_t contador, uint8_t digitos, AlgOtp alg, uint32_t *codigo);
bool otp_totp(const uint8_t *clave, size_t nclave, uint64_t t_unix, uint8_t periodo, uint8_t digitos, AlgOtp alg,
              uint32_t *codigo);
// Comprueba un secreto escrito a mano (al menos 80 bits, como pide la RFC 4226).
bool otp_secreto_valido(const char *s);
const char *otp_nombre_alg(AlgOtp a);

// --- 6. Cronómetro y temporizador (el tiempo se pasa desde fuera, en milisegundos) ---------------------------
#define CRONO_VUELTAS 10
struct Cronometro {
    bool marcha = false;
    uint32_t inicio = 0, acumulado = 0;   // ms
    uint32_t vuelta[CRONO_VUELTAS] = {};  // tiempo total en cada vuelta, la más reciente primero
    uint8_t n_vueltas = 0;
};
void crono_iniciar(Cronometro &c, uint32_t ahora);
void crono_parar(Cronometro &c, uint32_t ahora);
void crono_reiniciar(Cronometro &c);
void crono_vuelta(Cronometro &c, uint32_t ahora);
uint32_t crono_ms(const Cronometro &c, uint32_t ahora);

struct Temporizador {
    uint32_t duracion = 0;    // ms elegidos
    uint32_t restante = 0;    // ms que quedaban al pausar
    uint32_t fin = 0;         // ahora + restante, mientras va
    bool marcha = false, sonando = false;
};
void temp_poner(Temporizador &t, uint32_t ms);
void temp_iniciar(Temporizador &t, uint32_t ahora);
void temp_parar(Temporizador &t, uint32_t ahora);
void temp_reiniciar(Temporizador &t);
uint32_t temp_restante(const Temporizador &t, uint32_t ahora);
// true UNA vez, cuando llega a cero (entonces 'sonando' = true hasta temp_callar).
bool temp_comprobar(Temporizador &t, uint32_t ahora);
void temp_callar(Temporizador &t);
void texto_tiempo(uint32_t ms, bool decimas, char *out, size_t n);   // "1:02:03", "05:07,4" · "05:07.4"

// --- 7. Salida y puesta de sol (NOAA) --------------------------------------------------------------------
enum EstadoSol : uint8_t { SOL_NORMAL = 0, SOL_NOCHE_POLAR, SOL_MEDIANOCHE };
// Minutos desde las 00:00 UTC de ese día (pueden ser negativos o pasar de 1440).
EstadoSol sol_horas(int y, int m, int d, double lat, double lon, double *salida, double *puesta,
                    double *mediodia);

// --- 8. Estado del equipo -------------------------------------------------------------------------------
int bateria_porcentaje(uint32_t mv);   // batería LiPo (curva de bateria.h, BAT_CURVA_LITIO): 4200 mV = 100 %, 3270 mV = 0 %
void texto_tamano(uint64_t bytes, char *out, size_t n);   // "512 MB", "29,7 GB" · "29.7 GB"

// --- 9. Dados y moneda ---------------------------------------------------------------------------------
bool azar_dado(uint32_t caras, uint32_t *r);   // 1..caras
bool azar_moneda(bool *cara);

// --- Solo en el T-Deck (utilidades_esp.cpp) ---------------------------------------------------------------
// Altavoz: I2S por DMA (MAX98357A). Usa unos 2 KB de RAM interna solo mientras suena y los suelta
// al callar (excepción de la regla de memoria). No espera: sonido_loop() lo alimenta.
struct Tono {
    uint16_t hz;   // 0 = silencio
    uint16_t ms;
};
bool sonido_tocar(const Tono *tonos, uint8_t n, uint8_t veces);   // false si el altavoz no responde
void sonido_parar();
bool sonido_sonando();
bool sonido_instalado();   // el I2S (y su memoria DMA) sigue reservado
void sonido_loop();        // en cada vuelta de ui_loop
// Batería por el ADC, con el cerrojo del TRNG (cripto_adc_tomar/soltar: nunca a la vez).
bool bateria_leer_mv(uint32_t *mv);
