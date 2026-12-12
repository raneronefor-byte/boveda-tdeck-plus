// utf8.cpp — Texto UTF-8 seguro para LVGL (ver utf8.h).
#include "utf8.h"

uint8_t utf8_codificar(uint32_t cp, char out[4])
{
    if (cp < 0x80) {
        out[0] = (char)cp;
        return 1;
    }
    if (cp < 0x800) {
        out[0] = (char)(0xC0 | (cp >> 6));
        out[1] = (char)(0x80 | (cp & 0x3F));
        return 2;
    }
    if (cp >= 0xD800 && cp <= 0xDFFF) return 0;   // sustitutos UTF-16: no son caracteres
    if (cp < 0x10000) {
        out[0] = (char)(0xE0 | (cp >> 12));
        out[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
        out[2] = (char)(0x80 | (cp & 0x3F));
        return 3;
    }
    if (cp <= 0x10FFFF) {
        out[0] = (char)(0xF0 | (cp >> 18));
        out[1] = (char)(0x80 | ((cp >> 12) & 0x3F));
        out[2] = (char)(0x80 | ((cp >> 6) & 0x3F));
        out[3] = (char)(0x80 | (cp & 0x3F));
        return 4;
    }
    return 0;
}

uint32_t utf8_empaquetar_lvgl(uint32_t cp)
{
    char b[4];
    uint8_t n = utf8_codificar(cp, b);
    if (n == 0 || cp == 0) return 0;
    uint32_t v = 0;
    for (uint8_t i = 0; i < n; i++) v |= (uint32_t)(uint8_t)b[i] << (8 * i);
    return v;
}

static inline bool cont(uint8_t c) { return (c & 0xC0) == 0x80; }

uint8_t utf8_secuencia(const char *s)
{
    const uint8_t *p = (const uint8_t *)s;
    uint8_t c = p[0];
    if (c == 0) return 0;
    if (c < 0x80) return 1;
    if (c >= 0xC2 && c <= 0xDF) return cont(p[1]) ? 2 : 0;
    if (c >= 0xE0 && c <= 0xEF) {
        if (!cont(p[1])) return 0;
        if (c == 0xE0 && p[1] < 0xA0) return 0;           // sobrelarga
        if (c == 0xED && p[1] > 0x9F) return 0;           // sustituto UTF-16
        return cont(p[2]) ? 3 : 0;
    }
    if (c >= 0xF0 && c <= 0xF4) {
        if (!cont(p[1])) return 0;
        if (c == 0xF0 && p[1] < 0x90) return 0;           // sobrelarga
        if (c == 0xF4 && p[1] > 0x8F) return 0;           // por encima de U+10FFFF
        if (!cont(p[2])) return 0;
        return cont(p[3]) ? 4 : 0;
    }
    return 0;   // 0x80..0xC1 y 0xF5..0xFF nunca empiezan un carácter
}

bool utf8_valido(const char *s)
{
    if (!s) return true;
    while (*s) {
        uint8_t n = utf8_secuencia(s);
        if (n == 0) return false;
        s += n;
    }
    return true;
}

size_t utf8_sanear(char *s)
{
    if (!s) return 0;
    size_t r = 0, w = 0, reparados = 0;
    while (s[r]) {
        uint8_t n = utf8_secuencia(&s[r]);
        if (n == 0) {
            s[w++] = '?';
            r++;
            reparados++;
        } else {
            for (uint8_t i = 0; i < n; i++) s[w++] = s[r++];
        }
    }
    s[w] = 0;
    return reparados;
}

size_t utf8_longitud(const char *s)
{
    size_t n = 0;
    if (!s) return 0;
    while (*s) {
        uint8_t k = utf8_secuencia(s);
        s += k ? k : 1;
        n++;
    }
    return n;
}
