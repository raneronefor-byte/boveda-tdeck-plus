#!/usr/bin/env python3
# prueba_lector.py — Prueba en la Raspberry Pi el lector para el ordenador (lector/lector_boveda.py).
# Abre las bóvedas FALSAS de cada versión publicada (pruebas/versiones/datos/, creadas por
# pruebas/versiones/generar.sh con el código de esa versión) y comprueba lo exportado dato a dato con
# pruebas/versiones/datos_falsos.h. Trabaja sobre copias en una carpeta temporal y comprueba que el lector no
# cambia nada en la carpeta que abre. No hace falta el T-Deck.
# Uso: bash pruebas/prueba_lector.sh
import contextlib
import csv
import glob
import hashlib
import io
import json
import os
import re
import shutil
import sys
import tempfile
import wave

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(RAIZ, "lector"))
import lector_boveda as L  # noqa: E402

DATOS = os.path.join(RAIZ, "pruebas", "versiones", "datos")
FALSOS = os.path.join(RAIZ, "pruebas", "versiones", "datos_falsos.h")

pruebas = 0
fallos = []


def comprobar(nombre, ok):
    global pruebas
    pruebas += 1
    if not ok:
        fallos.append(nombre)
    print("  %s %s" % ("OK  " if ok else "MAL ", nombre))


def leer_falsos():
    """Los #define VF_... de datos_falsos.h (texto o número)."""
    v = {}
    for linea in open(FALSOS, encoding="utf-8"):
        m = re.match(r'#define\s+(VF_\w+)\s+(".*?")', linea)
        if m:
            v[m.group(1)] = json.loads(m.group(2))
            continue
        m = re.match(r"#define\s+(VF_\w+)\s+\(?(-?\d+)u?\)?", linea)
        if m:
            v[m.group(1)] = int(m.group(2))
    return v


F = leer_falsos()


def vf_audio(n):
    return bytes(((i * 7 + (i >> 8)) & 0xFF) for i in range(n))


def huella_carpeta(c):
    """Nombres, tamaños, fechas y contenido de todo lo que hay en la carpeta."""
    h = hashlib.sha256()
    for d, subdirs, archivos in os.walk(c):
        subdirs.sort()
        for a in sorted(archivos) + ["/" + s for s in subdirs]:
            r = os.path.join(d, a.lstrip("/"))
            st = os.stat(r)
            h.update(("%s|%d|%d\n" % (os.path.relpath(r, c), st.st_size, st.st_mtime_ns)).encode())
            if os.path.isfile(r):
                h.update(open(r, "rb").read())
    return h.hexdigest()


def error_de(fn):
    try:
        fn()
    except L.ErrorLector as e:
        return e.clave
    return None


def leer_csv(ruta):
    with open(ruta, encoding="utf-8", newline="") as f:
        return list(csv.reader(f))


def texto(ruta):
    with open(ruta, encoding="utf-8") as f:
        return f.read()


def bd_version(carpeta, dek):
    claro = L.cargar_datos(carpeta, L.ARCHIVO_BD, dek, L.CONT_BASE_DATOS, 3, [])
    return json.loads(claro)["v"]


