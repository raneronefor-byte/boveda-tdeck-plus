#!/usr/bin/env python3
"""prueba_textos.py — Comprueba las traducciones (traducciones/textos.txt) y que el código no lleva textos para
personas sin traducir. La ejecuta compilar.sh antes de compilar: si algo falla, no se compila.

  1. textos.txt se entiende: nombres válidos y sin repetir, escapes bien escritos.
  2. Cada texto está en español y en inglés.
  3. En los dos idiomas, los mismos huecos (%d, %s…) y en el mismo orden, los mismos símbolos ({LV_SYMBOL_…},
     {ICO_…}), los mismos códigos (E-SD-01…) y los mismos espacios y saltos de línea al principio y al final.
  4. Cada TXT(NOMBRE) y TX_NOMBRE del código existe en textos.txt, y cada texto de textos.txt se usa.
  5. src/textos.h y src/textos.cpp están al día (los genera traducciones/generar_textos.py).
  6. Ningún texto para personas de src/ va sin pasar por las traducciones: TXT(…) o, si no se traduce
     (datos de prueba, cabeceras HTTP…), NO_T("…").
  7. La página web (web/index.html y web/app.js) tampoco: sus textos van con su nombre (entre llaves dobles en el
     HTML y TXT(…) en el JavaScript; los PW_ solo se usan ahí) y sin símbolos de la pantalla del T-Deck.
  8. Códigos de error (E-ZONA-NN, iguales en los dos idiomas): cada uno en un solo texto; los errores técnicos
     (err_apuntar) lo llevan delante y lo que va a un error_NNN.txt también lo lleva. Los códigos de las
     secciones de Diagnóstico (P-SECCIÓN-NN, en src/ui_cripto.cpp), distintos.

Uso:  python3 -I pruebas/prueba_textos.py      (termina en «TODO BIEN: X de X» o dice qué falla)
"""
import os
import re
import sys

sys.dont_write_bytecode = True   # sin __pycache__ en traducciones/ (entraría en la huella del código)
RAIZ = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
sys.path.insert(0, os.path.join(RAIZ, "traducciones"))
import fuente_c as fc        # noqa: E402
import generar_textos as gt  # noqa: E402
import textos as tx          # noqa: E402

SRC = os.path.join(RAIZ, "src")
WEB = os.path.join(RAIZ, "web")
# Archivos sin textos para personas que traducir: los generados y las listas de palabras del generador de
# contraseñas (son datos, iguales en los dos idiomas de la pantalla).
SIN_MIRAR = {"textos.h", "textos.cpp", "simbolos_usados.h", "web_pagina.h", "palabras_es.cpp", "palabras_en.cpp"}
RE_CODIGO = re.compile(r"\b[EP]-[A-Z]{2,4}-\d{2}\b")
RE_USO_TXT = re.compile(r"\bTXT\s*\(\s*([A-Za-z_][A-Za-z0-9_]*)\s*\)")
RE_USO_TX = re.compile(r"\bTX_([A-Za-z0-9_]+)\b")
RE_USO_WEB = re.compile(r"\{\{([A-Z][A-Z0-9_]*)\}\}")
# Textos de la página que no son para leerlos (no se traducen): cabeceras y métodos HTTP, teclas del navegador,
# clases de CSS, unidades, el nombre del programa y la casilla de las mayúsculas del generador («ABC»)…
WEB_SIN_TRADUCIR = {"use strict", "Authorization", "Bearer ", "Content-Type", "GET", "POST", "#pestanas button",
                    "punto c", "NFD", "Enter", "Escape", " KB", "Bóveda", "ABC"}


def archivos(carpeta, extensiones):
    for base, dirs, nombres in os.walk(carpeta):
        dirs[:] = [d for d in dirs if d != "fuentes" and not d.startswith(".")]
        for n in sorted(nombres):
            if n.endswith(extensiones):
                yield os.path.join(base, n)


def leer(ruta):
    with open(ruta, encoding="utf-8") as f:
        return f.read()


_trozos = {}


def trozos_de(ruta):
    if ruta not in _trozos:
        _trozos[ruta] = fc.trocear(leer(ruta))
    return _trozos[ruta]


