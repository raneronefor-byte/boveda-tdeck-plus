// prueba_bd.cpp — Se ejecuta en la Raspberry Pi, NO en el T-Deck.
// Prueba la base de datos de la Fase 4 (src/basedatos.cpp y src/memoria.cpp) con el mismo
// código que el T-Deck: JSON (ArduinoJson 7.4.3 de lib/), orden alfabético en español,
// búsqueda sin tildes, agrupar contraseñas por web y guardar/leer cifrado (OpenSSL hace de
// mbedTLS; la "tarjeta" es una carpeta temporal). Solo datos falsos.
// Uso: ./pruebas/prueba_bd.sh
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <sys/random.h>
#include "../src/basedatos.h"
#include "../src/boveda.h"
#include "../src/crypto.h"
#include "../src/memoria.h"
#include "../src/storage_seguro.h"

// --- Lo que en el T-Deck ponen crypto_esp.cpp y storage.cpp -------------------------------
bool trng_llenar(void *buf, size_t n)
{
    uint8_t *p = (uint8_t *)buf;
    size_t hecho = 0;
    while (hecho < n) {
        ssize_t k = getrandom(p + hecho, n - hecho, 0);
        if (k <= 0) return false;
        hecho += (size_t)k;
    }
    return true;
}

uint32_t cripto_ms()
{
    timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint32_t)(ts.tv_sec * 1000 + ts.tv_nsec / 1000000);
}

void ss_bloquear() {}
void ss_desbloquear() {}

// ---------------------------------------------------------------------------------------------
static int g_fallos = 0, g_pruebas = 0;

static void comprobar(const char *nombre, bool ok)
{
    g_pruebas++;
    if (!ok) g_fallos++;
    printf("  %s %s\n", ok ? "OK  " : "MAL ", nombre);
}

static std::string clave(const char *s)
{
    char b[128];
    bd_clave_orden(s, b, sizeof(b));
    return b;
}

static std::string plegado(const char *s)
{
    char b[128];
    bd_plegar(s, b, sizeof(b));
    return b;
}

static std::string sitio(const char *s)
{
    char b[BD_SITIO_MAX];
    bd_sitio(s, b, sizeof(b));
    return b;
}

static void nota(BaseDatos &bd, const char *t, const char *x, uint8_t color = 0)
{
    Nota n;
    n.id = bd.nuevo_id();
    n.color = color;
    n.titulo.poner(t, BD_MAX_TITULO);
    n.texto.poner(x, BD_MAX_TEXTO);
    bd.notas.push_back(std::move(n));
}

static void entrada(BaseDatos &bd, const char *w, const char *u, const char *p, const char *n = "", const char *o = "")
{
    Entrada e;
    e.id = bd.nuevo_id();
    e.web.poner(w, BD_MAX_WEB);
    e.usuario.poner(u, BD_MAX_USUARIO);
    e.clave.poner(p, BD_MAX_CLAVE);
    e.nombre.poner(n, BD_MAX_NOMBRE);
    e.nota.poner(o, BD_MAX_NOTA_CLAVE);
    bd.entradas.push_back(std::move(e));
}

static void memoria_y_textos()
{
    printf("Memoria y textos\n");
    char *p = (char *)mem_reservar(10);
    bool ok = p && mem_tamano(p) == 10;
    if (p) memcpy(p, "123456789", 10);
    p = (char *)mem_redimensionar(p, 4000);
    ok = ok && p && mem_tamano(p) == 4000 && !strcmp(p, "123456789");
    mem_liberar(p);
    comprobar("memoria segura: reservar, crecer (sin perder nada) y liberar", ok);

    Texto t;
    t.poner("ñandú-ñandú", 5);
    comprobar("un texto se recorta por caracteres, no por bytes (ñ = 2 bytes)", !strcmp(t.c(), "ñandú"));
    t.poner("ok \xC3\x28 \xFF fin", 50);
    comprobar("los bytes que no son UTF-8 válido se cambian por '?'", !strcmp(t.c(), "ok ?( ? fin"));
    Texto u(std::move(t));
    comprobar("mover un texto no lo copia", t.vacio() && !strcmp(u.c(), "ok ?( ? fin"));
    u.poner("", 10);
    comprobar("texto vacío", u.vacio() && !strcmp(u.c(), ""));
}

static void orden_y_busqueda()
{
    printf("Orden alfabético y búsqueda\n");
    const char *palabras[] = {"oso", "Ñandú", "nube", "árbol", "Banco", "¡Ojo!", "avión", "zapato", "Ábaco"};
    const char *esperado[] = {"Ábaco", "árbol", "avión", "Banco", "nube", "Ñandú", "¡Ojo!", "oso", "zapato"};
    BaseDatos bd;
    for (const char *w : palabras) nota(bd, w, "");
    VectorSeguro<uint16_t> l;
    bd_lista_notas(bd, "", l);
    bool ok = l.size() == 9;
    for (size_t i = 0; ok && i < 9; i++) ok = !strcmp(bd.notas[l[i]].titulo.c(), esperado[i]);
    comprobar("orden español: tildes como sin tilde, ñ después de n, «¡Ojo!» con la o", ok);
    comprobar("clave de orden: «Ñandú» -> «n~andu»", clave("Ñandú") == "n~andu");
    comprobar("buscar sin tildes ni ñ: «PEÑA Ávila» -> «pena avila»", plegado("PEÑA Ávila") == "pena avila");
    comprobar("«espana» encuentra «España»", bd_contiene("Viaje a España", plegado("espana").c_str()));
    comprobar("«ÁRBOL» encuentra «árbol» y «arbol»",
              bd_contiene("un árbol", plegado("ÁRBOL").c_str()) && bd_contiene("un arbol", plegado("ÁRBOL").c_str()));
    comprobar("y no encuentra lo que no está", !bd_contiene("Banco", plegado("bancos").c_str()));
    nota(bd, "", "Primera línea del texto\nsegunda línea");
    nota(bd, "   ", "");
    char t[128];
    bd_titulo_nota(bd.notas[9], t, sizeof(t));
    bool a = !strcmp(t, "Primera línea del texto");
    bd_titulo_nota(bd.notas[10], t, sizeof(t));
    comprobar("sin título: la primera línea del texto o «(sin título)»", a && !strcmp(t, "(sin título)"));
    bd_lista_notas(bd, plegado("SEGUNDA").c_str(), l);
    comprobar("se busca también dentro del texto de las notas", l.size() == 1 && l[0] == 9);
}