def probar_exportado(dest, v, avisos):
    """Comprueba lo exportado (en español) por una bóveda con base de datos de la versión 'v'."""
    notas = sorted(glob.glob(os.path.join(dest, "notas", "*.txt")))
    comprobar("2 notas exportadas", len(notas) == 2)
    if len(notas) == 2:
        n1 = texto(notas[0])
        comprobar("nota 1: título, texto (ñ, tildes, signos) y color",
                  F["VF_NOTA1_T"] in n1 and F["VF_NOTA1_X"] in n1 and "Color: rojo" in n1)
        comprobar("nota 2: título", F["VF_NOTA2_T"] in texto(notas[1]))
    mia = [F["VF_MIA_NOMBRE"], F["VF_MIA_WEB"], F["VF_MIA_USU"], F["VF_MIA_CLAVE"], F["VF_MIA_NOTA"]]
    goo = ["", F["VF_GOO_WEB"], F["VF_GOO_USU"], F["VF_GOO_CLAVE"], ""]
    # Hasta la base de datos v5 no había grupos: todas venían del CSV de Google.
    mias, google = ([mia], [goo]) if v >= 5 else ([], [mia, goo])
    m = leer_csv(os.path.join(dest, "contrasenas_mias.csv"))
    g = leer_csv(os.path.join(dest, "contrasenas_google.csv"))
    t = leer_csv(os.path.join(dest, "contrasenas_todas.csv"))
    comprobar("contrasenas_mias.csv y contrasenas_google.csv con las columnas del de Google",
              m[:1] == g[:1] == [CAB_GOOGLE])
    comprobar("cada contraseña, exacta, en el archivo de su grupo" +
              ("" if v >= 5 else " (esa versión no tenía grupos: todas en «Google»)"),
              m[1:] == mias and g[1:] == google)
    comprobar("contrasenas_todas.csv: las 2, con la columna del grupo",
              t == [CAB_GOOGLE + ["grupo"]] + [f + ["Mías"] for f in mias] + [f + ["Google"] for f in google])
    h = leer_csv(os.path.join(dest, "contrasenas_antiguas.csv"))
    if v >= 7:
        comprobar("contraseñas antiguas y la pendiente, en su archivo aparte",
                  len(h) == 4 and h[1][3:5] == ["nueva pendiente (sin confirmar)", F["VF_PENDIENTE"]] and
                  h[2][3:5] == ["antigua", F["VF_VIEJA1"]] and h[2][5] != "" and
                  h[3][3:5] == ["antigua", F["VF_VIEJA2"]] and h[1][2] == F["VF_MIA_USU"])
    else:
        comprobar("sin contraseñas antiguas (esa versión no las tenía)", len(h) == 1)
    arch = os.path.join(dest, "archivos", F["VF_ARCH_NOMBRE"])
    comprobar("archivo de Transferir, tal cual",
              os.path.isfile(arch) and open(arch, "rb").read() == F["VF_ARCH_TXT"].encode("utf-8"))
    wavs = sorted(glob.glob(os.path.join(dest, "grabaciones", "*.wav")))
    if v >= 6:
        comprobar("2 grabaciones en .wav", len(wavs) == 2)
        audios = {}
        for w in wavs:
            with wave.open(w, "rb") as x:
                ok = x.getnchannels() == 1 and x.getsampwidth() == 2 and x.getframerate() == 16000
                audios[os.path.basename(w)] = (ok, x.readframes(x.getnframes()))
        entera = [a for n, a in audios.items() if not n.endswith("_2.wav")]
        cortada = [a for n, a in audios.items() if n.endswith("_2.wav")]
        comprobar("grabación entera: 16 kHz, mono, 16 bits y el audio exacto",
                  entera and entera[0][0] and entera[0][1] == vf_audio(F["VF_GRAB_BYTES"]))
        comprobar("grabación cortada por un corte de luz: sus bloques completos (como el T-Deck)",
                  cortada and cortada[0][1] == vf_audio(2 * 8192))
        comprobar("aviso de la grabación cortada (E-LEC-15)", any("E-LEC-15" in a for a in avisos))
        comprobar("nombre con la fecha de la grabación", all(os.path.basename(w).startswith("2025-12-")
                                                             for w in wavs))
    else:
        comprobar("sin grabaciones (esa versión no las tenía)", len(wavs) == 0)
    cal = texto(os.path.join(dest, "calendario.txt"))
    comprobar("nota del calendario con su fecha", "2026-12-25\n" + F["VF_DIA_X"] in cal)
    lug = texto(os.path.join(dest, "lugares.txt"))
    comprobar("lugar con sus coordenadas", "%s: 40.4167000, -3.7038000" % F["VF_LUGAR"] in lug)
    t = texto(os.path.join(dest, "claves_dos_pasos.txt"))
    comprobar("claves de dos pasos: aviso, clave, cifras, periodo, algoritmo y enlace otpauth",
              "ATENCIÓN" in t and F["VF_OTP_SEC"] in t and "Cifras: 8" in t and "(segundos): 60" in t and
              "SHA256" in t and "otpauth://totp/Cuenta%20OTP%20falsa?secret=" + F["VF_OTP_SEC"] in t)
    comprobar("historial de la calculadora", "%s = %s" % (F["VF_CALC_E"], F["VF_CALC_R"])
              in texto(os.path.join(dest, "calculadora.txt")))
    r = texto(os.path.join(dest, "redes_wifi.txt"))
    comprobar("red Wi-Fi con su contraseña", F["VF_RED_SSID"] in r and F["VF_RED_CLAVE"] in r)
    leeme = texto(os.path.join(dest, "LEEME_PRIMERO.txt"))
    comprobar("LEEME_PRIMERO.txt avisa de que va sin cifrar y de borrarlo",
              "SIN CIFRAR" in leeme and "borra" in leeme)
    if os.name == "posix":
        modos = [os.stat(os.path.join(d, a)).st_mode & 0o077 for d, _, aa in os.walk(dest) for a in aa]
        comprobar("lo exportado solo lo puede leer el usuario del ordenador", not any(modos))


