#!/usr/bin/env python3
# prueba_fuentes.py — Comprueba que todas las letras y símbolos de los textos del programa
# existen en las fuentes (si no, LVGL dibuja un rectángulo en su lugar, como le pasó al «−»
# de la calculadora en la v0.5.0).
#
# Recorre los textos entre comillas de src/ (con sus \xNN), y los LV_SYMBOL_* que se usan, y
# los busca en las fuentes generadas (src/fuentes/*.c):
#  - cada letra o símbolo normal debe estar en las 4 fuentes de texto (12, 14, 18 y 22 px),
#    porque la letra grande o pequeña puede tocarle a cualquier texto;
#  - cada icono (zona privada U+E000–U+F8FF) debe estar en alguna fuente (las de texto llevan
#    los LV_SYMBOL_*; los iconos grandes van en font_iconos_26 y font_tiempo_40).
# Además escribe (con --generar) o comprueba src/simbolos_usados.h: la lista que el T-Deck
# vuelve a comprobar en Diagnóstico con sus fuentes de verdad (autoprueba de las fuentes).
#
# Uso:  python3 pruebas/prueba_fuentes.py             (prueba: termina en «TODO BIEN» o falla)
#       python3 pruebas/prueba_fuentes.py --generar   (lo usa compilar.sh antes de compilar)
import os
import re
import sys

RAIZ = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
SRC = os.path.join(RAIZ, "src")
FUENTES = os.path.join(SRC, "fuentes")
CABECERA = os.path.join(SRC, "simbolos_usados.h")
SIMBOLOS_LVGL = os.path.join(RAIZ, "lib", "lvgl", "src", "font", "lv_symbol_def.h")
TEXTO = ["font_es_12", "font_es_14", "font_es_18", "font_es_22"]


def es_icono(cp):
    return 0xE000 <= cp <= 0xF8FF


# --- Fuentes: qué caracteres trae cada una (tabla cmaps del .c de lv_font_conv) ---------------------
def caracteres_fuente(nombre):
    with open(os.path.join(FUENTES, nombre + ".c"), encoding="utf-8") as f:
        c = f.read()
    listas = {}
    for m in re.finditer(r"static const uint16_t (unicode_list_\d+)\[\]\s*=\s*\{([^}]*)\}", c):
        listas[m.group(1)] = [int(x, 16) for x in re.findall(r"0x[0-9a-fA-F]+", m.group(2))]
    ofs = {}
    for m in re.finditer(r"static const uint8_t (glyph_id_ofs_list_\d+)\[\]\s*=\s*\{([^}]*)\}", c):
        ofs[m.group(1)] = [int(x, 0) for x in re.findall(r"0x[0-9a-fA-F]+|\d+", m.group(2))]
    hay = set()
    bloque = re.search(r"lv_font_fmt_txt_cmap_t cmaps\[\]\s*=\s*\{(.*?)\n\};", c, re.S)
    if not bloque:
        raise SystemExit("No entiendo la fuente %s.c (falta la tabla cmaps)" % nombre)
    for m in re.finditer(r"\{(.*?)\}", bloque.group(1), re.S):
        d = m.group(1)
        inicio = int(re.search(r"\.range_start\s*=\s*(\d+)", d).group(1))
        largo = int(re.search(r"\.range_length\s*=\s*(\d+)", d).group(1))
        ul = re.search(r"\.unicode_list\s*=\s*(\w+)", d).group(1)
        gl = re.search(r"\.glyph_id_ofs_list\s*=\s*(\w+)", d).group(1)
        if ul != "NULL":
            hay.update(inicio + x for x in listas[ul])
        elif gl != "NULL":   # FORMAT0_FULL: 0 = no hay letra (salvo la primera)
            hay.update(inicio + i for i, g in enumerate(ofs[gl]) if g or i == 0)
        else:
            hay.update(range(inicio, inicio + largo))
    return hay


# --- Textos del programa -----------------------------------------------------------------------------
def quitar_comentarios(c):
    # Quita // y /* */ sin tocar lo que hay dentro de las comillas.
    out, i, n = [], 0, len(c)
    while i < n:
        if c[i] == '"' or c[i] == "'":
            q = c[i]
            j = i + 1
            while j < n and c[j] != q:
                j += 2 if c[j] == "\\" else 1
            out.append(c[i:j + 1])
            i = j + 1
        elif c.startswith("//", i):
            j = c.find("\n", i)
            i = n if j < 0 else j
        elif c.startswith("/*", i):
            j = c.find("*/", i + 2)
            i = n if j < 0 else j + 2
        else:
            out.append(c[i])
            i += 1
    return "".join(out)


ESCAPES = {"n": 10, "t": 9, "r": 13, "0": 0, "\\": 92, '"': 34, "'": 39, "a": 7, "b": 8, "f": 12, "v": 11, "?": 63}


def bytes_literal(s):
    """Bytes de un texto entre comillas de C (con \\xNN, \\NNN y los escapes normales)."""
    b = bytearray()
    i = 0
    while i < len(s):
        ch = s[i]
        if ch != "\\":
            b += ch.encode("utf-8")
            i += 1
            continue
        i += 1
        e = s[i]
        if e == "x":
            j = i + 1
            while j < len(s) and s[j] in "0123456789abcdefABCDEF":
                j += 1
            v = int(s[i + 1:j], 16)
            if v > 0xFF:
                raise ValueError("\\x fuera de rango (%s): la siguiente letra se ha comido el escape" % s[i - 1:j])
            b.append(v)
            i = j
        elif e in "01234567":
            j = i
            while j < len(s) and j < i + 3 and s[j] in "01234567":
                j += 1
            b.append(int(s[i:j], 8) & 0xFF)
            i = j
        else:
            b.append(ESCAPES.get(e, ord(e)))
            i += 1
    return bytes(b)


