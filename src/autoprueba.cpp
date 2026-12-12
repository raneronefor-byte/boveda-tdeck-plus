// autoprueba.cpp — Pruebas de respuesta conocida, TRNG y bóveda de prueba (ver autoprueba.h).
// Todos los vectores se han comprobado también con otra implementación independiente
// (Python: hashlib y cryptography) antes de ponerlos aquí.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "autoprueba.h"
#include "boveda.h"
#include "crypto.h"
#include "memoria.h"
#include "storage_seguro.h"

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

// 103000 -> "103 000" (separador de miles con espacio, como recomienda la RAE)
static const char *miles(uint32_t v, char *b, size_t n)
{
    if (v < 10000) snprintf(b, n, "%lu", (unsigned long)v);
    else if (v < 1000000) snprintf(b, n, "%lu %03lu", (unsigned long)(v / 1000), (unsigned long)(v % 1000));
    else snprintf(b, n, "%lu %03lu %03lu", (unsigned long)(v / 1000000), (unsigned long)(v / 1000 % 1000),
                  (unsigned long)(v % 1000));
    return b;
}

static void segundos(uint32_t ms, char *b, size_t n)
{
    snprintf(b, n, "%lu,%02lu s", (unsigned long)(ms / 1000), (unsigned long)(ms % 1000 / 10));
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
    return probar_hmac(k, sizeof(k), "Hi There", "b0344c61d8db38535ca8afceaf0bf12b881dc200c9833da726e9376c2e32cff7");
}

