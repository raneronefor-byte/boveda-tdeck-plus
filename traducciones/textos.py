#!/usr/bin/env python3
"""textos.py — Lee traducciones/textos.txt: todos los textos de la Bóveda, en español (es) y en inglés (en).

Lo usan traducciones/generar_textos.py (→ src/textos.h y src/textos.cpp), web/generar_web.py (la página de
Transferir en los dos idiomas) y pruebas/prueba_textos.py (las comprobaciones).

Formato de textos.txt (una entrada por texto distinto):

    # comentario (solo al principio de la línea)
    @NOMBRE
    es Texto en español
    en Text in English

- NOMBRE: mayúsculas, cifras y _; empieza por letra. En el código: TXT(NOMBRE) (o TX_NOMBRE en las tablas).
- Dentro del texto: \\n salto de línea · \\t tabulador · \\\\ una barra · \\s un espacio (al principio o al
  final del texto, donde no se vería) · {LV_SYMBOL_OK} un símbolo de LVGL (lib/lvgl/src/font/lv_symbol_def.h) ·
  {ICO_NOTA} un icono de la Bóveda (src/iconos.h).
- Los huecos de printf (%d, %s, %u…) son los mismos y en el mismo orden en los dos idiomas, y los símbolos
  también: lo comprueba pruebas/prueba_textos.py.
"""
import os
import re

RAIZ = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
ARCHIVO = os.path.join(RAIZ, "traducciones", "textos.txt")
SIMBOLOS_LVGL = os.path.join(RAIZ, "lib", "lvgl", "src", "font", "lv_symbol_def.h")
ICONOS = os.path.join(RAIZ, "src", "iconos.h")
IDIOMAS = ("es", "en")

RE_ID = re.compile(r"^[A-Z][A-Z0-9_]*$")
RE_SIMBOLO = re.compile(r"\{((?:LV_SYMBOL|ICO)_[A-Z0-9_]+)\}")
# Un hueco de printf (sin contar «%%»).
RE_HUECO = re.compile(r"%(?:%|[-+ #0']*(?:\d+|\*)?(?:\.(?:\d+|\*))?(?:hh|h|ll|l|z|j|t|L)?[diouxXeEfFgGcspaAn])")
ESCAPES = {"n": "\n", "t": "\t", "\\": "\\", "s": " "}


class Texto:
    """Una entrada: su nombre, la línea donde empieza y el texto de cada idioma (con {LV_SYMBOL_…} sin cambiar)."""

    def __init__(self, ident, linea):
        self.id = ident
        self.linea = linea
        self.t = {}

    def __repr__(self):
        return "Texto(%s)" % self.id


def decodificar(crudo):
    """El texto tal como va escrito en textos.txt → el texto de verdad (los símbolos se quedan como {…})."""
    out = []
    i = 0
    while i < len(crudo):
        c = crudo[i]
        if c == "\\":
            d = crudo[i + 1] if i + 1 < len(crudo) else ""
            if d not in ESCAPES:
                raise ValueError("escape desconocido: \\%s (valen \\n \\t \\\\ \\s)" % d)
            out.append(ESCAPES[d])
            i += 2
        else:
            out.append(c)
            i += 1
    return "".join(out)


def codificar(texto):
    """Lo contrario de decodificar(): para escribir un texto en textos.txt."""
    s = texto.replace("\\", "\\\\").replace("\n", "\\n").replace("\t", "\\t")
    if s.startswith(" "):
        s = "\\s" + s[1:]
    if s.endswith(" ") and len(s) > 1:
        s = s[:-1] + "\\s"
    elif s == " ":
        s = "\\s"
    return s