def probar_version(version, origen, tmp):
    print("Datos de la %s" % version)
    copia = os.path.join(tmp, version)
    shutil.copytree(os.path.join(origen, "tarjeta"), copia)
    carpeta = os.path.join(copia, "carpeta_segura")
    antes = huella_carpeta(copia)
    codigo = open(os.path.join(origen, "codigo.txt")).read().strip()

    salida = io.StringIO()
    with contextlib.redirect_stdout(salida), contextlib.redirect_stderr(salida):
        b = L.Boveda(copia, F["VF_CONTRASENA"])  # la carpeta que contiene «carpeta_segura»
    comprobar("abre con la contraseña maestra (eligiendo la carpeta de fuera)", b.como == "maestra")
    comprobar("sin avisos", b.avisos == [])
    comprobar("no escribe nada en la terminal", salida.getvalue() == "")
    v = bd_version(b.carpeta, b.dek)
    c = b.cuantos()
    comprobar("cuántos hay de cada cosa", c == {
        "notas": 2, "claves": 2, "hist": 3 if v >= 7 else 0, "arch": 1, "grab": 2 if v >= 6 else 0, "dias": 1,
        "lugares": 1, "totp": 1, "calc": 1, "redes": 1})
    dest_padre = os.path.join(tmp, version + "_exportado")
    os.mkdir(dest_padre)
    dest, avisos = b.exportar(dest_padre, set(c))
    probar_exportado(dest, v, avisos)
    comprobar("una exportación nueva no pisa la anterior (otra carpeta)",
              error_de(lambda: b.exportar(dest_padre, {"notas"}, ahora=__import__("datetime").datetime.strptime(
                  os.path.basename(dest)[-17:], "%Y-%m-%d_%H%M%S"))) == "E_DESTINO_EXISTE")
    solo = os.path.join(tmp, version + "_solo_notas")
    os.mkdir(solo)
    d2, _ = b.exportar(solo, {"notas"})
    comprobar("se exporta solo lo elegido", sorted(os.listdir(d2)) == ["LEEME_PRIMERO.txt", "notas"])
    comprobar("nunca exporta dentro de la carpeta de la bóveda (E-LEC-11)",
              error_de(lambda: b.exportar(carpeta, {"notas"})) == "E_DESTINO_DENTRO" and
              error_de(lambda: b.exportar(os.path.join(carpeta, "backup"), {"notas"})) == "E_DESTINO_DENTRO")
    L.poner_idioma(1)
    ing = os.path.join(tmp, version + "_en")
    os.mkdir(ing)
    d3, _ = b.exportar(ing, {"claves", "notas"})
    L.poner_idioma(0)
    t3 = leer_csv(os.path.join(d3, "passwords_all.csv"))
    comprobar("en inglés: passwords_mine/_google/_all.csv, notes/ y READ_ME_FIRST.txt; grupo «Mine»/«Google»",
              sorted(os.listdir(d3)) == ["READ_ME_FIRST.txt", "notes", "passwords_all.csv",
                                         "passwords_google.csv", "passwords_mine.csv"] and
              t3[0][5] == "group" and t3[1][3] == F["VF_MIA_CLAVE"] and
              t3[1][5] == ("Mine" if v >= 5 else "Google") and t3[2][5] == "Google")
    dek = b.dek
    b.cerrar()
    comprobar("al cerrar, la clave se borra de la memoria", not any(dek))

    b = L.Boveda(carpeta, codigo.lower().replace("-", " "))
    comprobar("abre con el código de recuperación (en minúsculas y con espacios)", b.como == "recuperacion")
    b.cerrar()
    comprobar("no abre con una contraseña mala (E-LEC-04)",
              error_de(lambda: L.Boveda(carpeta, "Contraseña-Mala-123")) == "E_CONTRASENA")
    comprobar("el código de coacción no abre nada y no se distingue (E-LEC-04)",
              error_de(lambda: L.Boveda(carpeta, F["VF_COACCION"])) == "E_CONTRASENA")
    comprobar("un código de recuperación con una letra cambiada no abre",
              error_de(lambda: L.Boveda(carpeta, ("A" if codigo[0] != "A" else "B") + codigo[1:])) ==
              "E_CONTRASENA")
    comprobar("no ha cambiado NADA en la carpeta de la bóveda", huella_carpeta(copia) == antes)

    # --- Daños (en otra copia) ------------------------------------------------------------------------
    danada = os.path.join(tmp, version + "_danada", "carpeta_segura")
    shutil.copytree(carpeta, danada)

    def estropear(nombre, pos=100):
        r = os.path.join(danada, nombre)
        d = bytearray(open(r, "rb").read())
        d[pos] ^= 0x55
        open(r, "wb").write(bytes(d))
    estropear("boveda.bvd")
    b = L.Boveda(danada, F["VF_CONTRASENA"])
    comprobar("base de datos dañada: usa la copia de backup/ y lo avisa (E-LEC-16)",
              len(b.notas) == 2 and any("E-LEC-16" in a and "backup/boveda.bvd.1" in a for a in b.avisos))
    b.cerrar()
    estropear("claves.bvk")
    b = L.Boveda(danada, F["VF_CONTRASENA"])
    comprobar("archivo de claves dañado: usa su copia y lo avisa",
              any("claves_copia.bvk" in a for a in b.avisos))
    b.cerrar()
    estropear("claves_copia.bvk")
    comprobar("las dos cabeceras dañadas: no abre (E-LEC-02)",
              error_de(lambda: L.Boveda(danada, F["VF_CONTRASENA"])) == "E_CLAVES_DANADAS")
    for n in ("boveda.bvd", "backup/boveda.bvd.1", "backup/boveda.bvd.2", "backup/boveda.bvd.3"):
        if os.path.exists(os.path.join(danada, n)):
            estropear(n, 120)  # (otro byte: el 100 de boveda.bvd ya está cambiado)
    shutil.copy(os.path.join(carpeta, "claves.bvk"), os.path.join(danada, "claves.bvk"))
    comprobar("base de datos y todas sus copias dañadas: lo dice (E-LEC-05)",
              error_de(lambda: L.Boveda(danada, F["VF_CONTRASENA"])) == "E_BD")
    for n in ("claves.bvk", "claves_copia.bvk"):
        os.remove(os.path.join(danada, n))
    comprobar("carpeta sin la bóveda: lo dice (E-LEC-01)",
              error_de(lambda: L.Boveda(danada, F["VF_CONTRASENA"])) == "E_SIN_CLAVES")

    # Cabecera cambiada fuera del T-Deck (con la suma rehecha): abre, pero avisa.
    otra = os.path.join(tmp, version + "_cabecera", "carpeta_segura")
    shutil.copytree(carpeta, otra)
    r = os.path.join(otra, "claves.bvk")
    cab = bytearray(open(r, "rb").read())
    cab[264] ^= 0x01  # una letra del texto de la pregunta
    cab[872:904] = hashlib.sha256(bytes(cab[:872])).digest()
    open(r, "wb").write(bytes(cab))
    os.remove(os.path.join(otra, "claves_copia.bvk"))
    b = L.Boveda(otra, F["VF_CONTRASENA"])
    comprobar("cabecera cambiada fuera del T-Deck: abre y lo avisa (E-LEC-07)",
              any("E-LEC-07" in a for a in b.avisos))
    if v >= 6:
        g = os.path.join(otra, "grabaciones", F["VF_GRAB_FID"] + ".bvg")
        d = bytearray(open(g, "rb").read())
        d[8300] ^= 0x01  # dentro del segundo bloque
        open(g, "wb").write(bytes(d))
        dp = os.path.join(tmp, version + "_grab")
        os.mkdir(dp)
        dest, avisos = b.exportar(dp, {"grab"})
        comprobar("grabación dañada: no la exporta y lo avisa (E-LEC-09)",
                  any("E-LEC-09" in a for a in avisos) and
                  len(glob.glob(os.path.join(dest, "grabaciones", "*.wav"))) == 1)
    os.remove(os.path.join(otra, "archivos", F["VF_ARCH_FID"] + ".bva"))
    dp = os.path.join(tmp, version + "_arch")
    os.mkdir(dp)
    _, avisos = b.exportar(dp, {"arch"})
    comprobar("archivo que falta: lo avisa (E-LEC-08)", any("E-LEC-08" in a for a in avisos))
    b.cerrar()
    cab[4] = 2  # versión de cabecera más nueva
    cab[872:904] = hashlib.sha256(bytes(cab[:872])).digest()
    open(r, "wb").write(bytes(cab))
    comprobar("cabecera de una versión más nueva: lo dice (E-LEC-03)",
              error_de(lambda: L.Boveda(otra, F["VF_CONTRASENA"])) == "E_CLAVES_NUEVAS")


