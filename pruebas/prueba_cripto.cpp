// prueba_cripto.cpp — Se ejecuta en la Raspberry Pi, NO en el T-Deck.
// Ejecuta las MISMAS pruebas que Configuración → Diagnóstico (src/autoprueba.cpp), con
// OpenSSL en lugar de mbedTLS (pruebas/mbedtls_pi/) y una carpeta temporal como
// "tarjeta". Añade comprobaciones que solo tienen sentido aquí.
// Uso: ./pruebas/prueba_cripto.sh
extern unsigned g_ecp_mul_cuenta;   // (pruebas/sustitutos_mbedtls.cpp) cuántos X25519 se han calculado
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <sys/random.h>
#include <sys/stat.h>
#include <openssl/core_names.h>
#include <openssl/kdf.h>
#include <openssl/params.h>
#include "../src/autoprueba.h"
#include "../src/idioma.h"
#include "../src/boveda.h"
#include "../src/crypto.h"
#include "../src/storage_seguro.h"

// --- Lo que en el T-Deck pone crypto_esp.cpp / storage.cpp -------------------------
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

// ------------------------------------------------------------------------------------
static int g_fallos = 0, g_pruebas = 0;

static void lista_una_vez(const char *titulo, const Prueba *p, size_t n)
{
    printf("%s\n", titulo);
    bool omitir = false;
    for (size_t i = 0; i < n; i++) {
        g_pruebas++;
        if (omitir && !(p[i].flags & PR_SIEMPRE)) {
            g_fallos++;
            printf("  OMIT %s\n", texto_de(p[i].nombre));
            continue;
        }
        char d[300] = "";
        uint32_t t0 = cripto_ms();
        bool ok = p[i].fn(d, sizeof(d));
        uint32_t t = cripto_ms() - t0;
        if (!ok) {
            g_fallos++;
            if (p[i].flags & PR_CRITICA) omitir = true;
        }
        printf("  %s %-44s %s%s(%u ms)\n", ok ? "OK " : "MAL", texto_de(p[i].nombre), d, d[0] ? "  " : "", t);
        // En el T-Deck el detalle tiene 160 bytes (ui_cripto.cpp): uno más largo saldría cortado.
        if (strlen(d) > 159) {
            g_fallos++;
            printf("  MAL  (el detalle de arriba tiene %u bytes: en el T-Deck caben 159 y saldría cortado)\n",
                   (unsigned)strlen(d));
        }
    }
}

// intentos: la velocidad de PBKDF2 en la Pi varía según lo que esté haciendo (en el T-Deck no se repite nada):
// si la lista falla, se pasa otra vez y solo cuenta la segunda, diciéndolo.
static void lista(const char *titulo, const Prueba *p, size_t n, int intentos = 1)
{
    for (int k = 1; k <= intentos; k++) {
        const int f0 = g_fallos, p0 = g_pruebas;
        lista_una_vez(titulo, p, n);
        if (g_fallos == f0 || k == intentos) return;
        g_fallos = f0;
        g_pruebas = p0;
        printf("  (otra vez: en la Pi el tiempo varía según lo que esté haciendo)\n");
    }
}

static void comprobar(const char *nombre, bool cond)
{
    g_pruebas++;
    if (!cond) g_fallos++;
    printf("  %s %s\n", cond ? "OK " : "MAL", nombre);
}

static bool existe_en_disco(const char *raiz, const char *ruta)
{
    char abs[512];
    snprintf(abs, sizeof(abs), "%s%s", raiz, ruta);
    struct stat st;
    return stat(abs, &st) == 0;
}

