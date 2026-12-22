// autoprueba.cpp — Pruebas de respuesta conocida, TRNG y bóveda de prueba (ver autoprueba.h).
// Todos los vectores se han comprobado también con otra implementación independiente
// (Python: hashlib y cryptography) antes de ponerlos aquí.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "autoprueba.h"
#include "basedatos.h"
#include "boveda.h"
#include "copia_antes.h"
#include "crypto.h"
#include "idioma.h"
#include "memoria.h"
#include "storage_seguro.h"
#include "textos.h"
#include "version.h"

// ---------------------------------------------------------------------------------
// Ayudas
// ---------------------------------------------------------------------------------
static int valor_hex(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static size_t hex(const char *s, uint8_t *out, size_t max)
{
    size_t n = 0;
    while (s && s[0] && s[1] && n < max) {
        int a = valor_hex(s[0]), b = valor_hex(s[1]);
        if (a < 0 || b < 0) break;
        out[n++] = (uint8_t)(a << 4 | b);
        s += 2;
    }
    return n;
}

// 103000 -> "103 000" · "103,000" (el separador de miles del idioma: en español, un espacio, como recomienda la RAE)
static const char *miles(uint32_t v, char *b, size_t n)
{
    const char m = idioma_separador_miles();
    if (v < 10000) snprintf(b, n, "%lu", (unsigned long)v);
    else if (v < 1000000) snprintf(b, n, "%lu%c%03lu", (unsigned long)(v / 1000), m, (unsigned long)(v % 1000));
    else snprintf(b, n, "%lu%c%03lu%c%03lu", (unsigned long)(v / 1000000), m, (unsigned long)(v / 1000 % 1000), m,
                  (unsigned long)(v % 1000));
    return b;
}

static void segundos(uint32_t ms, char *b, size_t n)
{
    snprintf(b, n, "%lu%c%02lu s", (unsigned long)(ms / 1000), idioma_coma_decimal(), (unsigned long)(ms % 1000 / 10));
}

// ---------------------------------------------------------------------------------
// SHA-256 (FIPS 180-2) y HMAC-SHA256 (RFC 4231)
// ---------------------------------------------------------------------------------
static bool probar_sha(const char *msg, const char *esperado)
{
    uint8_t h[HASH_TAM], e[HASH_TAM];
    return hex(esperado, e, sizeof(e)) == HASH_TAM && sha256(msg, strlen(msg), h) && memcmp(h, e, HASH_TAM) == 0;
}

static bool t_sha_abc(char *, size_t)
{
    return probar_sha("abc", "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
}

static bool t_sha_448(char *, size_t)
{
    return probar_sha("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq",
                      "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
}

static bool probar_hmac(const void *k, size_t nk, const char *msg, const char *esperado)
{
    uint8_t h[HASH_TAM], e[HASH_TAM];
    return hex(esperado, e, sizeof(e)) == HASH_TAM && hmac_sha256(k, nk, msg, strlen(msg), h) &&
           memcmp(h, e, HASH_TAM) == 0;
}

static bool t_hmac_1(char *, size_t)
{
    uint8_t k[20];
    memset(k, 0x0b, sizeof(k));
    return probar_hmac(k, sizeof(k), NO_T("Hi There"), "b0344c61d8db38535ca8afceaf0bf12b881dc200c9833da726e9376c2e32cff7");
}

static bool t_hmac_2(char *, size_t)
{
    return probar_hmac(NO_T("Jefe"), 4, NO_T("what do ya want for nothing?"),
                       "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843");
}

// ---------------------------------------------------------------------------------
// AES-256-GCM: NIST CAVP (gcmEncryptExtIV256) y los casos 13-16 de la especificación
// de GCM (McGrew y Viega) que publica el NIST.
// ---------------------------------------------------------------------------------
struct VecGcm { const char *k, *iv, *p, *a, *c, *t; };

static const VecGcm GCM_CAVP_VACIO = {
    "b52c505a37d78eda5dd34f20c22540ea1b58963cf8e5bf8ffa85f9f2492505b4", "516c33929df5a3284ff463d7",
    "", "", "", "bdc1ac884d332457a1d2664f168c76f0"};
static const VecGcm GCM_CAVP_16 = {
    "31bdadd96698c204aa9ce1448ea94ae1fb4a9a0b3c9d773b51bb1822666b8f22", "0d18e06c7c725ac9e362e1ce",
    "2db5168e932556f8089a0622981d017d", "", "fa4362189661d163fcd6a56d8bf0405a",
    "d636ac1bbedd5cc3ee727dc2ab4a9489"};
static const VecGcm GCM_CAVP_AAD = {
    "78dc4e0aaf52d935c3c01eea57428f00ca1fd475f5da86a49c8dd73d68c8e223", "d79cf22d504cc793c3fb6c8a",
    "", "b96baa8c1c75a671bfb2d08d06be5f36", "", "3e5d486aa2e30b22e040b85723a06e76"};
static const VecGcm GCM_CAVP_16_AAD = {
    "92e11dcdaa866f5ce790fd24501f92509aacf4cb8b1339d50c9c1240935dd08b", "ac93a1a6145299bde902f21a",
    "2d71bcfa914e4ac045b2aa60955fad24", "1e0889016f67601c8ebea4943bc23ad6",
    "8995ae2e6df3dbf96fac7b7137bae67f", "eca5aa77d51d4a0a14d9c51e1da474ab"};

#define K_FEFF "feffe9928665731c6d6a8f9467308308feffe9928665731c6d6a8f9467308308"
#define P_D931 "d9313225f88406e5a55909c5aff5269a86a7a9531534f7da2e4c303d8a318a72" \
               "1c3c0c95956809532fcf0e2449a6b525b16aedf5aa0de657ba637b39"
#define C_522D "522dc1f099567d07f47f37a32a84427d643a8cdcbfe5c0c97598a2bd2555d1aa" \
               "8cb08e48590dbb3da7b08b1056828838c5f61e6393ba7a0abcc9f662"
static const VecGcm GCM_13 = {
    "0000000000000000000000000000000000000000000000000000000000000000", "000000000000000000000000",
    "", "", "", "530f8afbc74536b9a963b4f1c4cb738b"};
static const VecGcm GCM_14 = {
    "0000000000000000000000000000000000000000000000000000000000000000", "000000000000000000000000",
    "00000000000000000000000000000000", "", "cea7403d4d606b6e074ec5d3baf39d18",
    "d0d1c8a799996bf0265b98b5d48ab919"};
static const VecGcm GCM_15 = {K_FEFF, "cafebabefacedbaddecaf888", P_D931 "1aafd255", "", C_522D "898015ad",
                              "b094dac5d93471bdec1a502270e3cc6c"};
static const VecGcm GCM_16 = {K_FEFF, "cafebabefacedbaddecaf888", P_D931, "feedfacedeadbeeffeedfacedeadbeefabaddad2",
                              C_522D, "76fc6ece0f4e1768cddf8853bb2d551b"};

struct GcmBytes {
    uint8_t k[32], iv[12], p[64], a[32], c[64], t[16];
    size_t np, na, nc;
};

static bool decodificar(const VecGcm &v, GcmBytes *g)
{
    g->np = hex(v.p, g->p, sizeof(g->p));
    g->na = hex(v.a, g->a, sizeof(g->a));
    g->nc = hex(v.c, g->c, sizeof(g->c));
    return hex(v.k, g->k, 32) == 32 && hex(v.iv, g->iv, 12) == 12 && hex(v.t, g->t, 16) == 16 &&
           g->nc == g->np && strlen(v.p) == 2 * g->np;
}

static bool probar_gcm(const VecGcm &v)
{
    GcmBytes g;
    uint8_t out[64], tag[16], vuelta[64];
    if (!decodificar(v, &g)) return false;
    // Cifrar: mismo texto cifrado y misma etiqueta que el vector.
    if (!gcm_cifrar(g.k, g.iv, g.a, g.na, g.p, g.np, out, tag)) return false;
    if (memcmp(out, g.c, g.nc) != 0 || memcmp(tag, g.t, 16) != 0) return false;
    // Descifrar: vuelve el texto original.
    if (!gcm_descifrar(g.k, g.iv, g.a, g.na, g.c, g.nc, g.t, vuelta) || memcmp(vuelta, g.p, g.np) != 0) return false;
    // Y con la etiqueta cambiada, se rechaza.
    g.t[15] ^= 0x80;
    return !gcm_descifrar(g.k, g.iv, g.a, g.na, g.c, g.nc, g.t, vuelta);
}

static bool t_gcm_cavp_vacio(char *, size_t) { return probar_gcm(GCM_CAVP_VACIO); }
static bool t_gcm_cavp_16(char *, size_t) { return probar_gcm(GCM_CAVP_16); }
static bool t_gcm_cavp_aad(char *, size_t) { return probar_gcm(GCM_CAVP_AAD); }
static bool t_gcm_cavp_16_aad(char *, size_t) { return probar_gcm(GCM_CAVP_16_AAD); }
static bool t_gcm_13(char *, size_t) { return probar_gcm(GCM_13); }
static bool t_gcm_14(char *, size_t) { return probar_gcm(GCM_14); }
static bool t_gcm_15(char *, size_t) { return probar_gcm(GCM_15); }
static bool t_gcm_16(char *, size_t) { return probar_gcm(GCM_16); }

// Cambiar un solo bit del texto cifrado, de la AAD, del nonce, de la etiqueta o de la
// clave: el descifrado debe fallar siempre y no entregar nada.
static bool t_gcm_alterado(char *d, size_t n)
{
    int rechazos = 0;
    for (int caso = 0; caso < 5; caso++) {
        GcmBytes g;
        uint8_t vuelta[64];
        if (!decodificar(GCM_16, &g)) return false;
        switch (caso) {
        case 0: g.c[10] ^= 0x01; break;
        case 1: g.a[3] ^= 0x10; break;
        case 2: g.iv[11] ^= 0x01; break;
        case 3: g.t[0] ^= 0x01; break;
        default: g.k[31] ^= 0x01; break;
        }
        memset(vuelta, 0xAA, sizeof(vuelta));
        bool abre = gcm_descifrar(g.k, g.iv, g.a, g.na, g.c, g.nc, g.t, vuelta);
        bool nada = true;
        for (size_t i = 0; i < g.nc; i++) nada = nada && vuelta[i] == 0;
        if (!abre && nada) rechazos++;
    }
    snprintf(d, n, TXT(DE_5_ALTERACIONES_RECHAZADAS), rechazos);
    return rechazos == 5;
}

// 200 KB en la PSRAM (como la base de datos de la Fase 4 y la Bóveda USB).
static bool t_gcm_psram(char *d, size_t n)
{
    const size_t TAM = 200 * 1024;
    uint8_t *a = (uint8_t *)mem_datos(TAM), *b = (uint8_t *)mem_datos(TAM), *c = (uint8_t *)mem_datos(TAM);
    uint8_t k[CLAVE_TAM], iv[NONCE_TAM], tag[TAG_TAM];
    bool ok = a && b && c && trng_llenar(k, sizeof(k)) && trng_llenar(iv, sizeof(iv));
    uint32_t t = 0;
    if (ok) {
        for (size_t i = 0; i < TAM; i++) a[i] = (uint8_t)(i * 31 + 7);
        uint32_t t0 = cripto_ms();
        ok = gcm_cifrar(k, iv, "aad", 3, a, TAM, b, tag);
        t = cripto_ms() - t0;
        ok = ok && gcm_descifrar(k, iv, "aad", 3, b, TAM, tag, c) && memcmp(a, c, TAM) == 0;
        b[TAM / 2] ^= 0x04;
        ok = ok && !gcm_descifrar(k, iv, "aad", 3, b, TAM, tag, c);
    }
    cripto_borrar(k, sizeof(k));
    free(a);
    free(b);
    free(c);
    if (ok) snprintf(d, n, NO_T("%lu KB/s"), (unsigned long)(200u * 1000u / (t ? t : 1)));
    return ok;
}

// ---------------------------------------------------------------------------------
// PBKDF2-HMAC-SHA256 (RFC 7914 §11) y HKDF-SHA256 (RFC 5869)
// ---------------------------------------------------------------------------------
static bool probar_pbkdf2(const char *p, const char *s, uint32_t c, const char *esperado, char *d, size_t n)
{
    uint8_t out[64], e[64];
    size_t ne = hex(esperado, e, sizeof(e));
    uint32_t t0 = cripto_ms();
    bool ok = ne == 64 && pbkdf2_sha256(p, strlen(p), s, strlen(s), c, out, ne) && memcmp(out, e, ne) == 0;
    uint32_t t = cripto_ms() - t0;
    if (t >= 100) segundos(t, d, n);
    return ok;
}

static bool t_pbkdf2_1(char *d, size_t n)
{
    return probar_pbkdf2("passwd", "salt", 1,
                         "55ac046e56e3089fec1691c22544b605f94185216dde0465e68b9d57c20dacbc"
                         "49ca9cccf179b645991664b39d77ef317c71b845b1e30bd509112041d3a19783", d, n);
}

static bool t_pbkdf2_80000(char *d, size_t n)
{
    return probar_pbkdf2(NO_T("Password"), NO_T("NaCl"), 80000,
                         "4ddcd8f60b98be21830cee5ef22701f9641a4418d04c0414aeff08876b34ab56"
                         "a1d425a1225833549adb841b51c9b3176a272bdebba1d078478f62b397f33c8d", d, n);
}

static bool probar_hkdf(const uint8_t *ikm, size_t ni, const uint8_t *sal, size_t ns, const uint8_t *info,
                        size_t nf, const char *esperado)
{
    uint8_t o[82], e[82];
    size_t ne = hex(esperado, e, sizeof(e));
    return ne > 0 && hkdf_sha256(ns ? sal : nullptr, ns, ikm, ni, info, nf, o, ne) && memcmp(o, e, ne) == 0;
}

static bool t_hkdf_1(char *, size_t)
{
    uint8_t ikm[22], sal[13], info[10];
    memset(ikm, 0x0b, sizeof(ikm));
    for (int i = 0; i < 13; i++) sal[i] = (uint8_t)i;
    for (int i = 0; i < 10; i++) info[i] = (uint8_t)(0xf0 + i);
    return probar_hkdf(ikm, 22, sal, 13, info, 10,
                       "3cb25f25faacd57a90434f64d0362f2a2d2d0a90cf1a5a4c5db02d56ecc4c5bf34007208d5b887185865");
}

static bool t_hkdf_2(char *, size_t)
{
    uint8_t ikm[80], sal[80], info[80];
    for (int i = 0; i < 80; i++) {
        ikm[i] = (uint8_t)i;
        sal[i] = (uint8_t)(0x60 + i);
        info[i] = (uint8_t)(0xb0 + i);
    }
    return probar_hkdf(ikm, 80, sal, 80, info, 80,
                       "b11e398dc80327a1c8e7f78c596a49344f012eda2d4efad8a050cc4c19afa97c"
                       "59045a99cac7827271cb41c65e590e09da3275600c2f09b8367793a9aca3db71"
                       "cc30c58179ec3e87c14c01d5c1f3434f1d87");
}

static bool t_hkdf_3(char *, size_t)
{
    uint8_t ikm[22];
    memset(ikm, 0x0b, sizeof(ikm));
    return probar_hkdf(ikm, 22, nullptr, 0, nullptr, 0,
                       "8da4e775a563c18f715f802a063c5a31b8a11f5c5ee1879ec3454e5f3c738d2d9d201395faa4b61a96c8");
}

// X25519 (RFC 7748), para las grabaciones con clave pública (V8). Las 1 000 vueltas de §5.2 tardarían demasiado
// aquí: se hacen en la Pi (pruebas/prueba_cripto.cpp).
static bool probar_x25519(const char *k, const char *u, const char *esperado, char *d, size_t n)
{
    uint8_t kk[X25519_TAM], uu[X25519_TAM], e[X25519_TAM], o[X25519_TAM];
    bool ok = hex(k, kk, sizeof(kk)) == X25519_TAM && hex(u, uu, sizeof(uu)) == X25519_TAM &&
              hex(esperado, e, sizeof(e)) == X25519_TAM;
    uint32_t t0 = cripto_ms();
    ok = ok && x25519(kk, uu, o) && memcmp(o, e, X25519_TAM) == 0;
    if (ok) snprintf(d, n, NO_T("%lu ms"), (unsigned long)(cripto_ms() - t0));
    return ok;
}

static bool t_x25519_1(char *d, size_t n)
{
    return probar_x25519("a546e36bf0527c9d3b16154b82465edd62144c0ac1fc5a18506a2244ba449ac4",
                         "e6db6867583030db3594c1a424b15f7c726624ec26b3353b10a903a6d0ab1c4c",
                         "c3da55379de9c6908e94ea4df28d084f32eccf03491c71f754b4075577a28552", d, n);
}

static bool t_x25519_2(char *d, size_t n)
{
    return probar_x25519("4b66e9d4d1b4673c5ad22691957d6af5c11b6421e0ea01d42ca4169e7918ba0d",
                         "e5210f12786811d3f4b7959d0538ae2c31dbe7106fc03c3efc4cd549c715a493",
                         "95cbde9476e8907d7aade45cb4b873f88b595a68799fa152e6f8f7647aac7957", d, n);
}

static bool t_x25519_6_1(char *, size_t)
{
    uint8_t a[X25519_TAM], b[X25519_TAM], pa[X25519_TAM], pb[X25519_TAM], ea[X25519_TAM], eb[X25519_TAM],
        es[X25519_TAM], s1[X25519_TAM], s2[X25519_TAM];
    bool ok = hex("77076d0a7318a57d3c16c17251b26645df4c2f87ebc0992ab177fba51db92c2a", a, 32) == 32 &&
              hex("5dab087e624a8a4b79e17f8b83800ee66f3bb1292618b6fd1c2f8b27ff88e0eb", b, 32) == 32 &&
              hex("8520f0098930a754748b7ddcb43ef75a0dbf3a0d26381af4eba4a98eaa9b4e6a", ea, 32) == 32 &&
              hex("de9edb7d7b7dc1b4d35b61c2ece435373f8343c85b78674dadfc7e146f882b4f", eb, 32) == 32 &&
              hex("4a5d9d5ba4ce2de1728e3bf480350f25e07e21c947d19e3376f09b3c1e161742", es, 32) == 32;
    ok = ok && x25519_publica(a, pa) && memcmp(pa, ea, 32) == 0 && x25519_publica(b, pb) && memcmp(pb, eb, 32) == 0 &&
         x25519(a, pb, s1) && x25519(b, pa, s2) && memcmp(s1, es, 32) == 0 && memcmp(s2, es, 32) == 0;
    return ok;
}

static bool t_x25519_vuelta(char *d, size_t n)
{
    return probar_x25519("0900000000000000000000000000000000000000000000000000000000000000",
                         "0900000000000000000000000000000000000000000000000000000000000000",
                         "422c8e7a6227d7bca1350b3e2bb7279f7897b87bb6854b783c60e80311ae3079", d, n);
}

// Una pública de orden pequeño (u = 0): el secreto saldría todo ceros. x25519 tiene que negarse (y dejar 'o' a 0).
static bool t_x25519_orden_pequeno(char *, size_t)
{
    uint8_t k[X25519_TAM], u[X25519_TAM] = {0}, o[X25519_TAM];
    memset(k, 0x77, sizeof(k));
    memset(o, 0xAA, sizeof(o));
    bool ok = !x25519(k, u, o);
    uint8_t x = 0;
    for (int i = 0; i < X25519_TAM; i++) x |= o[i];
    return ok && x == 0;
}

// Código de recuperación: base32 RFC 4648 (comprobado con base64.b32encode de Python).
static bool t_codigo_rec(char *, size_t)
{
    uint8_t b[16];
    char txt[CODIGO_REC_TXT], norm[CODIGO_REC_NORM];
    for (int i = 0; i < 16; i++) b[i] = (uint8_t)i;
    codigo_rec_formatear(b, txt);
    bool ok = strcmp(txt, NO_T("AAAQE-AYEAU-DAOCA-JBIFQ-YDIOB")) == 0;
    memset(b, 0xFF, sizeof(b));
    codigo_rec_formatear(b, txt);
    ok = ok && strcmp(txt, "77777-77777-77777-77777-77777") == 0;
    // Tecleado a mano: minúsculas, espacios, un 0 por una O; y entradas no válidas.
    ok = ok && codigo_rec_normalizar(NO_T("aaaqe ayeau da0ca jbifq ydiob"), norm) &&
         strcmp(norm, NO_T("AAAQEAYEAUDAOCAJBIFQYDIOB")) == 0;
    ok = ok && !codigo_rec_normalizar(NO_T("AAAQE-AYEAU-DAOCA-JBIFQ-YDIO"), norm);    // 24
    ok = ok && !codigo_rec_normalizar(NO_T("AAAQE-AYEAU-DAOCA-JBIFQ-YDIO9"), norm);   // 9 no vale
    ok = ok && !codigo_rec_normalizar(NO_T("AAAQE-AYEAU-DAOCA-JBIFQ-YDIOBB"), norm);  // 26
    // Uno nuevo del TRNG: formato correcto y distinto del siguiente.
    char otro[CODIGO_REC_TXT];
    ok = ok && codigo_rec_generar(txt) && codigo_rec_generar(otro) && strlen(txt) == 29 &&
         txt[5] == '-' && txt[11] == '-' && txt[17] == '-' && txt[23] == '-' &&
         codigo_rec_normalizar(txt, norm) && strcmp(txt, otro) != 0;
    cripto_borrar(txt, sizeof(txt));
    cripto_borrar(otro, sizeof(otro));
    cripto_borrar(norm, sizeof(norm));
    return ok;
}

// ---------------------------------------------------------------------------------
// TRNG: pruebas estadísticas de FIPS 140-2 (4.9.1) sobre 20 000 bits.
// No demuestran que sea aleatorio de verdad (un buen pseudoaleatorio también las pasa),
// pero detectan un generador roto, atascado o sesgado.
// ---------------------------------------------------------------------------------
static uint8_t s_muestra[2500];
static bool s_muestra_ok = false;

static bool t_trng_monobit(char *d, size_t n)
{
    s_muestra_ok = trng_llenar(s_muestra, sizeof(s_muestra));
    if (!s_muestra_ok) {
        snprintf(d, n, TXT(EL_TRNG_NO_RESPONDE));
        return false;
    }
    uint32_t unos = 0;
    for (size_t i = 0; i < sizeof(s_muestra); i++) unos += (uint32_t)__builtin_popcount(s_muestra[i]);
    char b[16];
    snprintf(d, n, TXT(UNOS_DE_20_000), miles(unos, b, sizeof(b)));
    return unos > 9725 && unos < 10275;
}

static bool t_trng_poker(char *d, size_t n)
{
    if (!s_muestra_ok) return false;
    uint32_t f[16] = {0};
    for (size_t i = 0; i < sizeof(s_muestra); i++) {
        f[s_muestra[i] >> 4]++;
        f[s_muestra[i] & 15]++;
    }
    double suma = 0;
    for (int i = 0; i < 16; i++) suma += (double)f[i] * f[i];
    double x = 16.0 / 5000.0 * suma - 5000.0;
    int x10 = (int)(x * 10 + 0.5);
    snprintf(d, n, "X = %d,%d", x10 / 10, x10 % 10);
    return x > 2.16 && x < 46.17;
}

static uint32_t s_rachas[2][7];
static uint32_t s_racha_max = 0;

static void contar_rachas()
{
    memset(s_rachas, 0, sizeof(s_rachas));
    s_racha_max = 0;
    int actual = -1;
    uint32_t largo = 0;
    for (size_t i = 0; i < sizeof(s_muestra) * 8; i++) {
        int bit = (s_muestra[i / 8] >> (7 - i % 8)) & 1;
        if (bit == actual) {
            largo++;
            continue;
        }
        if (actual >= 0) s_rachas[actual][largo < 6 ? largo : 6]++;
        if (largo > s_racha_max) s_racha_max = largo;
        actual = bit;
        largo = 1;
    }
    s_rachas[actual][largo < 6 ? largo : 6]++;
    if (largo > s_racha_max) s_racha_max = largo;
}

static bool t_trng_rachas(char *d, size_t n)
{
    if (!s_muestra_ok) return false;
    static const uint16_t MIN[7] = {0, 2315, 1114, 527, 240, 103, 103};
    static const uint16_t MAX[7] = {0, 2685, 1386, 723, 384, 209, 209};
    contar_rachas();
    int bien = 0;
    for (int b = 0; b < 2; b++)
        for (int l = 1; l <= 6; l++)
            if (s_rachas[b][l] >= MIN[l] && s_rachas[b][l] <= MAX[l]) bien++;
    snprintf(d, n, TXT(DE_12_INTERVALOS), bien);
    return bien == 12;
}

static bool t_trng_racha_larga(char *d, size_t n)
{
    if (!s_muestra_ok) return false;
    contar_rachas();
    snprintf(d, n, TXT(LA_MAS_LARGA_BITS), (unsigned long)s_racha_max);
    return s_racha_max < 26;
}

static bool t_trng_distintas(char *, size_t)
{
    uint8_t a[32], b[32];
    bool ok = s_muestra_ok && trng_llenar(a, sizeof(a)) && trng_llenar(b, sizeof(b)) &&
              memcmp(a, b, 32) != 0 && memcmp(a, s_muestra, 32) != 0 && memcmp(b, s_muestra, 32) != 0;
    cripto_borrar(a, sizeof(a));
    cripto_borrar(b, sizeof(b));
    cripto_borrar(s_muestra, sizeof(s_muestra));
    return ok;
}

const Prueba PRUEBAS_CIFRADO[] = {
    {TX_SHA_256_ABC_FIPS_180_2, 0, t_sha_abc},
    {TX_SHA_256_DE_448_BITS_FIPS_180_2, 0, t_sha_448},
    {TX_HMAC_SHA256_RFC_4231_CASO_1, 0, t_hmac_1},
    {TX_HMAC_SHA256_RFC_4231_CASO_2, 0, t_hmac_2},
    {TX_AES_256_GCM_NIST_CAVP_SIN_DATOS, 0, t_gcm_cavp_vacio},
    {TX_AES_256_GCM_NIST_CAVP_16_BYTES, 0, t_gcm_cavp_16},
    {TX_AES_256_GCM_NIST_CAVP_SOLO_AAD, 0, t_gcm_cavp_aad},
    {TX_AES_256_GCM_NIST_CAVP_16_BYTES_2, 0, t_gcm_cavp_16_aad},
    {TX_AES_256_GCM_NIST_GCM_CASO_13, 0, t_gcm_13},
    {TX_AES_256_GCM_NIST_GCM_CASO_14, 0, t_gcm_14},
    {TX_AES_256_GCM_NIST_GCM_CASO_15, 0, t_gcm_15},
    {TX_AES_256_GCM_NIST_GCM_CASO_16_AAD, 0, t_gcm_16},
    {TX_AES_256_GCM_RECHAZA_DATOS, 0, t_gcm_alterado},
    {TX_AES_256_GCM_CON_200_KB_EN_LA, PR_LENTA, t_gcm_psram},
    {TX_PBKDF2_SHA256_RFC_7914_11_C_1, 0, t_pbkdf2_1},
    {TX_PBKDF2_SHA256_RFC_7914_11_C_80, PR_LENTA, t_pbkdf2_80000},
    {TX_HKDF_SHA256_RFC_5869_CASO_1, 0, t_hkdf_1},
    {TX_HKDF_SHA256_RFC_5869_CASO_2, 0, t_hkdf_2},
    {TX_HKDF_SHA256_RFC_5869_CASO_3, 0, t_hkdf_3},
    {TX_X25519_RFC_7748_5_2_CASO_1, 0, t_x25519_1},
    {TX_X25519_RFC_7748_5_2_CASO_2, 0, t_x25519_2},
    {TX_X25519_RFC_7748_6_1_ALICIA_Y_BEATRIZ, 0, t_x25519_6_1},
    {TX_X25519_RFC_7748_5_2_UNA_VUELTA, 0, t_x25519_vuelta},
    {TX_X25519_RECHAZA_PUNTO_DE_ORDEN_PEQUENO, 0, t_x25519_orden_pequeno},
    {TX_CODIGO_DE_RECUPERACION_BASE32, 0, t_codigo_rec},
    {TX_TRNG_MONOBIT_FIPS_140_2, 0, t_trng_monobit},
    {TX_TRNG_POKER_FIPS_140_2, 0, t_trng_poker},
    {TX_TRNG_RACHAS_FIPS_140_2, 0, t_trng_rachas},
    {TX_TRNG_RACHA_LARGA_FIPS_140_2, 0, t_trng_racha_larga},
    {TX_TRNG_MUESTRAS_SIEMPRE_DISTINTAS, 0, t_trng_distintas},
};
const size_t N_PRUEBAS_CIFRADO = sizeof(PRUEBAS_CIFRADO) / sizeof(PRUEBAS_CIFRADO[0]);

// ---------------------------------------------------------------------------------
// PBKDF2: velocidad y N calibrado (~2-3 s en el T-Deck)
// ---------------------------------------------------------------------------------
static uint32_t s_n_calibrado = 0;

static bool t_pb_medir(char *d, size_t n)
{
    uint32_t vel = 0, N = 0;
    s_n_calibrado = 0;
    if (!pbkdf2_calibrar(PBKDF2_OBJETIVO_MS, &vel, &N)) return false;
    s_n_calibrado = N;
    char a[16], b[16];
    snprintf(d, n, TXT(POR_SEGUNDO_N), miles(vel, a, sizeof(a)), miles(N, b, sizeof(b)));
    return vel > 0;
}

static bool t_pb_comprobar(char *d, size_t n)
{
    if (!s_n_calibrado) return false;
    static const char PWD[] = NO_T("contraseña de prueba");
    uint8_t sal[SAL_TAM], out[CLAVE_TAM];
    memset(sal, 0x33, sizeof(sal));
    uint32_t t0 = cripto_ms();
    bool ok = pbkdf2_sha256(PWD, sizeof(PWD) - 1, sal, sizeof(sal), s_n_calibrado, out, sizeof(out));
    uint32_t t = cripto_ms() - t0;
    cripto_borrar(out, sizeof(out));
    char s[16];
    segundos(t, s, sizeof(s));
    snprintf(d, n, TXT(TARDO_BIEN_ENTRE_2_Y_3_S), s);
    return ok && t >= 2000 && t <= 3000;
}

const Prueba PRUEBAS_PBKDF2[] = {
    {TX_MEDIR_LA_VELOCIDAD_DE_PBKDF2, PR_LENTA | PR_CRITICA, t_pb_medir},
    {TX_COMPROBAR_EL_TIEMPO_CON_ESE_N, PR_LENTA, t_pb_comprobar},
};
const size_t N_PRUEBAS_PBKDF2 = sizeof(PRUEBAS_PBKDF2) / sizeof(PRUEBAS_PBKDF2[0]);

// ---------------------------------------------------------------------------------
// Bóveda de prueba en la SD (datos FALSOS) en /carpeta_segura/prueba_diag/
// ---------------------------------------------------------------------------------
#define DIR_P DIR_PRUEBA_BOVEDA
static const char RUTA_CLAVES[] = DIR_P "/" ARCHIVO_CLAVES;
static const char RUTA_COPIA[] = DIR_P "/" ARCHIVO_CLAVES_COPIA;
static const char RUTA_DATOS[] = DIR_P "/" ARCHIVO_DATOS;
static const uint32_t ITER_PRUEBA = 2000;   // reducido: la real usa el N calibrado

static const char PWD1[] = NO_T("caballo grapa bateria correcta");
static const char PWD2[] = NO_T("otra frase de prueba distinta");
static const char COAC[] = NO_T("codigo de coaccion de prueba");
static const char PREG[] = NO_T("¿Pregunta de prueba?");
static const char RESP[] = NO_T("respuesta de prueba");
static const uint8_t MAC_FALSA[6] = {0x02, 0x00, 0x00, 0x00, 0x00, 0x01};

static struct {
    bool preparada, habia_carpeta;
    CabeceraClaves cab;
    uint8_t dek[CLAVE_TAM];
    char codigo[CODIGO_REC_TXT];
} B;

static bool derivar(const CabeceraClaves &c, const uint8_t sal[SAL_TAM], const char *s, uint8_t k[CLAVE_TAM])
{
    return cab_derivar(c, sal, s, strlen(s), k);
}

static ResultadoClave intento(const CabeceraClaves &c, const char *entrada, uint8_t dek[CLAVE_TAM])
{
    uint8_t k[CLAVE_TAM];
    ResultadoClave r = CLAVE_MAL;
    memset(dek, 0xAA, CLAVE_TAM);
    if (derivar(c, c.sal_m, entrada, k)) r = cab_abrir(c, k, dek);
    cripto_borrar(k, sizeof(k));
    return r;
}

static bool todo_ceros(const uint8_t *p, size_t n)
{
    uint8_t o = 0;
    for (size_t i = 0; i < n; i++) o |= p[i];
    return o == 0;
}

static bool abre_con_codigo(const CabeceraClaves &c, const char *tecleado)
{
    char norm[CODIGO_REC_NORM];
    uint8_t k[CLAVE_TAM], dek[CLAVE_TAM];
    bool ok = codigo_rec_normalizar(tecleado, norm) && cab_derivar(c, c.sal_r, norm, 25, k) &&
              cab_abrir_recuperacion(c, k, dek) && cripto_iguales(dek, B.dek, CLAVE_TAM);
    cripto_borrar(norm, sizeof(norm));
    cripto_borrar(k, sizeof(k));
    cripto_borrar(dek, sizeof(dek));
    return ok;
}

static bool b_preparar(char *d, size_t n)
{
    cripto_borrar(&B, sizeof(B));
    B.habia_carpeta = ss_es_carpeta(CARPETA_SEGURA);
    ss_borrar_arbol(DIR_P);   // restos de una prueba interrumpida
    B.preparada = ss_crear_carpeta(DIR_P) && ss_es_carpeta(DIR_P);
    snprintf(d, n, "%s", B.preparada ? DIR_P "/" : TXT(NO_SE_PUEDE_ESCRIBIR_EN_LA_SD));
    return B.preparada;
}

static bool b_crear(char *d, size_t n)
{
    uint8_t k[CLAVE_TAM];
    char norm[CODIGO_REC_NORM];
    bool ok = trng_llenar(B.dek, CLAVE_TAM) && cab_nueva(&B.cab, ITER_PRUEBA) &&
              derivar(B.cab, B.cab.sal_m, PWD1, k) && cab_envolver_maestra(&B.cab, k, B.dek) &&
              codigo_rec_generar(B.codigo) && codigo_rec_normalizar(B.codigo, norm) &&
              cab_derivar(B.cab, B.cab.sal_r, norm, 25, k) && cab_envolver_recuperacion(&B.cab, k, B.dek) &&
              derivar(B.cab, B.cab.sal_m, COAC, k) && cab_poner_coaccion(&B.cab, k) &&
              cab_preparar_pregunta(&B.cab, 0, PREG) && derivar(B.cab, B.cab.pregunta[0].sal, RESP, k);
    if (ok) {
        cab_fijar_respuesta(&B.cab, 0, k);
        cab_poner_mac(&B.cab, MAC_FALSA);
        ok = cab_guardar(DIR_P, &B.cab, B.dek);
    }
    cripto_borrar(k, sizeof(k));
    cripto_borrar(norm, sizeof(norm));
    ok = ok && ss_tamano(RUTA_CLAVES) == CAB_TAM && ss_tamano(RUTA_COPIA) == CAB_TAM;
    char b[16];
    snprintf(d, n, TXT(PRINCIPAL_Y_COPIA_N_REDUCIDO), miles(ITER_PRUEBA, b, sizeof(b)));
    return ok;
}

static bool b_abrir(char *, size_t)
{
    CabeceraClaves c;
    uint8_t origen = 9, dek[CLAVE_TAM];
    bool ok = cab_cargar(DIR_P, &c, &origen) && origen == 0 && intento(c, PWD1, dek) == CLAVE_OK &&
              cripto_iguales(dek, B.dek, CLAVE_TAM) && cab_comprobar_hmac(c, dek) &&
              memcmp(c.mac, MAC_FALSA, 6) == 0 && c.num_preguntas == 1 && strcmp(c.pregunta[0].texto, PREG) == 0;
    cripto_borrar(dek, sizeof(dek));
    return ok;
}

static bool b_mal(char *, size_t)
{
    CabeceraClaves c;
    uint8_t dek[CLAVE_TAM];
    bool ok = cab_cargar(DIR_P, &c, nullptr) && intento(c, NO_T("caballo grapa bateria correctA"), dek) == CLAVE_MAL &&
              todo_ceros(dek, CLAVE_TAM) && intento(c, "", dek) == CLAVE_MAL;
    cripto_borrar(dek, sizeof(dek));
    return ok;
}

static bool b_coaccion(char *d, size_t n)
{
    CabeceraClaves c;
    uint8_t dek[CLAVE_TAM];
    bool ok = cab_cargar(DIR_P, &c, nullptr) && intento(c, COAC, dek) == CLAVE_COACCION && todo_ceros(dek, CLAVE_TAM);
    snprintf(d, n, TXT(SE_RECONOCE_Y_NO_DA_LA_CLAVE));
    return ok;
}

static bool b_recuperacion(char *, size_t)
{
    CabeceraClaves c;
    char tecleado[CODIGO_REC_TXT];
    // Como se copiaría del papel: en minúsculas y con espacios.
    for (size_t i = 0; i < sizeof(tecleado); i++) {
        char ch = B.codigo[i];
        tecleado[i] = ch == '-' ? ' ' : ((ch >= 'A' && ch <= 'Z') ? (char)(ch - 'A' + 'a') : ch);
    }
    char malo[CODIGO_REC_TXT];
    memcpy(malo, B.codigo, sizeof(malo));
    malo[0] = malo[0] == 'A' ? 'B' : 'A';
    bool ok = cab_cargar(DIR_P, &c, nullptr) && abre_con_codigo(c, tecleado) && !abre_con_codigo(c, malo);
    cripto_borrar(tecleado, sizeof(tecleado));
    cripto_borrar(malo, sizeof(malo));
    return ok;
}

static bool b_pregunta(char *, size_t)
{
    CabeceraClaves c;
    uint8_t h[HASH_TAM];
    bool ok = cab_cargar(DIR_P, &c, nullptr) && derivar(c, c.pregunta[0].sal, RESP, h) &&
              cab_comprobar_respuesta(c, 0, h) && derivar(c, c.pregunta[0].sal, NO_T("otra respuesta"), h) &&
              !cab_comprobar_respuesta(c, 0, h);
    cripto_borrar(h, sizeof(h));
    return ok;
}

static bool b_cambiar(char *d, size_t n)
{
    uint8_t k[CLAVE_TAM], dek[CLAVE_TAM];
    CabeceraClaves c;
    char norm[CODIGO_REC_TXT];
    memcpy(norm, B.codigo, sizeof(norm));
    bool ok = cab_nueva_sal_maestra(&B.cab) && derivar(B.cab, B.cab.sal_m, PWD2, k) &&
              cab_envolver_maestra(&B.cab, k, B.dek) && cab_guardar(DIR_P, &B.cab, B.dek) &&
              cab_cargar(DIR_P, &c, nullptr) && intento(c, PWD1, dek) == CLAVE_MAL &&
              intento(c, PWD2, dek) == CLAVE_OK && cripto_iguales(dek, B.dek, CLAVE_TAM) &&
              intento(c, COAC, dek) == CLAVE_MAL && abre_con_codigo(c, norm) && cab_comprobar_hmac(c, B.dek);
    cripto_borrar(k, sizeof(k));
    cripto_borrar(dek, sizeof(dek));
    cripto_borrar(norm, sizeof(norm));
    snprintf(d, n, TXT(LA_VIEJA_YA_NO_ABRE_LA_DEK_NO));
    return ok;
}

static bool b_copia(char *d, size_t n)
{
    size_t m = 0;
    uint8_t *b = ss_leer(RUTA_CLAVES, &m, 2 * CAB_TAM);
    CabeceraClaves c;
    uint8_t origen = 9, origen2 = 9, dek[CLAVE_TAM];
    bool ok = b && m == CAB_TAM;
    if (ok) {
        b[300] ^= 0x40;   // un bit dañado en la principal
        ok = ss_escribir_atomico(RUTA_CLAVES, b, m, nullptr, nullptr, 0);
    }
    free(b);
    ok = ok && cab_cargar(DIR_P, &c, &origen) && origen == 1 && intento(c, PWD2, dek) == CLAVE_OK &&
         cab_cargar(DIR_P, &c, &origen2) && origen2 == 0;
    cripto_borrar(dek, sizeof(dek));
    snprintf(d, n, TXT(PRINCIPAL_DANADA_SE_USA_LA_COPIA));
    return ok;
}

static void texto_nota(int i, char *b, size_t n)
{
    snprintf(b, n, NO_T("Nota de prueba %d: ñandú, cigüeña, ¿qué tal? ¡Hola!"), i);
}

static bool es_nota(const uint8_t *datos, size_t n, int i)
{
    char t[96];
    texto_nota(i, t, sizeof(t));
    return datos && n == strlen(t) && memcmp(datos, t, n) == 0;
}

static bool cargar_nota(int esperada, uint8_t origen_esperado)
{
    size_t n = 0;
    uint8_t tipo = 0, origen = 9;
    uint8_t *d = datos_cargar(RUTA_DATOS, B.dek, &n, &tipo, &origen);
    bool ok = d && es_nota(d, n, esperada) && tipo == CONT_PRUEBA && origen == origen_esperado;
    if (d) {
        cripto_borrar(d, n);
        free(d);
    }
    return ok;
}

static bool copia_es(uint8_t i, int esperada)
{
    char r[SS_RUTA_MAX];
    size_t n = 0, nc = 0;
    if (!ss_ruta_copia(RUTA_DATOS, i, r, sizeof(r))) return false;
    uint8_t *b = ss_leer(r, &n, 4096);
    uint8_t claro[128];
    bool ok = b && cont_info(b, n, nullptr, &nc) && nc <= sizeof(claro) &&
              cont_descifrar(B.dek, b, n, nullptr, claro, &nc) && es_nota(claro, nc, esperada);
    free(b);
    cripto_borrar(claro, sizeof(claro));
    return ok;
}

static bool b_datos(char *d, size_t n)
{
    bool ok = true;
    for (int i = 1; i <= 5 && ok; i++) {
        char t[96];
        texto_nota(i, t, sizeof(t));
        ok = datos_guardar(RUTA_DATOS, B.dek, CONT_PRUEBA, t, strlen(t));
    }
    char tmp[SS_RUTA_MAX];
    ok = ok && cargar_nota(5, SS_ARCHIVO) && copia_es(1, 4) && copia_es(2, 3) && copia_es(3, 2) &&
         ss_ruta_tmp(RUTA_DATOS, tmp, sizeof(tmp)) && !ss_existe(tmp);
    snprintf(d, n, TXT(N_5_GUARDADOS_ULTIMA_5_COPIAS_4_3));
    return ok;
}

static bool b_alterado(char *d, size_t n)
{
    size_t m = 0;
    uint8_t *b = ss_leer(RUTA_DATOS, &m, 4096);
    bool ok = b && m > CONT_CAB + TAG_TAM;
    if (ok) {
        b[CONT_CAB + 3] ^= 0x01;   // un bit del texto cifrado
        ok = ss_escribir_atomico(RUTA_DATOS, b, m, nullptr, nullptr, 0);
    }
    free(b);
    ok = ok && cargar_nota(4, SS_COPIA_1) && cargar_nota(4, SS_ARCHIVO);
    snprintf(d, n, TXT(SE_RECHAZA_Y_SE_RECUPERA_LA));
    return ok;
}

static bool escribir_cont_nota(const char *ruta, int i, size_t cortar)
{
    char t[96];
    texto_nota(i, t, sizeof(t));
    size_t tam = cont_tam(strlen(t));
    uint8_t *b = (uint8_t *)mem_datos(tam);
    bool ok = b && cont_cifrar(B.dek, CONT_PRUEBA, t, strlen(t), b) &&
              ss_escribir_atomico(ruta, b, cortar ? cortar : tam, nullptr, nullptr, 0);
    free(b);
    return ok;
}

static bool b_corte(char *d, size_t n)
{
    char tmp[SS_RUTA_MAX];
    if (!ss_ruta_tmp(RUTA_DATOS, tmp, sizeof(tmp))) return false;
    // 1) Corte justo antes de renombrar: .tmp completo y sin archivo -> se usa el .tmp.
    bool ok = escribir_cont_nota(tmp, 6, 0) && ss_borrar(RUTA_DATOS) && cargar_nota(6, SS_TEMPORAL) &&
              !ss_existe(tmp) && cargar_nota(6, SS_ARCHIVO);
    // 2) Corte a mitad de escribir: .tmp cortado y sin archivo -> se usa la copia 1.
    ok = ok && escribir_cont_nota(tmp, 7, 40) && ss_borrar(RUTA_DATOS) && cargar_nota(4, SS_COPIA_1) &&
         !ss_existe(tmp) && cargar_nota(4, SS_ARCHIVO);
    snprintf(d, n, TXT(NADA_SE_PIERDE_NI_SE_CORROMPE));
    return ok;
}

// SHA-256 de un archivo de la bóveda de prueba (false si no se puede leer).
static bool huella_de(const char *rel, uint8_t h[HASH_TAM])
{
    char r[SS_RUTA_MAX];
    snprintf(r, sizeof(r), "%s/%s", DIR_P, rel);
    size_t m = 0;
    uint8_t *b = ss_leer(r, &m, 64 * 1024);
    bool ok = b && sha256(b, m, h);
    free(b);
    return ok;
}

static bool antes_falla(char *d, size_t n, const char *m)
{
    snprintf(d, n, "%s", m);
    return false;
}

// Copia antes de cambiar de formato (7.1, V9), con la bóveda de prueba haciéndose pasar por una de formato viejo
// (su formato.txt dice «datos 1»): se copia, se pone en su sitio igual que estaba, se borra la copia y la
// destrucción de la cabecera alcanza también a la copia.
static bool b_antes(char *d, size_t n)
{
    static const char *const ARCH[] = {ARCHIVO_CLAVES, ARCHIVO_CLAVES_COPIA, ARCHIVO_DATOS, ARCHIVO_FORMATO};
    const size_t NA = sizeof(ARCH) / sizeof(ARCH[0]);
    char fmt[160], r[SS_RUTA_MAX];
    size_t nf = formato_texto(CAB_VERSION_MAX, 1, fmt, sizeof(fmt));
    snprintf(r, sizeof(r), "%s/%s", DIR_P, ARCHIVO_FORMATO);
    uint8_t (*h)[HASH_TAM] = (uint8_t (*)[HASH_TAM])mem_reservar(2 * NA * HASH_TAM);
    if (!h) return antes_falla(d, n, TXT(ANTES_P_SIN_MEMORIA));
    bool ok = false;
    do {
        if (!ss_escribir_atomico(r, fmt, nf, nullptr, nullptr, 0) || !antes_hace_falta(DIR_P)) {
            antes_falla(d, n, TXT(ANTES_P_NO_VE_EL_FORMATO_VIEJO));
            break;
        }
        bool leidos = true;
        for (size_t i = 0; i < NA; i++) leidos = leidos && huella_de(ARCH[i], h[i]);
        AntesInfo ai;
        if (!leidos || !antes_copiar(DIR_P) || !antes_hay(DIR_P, &ai) || ai.datos != 1 ||
            strcmp(ai.hecha_por, BOVEDA_VERSION)) {
            antes_falla(d, n, TXT(ANTES_P_NO_COPIA));
            break;
        }
        bool iguales = true;
        for (size_t i = 0; i < 3; i++) {
            char rel[64];
            snprintf(rel, sizeof(rel), "%s/%s", CARPETA_ANTES, ARCH[i]);
            iguales = iguales && huella_de(rel, h[NA + i]) && !memcmp(h[i], h[NA + i], HASH_TAM);
        }
        char relf[64];
        snprintf(relf, sizeof(relf), "%s/%s", CARPETA_ANTES, ANTES_FORMATO_ORIG);
        iguales = iguales && huella_de(relf, h[NA + 3]) && !memcmp(h[3], h[NA + 3], HASH_TAM);
        if (!iguales) {
            antes_falla(d, n, TXT(ANTES_P_COPIA_DISTINTA));
            break;
        }
        // «Convertir»: los datos y formato.txt cambian. Volver a la versión anterior lo deja todo como estaba.
        char nuevo[160];
        size_t nn = formato_texto(CAB_VERSION_MAX, BD_VERSION, nuevo, sizeof(nuevo));
        char rd[SS_RUTA_MAX];
        snprintf(rd, sizeof(rd), "%s/%s", DIR_P, ARCHIVO_DATOS);
        if (!ss_escribir_atomico(rd, nuevo, nn, nullptr, nullptr, 0) ||
            !ss_escribir_atomico(r, nuevo, nn, nullptr, nullptr, 0) || !antes_restaurar(DIR_P)) {
            antes_falla(d, n, TXT(ANTES_P_NO_RESTAURA));
            break;
        }
        for (size_t i = 0; i < NA; i++) {
            uint8_t x[HASH_TAM];
            iguales = iguales && huella_de(ARCH[i], x) && !memcmp(h[i], x, HASH_TAM);
        }
        if (!iguales || antes_hay(DIR_P, nullptr)) {
            antes_falla(d, n, TXT(ANTES_P_NO_RESTAURA));
            break;
        }
        // Otra copia: la destrucción de la cabecera la alcanza, y el borrado seguro la quita entera.
        char rc[SS_RUTA_MAX], ra[SS_RUTA_MAX];
        snprintf(rc, sizeof(rc), "%s/%s/%s", DIR_P, CARPETA_ANTES, ARCHIVO_CLAVES);
        snprintf(ra, sizeof(ra), "%s/%s", DIR_P, CARPETA_ANTES);
        if (!antes_copiar(DIR_P) || !antes_destruir_claves(DIR_P) || ss_existe(rc) || !antes_borrar(DIR_P) ||
            ss_existe(ra)) {
            antes_falla(d, n, TXT(ANTES_P_NO_BORRA));
            break;
        }
        ok = true;
    } while (false);
    mem_liberar(h);
    ss_borrar(r);   // (la bóveda de prueba sigue como estaba: sin formato.txt)
    if (ok) snprintf(d, n, TXT(ANTES_P_BIEN));
    return ok;
}

static bool b_destruir(char *d, size_t n)
{
    size_t m1 = 0, m2 = 0;
    uint8_t *antes = ss_leer(RUTA_CLAVES, &m1, 2 * CAB_TAM);
    bool ok = antes && ss_sobrescribir_aleatorio(RUTA_CLAVES);
    uint8_t *despues = ss_leer(RUTA_CLAVES, &m2, 2 * CAB_TAM);
    CabeceraClaves c;
    ok = ok && despues && m1 == m2 && memcmp(antes, despues, m1) != 0 && !cab_desde_bytes(despues, m2, &c);
    free(antes);
    free(despues);
    // Destrucción completa: cabecera, copia y .tmp sobrescritos y borrados; ya no se puede abrir.
    ok = ok && cab_destruir(DIR_P) && !ss_existe(RUTA_CLAVES) && !ss_existe(RUTA_COPIA) &&
         !cab_cargar(DIR_P, &c, nullptr);
    snprintf(d, n, TXT(SOBRESCRITA_CON_EL_TRNG_Y));
    return ok;
}

static bool b_limpiar(char *d, size_t n)
{
    bool habia = B.habia_carpeta, ok = true;
    if (B.preparada) {
        ok = ss_borrar_arbol(DIR_P) && !ss_existe(DIR_P);
        if (!habia) ss_borrar_carpeta_vacia(CARPETA_SEGURA);   // la tarjeta queda como estaba
    }
    cripto_borrar(&B, sizeof(B));
    if (d) snprintf(d, n, "%s", ok ? TXT(LA_TARJETA_QUEDA_COMO_ESTABA) : TXT(NO_SE_PUDO_BORRAR));
    return ok;
}

void autoprueba_boveda_limpiar()
{
    if (B.preparada) b_limpiar(nullptr, 0);
}

const Prueba PRUEBAS_BOVEDA[] = {
    {TX_PREPARAR_LA_CARPETA_DE_PRUEBA, PR_CRITICA, b_preparar},
    {TX_CREAR_LA_CABECERA_DE_CLAVES, PR_CRITICA, b_crear},
    {TX_ABRIR_CON_LA_CONTRASENA, 0, b_abrir},
    {TX_RECHAZAR_UNA_CONTRASENA, 0, b_mal},
    {TX_CODIGO_DE_COACCION, 0, b_coaccion},
    {TX_ABRIR_CON_EL_CODIGO_DE, 0, b_recuperacion},
    {TX_PREGUNTA_DE_SEGURIDAD, 0, b_pregunta},
    {TX_CAMBIAR_LA_CONTRASENA, 0, b_cambiar},
    {TX_CABECERA_DANADA_USAR_LA_COPIA, 0, b_copia},
    {TX_DATOS_CIFRADOS_Y_3_COPIAS_DE, 0, b_datos},
    {TX_DATOS_ALTERADOS_RECHAZO, 0, b_alterado},
    {TX_CORTE_DE_LUZ_SIMULADO_AL_GUARDAR, 0, b_corte},
    {TX_ANTES_P_NOMBRE, 0, b_antes},
    {TX_DESTRUCCION_DE_LA_CABECERA, 0, b_destruir},
    {TX_BORRAR_LA_CARPETA_DE_PRUEBA, PR_SIEMPRE, b_limpiar},
};
const size_t N_PRUEBAS_BOVEDA = sizeof(PRUEBAS_BOVEDA) / sizeof(PRUEBAS_BOVEDA[0]);
