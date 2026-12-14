#!/usr/bin/env python3
"""generar_textos.py — traducciones/textos.txt → src/textos.h y src/textos.cpp (lo ejecuta compilar.sh).

Solo reescribe un archivo si cambia (así no se recompila de más). Para si a un texto le falta un idioma o el
archivo tiene un error de formato. Las comprobaciones completas (huecos, símbolos, textos sin pasar…) están en
pruebas/prueba_textos.py.

Uso:
    python3 -I traducciones/generar_textos.py                      → src/textos.h y src/textos.cpp
    python3 -I traducciones/generar_textos.py --comprobar es|en DIR → DIR/textos_comprobar.h (TXT(X) = el literal
                                                                       en ese idioma, para comprobar los huecos)
"""
import os
import sys

sys.dont_write_bytecode = True   # sin __pycache__ en traducciones/ (entraría en la huella del código)
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import textos as tx  # noqa: E402

H = os.path.join(tx.RAIZ, "src", "textos.h")
CPP = os.path.join(tx.RAIZ, "src", "textos.cpp")

CABECERA = """\
// {nombre} — GENERADO por traducciones/generar_textos.py desde traducciones/textos.txt (lo ejecuta compilar.sh):
// no lo edites. Para cambiar o añadir un texto: traducciones/textos.txt, siempre en los dos idiomas."""


# Los textos que empiezan por PW_ (página web) solo van en la página de Transferir (web/generar_web.py): no
# entran en las tablas del firmware.
PREFIJO_WEB = "PW_"


def del_firmware(textos):
    """Los textos que van en src/textos.h y src/textos.cpp (todos menos los PW_)."""
    return [t for t in textos if not t.id.startswith(PREFIJO_WEB)]


def comentario(t):
    """El texto en español, corto y en una línea, para leer textos.h."""
    s = t.replace("\n", " ").replace("\t", " ").replace("*/", "* /")
    s = s if len(s) <= 70 else s[:67] + "..."
    # Una barra al final de un comentario // juntaría la línea siguiente con el comentario (y se perdería el
    # TX_ de debajo): se le pone detrás un punto medio.
    return s + "·" if s.endswith("\\") else s


def generar_h(textos):
    textos = del_firmware(textos)
    l = [CABECERA.format(nombre="textos.h"), "#pragma once", "#include <stdint.h>", "",
         "enum Idioma : uint8_t { IDIOMA_ES = 0, IDIOMA_EN = 1 };", "#define IDIOMA_N 2", "",
         "enum IdTexto : uint16_t {"]
    for t in textos:
        l.append("    TX_%s,   // %s" % (t.id, comentario(t.t["es"])))
    l += ["    TX_N", "};", "",
          "// El idioma de la pantalla, los mensajes, los informes y la web (src/idioma.cpp).",
          "Idioma idioma_actual();",
          "// El texto en el idioma actual. Nunca devuelve nullptr (un número fuera de la tabla da \"\").",
          "const char *texto_de(IdTexto id);",
          "// El texto en un idioma concreto (pruebas y web).",
          "const char *texto_idioma(IdTexto id, Idioma idioma);",
          "",
          "// En el código: TXT(NOMBRE) es el texto de @NOMBRE en el idioma actual (en las tablas, TX_NOMBRE y",
          "// texto_de()). NO_T(\"…\") marca lo que NO se traduce (datos de prueba, cabeceras HTTP, nombres de",
          "// archivo…): pruebas/prueba_textos.py avisa de los textos sin marcar.",
          "#ifdef COMPROBAR_TEXTOS",
          "#include \"textos_comprobar.h\"   // comprobación de los huecos (%d, %s…): TXT(X) es el literal",
          "#define TXT(id) TXTC_##id",
          "#else",
          "#define TXT(id) texto_de(TX_##id)",
          "#endif",
          "#define NO_T(x) x",
          ""]
    return "\n".join(l)


def generar_cpp(textos, sim):
    textos = del_firmware(textos)
    l = [CABECERA.format(nombre="textos.cpp"), "// Las dos tablas son constantes: van en la flash, no ocupan RAM.",
         '#include "textos.h"', ""]
    for idioma, nombre in (("es", "TEXTOS_ES"), ("en", "TEXTOS_EN")):
        l.append("static const char *const %s[TX_N + 1] = {" % nombre)
        for t in textos:
            l.append("    %s,   // %s" % (tx.literal_c(t.t[idioma], sim), t.id))
        l.append('    "",')
        l.append("};")
        l.append("")
    l += ["const char *texto_idioma(IdTexto id, Idioma idioma)",
          "{",
          "    unsigned i = (unsigned)id < (unsigned)TX_N ? (unsigned)id : (unsigned)TX_N;",
          "    return idioma == IDIOMA_EN ? TEXTOS_EN[i] : TEXTOS_ES[i];",
          "}",
          "",
          "const char *texto_de(IdTexto id)",
          "{",
          "    return texto_idioma(id, idioma_actual());",
          "}",
          ""]
    return "\n".join(l)


def generar_comprobar(textos, idioma, sim):
    textos = del_firmware(textos)
    l = ["// textos_comprobar.h — GENERADO para comprobar los huecos de printf (idioma: %s)." % idioma,
         "#pragma once"]
    for t in textos:
        l.append("#define TXTC_%s %s" % (t.id, tx.literal_c(t.t[idioma], sim)))
    return "\n".join(l) + "\n"


def escribir_si_cambia(ruta, texto):
    viejo = None
    if os.path.exists(ruta):
        with open(ruta, encoding="utf-8") as f:
            viejo = f.read()
    if viejo != texto:
        with open(ruta, "w", encoding="utf-8") as f:
            f.write(texto)
        print("%s rehecho" % os.path.relpath(ruta, tx.RAIZ))


def leer_completos():
    textos, errores = tx.leer()
    for t in textos:
        for idioma in tx.IDIOMAS:
            if not t.t.get(idioma):
                errores.append("línea %d: a @%s le falta el texto «%s»" % (t.linea, t.id, idioma))
    if errores:
        print("traducciones/textos.txt tiene errores:")
        for e in errores[:40]:
            print("  " + e)
        if len(errores) > 40:
            print("  … y %d más" % (len(errores) - 40))
        sys.exit(1)
    return textos


def main():
    textos = leer_completos()
    sim = tx.simbolos_lvgl()
    try:
        if len(sys.argv) == 4 and sys.argv[1] == "--comprobar" and sys.argv[2] in tx.IDIOMAS:
            escribir_si_cambia(os.path.join(sys.argv[3], "textos_comprobar.h"),
                               generar_comprobar(textos, sys.argv[2], sim))
            return
        if len(sys.argv) != 1:
            sys.exit(__doc__)
        escribir_si_cambia(H, generar_h(textos))
        escribir_si_cambia(CPP, generar_cpp(textos, sim))
    except KeyError as e:
        sys.exit("traducciones/textos.txt: el símbolo {%s} no existe (ni en LVGL ni en src/iconos.h)" % e.args[0])


if __name__ == "__main__":
    main()