// HKDF de OpenSSL (otra implementación) para compararlo con el nuestro.
static bool hkdf_openssl(const uint8_t *sal, size_t ns, const uint8_t *ikm, size_t ni, const uint8_t *info,
                         size_t nf, uint8_t *out, size_t L)
{
    EVP_KDF *kdf = EVP_KDF_fetch(nullptr, "HKDF", nullptr);
    EVP_KDF_CTX *c = kdf ? EVP_KDF_CTX_new(kdf) : nullptr;
    EVP_KDF_free(kdf);
    char dig[] = "SHA256";
    OSSL_PARAM p[5], *q = p;
    *q++ = OSSL_PARAM_construct_utf8_string(OSSL_KDF_PARAM_DIGEST, dig, 0);
    *q++ = OSSL_PARAM_construct_octet_string(OSSL_KDF_PARAM_KEY, (void *)ikm, ni);
    if (ns) *q++ = OSSL_PARAM_construct_octet_string(OSSL_KDF_PARAM_SALT, (void *)sal, ns);
    if (nf) *q++ = OSSL_PARAM_construct_octet_string(OSSL_KDF_PARAM_INFO, (void *)info, nf);
    *q = OSSL_PARAM_construct_end();
    bool ok = c && EVP_KDF_derive(c, out, L, p) == 1;
    EVP_KDF_CTX_free(c);
    return ok;
}

