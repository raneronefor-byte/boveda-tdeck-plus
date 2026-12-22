// bateria.h — Indicador de batería.
//
// Hardware (esquema de LilyGO): IO4 (ADC1, canal 3) con un divisor de 100 k + 100 k al 1 % y 10 nF. El divisor
// cuelga de la línea que alimenta el aparato: con batería, la batería menos dos interruptores; con el cable, el USB
// menos un diodo (≈ 4,4–4,5 V en la lectura). El cargador (TP4065B) solo avisa con su luz azul: el chip no puede saber
// si carga, pero sí si hay cable (por la tensión).
//
// La parte de cálculo (bateria.cpp) no depende de Arduino: se prueba en la Pi (pruebas/prueba_utilidades.sh). La del
// aparato (bateria_esp.cpp): el ADC con la calibración de fábrica (solo se lee), la NVS y los archivos de la
// calibración por descarga.
#pragma once
#include <stddef.h>
#include <stdint.h>

#define BAT_PUNTOS        21       // la curva: 100 %, 95 %, … 0 %
#define BAT_FACTOR_DEF    10500    // ×10000: el ×2 del divisor marca de menos (~5 %; ver bateria.cpp)
#define BAT_FACTOR_MIN    9500
#define BAT_FACTOR_MAX    11500
#define BAT_CABLE_ENTRA   4300     // mV crudos (×2, sin factor): con más, hay cable
#define BAT_CABLE_SALE    4250     //   y con menos, ya no (histéresis)
#define BAT_LLENA_MV      4200     // la batería recién cargada (lo fija el cargador, ±1 %)
#define BAT_CAL_MARGEN    5        // minutos: el 0 % de la curva calibrada, antes de apagarse
#define BAT_CAL_MIN_MIN   60       // una descarga de menos minutos no vale para calibrar
#define BAT_CAL_MAX_MIN   2880     // 48 h: más no cabe en la memoria de la cuenta

enum BatMostrar : uint8_t { BAT_VER_PCT = 0, BAT_VER_V = 1, BAT_VER_AMBOS = 2 };

// Lo guardado en la NVS (namespace boveda, clave "bat"; no es sensible).
struct BatConfig {
    uint8_t version;       // BAT_CONFIG_VERSION
    uint8_t mostrar;       // BatMostrar
    uint16_t factor;       // ×10000: corrige la lectura (BAT_FACTOR_DEF sin ajustar)
    uint8_t ajustado;      // 1 = con «Batería llena ahora»
    uint8_t curva_ok;      // 1 = la curva es la de esta batería (calibración por descarga)
    uint8_t calibrando;    // 1 = hay una descarga en marcha (o se cortó y falta calcularla)
    uint8_t reservado;
    uint16_t cal_num;      // número del archivo bateria_v…_NNN.txt de la descarga
    uint16_t cal_minutos;  // lo que duró la última descarga calibrada
    uint16_t curva[BAT_PUNTOS];   // mV crudos (×2, sin factor) del 100 % al 0 %, de 5 en 5
};
#define BAT_CONFIG_VERSION 1

// Estado del indicador (en la PSRAM: en la RAM interna fija solo queda un puntero).
struct BatEstado {
    BatConfig cfg;
    bool leido;            // hay una medida válida (sin cable)
    bool cable;
    bool carga_antes;      // la lectura anterior fue con carga (Wi-Fi, grabar, altavoz)
    bool caida_sabida;
    float crudo_f;         // mV crudos (×2, sin factor) filtrados; con carga, compensados
    float reposo;          // el último en reposo antes de la carga
    float caida;           // lo que baja la tensión con la carga que hay ahora
    uint32_t t_carga;      // cuando empezó o acabó la carga
    uint32_t t_cable;      // cuando cambió el cable (0: nunca)
    uint32_t t_leido;      // cuando empezó la medida (el primer minuto puede subir y bajar)
    int16_t pct;           // el mostrado; -1 sin medida
    uint16_t mv;           // el mostrado (corregido); 0 sin medida
    uint16_t ultimo_crudo; // la última lectura tal cual (para Diagnóstico)
};