static bool t_hmac_2(char *, size_t)
{
    return probar_hmac("Jefe", 4, "what do ya want for nothing?",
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
    snprintf(d, n, "%d de 5 alteraciones rechazadas", rechazos);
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
    if (ok) snprintf(d, n, "%lu KB/s", (unsigned long)(200u * 1000u / (t ? t : 1)));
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
    return probar_pbkdf2("Password", "NaCl", 80000,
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

// Código de recuperación: base32 RFC 4648 (comprobado con base64.b32encode de Python).
static bool t_codigo_rec(char *, size_t)
{
    uint8_t b[16];
    char txt[CODIGO_REC_TXT], norm[CODIGO_REC_NORM];
    for (int i = 0; i < 16; i++) b[i] = (uint8_t)i;
    codigo_rec_formatear(b, txt);
    bool ok = strcmp(txt, "AAAQE-AYEAU-DAOCA-JBIFQ-YDIOB") == 0;
    memset(b, 0xFF, sizeof(b));
    codigo_rec_formatear(b, txt);
    ok = ok && strcmp(txt, "77777-77777-77777-77777-77777") == 0;
    // Tecleado a mano: minúsculas, espacios, un 0 por una O; y entradas no válidas.
    ok = ok && codigo_rec_normalizar("aaaqe ayeau da0ca jbifq ydiob", norm) &&
         strcmp(norm, "AAAQEAYEAUDAOCAJBIFQYDIOB") == 0;
    ok = ok && !codigo_rec_normalizar("AAAQE-AYEAU-DAOCA-JBIFQ-YDIO", norm);    // 24
    ok = ok && !codigo_rec_normalizar("AAAQE-AYEAU-DAOCA-JBIFQ-YDIO9", norm);   // 9 no vale
    ok = ok && !codigo_rec_normalizar("AAAQE-AYEAU-DAOCA-JBIFQ-YDIOBB", norm);  // 26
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
        snprintf(d, n, "el TRNG no responde");
        return false;
    }
    uint32_t unos = 0;
    for (size_t i = 0; i < sizeof(s_muestra); i++) unos += (uint32_t)__builtin_popcount(s_muestra[i]);
    char b[16];
    snprintf(d, n, "%s unos de 20 000", miles(unos, b, sizeof(b)));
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
    snprintf(d, n, "%d de 12 intervalos", bien);
    return bien == 12;
}

static bool t_trng_racha_larga(char *d, size_t n)
{
    if (!s_muestra_ok) return false;
    contar_rachas();
    snprintf(d, n, "la más larga: %lu bits", (unsigned long)s_racha_max);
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
    {"SHA-256 «abc» (FIPS 180-2)", 0, t_sha_abc},
    {"SHA-256 de 448 bits (FIPS 180-2)", 0, t_sha_448},
    {"HMAC-SHA256 (RFC 4231, caso 1)", 0, t_hmac_1},
    {"HMAC-SHA256 (RFC 4231, caso 2)", 0, t_hmac_2},
    {"AES-256-GCM NIST CAVP: sin datos", 0, t_gcm_cavp_vacio},
    {"AES-256-GCM NIST CAVP: 16 bytes", 0, t_gcm_cavp_16},
    {"AES-256-GCM NIST CAVP: solo AAD", 0, t_gcm_cavp_aad},
    {"AES-256-GCM NIST CAVP: 16 bytes + AAD", 0, t_gcm_cavp_16_aad},
    {"AES-256-GCM NIST (GCM, caso 13)", 0, t_gcm_13},
    {"AES-256-GCM NIST (GCM, caso 14)", 0, t_gcm_14},
    {"AES-256-GCM NIST (GCM, caso 15)", 0, t_gcm_15},
    {"AES-256-GCM NIST (GCM, caso 16, AAD)", 0, t_gcm_16},
    {"AES-256-GCM rechaza datos alterados", 0, t_gcm_alterado},
    {"AES-256-GCM con 200 KB en la PSRAM", PR_LENTA, t_gcm_psram},
    {"PBKDF2-SHA256 (RFC 7914 §11, c = 1)", 0, t_pbkdf2_1},
    {"PBKDF2-SHA256 (RFC 7914 §11, c = 80 000)", PR_LENTA, t_pbkdf2_80000},
    {"HKDF-SHA256 (RFC 5869, caso 1)", 0, t_hkdf_1},
    {"HKDF-SHA256 (RFC 5869, caso 2)", 0, t_hkdf_2},
    {"HKDF-SHA256 (RFC 5869, caso 3)", 0, t_hkdf_3},
    {"Código de recuperación (base32)", 0, t_codigo_rec},
    {"TRNG: monobit (FIPS 140-2)", 0, t_trng_monobit},
    {"TRNG: póker (FIPS 140-2)", 0, t_trng_poker},
    {"TRNG: rachas (FIPS 140-2)", 0, t_trng_rachas},
    {"TRNG: racha larga (FIPS 140-2)", 0, t_trng_racha_larga},
    {"TRNG: muestras siempre distintas", 0, t_trng_distintas},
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
    snprintf(d, n, "%s por segundo; N = %s", miles(vel, a, sizeof(a)), miles(N, b, sizeof(b)));
    return vel > 0;
}

static bool t_pb_comprobar(char *d, size_t n)
{
    if (!s_n_calibrado) return false;
    static const char PWD[] = "contraseña de prueba";
    uint8_t sal[SAL_TAM], out[CLAVE_TAM];
    memset(sal, 0x33, sizeof(sal));
    uint32_t t0 = cripto_ms();
    bool ok = pbkdf2_sha256(PWD, sizeof(PWD) - 1, sal, sizeof(sal), s_n_calibrado, out, sizeof(out));
    uint32_t t = cripto_ms() - t0;
    cripto_borrar(out, sizeof(out));
    char s[16];
    segundos(t, s, sizeof(s));
    snprintf(d, n, "tardó %s (bien entre 2 y 3 s)", s);
    return ok && t >= 2000 && t <= 3000;
}

const Prueba PRUEBAS_PBKDF2[] = {
    {"Medir la velocidad de PBKDF2", PR_LENTA | PR_CRITICA, t_pb_medir},
    {"Comprobar el tiempo con ese N", PR_LENTA, t_pb_comprobar},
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

static const char PWD1[] = "caballo grapa bateria correcta";
static const char PWD2[] = "otra frase de prueba distinta";
static const char COAC[] = "codigo de coaccion de prueba";
static const char PREG[] = "¿Pregunta de prueba?";
static const char RESP[] = "respuesta de prueba";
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
    snprintf(d, n, "%s", B.preparada ? DIR_P "/" : "no se puede escribir en la SD (¿hay tarjeta?)");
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
    snprintf(d, n, "principal y copia; N = %s (reducido)", miles(ITER_PRUEBA, b, sizeof(b)));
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
    bool ok = cab_cargar(DIR_P, &c, nullptr) && intento(c, "caballo grapa bateria correctA", dek) == CLAVE_MAL &&
              todo_ceros(dek, CLAVE_TAM) && intento(c, "", dek) == CLAVE_MAL;
    cripto_borrar(dek, sizeof(dek));
    return ok;
}

static bool b_coaccion(char *d, size_t n)
{
    CabeceraClaves c;
    uint8_t dek[CLAVE_TAM];
    bool ok = cab_cargar(DIR_P, &c, nullptr) && intento(c, COAC, dek) == CLAVE_COACCION && todo_ceros(dek, CLAVE_TAM);
    snprintf(d, n, "se reconoce y no da la clave");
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
              cab_comprobar_respuesta(c, 0, h) && derivar(c, c.pregunta[0].sal, "otra respuesta", h) &&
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
    snprintf(d, n, "la vieja ya no abre; la DEK no cambia");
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
    snprintf(d, n, "principal dañada: se usa la copia y se repara");
    return ok;
}

static void texto_nota(int i, char *b, size_t n)
{
    snprintf(b, n, "Nota de prueba %d: ñandú, cigüeña, ¿qué tal? ¡Hola!", i);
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
    snprintf(d, n, "5 guardados: última = 5; copias = 4, 3 y 2");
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
    snprintf(d, n, "se rechaza y se recupera la copia 1");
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
    snprintf(d, n, "nada se pierde ni se corrompe");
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
    snprintf(d, n, "sobrescrita con el TRNG y borrada");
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
    if (d) snprintf(d, n, "%s", ok ? "la tarjeta queda como estaba" : "no se pudo borrar");
    return ok;
}

void autoprueba_boveda_limpiar()
{
    if (B.preparada) b_limpiar(nullptr, 0);
}

const Prueba PRUEBAS_BOVEDA[] = {
    {"Preparar la carpeta de prueba", PR_CRITICA, b_preparar},
    {"Crear la cabecera de claves", PR_CRITICA, b_crear},
    {"Abrir con la contraseña", 0, b_abrir},
    {"Rechazar una contraseña incorrecta", 0, b_mal},
    {"Código de coacción", 0, b_coaccion},
    {"Abrir con el código de recuperación", 0, b_recuperacion},
    {"Pregunta de seguridad", 0, b_pregunta},
    {"Cambiar la contraseña", 0, b_cambiar},
    {"Cabecera dañada: usar la copia", 0, b_copia},
    {"Datos cifrados y 3 copias de seguridad", 0, b_datos},
    {"Datos alterados: rechazo", 0, b_alterado},
    {"Corte de luz simulado al guardar", 0, b_corte},
    {"Destrucción de la cabecera", 0, b_destruir},
    {"Borrar la carpeta de prueba", PR_SIEMPRE, b_limpiar},
};
const size_t N_PRUEBAS_BOVEDA = sizeof(PRUEBAS_BOVEDA) / sizeof(PRUEBAS_BOVEDA[0]);
