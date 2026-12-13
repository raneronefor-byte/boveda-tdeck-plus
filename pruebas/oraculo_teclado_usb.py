#!/usr/bin/env python3
# oraculo_teclado_usb.py — Se ejecuta en la Raspberry Pi (lo llama pruebas/prueba_teclado_usb.sh).
# «Teclea» los informes USB que dejó prueba_teclado_usb.cpp (lo que el T-Deck mandaría al ordenador al escribir
# muchos textos FALSOS) en tres ordenadores, y mira qué texto sale en cada uno:
#  - Linux: la distribución DE VERDAD de la Raspberry (libxkbcommon con /usr/share/X11/xkb y el Compose de
#    es_ES.UTF-8), con el mismo paso de código USB a tecla que hace el núcleo (drivers/hid/hid-input.c).
#  - Windows: un modelo de las distribuciones «Español» (KBDSP.DLL 10.0.25393.1, de kbdlayout.info: teclas y tablas
#    de las teclas muertas) e «Inglés (EE. UU.)».
#  - Android: un modelo de keyboard_layout_spanish.kcm y Generic.kcm de AOSP, con KeyCharacterMap.getDeadChar()
#    (tecla muerta + espacio = su acento ˋ ´ ˆ ˜ ¨; si no, la composición NFC; si no compone, acento + letra).
# Los modelos se escribieron leyendo esas fuentes (2026-12-12), aparte de las tablas de src/teclado_usb.cpp: así
# una errata en una de las dos partes no se esconde.
# Comprueba:
#  - sin avisos (ningún carácter dudoso), sale EXACTAMENTE lo mismo en los tres;
#  - con avisos, solo las diferencias conocidas (las que el T-Deck avisa antes de escribir):
#      Windows: ninguna.  Linux: ´ → '  ¨ → "  y un espacio de más detrás de la ~ cuando lo lleva.
#      Android: ^ → ˆ  ` → ˋ  ~ → ˜ (o compuesta con la letra de detrás, p. ej. ~e → ẽ);
#  - nunca Intro, nada pulsado al final, el Tab solo entre los dos textos, y el Bloq Mayús queda como estaba.
# Uso: oraculo_teclado_usb.py <informes.txt>
import ctypes
import sys
import unicodedata

# --- Del código USB (HID) a la tecla de Linux (hid_keyboard[] de drivers/hid/hid-input.c) -----------------------
HID_LINUX = {0x04 + i: k for i, k in enumerate(
    [30, 48, 46, 32, 18, 33, 34, 35, 23, 36, 37, 38, 50, 49, 24, 25, 16, 19, 31, 20, 22, 47, 17, 45, 21, 44])}
HID_LINUX.update({0x1E + i: 2 + i for i in range(10)})   # 1..9 y 0 (KEY_1 = 2 … KEY_0 = 11)
HID_LINUX.update({0x28: 28, 0x29: 1, 0x2A: 14, 0x2B: 15, 0x2C: 57, 0x2D: 12, 0x2E: 13, 0x2F: 26, 0x30: 27,
                  0x31: 43, 0x32: 43, 0x33: 39, 0x34: 40, 0x35: 41, 0x36: 51, 0x37: 52, 0x38: 53, 0x39: 58,
                  0x58: 96, 0x64: 86})
MOD_LINUX = {0x01: 29, 0x02: 42, 0x04: 56, 0x08: 125, 0x10: 97, 0x20: 54, 0x40: 100, 0x80: 126}
INTRO = (0x28, 0x58)
BLOQ = 0x39
MAYUS = 0x22    # Mayús izquierda o derecha
ALTGR = 0x40    # Alt derecha


class Nombres(ctypes.Structure):
    _fields_ = [("rules", ctypes.c_char_p), ("model", ctypes.c_char_p), ("layout", ctypes.c_char_p),
                ("variant", ctypes.c_char_p), ("options", ctypes.c_char_p)]


