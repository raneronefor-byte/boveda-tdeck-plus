// version.h — Versión del firmware de la Bóveda.
#pragma once

#define BOVEDA_VERSION "0.7.15"
// La fecha de esta versión (año, mes y día): el calendario la enseña si no se sabe la hora. Fija, y no la de
// compilación (__DATE__): así el mismo código da siempre el mismo .bin y la misma huella.
#define BOVEDA_FECHA_A 2026
#define BOVEDA_FECHA_M 12
#define BOVEDA_FECHA_D 19
#define BOVEDA_FASE    7   // la fase del plan: en los textos, «Fase %d» · «Phase %d»
