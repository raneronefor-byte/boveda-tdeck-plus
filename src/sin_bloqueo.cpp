// sin_bloqueo.cpp — «Utilidades sin bloqueo» (V7): las reglas (ver sin_bloqueo.h).
#include "sin_bloqueo.h"

bool sb_pantalla_libre(PantallaId id)
{
    switch (id) {
    case P_UTILIDADES:
    case P_UT_CALC:       // (el historial nuevo, solo en memoria)
    case P_UT_CAL:        // (sin las notas de los días)
    case P_UT_GPS:        // (sin los lugares)
    case P_UT_GEN:        // (generar y escribir por USB; guardar pide la contraseña)
    case P_UT_CRONO:
    case P_UT_SOL:
    case P_UT_EQUIPO:
    case P_UT_LINTERNA:
    case P_UT_AZAR:
    case P_UT_TR: return true;
    default: return false;
    }
}

bool sb_es_utilidad(PantallaId id)
{
    if (sb_pantalla_libre(id)) return true;
    switch (id) {
    case P_UT_DIA:
    case P_UT_LUGAR:
    case P_UT_TOTP:
    case P_UT_TOTP_ED:
    case P_UT_GRAB:
    case P_UT_GRAB_VER: return true;
    default: return false;
    }
}

bool sb_cerrar_por_detras(bool por_tiempo, bool opcion, PantallaId actual)
{
    return por_tiempo && opcion && sb_es_utilidad(actual);
}

PantallaId sb_destino_al_cerrar(PantallaId actual)
{
    if (sb_pantalla_libre(actual)) return actual;
    switch (actual) {
    case P_UT_DIA: return P_UT_CAL;
    case P_UT_LUGAR: return P_UT_GPS;
    default: return P_UTILIDADES;   // claves de dos pasos, grabaciones (y cualquier otra)
    }
}

PantallaId sb_volver_tras_clave(PantallaId id)
{
    switch (id) {
    case P_UT_DIA: return P_UT_CAL;
    case P_UT_LUGAR: return P_UT_GPS;
    case P_UT_TOTP_ED: return P_UT_TOTP;
    case P_UT_GRAB_VER: return P_UT_GRAB;
    default: return id;
    }
}
