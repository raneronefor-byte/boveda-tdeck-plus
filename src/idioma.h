// idioma.h — El idioma de la Bóveda: español o inglés. Los textos están en traducciones/textos.txt y se
// leen con TXT(NOMBRE) (textos.h). El idioma elegido se guarda en la NVS (ajustes.h, clave «idioma»).
// Aquí también lo que cambia de un idioma a otro además de las palabras: el orden de las fechas y la coma o el
// punto de los decimales. Sin Arduino: se compila igual en el T-Deck y en la Raspberry Pi.
#pragma once
#include <stddef.h>
#include "textos.h"

// Cambia el idioma de los textos (solo en la memoria: guardarlo es cosa de ajustes.h). Al cambiarlo con la
// Bóveda en marcha hay que rehacer las pantallas: las etiquetas ya creadas siguen con el texto de antes.
void idioma_poner(Idioma idioma);

// Nombres de los meses (mes: 1-12) y de los días de la semana (wday: 0 = domingo … 6 = sábado, como tm_wday).
// Fuera de rango: "?".
const char *idioma_mes(int mes);           // «diciembre» · «December»
const char *idioma_mes_corto(int mes);     // «dic» · «Dec»
const char *idioma_dia_semana(int wday);   // «lunes» · «Monday»
const char *idioma_dia_letra(int i);       // i: 0 = lunes … 6 = domingo (el calendario): «L» … «D» · «M» … «S»

// Una fecha en el orden de cada idioma (las horas, aparte: son iguales en los dos).
enum EstiloFecha : unsigned char {
    FECHA_CORTA,                  // «5 dic»                          · «Dec 5»
    FECHA_CORTA_ANYO,             // «5 dic 2026»                     · «Dec 5, 2026»
    FECHA_LARGA_ANYO,             // «5 de diciembre de 2026»         · «December 5, 2026»
    FECHA_MES_ANYO,               // «diciembre de 2026»              · «December 2026»
    FECHA_SEMANA,                 // «Sábado, 5 de diciembre»         · «Saturday, December 5»
    FECHA_SEMANA_ANYO,            // «sábado, 5 de diciembre de 2026» · «Saturday, December 5, 2026»
    FECHA_SEMANA_ANYO_SIN_COMA,   // «sábado 5 de diciembre de 2026»  · «Saturday, December 5, 2026»
};
// Escribe la fecha en b (con n bytes, siempre terminada) y devuelve b. wday solo hace falta en FECHA_SEMANA*.
const char *idioma_fecha(char *b, size_t n, EstiloFecha estilo, int anyo, int mes, int dia, int wday = 0);

// El separador de los decimales: ',' en español y '.' en inglés.
char idioma_coma_decimal();
// El separador de los miles: ' ' en español (como recomienda la RAE: «20 000») y ',' en inglés («20,000»).
char idioma_separador_miles();