static void webs()
{
    printf("Contraseñas agrupadas por web\n");
    comprobar("sitio de «https://www.Google.com/accounts?x=1»", sitio("https://www.Google.com/accounts?x=1") == "google.com");
    comprobar("sitio de «google.com»", sitio("google.com") == "google.com");
    comprobar("sitio de «http://192.168.1.1:8080/admin»", sitio("http://192.168.1.1:8080/admin") == "192.168.1.1");
    comprobar("sitio de una app de Android", sitio("android://abc123@com.banco.app/") == "com.banco.app");
    comprobar("sitio de algo que no es una web («Banco Pepe»)", sitio("  Banco Pepe ") == "banco pepe");

    BaseDatos bd;
    entrada(bd, "https://www.google.com/", "zoe@correo.es", "clave1");
    entrada(bd, "https://github.com", "israel", "clave2", "GitHub");
    entrada(bd, "google.com/accounts", "ana@correo.es", "clave3", "Google");
    entrada(bd, "https://banco-ñ.es", "12345678Z", "secreta", "", "tarjeta 1234");
    VectorSeguro<uint16_t> orden;
    VectorSeguro<Sitio> s;
    bd_lista_sitios(bd, "", orden, s);
    bool ok = s.size() == 3 && !strcmp(s[0].nombre, "banco-ñ.es") && !strcmp(s[1].nombre, "GitHub") &&
              !strcmp(s[2].nombre, "Google") && s[2].n == 2;
    comprobar("una web por sitio, en orden alfabético (varios usuarios en Google)", ok);
    ok = s.size() == 3 && !strcmp(bd.entradas[orden[s[2].primero]].usuario.c(), "ana@correo.es") &&
         !strcmp(bd.entradas[orden[s[2].primero + 1]].usuario.c(), "zoe@correo.es");
    comprobar("dentro de una web, los usuarios en orden alfabético", ok);
    bd_lista_sitios(bd, plegado("ZOE").c_str(), orden, s);
    comprobar("buscar por usuario", s.size() == 1 && !strcmp(s[0].sitio, "google.com"));
    bd_lista_sitios(bd, plegado("1234").c_str(), orden, s);
    comprobar("buscar en la nota", s.size() == 1 && !strcmp(s[0].sitio, "banco-ñ.es"));
    bd_lista_sitios(bd, plegado("clave2").c_str(), orden, s);
    comprobar("NUNCA se busca en la contraseña", s.empty());
    comprobar("mismo usuario en la misma web: repetido (sin importar mayúsculas)",
              bd_duplicada(bd, "http://google.com", "ZOE@correo.es", 0));
    comprobar("al editarla, la propia entrada no cuenta como repetida",
              !bd_duplicada(bd, "google.com", "zoe@correo.es", bd.entradas[0].id));
    comprobar("otro usuario u otra web: no repetido",
              !bd_duplicada(bd, "google.com", "luis", 0) && !bd_duplicada(bd, "github.com", "zoe@correo.es", 0));
    bd_borrar_sitios(s);
}

static bool iguales(const BaseDatos &a, const BaseDatos &b)
{
    if (a.notas.size() != b.notas.size() || a.entradas.size() != b.entradas.size() || a.dias.size() != b.dias.size() ||
        a.lugares.size() != b.lugares.size() || a.totp.size() != b.totp.size() || a.calc.size() != b.calc.size() ||
        a.redes.size() != b.redes.size() || a.wifi_preguntar != b.wifi_preguntar || a.tiempo_lugar != b.tiempo_lugar ||
        !gen_opciones_iguales(a.gen, b.gen) || a.grabaciones.size() != b.grabaciones.size() ||
        a.grab_vol != b.grab_vol || a.grab_sens != b.grab_sens)
        return false;
    for (size_t i = 0; i < a.grabaciones.size(); i++) {
        const GrabacionBd &x = a.grabaciones[i], &y = b.grabaciones[i];
        if (x.id != y.id || x.fecha != y.fecha || x.bytes != y.bytes || x.estado != y.estado ||
            x.recuperada != y.recuperada || strcmp(x.fid, y.fid) || strcmp(x.nombre.c(), y.nombre.c()))
            return false;
    }
    for (size_t i = 0; i < a.redes.size(); i++)
        if (a.redes[i].id != b.redes[i].id || a.redes[i].mod != b.redes[i].mod ||
            strcmp(a.redes[i].ssid.c(), b.redes[i].ssid.c()) || strcmp(a.redes[i].clave.c(), b.redes[i].clave.c()))
            return false;
    for (size_t i = 0; i < a.calc.size(); i++)
        if (strcmp(a.calc[i].expr.c(), b.calc[i].expr.c()) || strcmp(a.calc[i].res.c(), b.calc[i].res.c())) return false;
    for (size_t i = 0; i < a.dias.size(); i++)
        if (a.dias[i].id != b.dias[i].id || a.dias[i].fecha != b.dias[i].fecha || strcmp(a.dias[i].texto.c(), b.dias[i].texto.c()))
            return false;
    for (size_t i = 0; i < a.lugares.size(); i++)
        if (a.lugares[i].id != b.lugares[i].id || a.lugares[i].lat_e7 != b.lugares[i].lat_e7 ||
            a.lugares[i].lon_e7 != b.lugares[i].lon_e7 || strcmp(a.lugares[i].nombre.c(), b.lugares[i].nombre.c()))
            return false;
    for (size_t i = 0; i < a.totp.size(); i++)
        if (a.totp[i].id != b.totp[i].id || a.totp[i].digitos != b.totp[i].digitos || a.totp[i].periodo != b.totp[i].periodo ||
            a.totp[i].alg != b.totp[i].alg || strcmp(a.totp[i].nombre.c(), b.totp[i].nombre.c()) ||
            strcmp(a.totp[i].secreto.c(), b.totp[i].secreto.c()))
            return false;
    for (size_t i = 0; i < a.notas.size(); i++) {
        const Nota &x = a.notas[i], &y = b.notas[i];
        if (x.id != y.id || x.mod != y.mod || x.color != y.color || strcmp(x.titulo.c(), y.titulo.c()) ||
            strcmp(x.texto.c(), y.texto.c()))
            return false;
    }
    for (size_t i = 0; i < a.entradas.size(); i++) {
        const Entrada &x = a.entradas[i], &y = b.entradas[i];
        if (x.id != y.id || x.mod != y.mod || x.origen != y.origen || strcmp(x.web.c(), y.web.c()) || strcmp(x.nombre.c(), y.nombre.c()) ||
            strcmp(x.usuario.c(), y.usuario.c()) || strcmp(x.clave.c(), y.clave.c()) || strcmp(x.nota.c(), y.nota.c()) ||
            strcmp(x.pendiente.c(), y.pendiente.c()) || x.historial.size() != y.historial.size())
            return false;
        for (size_t k = 0; k < x.historial.size(); k++)
            if (x.historial[k].fecha != y.historial[k].fecha || strcmp(x.historial[k].clave.c(), y.historial[k].clave.c()))
                return false;
    }
    return true;
}