def comprobar_textos(textos, errores):
    """1-3: cada texto, en los dos idiomas y con lo mismo en los dos."""
    for t in textos:
        if t.id == "N":
            errores.append("@N: nombre reservado (TX_N es cuántos textos hay)")
        falta = [i for i in tx.IDIOMAS if not t.t.get(i)]
        if falta:
            errores.append("@%s (línea %d): falta el texto en %s" % (t.id, t.linea, ", ".join(falta)))
            continue
        es, en = t.t["es"], t.t["en"]
        if tx.huecos(es) != tx.huecos(en):
            errores.append("@%s: huecos distintos: es %s / en %s" % (t.id, tx.huecos(es), tx.huecos(en)))
        if tx.simbolos(es) != tx.simbolos(en):
            errores.append("@%s: símbolos distintos: es %s / en %s" % (t.id, tx.simbolos(es), tx.simbolos(en)))
        if sorted(RE_CODIGO.findall(es)) != sorted(RE_CODIGO.findall(en)):
            errores.append("@%s: códigos distintos: es %s / en %s" % (t.id, RE_CODIGO.findall(es),
                                                                     RE_CODIGO.findall(en)))
        for nombre, a, b in (("espacio al principio", es[:1] == " ", en[:1] == " "),
                             ("espacio al final", es[-1:] == " ", en[-1:] == " "),
                             ("salto de línea al principio", es[:1] == "\n", en[:1] == "\n"),
                             ("salto de línea al final", es[-1:] == "\n", en[-1:] == "\n")):
            if a != b:
                errores.append("@%s: %s en un idioma y en el otro no" % (t.id, nombre))
        for idioma in tx.IDIOMAS:
            try:
                tx.a_bytes(t.t[idioma])
            except KeyError as e:
                errores.append("@%s (%s): el símbolo {%s} no existe" % (t.id, idioma, e.args[0]))


RE_CODIGO_DELANTE = re.compile(r"^E-[A-Z]{2,4}-\d{2} ")
RE_LLAMADA_TECNICA = re.compile(r"err_apuntar\(\s*ERR_[A-Z]+\s*,\s*TX_(\w+)|apuntar_si_falla\(\s*TX_(\w+)|"
                                r"apuntar\(\s*ERR_MEMORIA\s*,\s*\(uint16_t\)\s*TX_(\w+)")
RE_LLAMADA_TXT = re.compile(r"\berr_apuntar\(\s*ERR_[A-Z]+\s*,(?!\s*TX_)|\bapuntar_si_falla\((?!\s*(?:TX_|IdTexto))")


def primer_argumento(s, i):
    """El primer argumento de la llamada cuyo «(» acaba justo antes de s[i] (hasta su primera coma)."""
    prof, j = 0, i
    while j < len(s):
        c = s[j]
        if c == '"':
            j += 1
            while j < len(s) and s[j] != '"':
                j += 2 if s[j] == "\\" else 1
        elif c in "([{":
            prof += 1
        elif c in ")]}":
            if prof == 0:
                break
            prof -= 1
        elif c == "," and prof == 0:
            break
        j += 1
    return s[i:j]