// --- Cálculos (bateria.cpp, sin Arduino) -----------------------------------------------------------------------
// La curva por defecto: una batería de litio con poca carga, del 100 % al 0 % (mV de verdad, ya corregidos).
extern const uint16_t BAT_CURVA_LITIO[BAT_PUNTOS];
// mV → % con una curva de BAT_PUNTOS puntos que bajan (interpola entre puntos; fuera, 100 o 0).
int bat_pct_curva(uint32_t mv, const uint16_t curva[BAT_PUNTOS]);
// La media de las lecturas del medio (quita la cuarta parte más baja y la más alta). Ordena 'v'.
uint32_t bat_media_recortada(uint16_t *v, size_t n);
// Pone el estado como al arrancar (con 'cfg').
void bat_reiniciar(BatEstado &e, const BatConfig &cfg);
// Una lectura nueva: 'crudo' = mV ×2 sin factor; 'carga' = Wi-Fi, grabar o altavoz encendidos; 'ahora' en ms.
void bat_nueva_lectura(BatEstado &e, uint32_t crudo, bool carga, uint32_t ahora);
// mV corregidos con el factor.
uint32_t bat_corregir(const BatConfig &c, uint32_t crudo);
// El texto del indicador (icono incluido): «[icono] 87 %», «[icono] 3,92 V», los dos, o «[rayo] con cable».
// 'ver' = el ajuste. Con 'sin_icono', sin el icono. "" sin medida todavía.
void bat_texto(const BatEstado &e, char *out, size_t n, bool sin_icono = false);
// El icono de la batería según el porcentaje (LV_SYMBOL_BATTERY_*), o el rayo con cable.
const char *bat_icono(const BatEstado &e);
// La curva de una descarga: mv[i] = mV crudos del minuto i (0 = sin lectura), 'n' minutos hasta que se apagó. El 0 %
// queda BAT_CAL_MARGEN minutos antes del final. false si no vale (corta, rara o sin bajar). 'trabajo': sitio para
// 2 × n valores (en el T-Deck, en la PSRAM).
bool bat_calcular_curva(const uint16_t *mv, size_t n, uint16_t curva[BAT_PUNTOS], uint16_t *trabajo);
// El factor para «Batería llena ahora» con la lectura cruda en reposo. false si se sale de lo razonable.
bool bat_factor_llena(uint32_t crudo, uint16_t *factor);
// Lee una línea «minuto;mV» del archivo de la calibración. false si no es una de esas líneas.
bool bat_leer_linea(const char *linea, uint32_t *minuto, uint32_t *mv);

// --- En el T-Deck (bateria_esp.cpp) ------------------------------------------------------------------------------
void bateria_iniciar();            // lee la NVS y prepara la calibración de fábrica del ADC
void bateria_tick();               // cada vuelta de la pantalla: mide cada 5 s y lleva la calibración
const BatEstado *bateria_estado(); // nullptr si no hay memoria
bool bateria_set_mostrar(uint8_t m);
// Lectura de ahora (64 muestras), cruda (×2, sin factor). false si no se puede o no tiene sentido.
bool bateria_leer_crudo(uint32_t *crudo);
// Qué calibración de fábrica tiene el chip: 0 ninguna (por defecto), 1 Vref, 2 dos puntos, 3 dos puntos + curva.
uint8_t bateria_tipo_calibracion();
// «Batería llena ahora»: con la medida filtrada (al menos 30 s sin cable ni carga), ajusta el factor para que marque
// BAT_LLENA_MV. Devuelve BAT_LLENA_* y, si vale, el factor nuevo.
enum : int {
    BAT_LLENA_OK = 0,
    BAT_LLENA_CABLE = 1,         // con el cable no se puede medir la batería
    BAT_LLENA_ESPERA = 2,        // todavía no lleva 30 s midiendo sin cable
    BAT_LLENA_RARA = 3,          // se sale de lo razonable (±5 % / +15 %)
    BAT_LLENA_NVS = 4,           // no se pudo guardar
    BAT_LLENA_SIN_LECTURA = 5,
};
int bateria_llena_ahora(uint16_t *factor);
bool bateria_quitar_ajuste();
// Calibración por descarga.
bool bateria_cal_empezar(char *ruta, size_t n);   // false con cable o sin tarjeta
void bateria_cal_cancelar();
bool bateria_cal_en_marcha();
uint32_t bateria_cal_minutos();                    // los de la descarga en marcha
bool bateria_quitar_curva();
// Si al arrancar había una descarga a medias (el T-Deck se apagó solo), la calcula. Devuelve 1 si guardó una curva
// nueva, -1 si no valía (y la deja como estaba), 0 si no había nada que hacer.
int bateria_cal_terminar();