static void json()
{
    printf("JSON\n");
    BaseDatos a;
    nota(a, "Comillas \" y \\ barra", "Línea 1\nLínea 2\ttab ñ € 🙂", 3);
    a.notas[0].mod = 1764680000;
    nota(a, "", "");
    entrada(a, "https://ñ.es/?a=1&b=2", "yo", "p\"a\\s{s}", "Nombre", "nota\ncon salto");
    a.entradas[0].mod = 7;
    // V3 (versión 7): la nueva pendiente y las antiguas (la más reciente primero, con su fecha o sin ella).
    a.entradas[0].pendiente.poner("Caballo.Puerta.Nube.Lento.Mar.27", BD_MAX_CLAVE);
    bd_historial_anadir(a.entradas[0], "vieja \"1\" ñ", 0);
    bd_historial_anadir(a.entradas[0], "vieja 2", 1796000000);
    // Grabadora (versión 6): una lista, otra «grabando» (cortada) y recuperada; volumen y sensibilidad.
    {
        GrabacionBd g;
        g.id = a.nuevo_id();
        g.fecha = 1796000000;
        g.bytes = 320000;
        strcpy(g.fid, "00112233445566ff");
        g.nombre.poner("Grabación 7 dic 18:30", BD_MAX_NOMBRE_GRAB);
        a.grabaciones.push_back(std::move(g));
        GrabacionBd h;
        h.id = a.nuevo_id();
        h.estado = GRAB_GRABANDO;
        h.recuperada = 1;
        strcpy(h.fid, "ffeeddccbbaa9988");
        h.nombre.poner("Reunión «ñ»", BD_MAX_NOMBRE_GRAB);
        a.grabaciones.push_back(std::move(h));
        a.grab_vol = 9;
        a.grab_sens = 2;
    }
    size_t n = 0;
    char *j = bd_a_json(a, &n);
    BaseDatos b;
    comprobar("guardar y volver a leer: todo igual (comillas, saltos, ñ, €, emoji, grabaciones, pendiente y antiguas)",
              j && bd_desde_json(b, j, n) == BD_OK && iguales(a, b) && b.siguiente == a.siguiente);
    mem_liberar(j);
    {
        const char *g = "{\"v\":6,\"grab\":[{\"id\":1,\"f\":\"../x\",\"n\":\"a\"},{\"id\":2,\"f\":\"0123456789abcdef\","
                        "\"n\":\"b\",\"e\":7},{\"id\":3,\"f\":\"0123456789abcdef\",\"n\":\"c\"}],\"aj\":{\"gv\":99,\"gs\":5}}";
        bool okg = bd_desde_json(b, g, strlen(g)) == BD_OK && b.grabaciones.size() == 1 &&
                   !strcmp(b.grabaciones[0].nombre.c(), "b") && b.grabaciones[0].estado == GRAB_LISTA &&
                   b.grab_vol == 10 && b.grab_sens == 1;
        const char *v5 = "{\"v\":5,\"notas\":[]}";
        okg = okg && bd_desde_json(b, v5, strlen(v5)) == BD_OK && b.grabaciones.empty() && b.grab_vol == 6 && b.grab_sens == 1;
        comprobar("grabaciones: id de archivo raro o repetido fuera; estado, volumen y sensibilidad raros arreglados; "
                  "la versión 5 se lee", okg);
    }

    const char *mal[] = {"", "nada", "[1,2]", "{\"notas\":[]}", "{\"v\":1,\"notas\":["};
    bool ok = true;
    for (const char *m : mal) ok = ok && bd_desde_json(b, m, strlen(m)) == BD_JSON_MAL && b.notas.empty();
    comprobar("JSON roto, sin versión o que no es un objeto: se rechaza", ok);
    std::string nueva = "{\"v\":" + std::to_string(BD_VERSION + 1) + ",\"notas\":[]}";
    comprobar("versión más nueva que este firmware: no se toca",
              bd_desde_json(b, nueva.c_str(), nueva.size()) == BD_VERSION_NUEVA);
    const char *tipos = "{\"v\":1,\"notas\":[{\"id\":\"x\",\"t\":5,\"c\":99},7],\"claves\":[{\"u\":\"a\"}]}";
    ok = bd_desde_json(b, tipos, strlen(tipos)) == BD_OK && b.notas.size() == 2 && b.notas[0].titulo.vacio() &&
         b.notas[0].color == 0 && b.notas[0].id != 0 && b.entradas.size() == 1 && !strcmp(b.entradas[0].usuario.c(), "a");
    comprobar("campos de otro tipo o fuera de rango: valores por defecto", ok);
    const char *ids = "{\"v\":1,\"sig\":2,\"notas\":[{\"id\":5},{\"id\":5},{\"id\":5},{\"id\":0}],\"claves\":[{\"id\":5}]}";
    ok = bd_desde_json(b, ids, strlen(ids)) == BD_OK;
    for (size_t i = 0; ok && i < b.notas.size(); i++)
        for (size_t k = i + 1; k < b.notas.size(); k++) ok = ok && b.notas[i].id != b.notas[k].id;
    for (const Nota &x : b.notas) ok = ok && x.id != 0 && x.id != b.entradas[0].id && x.id < b.siguiente;
    comprobar("ids repetidos o a 0: se arreglan (y «sig» queda por encima)", ok && b.entradas[0].id < b.siguiente);
    std::string largo = "{\"v\":1,\"notas\":[{\"id\":1,\"t\":\"" + std::string(100, 'x') + "\"}]}";
    comprobar("un título de 100 letras se recorta a 80",
              bd_desde_json(b, largo.c_str(), largo.size()) == BD_OK && strlen(b.notas[0].titulo.c()) == 80);
    std::string utf = "{\"v\":1,\"notas\":[{\"id\":1,\"t\":\"a\xC3\x28 b\"}]}";
    comprobar("UTF-8 roto dentro del JSON: se sanea",
              bd_desde_json(b, utf.c_str(), utf.size()) == BD_OK && !strcmp(b.notas[0].titulo.c(), "a?( b"));
    std::string muchas = "{\"v\":1,\"notas\":[";
    for (int i = 0; i <= BD_MAX_NOTAS; i++) muchas += i ? ",{}" : "{}";
    muchas += "]}";
    comprobar("más notas de las que caben: se rechaza (no se pierde nada al guardar)",
              bd_desde_json(b, muchas.c_str(), muchas.size()) == BD_DEMASIADOS && b.notas.empty());
}

