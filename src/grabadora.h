// grabadora.h — Lo que se calcula en la Grabadora de voz: límites de tiempo y de espacio,
// la cabecera .wav, la mezcla del micrófono, el volumen, el anillo que pasa el sonido de una tarea a otra y los
// nombres por defecto. Sin Arduino: se prueba en la Raspberry Pi (pruebas/prueba_grabadora.sh).
// Lo del aparato (micrófono ES7210 y altavoz) está en audio_esp.cpp; las pantallas, en ui_grabadora.cpp.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <atomic>

#define GRAB_HZ          16000u                       // 16 kHz, mono, 16 bits (no hace falta gran calidad)
#define GRAB_BYTES_S     (GRAB_HZ * 2u)               // 32 000 bytes por segundo
#define GRAB_MAX_S       7200u                        // 2 horas por grabación (desde la V8; antes, 2 minutos)
#define GRAB_MAX_BYTES   (GRAB_MAX_S * GRAB_BYTES_S)  // 230 400 000 bytes
#define COPIA_MAX_S      120u                         // la copia para oír enseguida: solo las de hasta 2 minutos
#define COPIA_MAX_BYTES  (COPIA_MAX_S * GRAB_BYTES_S) // 3 840 000 bytes (las más largas se oyen leyendo la microSD)
#define GRAB_MIN_S       10u                          // si caben menos segundos, no empieza
#define GRAB_MARGEN_SD   (4ull * 1024 * 1024)         // lo que se deja libre en la microSD (base de datos, copias…)
#define GRAB_WAV_CAB     44u
#define GRAB_VOL_MAX     10u
#define GRAB_VOL_DEF     6u
#define GRAB_SENS_N      3u                           // sensibilidad del micrófono: baja, media, alta
#define GRAB_SENS_DEF    1u

// Segundos que caben en la microSD con 'libres' bytes libres (sin pasar de GRAB_MAX_S; 0 si no llega a nada).
uint32_t grab_segundos_posibles(uint64_t libres);
// Duración en milisegundos de 'bytes' bytes de audio.
inline uint32_t grab_ms(uint64_t bytes) { return (uint32_t)(bytes * 1000u / GRAB_BYTES_S); }
// "m:ss" (o "h:mm:ss" desde una hora: no debería pasar).
void grab_tiempo(uint32_t ms, char *out, size_t n);
// Cabecera .wav (RIFF, PCM 16 bits, mono, 16 kHz) para 'n_bytes' bytes de audio.
void grab_cabecera_wav(uint8_t out[GRAB_WAV_CAB], uint32_t n_bytes);
// Nombre por defecto: «Grabación 7 dic 18:30» con la hora local, o «Grabación N» sin hora fiable.
// 'dia' = 1..31, 'mes' = 1..12; dia = 0: sin hora.
void grab_nombre(char *out, size_t n, uint8_t dia, uint8_t mes, uint8_t hora, uint8_t min, uint32_t numero);

// Ganancia del ES7210 para cada sensibilidad (los valores de su driver: 0 = 0 dB … 14 = 37,5 dB) y su texto.
uint8_t grab_ganancia(uint8_t sens);
const char *grab_sens_texto(uint8_t sens);

// Pareja de micrófonos (v0.7.10). El ES7210 tiene 4 entradas: los micrófonos 1 y 2 salen por su SDOUT1 y los 3 y 4
// por su SDOUT2, y en el esquema del T-Deck las dos salidas van (con 1 kΩ cada una) al mismo pin del ESP32 (GPIO
// 14). Hasta la v0.7.9 hablaban las dos a la vez: si las dos resistencias están puestas, se pisan y salen bits
// mal (ruido). Ahora habla solo una pareja (la otra salida queda en alta impedancia). Por defecto la 1-2; si no
// llega nada (0,3 s de ceros exactos), se cambia sola a la 3-4. «Los 4» es lo de antes (solo para Diagnóstico).
enum MicRuta : uint8_t { MIC_RUTA_12 = 0, MIC_RUTA_34 = 1, MIC_RUTA_LOS4 = 2, MIC_RUTA_N = 3 };
const char *grab_ruta_texto(uint8_t ruta);   // "1-2", "3-4" o "los 4"

