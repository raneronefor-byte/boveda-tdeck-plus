#!/usr/bin/env python3
# comparar.py — Compara el texto que escribió el T-Deck por USB («Escribir por USB» de un .txt)
# con el archivo original, línea a línea, y dice qué líneas no coinciden y dónde.
# Uso: python3 -I pruebas/escribir_txt/comparar.py <original.txt> <escrito.txt>
#   p. ej.: python3 -I pruebas/escribir_txt/comparar.py pruebas/escribir_txt/prueba_es.txt ~/escrito.txt
# Da igual el salto de línea del final y si el editor guardó con CRLF (Windows): eso no cuenta como fallo.
import sys
import unicodedata


def leer(ruta):
    with open(ruta, "rb") as f:
        datos = f.read()
    try:
        t = datos.decode("utf-8")
    except UnicodeDecodeError as e:
        print(f"MAL: {ruta} no es UTF-8 (byte {e.start}). Guárdalo como UTF-8.")
        sys.exit(2)
    t = t.replace("\r\n", "\n")
    if t.startswith("﻿"):  # marca BOM que añaden algunos editores
        t = t[1:]
    return t.rstrip("\n").split("\n")


def visible(s):
    # Los espacios del principio y del final y los caracteres raros, a la vista.
    out = []
    for ch in s:
        if ch == " ":
            out.append("·")
        elif ch == "\t":
            out.append("→")
        elif unicodedata.category(ch).startswith("C"):
            out.append(f"<U+{ord(ch):04X}>")
        else:
            out.append(ch)
    return "".join(out)


def main():
    if len(sys.argv) != 3:
        print(__doc__ if __doc__ else "uso: comparar.py <original.txt> <escrito.txt>")
        print("uso: python3 -I pruebas/escribir_txt/comparar.py <original.txt> <escrito.txt>")
        return 2
    a, b = leer(sys.argv[1]), leer(sys.argv[2])
    malas = 0
    for i in range(max(len(a), len(b))):
        la = a[i] if i < len(a) else None
        lb = b[i] if i < len(b) else None
        if la == lb:
            continue
        malas += 1
        print(f"Línea {i + 1}: NO COINCIDE")
        if la is None:
            print(f"  original: (no existe: el escrito tiene líneas de más)")
        else:
            print(f"  original: {visible(la)}")
        if lb is None:
            print(f"  escrito:  (falta: el escrito se acabó antes)")
        else:
            print(f"  escrito:  {visible(lb)}")
        if la is not None and lb is not None:
            j = 0
            while j < min(len(la), len(lb)) and la[j] == lb[j]:
                j += 1
            print(f"  primera diferencia en el carácter {j + 1}")
    total = max(len(a), len(b))
    if malas:
        print(f"\nFALLA: {malas} de {total} líneas no coinciden.")
        return 1
    print(f"TODO BIEN: las {total} líneas coinciden.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