// Fase 5: notas por día, lugares y cuentas TOTP dentro de la misma base de datos (versión 2).
static void utilidades_json()
{
    printf("Utilidades (versión 2)\n");
    BaseDatos a;
    nota(a, "Una nota", "texto");
    NotaDia d;
    d.id = a.nuevo_id();
    d.fecha = 20261205;
    d.texto.poner("Cumpleaños de Ana ñ €", BD_MAX_TEXTO_DIA);
    a.dias.push_back(std::move(d));
    Lugar l;
    l.id = a.nuevo_id();
    l.lat_e7 = 404168900;
    l.lon_e7 = -37034800;
    l.nombre.poner("Puerta del Sol", BD_MAX_NOMBRE_UT);
    a.lugares.push_back(std::move(l));
    CuentaOtp c;
    c.id = a.nuevo_id();
    c.digitos = 8;
    c.periodo = 60;
    c.alg = 2;
    c.nombre.poner("Banco", BD_MAX_NOMBRE_UT);
    c.secreto.poner("JBSWY3DPEHPK3PXP", BD_MAX_SECRETO);
    a.totp.push_back(std::move(c));
    size_t n = 0;
    char *j = bd_a_json(a, &n);
    BaseDatos b;
    bool ok = j && bd_desde_json(b, j, n) == BD_OK && b.dias.size() == 1 && b.lugares.size() == 1 && b.totp.size() == 1 &&
              b.dias[0].fecha == 20261205 && !strcmp(b.dias[0].texto.c(), "Cumpleaños de Ana ñ €") &&
              b.lugares[0].lat_e7 == 404168900 && b.lugares[0].lon_e7 == -37034800 &&
              !strcmp(b.lugares[0].nombre.c(), "Puerta del Sol") && b.totp[0].digitos == 8 && b.totp[0].periodo == 60 &&
              b.totp[0].alg == 2 && !strcmp(b.totp[0].secreto.c(), "JBSWY3DPEHPK3PXP") && iguales(a, b);
    comprobar("notas por día, lugares y cuentas TOTP: guardar y leer, todo igual (coordenadas exactas)", ok);
    const std::string v_ahora = "\"v\":" + std::to_string(BD_VERSION) + ",";
    comprobar("se guarda con la versión de este firmware (7 desde la V3)", j && strstr(j, v_ahora.c_str()) != nullptr);
    if (j) mem_liberar(j);
    const char *v1 = "{\"v\":1,\"notas\":[{\"id\":1,\"t\":\"vieja\"}],\"claves\":[]}";
    comprobar("una base de datos de la versión 1 (Fase 4) se abre: sin días, lugares ni cuentas",
              bd_desde_json(b, v1, strlen(v1)) == BD_OK && b.notas.size() == 1 && b.dias.empty() && b.lugares.empty() &&
                  b.totp.empty());
    const char *malas = "{\"v\":2,\"dias\":[{\"id\":1,\"f\":20260230,\"x\":\"no existe\"},{\"id\":2,\"f\":20261205,\"x\":\"a\"},"
                        "{\"id\":3,\"f\":20261205,\"x\":\"repetida\"}],\"lugares\":[{\"id\":4,\"la\":950000000,\"lo\":0}],"
                        "\"totp\":[{\"id\":5,\"d\":9,\"p\":5,\"a\":7,\"n\":\"x\",\"s\":\"JBSWY3DPEHPK3PXP\"}]}";
    ok = bd_desde_json(b, malas, strlen(malas)) == BD_OK && b.dias.size() == 1 && !strcmp(b.dias[0].texto.c(), "a") &&
         b.lugares.empty() && b.totp.size() == 1 && b.totp[0].digitos == 6 && b.totp[0].periodo == 30 && b.totp[0].alg == 0;
    comprobar("fechas imposibles o repetidas, lugares fuera del mundo y valores raros: fuera o por defecto", ok);
    comprobar("buscar la nota de un día por su fecha", b.indice_dia(20261205) == 0 && b.indice_dia(20261206) == -1);
    std::string muchos = "{\"v\":2,\"lugares\":[";
    for (int i = 0; i <= BD_MAX_LUGARES; i++) muchos += i ? ",{}" : "{}";
    muchos += "]}";
    comprobar("más lugares de los que caben: se rechaza", bd_desde_json(b, muchos.c_str(), muchos.size()) == BD_DEMASIADOS);
}

