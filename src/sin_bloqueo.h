// sin_bloqueo.h — «Utilidades sin bloqueo» (V7): las reglas, sin pantallas ni aparato (también se prueban en la Pi,
// pruebas/prueba_sin_bloqueo.sh).
// Tres estados: abierta, cerrada por detrás y bloqueada. Con la opción encendida, si el bloqueo automático salta
// estando en Utilidades, la bóveda se cierra por detrás: la DEK y los datos salen de la RAM, pero se sigue en
// Utilidades sin contraseña. Lo que necesite datos guardados (y salir de Utilidades) pide la contraseña.
#pragma once
#include "ui_interno.h"

// ¿Es de Utilidades (con datos guardados o sin ellos)? Solo estando en una se cierra «por detrás».
bool sb_es_utilidad(PantallaId id);
// ¿Se puede ver con la bóveda cerrada por detrás (sin contraseña)?
bool sb_pantalla_libre(PantallaId id);
// ¿El bloqueo pedido se hace por detrás? Solo el automático (por tiempo), con la opción encendida y en Utilidades.
bool sb_cerrar_por_detras(bool por_tiempo, bool opcion, PantallaId actual);
// A dónde se va al cerrarse por detrás estando en 'actual': la misma si se puede ver sin contraseña; si tiene datos,
// la utilidad sin datos de la que sale (el calendario, el GPS) o la lista de Utilidades.
PantallaId sb_destino_al_cerrar(PantallaId actual);
// Se quería abrir 'id' con la bóveda cerrada: a dónde se vuelve tras escribir la contraseña (los editores, a su
// lista: se abren con lo que haya en la bóveda, que se lee después de entrar).
PantallaId sb_volver_tras_clave(PantallaId id);