class Linux:
    def __init__(self, dist):
        x = ctypes.CDLL("libxkbcommon.so.0")
        vp, u32, i, cp, sz = ctypes.c_void_p, ctypes.c_uint32, ctypes.c_int, ctypes.c_char_p, ctypes.c_size_t
        for nombre, res, args in [
            ("xkb_context_new", vp, [i]),
            ("xkb_keymap_new_from_names", vp, [vp, ctypes.POINTER(Nombres), i]),
            ("xkb_state_new", vp, [vp]),
            ("xkb_state_unref", None, [vp]),
            ("xkb_state_update_key", i, [vp, u32, i]),
            ("xkb_state_key_get_one_sym", u32, [vp, u32]),
            ("xkb_state_key_get_utf8", i, [vp, u32, cp, sz]),
            ("xkb_state_led_name_is_active", i, [vp, cp]),
            ("xkb_compose_table_new_from_locale", vp, [vp, cp, i]),
            ("xkb_compose_state_new", vp, [vp, i]),
            ("xkb_compose_state_unref", None, [vp]),
            ("xkb_compose_state_feed", i, [vp, u32]),
            ("xkb_compose_state_get_status", i, [vp]),
            ("xkb_compose_state_get_utf8", i, [vp, cp, sz]),
            ("xkb_compose_state_reset", None, [vp]),
        ]:
            f = getattr(x, nombre)
            f.restype = res
            f.argtypes = args
        self.x = x
        self.ctx = x.xkb_context_new(0)
        n = Nombres(b"evdev", b"pc105", b"es" if dist == "es" else b"us", b"", b"")
        self.mapa = x.xkb_keymap_new_from_names(self.ctx, ctypes.byref(n), 0)
        self.compose = (x.xkb_compose_table_new_from_locale(self.ctx, b"es_ES.UTF-8", 0) or
                        x.xkb_compose_table_new_from_locale(self.ctx, b"en_US.UTF-8", 0))
        if not self.ctx or not self.mapa or not self.compose:
            raise RuntimeError("no se pudo cargar la distribución «%s» o el Compose de xkbcommon" % dist)

    def teclear(self, informes, bloq):
        x = self.x
        st = x.xkb_state_new(self.mapa)
        cs = x.xkb_compose_state_new(self.compose, 0)
        buf = ctypes.create_string_buffer(64)
        out = []

        def abajo(k):
            k += 8
            sym = x.xkb_state_key_get_one_sym(st, k)
            if x.xkb_compose_state_feed(cs, sym) == 1:   # aceptada (las de modificador se ignoran)
                e = x.xkb_compose_state_get_status(cs)
                if e == 2:     # compuesta (tecla muerta + algo)
                    x.xkb_compose_state_get_utf8(cs, buf, 64)
                    out.append(buf.value.decode("utf-8"))
                    x.xkb_compose_state_reset(cs)
                elif e == 3:   # secuencia que no existe
                    out.append("⟨cancelada⟩")
                    x.xkb_compose_state_reset(cs)
                elif e == 0:   # tecla normal
                    x.xkb_state_key_get_utf8(st, k, buf, 64)
                    out.append(buf.value.decode("utf-8"))
            x.xkb_state_update_key(st, k, 1)

        def arriba(k):
            x.xkb_state_update_key(st, k + 8, 0)

        if bloq == 1:   # el ordenador tenía puesto el Bloq Mayús
            abajo(58)
            arriba(58)
        mod_a, tec_a = 0, 0
        for mod, tec in informes:
            for bit, k in MOD_LINUX.items():
                if mod_a & bit and not mod & bit:
                    arriba(k)
            if tec_a and tec != tec_a:
                arriba(HID_LINUX[tec_a])
            for bit, k in MOD_LINUX.items():
                if mod & bit and not mod_a & bit:
                    abajo(k)
            if tec and tec != tec_a:
                abajo(HID_LINUX[tec])
            mod_a, tec_a = mod, tec
        if x.xkb_compose_state_get_status(cs) == 1:
            out.append("⟨tecla muerta sin terminar⟩")
        bloq_fin = x.xkb_state_led_name_is_active(st, b"Caps Lock") == 1
        x.xkb_compose_state_unref(cs)
        x.xkb_state_unref(st)
        return "".join(out), bloq_fin


# --- Modelos de Windows y de Android -------------------------------------------------------------------------------
LETRAS = {0x04 + i: chr(ord("a") + i) for i in range(26)}


def muerta(acento):
    return ("muerta", acento)


# Inglés (EE. UU.): igual en Windows (KBDUS) y en Android (Generic.kcm). Uso HID: (normal, Mayús).
US = {0x1E: "1!", 0x1F: "2@", 0x20: "3#", 0x21: "4$", 0x22: "5%", 0x23: "6^", 0x24: "7&", 0x25: "8*",
      0x26: "9(", 0x27: "0)", 0x2C: "  ", 0x2D: "-_", 0x2E: "=+", 0x2F: "[{", 0x30: "]}", 0x31: "\\|",
      0x33: ";:", 0x34: "'\"", 0x35: "`~", 0x36: ",<", 0x37: ".>", 0x38: "/?", 0x2B: "\t\t"}