// Fase 6: redes Wi-Fi autorizadas y ajustes del Wi-Fi y del tiempo, en la misma base de datos cifrada
// (versión 3). Las contraseñas del Wi-Fi solo viven aquí.
static void wifi_json()
{
    printf("Wi-Fi y tiempo (versión 3)\n");
    BaseDatos a;
    Lugar l;
    l.id = a.nuevo_id();
    l.lat_e7 = 404168900;
    l.lon_e7 = -37034800;
    l.nombre.poner("Casa (falsa)", BD_MAX_NOMBRE_UT);
    a.lugares.push_back(std::move(l));
    const char *ssid[3] = {"MiCasa_5G", "Bar \"La Ñ\" €", "Abierta"};
    const char *clave[3] = {"clave de prueba 123", "x\\y\"z{}12345678", ""};
    for (int i = 0; i < 3; i++) {
        RedWifi r;
        r.id = a.nuevo_id();
        r.mod = 1796000000u + i;
        r.ssid.poner(ssid[i], BD_MAX_SSID);
        r.clave.poner(clave[i], BD_MAX_CLAVE_WIFI);
        a.redes.push_back(std::move(r));
    }
    a.wifi_preguntar = 1;
    a.tiempo_lugar = a.lugares[0].id;
    size_t n = 0;
    char *j = bd_a_json(a, &n);
    BaseDatos b;
    bool ok = j && bd_desde_json(b, j, n) == BD_OK && iguales(a, b) && b.redes.size() == 3 &&
              b.wifi_preguntar == 1 && b.tiempo_lugar == a.lugares[0].id && b.redes[2].clave.vacio();
    comprobar("redes (nombre, contraseña con comillas, abierta), «preguntar» y lugar del tiempo: guardar y leer", ok);
    comprobar("buscar una red por su nombre", b.indice_red_ssid("Abierta") == 2 && b.indice_red_ssid("abierta") == -1);
    if (j) mem_liberar(j);
    const char *v2 = "{\"v\":2,\"notas\":[{\"id\":1,\"t\":\"vieja\"}],\"lugares\":[]}";
    comprobar("una base de datos de la versión 2 (Fase 5) se abre: sin redes, se conecta solo, tiempo por GPS",
              bd_desde_json(b, v2, strlen(v2)) == BD_OK && b.notas.size() == 1 && b.redes.empty() &&
                  b.wifi_preguntar == 0 && b.tiempo_lugar == 0);
    std::string largo(33, 'x');
    std::string malas = "{\"v\":3,\"redes\":[{\"id\":1,\"s\":\"\"},{\"id\":2,\"s\":\"" + largo +
                        "\"},{\"id\":3,\"s\":\"buena\",\"k\":\"" + std::string(65, 'k') +
                        "\"},{\"id\":4,\"s\":\"buena\",\"k\":\"12345678\"},{\"id\":5,\"s\":\"buena\"}],"
                        "\"aj\":{\"wp\":7,\"tl\":99}}";
    ok = bd_desde_json(b, malas.c_str(), malas.size()) == BD_OK && b.redes.size() == 1 &&
         !strcmp(b.redes[0].clave.c(), "12345678") && b.wifi_preguntar == 1 && b.tiempo_lugar == 0;
    comprobar("redes sin nombre, con nombre o contraseña demasiado largos o repetidas: fuera; lugar que no existe: GPS",
              ok);
    std::string muchas = "{\"v\":3,\"redes\":[";
    for (int i = 0; i <= BD_MAX_REDES; i++) muchas += std::string(i ? "," : "") + "{\"s\":\"r" + std::to_string(i) + "\"}";
    muchas += "]}";
    comprobar("más redes de las que caben: se rechaza", bd_desde_json(b, muchas.c_str(), muchas.size()) == BD_DEMASIADOS);
    a.vaciar();
    comprobar("vaciar (al bloquear): redes y ajustes fuera", a.redes.empty() && a.wifi_preguntar == 0 && a.tiempo_lugar == 0);
}

// Historial de la calculadora (v0.5.1): cifrado en la base de datos, se
// queda al bloquear y al reiniciar; como mucho BD_MAX_CALC líneas (salen las más viejas).
static void historial_calculadora()
{
    BaseDatos a, b;
    bool ok = bd_anadir_calc(a, "2+3\xC3\x97" "4", "14") && bd_anadir_calc(a, "\xE2\x88\x9A" "2", "1,414213562") &&
              a.calc.size() == 2 && !strcmp(a.calc[0].res.c(), "14") && !strcmp(a.calc[1].expr.c(), "\xE2\x88\x9A" "2");
    comprobar("historial de la calculadora: añadir operaciones (la más nueva al final)", ok);
    comprobar("historial: no añade líneas vacías", !bd_anadir_calc(a, "", "1") && !bd_anadir_calc(a, "1+1", "") &&
                                                       !bd_anadir_calc(a, nullptr, "2") && a.calc.size() == 2);
    size_t n = 0;
    char *j = bd_a_json(a, &n);
    ok = j && bd_desde_json(b, j, n) == BD_OK && b.calc.size() == 2 && iguales(a, b) && strstr(j, "\"calc\":[");
    comprobar("historial: guardar y leer la base de datos, igual (con ×, √ y comas)", ok);
    if (j) mem_liberar(j);
    for (int i = 0; i < BD_MAX_CALC + 5; i++) {
        char e[16], r[16];
        snprintf(e, sizeof(e), "%d+1", i);
        snprintf(r, sizeof(r), "%d", i + 1);
        if (!bd_anadir_calc(a, e, r)) ok = false;
    }
    ok = ok && a.calc.size() == BD_MAX_CALC && !strcmp(a.calc[0].expr.c(), "5+1") &&
         !strcmp(a.calc[BD_MAX_CALC - 1].expr.c(), "104+1");
    comprobar("historial: como mucho 100 operaciones; al llenarse sale la más vieja", ok);
    std::string muchas = "{\"v\":2,\"calc\":[";
    for (int i = 0; i < BD_MAX_CALC + 3; i++) {
        muchas += i ? "," : "";
        muchas += "{\"e\":\"" + std::to_string(i) + "\",\"r\":\"" + std::to_string(i) + "\"}";
    }
    muchas += ",{\"e\":\"\",\"r\":\"vacia\"}]}";
    // 104 líneas: se saltan las 4 primeras (0..3) y la vacía del final no vale -> 99 (de "4" a "102")
    ok = bd_desde_json(b, muchas.c_str(), muchas.size()) == BD_OK && b.calc.size() == BD_MAX_CALC - 1 &&
         !strcmp(b.calc[0].expr.c(), "4") && !strcmp(b.calc.back().expr.c(), "102");
    comprobar("historial de la tarjeta con más de 100 líneas: se quedan las más nuevas (y fuera las vacías)", ok);
    const char *v1 = "{\"v\":1,\"notas\":[],\"claves\":[]}";
    comprobar("versión 1 (sin historial): se abre con el historial vacío",
              bd_desde_json(b, v1, strlen(v1)) == BD_OK && b.calc.empty());
    a.vaciar();
    comprobar("vaciar (al bloquear) quita también el historial de la RAM", a.calc.empty());
}