CAB_GOOGLE = ["name", "url", "username", "password", "note"]


def cifrar_bd(dek, claro):
    """Un contenedor de bloque único como el del T-Deck (boveda.h): cabecera de 56 B (magia, versión 1, tipo, modo
    0, sal, nonce, longitud) autenticada como AAD; subclave HKDF(DEK, sal) y AES-256-GCM de la librería
    cryptography. Solo para preparar la bóveda falsa de la prueba de grupos."""
    from cryptography.hazmat.primitives.ciphers.aead import AESGCM
    sal, nonce = os.urandom(32), os.urandom(12)
    cab = L.CONT_MAGIA + bytes([1, L.CONT_BASE_DATOS, 0, 0]) + sal + nonce + len(claro).to_bytes(4, "little")
    return cab + AESGCM(L.hkdf(dek, sal, L.INFO_CONTENEDOR)).encrypt(nonce, claro, cab)


# Contraseñas FALSAS de la prueba de grupos: (nombre, web, usuario, contraseña, nota, de Google).
GRUPOS_FALSOS = [
    ("zeta falsa", "https://zeta-falsa.invalid", "z1", "Clave-Z-1", "", False),
    ("Ábaco falso", "https://abaco-falso.invalid", "a1", "Clave-A-1", "nota, con coma", False),
    ("banco falso", "https://banco-falso.invalid", "b1", "Clave-B-1", "", False),
    ("Banco falso", "https://banco-falso.invalid", "a0", "Clave-B-0", "", False),
    ("", "https://www.casa-falsa.invalid/entrar", "c1", "Clave-C-1", "", True),
    ("Ñu falso", "https://nu-falso.invalid", "n1", 'Clave "N" 1', "", True),
    ("Mercado falso", "http://mercado-falso.invalid", "m1", "Clave-M-1", "línea 1\nlínea 2", True),
]


