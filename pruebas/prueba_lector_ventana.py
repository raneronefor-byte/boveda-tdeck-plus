#!/usr/bin/env python3
# prueba_lector_ventana.py — Prueba la ventana del lector (lector/lector_boveda.py) en una pantalla invisible
# (xvfb-run, la lanza pruebas/prueba_lector.sh): en los dos idiomas, escribe la contraseña de una bóveda FALSA,
# pulsa «Abrir» y mira la pantalla de exportar. Uso: xvfb-run -a python3 -I pruebas/prueba_lector_ventana.py
import os
import sys

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(RAIZ, "lector"))
import lector_boveda as L  # noqa: E402
from tkinter import ttk  # noqa: E402

BOVEDA = os.path.join(RAIZ, "pruebas", "versiones", "datos", "v0.7.14", "tarjeta")


def todos(w):
    yield w
    for c in w.winfo_children():
        yield from todos(c)


def probar(idioma):
    res = {}

    def empezar(raiz, cerrar):
        def paso1():
            campo = [w for w in todos(raiz) if isinstance(w, ttk.Entry)][0]
            campo.insert(0, "Clave-Falsa-Versiones-2026")
            [w for w in todos(raiz) if isinstance(w, ttk.Button) and w.cget("text") == L.tr("ABRIR")][0].invoke()
            res["campo_vacio"] = campo.get() == ""
            raiz.after(300, paso2)

        def paso2(n=[0]):
            cbs = [w for w in todos(raiz) if isinstance(w, ttk.Checkbutton)]
            if len(cbs) < 10 and n[0] < 150:
                n[0] += 1
                return raiz.after(200, paso2)
            res["casillas"] = len(cbs)
            totp = [w for w in cbs if w.cget("text") == L.tr("C_TOTP", 1)]
            res["totp_sin_marcar"] = bool(totp) and not totp[0].instate(["selected"])
            textos = [str(w.cget("text")) for w in todos(raiz) if isinstance(w, ttk.Label)]
            res["aviso"] = L.tr("AVISO_GRANDE") in textos and L.tr("AVISO_TOTP") in textos
            cerrar()
        raiz.after(500, paso1)
    L.poner_idioma(idioma)
    L.ventana(BOVEDA, empezar)
    return res


fallos = 0
for idioma, nombre in ((0, "español"), (1, "inglés")):
    r = probar(idioma)
    for txt, ok in (("la contraseña no se queda escrita en la ventana", r.get("campo_vacio")),
                    ("abre la bóveda y enseña las 10 casillas", r.get("casillas") == 10),
                    ("las claves de dos pasos, sin marcar de entrada", r.get("totp_sin_marcar")),
                    ("el aviso de «sin cifrar» y el de las claves de dos pasos", r.get("aviso"))):
        print("  %s ventana en %s: %s" % ("OK  " if ok else "MAL ", nombre, txt))
        fallos += 0 if ok else 1
print("VENTANA: %s" % ("TODO BIEN" if not fallos else "FALLA (%d)" % fallos))
sys.exit(1 if fallos else 0)
