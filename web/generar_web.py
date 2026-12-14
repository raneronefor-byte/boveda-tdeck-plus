#!/usr/bin/env python3
# generar_web.py — Mete la página de Transferir (web/index.html, web/app.js y web/estilo.css) en
# src/web_pagina.h como bytes. Lo ejecuta compilar.sh antes de compilar (solo reescribe el .h si cambia).
# Van como bytes y no como textos entre comillas: sus letras las dibuja el navegador, no el T-Deck (así la
# prueba de las fuentes de la pantalla, pruebas/prueba_fuentes.py, no las confunde con las suyas).
# Los comentarios se quitan: son notas para quien lee el código, no hacen falta en el T-Deck, y la
# página ocupa menos. Si está Node.js, comprueba que el JavaScript sin comentarios sigue siendo válido.
# Textos (V4): una página por idioma (español e inglés), con los textos de traducciones/textos.txt. En
# index.html van con su nombre entre llaves dobles ({{PW_ENTRAR}}) y en app.js como TXT(PW_ENTRAR): aquí se
# cambian por el texto de cada idioma (en el HTML, con < > & y comillas escapados, salvo <b> y </b>; en el
# JavaScript, como texto entre comillas). El T-Deck sirve la de su idioma (src/web_pagina.cpp).
import html
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True   # sin __pycache__ (entraría en la huella del código)
RAIZ = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
sys.path.insert(0, os.path.join(RAIZ, "traducciones"))
import textos as tx  # noqa: E402

SALIDA = os.path.join(RAIZ, "src", "web_pagina.h")
ARCHIVOS = [("WEB_INDEX", "index.html"), ("WEB_APP", "app.js"), ("WEB_ESTILO", "estilo.css")]
IDIOMAS = [("ES", "es"), ("EN", "en")]   # (sufijo en web_pagina.h, idioma de textos.txt)
RE_HTML = re.compile(r"\{\{([A-Z][A-Z0-9_]*)\}\}")
RE_JS = re.compile(r"\bTXT\(([A-Z][A-Z0-9_]*)\)")

# Antes de una «/», estos caracteres (o estas palabras) dicen que empieza una expresión regular y no una división.
ANTES_DE_REGEX = set("(,=:[!&|?{};+-*%<>~^")
PALABRAS_REGEX = {"return", "typeof", "case", "in", "of", "delete", "void", "new", "instanceof"}


def sin_lineas_vacias(texto):
    return "\n".join(l.rstrip() for l in texto.split("\n") if l.strip()) + "\n"


def quitar_comentarios_js(src, nombre):
    """Quita // y /* */ sin tocar los textos entre comillas ni las expresiones regulares."""
    out = []
    i, n = 0, len(src)
    previo = ""      # último carácter con algo (fuera de comentarios)
    palabra = ""     # la última palabra (return, typeof…)
    while i < n:
        c = src[i]
        if c in "\"'`":
            if c == "`":
                sys.exit("web/%s: las comillas invertidas (`) no están previstas en generar_web.py" % nombre)
            j = i + 1
            while j < n and src[j] != c:
                if src[j] == "\n":
                    sys.exit("web/%s: texto sin cerrar (posición %d)" % (nombre, i))
                j += 2 if src[j] == "\\" else 1
            out.append(src[i:j + 1])
            previo, palabra, i = c, "", j + 1
            continue
        if src.startswith("//", i):
            j = src.find("\n", i)
            i = n if j < 0 else j
            continue
        if src.startswith("/*", i):
            j = src.find("*/", i + 2)
            if j < 0:
                sys.exit("web/%s: comentario /* sin cerrar" % nombre)
            out.append(" ")
            i = j + 2
            continue
        if c == "/" and (previo == "" or previo in ANTES_DE_REGEX or palabra in PALABRAS_REGEX):
            j, en_clase = i + 1, False
            while j < n:
                d = src[j]
                if d == "\\":
                    j += 2
                    continue
                if d == "\n":
                    sys.exit("web/%s: expresión regular sin cerrar (posición %d)" % (nombre, i))
                if d == "[":
                    en_clase = True
                elif d == "]":
                    en_clase = False
                elif d == "/" and not en_clase:
                    break
                j += 1
            j += 1
            while j < n and src[j].isalpha():
                j += 1
            out.append(src[i:j])
            previo, palabra, i = "/", "", j
            continue
        pegado = bool(out) and (out[-1][-1:].isalnum() or out[-1][-1:] in ("_", "$"))
        out.append(c)
        if c.isalnum() or c in "_$":
            palabra = palabra + c if pegado else c
            previo = c
        elif not c.isspace():
            previo, palabra = c, ""
        i += 1
    return sin_lineas_vacias("".join(out))