US_TABLA = {k: (v[0], v[1], None) for k, v in US.items()}
US_TABLA.update({k: (l, l.upper(), None) for k, l in LETRAS.items()})

# Windows, «Español» (KBDSP): uso HID: (normal, Mayús, AltGr).
WIN_ES = {0x35: ("º", "ª", "\\"), 0x1E: ("1", "!", "|"), 0x1F: ("2", '"', "@"), 0x20: ("3", "·", "#"),
          0x21: ("4", "$", muerta("~")), 0x22: ("5", "%", "€"), 0x23: ("6", "&", "¬"), 0x24: ("7", "/", None),
          0x25: ("8", "(", None), 0x26: ("9", ")", None), 0x27: ("0", "=", None), 0x2D: ("'", "?", None),
          0x2E: ("¡", "¿", None), 0x2F: (muerta("`"), muerta("^"), "["), 0x30: ("+", "*", "]"),
          0x33: ("ñ", "Ñ", None), 0x34: (muerta("´"), muerta("¨"), "{"), 0x31: ("ç", "Ç", "}"),
          0x32: ("ç", "Ç", "}"), 0x64: ("<", ">", None), 0x36: (",", ";", None), 0x37: (".", ":", None),
          0x38: ("-", "_", None), 0x2C: (" ", " ", None), 0x2B: ("\t", "\t", None)}
WIN_ES.update({k: (l, l.upper(), "€" if l == "e" else None) for k, l in LETRAS.items()})
WIN_MUERTAS = {
    "`": dict(zip("aeiouAEIOU ", "àèìòùÀÈÌÒÙ`")),
    "^": dict(zip("aeiouAEIOU ", "âêîôûÂÊÎÔÛ^")),
    "´": dict(zip("aeiouyAEIOUY ", "áéíóúýÁÉÍÓÚÝ´")),
    "¨": dict(zip("aeiouyAEIOU ", "äëïöüÿÄËÏÖÜ¨")),
    "~": dict(zip("anoANO ", "ãñõÃÑÕ~")),
}

# Android, keyboard_layout_spanish.kcm (con «map key 86 PLUS»): uso HID: (base, shift, ralt). Las teclas muertas
# son los caracteres que se combinan (U+0300 grave, U+0301 aguda, U+0302 circunflejo, U+0303 tilde, U+0308 diéresis).
AND_ES = {0x35: ("º", "ª", "\\"), 0x1E: ("1", "!", "|"), 0x1F: ("2", '"', "@"), 0x20: ("3", "·", "#"),
          0x21: ("4", "$", muerta(0x303)), 0x22: ("5", "%", "€"), 0x23: ("6", "&", "¬"), 0x24: ("7", "/", None),
          0x25: ("8", "(", None), 0x26: ("9", ")", None), 0x27: ("0", "=", None), 0x2D: ("'", "?", None),
          0x2E: ("¡", "¿", None), 0x2F: (muerta(0x300), muerta(0x302), "["), 0x30: ("+", "*", "]"),
          0x33: ("ñ", "Ñ", None), 0x34: (muerta(0x301), muerta(0x308), "{"), 0x31: ("ç", "Ç", "}"),
          0x32: ("ç", "Ç", "}"), 0x64: ("<", ">", None), 0x36: (",", ";", None), 0x37: (".", ":", None),
          0x38: ("-", "_", None), 0x2C: (" ", " ", None), 0x2B: ("\t", "\t", None)}
AND_ES.update({k: (l, l.upper(), "€" if l == "e" else None) for k, l in LETRAS.items()})
ACENTO_ANDROID = {0x300: "ˋ", 0x301: "´", 0x302: "ˆ", 0x303: "˜", 0x308: "¨"}   # ACCENT_GRAVE… de AOSP


def muerta_windows(acento, c):
    r = WIN_MUERTAS[acento].get(c)
    return r if r else acento + c   # si no se combina: el acento y la letra


def muerta_android(combinante, c):   # KeyCharacterMap.getDeadChar()
    acento = ACENTO_ANDROID[combinante]
    if c == " " or c == acento:
        return acento
    comp = unicodedata.normalize("NFC", c + chr(combinante))
    return comp if len(comp) == 1 else acento + c