static void extras(const char *raiz)
{
    printf("Solo en la Pi\n");

    // Nuestro HKDF (RFC 5869) == el de OpenSSL con entradas al azar de todos los tamaños.
    bool iguales = true;
    for (int i = 0; i < 300 && iguales; i++) {
        uint8_t r[4], sal[80], ikm[80], info[80], a[255], b[255];
        trng_llenar(r, sizeof(r));
        size_t ns = r[0] % 81, ni = 1 + r[1] % 80, nf = r[2] % 81, L = 1 + r[3] % 255;
        trng_llenar(sal, sizeof(sal));
        trng_llenar(ikm, sizeof(ikm));
        trng_llenar(info, sizeof(info));
        iguales = hkdf_sha256_rfc5869(ns ? sal : nullptr, ns, ikm, ni, info, nf, a, L) &&
                  hkdf_openssl(sal, ns, ikm, ni, info, nf, b, L) && memcmp(a, b, L) == 0;
    }
    comprobar("nuestro HKDF (RFC 5869) = HKDF de OpenSSL en 300 casos al azar", iguales);

    // X25519 (RFC 7748 §5.2): 1 000 vueltas (en el T-Deck tardarían demasiado: allí, 1 vuelta).
    {
        uint8_t k[X25519_TAM] = {9}, u[X25519_TAM] = {9}, r[X25519_TAM];
        bool ok = true;
        for (int i = 0; i < 1000 && ok; i++) {
            ok = x25519(k, u, r);
            memcpy(u, k, X25519_TAM);
            memcpy(k, r, X25519_TAM);
        }
        static const uint8_t E[X25519_TAM] = {0x68, 0x4c, 0xf5, 0x9b, 0xa8, 0x33, 0x09, 0x55, 0x28, 0x00, 0xef,
                                              0x56, 0x6f, 0x2f, 0x4d, 0x3c, 0x1c, 0x38, 0x87, 0xc4, 0x93, 0x60,
                                              0xe3, 0x87, 0x5f, 0x2e, 0xb9, 0x4d, 0x99, 0x53, 0x2c, 0x51};
        comprobar("X25519: 1 000 vueltas de la RFC 7748 §5.2", ok && memcmp(k, E, X25519_TAM) == 0);
    }

    // Rutas: nada fuera de /carpeta_segura.
    comprobar("rutas válidas dentro de /carpeta_segura",
              ss_ruta_valida("/carpeta_segura") && ss_ruta_valida("/carpeta_segura/a/b.bvd"));
    comprobar("rutas fuera de /carpeta_segura rechazadas",
              !ss_ruta_valida("/") && !ss_ruta_valida("/launcher.bin") && !ss_ruta_valida("carpeta_segura/x") &&
              !ss_ruta_valida("/carpeta_seguraX") && !ss_ruta_valida("/carpeta_segura_mala/x") &&
              !ss_ruta_valida("/carpeta_segura/../mapas") && !ss_ruta_valida("/carpeta_segura//x") &&
              !ss_ruta_valida(nullptr));
    comprobar("no escribe ni borra fuera de /carpeta_segura",
              !ss_escribir_atomico("/fuera.txt", "x", 1, nullptr, nullptr, 0) && !existe_en_disco(raiz, "/fuera.txt") &&
              !ss_borrar_arbol("/") && !ss_borrar_arbol("/carpeta_segura/..") && !ss_borrar("/mapas/x"));

    // Contenedor: otra DEK, truncado, magia o longitud cambiadas -> rechazo.
    uint8_t dek[CLAVE_TAM], otra[CLAVE_TAM], cifrado[200], claro[200];
    const char *txt = "datos falsos de prueba";
    size_t n = strlen(txt), nc = 0, tam = cont_tam(n);
    uint8_t tipo = 0;
    trng_llenar(dek, sizeof(dek));
    trng_llenar(otra, sizeof(otra));
    bool ok = cont_cifrar(dek, CONT_BASE_DATOS, txt, n, cifrado) &&
              cont_descifrar(dek, cifrado, tam, &tipo, claro, &nc) && nc == n && memcmp(claro, txt, n) == 0 &&
              tipo == CONT_BASE_DATOS;
    comprobar("contenedor: cifra y descifra", ok);
    comprobar("contenedor: otra DEK no descifra", !cont_descifrar(otra, cifrado, tam, nullptr, claro, &nc));
    comprobar("contenedor: truncado se rechaza", !cont_descifrar(dek, cifrado, tam - 1, nullptr, claro, &nc));
    cifrado[5] = CONT_INDICE;   // el tipo va en la AAD: cambiarlo se detecta
    comprobar("contenedor: tipo cambiado se rechaza", !cont_descifrar(dek, cifrado, tam, nullptr, claro, &nc));
    cifrado[5] = CONT_BASE_DATOS;
    cifrado[0] = 'X';
    comprobar("contenedor: magia cambiada se rechaza", !cont_descifrar(dek, cifrado, tam, nullptr, claro, &nc));
    uint8_t dos[200];
    ok = cont_cifrar(dek, CONT_BASE_DATOS, txt, n, cifrado) && cont_cifrar(dek, CONT_BASE_DATOS, txt, n, dos) &&
         memcmp(cifrado + 8, dos + 8, SAL_TAM + NONCE_TAM) != 0 && memcmp(cifrado + CONT_CAB, dos + CONT_CAB, n) != 0;
    comprobar("contenedor: cada guardado lleva sal y nonce nuevos", ok);

    // Cabecera: cambiar N en el archivo (aunque se rehaga la suma) impide abrir;
    // otra DEK no valida el HMAC de la cabecera.
    CabeceraClaves c, c2;
    uint8_t k[CLAVE_TAM], dek2[CLAVE_TAM], bytes[CAB_TAM_MAX];
    const char *pwd = "frase de prueba para la cabecera";
    ok = cab_nueva(&c, 2000) && cab_derivar(c, c.sal_m, pwd, strlen(pwd), k) && cab_envolver_maestra(&c, k, dek) &&
         cab_serializar(&c, dek, bytes) && cab_desde_bytes(bytes, CAB_TAM, &c2) &&
         cab_abrir(c2, k, dek2) == CLAVE_OK && memcmp(dek, dek2, CLAVE_TAM) == 0 && cab_comprobar_hmac(c2, dek) &&
         !cab_comprobar_hmac(c2, otra);
    comprobar("cabecera: ida y vuelta, HMAC solo con su DEK", ok);
    bytes[8] ^= 0x01;   // N (docs/FORMATO.md: posición 8)
    comprobar("cabecera: un byte cambiado rompe la suma", !cab_desde_bytes(bytes, CAB_TAM, &c2));
    sha256(bytes, 872, bytes + 872);   // rehacer la suma (posición 872)
    ok = cab_desde_bytes(bytes, CAB_TAM, &c2) && c2.iteraciones == 2001 && cab_abrir(c2, k, dek2) == CLAVE_MAL &&
         !cab_comprobar_hmac(c2, dek);
    comprobar("cabecera: N cambiado (con la suma rehecha) no abre", ok);
    comprobar("cabecera: tamaño equivocado se rechaza", !cab_desde_bytes(bytes, CAB_TAM - 1, &c2));

    // Versión 2 (V8): el par X25519. La DEK se sigue abriendo con la misma K (la AAD de las ranuras no cambia), la
    // privada solo sale con su DEK y corresponde a la pública, y cambiar la pública (rehaciendo la suma) se detecta.
    {
        CabeceraClaves v1, v2, l;
        uint8_t b1[CAB_TAM_MAX], b2[CAB_TAM_MAX], priv[X25519_TAM], pub[X25519_TAM];
        ok = cab_nueva(&v1, 2000) && cab_derivar(v1, v1.sal_m, pwd, strlen(pwd), k) &&
             cab_envolver_maestra(&v1, k, dek) && cab_serializar(&v1, dek, b1) && cab_tam(v1) == CAB_TAM &&
             !cab_tiene_x25519(v1) && !cab_x25519_privada(v1, dek, priv);
        v2 = v1;
        ok = ok && cab_poner_x25519(&v2, dek) && cab_tiene_x25519(v2) && v2.version == 2 && cab_tam(v2) == CAB_TAM_V2 &&
             cab_serializar(&v2, dek, b2) && cab_desde_bytes(b2, CAB_TAM_V2, &l) && l.version == 2 &&
             memcmp(l.x_pub, v2.x_pub, X25519_TAM) == 0 && cab_abrir(l, k, dek2) == CLAVE_OK &&
             memcmp(dek, dek2, CLAVE_TAM) == 0 && cab_comprobar_hmac(l, dek) && cab_x25519_privada(l, dek, priv) &&
             x25519_publica(priv, pub) && memcmp(pub, l.x_pub, X25519_TAM) == 0 && !cab_x25519_privada(l, otra, pub);
        comprobar("cabecera v2: par X25519, la DEK abre igual y la privada solo con su DEK", ok);
        // Sin volver a comprobarla (al abrir una grabación: se comprobó al entrar), la misma privada y ningún X25519:
        // cada uno son ~170 ms en el T-Deck (la V8 de la huella 6536b85d hacía dos antes de empezar a sonar).
        {
            uint8_t p2[X25519_TAM];
            unsigned antes = g_ecp_mul_cuenta;
            bool sin = cab_x25519_privada(l, dek, p2, false);
            unsigned gasto_sin = g_ecp_mul_cuenta - antes;
            antes = g_ecp_mul_cuenta;
            bool con = cab_x25519_privada(l, dek, pub);
            unsigned gasto_con = g_ecp_mul_cuenta - antes;
            comprobar("cabecera v2: la privada sin volver a comprobarla: la misma y sin ningún X25519 (con: uno)",
                      sin && con && memcmp(p2, pub, X25519_TAM) == 0 && gasto_sin == 0 && gasto_con == 1 &&
                          !cab_x25519_privada(l, otra, p2, false));
            cripto_borrar(p2, sizeof(p2));
        }
        comprobar("cabecera v2: los primeros 840 bytes, iguales que en la v1 (salvo la versión)",
                  memcmp(b1, b2, 4) == 0 && b1[4] == 1 && b2[4] == 2 && memcmp(b1 + 5, b2 + 5, 840 - 5) == 0);
        comprobar("cabecera: v2 con el tamaño de la v1 (o al revés) se rechaza",
                  !cab_desde_bytes(b2, CAB_TAM, &l) && !cab_desde_bytes(b1, CAB_TAM_V2, &l));
        b2[840] ^= 0x01;                    // la pública (docs/FORMATO.md: posición 840)
        sha256(b2, 964, b2 + 964);          // rehacer la suma (posición 964)
        ok = cab_desde_bytes(b2, CAB_TAM_V2, &l) && !cab_comprobar_hmac(l, dek) && !cab_x25519_privada(l, dek, priv);
        comprobar("cabecera v2: pública cambiada (con la suma rehecha): la firma y la privada lo detectan", ok);
        cripto_borrar(priv, sizeof(priv));
    }

    // Escritura atómica: si la verificación falla, lo anterior sigue intacto y no queda .tmp.
    ss_crear_carpeta("/carpeta_segura/x");
    ok = ss_escribir_atomico("/carpeta_segura/x/a.bin", "uno", 3, nullptr, nullptr, 2);
    auto nunca = [](const uint8_t *, size_t, void *) { return false; };
    ok = ok && !ss_escribir_atomico("/carpeta_segura/x/a.bin", "dos", 3, nunca, nullptr, 2);
    size_t m = 0;
    uint8_t *leido = ss_leer("/carpeta_segura/x/a.bin", &m, 100);
    ok = ok && leido && m == 3 && memcmp(leido, "uno", 3) == 0 && !ss_existe("/carpeta_segura/x/a.bin.tmp");
    free(leido);
    comprobar("escritura atómica: si no verifica, nada cambia", ok);
    // Rotación con 2 copias tras 4 guardados: archivo = 4, copias = 3 y 2.
    const char *v[4] = {"v1", "v2", "v3", "v4"};
    ok = true;
    for (int i = 0; i < 4; i++) ok = ok && ss_escribir_atomico("/carpeta_segura/x/b.bin", v[i], 2, nullptr, nullptr, 2);
    char r1[SS_RUTA_MAX], r2[SS_RUTA_MAX], r3[SS_RUTA_MAX];
    ss_ruta_copia("/carpeta_segura/x/b.bin", 1, r1, sizeof(r1));
    ss_ruta_copia("/carpeta_segura/x/b.bin", 2, r2, sizeof(r2));
    ss_ruta_copia("/carpeta_segura/x/b.bin", 3, r3, sizeof(r3));
    uint8_t *a0 = ss_leer("/carpeta_segura/x/b.bin", &m, 10), *a1 = ss_leer(r1, &m, 10), *a2 = ss_leer(r2, &m, 10);
    ok = ok && a0 && a1 && a2 && !memcmp(a0, "v4", 2) && !memcmp(a1, "v3", 2) && !memcmp(a2, "v2", 2) && !ss_existe(r3) &&
         strcmp(r1, "/carpeta_segura/x/backup/b.bin.1") == 0;
    free(a0);
    free(a1);
    free(a2);
    comprobar("copias rotativas: .1 la más reciente", ok);
    comprobar("borrar una carpeta entera", ss_borrar_arbol("/carpeta_segura/x") && !ss_existe("/carpeta_segura/x"));
    ss_borrar_carpeta_vacia("/carpeta_segura");
    comprobar("la \"tarjeta\" queda como estaba", !existe_en_disco(raiz, "/carpeta_segura"));
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        printf("Uso: prueba_cripto <carpeta temporal>\n");
        return 2;
    }
    if (!ss_fijar_raiz(argv[1])) {
        printf("La carpeta temporal tiene una ruta demasiado larga: %s\n", argv[1]);
        return 2;
    }
    // Las listas de Diagnóstico, en los dos idiomas: los textos y lo que se compara cambian con el idioma.
    const Idioma idiomas[] = {IDIOMA_ES, IDIOMA_EN};
    for (Idioma idi : idiomas) {
        idioma_poner(idi);
        printf("\n[%s]\n", idi == IDIOMA_EN ? "en inglés" : "en español");
        lista("Pruebas de cifrado (las mismas que en Diagnóstico)", PRUEBAS_CIFRADO, N_PRUEBAS_CIFRADO);
        lista("Velocidad de PBKDF2 (en la Pi; en el T-Deck será más lento)", PRUEBAS_PBKDF2, N_PRUEBAS_PBKDF2, 2);
        lista("Bóveda de prueba (la \"tarjeta\" es una carpeta temporal)", PRUEBAS_BOVEDA, N_PRUEBAS_BOVEDA);
    }
    idioma_poner(IDIOMA_ES);
    extras(argv[1]);
    printf("\n%s: %d pruebas, %d fallos\n", g_fallos ? "HAY FALLOS" : "TODO BIEN", g_pruebas, g_fallos);
    return g_fallos ? 1 : 0;
}
