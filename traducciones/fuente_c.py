#!/usr/bin/env python3
"""fuente_c.py — Lee el código C/C++ de src/ y encuentra sus textos entre comillas.

Lo usa pruebas/prueba_textos.py para avisar de los textos que no pasan por las traducciones (TXT o NO_T).

- trocear(código) → lista de Trozo: comentarios, directivas (#include, #define…), textos "…", caracteres 'x',
  nombres, números y signos, con su posición.
- grupos(trozos) → los textos de verdad: uno o varios "…" seguidos, con los símbolos que van pegados
  (LV_SYMBOL_OK "Guardar" es un solo texto), y dónde están (dentro de TXT/NO_T, en una función, en una tabla
  fija…).
"""
import re

# Macros que son un texto y pueden ir pegadas a otro: los símbolos de LVGL y los iconos del proyecto.
RE_MACRO_TEXTO = re.compile(r"^(LV_SYMBOL_[A-Z0-9_]+|ICO_[A-Z0-9_]+)$")

ESCAPES_C = {"n": "\n", "t": "\t", "r": "\r", "0": "\0", "\\": "\\", '"': '"', "'": "'", "a": "\a", "b": "\b",
             "f": "\f", "v": "\v", "?": "?"}


class Trozo:
    __slots__ = ("tipo", "texto", "ini", "fin", "linea", "llaves", "pos")

    def __init__(self, tipo, texto, ini, fin, linea):
        self.tipo = tipo      # com, pp, str, chr, id, num, sig
        self.texto = texto
        self.ini = ini
        self.fin = fin
        self.linea = linea
        self.llaves = ()      # las llaves abiertas que lo rodean: ("func", "bloque", "init", "decl"…)
        self.pos = 0          # su número en la lista (sin contar comentarios ni directivas)

    def __repr__(self):
        return "%s(%r @%d)" % (self.tipo, self.texto[:30], self.linea)


RE_TROZO = re.compile(r"""
[ \t\r\f\v]*(?:\\\n[ \t\r\f\v]*)*
(?:
 (?P<id>[A-Za-z_][A-Za-z0-9_]*)
|(?P<nl>\n[ \t\r\f\v]*(?P<pp>\#(?:[^\n\\]|\\.)*)?)
|(?P<str>"(?:[^"\\\n]|\\.)*")
|(?P<com>//[^\n]*|/\*.*?\*/)
|(?P<chr>'(?:[^'\\\n]|\\.)*')
|(?P<num>\.?[0-9](?:[eEpP][+-]|[A-Za-z0-9_.'])*)
|(?P<sig><<=|>>=|\.\.\.|->\*|::|->|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||\+=|-=|\*=|/=|%=|&=|\|=|\^=|\#\#|\.\*|.)
)""", re.S | re.X)


def trocear(c):
    """Todos los trozos del código, en orden. Los espacios no se guardan."""
    out = []
    texto = "\n" + c          # así una directiva en la primera línea también empieza tras un salto
    linea = 0
    fin = len(texto)
    for m in RE_TROZO.finditer(texto):
        tipo = m.lastgroup
        if tipo is None:      # solo espacios al final
            break
        ini = m.start(tipo)
        if tipo == "nl":
            linea += texto.count("\n", m.start(), ini) + 1
            pp = m.start("pp")
            if pp >= 0:
                out.append(Trozo("pp", m.group("pp"), pp - 1, m.end() - 1, linea))
                linea += m.group("pp").count("\n")
            continue
        linea += texto.count("\n", m.start(), ini)
        valor = m.group(tipo)
        if tipo == "sig" and valor in ('"', "'"):
            raise ValueError("línea %d: comillas sin cerrar" % linea)
        out.append(Trozo(tipo, valor, ini - 1, m.end() - 1, linea))
        if tipo == "com":
            linea += valor.count("\n")
    if out and out[-1].fin > fin:
        raise ValueError("trocear: fuera del texto")
    _marcar_llaves([t for t in out if t.tipo not in ("com", "pp")])
    return out