def comprobar_codigos(textos, errores):
    """8. Códigos de error (E-ZONA-NN): cada uno en un solo texto; los errores técnicos lo llevan delante y lo que
    va a un error_NNN.txt, también. Y los códigos de las secciones de Diagnóstico (P-SECCIÓN-NN), distintos."""
    es = {t.id: t.t.get("es", "") for t in textos}
    donde = {}
    for t in textos:
        for c in set(RE_CODIGO.findall(t.t.get("es", ""))):
            if c.startswith("E-"):
                donde.setdefault(c, []).append(t.id)
    for c, ids in sorted(donde.items()):
        if len(ids) > 1:
            errores.append("el código %s está en %d textos (%s): cada error lleva el suyo" %
                           (c, len(ids), ", ".join("@" + i for i in ids)))
    tecnicos, motivos = set(), set()
    for ruta in archivos(SRC, (".cpp",)):
        if os.path.basename(ruta) in SIN_MIRAR:
            continue
        rel = os.path.relpath(ruta, RAIZ)
        s = leer(ruta)
        for m in RE_LLAMADA_TECNICA.finditer(s):
            tecnicos.add((rel, m.group(1) or m.group(2) or m.group(3)))
        for m in RE_LLAMADA_TXT.finditer(s):
            arg = primer_argumento(s, m.end()).strip()
            if arg not in ("donde",):   # (la función que lo pasa tal cual)
                errores.append("%s: un error técnico sin TX_… (%s): su texto, con su código, en textos.txt" %
                               (rel, arg[:40]))
        for m in re.finditer(r"\b(?:registro_error_grave|espera_error)\(", s):
            for i in RE_USO_TXT.findall(primer_argumento(s, m.end())):
                motivos.add((rel, i))
    for rel, i in sorted(tecnicos):
        if i in es and not RE_CODIGO_DELANTE.match(es[i]):
            errores.append("%s: el error técnico @%s no empieza por su código (E-ZONA-NN y un espacio)" % (rel, i))
    for rel, i in sorted(motivos):
        if i in es and not RE_CODIGO.search(es[i]):
            errores.append("%s: @%s va a un error_NNN.txt sin su código de error (E-ZONA-NN)" % (rel, i))
    secs = re.findall(r'const Seccion S_\w+ = \{\s*TX_\w+\s*,\s*(?:NO_T\(\s*)?"([^"]*)"',
                      leer(os.path.join(SRC, "ui_cripto.cpp")))
    if not secs:
        errores.append("src/ui_cripto.cpp: no encuentro los códigos de las secciones de Diagnóstico (Seccion)")
    for c in sorted(set(secs)):
        if not re.fullmatch(r"[A-Z]{2,4}", c):
            errores.append("src/ui_cripto.cpp: código de sección «%s»: de 2 a 4 letras mayúsculas" % c)
        if secs.count(c) > 1:
            errores.append("src/ui_cripto.cpp: el código de sección «%s» se repite" % c)
    return len(donde), len(tecnicos), len(secs)


def usos_codigo():
    """{NOMBRE: [archivo…]} de los TXT(NOMBRE) y TX_NOMBRE de src/ y de los {{NOMBRE}} y TXT(NOMBRE) de web/."""
    usos = {}
    for ruta in archivos(SRC, (".cpp", ".h", ".c")):
        if os.path.basename(ruta) in ("textos.h", "textos.cpp"):
            continue
        rel = os.path.relpath(ruta, RAIZ)
        sin_com = " ".join(t.texto for t in trozos_de(ruta) if t.tipo != "com")
        for m in RE_USO_TXT.finditer(sin_com):
            usos.setdefault(m.group(1), []).append(rel)
        for m in RE_USO_TX.finditer(sin_com):
            if m.group(1) != "N":
                usos.setdefault(m.group(1), []).append(rel)
    for ruta in archivos(WEB, (".html", ".js", ".css")):
        rel = os.path.relpath(ruta, RAIZ)
        c = leer(ruta)
        for r in (RE_USO_WEB, RE_USO_TXT):
            for m in r.finditer(c):
                usos.setdefault(m.group(1), []).append(rel)
    return usos


def sin_traducir_web():
    """7: los textos de la página web que no van con su nombre. Devuelve [(archivo, texto)]."""
    sys.path.insert(0, WEB)
    import generar_web as gw   # noqa: E402  (para quitar los comentarios igual que al meter la página)
    res = []
    js = gw.quitar_comentarios_js(leer(os.path.join(WEB, "app.js")), "app.js")
    for m in re.finditer(r'"((?:[^"\\\n]|\\.)*)"|\'((?:[^\'\\\n]|\\.)*)\'', js):
        v = m.group(1) if m.group(1) is not None else m.group(2)
        if v not in WEB_SIN_TRADUCIR and fc.parece_frase(v):
            res.append(("web/app.js", v))
    h = gw.sin_comentarios("index.html", leer(os.path.join(WEB, "index.html")))
    h = RE_USO_WEB.sub(" ", h)
    for m in re.finditer(r'\b(?:placeholder|aria-label|title|alt)="([^"]*)"', h):
        if fc.parece_frase(m.group(1)):
            res.append(("web/index.html", m.group(1)))
    sin_etiquetas = re.sub(r"<[^>]*>", "\n", h)
    for linea in sin_etiquetas.split("\n"):
        v = linea.strip()
        if v and v not in WEB_SIN_TRADUCIR and fc.parece_frase(v):
            res.append(("web/index.html", v))
    return res