// --- Zumbido: filtro de muesca (v0.7.11; el usuario, 2026-12-12: «quitar el zumbido si se puede») -------------------
// Un tono fijo (el «zumbido agudo» que se oía de fondo) se quita con un filtro de muesca: anula esa frecuencia y deja
// pasar lo demás. Ancho: la décima parte de la frecuencia (50 Hz como poco), así un tono medido con 1-2 Hz de error
// se quita igual y la voz casi no lo nota. Hasta ZUM_MAX tonos; los mide Diagnóstico («Micrófono: zumbido…») y se
// guardan en la NVS (ajustes.h). Con enteros (coeficientes en Q30), como el filtro de 80 Hz.
#define ZUM_MAX       2u
#define ZUM_HZ_MIN    150u     // por debajo ya los quita el filtro de 80 Hz (y ahí está la voz grave)
#define ZUM_HZ_MAX    7900u    // (16 kHz: lo más agudo que se graba son 8000 Hz)
struct Muesca {
    int32_t b0 = 0, b1 = 0, a2 = 0;           // Q30 (b2 = b0 y a1 = b1: muesca de RBJ)
    int32_t x1 = 0, x2 = 0, y1 = 0, y2 = 0;   // entradas y salidas anteriores, en Q8
    bool activa = false;
};
void muesca_preparar(Muesca *m, float hz);    // fuera de ZUM_HZ_MIN..ZUM_HZ_MAX (o 0): sin filtro
int32_t muesca_paso(Muesca *m, int32_t x);    // x e y en Q8

// --- Micrófono: estéreo del I2S → mono ---------------------------------------------------------------------------
// Los dos canales de la pareja de micrófonos se suman (con tope) y pasan por un filtro paso alto de 80 Hz
// (Butterworth de 2.º orden, v0.7.10; antes uno muy suave de ~10 Hz): quita la continua, el zumbido grave y los
// golpes al tocar el aparato sin tocar la voz (a 150 Hz, −0,3 dB). Después, los filtros de muesca del zumbido (si
// los hay, v0.7.11). Con enteros: da lo mismo en la Pi y en el T-Deck. 'pico' recibe el mayor valor absoluto (para
// la barra de nivel).
struct FiltroDc {
    int32_t x1 = 0, x2 = 0;   // entradas anteriores (suma de los dos canales)
    int32_t y1 = 0, y2 = 0;   // salidas anteriores, en Q8
    Muesca zum[ZUM_MAX];      // (v0.7.11) sin preparar: no hacen nada
};
// Prepara las muescas de 'f' con las frecuencias de 'hz' (0 = ninguna). Se llama antes de grabar.
void grab_filtro_zumbido(FiltroDc *f, const uint16_t hz[ZUM_MAX]);
size_t grab_mezclar(const int16_t *estereo, size_t tramas, int16_t *mono, FiltroDc *f, uint16_t *pico);

// --- Zumbido: ¿hay un tono fijo en el silencio? (v0.7.11) ---------------------------------------------------------
// Espectro medio (método de Welch): trozos de ZUM_N muestras con ventana de Hann, solapados a la mitad; con 16 kHz,
// 7,8 Hz entre una frecuencia y la siguiente. Un tono fijo cuenta si sobresale del ruido de su alrededor (la mediana
// de ±24 frecuencias, sin las 3 de cada lado) en las DOS mitades de lo grabado: así una voz o un golpe (cambian) no
// cuentan. La frecuencia se afina entre dos casillas (parábola). En la PSRAM: zum_trabajo_bytes().
#define ZUM_N         2048u
#define ZUM_BINS      (ZUM_N / 2u + 1u)
#define ZUM_UMBRAL_DB 12.0f    // lo que tiene que sobresalir un tono para quitarlo
struct ZumTono {
    float hz;    // frecuencia
    float db;    // lo que sobresale del ruido de alrededor (lo menos de las dos mitades)
};
size_t zum_trabajo_bytes();
// Espectro en dB de 'n' muestras (al menos ZUM_N) en 'db' (ZUM_BINS valores). false si n < ZUM_N o no hay trabajo.
bool zum_espectro(const int16_t *x, size_t n, float *db, void *trabajo);
// Lo que sobresale la casilla 'k' de 'db' del ruido de su alrededor (dB).
float zum_sobresale(const float *db, uint32_t k);
// Los picos de las dos mitades ('db_a', 'db_b') que sobresalen al menos 'min_db' en las dos, del que más al que menos
// (hasta 'max'). Entre ZUM_HZ_MIN y ZUM_HZ_MAX. Devuelve cuántos.
size_t zum_buscar(const float *db_a, const float *db_b, float min_db, ZumTono *out, size_t max);
// Lo que sobresale en 'db' la frecuencia 'hz' (la mejor de sus casillas vecinas): para ver si la muesca la quita.
float zum_sobresale_hz(const float *db, float hz);