def _marcar_llaves(ts):
    """Pone en cada trozo qué llaves lo rodean: «func» (cuerpo de una función), «bloque» (if, for… dentro de
    una función), «init» (lista de valores: = {…}) o «decl» (struct, namespace, enum…)."""
    pila = []
    for k, t in enumerate(ts):
        t.pos = k
        if t.texto == "{" and t.tipo == "sig":
            ant = ts[k - 1] if k else None
            ta = ant.texto if ant else ""
            en_func = "func" in pila
            if ta in (")", "const", "override", "noexcept", "final", "mutable", "else", "do", "try") or \
                    (ant is not None and ant.tipo == "sig" and ta in (";", "{", "}", ":") and en_func):
                tipo = "bloque" if en_func else "func"
            elif ta in ("=", ",", "(", "[", "{", "return", "?", ":") or (ant is not None and ant.tipo in ("str", "num")):
                tipo = "init"
            else:
                tipo = "decl" if not en_func else "init"
            pila.append(tipo)
            t.llaves = tuple(pila)
            continue
        t.llaves = tuple(pila)
        if t.texto == "}" and t.tipo == "sig" and pila:
            pila.pop()


def valor_literal(lit):
    """El texto de un literal "…" de C (con sus escapes), como cadena de Python (los bytes \\xNN, sueltos)."""
    s = lit[1:-1]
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
                raise ValueError("\\x fuera de rango en %s" % lit[:40])
            b.append(v)
            i = j
        elif e in "01234567":
            j = i
            while j < len(s) and j < i + 3 and s[j] in "01234567":
                j += 1
            b.append(int(s[i:j], 8) & 0xFF)
            i = j
        else:
            b += ESCAPES_C.get(e, e).encode("utf-8")
            i += 1
    return bytes(b).decode("utf-8", errors="surrogateescape")


class Grupo:
    """Un texto: uno o varios "…" seguidos (con LV_SYMBOL_… o ICO_… entre ellos)."""
    __slots__ = ("trozos", "ini", "fin", "linea", "envuelto", "en_funcion", "fijo", "llamada", "partes")

    def __init__(self, trozos):
        self.trozos = trozos
        self.ini = trozos[0].ini
        self.fin = trozos[-1].fin
        self.linea = trozos[0].linea
        self.envuelto = None   # "TXT", "NO_T" o None
        self.en_funcion = False
        self.fijo = False      # en una tabla o variable fija (static o global): no puede llevar TXT()
        self.llamada = ""      # la función o macro en cuyos paréntesis está, si la hay
        self.partes = []       # [("t", texto) | ("m", MACRO)]

    def valor(self, sim=None):
        """El texto con los símbolos escritos como {MACRO} (el formato de textos.txt)."""
        return "".join(v if k == "t" else "{%s}" % v for k, v in self.partes)

    def solo_texto(self):
        return "".join(v for k, v in self.partes if k == "t")