class Modelo:
    def __init__(self, tabla, combinar, bloq_afecta):
        self.tabla, self.combinar, self.bloq_afecta = tabla, combinar, bloq_afecta

    def teclear(self, informes, bloq):
        bloq = bloq == 1
        out, pend, tec_a = [], None, 0
        for mod, tec in informes:
            if tec and tec != tec_a:
                if tec == BLOQ:
                    bloq = not bloq
                else:
                    fila = self.tabla.get(tec)
                    if fila is None:
                        out.append("⟨tecla %02X⟩" % tec)
                    else:
                        mayus = bool(mod & MAYUS)
                        if tec in self.bloq_afecta and bloq:
                            mayus = not mayus
                        c = fila[2] if mod & ALTGR else fila[1 if mayus else 0]
                        if c is None:
                            out.append("⟨nada⟩")
                        elif isinstance(c, tuple):
                            if pend is not None:
                                out.append("⟨dos teclas muertas seguidas⟩")
                            pend = c[1]
                        elif pend is not None:
                            out.append(self.combinar(pend, c))
                            pend = None
                        else:
                            out.append(c)
            tec_a = tec
        if pend is not None:
            out.append("⟨tecla muerta sin terminar⟩")
        return "".join(out), bloq


BLOQ_ES = set(LETRAS) | {0x31, 0x32, 0x33}   # letras, ñ y ç

# --- Lo que debe salir en cada uno -----------------------------------------------------------------------------------
DIRECTOS_ES = {c for fila in WIN_ES.values() for c in fila if isinstance(c, str)}
# Lo que en Windows se escribe empezando por una tecla muerta: los acentos sueltos y las letras compuestas.
EMPIEZA_MUERTA = (set(WIN_MUERTAS) | {v for d in WIN_MUERTAS.values() for v in d.values()}) - DIRECTOS_ES


def tilde_con_espacio(t, i):
    # La «~» (tecla muerta en Windows) lleva un espacio detrás si sin él Windows la combinaría o se la comería.
    if i + 1 >= len(t):
        return True
    s = t[i + 1]
    return s in "\t\n" or s in WIN_MUERTAS["~"] or s in EMPIEZA_MUERTA


def esperado(sistema, dist, t):
    if dist == "us" or sistema == "windows":
        return t
    out, i = [], 0
    while i < len(t):
        c = t[i]
        if sistema == "linux":
            if c == "´":
                out.append("'")
            elif c == "¨":
                out.append('"')
            elif c == "~":
                out.append("~ " if tilde_con_espacio(t, i) else "~")
            else:
                out.append(c)
        else:   # android
            if c == "^":
                out.append("ˆ")
            elif c == "`":
                out.append("ˋ")
            elif c == "~":
                if tilde_con_espacio(t, i):
                    out.append("˜")
                else:
                    comp = muerta_android(0x303, t[i + 1])
                    out.append(comp)
                    if len(comp) == 1:
                        i += 1   # (se comió la letra de detrás)
                    else:
                        out[-1] = "˜"
            else:
                out.append(c)
        i += 1
    return "".join(out)


def leer(ruta):
    casos, c = [], None
    with open(ruta, encoding="ascii") as f:
        for linea in f:
            p = linea.split()
            if not p:
                continue
            if p[0] == "CASO":
                txt = lambda h: "" if h == "-" else bytes.fromhex(h).decode("utf-8")
                c = {"dist": p[1], "bloq": int(p[2]), "a": txt(p[3]), "tab": p[4] == "1", "b": txt(p[5]),
                     "dudosos": int(p[6]), "inf": []}
            elif p[0] == "I":
                c["inf"].append((int(p[1], 16), int(p[2], 16)))
            elif p[0] == "FIN":
                c["estado"] = int(p[1])
                casos.append(c)
    return casos