static void cifrado(const char *raiz)
{
    printf("Guardar y leer cifrado en la \"tarjeta\"\n");
    (void)raiz;
    uint8_t dek[CLAVE_TAM];
    trng_llenar(dek, sizeof(dek));
    const char *ruta = "/carpeta_segura/boveda.bvd";
    BaseDatos a;
    nota(a, "Nota secreta", "contenido");
    entrada(a, "web.es", "yo", "clave");
    bool ok = true;
    for (int vez = 0; vez < 2 && ok; vez++) {
        size_t n = 0;
        char *j = bd_a_json(a, &n);
        ok = j && datos_guardar(ruta, dek, CONT_BASE_DATOS, j, n);
        mem_liberar(j);
        nota(a, "Otra", "");
    }
    a.notas.pop_back();
    size_t n = 0;
    uint8_t tipo = 0, origen = 9;
    uint8_t *claro = datos_cargar(ruta, dek, &n, &tipo, &origen);
    BaseDatos b;
    ok = ok && claro && tipo == CONT_BASE_DATOS && origen == 0 && bd_desde_json(b, (const char *)claro, n) == BD_OK &&
         iguales(a, b);
    if (claro) {
        cripto_borrar(claro, n);
        free(claro);
    }
    comprobar("dos guardados y lectura: la última versión, entera", ok);
    comprobar("la versión anterior queda en backup/", ss_existe("/carpeta_segura/backup/boveda.bvd.1"));
    uint8_t otra[CLAVE_TAM];
    trng_llenar(otra, sizeof(otra));
    claro = datos_cargar(ruta, otra, &n, &tipo, &origen);
    comprobar("con otra DEK no se puede leer", claro == nullptr);
    free(claro);
    ss_borrar_arbol("/carpeta_segura");
    comprobar("la \"tarjeta\" queda como estaba", !ss_existe("/carpeta_segura"));
}

// --- Dos grupos de contraseñas: las del CSV de Google y las mías ----------
static std::string ids(const BaseDatos &bd)
{
    std::string r;
    for (const Entrada &x : bd.entradas) r += std::to_string(x.id) + (x.origen == ORIGEN_GOOGLE ? "g " : "m ");
    return r;
}

static void grupos()
{
    printf("\nDos grupos de contraseñas (Google y Mías)\n");
    BaseDatos a;
    entrada(a, "https://www.google.com/login", "ana", "g1");   // 1 Google
    entrada(a, "google.com", "zoe", "m1");                    // 2 mía
    entrada(a, "github.com", "luis", "g2");                   // 3 Google
    entrada(a, "banco.es", "yo", "m2");                       // 4 mía
    entrada(a, "github.com", "eva", "g3");                    // 5 Google
    a.entradas[0].origen = a.entradas[2].origen = a.entradas[4].origen = ORIGEN_GOOGLE;
    comprobar("una contraseña nueva es «mía» si no se dice otra cosa", Entrada().origen == ORIGEN_MIA);
    comprobar("contar por grupo", bd_contar_entradas(a, ORIGEN_GOOGLE) == 3 && bd_contar_entradas(a, ORIGEN_MIA) == 2 &&
                                      bd_contar_entradas(a, BD_TODAS) == 5);
    VectorSeguro<uint16_t> orden;
    VectorSeguro<Sitio> s;
    bd_lista_sitios(a, "", orden, s, ORIGEN_GOOGLE);
    bool ok = s.size() == 2 && !strcmp(s[0].sitio, "github.com") && s[0].n == 2 && !strcmp(s[1].sitio, "google.com") &&
              s[1].n == 1 && !strcmp(a.entradas[orden[s[1].primero]].usuario.c(), "ana") && orden.size() == 3;
    bd_lista_sitios(a, "", orden, s, ORIGEN_MIA);
    ok = ok && s.size() == 2 && !strcmp(s[0].sitio, "banco.es") && !strcmp(s[1].sitio, "google.com") && s[1].n == 1 &&
         !strcmp(a.entradas[orden[s[1].primero]].usuario.c(), "zoe") && orden.size() == 2;
    bd_lista_sitios(a, "", orden, s);
    ok = ok && s.size() == 3 && orden.size() == 5;
    comprobar("la lista de un grupo solo enseña las suyas (google.com sale en los dos, con su usuario)", ok);
    bd_lista_sitios(a, plegado("zoe").c_str(), orden, s, ORIGEN_GOOGLE);
    comprobar("buscar dentro de un grupo no encuentra las del otro", s.empty());
    comprobar("¿hay alguna del grupo en esa web?", bd_sitio_tiene(a, "google.com", ORIGEN_MIA) &&
                                                         !bd_sitio_tiene(a, "github.com", ORIGEN_MIA) &&
                                                         bd_sitio_tiene(a, "github.com", ORIGEN_GOOGLE) &&
                                                         bd_sitio_tiene(a, "banco.es", BD_TODAS));
    bd_borrar_sitios(s);

    // Guardar y leer: el grupo se conserva; solo las de Google llevan "g".
    size_t n = 0;
    char *j = bd_a_json(a, &n);
    BaseDatos b;
    ok = j && bd_desde_json(b, j, n) == BD_OK && iguales(a, b) && ids(b) == "1g 2m 3g 4m 5g ";
    int ges = 0;
    for (const char *p = j; p && (p = strstr(p, "\"g\":1")); p++) ges++;
    comprobar("guardar y leer: cada una en su grupo (\"g\":1 solo en las de Google)", ok && ges == 3);
    if (j) mem_liberar(j);
    // Versión 4 (antes de los grupos): todas a Google. Versión 5 sin "g": mía.
    const char *v4 = "{\"v\":4,\"claves\":[{\"id\":1,\"w\":\"a.com\",\"u\":\"x\"},{\"id\":2,\"w\":\"b.com\",\"u\":\"y\"}]}";
    comprobar("una bóveda de la versión 4: todas sus contraseñas pasan a «Google»",
              bd_desde_json(b, v4, strlen(v4)) == BD_OK && ids(b) == "1g 2g ");
    const char *v5 = "{\"v\":5,\"claves\":[{\"id\":1,\"w\":\"a.com\",\"u\":\"x\"},{\"id\":2,\"g\":1,\"w\":\"b.com\","
                     "\"u\":\"y\"},{\"id\":3,\"g\":7,\"w\":\"c.com\",\"u\":\"z\"},{\"id\":4,\"g\":\"1\",\"w\":\"d.com\",\"u\":\"w\"}]}";
    comprobar("versión 5: sin \"g\" (o con un valor raro) es mía; \"g\":1 es de Google",
              bd_desde_json(b, v5, strlen(v5)) == BD_OK && ids(b) == "1m 2g 3m 4m ");

    // «Borrar todas las de Google» y deshacer (si no se pudo guardar): todo vuelve igual y en su orden.
    VectorSeguro<EntradaQuitada> q;
    size_t k = bd_quitar_grupo(a, ORIGEN_GOOGLE, q);
    ok = k == 3 && q.size() == 3 && ids(a) == "2m 4m " && !strcmp(a.entradas[0].usuario.c(), "zoe") &&
         !strcmp(a.entradas[1].clave.c(), "m2") && q[0].idx == 0 && q[1].idx == 2 && q[2].idx == 4 &&
         !strcmp(q[1].e.usuario.c(), "luis");
    comprobar("borrar todas las de Google: quedan las mías, en su orden y enteras", ok);
    bd_devolver_grupo(a, q);
    ok = q.empty() && ids(a) == "1g 2m 3g 4m 5g " && !strcmp(a.entradas[0].clave.c(), "g1") &&
         !strcmp(a.entradas[2].usuario.c(), "luis") && !strcmp(a.entradas[4].usuario.c(), "eva") &&
         !strcmp(a.entradas[3].web.c(), "banco.es");
    comprobar("deshacer: vuelven todas a su sitio, con sus datos", ok);
    BaseDatos c;
    entrada(c, "x.com", "solo", "m");
    ok = bd_quitar_grupo(c, ORIGEN_GOOGLE, q) == 0 && q.empty() && ids(c) == "1m ";
    bd_devolver_grupo(c, q);
    comprobar("sin ninguna de Google: no cambia nada", ok && ids(c) == "1m ");
    // Que las quitadas sean las últimas (al deshacer van al final) o todas.
    BaseDatos e;
    entrada(e, "a.com", "1", "m");
    entrada(e, "b.com", "2", "g");
    entrada(e, "c.com", "3", "g");
    e.entradas[1].origen = e.entradas[2].origen = ORIGEN_GOOGLE;
    bd_quitar_grupo(e, ORIGEN_GOOGLE, q);
    bd_devolver_grupo(e, q);
    ok = ids(e) == "1m 2g 3g ";
    for (Entrada &x : e.entradas) x.origen = ORIGEN_GOOGLE;
    ok = ok && bd_quitar_grupo(e, ORIGEN_GOOGLE, q) == 3 && e.entradas.empty();
    bd_devolver_grupo(e, q);
    comprobar("deshacer también si eran las últimas o todas", ok && ids(e) == "1g 2g 3g ");
}