def grupos(trozos):
    """Los textos del código (no los de las directivas: esos los mira quien llama, si quiere)."""
    ts = [t for t in trozos if t.tipo not in ("com", "pp")]
    res = []
    k = 0
    while k < len(ts):
        t = ts[k]
        if t.tipo != "str":
            k += 1
            continue
        # empieza antes si hay una macro de texto justo delante
        ini = k
        while ini > 0 and ts[ini - 1].tipo == "id" and RE_MACRO_TEXTO.match(ts[ini - 1].texto):
            ini -= 1
        fin = k
        while fin + 1 < len(ts) and (ts[fin + 1].tipo == "str" or
                                    (ts[fin + 1].tipo == "id" and RE_MACRO_TEXTO.match(ts[fin + 1].texto) and
                                     fin + 2 < len(ts) and ts[fin + 2].tipo == "str")):
            fin += 1
        # una macro al final (… " Guardar" LV_SYMBOL_OK) también es parte del texto
        while fin + 1 < len(ts) and ts[fin + 1].tipo == "id" and RE_MACRO_TEXTO.match(ts[fin + 1].texto):
            fin += 1
        g = Grupo(ts[ini:fin + 1])
        for x in g.trozos:
            if x.tipo == "str":
                v = valor_literal(x.texto)
                if g.partes and g.partes[-1][0] == "t":
                    g.partes[-1] = ("t", g.partes[-1][1] + v)
                else:
                    g.partes.append(("t", v))
            else:
                g.partes.append(("m", x.texto))
        a = ts[ini - 1] if ini > 0 else None
        a2 = ts[ini - 2] if ini > 1 else None
        d = ts[fin + 1] if fin + 1 < len(ts) else None
        if a is not None and a.texto == "(" and a2 is not None and a2.texto in ("TXT", "NO_T") and \
                d is not None and d.texto == ")":
            g.envuelto = a2.texto
        g.en_funcion = "func" in ts[ini].llaves
        g.fijo = not g.en_funcion or _en_declaracion_static(ts, ini)
        g.llamada = _llamada(ts, ini)
        res.append(g)
        k = fin + 1
    return res


def _en_declaracion_static(ts, k):
    """¿El texto está en una declaración «static …» dentro de la función (se calcula una sola vez)?"""
    nivel = 0
    j = k - 1
    while j >= 0:
        t = ts[j]
        if t.tipo == "sig":
            if t.texto in (")", "]"):
                nivel += 1
            elif t.texto in ("(", "["):
                nivel -= 1
            elif t.texto == "}":
                if t.llaves and t.llaves[-1] in ("bloque", "func") and nivel == 0:
                    return False
                nivel += 1
            elif t.texto == "{":
                if t.llaves and t.llaves[-1] in ("bloque", "func"):
                    return False
                nivel -= 1
            elif t.texto == ";" and nivel <= 0:
                return False
        elif t.tipo == "id" and t.texto == "static":
            return True
        j -= 1
    return False


def _llamada(ts, k):
    """El nombre de la función en cuyos paréntesis está el trozo k (o "" si no está en ninguna)."""
    nivel = 0
    j = k - 1
    while j >= 0:
        t = ts[j]
        if t.tipo == "sig":
            if t.texto in (")", "]", "}"):
                nivel += 1
            elif t.texto in ("(", "["):
                if nivel == 0:
                    if t.texto == "[":
                        b = ts[j - 1] if j > 0 else None
                        return (b.texto + "[") if b is not None and b.tipo == "id" else "["
                    b = ts[j - 1] if j > 0 else None
                    return b.texto if b is not None and b.tipo == "id" else ""
                nivel -= 1
            elif t.texto == "{":
                if nivel == 0:
                    return ""
                nivel -= 1
            elif t.texto == ";" and nivel == 0:
                return ""
        j -= 1
    return ""


def textos_directiva(texto):
    """Los textos entre comillas de una directiva (#define…), sin los de sus comentarios."""
    res = []
    for m in RE_TROZO.finditer("\n" + texto[1:] if texto.startswith("#") else "\n" + texto):
        if m.lastgroup == "str":
            res.append(valor_literal(m.group("str")))
    return res


# --- ¿Es un texto para personas? ---------------------------------------------------------------------
RE_HUECO_C = re.compile(r"%[-+ #0]*(?:\d+|\*)?(?:\.(?:\d+|\*))?(?:hh|h|ll|l|z|j|t|L)?[diouxXeEfFgGcspaAn%]")


def parece_frase(texto):
    """True si el texto parece para leerlo una persona: con dos letras o más (sin contar los huecos de printf:
    %d, %s…) y con un espacio por dentro, una letra no ASCII o la primera letra en mayúscula."""
    s = RE_HUECO_C.sub("", texto)
    letras = [c for c in s if c.isalpha()]
    if len(letras) < 2:
        return False
    if " " in texto.strip() or any(ord(c) >= 0x80 for c in letras):
        return True
    return letras[0].isupper()