def textos(ruta):
    with open(ruta, encoding="utf-8") as f:
        c = quitar_comentarios(f.read())
    # Solo los textos normales (no los 'x' de un carácter ni los #include <...>)
    for m in re.finditer(r'(?<![\w\'])"((?:[^"\\\n]|\\.)*)"', c):
        yield m.group(1)


def simbolos_lvgl():
    nombres = {}
    with open(SIMBOLOS_LVGL, encoding="utf-8") as f:
        for m in re.finditer(r'#define\s+(LV_SYMBOL_\w+)\s+"((?:[^"\\]|\\.)*)"', f.read()):
            nombres[m.group(1)] = bytes_literal(m.group(2)).decode("utf-8")
    return nombres


def archivos_src():
    for base, dirs, archivos in os.walk(SRC):
        if os.path.abspath(base).startswith(os.path.abspath(FUENTES)):
            continue
        for a in sorted(archivos):
            if a.endswith((".cpp", ".h", ".c")) and a != "simbolos_usados.h":
                yield os.path.join(base, a)


def recoger():
    """{código: set(archivos)} de los textos, y los errores de escritura (\\x mal, UTF-8 roto)."""
    usados, errores = {}, []
    lvgl = simbolos_lvgl()
    for ruta in archivos_src():
        rel = os.path.relpath(ruta, RAIZ)
        for t in textos(ruta):
            try:
                s = bytes_literal(t).decode("utf-8")
            except (ValueError, UnicodeDecodeError) as ex:
                errores.append("%s: texto mal escrito «%s»: %s" % (rel, t[:40], ex))
                continue
            for ch in s:
                if ord(ch) >= 0x80:
                    usados.setdefault(ord(ch), set()).add(rel)
        with open(ruta, encoding="utf-8") as f:
            for nombre in set(re.findall(r"\bLV_SYMBOL_\w+", quitar_comentarios(f.read()))):
                if nombre in lvgl:
                    for ch in lvgl[nombre]:
                        usados.setdefault(ord(ch), set()).add(rel)
    return usados, errores


def generar_cabecera(usados):
    normales = sorted(cp for cp in usados if not es_icono(cp))
    lineas = [
        "// simbolos_usados.h — GENERADO por pruebas/prueba_fuentes.py (lo ejecuta compilar.sh): no lo edites.",
        "// Letras y símbolos no ASCII que aparecen en los textos del programa. Diagnóstico comprueba que",
        "// están en las 4 fuentes de texto (si falta uno, LVGL dibuja un rectángulo en su lugar).",
        "#pragma once",
        "#include <stdint.h>",
        "static const uint32_t SIMBOLOS_USADOS[] = {",
    ]
    fila = []
    for cp in normales:
        fila.append("0x%04X," % cp)
        if len(fila) == 10:
            lineas.append("    " + " ".join(fila))
            fila = []
    if fila:
        lineas.append("    " + " ".join(fila))
    lineas.append("};")
    lineas.append("static const unsigned N_SIMBOLOS_USADOS = sizeof(SIMBOLOS_USADOS) / sizeof(SIMBOLOS_USADOS[0]);")
    return "\n".join(lineas) + "\n"


def main():
    generar = "--generar" in sys.argv
    usados, errores = recoger()
    fuentes = {n: caracteres_fuente(n) for n in TEXTO + ["font_iconos_26", "font_tiempo_40", "font_reloj_56"]}
    ascii_ = set(range(0x20, 0x7F))
    for n in TEXTO:   # ASCII completo en las fuentes de texto
        falta = sorted(ascii_ - fuentes[n])
        if falta:
            errores.append("%s no trae ASCII: %s" % (n, " ".join("U+%04X" % c for c in falta)))
    ok = 0
    for cp in sorted(usados):
        donde = ", ".join(sorted(usados[cp]))
        if es_icono(cp):
            if any(cp in fuentes[n] for n in fuentes):
                ok += 1
            else:
                errores.append("icono U+%04X: no está en ninguna fuente (lo usa %s)" % (cp, donde))
        else:
            faltan = [n for n in TEXTO if cp not in fuentes[n]]
            if faltan:
                errores.append("«%s» U+%04X: falta en %s (lo usa %s)" % (chr(cp), cp, ", ".join(faltan), donde))
            else:
                ok += 1
    faltan_letras = len(errores)
    cab = generar_cabecera(usados)
    viejo = open(CABECERA, encoding="utf-8").read() if os.path.exists(CABECERA) else ""
    total = len(usados)
    if generar:
        if viejo != cab:
            with open(CABECERA, "w", encoding="utf-8") as f:
                f.write(cab)
    else:
        total += 1
        if viejo == cab:
            ok += 1
        else:
            errores.append("src/simbolos_usados.h no está al día: compila con ./compilar.sh (lo rehace)")
    print("Letras y símbolos no ASCII en los textos: %d (%d iconos)" % (len(usados), sum(map(es_icono, usados))))
    for e in errores:
        print("  MAL: " + e)
    if errores:
        print("FALLAN %d" % len(errores))
        if faltan_letras:
            print("Añade lo que falta en fuentes/generar_fuentes.sh y vuelve a generar las fuentes.")
        return 1
    print("TODO BIEN: %d de %d" % (ok, total))
    return 0


if __name__ == "__main__":
    sys.exit(main())