def leer(ruta=ARCHIVO):
    """Devuelve (textos, errores): la lista de Texto en el orden del archivo y los errores de formato."""
    textos, errores = [], []
    actual = None
    vistos = {}
    with open(ruta, encoding="utf-8", newline="") as f:
        for n, linea in enumerate(f, 1):
            linea = linea.rstrip("\n")
            if linea.endswith("\r"):
                errores.append("%d: fin de línea de Windows (\\r)" % n)
                linea = linea.rstrip("\r")
            if not linea.strip() or linea.startswith("#"):
                continue
            if linea.startswith("@"):
                ident = linea[1:]
                if not RE_ID.match(ident):
                    errores.append("%d: nombre no válido: @%s (mayúsculas, cifras y _)" % (n, ident))
                if ident in vistos:
                    errores.append("%d: @%s repetido (ya está en la línea %d)" % (n, ident, vistos[ident]))
                vistos[ident] = n
                actual = Texto(ident, n)
                textos.append(actual)
                continue
            idioma = linea[:2]
            if idioma in IDIOMAS and linea[2:3] == " ":
                if actual is None:
                    errores.append("%d: «%s» sin @NOMBRE antes" % (n, idioma))
                    continue
                if idioma in actual.t:
                    errores.append("%d: @%s tiene dos «%s»" % (n, actual.id, idioma))
                crudo = linea[3:]
                if crudo != crudo.strip(" "):
                    errores.append("%d: @%s: espacio al principio o al final (escribe \\s)" % (n, actual.id))
                try:
                    actual.t[idioma] = decodificar(crudo)
                except ValueError as e:
                    errores.append("%d: @%s: %s" % (n, actual.id, e))
                continue
            errores.append("%d: no se entiende la línea: %s" % (n, linea[:60]))
    return textos, errores


def huecos(texto):
    """Los huecos de printf en orden, sin «%%»."""
    return [h for h in RE_HUECO.findall(texto) if h != "%%"]


def simbolos(texto):
    return sorted(RE_SIMBOLO.findall(texto))


def simbolos_lvgl():
    """{"LV_SYMBOL_OK": b"\\xef\\x80\\x8c", "ICO_NOTA": …} leído de la cabecera de LVGL y de src/iconos.h."""
    res = {}
    for ruta, prefijo in ((SIMBOLOS_LVGL, "LV_SYMBOL_"), (ICONOS, "ICO_")):
        with open(ruta, encoding="utf-8") as f:
            for m in re.finditer(r'#define\s+(%s\w+)\s+"((?:[^"\\]|\\.)*)"' % prefijo, f.read()):
                res[m.group(1)] = bytes(m.group(2), "ascii").decode("unicode_escape").encode("latin-1")
    return res


def a_bytes(texto, sim=None):
    """El texto en UTF-8, con cada {LV_SYMBOL_…} cambiado por sus bytes."""
    sim = sim if sim is not None else simbolos_lvgl()
    partes = []
    pos = 0
    for m in RE_SIMBOLO.finditer(texto):
        partes.append(texto[pos:m.start()].encode("utf-8"))
        if m.group(1) not in sim:
            raise KeyError(m.group(1))
        partes.append(sim[m.group(1)])
        pos = m.end()
    partes.append(texto[pos:].encode("utf-8"))
    return b"".join(partes)


def literal_c(texto, sim=None):
    """El texto como literal de C/C++. Las letras con tilde van tal cual (UTF-8); los símbolos, como \\xNN y
    cortando el literal justo después (si no, una letra a-f detrás se tomaría como parte del \\x)."""
    datos = a_bytes(texto, sim)
    trozos, actual = [], []
    for b in datos.decode("utf-8", errors="surrogateescape"):
        o = ord(b)
        if 0xDC80 <= o <= 0xDCFF:          # byte suelto (no debería pasar)
            actual.append("\\x%02X" % (o - 0xDC00))
            trozos.append("".join(actual))
            actual = []
        elif 0xE000 <= o <= 0xF8FF:        # zona privada de Unicode: los símbolos de LVGL
            actual.append("".join("\\x%02X" % x for x in b.encode("utf-8")))
            trozos.append("".join(actual))
            actual = []
        elif b == "\\":
            actual.append("\\\\")
        elif b == '"':
            actual.append('\\"')
        elif b == "\n":
            actual.append("\\n")
        elif b == "\t":
            actual.append("\\t")
        elif o < 0x20 or o == 0x7F:
            actual.append("\\x%02X" % o)
            trozos.append("".join(actual))
            actual = []
        elif b == "?":
            actual.append("?")
        else:
            actual.append(b)
    if actual or not trozos:
        trozos.append("".join(actual))
    return " ".join('"%s"' % t for t in trozos)