def main():
    if len(sys.argv) != 2:
        print("Uso: oraculo_teclado_usb.py <informes.txt>")
        return 2
    casos = leer(sys.argv[1])
    print("Oráculo: lo que sale en cada ordenador (%d textos)" % len(casos))
    try:
        linux = {"es": Linux("es"), "us": Linux("us")}
    except (OSError, RuntimeError) as e:
        print("  MAL  No se pudo usar la distribución de verdad de la Pi (libxkbcommon): %s" % e)
        return 1
    sistemas = {
        "linux": linux,
        "windows": {"es": Modelo(WIN_ES, muerta_windows, BLOQ_ES), "us": Modelo(US_TABLA, None, set(LETRAS))},
        "android": {"es": Modelo(AND_ES, muerta_android, BLOQ_ES), "us": Modelo(US_TABLA, None, set(LETRAS))},
    }
    total = fallos = 0

    def comprobar(ok, nombre, detalle=""):
        nonlocal total, fallos
        total += 1
        fallos += 0 if ok else 1
        print("  %s %s%s" % ("OK  " if ok else "MAL ", nombre, (" — " + detalle) if detalle else ""))

    # 1. Los informes: nunca Intro, nada pulsado al final, terminó bien.
    malos = [c for c in casos if c["estado"] != 5 or any(t in INTRO for _, t in c["inf"]) or
             not c["inf"] or c["inf"][-1] != (0, 0)]
    comprobar(not malos, "Todos terminan, sin ningún Intro y sin nada pulsado al final",
              "" if not malos else "p. ej. %r" % malos[0]["a"])

    # 2. Lo que sale en cada ordenador.
    NOMBRES = {"linux": "Linux (la distribución de verdad de la Pi)", "windows": "Windows", "android": "Android"}
    por_dist = {"es": "español", "us": "inglés (EE. UU.)"}
    for sis in ("windows", "linux", "android"):
        for dist in ("es", "us"):
            sub = [c for c in casos if c["dist"] == dist]
            mal, ej, bloq_mal, exactos_sin_aviso, con_aviso = 0, "", 0, 0, 0
            for c in sub:
                t = c["a"] + ("\t" + c["b"] if c["tab"] else "")
                sale, bloq_fin = sistemas[sis][dist].teclear(c["inf"], c["bloq"])
                if bloq_fin != (c["bloq"] == 1):
                    bloq_mal += 1
                debe = esperado(sis, dist, t)
                if c["dudosos"] == 0 and debe != t:   # (sin avisos, el oráculo también espera lo mismo)
                    debe = None
                if sale != debe:
                    mal += 1
                    if not ej:
                        ej = "escribe %r: sale %r, debía %r" % (t, sale, debe)
                elif c["dudosos"] == 0:
                    exactos_sin_aviso += 1
                else:
                    con_aviso += 1
            sin_aviso = sum(1 for c in sub if c["dudosos"] == 0)
            detalle = ej if mal else ("%d sin aviso, todos exactos; %d con aviso, con sus diferencias conocidas" %
                                      (exactos_sin_aviso, con_aviso) if con_aviso else
                                      "%d textos, todos exactos" % exactos_sin_aviso)
            comprobar(not mal and exactos_sin_aviso == sin_aviso,
                      "%s, %s: sale lo que debe" % (NOMBRES[sis], por_dist[dist]), detalle)
            comprobar(not bloq_mal, "%s, %s: el Bloq Mayús del ordenador queda como estaba" %
                      (NOMBRES[sis], por_dist[dist]), "%d mal" % bloq_mal if bloq_mal else "")

    # 3. Las diferencias conocidas, una a una (lo que dice el aviso).
    def sale(sis, dist, a):
        for c in casos:
            if c["dist"] == dist and c["a"] == a and not c["tab"] and c["bloq"] == -1:
                return sistemas[sis][dist].teclear(c["inf"], -1)[0]
        return None
    conocidas = [
        ("linux", "´", "'"), ("linux", "¨", '"'), ("linux", "~", "~ "), ("linux", "~x", "~x"), ("linux", "^", "^"),
        ("linux", "`", "`"), ("windows", "~", "~"), ("windows", "~a", "~a"), ("windows", "´", "´"),
        ("windows", "¨", "¨"), ("android", "~", "˜"), ("android", "^", "ˆ"), ("android", "`", "ˋ"),
        ("android", "´", "´"), ("android", "¨", "¨"), ("android", "~e", "ẽ"),
    ]
    mal = ["%s: %r sale %r (y no %r)" % (s, a, sale(s, "es", a), d) for s, a, d in conocidas if sale(s, "es", a) != d]
    comprobar(not mal, "Español: las diferencias conocidas son justo las del aviso (Linux ´ ¨ ~; Android ~ ^ `)",
              "; ".join(mal))

    print("\n%s: %d pruebas, %d fallos" % ("HAY FALLOS" if fallos else "TODO BIEN", total, fallos))
    return 1 if fallos else 0


if __name__ == "__main__":
    sys.exit(main())