// Opciones del generador (0.7.6): se guardan en la bóveda; lo raro se arregla al leer.
static void opciones_generador()
{
    printf("\nOpciones del generador de contraseñas\n");
    BaseDatos a;
    comprobar("por defecto: 20 caracteres, ABC abc 123 y todos los símbolos",
              a.gen.largo == 20 && a.gen.juegos == (GEN_MAYUS | GEN_MINUS | GEN_CIFRAS) && a.gen.simbolos == GEN_SIM_TODOS &&
                  !a.gen.frase);
    a.gen.largo = 33;
    a.gen.juegos = GEN_MINUS | GEN_CIFRAS;
    a.gen.simbolos = GEN_SIM_MIOS;
    snprintf(a.gen.mios, sizeof(a.gen.mios), "%s", "-_\"'\\");   // comillas y barra: el JSON las escapa
    a.gen.sin_parecidos = 1;
    a.gen.frase = 1;
    a.gen.palabras = 9;
    a.gen.sep = '_';
    a.gen.mayus = 1;
    size_t n = 0;
    char *j = bd_a_json(a, &n);
    BaseDatos b;
    bool ok = j && bd_desde_json(b, j, n) == BD_OK && gen_opciones_iguales(a.gen, b.gen) && !strcmp(b.gen.mios, "-_\"'\\");
    comprobar("guardar y leer: vuelven las mismas opciones (también «Los míos» con comillas)", ok);
    if (j) mem_liberar(j);
    const char *sin = "{\"v\":5,\"notas\":[]}";
    comprobar("una bóveda sin \"gen\": las opciones de por defecto",
              bd_desde_json(b, sin, strlen(sin)) == BD_OK && gen_opciones_iguales(b.gen, OpcionesGen()));
    const char *raro = "{\"v\":5,\"gen\":{\"f\":7,\"l\":300,\"j\":0,\"s\":9,\"m\":\"aa--1 _ñ_\",\"sp\":-4,"
                       "\"p\":1,\"sep\":\"x\",\"my\":2,\"nu\":\"si\"}}";
    ok = bd_desde_json(b, raro, strlen(raro)) == BD_OK && b.gen.frase == 1 && b.gen.largo == GEN_LARGO_MAX &&
         b.gen.juegos == (GEN_MAYUS | GEN_MINUS | GEN_CIFRAS) && b.gen.simbolos == GEN_SIM_TODOS && !strcmp(b.gen.mios, "-_") &&
         b.gen.sin_parecidos == 0 && b.gen.palabras == GEN_PALABRAS_MIN && b.gen.sep == '-' && b.gen.mayus == 1 &&
         b.gen.numero == 0;
    comprobar("valores raros: se arreglan (largo 64, al menos letras, «Los míos» solo con signos…)", ok);
    b.vaciar();
    comprobar("al vaciar, vuelven las de por defecto", gen_opciones_iguales(b.gen, OpcionesGen()));
}

// V3: «Cambiar la contraseña en la web» (pendiente) y «Contraseñas antiguas» (historial).
static bool claves_hist(const Entrada &e, const char *const *esperadas, size_t n)
{
    if (e.historial.size() != n) return false;
    for (size_t k = 0; k < n; k++)
        if (strcmp(e.historial[k].clave.c(), esperadas[k]) != 0) return false;
    return true;
}