def probar_grupos(version, origen, tmp):
    """Una bóveda FALSA con varias contraseñas de cada grupo: un archivo por grupo y otro con todas, ordenadas
    por grupo y por nombre (sin mirar mayúsculas ni tildes; sin nombre, por la web)."""
    print("Contraseñas de varios grupos (bóveda falsa de la %s con 7 contraseñas más)" % version)
    copia = os.path.join(tmp, "grupos")
    shutil.copytree(os.path.join(origen, "tarjeta"), copia)
    carpeta = os.path.join(copia, "carpeta_segura")
    b = L.Boveda(carpeta, F["VF_CONTRASENA"])
    raiz = json.loads(L.cargar_datos(carpeta, L.ARCHIVO_BD, b.dek, L.CONT_BASE_DATOS, 3, []))
    for i, (n, w, u, p, o, gg) in enumerate(GRUPOS_FALSOS):
        e = {"id": 900 + i, "m": 5000 + i, "w": w, "u": u, "p": p}
        if n:
            e["n"] = n
        if o:
            e["o"] = o
        if gg:
            e["g"] = 1
        raiz["claves"].append(e)
    with open(os.path.join(carpeta, L.ARCHIVO_BD), "wb") as f:
        f.write(cifrar_bd(b.dek, json.dumps(raiz, ensure_ascii=False).encode("utf-8")))
    b.cerrar()
    b = L.Boveda(carpeta, F["VF_CONTRASENA"])
    comprobar("abre la bóveda falsa con 9 contraseñas (5 mías y 4 de Google)",
              len(b.claves) == 9 and sum(c["_google"] for c in b.claves) == 4 and b.avisos == [])
    d = os.path.join(tmp, "grupos_exportado")
    os.mkdir(d)
    dest, _ = b.exportar(d, {"claves"})
    m = leer_csv(os.path.join(dest, "contrasenas_mias.csv"))
    g = leer_csv(os.path.join(dest, "contrasenas_google.csv"))
    t = leer_csv(os.path.join(dest, "contrasenas_todas.csv"))
    fila = {x[2]: list(x[:5]) for x in GRUPOS_FALSOS}
    fila[F["VF_MIA_USU"]] = [F["VF_MIA_NOMBRE"], F["VF_MIA_WEB"], F["VF_MIA_USU"], F["VF_MIA_CLAVE"],
                             F["VF_MIA_NOTA"]]
    fila[F["VF_GOO_USU"]] = ["", F["VF_GOO_WEB"], F["VF_GOO_USU"], F["VF_GOO_CLAVE"], ""]
    mias = [fila[u] for u in ("a1", "a0", "b1", F["VF_MIA_USU"], "z1")]
    google = [fila[u] for u in ("c1", "m1", "n1", F["VF_GOO_USU"])]
    comprobar("solo las 3 de contraseñas (mías, Google y todas) y el LEEME",
              sorted(os.listdir(dest)) == ["LEEME_PRIMERO.txt", "contrasenas_google.csv",
                                           "contrasenas_mias.csv", "contrasenas_todas.csv"])
    comprobar("contrasenas_mias.csv: las 5 mías, ordenadas por nombre (Ábaco, Banco/banco por usuario, …)",
              m == [CAB_GOOGLE] + mias)
    comprobar("contrasenas_google.csv: las 4 de Google (sin nombre, por la web sin https:// ni www.; Ñu como N)",
              g == [CAB_GOOGLE] + google)
    comprobar("comas, comillas y saltos de línea dentro de un campo: se leen igual",
              fila["a1"] in m and fila["n1"] in g and fila["m1"] in g)
    comprobar("contrasenas_todas.csv: primero las mías y luego las de Google, con la columna «grupo»",
              t == [CAB_GOOGLE + ["grupo"]] + [x + ["Mías"] for x in mias] + [x + ["Google"] for x in google])
    L.poner_idioma(1)
    d2 = os.path.join(tmp, "grupos_en")
    os.mkdir(d2)
    dest2, _ = b.exportar(d2, {"claves"})
    L.poner_idioma(0)
    t2 = leer_csv(os.path.join(dest2, "passwords_all.csv"))
    comprobar("en inglés: passwords_all.csv con la columna «group» y «Mine»/«Google»",
              t2 == [CAB_GOOGLE + ["group"]] + [x + ["Mine"] for x in mias] + [x + ["Google"] for x in google] and
              leer_csv(os.path.join(dest2, "passwords_mine.csv")) == [CAB_GOOGLE] + mias and
              leer_csv(os.path.join(dest2, "passwords_google.csv")) == [CAB_GOOGLE] + google)
    b.cerrar()