// --- Nivel de la voz para escucharla en el T-Deck (v0.7.10) ------------------------------------------------------
// Al grabar se mira el pico de cada trozo de ~16 ms (sin los primeros 0,3 s, cuando el micrófono arranca) y se
// guarda el nivel que solo superan el 2 % de los trozos (los golpes sueltos no cuentan). Al escuchar en el T-Deck,
// la grabación se sube hasta que ese nivel quede a la mitad del tope (−6 dB) y luego se aplica el volumen: así una
// grabación floja se oye bien sin poner el volumen al máximo. Nunca se baja, como mucho se multiplica por 4
// (+12 dB). El archivo no cambia: el .wav de la web es el sonido tal cual.
#define NIVEL_BINS        64u
#define NIVEL_SALTAR      19u        // trozos del principio que no cuentan (19 × 16 ms ≈ 0,3 s)
struct MedidorNivel {
    uint32_t bins[NIVEL_BINS];       // cuántos trozos tienen su pico en cada franja (de 1,5 dB)
    uint32_t trozos;                 // trozos vistos (también los del principio)
};
void nivel_empezar(MedidorNivel *m);
void nivel_trozo(MedidorNivel *m, uint16_t pico);
uint16_t nivel_resultado(const MedidorNivel *m);   // 0 si no hay datos
uint16_t grab_ganancia_escucha(uint16_t nivel);    // en Q8: 256 (tal cual) .. 1024 (×4); nivel 0 = 256

// --- Altavoz: mono → estéreo con volumen -------------------------------------------------------------------------
// Volumen 0..GRAB_VOL_MAX (0 = silencio; GRAB_VOL_MAX = el doble de fuerte, con tope). 'ganancia' (Q8) es la de
// grab_ganancia_escucha (256 = tal cual).
uint16_t grab_factor_volumen(uint8_t vol);   // en Q8 (256 = tal cual)
void grab_a_estereo(const int16_t *mono, size_t n, uint8_t vol, int16_t *estereo, uint16_t ganancia = 256);

// --- Copia descifrada en la PSRAM para escuchar (v0.7.10) -------------------
// La tarea de fondo descifra la grabación bloque a bloque en la PSRAM MIENTRAS suena (unas 5 veces más deprisa de
// lo que suena): empieza enseguida y, al terminar, la tiene entera (la pausa y ±10 s van al momento y la microSD ya
// no se toca). Siempre descifra primero el bloque por el que va el sonido y los siguientes; después, los de antes.
// Cada bloque hecho se marca en 'hechos' (después de escribirlo). Al terminar de escuchar, al salir, al bloquear o
// al borrar, la copia se pone a cero y se suelta. Solo grabaciones de hasta 2 min (COPIA_MAX_BYTES): las más largas
// se oyen descifrando por trozos de la microSD, con mucho margen por adelantado. Así esta tabla (en la RAM interna)
// no depende de lo larga que pueda ser una grabación.
#define COPIA_BLOQUE      8192u                                 // = FLUJO_BLOQUE (flujo.h)
#define COPIA_MAX_BLOQUES (COPIA_MAX_BYTES / COPIA_BLOQUE + 2u)   // 470: el último (a medias) y uno de margen
struct CopiaAudio {
    uint8_t *datos = nullptr;                                  // PSRAM: 'n' bytes de audio (mono, 16 kHz)
    uint32_t n = 0;                                            // bytes de audio
    uint32_t bloques = 0;                                      // bloques de COPIA_BLOQUE (el último, a medias)
    std::atomic<uint32_t> hechos[(COPIA_MAX_BLOQUES + 31u) / 32u];   // un bit por bloque ya descifrado
    std::atomic<uint32_t> leyendo{0};                          // byte por el que va el altavoz
};
bool copia_preparar(CopiaAudio *c, uint8_t *datos, uint32_t n);   // false si n es 0 o no cabe en COPIA_MAX_BLOQUES
bool copia_hecho(const CopiaAudio *c, uint32_t bloque);
void copia_marcar(CopiaAudio *c, uint32_t bloque);
// Bytes seguidos ya descifrados desde 'pos' (sin pasar de 'max'); 0 si el bloque de 'pos' aún no está.
uint32_t copia_disponible(const CopiaAudio *c, uint32_t pos, uint32_t max);
// El siguiente bloque que hay que descifrar: el de 'leyendo' o el primero sin hacer a partir de él (dando la
// vuelta al llegar al final). c->bloques si ya están todos.
uint32_t copia_siguiente(const CopiaAudio *c);
bool copia_completa(const CopiaAudio *c);
// Bytes que ocupa el bloque 'i' (el último puede ir a medias o vacío).
uint32_t copia_tam_bloque(const CopiaAudio *c, uint32_t i);