static void contrasenas_antiguas()
{
    printf("Contraseña pendiente y contraseñas antiguas (V3)\n");
    BaseDatos a;
    entrada(a, "google.com", "ana", "C0");
    Entrada &e = a.entradas[0];
    bool ok = bd_historial_anadir(e, "", 5) && e.historial.empty();
    comprobar("historial: una contraseña vacía no se apunta", ok);
    static const char *const K[7] = {"C1", "C2", "C3", "C4", "C5", "C6", "C7"};
    ok = true;
    for (int i = 0; i < 7; i++) ok = ok && bd_historial_anadir(e, K[i], 100 + i);
    static const char *const ULT5[5] = {"C7", "C6", "C5", "C4", "C3"};
    comprobar("historial: las 5 últimas, la más reciente primero (sale la más vieja)", ok && claves_hist(e, ULT5, 5) &&
                                                                                          e.historial[0].fecha == 106);
    static const char *const REP[5] = {"C5", "C7", "C6", "C4", "C3"};
    ok = bd_historial_anadir(e, "C5", 200) && claves_hist(e, REP, 5) && e.historial[0].fecha == 200;
    comprobar("historial: una que ya estaba no se repite: sube la primera con su fecha nueva", ok);

    // bd_heredar: lo que hacen el editor del T-Deck y la web al guardar una contraseña editada.
    Entrada vieja;
    vieja.id = 9;
    vieja.clave.poner("Antigua-1", BD_MAX_CLAVE);
    vieja.pendiente.poner("Nueva.Pendiente.27", BD_MAX_CLAVE);
    bd_historial_anadir(vieja, "Antigua-0", 50);
    Entrada nueva;
    nueva.clave.poner("Antigua-1", BD_MAX_CLAVE);   // misma contraseña (solo cambió otra cosa)
    ok = bd_heredar(nueva, vieja, 300) && !strcmp(nueva.pendiente.c(), "Nueva.Pendiente.27") && nueva.historial.size() == 1 &&
         !strcmp(nueva.historial[0].clave.c(), "Antigua-0");
    comprobar("heredar sin cambiar la contraseña: pasan la pendiente y las antiguas; no se apunta nada", ok);
    Entrada otra;
    otra.clave.poner("Escrita-a-mano", BD_MAX_CLAVE);
    static const char *const H2[2] = {"Antigua-1", "Antigua-0"};
    ok = bd_heredar(otra, vieja, 400) && claves_hist(otra, H2, 2) && otra.historial[0].fecha == 400 &&
         !strcmp(otra.pendiente.c(), "Nueva.Pendiente.27");
    comprobar("heredar con otra contraseña: la antigua va al historial con su fecha (la pendiente sigue)", ok);
    Entrada conf;
    conf.clave.poner("Nueva.Pendiente.27", BD_MAX_CLAVE);   // la escribió igual que la pendiente (p. ej. en la web)
    ok = bd_heredar(conf, vieja, 500) && conf.pendiente.vacio() && claves_hist(conf, H2, 2);
    comprobar("heredar con la contraseña igual a la pendiente: la pendiente se quita (ya está puesta)", ok);
    ok = !strcmp(vieja.clave.c(), "Antigua-1") && !strcmp(vieja.pendiente.c(), "Nueva.Pendiente.27") &&
         vieja.historial.size() == 1 && !strcmp(vieja.historial[0].clave.c(), "Antigua-0");
    comprobar("heredar no toca la vieja (sirve para deshacer si no se puede guardar)", ok);
    Entrada vacia_v, vacia_n;
    vacia_n.clave.poner("Primera", BD_MAX_CLAVE);
    ok = bd_heredar(vacia_n, vacia_v, 600) && vacia_n.historial.empty();
    comprobar("heredar desde una sin contraseña: nada que apuntar", ok);

    // «Confirmar cambio».
    Entrada c;
    c.clave.poner("Antes", BD_MAX_CLAVE);
    ok = !bd_confirmar_pendiente(c, 700) && !strcmp(c.clave.c(), "Antes") && c.historial.empty();
    comprobar("confirmar sin pendiente: no cambia nada", ok);
    c.pendiente.poner("Despues.Facil.42", BD_MAX_CLAVE);
    ok = bd_confirmar_pendiente(c, 800) && !strcmp(c.clave.c(), "Despues.Facil.42") && c.pendiente.vacio() &&
         c.historial.size() == 1 && !strcmp(c.historial[0].clave.c(), "Antes") && c.historial[0].fecha == 800 && c.mod == 800;
    comprobar("confirmar: la pendiente pasa a ser la contraseña y la antigua, la primera del historial", ok);

    // Copia de verdad (para deshacer).
    Entrada copia;
    ok = bd_copiar_entrada(copia, otra) && !strcmp(copia.clave.c(), otra.clave.c()) && claves_hist(copia, H2, 2) &&
         copia.historial[0].clave.c() != otra.historial[0].clave.c() && !strcmp(copia.pendiente.c(), otra.pendiente.c()) &&
         copia.pendiente.c() != otra.pendiente.c();
    comprobar("copiar una entrada: copia de verdad (otra memoria), con la pendiente y el historial", ok);

    // JSON: de la versión 6 (sin nada de esto) y una con historial raro.
    BaseDatos b;
    const char *v6 = "{\"v\":6,\"claves\":[{\"id\":1,\"w\":\"a.es\",\"u\":\"x\",\"p\":\"k\"}]}";
    ok = bd_desde_json(b, v6, strlen(v6)) == BD_OK && b.entradas.size() == 1 && b.entradas[0].pendiente.vacio() &&
         b.entradas[0].historial.empty();
    comprobar("la versión 6 (de la V2) se abre: sin pendiente ni antiguas", ok);
    std::string raro = "{\"v\":7,\"claves\":[{\"id\":1,\"p\":\"k\",\"pp\":\"n\",\"h\":[{\"p\":\"\"},";
    for (int i = 1; i <= 7; i++) raro += std::string(i > 1 ? "," : "") + "{\"p\":\"h" + std::to_string(i) + "\",\"f\":" + std::to_string(i) + "}";
    raro += "]}]}";
    static const char *const H5[5] = {"h1", "h2", "h3", "h4", "h5"};
    ok = bd_desde_json(b, raro.c_str(), raro.size()) == BD_OK && b.entradas.size() == 1 &&
         !strcmp(b.entradas[0].pendiente.c(), "n") && claves_hist(b.entradas[0], H5, 5) && b.entradas[0].historial[4].fecha == 5;
    comprobar("JSON con antiguas vacías o de más: las vacías se saltan y se quedan las 5 primeras", ok);
    size_t nj = 0;
    char *j = bd_a_json(b, &nj);
    BaseDatos b2;
    ok = BD_VERSION == 7 && j && bd_desde_json(b2, j, nj) == BD_OK && iguales(b, b2) && strstr(j, "\"v\":7,") != nullptr;
    mem_liberar(j);
    comprobar("se guarda como versión 7: la V2 ya no la abre (no se pierde nada)", ok);
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        printf("Uso: prueba_bd <carpeta temporal>\n");
        return 2;
    }
    if (!ss_fijar_raiz(argv[1])) {
        printf("La carpeta temporal tiene una ruta demasiado larga: %s\n", argv[1]);
        return 2;
    }
    memoria_y_textos();
    orden_y_busqueda();
    webs();
    json();
    utilidades_json();
    historial_calculadora();
    wifi_json();
    grupos();
    opciones_generador();
    contrasenas_antiguas();
    cifrado(argv[1]);
    printf("\n%s: %d pruebas, %d fallos\n", g_fallos ? "HAY FALLOS" : "TODO BIEN", g_pruebas, g_fallos);
    return g_fallos ? 1 : 0;
}
