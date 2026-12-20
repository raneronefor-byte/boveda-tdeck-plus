// autoprueba_sb.cpp — Pruebas de «Utilidades sin bloqueo» (V7) sin pantallas ni aparato: también en la Raspberry Pi
// (pruebas/prueba_sin_bloqueo.sh). Qué se puede abrir con la bóveda cerrada por detrás, cuándo se cierra así, a
// dónde se va y se vuelve, la opción guardada en la bóveda (JSON) y el historial de la calculadora en memoria.
// Solo datos FALSOS; nada se guarda en la tarjeta.
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "autoprueba.h"
#include "basedatos.h"
#include "memoria.h"
#include "sin_bloqueo.h"
#include "textos.h"

namespace {

__attribute__((format(printf, 3, 4))) bool mal(char *d, size_t n, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(d, n, fmt, ap);
    va_end(ap);
    return false;
}

// 1. Sin contraseña: las 11 utilidades que no necesitan lo guardado; nada más.
bool t_libres(char *d, size_t n)
{
    const PantallaId SI[] = {P_UTILIDADES, P_UT_CALC, P_UT_CAL, P_UT_GPS, P_UT_GEN, P_UT_CRONO,
                             P_UT_SOL, P_UT_EQUIPO, P_UT_LINTERNA, P_UT_AZAR, P_UT_TR};
    const PantallaId NO[] = {P_UT_DIA, P_UT_LUGAR, P_UT_TOTP, P_UT_TOTP_ED, P_UT_GRAB, P_UT_GRAB_VER, P_INICIO,
                             P_NOTAS, P_CLAVES, P_NOTA, P_CUENTA, P_WEB, P_AJUSTES, P_AJ_SEGURIDAD, P_USB, P_TR_WEB,
                             P_TR_ARCH, P_TR_VER, P_DIAG, P_DIAG_TODO, P_CAMBIO, P_HISTORIAL, P_AJ_USB};
    for (PantallaId id : SI)
        if (!sb_pantalla_libre(id) || !sb_es_utilidad(id)) return mal(d, n, TXT(SB_P_DEBERIA_LIBRE), (int)id);
    for (PantallaId id : NO)
        if (sb_pantalla_libre(id)) return mal(d, n, TXT(SB_P_NO_DEBERIA_LIBRE), (int)id);
    int libres = 0;
    for (int i = 0; i < P_N; i++) libres += sb_pantalla_libre((PantallaId)i) ? 1 : 0;
    if (libres != (int)(sizeof(SI) / sizeof(SI[0]))) return mal(d, n, TXT(SB_P_CUANTAS_LIBRES), libres);
    snprintf(d, n, TXT(SB_P_LIBRES_BIEN), libres);
    return true;
}

// 2. Solo el bloqueo automático, con la opción encendida y estando en Utilidades, cierra por detrás.
bool t_cuando(char *d, size_t n)
{
    if (!sb_cerrar_por_detras(true, true, P_UT_GEN) || !sb_cerrar_por_detras(true, true, P_UT_TOTP) ||
        !sb_cerrar_por_detras(true, true, P_UTILIDADES))
        return mal(d, n, "%s", TXT(SB_P_NO_CIERRA_DETRAS));
    if (sb_cerrar_por_detras(false, true, P_UT_GEN))   // a mano (o por fallos): siempre del todo
        return mal(d, n, "%s", TXT(SB_P_A_MANO_DETRAS));
    if (sb_cerrar_por_detras(true, false, P_UT_GEN))   // con la opción apagada, como siempre
        return mal(d, n, "%s", TXT(SB_P_APAGADA_DETRAS));
    const PantallaId FUERA[] = {P_INICIO, P_NOTAS, P_CUENTA, P_AJUSTES, P_USB, P_TR_WEB, P_DIAG_TODO};
    for (PantallaId id : FUERA)
        if (sb_cerrar_por_detras(true, true, id)) return mal(d, n, TXT(SB_P_FUERA_DETRAS), (int)id);
    snprintf(d, n, "%s", TXT(SB_P_CUANDO_BIEN));
    return true;
}

// 3. A dónde se va al cerrarse y a dónde se vuelve tras la contraseña.
bool t_destinos(char *d, size_t n)
{
    struct Caso { PantallaId en, va; };
    const Caso CIERRA[] = {{P_UT_GEN, P_UT_GEN}, {P_UT_TR, P_UT_TR}, {P_UT_CALC, P_UT_CALC},
                           {P_UT_DIA, P_UT_CAL}, {P_UT_LUGAR, P_UT_GPS}, {P_UT_TOTP, P_UTILIDADES},
                           {P_UT_TOTP_ED, P_UTILIDADES}, {P_UT_GRAB, P_UTILIDADES}, {P_UT_GRAB_VER, P_UTILIDADES}};
    for (const Caso &c : CIERRA)
        if (sb_destino_al_cerrar(c.en) != c.va || !sb_pantalla_libre(sb_destino_al_cerrar(c.en)))
            return mal(d, n, TXT(SB_P_DESTINO_MAL), (int)c.en, (int)sb_destino_al_cerrar(c.en));
    const Caso VUELVE[] = {{P_UT_DIA, P_UT_CAL}, {P_UT_LUGAR, P_UT_GPS}, {P_UT_TOTP_ED, P_UT_TOTP},
                           {P_UT_GRAB_VER, P_UT_GRAB}, {P_UT_TOTP, P_UT_TOTP}, {P_UT_GRAB, P_UT_GRAB},
                           {P_INICIO, P_INICIO}, {P_NOTAS, P_NOTAS}, {P_UT_GEN, P_UT_GEN}};
    for (const Caso &c : VUELVE)
        if (sb_volver_tras_clave(c.en) != c.va) return mal(d, n, TXT(SB_P_VOLVER_MAL), (int)c.en, (int)sb_volver_tras_clave(c.en));
    snprintf(d, n, "%s", TXT(SB_P_DESTINOS_BIEN));
    return true;
}

// 4. La opción va en la bóveda cifrada ("ul" en "aj"): se guarda y se lee igual; sin ella (bóvedas de antes),
//    apagada; y apagada no deja nada en el JSON (un firmware anterior la ignora).
bool t_opcion(char *d, size_t n)
{
    BaseDatos a, b;
    for (int v = 0; v < 2; v++) {
        a.vaciar();
        a.util_libre = (uint8_t)v;
        size_t len = 0;
        char *j = bd_a_json(a, &len);
        if (!j) return mal(d, n, "%s", TXT(SB_P_SIN_MEMORIA));
        bool lleva = strstr(j, "\"ul\"") != nullptr;
        ResultadoBd r = bd_desde_json(b, j, len);
        mem_liberar(j);
        if (r != BD_OK || b.util_libre != v) return mal(d, n, TXT(SB_P_OPCION_NO_VUELVE), v);
        if (lleva != (v == 1)) return mal(d, n, "%s", TXT(SB_P_OPCION_JSON_MAL));
    }
    static const char VIEJA[] = "{\"v\":7,\"notas\":[],\"aj\":{\"wp\":0}}";
    b.util_libre = 1;
    if (bd_desde_json(b, VIEJA, sizeof(VIEJA) - 1) != BD_OK || b.util_libre != 0)
        return mal(d, n, "%s", TXT(SB_P_OPCION_VIEJA_MAL));
    b.vaciar();
    if (b.util_libre != 0) return mal(d, n, "%s", TXT(SB_P_OPCION_VACIAR_MAL));
    snprintf(d, n, "%s", TXT(SB_P_OPCION_BIEN));
    return true;
}

// 5. El historial de la calculadora en memoria: el mismo límite que el guardado (las más viejas salen).
bool t_calc_memoria(char *d, size_t n)
{
    VectorSeguro<OperacionCalc> v;
    char e[16], r[16];
    for (int i = 0; i < BD_MAX_CALC + 5; i++) {
        snprintf(e, sizeof(e), "%d+1", i);
        snprintf(r, sizeof(r), "%d", i + 1);
        if (!bd_anadir_calc_en(v, e, r)) return mal(d, n, "%s", TXT(SB_P_SIN_MEMORIA));
    }
    if (v.size() != BD_MAX_CALC || strcmp(v.front().expr.c(), "5+1") || strcmp(v.back().res.c(), "105"))
        return mal(d, n, TXT(SB_P_CALC_LIMITE_MAL), (unsigned)v.size());
    if (bd_anadir_calc_en(v, "", "1") || bd_anadir_calc_en(v, "1+1", "")) return mal(d, n, "%s", TXT(SB_P_CALC_VACIA_MAL));
    VectorSeguro<OperacionCalc>().swap(v);
    snprintf(d, n, TXT(SB_P_CALC_BIEN), (unsigned)BD_MAX_CALC);
    return true;
}

}  // namespace

const Prueba PRUEBAS_SB[] = {
    {TX_SB_P_LIBRES, 0, t_libres},
    {TX_SB_P_CUANDO, 0, t_cuando},
    {TX_SB_P_DESTINOS, 0, t_destinos},
    {TX_SB_P_OPCION, 0, t_opcion},
    {TX_SB_P_CALC_MEMORIA, 0, t_calc_memoria},
};
const size_t N_PRUEBAS_SB = sizeof(PRUEBAS_SB) / sizeof(PRUEBAS_SB[0]);