def probar_textos_y_ayudas():
    print("Textos y ayudas")
    codigos = {}
    ok_idiomas = ok_huecos = ok_codigo_igual = True
    for clave, (es, en) in L.TEXTOS.items():
        ok_idiomas = ok_idiomas and bool(es.strip()) and bool(en.strip())
        ok_huecos = ok_huecos and re.findall(r"%[sd]", es) == re.findall(r"%[sd]", en)
        ce, ci = re.findall(r"E-LEC-\d\d", es), re.findall(r"E-LEC-\d\d", en)
        ok_codigo_igual = ok_codigo_igual and ce == ci
        if clave.startswith(("E_", "A_")):
            comprobar("%s lleva un código E-LEC-NN" % clave, len(ce) == 1)
        for c in ce:
            codigos.setdefault(c, []).append(clave)
    comprobar("todos los textos en español y en inglés", ok_idiomas)
    comprobar("los mismos huecos (%s, %d) en los dos idiomas", ok_huecos)
    comprobar("el mismo código en los dos idiomas", ok_codigo_igual)
    comprobar("cada código E-LEC está en un solo texto", all(len(v) == 1 for v in codigos.values()))
    fuente = open(L.__file__, encoding="utf-8").read()
    comprobar("E-LEC-13 (Python demasiado viejo) está una sola vez y no choca con otro",
              fuente.count("E-LEC-13") == 1 and "E-LEC-13" not in codigos)
    todos = set(codigos) | {"E-LEC-13"}
    for doc in ("LEEME.md", "README.md"):
        tabla = set(re.findall(r"^\| (E-LEC-\d\d) \|", open(os.path.join(RAIZ, "lector", doc),
                                                             encoding="utf-8").read(), re.M))
        comprobar("la tabla de códigos de lector/%s es la del programa" % doc, tabla == todos)
    comprobar("nombres de archivo que valen en Windows",
              L.nombre_seguro('a:b/c\\d*?"<>|') == "a_b_c_d______" and L.nombre_seguro("CON") == "_CON" and
              L.nombre_seguro("nota. ") == "nota" and L.nombre_seguro("") == "_" and
              len(L.nombre_seguro("x" * 300)) == 80)
    u = set()
    comprobar("dos nombres iguales no se pisan",
              [L.nombre_unico(u, "Nota", ".txt"), L.nombre_unico(u, "nota", ".txt")] == ["Nota.txt", "nota_2.txt"])
    comprobar("código de recuperación: 0→O, 1→I, 8→B, sin espacios ni guiones",
              L.normalizar_codigo("abcd0 18234-567ab cdefg.hijkl") == "ABCDOIB234567ABCDEFGHIJKL")
    comprobar("código de recuperación de otra longitud o con signos: no vale",
              L.normalizar_codigo("ABCDE") is None and L.normalizar_codigo("ABCDE-FGHIJ-KLMNO-PQRST-UVWX9") is None)
    # open() de Python solo para leer ("rb"); lo que se escribe va por _abrir_nuevo (archivo nuevo, O_EXCL).
    usos = re.findall(r'(?<![\w.])open\(([^)]*)\)', fuente)
    comprobar("el lector solo abre archivos para leer; escribe solo archivos nuevos (O_EXCL)",
              usos and all('"rb"' in u for u in usos) and fuente.count("os.O_EXCL") == 1)


def main():
    versiones = sorted(os.listdir(DATOS), key=lambda s: [int(x) for x in re.findall(r"\d+", s)])
    if not versiones:
        print("FALLA: no hay datos en pruebas/versiones/datos/ (bash pruebas/versiones/generar.sh)")
        sys.exit(1)
    L.poner_idioma(0)
    with tempfile.TemporaryDirectory() as tmp:
        for v in versiones:
            probar_version(v, os.path.join(DATOS, v), tmp)
        probar_grupos(versiones[-1], os.path.join(DATOS, versiones[-1]), tmp)
    probar_textos_y_ayudas()
    print()
    if fallos:
        print("FALLA: %d de %d. Falló: %s" % (len(fallos), pruebas, "; ".join(fallos)))
        sys.exit(1)
    print("TODO BIEN: %d de %d" % (pruebas, pruebas))


if __name__ == "__main__":
    main()