// --- Anillo de una tarea a otra (un solo productor y un solo consumidor) -----------------------------------------
// Los contadores crecen sin parar; la capacidad es potencia de 2 (así la vuelta de los 32 bits cuadra).
struct Anillo {
    uint8_t *buf = nullptr;
    uint32_t cap = 0;
    std::atomic<uint32_t> metidos{0}, sacados{0};
};
bool anillo_preparar(Anillo *a, uint8_t *buf, uint32_t cap);   // false si 'cap' no es potencia de 2
uint32_t anillo_lleno(const Anillo *a);
uint32_t anillo_libre(const Anillo *a);
uint32_t anillo_meter(Anillo *a, const void *d, uint32_t n);   // mete lo que quepa; devuelve cuánto
uint32_t anillo_sacar(Anillo *a, void *d, uint32_t n);         // saca lo que haya (hasta n)

// --- Lector .wav por trozos (grabadora_wav.cpp; la web de Transferir y las pruebas) ----------------------------
// Abre una grabación cifrada (flujo.h, CONT_GRABACION) para enviarla como .wav: primero la cabecera de 44 bytes y
// luego el audio descifrado bloque a bloque (nunca entero en la RAM y nunca en claro en la tarjeta). Si un bloque
// no descifra, se para con error (7.3: abortar y descartar). nullptr si no se puede abrir o no está completa.
struct LectorWav;
LectorWav *wav_abrir(const char *ruta, const uint8_t dek[32], uint32_t *bytes_audio);
// Siguiente trozo: '*datos' apunta dentro del lector (vale hasta la siguiente llamada). 0 = se acabó (o, con
// '*error', que falló).
size_t wav_trozo(LectorWav *l, const uint8_t **datos, bool *error);
void wav_cerrar(LectorWav *l);   // borra de la RAM la subclave y lo descifrado (nullptr: nada)

// --- Llenar la copia de la PSRAM (grabadora_wav.cpp; la tarea de fondo al escuchar y las pruebas) -------------
// Abre una grabación cifrada (completa) para descifrarla en una CopiaAudio de 'bytes_audio' bytes. Se puede dejar
// abierta entre un trabajo y otro de la tarea de fondo (cede el turno cuando hay que guardar la base de datos).
// nullptr si no se puede abrir o no está completa.
struct LlenadoCopia;
struct Flujo;   // (flujo.h)
LlenadoCopia *llenado_abrir(const char *ruta, const uint8_t dek[32], uint32_t *bytes_audio,
                           const Flujo *memo = nullptr);   // memo: flujo_abrir_memo
// Descifra en la copia el bloque que toca (copia_siguiente) y lo marca como hecho. 1 = uno más; 0 = ya estaba
// entera; -1 = no descifra o falla la tarjeta (7.3: se aborta; ese bloque no se marca y queda a cero).
int llenado_paso(LlenadoCopia *l, CopiaAudio *c);
void llenado_cerrar(LlenadoCopia *l);   // borra la subclave (nullptr: nada)

// Audio de prueba (las pruebas automáticas nunca graban de verdad): la muestra número 'i' de una señal falsa
// conocida, para comprobar después byte a byte lo que se descifra.
int16_t grab_muestra_falsa(uint32_t i, uint32_t semilla);
