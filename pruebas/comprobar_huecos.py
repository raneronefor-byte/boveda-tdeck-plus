#!/usr/bin/env python3
"""comprobar_huecos.py — Comprueba con el compilador del T-Deck que cada printf (snprintf, lv_label_set_text_fmt,
mal…) recibe los datos que pide su texto (%d, %s…), en español y en inglés.

Compila solo para revisar (-fsyntax-only) cada archivo de src/ que usa TXT(), con TXT(X) cambiado por el texto
de verdad de cada idioma (-DCOMPROBAR_TEXTOS y textos_comprobar.h) y con los avisos de formato como errores.
Lo que va en tablas (TX_…) no lo ve el compilador: de eso se encarga pruebas/prueba_textos.py (mismos huecos en
los dos idiomas) y la comprobación de la migración (el español de las tablas es el de antes).

Necesita compile_commands.json, con las opciones de compilación de cada archivo:
    ./compilar.sh -t compiledb        (lo crea en la raíz del proyecto; después se puede borrar)
Uso:
    python3 -I pruebas/comprobar_huecos.py              (todos los archivos que usan TXT)
    python3 -I pruebas/comprobar_huecos.py src/ui.cpp   (solo esos)
Termina en «TODO BIEN: X de X» o dice qué falla.
"""
import concurrent.futures
import json
import os
import shlex
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
RAIZ = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
sys.path.insert(0, os.path.join(RAIZ, "traducciones"))
import generar_textos as gt  # noqa: E402
import textos as tx          # noqa: E402


def orden(ent, carpeta):
    cmd = ent.get("arguments") or shlex.split(ent["command"])
    limpio, saltar = [], False
    for c in cmd:
        if saltar:
            saltar = False
            continue
        if c in ("-o", "-MF", "-MT", "-MQ"):
            saltar = True
            continue
        if c in ("-MMD", "-MD", "-MP", "-M", "-MM"):
            continue
        limpio.append(c)
    return ["nice", "-n", "10"] + limpio + ["-fsyntax-only", "-DCOMPROBAR_TEXTOS", "-I" + carpeta, "-Wformat",
                                            "-Werror=format"]


def main(args):
    db_ruta = os.path.join(RAIZ, "compile_commands.json")
    if not os.path.exists(db_ruta):
        print("Falta compile_commands.json: créalo con  ./compilar.sh -t compiledb")
        return 2
    with open(db_ruta) as f:
        db = json.load(f)
    textos = gt.leer_completos()
    sim = tx.simbolos_lvgl()
    trabajos = []
    for ent in db:
        ruta = ent["file"] if os.path.isabs(ent["file"]) else os.path.join(ent["directory"], ent["file"])
        rel = os.path.relpath(os.path.normpath(ruta), RAIZ)
        if not rel.startswith("src/") or rel.startswith("src/fuentes/"):
            continue
        if args and rel not in args:
            continue
        with open(ruta, encoding="utf-8") as f:
            if "TXT(" not in f.read():
                continue
        trabajos.append((rel, ent))
    if args:
        faltan = set(args) - {r for r, _ in trabajos}
        for a in sorted(faltan):
            print("  (no usa TXT o no está en compile_commands.json: %s)" % a)
    with tempfile.TemporaryDirectory() as tmp:
        tareas = []
        for idioma in tx.IDIOMAS:
            carpeta = os.path.join(tmp, idioma)
            os.makedirs(carpeta)
            with open(os.path.join(carpeta, "textos_comprobar.h"), "w", encoding="utf-8") as f:
                f.write(gt.generar_comprobar(textos, idioma, sim))
            for rel, ent in trabajos:
                tareas.append((idioma, rel, orden(ent, carpeta), ent["directory"]))

        def compilar(t):
            idioma, rel, cmd, cwd = t
            r = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True)
            return idioma, rel, r.returncode, r.stderr

        malos = 0
        with concurrent.futures.ThreadPoolExecutor(max_workers=3) as ex:
            for idioma, rel, codigo, err in ex.map(compilar, tareas):
                if codigo == 0:
                    continue
                malos += 1
                print("== %s (%s): no pasa" % (rel, idioma))
                lineas = [l for l in err.splitlines() if "error" in l or "warning" in l]
                for l in (lineas or err.splitlines())[:12]:
                    print("   " + l.replace(RAIZ + "/", ""))
    total = len(tareas)
    if malos:
        print("FALLAN %d de %d" % (malos, total))
        return 1
    print("TODO BIEN: %d de %d (%d archivos × %d idiomas)" % (total, total, len(trabajos), len(tx.IDIOMAS)))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