def sin_comentarios(archivo, texto):
    if archivo.endswith(".html"):
        return sin_lineas_vacias(re.sub(r"<!--.*?-->", "", texto, flags=re.S))
    if archivo.endswith(".css"):
        return sin_lineas_vacias(re.sub(r"/\*.*?\*/", "", texto, flags=re.S))
    if archivo.endswith(".js"):
        return quitar_comentarios_js(texto, archivo)
    return texto


def comprobar_js(texto, archivo):
    node = shutil.which("node") or os.path.expanduser("~/.local/opt/node/bin/node")
    if not os.path.exists(node):
        return
    with tempfile.NamedTemporaryFile("w", suffix=".js", encoding="utf-8", delete=False) as f:
        f.write(texto)
        ruta = f.name
    try:
        r = subprocess.run([node, "--check", ruta], capture_output=True, text=True)
    finally:
        os.unlink(ruta)
    if r.returncode != 0:
        sys.exit("web/%s sin comentarios no es JavaScript válido:\n%s" % (archivo, r.stderr))


def leer_textos():
    textos, errores = tx.leer()
    if errores:
        sys.exit("traducciones/textos.txt tiene errores (los dice pruebas/prueba_textos.py): " + errores[0])
    return {t.id: t for t in textos}


def texto_de(textos, ident, idioma, archivo):
    t = textos.get(ident)
    if t is None:
        sys.exit("web/%s usa %s, que no está en traducciones/textos.txt" % (archivo, ident))
    s = t.t.get(idioma)
    if not s:
        sys.exit("traducciones/textos.txt: a @%s le falta el texto «%s»" % (ident, idioma))
    if tx.simbolos(s):
        sys.exit("web/%s: @%s lleva símbolos de la pantalla del T-Deck (%s): en la página no se ven" %
                 (archivo, ident, ", ".join(tx.simbolos(s))))
    return s


def poner_textos(archivo, texto, textos, idioma):
    """Cambia los nombres de los textos por el texto del idioma."""
    if archivo.endswith(".html"):
        def en_html(m):
            # < > & y las comillas dobles (los atributos van entre comillas dobles); el apóstrofo, tal cual.
            s = html.escape(texto_de(textos, m.group(1), idioma, archivo), quote=False).replace('"', "&quot;")
            return s.replace("&lt;b&gt;", "<b>").replace("&lt;/b&gt;", "</b>")
        texto = RE_HTML.sub(en_html, texto)
        resto = "{{"
    elif archivo.endswith(".js"):
        texto = RE_JS.sub(lambda m: json.dumps(texto_de(textos, m.group(1), idioma, archivo), ensure_ascii=False),
                          texto)
        resto = "TXT("
    else:
        return texto
    if resto in texto:
        i = texto.index(resto)
        sys.exit("web/%s: «%s» que no se entiende: %s" % (archivo, resto, texto[i:i + 40].split("\n")[0]))
    return texto


def main():
    textos = leer_textos()
    lineas = [
        "// web_pagina.h — GENERADO por web/generar_web.py (lo ejecuta compilar.sh): no lo edites.",
        "// La página de Transferir: edita web/index.html, web/app.js y web/estilo.css (y sus textos, en",
        "// traducciones/textos.txt). Una página por idioma: _ES (español) y _EN (inglés).",
        "#pragma once",
        "#include <stddef.h>",
        "#include <stdint.h>",
    ]
    for nombre, archivo in ARCHIVOS:
        with open(os.path.join(RAIZ, "web", archivo), "rb") as f:
            datos = f.read()
        try:
            fuente = datos.decode("utf-8")
        except UnicodeDecodeError as e:
            sys.exit("web/%s no es UTF-8: %s" % (archivo, e))
        fuente = sin_comentarios(archivo, fuente)
        # estilo.css no lleva textos: una sola copia para los dos idiomas.
        versiones = IDIOMAS if not archivo.endswith(".css") else [("", None)]
        for sufijo, idioma in versiones:
            texto = poner_textos(archivo, fuente, textos, idioma) if idioma else fuente
            if archivo.endswith(".js"):
                comprobar_js(texto, archivo)
            datos = texto.encode("utf-8")
            n = nombre + ("_" + sufijo if sufijo else "")
            lineas.append("")
            lineas.append("// web/%s%s (%d bytes)" % (archivo, " (%s)" % idioma if idioma else "", len(datos)))
            lineas.append("static const uint8_t %s[] = {" % n)
            for i in range(0, len(datos), 20):
                lineas.append("    " + " ".join("0x%02x," % b for b in datos[i:i + 20]))
            lineas.append("};")
            lineas.append("static const size_t %s_N = %d;" % (n, len(datos)))
    texto = "\n".join(lineas) + "\n"
    viejo = None
    if os.path.exists(SALIDA):
        with open(SALIDA, encoding="utf-8") as f:
            viejo = f.read()
    if viejo != texto:
        with open(SALIDA, "w", encoding="utf-8") as f:
            f.write(texto)
        print("src/web_pagina.h rehecho")


if __name__ == "__main__":
    main()