def sin_traducir():
    """6: los textos para personas de src/ que no pasan por TXT ni NO_T. Devuelve [(archivo, línea, texto)]."""
    res = []
    for ruta in archivos(SRC, (".cpp", ".h", ".c")):
        nombre = os.path.basename(ruta)
        rel = os.path.relpath(ruta, RAIZ)
        if nombre in SIN_MIRAR:
            continue
        trozos = trozos_de(ruta)
        for g in fc.grupos(trozos):
            if g.envuelto or g.llamada == "static_assert":
                continue
            if fc.parece_frase(g.solo_texto()):
                res.append((rel, g.linea, g.valor()))
        for t in trozos:
            if t.tipo != "pp" or "NO_T(" in t.texto or re.match(r"#\s*(include|error|warning|pragma)\b", t.texto):
                continue
            for v in fc.textos_directiva(t.texto):
                if fc.parece_frase(v):
                    res.append((rel, t.linea, t.texto.strip()[:60]))
                    break
    return res


def main():
    errores = []
    pruebas = 0
    textos, err = tx.leer()
    pruebas += 1
    errores += ["textos.txt:" + e for e in err]
    n_antes = len(errores)
    pruebas += 1
    comprobar_textos(textos, errores)
    ids = {t.id for t in textos}

    pruebas += 1
    usos = usos_codigo()
    for nombre in sorted(usos):
        if nombre not in ids:
            errores.append("%s usa TXT(%s) / TX_%s, que no está en textos.txt" % (usos[nombre][0], nombre, nombre))
    for t in textos:
        if t.id not in usos:
            errores.append("@%s (línea %d) no se usa en ningún sitio: quítalo de textos.txt" % (t.id, t.linea))
        elif t.id.startswith(gt.PREFIJO_WEB) and any(not u.startswith("web" + os.sep) for u in usos[t.id]):
            errores.append("@%s es de la página web (%s…): %s no lo puede usar" %
                           (t.id, gt.PREFIJO_WEB, [u for u in usos[t.id] if not u.startswith("web" + os.sep)][0]))
        elif any(u.startswith("web" + os.sep) for u in usos[t.id]) and \
                any(tx.simbolos(t.t.get(i, "")) for i in tx.IDIOMAS):
            errores.append("@%s se usa en la página web y lleva símbolos de la pantalla del T-Deck" % t.id)

    pruebas += 1
    if len(errores) == n_antes and not err:
        sim = tx.simbolos_lvgl()
        for ruta, nuevo in ((gt.H, gt.generar_h(textos)), (gt.CPP, gt.generar_cpp(textos, sim))):
            if not os.path.exists(ruta) or leer(ruta) != nuevo:
                errores.append("%s no está al día: compila con ./compilar.sh (lo rehace)" % os.path.relpath(ruta, RAIZ))
    else:
        errores.append("src/textos.h y src/textos.cpp: no se comprueban hasta arreglar lo de arriba")

    pruebas += 1
    malos = sin_traducir()
    for rel, linea, valor in malos[:60]:
        errores.append("%s:%d: texto sin traducir: «%s» (TXT(…) o, si no se traduce, NO_T(\"…\"))" %
                       (rel, linea, tx.codificar(valor)[:70]))
    if len(malos) > 60:
        errores.append("… y %d textos sin traducir más" % (len(malos) - 60))

    pruebas += 1
    malos_web = sin_traducir_web()
    for rel, valor in malos_web[:40]:
        errores.append("%s: texto sin traducir: «%s» (con su nombre de textos.txt)" % (rel, tx.codificar(valor)[:70]))
    if len(malos_web) > 40:
        errores.append("… y %d textos sin traducir más en la web" % (len(malos_web) - 40))

    pruebas += 1
    n_cod, n_tec, n_secs = comprobar_codigos(textos, errores)

    print("Textos: %d, en %s (%d solo de la página web)" %
          (len(textos), " y ".join(tx.IDIOMAS), sum(1 for t in textos if t.id.startswith(gt.PREFIJO_WEB))))
    print("Códigos de error: %d (%d en errores técnicos); secciones de Diagnóstico: %d" % (n_cod, n_tec, n_secs))
    for e in errores:
        print("  MAL: " + e)
    if errores:
        print("FALLAN %d" % len(errores))
        return 1
    print("TODO BIEN: %d de %d" % (pruebas, pruebas))
    return 0


if __name__ == "__main__":
    sys.exit(main())
