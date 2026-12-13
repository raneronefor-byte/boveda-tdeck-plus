#!/usr/bin/env python3
# avisos_estrictos.py — Revisa archivos de src/ con -Wall -Wextra (solo la sintaxis, sin
# generar firmware) usando las mismas opciones que PlatformIO.
#
# Uso (desde la raíz del proyecto):
#   ./compilar.sh -t compiledb        # crea compile_commands.json (~8 MB)
#   python3 -I pruebas/avisos_estrictos.py "$PWD" src/ui_bd.cpp src/ui.cpp …
#   rm compile_commands.json          # (borrarlo al terminar)
#
# Ojo: el compilador escribe las rutas como «src/…» (sin barra delante); por eso se filtra
# por las dos formas. (Hasta la v0.7.11 salían 176 avisos «missing initializer» de la tabla E[]
# de ui_cripto.cpp, inofensivos; desde la V3 lo fijo va en E_FIJO, entero, y ya no salen.)
import json
import os
import shlex
import subprocess
import sys

proyecto = sys.argv[1]
archivos = sys.argv[2:]
with open(os.path.join(proyecto, "compile_commands.json")) as f:
    db = json.load(f)

total = 0
for a in archivos:
    ent = next((e for e in db if e["file"].endswith("/" + a) or e["file"] == a), None)
    if not ent:
        print("NO ENCONTRADO:", a)
        continue
    cmd = ent.get("arguments") or shlex.split(ent["command"])
    # fuera la salida (-o x) y las listas de dependencias (-MMD…: dejarían archivos .d en la
    # raíz del proyecto); se añade -fsyntax-only
    limpio = []
    saltar = False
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
    limpio += ["-Wall", "-Wextra", "-fsyntax-only"]
    r = subprocess.run(limpio, cwd=ent["directory"], capture_output=True, text=True)
    lineas = [l for l in r.stderr.splitlines()
              if (l.startswith("src/") or "/src/" in l) and ("warning" in l or "error" in l)]
    print(f"== {a}: código {r.returncode}, {len(lineas)} avisos en src/")
    for l in lineas:
        print("  ", l.replace(proyecto + "/", ""))
    total += len(lineas)
print("TOTAL avisos en src/:", total)
