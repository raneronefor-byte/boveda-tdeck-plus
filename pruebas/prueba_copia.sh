#!/usr/bin/env bash
# prueba_copia.sh — Prueba en la Raspberry Pi el .tar de «Descargar copia de seguridad» (src/copia_tar.cpp) con una
# bóveda FALSA en una carpeta temporal: lo hace por trozos y después lo abre el tarfile de Python, que comprueba las
# cabeceras, que cada archivo es igual al de la «tarjeta» y que MANIFIESTO.txt dice bien su tamaño y su SHA-256.
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
mkdir -p "$OUT/tarjeta"
g++ -std=gnu++17 -O1 -Wall -Wextra -Isrc -Ipruebas/mbedtls_pi \
    src/copia_tar.cpp src/storage_seguro.cpp src/crypto.cpp src/memoria.cpp src/errores.cpp src/textos.cpp src/idioma.cpp \
    pruebas/sustitutos_mbedtls.cpp pruebas/prueba_copia.cpp -lcrypto -o "$OUT/prueba"
"$OUT/prueba" "$OUT/tarjeta" "$OUT/completa.tar" "$OUT/sin.tar"
python3 -I - "$OUT/tarjeta" "$OUT/completa.tar" "$OUT/sin.tar" <<'PY'
import hashlib, os, sys, tarfile
tarjeta, completa, sin = sys.argv[1:4]
fallos = pruebas = 0
def comprobar(nombre, ok):
    global fallos, pruebas
    pruebas += 1
    fallos += 0 if ok else 1
    print(("  OK   " if ok else "  MAL  ") + nombre)
def revisar(ruta, nombre, esperados):
    with tarfile.open(ruta, "r:") as t:
        nombres = t.getnames()
        comprobar(nombre + ": Python lo abre y el MANIFIESTO va al final", nombres[-1] == "MANIFIESTO.txt")
        comprobar(nombre + ": lleva justo los archivos esperados", sorted(nombres[:-1]) == sorted(esperados))
        iguales = True
        for n in nombres[:-1]:
            with open(os.path.join(tarjeta, n), "rb") as f:
                if t.extractfile(n).read() != f.read():
                    iguales = False
        comprobar(nombre + ": cada archivo es igual al de la tarjeta", iguales)
        man = t.extractfile("MANIFIESTO.txt").read().decode()
        lineas = man.splitlines()
        comprobar(nombre + ": el MANIFIESTO empieza bien", lineas[0] == "BOVEDA-COPIA-DE-SEGURIDAD"
                  and ("archivos %d" % len(esperados)) in lineas)
        bien = 0
        for l in lineas:
            p = l.split(" ")
            if len(p) == 3 and len(p[0]) == 64:
                d = t.extractfile(p[2]).read()
                if hashlib.sha256(d).hexdigest() == p[0] and int(p[1]) == len(d):
                    bien += 1
        comprobar(nombre + ": tamaño y SHA-256 de cada archivo bien en el MANIFIESTO", bien == len(esperados))
        comprobar(nombre + ": tipo en el MANIFIESTO", ("tipo sin_grabaciones" if ruta == sin else "tipo completa") in lineas)
base = ["claves.bvk", "claves_copia.bvk", "boveda.bvd", "formato.txt", "backup/boveda.bvd.1", "archivos/a1b2c3.bva",
        "antes/claves.bvk", "antes/backup/boveda.bvd.1"]
grab = ["grabaciones/g1.bva", "rapidas/r1.bva"]
revisar(completa, "completa", ["carpeta_segura/" + x for x in base + grab])
revisar(sin, "sin grabaciones", ["carpeta_segura/" + x for x in base])
with open(completa, "rb") as f:
    d = f.read()
corta = os.path.join(os.path.dirname(completa), "corta.tar")
with open(corta, "wb") as f:
    f.write(d[: len(d) // 2])
try:
    with tarfile.open(corta, "r:") as t:
        nombres = t.getnames()
    incompleta = "MANIFIESTO.txt" not in nombres
except Exception:
    incompleta = True
comprobar("una descarga cortada se nota (no lleva el MANIFIESTO)", incompleta)
print("%s: %d de %d" % ("FALLA" if fallos else "TODO BIEN", pruebas - fallos, pruebas))
sys.exit(1 if fallos else 0)
PY
