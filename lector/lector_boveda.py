#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# lector_boveda.py — Lector de la Bóveda para el ordenador (Linux y Windows).
#
# Abre una COPIA de la carpeta /carpeta_segura/ de la microSD del T-Deck con la contraseña maestra (o con el
# código de recuperación) y exporta los datos a una carpeta nueva del ordenador. No necesita el T-Deck.
#
# - Solo lee: nunca escribe, renombra ni borra nada en la carpeta que abre.
# - Lo exportado queda SIN cifrar: bórralo (y vacía la papelera) cuando ya no lo necesites.
# - El formato de la bóveda está explicado en docs/FORMATO.md.
#
# Necesita Python 3.9 o más nuevo y la librería «cryptography» (en Windows ARM, Python 3.11 o más nuevo).
# Instrucciones: lector/LEEME.md (en español) y lector/README.md (en inglés).
#
# Licencia GPL-3.0 (ver LICENSE en el repositorio de Bóveda).

import sys

VERSION_LECTOR = "1.3.0"

if sys.version_info < (3, 9):
    sys.stderr.write("E-LEC-13 Hace falta Python 3.9 o más nuevo / Python 3.9 or newer is required\n")
    sys.exit(1)

import csv
import datetime
import hashlib
import hmac
import json
import locale
import os
import re
import struct
import tarfile
import unicodedata
import urllib.parse
import wave

try:
    from cryptography.exceptions import InvalidTag
    from cryptography.hazmat.primitives import hashes, serialization
    from cryptography.hazmat.primitives.ciphers.aead import AESGCM
    from cryptography.hazmat.primitives.kdf.hkdf import HKDF
    from cryptography.hazmat.primitives.asymmetric.x25519 import X25519PrivateKey, X25519PublicKey
    HAY_CRIPTO = True
except ImportError:  # se avisa al abrir (E-LEC-12), con lo que hay que instalar
    HAY_CRIPTO = False

# ======================================================================================================
# Textos en español y en inglés. Cada error lleva su código E-LEC-NN, el mismo en los dos idiomas.
# ======================================================================================================
TEXTOS = {
    # --- Errores y avisos con código -----------------------------------------------------------------
    "E_SIN_CLAVES": (
        "No encuentro la bóveda en esa carpeta: falta claves.bvk (y su copia). Elige la carpeta "
        "«carpeta_segura» o la que la contiene. (E-LEC-01)",
        "I can't find the vault in that folder: claves.bvk (and its copy) is missing. Choose the "
        "«carpeta_segura» folder or the one that contains it. (E-LEC-01)"),
    "E_CLAVES_DANADAS": (
        "El archivo de claves y su copia están dañados: no se puede abrir la bóveda. (E-LEC-02)",
        "The key file and its copy are damaged: the vault can't be opened. (E-LEC-02)"),
    "E_CLAVES_NUEVAS": (
        "Esta bóveda es de una versión más nueva que este lector. Descarga el lector más reciente. (E-LEC-03)",
        "This vault is from a newer version than this reader. Download the latest reader. (E-LEC-03)"),
    "E_CONTRASENA": (
        "Contraseña o código de recuperación incorrectos. (E-LEC-04)",
        "Wrong password or recovery code. (E-LEC-04)"),
    "E_BD": (
        "No se puede leer la base de datos (boveda.bvd) ni ninguna de sus copias. (E-LEC-05)",
        "The database (boveda.bvd) and all its copies can't be read. (E-LEC-05)"),
    "A_BD_NUEVA": (
        "La base de datos es de una versión más nueva que este lector: se exporta lo que este lector "
        "conoce, pero puede faltar algo. Descarga el lector más reciente. (E-LEC-06)",
        "The database is from a newer version than this reader: what this reader knows is exported, but "
        "something may be missing. Download the latest reader. (E-LEC-06)"),
    "A_CABECERA": (
        "Aviso: el archivo de claves ha sido modificado fuera del T-Deck (su firma no coincide). Los datos "
        "se han abierto bien, pero comprueba que la copia es tuya. (E-LEC-07)",
        "Warning: the key file was modified outside the T-Deck (its signature doesn't match). The data "
        "opened fine, but check that the copy is yours. (E-LEC-07)"),
    "E_ARCHIVO": (
        "No se pudo descifrar el archivo «%s»: falta o está dañado. No se ha exportado. (E-LEC-08)",
        "The file «%s» couldn't be decrypted: it's missing or damaged. It wasn't exported. (E-LEC-08)"),
    "E_GRABACION": (
        "No se pudo descifrar la grabación «%s»: falta o está dañada. No se ha exportado. (E-LEC-09)",
        "The recording «%s» couldn't be decrypted: it's missing or damaged. It wasn't exported. (E-LEC-09)"),
    "E_ESCRIBIR": (
        "No se pudo escribir en la carpeta de destino: %s (E-LEC-10)",
        "Couldn't write to the destination folder: %s (E-LEC-10)"),
    "E_DESTINO_DENTRO": (
        "No exportes dentro de la carpeta de la bóveda: elige otra carpeta. (E-LEC-11)",
        "Don't export inside the vault folder: choose another folder. (E-LEC-11)"),
    "E_SIN_CRIPTO": (
        "Falta la librería «cryptography». Instálala (ver LEEME.md):\n"
        "  Windows: py -m pip install cryptography\n"
        "  Debian, Ubuntu, Raspberry Pi OS: sudo apt install python3-cryptography\n"
        "  Fedora: sudo dnf install python3-cryptography\n"
        "  Arch: sudo pacman -S python-cryptography (E-LEC-12)",
        "The «cryptography» library is missing. Install it (see README.md):\n"
        "  Windows: py -m pip install cryptography\n"
        "  Debian, Ubuntu, Raspberry Pi OS: sudo apt install python3-cryptography\n"
        "  Fedora: sudo dnf install python3-cryptography\n"
        "  Arch: sudo pacman -S python-cryptography (E-LEC-12)"),
    "E_SIN_TK": (
        "Falta tkinter, lo que dibuja la ventana. En Linux: sudo apt install python3-tk (Debian, Ubuntu, "
        "Raspberry Pi OS), sudo dnf install python3-tkinter (Fedora) o sudo pacman -S tk (Arch). En Windows, "
        "vuelve a instalar Python marcando «tcl/tk and IDLE». (E-LEC-14)",
        "tkinter, which draws the window, is missing. On Linux: sudo apt install python3-tk (Debian, Ubuntu, "
        "Raspberry Pi OS), sudo dnf install python3-tkinter (Fedora) or sudo pacman -S tk (Arch). On Windows, "
        "reinstall Python ticking «tcl/tk and IDLE». (E-LEC-14)"),
    "A_GRAB_CORTADA": (
        "La grabación «%s» se cortó (se fue la luz mientras grababa): se exporta lo que se guardó. (E-LEC-15)",
        "The recording «%s» was cut off (power was lost while recording): what was saved is exported. "
        "(E-LEC-15)"),
    "A_X25519": (
        "La clave de las grabaciones del archivo de claves está dañada: las grabaciones nuevas (desde la "
        "v0.7.17) no se pueden exportar. (E-LEC-20)",
        "The recordings key in the key file is damaged: the new recordings (since v0.7.17) can't be "
        "exported. (E-LEC-20)"),
    "A_RAPIDA_SIN_FIN": (
        "La grabación rápida «%s» no terminó de guardarse (se apagó mientras grababa): se exporta lo que se "
        "guardó. (E-LEC-21)",
        "The quick recording «%s» didn't finish saving (the device turned off while recording): what was "
        "saved is exported. (E-LEC-21)"),
    "A_COPIA_USADA": (
        "El archivo principal «%s» estaba dañado o faltaba: se ha usado «%s». (E-LEC-16)",
        "The main file «%s» was damaged or missing: «%s» was used instead. (E-LEC-16)"),
    "E_DESTINO_EXISTE": (
        "Ya existe una carpeta con ese nombre: no se pisa nada. Prueba otra vez. (E-LEC-17)",
        "A folder with that name already exists: nothing is overwritten. Try again. (E-LEC-17)"),
    "E_INESPERADO": (
        "Fallo inesperado del lector (%s). Avisa abriendo una incidencia en GitHub. (E-LEC-19)",
        "Unexpected reader failure (%s). Please report it by opening an issue on GitHub. (E-LEC-19)"),
    "E_TAR": (
        "No se puede abrir esa copia de seguridad (.tar): %s (E-LEC-22)",
        "That backup (.tar) can't be opened: %s (E-LEC-22)"),
    "A_TAR_INCOMPLETA": (
        "La copia de seguridad está incompleta: le falta MANIFIESTO.txt (la descarga se cortó). Se abre lo que "
        "hay, pero puede faltar algo. (E-LEC-23)",
        "The backup is incomplete: MANIFIESTO.txt is missing (the download was cut off). What is there is "
        "opened, but something may be missing. (E-LEC-23)"),
    "A_TAR_DANADA": (
        "La copia de seguridad está dañada: %d archivo(s) no coinciden con MANIFIESTO.txt (%s). Se abre lo que "
        "hay, pero puede faltar algo. (E-LEC-24)",
        "The backup is damaged: %d file(s) don't match MANIFIESTO.txt (%s). What is there is opened, but "
        "something may be missing. (E-LEC-24)"),
    "E_CARPETA": (
        "No se puede leer la carpeta elegida: %s (E-LEC-18)",
        "The chosen folder can't be read: %s (E-LEC-18)"),
    # --- Ventana --------------------------------------------------------------------------------------
    "TITULO": ("Lector de la Bóveda", "Bóveda Reader"),
    "CAMBIAR_IDIOMA": ("English", "Español"),
    "INTRO": (
        "Abre una copia de la carpeta «carpeta_segura» de la microSD del T-Deck y exporta tus datos.\n"
        "Usa siempre una COPIA en el ordenador, nunca la tarjeta original. Este programa solo lee: "
        "no cambia nada en la carpeta.",
        "Opens a copy of the «carpeta_segura» folder from the T-Deck's microSD and exports your data.\n"
        "Always use a COPY on the computer, never the original card. This program only reads: "
        "it changes nothing in the folder."),
    "CARPETA": ("Carpeta de la bóveda:", "Vault folder:"),
    "ELEGIR": ("Elegir…", "Choose…"),
    "ELEGIR_TAR": ("Copia (.tar)…", "Backup (.tar)…"),
    "TAR_TIPO": ("Copia de seguridad de la Bóveda", "Bóveda backup"),
    "SIN_CARPETA": ("(ninguna elegida)", "(none chosen)"),
    "CONTRASENA": (
        "Contraseña maestra o código de recuperación:",
        "Master password or recovery code:"),
    "VER": ("Ver", "Show"),
    "ABRIR": ("Abrir", "Open"),
    "ABRIENDO": (
        "Abriendo… (puede tardar unos segundos)",
        "Opening… (it may take a few seconds)"),
    "FALTA_CARPETA": ("Elige primero la carpeta de la bóveda.", "Choose the vault folder first."),
    "FALTA_CONTRASENA": ("Escribe la contraseña.", "Type the password."),
    "ABIERTA_MAESTRA": ("Bóveda abierta con la contraseña maestra.", "Vault opened with the master password."),
    "ABIERTA_RECUP": (
        "Bóveda abierta con el código de recuperación.",
        "Vault opened with the recovery code."),
    "QUE_EXPORTAR": ("¿Qué quieres exportar?", "What do you want to export?"),
    "AVISO_GRANDE": (
        "ATENCIÓN: lo que exportes queda SIN CIFRAR en este ordenador. Cualquiera que use el ordenador "
        "podrá leerlo. Exporta solo lo que necesites y bórralo cuando ya no haga falta.",
        "WARNING: what you export is stored UNENCRYPTED on this computer. Anyone who uses the computer "
        "will be able to read it. Export only what you need and delete it when you no longer need it."),
    "AVISO_TOTP": (
        "Las claves de dos pasos son de lo más delicado: con ellas, cualquiera puede sacar tus códigos "
        "de verificación. Expórtalas solo si de verdad las necesitas.",
        "Two-step keys are among the most sensitive data: with them, anyone can generate your "
        "verification codes. Export them only if you really need them."),
    "EXPORTAR": ("Exportar a una carpeta…", "Export to a folder…"),
    "EXPORTANDO": ("Exportando…", "Exporting…"),
    "NADA_ELEGIDO": ("No has elegido nada para exportar.", "You haven't chosen anything to export."),
    "CONFIRMAR_TITULO": ("¿Exportar sin cifrar?", "Export unencrypted?"),
    "CONFIRMAR": (
        "Lo exportado quedará SIN CIFRAR en:\n%s\n\n¿Seguir?",
        "The export will be UNENCRYPTED in:\n%s\n\nContinue?"),
    "CONFIRMAR_TOTP": (
        "\n\nIncluye las claves de dos pasos, que son de lo más delicado.",
        "\n\nIt includes the two-step keys, which are among the most sensitive data."),
    "HECHO_TITULO": ("Exportación terminada", "Export finished"),
    "HECHO": (
        "Exportado en:\n%s\n\nRECUERDA: bórralo (y vacía la papelera) cuando ya no lo necesites.",
        "Exported to:\n%s\n\nREMEMBER: delete it (and empty the trash) when you no longer need it."),
    "HECHO_AVISOS": ("\n\nAvisos:\n%s", "\n\nWarnings:\n%s"),
    "CERRAR": ("Cerrar la bóveda", "Close the vault"),
    "AVISOS": ("Avisos:", "Warnings:"),
    "ERROR": ("Error", "Error"),
    # --- Casillas (con cuántos hay) -------------------------------------------------------------------
    "C_NOTAS": ("Notas (%d)", "Notes (%d)"),
    "C_CLAVES": ("Contraseñas (%d)", "Passwords (%d)"),
    "C_HIST": (
        "Contraseñas antiguas y nuevas pendientes, en un archivo aparte (%d)",
        "Old passwords and pending new ones, in a separate file (%d)"),
    "C_ARCH": ("Archivos de Transferir (%d)", "Transfer files (%d)"),
    "C_GRAB": ("Grabaciones de voz, en .wav (%d)", "Voice recordings, as .wav (%d)"),
    "C_DIAS": ("Notas del calendario (%d)", "Calendar notes (%d)"),
    "C_LUGARES": ("Lugares (%d)", "Places (%d)"),
    "C_TOTP": ("Claves de dos pasos (%d) — delicado", "Two-step keys (%d) — sensitive"),
    "C_CALC": ("Historial de la calculadora (%d)", "Calculator history (%d)"),
    "C_REDES": ("Redes Wi-Fi (%d)", "Wi-Fi networks (%d)"),
    # --- Lo que se escribe en los archivos exportados -------------------------------------------------
    "X_LEEME_NOMBRE": ("LEEME_PRIMERO.txt", "READ_ME_FIRST.txt"),
    "X_LEEME": (
        "Datos exportados de la Bóveda con el Lector de la Bóveda %s, el %s.\n\n"
        "ATENCIÓN: todo lo que hay en esta carpeta está SIN CIFRAR.\n"
        "Cuando ya no lo necesites, borra la carpeta entera y vacía la papelera.\n",
        "Data exported from Bóveda with the Bóveda Reader %s, on %s.\n\n"
        "WARNING: everything in this folder is UNENCRYPTED.\n"
        "When you no longer need it, delete the whole folder and empty the trash.\n"),
    "X_CARPETA": ("Boveda_exportada_%s", "Boveda_export_%s"),
    "X_DIR_NOTAS": ("notas", "notes"),
    "X_DIR_ARCH": ("archivos", "files"),
    "X_DIR_GRAB": ("grabaciones", "recordings"),
    "X_CLAVES_MIAS": ("contrasenas_mias.csv", "passwords_mine.csv"),
    "X_CLAVES_GOOGLE": ("contrasenas_google.csv", "passwords_google.csv"),
    "X_CLAVES_TODAS": ("contrasenas_todas.csv", "passwords_all.csv"),
    "X_COL_GRUPO": ("grupo", "group"),
    "X_GRUPO_MIAS": ("Mías", "Mine"),
    "X_GRUPO_GOOGLE": ("Google", "Google"),
    "X_HIST": ("contrasenas_antiguas.csv", "old_passwords.csv"),
    "X_DIAS": ("calendario.txt", "calendar.txt"),
    "X_LUGARES": ("lugares.txt", "places.txt"),
    "X_TOTP": ("claves_dos_pasos.txt", "two_step_keys.txt"),
    "X_CALC": ("calculadora.txt", "calculator.txt"),
    "X_REDES": ("redes_wifi.txt", "wifi_networks.txt"),
    "X_SIN_TITULO": ("Sin título", "Untitled"),
    "X_COLOR": ("Color", "Colour"),
    "X_MODIFICADA": ("Modificada", "Modified"),
    "X_SIN_FECHA": ("sin fecha", "no date"),
    "X_COLORES": (
        "ámbar,turquesa,verde,rojo,violeta,azul,rosa,gris",
        "amber,turquoise,green,red,violet,blue,pink,grey"),
    "X_HIST_CAB": (
        "nombre,web,usuario,estado,contraseña,dejó de usarse",
        "name,url,username,status,password,stopped being used"),
    "X_ANTIGUA": ("antigua", "old"),
    "X_PENDIENTE": ("nueva pendiente (sin confirmar)", "pending new one (not confirmed)"),
    "X_DIAS_CAB": ("Notas del calendario", "Calendar notes"),
    "X_LUGARES_CAB": ("Lugares guardados (latitud, longitud)", "Saved places (latitude, longitude)"),
    "X_TOTP_CAB": (
        "Claves de dos pasos (TOTP)\n\n"
        "ATENCIÓN: esto es de lo más delicado. Con estas claves, cualquiera puede sacar tus códigos de "
        "verificación. Bórralo en cuanto las hayas pasado a otra aplicación.\n"
        "Cada clave trae también un enlace otpauth:// para pasarla a una aplicación de códigos.\n",
        "Two-step keys (TOTP)\n\n"
        "WARNING: this is among the most sensitive data. With these keys, anyone can generate your "
        "verification codes. Delete it as soon as you've moved them to another app.\n"
        "Each key also has an otpauth:// link to move it to an authenticator app.\n"),
    "X_TOTP_CLAVE": ("Clave", "Key"),
    "X_TOTP_CIFRAS": ("Cifras", "Digits"),
    "X_TOTP_PERIODO": ("Cada (segundos)", "Every (seconds)"),
    "X_TOTP_ALGO": ("Algoritmo", "Algorithm"),
    "X_TOTP_ENLACE": ("Enlace", "Link"),
    "X_CALC_CAB": ("Historial de la calculadora (la más vieja primero)",
                   "Calculator history (oldest first)"),
    "X_REDES_CAB": ("Redes Wi-Fi autorizadas", "Authorised Wi-Fi networks"),
    "X_RED": ("Red", "Network"),
    "X_CLAVE_WIFI": ("Contraseña", "Password"),
    "X_GRAB_SIN_NOMBRE": ("grabacion", "recording"),
    "X_RAPIDA_SIN_NOMBRE": ("grabacion rapida", "quick recording"),
    "X_ARCH_SIN_NOMBRE": ("archivo", "file"),
}

IDIOMAS = ("es", "en")
_idioma = 0  # 0 español, 1 inglés


def idioma_del_sistema():
    """0 si el ordenador está en español, 1 si no."""
    nombres = []
    for var in ("LC_ALL", "LC_MESSAGES", "LANG", "LANGUAGE"):
        if os.environ.get(var):
            nombres.append(os.environ[var])
    try:
        nombres.append(locale.getlocale()[0] or "")
    except (ValueError, TypeError):
        pass
    if sys.platform == "win32":
        try:
            import ctypes
            lcid = ctypes.windll.kernel32.GetUserDefaultUILanguage()
            if (lcid & 0x3FF) == 0x0A:  # LANG_SPANISH
                return 0
            return 1
        except Exception:
            pass
    for n in nombres:
        n = n.lower()
        if n.startswith("es") or n.startswith("spanish"):
            return 0
        if n:
            return 1
    return 0


def poner_idioma(i):
    global _idioma
    _idioma = 1 if i else 0


def tr(clave, *args):
    t = TEXTOS[clave][_idioma]
    return t % args if args else t


class ErrorLector(Exception):
    """Error con su texto (TEXTOS) y sus datos."""

    def __init__(self, clave, *args):
        super().__init__(clave)
        self.clave = clave
        self.args_texto = args

    def texto(self):
        return tr(self.clave, *self.args_texto)


# ======================================================================================================
# Formato de la bóveda (docs/FORMATO.md). Solo lectura.
# ======================================================================================================
CARPETA_SEGURA = "carpeta_segura"
MANIFIESTO = "MANIFIESTO.txt"  # (al final de la copia de seguridad .tar de Transferir)
ARCHIVO_CLAVES = "claves.bvk"
ARCHIVO_CLAVES_COPIA = "claves_copia.bvk"
ARCHIVO_BD = "boveda.bvd"
COPIAS_BD = 3

CAB_TAM = 904      # versión 1 (hasta la V7)
CAB_TAM_V2 = 996   # versión 2 (V8): + el par X25519 de las grabaciones
CAB_MAGIA = b"BVDK"
CAB_VERSION = 1
CAB_VERSION_X25519 = 2
CAB_KDF_PBKDF2 = 1
CAB_MIN_ITER = 1000
CAB_MAX_ITER = 10000000
CAB_MAX_PREGUNTAS = 3
O_VERSION, O_KDF, O_NPREG, O_ITER = 4, 5, 7, 8
O_SAL_M, O_NONCE_M, O_DEK_M, O_TAG_M = 16, 48, 60, 92
O_SAL_R, O_NONCE_R, O_DEK_R, O_TAG_R = 108, 140, 172, 204
O_FIN_V1, O_FIN_V2 = 840, 932   # dónde empiezan el HMAC y la suma (v1 y v2)
O_SUMA_MIN = O_FIN_V1 + 32
O_XPUB, O_XNONCE, O_XPRIV, O_XTAG = 840, 872, 884, 916

CONT_MAGIA = b"BVDA"
CONT_CAB = 56
CONT_MAX = 8 * 1024 * 1024
CONT_BASE_DATOS, CONT_ARCHIVO, CONT_GRABACION, CONT_GRAB_INFO = 1, 3, 4, 5
FLUJO_MODO_DEK, FLUJO_MODO_PUBLICA = 1, 2
TAG = 16
BD_VERSION = 7  # la más nueva que conoce este lector

INFO_CABECERA = b"BVDK v1 cabecera"
INFO_CONTENEDOR = b"BVDA v1"
INFO_FLUJO = b"BVDA v1 flujo"
INFO_FLUJO_X25519 = b"BVDA v1 flujo x25519"
INFO_X25519 = b"BVDK v2 x25519"
RAPIDAS = "rapidas"
RAP_MAGIA = b"BVRI"

FID_RE = re.compile(r"^[0-9a-f]{16}$")


def borrar(b):
    """Pone a cero un bytearray (lo que Python deja borrar de la memoria)."""
    if isinstance(b, bytearray):
        for i in range(len(b)):
            b[i] = 0


def leer(ruta, maximo):
    """Lee un archivo entero (solo lectura). None si no existe, no se puede leer o pasa de 'maximo'."""
    try:
        with open(ruta, "rb") as f:
            d = f.read(maximo + 1)
    except OSError:
        return None
    return d if len(d) <= maximo else None


def hkdf(clave, sal, info):
    return HKDF(algorithm=hashes.SHA256(), length=32, salt=sal, info=info).derive(bytes(clave))


def gcm_descifrar(clave, nonce, aad, cifrado_y_tag):
    """Datos en claro, o None si la etiqueta no coincide."""
    try:
        return AESGCM(bytes(clave)).decrypt(nonce, cifrado_y_tag, aad)
    except InvalidTag:
        return None


def o_hmac(b):
    """Dónde empieza el HMAC de la cabecera: 840 (versión 1) o 932 (versión 2)."""
    return O_FIN_V2 if b[O_VERSION] >= CAB_VERSION_X25519 else O_FIN_V1


def cab_desde_bytes(b):
    """Comprueba la cabecera de claves como el firmware (cab_desde_bytes). Devuelve: 'ok', 'nueva' o 'mal'."""
    if b is None or len(b) < CAB_TAM or b[0:4] != CAB_MAGIA:
        return "mal"
    if b[O_VERSION] > CAB_VERSION_X25519 or b[O_KDF] > CAB_KDF_PBKDF2:
        # (de una versión más nueva: su tamaño no se conoce, pero la suma va siempre en los 32 últimos bytes)
        ok = len(b) >= O_SUMA_MIN and hmac.compare_digest(hashlib.sha256(b[:-32]).digest(), b[-32:])
        return "nueva" if ok else "mal"
    suma = o_hmac(b) + 32
    if len(b) != suma + 32 or not hmac.compare_digest(hashlib.sha256(b[:suma]).digest(), b[suma:suma + 32]):
        return "mal"
    it = struct.unpack_from("<I", b, O_ITER)[0]
    if (b[O_VERSION] not in (CAB_VERSION, CAB_VERSION_X25519) or b[O_KDF] != CAB_KDF_PBKDF2
            or b[O_NPREG] > CAB_MAX_PREGUNTAS or it < CAB_MIN_ITER or it > CAB_MAX_ITER):
        return "mal"
    return "ok"


# ======================================================================================================
# De dónde se leen los archivos de la bóveda: una carpeta o la copia de seguridad (.tar) de Transferir.
# Las rutas son relativas a la carpeta de la bóveda y con «/» («backup/boveda.bvd.1»). Solo lectura.
# ======================================================================================================
class OrigenCarpeta:
    def __init__(self, carpeta):
        self.carpeta = carpeta
        self.ruta_real = carpeta  # (exportar nunca escribe dentro)

    def _r(self, rel):
        return os.path.join(self.carpeta, *rel.split("/"))

    def leer(self, rel, maximo):
        return leer(self._r(rel), maximo)

    def existe(self, rel):
        return os.path.exists(self._r(rel))

    def abrir(self, rel):
        """Archivo binario abierto (o None)."""
        ruta = self._r(rel)
        try:
            return open(ruta, "rb")
        except OSError:
            return None

    def tam(self, rel):
        try:
            return os.path.getsize(self._r(rel))
        except OSError:
            return -1

    def listar(self, rel):
        try:
            return os.listdir(self._r(rel))
        except OSError:
            return []

    def cerrar(self):
        pass


class OrigenTar:
    """La copia de seguridad de Transferir (V9): un .tar con carpeta_segura/… y MANIFIESTO.txt al final. Se lee
    tal cual, sin descomprimir nada en el disco. Comprueba el MANIFIESTO (tamaño y SHA-256 de cada archivo)."""

    def __init__(self, ruta, avisos):
        self.ruta_real = None
        try:
            self.tar = tarfile.open(ruta, "r:")
        except (OSError, tarfile.TarError) as e:
            raise ErrorLector("E_TAR", getattr(e, "strerror", None) or str(e))
        self.miembros = {}
        hay_manifiesto = False
        try:
            for m in self.tar:
                if m.name == MANIFIESTO:
                    hay_manifiesto = True
                    self.manifiesto = m
                elif m.isfile() and m.name.startswith(CARPETA_SEGURA + "/"):
                    rel = m.name[len(CARPETA_SEGURA) + 1:]
                    if rel and ".." not in rel.split("/"):
                        self.miembros[rel] = m
        except (OSError, tarfile.TarError):
            hay_manifiesto = False  # (cortada a mitad de un archivo: se usa lo que se leyó entero)
        if not hay_manifiesto:
            avisos.append(tr("A_TAR_INCOMPLETA"))
        else:
            self._comprobar(avisos)

    def _comprobar(self, avisos):
        texto = self._datos(self.manifiesto)
        mal = []
        vistos = set()
        for linea in (texto or b"").decode("utf-8", errors="replace").splitlines():
            p = linea.split(" ", 2)
            if len(p) != 3 or len(p[0]) != 64 or not p[2].startswith(CARPETA_SEGURA + "/"):
                continue
            rel = p[2][len(CARPETA_SEGURA) + 1:]
            vistos.add(rel)
            m = self.miembros.get(rel)
            d = self._datos(m) if m is not None else None
            if d is None or str(len(d)) != p[1] or hashlib.sha256(d).hexdigest() != p[0]:
                mal.append(rel)
        mal += sorted(r for r in self.miembros if r not in vistos)
        if mal:
            avisos.append(tr("A_TAR_DANADA", len(mal), ", ".join(mal[:5]) + (" …" if len(mal) > 5 else "")))

    def _datos(self, m):
        try:
            f = self.tar.extractfile(m)
            return f.read() if f else None
        except (OSError, tarfile.TarError):
            return None

    def leer(self, rel, maximo):
        m = self.miembros.get(rel)
        if m is None or m.size > maximo:
            return None
        return self._datos(m)

    def existe(self, rel):
        return rel in self.miembros

    def abrir(self, rel):
        m = self.miembros.get(rel)
        if m is None:
            return None
        try:
            return self.tar.extractfile(m)
        except (OSError, tarfile.TarError):
            return None

    def tam(self, rel):
        m = self.miembros.get(rel)
        return m.size if m is not None else -1

    def listar(self, rel):
        pref = rel.rstrip("/") + "/"
        return [r[len(pref):] for r in self.miembros if r.startswith(pref) and "/" not in r[len(pref):]]

    def cerrar(self):
        try:
            self.tar.close()
        except OSError:
            pass


def es_tar(ruta):
    return os.path.isfile(ruta) and ruta.lower().endswith(".tar")


def buscar_carpeta(elegida, avisos=None):
    """De dónde leer la bóveda: la copia de seguridad (.tar) elegida, o la carpeta elegida si tiene claves.bvk (o
    su copia), o su «carpeta_segura»."""
    if es_tar(elegida):
        o = OrigenTar(elegida, avisos if avisos is not None else [])
        if not (o.existe(ARCHIVO_CLAVES) or o.existe(ARCHIVO_CLAVES_COPIA)):
            o.cerrar()
            raise ErrorLector("E_SIN_CLAVES")
        return o
    for c in (elegida, os.path.join(elegida, CARPETA_SEGURA)):
        if (os.path.isfile(os.path.join(c, ARCHIVO_CLAVES)) or
                os.path.isfile(os.path.join(c, ARCHIVO_CLAVES_COPIA))):
            return OrigenCarpeta(c)
    if not os.path.isdir(elegida):
        raise ErrorLector("E_CARPETA", elegida)
    raise ErrorLector("E_SIN_CLAVES")


def cargar_cabecera(origen, avisos):
    """Los 904 (versión 1) o 996 bytes (versión 2) de la cabecera buena: la principal, su .tmp, la copia o el .tmp de la copia (como el
    firmware). Nunca repara nada."""
    hay_nueva = False
    hay_alguna = False
    candidatos = (ARCHIVO_CLAVES, ARCHIVO_CLAVES + ".tmp", ARCHIVO_CLAVES_COPIA, ARCHIVO_CLAVES_COPIA + ".tmp")
    for i, nombre in enumerate(candidatos):
        b = origen.leer(nombre, CAB_TAM_V2 + 64)
        if b is None:
            if origen.existe(nombre):
                hay_alguna = True
            continue
        hay_alguna = True
        r = cab_desde_bytes(b)
        if r == "ok":
            if i > 0:
                avisos.append(tr("A_COPIA_USADA", ARCHIVO_CLAVES, nombre))
            return b
        hay_nueva = hay_nueva or r == "nueva"
    if hay_nueva:
        raise ErrorLector("E_CLAVES_NUEVAS")
    if not hay_alguna:
        raise ErrorLector("E_SIN_CLAVES")
    raise ErrorLector("E_CLAVES_DANADAS")


def normalizar_codigo(texto):
    """Código de recuperación normalizado (25 caracteres base32), o None. Igual que codigo_rec_normalizar."""
    out = []
    for c in texto:
        if c in " -.\t":
            continue
        if "a" <= c <= "z":
            c = c.upper()
        c = {"0": "O", "1": "I", "8": "B"}.get(c, c)
        if not ("A" <= c <= "Z" or "2" <= c <= "7") or len(out) >= 25:
            return None
        out.append(c)
    return "".join(out) if len(out) == 25 else None


def aad_ranura(cab, ranura, sal):
    # magia, 1, KDF, N (4 bytes), 'M' o 'R' y su sal (como aad_ranura del firmware: siempre 1, también en la
    # cabecera de la versión 2, que guarda las mismas ranuras)
    return cab[0:4] + b"\x01" + cab[O_KDF:O_KDF + 1] + cab[O_ITER:O_ITER + 4] + ranura + sal


def desenvolver(cab, secreto, ranura):
    """DEK (bytearray) si 'secreto' abre la ranura 'M' (maestra) o 'R' (recuperación); si no, None."""
    if ranura == b"M":
        o_sal, o_nonce, o_dek, o_tag = O_SAL_M, O_NONCE_M, O_DEK_M, O_TAG_M
    else:
        o_sal, o_nonce, o_dek, o_tag = O_SAL_R, O_NONCE_R, O_DEK_R, O_TAG_R
    sal = cab[o_sal:o_sal + 32]
    n = struct.unpack_from("<I", cab, O_ITER)[0]
    k = bytearray(hashlib.pbkdf2_hmac("sha256", bytes(secreto), sal, n, 32))
    try:
        dek = gcm_descifrar(k, cab[o_nonce:o_nonce + 12], aad_ranura(cab, ranura, sal),
                            cab[o_dek:o_dek + 32] + cab[o_tag:o_tag + 16])
    finally:
        borrar(k)
    return bytearray(dek) if dek is not None else None


def abrir_dek(cab, contrasena):
    """(DEK, 'maestra' o 'recuperacion'). La contraseña va tal cual (UTF-8, NFC como la escribe el T-Deck);
    si además tiene forma de código de recuperación, se prueba también como código. El código de coacción
    no abre nada: el lector ni siquiera lo comprueba."""
    secreto = bytearray(unicodedata.normalize("NFC", contrasena).encode("utf-8"))
    try:
        dek = desenvolver(cab, secreto, b"M") if secreto else None
        if dek is not None:
            return dek, "maestra"
    finally:
        borrar(secreto)
    codigo = normalizar_codigo(contrasena)
    if codigo:
        dek = desenvolver(cab, bytearray(codigo.encode("ascii")), b"R")
        if dek is not None:
            return dek, "recuperacion"
    raise ErrorLector("E_CONTRASENA")


def comprobar_hmac_cabecera(cab, dek):
    k = hkdf(dek, None, INFO_CABECERA)
    oh = o_hmac(cab)
    h = hmac.new(k, cab[:oh], hashlib.sha256).digest()
    return hmac.compare_digest(h, cab[oh:oh + 32])


def x25519_privada(cab, dek):
    """(V8) La privada X25519 de las grabaciones (bytearray), desenvuelta con la DEK y comprobada contra la
    pública de la cabecera; None si la cabecera es de la versión 1 o no cuadra."""
    if cab[O_VERSION] < CAB_VERSION_X25519:
        return None
    pub = cab[O_XPUB:O_XPUB + 32]
    k = bytearray(hkdf(dek, None, INFO_X25519))
    try:
        priv = gcm_descifrar(k, cab[O_XNONCE:O_XNONCE + 12], CAB_MAGIA + b"X" + pub,
                             cab[O_XPRIV:O_XPRIV + 32] + cab[O_XTAG:O_XTAG + 16])
    finally:
        borrar(k)
    if priv is None:
        return None
    priv = bytearray(priv)
    calculada = _pub_raw(priv)
    if not hmac.compare_digest(calculada, pub):
        borrar(priv)
        return None
    return priv


def _pub_raw(priv):
    return X25519PrivateKey.from_private_bytes(bytes(priv)).public_key().public_bytes(
        serialization.Encoding.Raw, serialization.PublicFormat.Raw)


def cont_descifrar(dek, d, tipo):
    """Contenedor de bloque único (modo 0): los datos en claro, o None si no es válido o no descifra."""
    if d is None or len(d) < CONT_CAB + TAG or d[0:4] != CONT_MAGIA or d[4] != 1 or d[6] != 0:
        return None
    longitud = struct.unpack_from("<I", d, 52)[0]
    if longitud > CONT_MAX or longitud + CONT_CAB + TAG != len(d) or d[5] != tipo:
        return None
    k = hkdf(dek, d[8:40], INFO_CONTENEDOR)
    return gcm_descifrar(k, d[40:52], d[:CONT_CAB], d[CONT_CAB:])


def cargar_datos(origen, nombre, dek, tipo, copias, avisos):
    """Como datos_cargar del firmware: el archivo, su .tmp y backup/<nombre>.1 … .copias; el primero que
    descifra. Nunca repara ni renombra nada."""
    dirn, _, base = nombre.rpartition("/")
    candidatos = [nombre, nombre + ".tmp"]
    candidatos += [(dirn + "/" if dirn else "") + "backup/%s.%d" % (base, i) for i in range(1, copias + 1)]
    for i, c in enumerate(candidatos):
        claro = cont_descifrar(dek, origen.leer(c, CONT_CAB + CONT_MAX + TAG), tipo)
        if claro is not None:
            if i > 0:
                avisos.append(tr("A_COPIA_USADA", nombre, c))
            return claro
    return None


def flujo_subclave(cab, dek, par):
    """Subclave de un archivo en flujo. Modo 1: HKDF(DEK, sal). Modo 2 (V8, con la clave pública):
    HKDF(sal = efímera ‖ pública de la bóveda, X25519(privada de la bóveda, efímera)). 'par' = (privada,
    pública) de la bóveda o None. None si no se puede (modo 2 sin par, o un secreto todo ceros)."""
    if cab[6] == FLUJO_MODO_DEK:
        return hkdf(dek, cab[8:40], INFO_FLUJO)
    if cab[6] != FLUJO_MODO_PUBLICA or par is None:
        return None
    priv, pub = par
    efimera = bytes(cab[8:40])
    try:
        secreto = bytearray(X25519PrivateKey.from_private_bytes(bytes(priv)).exchange(
            X25519PublicKey.from_public_bytes(efimera)))
    except ValueError:  # (todo ceros: se rechaza, como en el T-Deck)
        return None
    try:
        return hkdf(secreto, efimera + bytes(pub), INFO_FLUJO_X25519)
    finally:
        borrar(secreto)


def flujo_descifrar(dek, origen, rel, cortada, par=None, tipo=CONT_GRABACION, maximo=None):
    """Grabación cifrada en flujo (modo 1 con la DEK; modo 2 con el par X25519 'par', V8). Devuelve (audio,
    completa) o (None, False) si está dañada. 'cortada': la base de datos la tiene como «grabando» (se fue la
    luz, o se bloqueó mientras grababa): se dan por buenos los bloques llenos que descifran en orden aunque
    falte el final, como hace el T-Deck al recuperarla."""
    f = origen.abrir(rel)
    if f is None:
        return None, False
    with f:
        cab = f.read(CONT_CAB)
        if (len(cab) != CONT_CAB or cab[0:4] != CONT_MAGIA or cab[4] != 1 or cab[5] != tipo
                or cab[6] not in (FLUJO_MODO_DEK, FLUJO_MODO_PUBLICA)):
            return None, False
        bloque = struct.unpack_from("<I", cab, 52)[0]
        if bloque != 8192:
            return None, False
        if maximo is not None and origen.tam(rel) > CONT_CAB + maximo:
            return None, False
        k = flujo_subclave(cab, dek, par)
        if k is None:
            return None, False
        aes = AESGCM(k)
        prefijo = cab[40:47]
        audio = bytearray()
        i = 0
        trozo = f.read(bloque + TAG)
        while True:
            if len(trozo) < TAG:  # falta el final
                return (bytes(audio), False) if cortada else (None, False)
            siguiente = f.read(bloque + TAG) if len(trozo) == bloque + TAG else b""
            if siguiente:  # bloque intermedio (lleno)
                marcas = (0,)
            elif len(trozo) == bloque + TAG:  # lleno y sin nada detrás: le falta el final
                marcas = ()
                if cortada:
                    marcas = (0,)
            else:  # el último: marca 1 (normal) o 2 (cerrado tras un corte de luz)
                marcas = (1, 2)
            claro = None
            for m in marcas:
                try:
                    claro = aes.decrypt(prefijo + struct.pack(">I", i) + bytes([m]), trozo, cab)
                    marca = m
                    break
                except InvalidTag:
                    continue
            if claro is None:
                return (bytes(audio), False) if cortada else (None, False)
            audio += claro
            if marca in (1, 2):
                return bytes(audio), True
            if not siguiente:  # (cortada) último bloque lleno sin final
                return bytes(audio), False
            trozo = siguiente
            i += 1


# ======================================================================================================
# La bóveda abierta: lee la base de datos y lo exporta.
# ======================================================================================================
def _txt(v):
    return v if isinstance(v, str) else ""


def _num(v, defecto=0):
    return v if isinstance(v, int) and not isinstance(v, bool) else defecto


def _lista(v):
    return [o for o in v if isinstance(o, dict)] if isinstance(v, list) else []


class Boveda:
    """Una bóveda abierta (solo lectura)."""

    def __init__(self, elegida, contrasena):
        if not HAY_CRIPTO:
            raise ErrorLector("E_SIN_CRIPTO")
        self.avisos = []
        self.origen = buscar_carpeta(elegida, self.avisos)
        try:
            cab = cargar_cabecera(self.origen, self.avisos)
            self.dek, self.como = abrir_dek(cab, contrasena)
        except ErrorLector:
            self.origen.cerrar()
            raise
        self.par = None
        if not comprobar_hmac_cabecera(cab, self.dek):
            self.avisos.append(tr("A_CABECERA"))
        elif cab[O_VERSION] >= CAB_VERSION_X25519:
            # (V8) El par de las grabaciones: solo si la firma de la cabecera cuadra (si alguien cambió la
            # pública, ya se avisa arriba).
            priv = x25519_privada(cab, self.dek)
            if priv is None:
                self.avisos.append(tr("A_X25519"))
            else:
                self.par = (priv, bytes(cab[O_XPUB:O_XPUB + 32]))
        claro = cargar_datos(self.origen, ARCHIVO_BD, self.dek, CONT_BASE_DATOS, COPIAS_BD, self.avisos)
        if claro is None:
            self.cerrar()
            raise ErrorLector("E_BD")
        try:
            raiz = json.loads(claro.decode("utf-8", errors="replace"))
        except ValueError:
            self.cerrar()
            raise ErrorLector("E_BD")
        if not isinstance(raiz, dict) or _num(raiz.get("v")) < 1:
            self.cerrar()
            raise ErrorLector("E_BD")
        self.version_bd = _num(raiz.get("v"))
        if self.version_bd > BD_VERSION:
            self.avisos.append(tr("A_BD_NUEVA"))
        self.notas = _lista(raiz.get("notas"))
        self.claves = _lista(raiz.get("claves"))
        for c in self.claves:  # grupo: hasta la versión 5 todas venían del CSV de Google
            c["_google"] = self.version_bd < 5 or _num(c.get("g")) == 1
        self.dias = sorted(_lista(raiz.get("dias")), key=lambda o: _num(o.get("f")))
        self.lugares = _lista(raiz.get("lugares"))
        self.totp = _lista(raiz.get("totp"))
        self.calc = _lista(raiz.get("calc"))
        self.redes = _lista(raiz.get("redes"))
        self.archivos = [o for o in _lista(raiz.get("arch")) if FID_RE.match(_txt(o.get("f")))]
        self.grabaciones = [o for o in _lista(raiz.get("grab")) if FID_RE.match(_txt(o.get("f")))]
        self.rapidas = self._buscar_rapidas()

    def _buscar_rapidas(self):
        """(V8) Las grabaciones rápidas que aún están en rapidas/ (las de la pantalla de la contraseña que no
        han pasado a la Grabadora): los identificadores con audio (.bvg), en orden."""
        nombres = self.origen.listar(RAPIDAS)
        return sorted(n[:-4] for n in nombres if n.endswith(".bvg") and FID_RE.match(n[:-4]))

    def _rapida_info(self, fid):
        """(nombre, fecha) del archivo de nombre y fecha de la rápida 'fid'; ("", 0) si falta o está dañado."""
        claro, completa = flujo_descifrar(self.dek, self.origen, RAPIDAS + "/" + fid + ".bvi", False, self.par, CONT_GRAB_INFO, 10 + 64 + TAG)
        if claro is None or not completa or len(claro) < 10 or claro[0:4] != RAP_MAGIA or claro[4] != 1 \
                or claro[9] + 10 != len(claro):
            return "", 0
        fecha = struct.unpack_from("<I", claro, 5)[0]
        return claro[10:].decode("utf-8", errors="replace"), fecha

    def cerrar(self):
        borrar(self.dek)
        if self.par:
            borrar(self.par[0])
        self.par = None
        self.rapidas = []
        self.notas = self.claves = self.dias = self.lugares = self.totp = []
        self.calc = self.redes = self.archivos = self.grabaciones = []
        self.origen.cerrar()

    def num_historial(self):
        return sum(len(_lista(c.get("h"))) + (1 if _txt(c.get("pp")) else 0) for c in self.claves)

    def cuantos(self):
        return {
            "notas": len(self.notas), "claves": len(self.claves), "hist": self.num_historial(),
            "arch": len(self.archivos), "grab": len(self.grabaciones) + len(self.rapidas), "dias": len(self.dias),
            "lugares": len(self.lugares), "totp": len(self.totp), "calc": len(self.calc),
            "redes": len(self.redes),
        }

    # --- Exportar ----------------------------------------------------------------------------------
    def exportar(self, destino_padre, que, ahora=None):
        """Crea una carpeta NUEVA dentro de 'destino_padre' con lo elegido en 'que' (conjunto de claves de
        cuantos()). Devuelve (ruta de la carpeta, avisos)."""
        ahora = ahora or datetime.datetime.now()
        padre = os.path.realpath(destino_padre)
        if self.origen.ruta_real:  # (de un .tar no hay carpeta que proteger: se lee del archivo)
            boveda = os.path.realpath(self.origen.ruta_real)
            p_, b_ = os.path.normcase(padre), os.path.normcase(boveda)  # (Windows: sin mirar mayúsculas)
            if p_ == b_ or p_.startswith(b_.rstrip(os.sep) + os.sep):
                raise ErrorLector("E_DESTINO_DENTRO")
        destino = os.path.join(padre, tr("X_CARPETA", ahora.strftime("%Y-%m-%d_%H%M%S")))
        try:
            os.mkdir(destino, 0o700)
        except FileExistsError:
            raise ErrorLector("E_DESTINO_EXISTE")
        except OSError as e:
            raise ErrorLector("E_ESCRIBIR", e.strerror or str(e))
        avisos = []
        try:
            self._escribir_txt(destino, tr("X_LEEME_NOMBRE"),
                               tr("X_LEEME", VERSION_LECTOR, ahora.strftime("%Y-%m-%d %H:%M")))
            if "notas" in que:
                self._exp_notas(destino)
            if "claves" in que:
                self._exp_claves(destino)
            if "hist" in que:
                self._exp_historial(destino)
            if "arch" in que:
                self._exp_archivos(destino, avisos)
            if "grab" in que:
                self._exp_grabaciones(destino, avisos)
            if "dias" in que:
                self._exp_dias(destino)
            if "lugares" in que:
                self._exp_lugares(destino)
            if "totp" in que:
                self._exp_totp(destino)
            if "calc" in que:
                self._exp_calc(destino)
            if "redes" in que:
                self._exp_redes(destino)
        except OSError as e:
            raise ErrorLector("E_ESCRIBIR", e.strerror or str(e))
        return destino, avisos

    @staticmethod
    def _abrir_nuevo(ruta, binario=False):
        """Abre un archivo NUEVO (nunca pisa uno que exista), solo legible por el usuario."""
        fd = os.open(ruta, os.O_WRONLY | os.O_CREAT | os.O_EXCL | getattr(os, "O_BINARY", 0), 0o600)
        if binario:
            return os.fdopen(fd, "wb")
        return os.fdopen(fd, "w", encoding="utf-8", newline="")

    def _escribir_txt(self, dirn, nombre, texto):
        with self._abrir_nuevo(os.path.join(dirn, nombre)) as f:
            f.write(texto.replace("\r\n", "\n").replace("\n", os.linesep))

    def _subcarpeta(self, destino, clave):
        d = os.path.join(destino, tr(clave))
        os.mkdir(d, 0o700)
        return d

    def _exp_notas(self, destino):
        d = self._subcarpeta(destino, "X_DIR_NOTAS")
        usados = set()
        colores = tr("X_COLORES").split(",")
        for i, n in enumerate(self.notas, 1):
            titulo = _txt(n.get("t")) or tr("X_SIN_TITULO")
            c = _num(n.get("c"))
            texto = "%s\n%s\n%s: %s\n%s: %s\n\n%s\n" % (
                titulo, "=" * min(len(titulo), 60), tr("X_COLOR"), colores[c] if 0 <= c < 8 else "?",
                tr("X_MODIFICADA"), fecha_hora(_num(n.get("m"))), _txt(n.get("x")))
            self._escribir_txt(d, nombre_unico(usados, "%03d - %s" % (i, titulo), ".txt"), texto)

    def _exp_claves(self, destino):
        # Un archivo por grupo («Mías» y «Google») con las columnas del CSV de Google
        # (name,url,username,password,note), que importan otros gestores, y otro con todas, con una columna más
        # con el grupo. Ordenadas por grupo y por nombre.
        cab = ["name", "url", "username", "password", "note"]
        grupos = [(False, "X_CLAVES_MIAS", "X_GRUPO_MIAS"), (True, "X_CLAVES_GOOGLE", "X_GRUPO_GOOGLE")]
        filas = {g: [[_txt(c.get(k)) for k in ("n", "w", "u", "p", "o")]
                     for c in sorted((c for c in self.claves if c["_google"] == g), key=clave_orden)]
                 for g, _, _ in grupos}
        for g, archivo, _ in grupos:
            with self._abrir_nuevo(os.path.join(destino, tr(archivo))) as f:
                w = csv.writer(f, lineterminator="\r\n")
                w.writerow(cab)
                w.writerows(filas[g])
        with self._abrir_nuevo(os.path.join(destino, tr("X_CLAVES_TODAS"))) as f:
            w = csv.writer(f, lineterminator="\r\n")
            w.writerow(cab + [tr("X_COL_GRUPO")])
            for g, _, nombre in grupos:
                w.writerows(fila + [tr(nombre)] for fila in filas[g])

    def _exp_historial(self, destino):
        with self._abrir_nuevo(os.path.join(destino, tr("X_HIST"))) as f:
            w = csv.writer(f, lineterminator="\r\n")
            w.writerow(tr("X_HIST_CAB").split(","))
            for c in self.claves:
                base = [(_txt(c.get(k))) for k in ("n", "w", "u")]
                if _txt(c.get("pp")):
                    w.writerow(base + [tr("X_PENDIENTE"), (_txt(c.get("pp"))), ""])
                for h in _lista(c.get("h")):
                    f_ = _num(h.get("f"))
                    w.writerow(base + [tr("X_ANTIGUA"), (_txt(h.get("p"))),
                                       fecha_hora(f_) if f_ else ""])

    def _exp_archivos(self, destino, avisos):
        d = self._subcarpeta(destino, "X_DIR_ARCH")
        usados = set()
        for a in self.archivos:
            nombre = _txt(a.get("n")) or tr("X_ARCH_SIN_NOMBRE")
            ruta = "archivos/" + _txt(a.get("f")) + ".bva"
            claro = cargar_datos(self.origen, ruta, self.dek, CONT_ARCHIVO, 0, [])
            if claro is None:
                avisos.append(tr("E_ARCHIVO", nombre))
                continue
            base, ext = os.path.splitext(nombre)
            with self._abrir_nuevo(os.path.join(d, nombre_unico(usados, base, ext)), True) as f:
                f.write(claro)

    def _exp_grabaciones(self, destino, avisos):
        d = self._subcarpeta(destino, "X_DIR_GRAB")
        usados = set()
        lista = []  # (nombre, fecha, ruta del audio, cortada, aviso si le falta el final)
        for g in self.grabaciones:
            lista.append((_txt(g.get("n")) or tr("X_GRAB_SIN_NOMBRE"), _num(g.get("m")),
                          "grabaciones/" + _txt(g.get("f")) + ".bvg",
                          _num(g.get("e")) == 1, "A_GRAB_CORTADA"))
        for fid in self.rapidas:  # (V8) las que no han pasado a la Grabadora: sin índice, quizá sin final
            nombre, fecha = self._rapida_info(fid)
            lista.append((nombre or tr("X_RAPIDA_SIN_NOMBRE"), fecha,
                          RAPIDAS + "/" + fid + ".bvg", True, "A_RAPIDA_SIN_FIN"))
        for nombre, m, ruta, cortada, aviso_corte in lista:
            audio, completa = flujo_descifrar(self.dek, self.origen, ruta, cortada, self.par)
            if audio is None:
                avisos.append(tr("E_GRABACION", nombre))
                continue
            if not completa:
                avisos.append(tr(aviso_corte, nombre))
            pref = fecha_hora(m).replace(":", ".") + " - " if m else ""
            ruta_wav = os.path.join(d, nombre_unico(usados, pref + nombre, ".wav"))
            with self._abrir_nuevo(ruta_wav, True) as f:
                with wave.open(f, "wb") as w:  # 16 kHz, mono, 16 bits (como la grabadora)
                    w.setnchannels(1)
                    w.setsampwidth(2)
                    w.setframerate(16000)
                    w.writeframes(audio[:len(audio) - (len(audio) % 2)])

    def _exp_dias(self, destino):
        partes = [tr("X_DIAS_CAB"), ""]
        for o in self.dias:
            f = _num(o.get("f"))
            partes += ["%04d-%02d-%02d" % (f // 10000, f // 100 % 100, f % 100), _txt(o.get("x")), ""]
        self._escribir_txt(destino, tr("X_DIAS"), "\n".join(partes))

    def _exp_lugares(self, destino):
        partes = [tr("X_LUGARES_CAB"), ""]
        for o in self.lugares:
            partes.append("%s: %.7f, %.7f" % (_txt(o.get("n")), _num(o.get("la")) / 1e7,
                                              _num(o.get("lo")) / 1e7))
        self._escribir_txt(destino, tr("X_LUGARES"), "\n".join(partes) + "\n")

    def _exp_totp(self, destino):
        algos = {0: "SHA1", 1: "SHA256", 2: "SHA512"}
        partes = [tr("X_TOTP_CAB")]
        for o in self.totp:
            nombre = _txt(o.get("n"))
            s = _txt(o.get("s"))
            dg = _num(o.get("d"), 6)
            dg = dg if 6 <= dg <= 8 else 6  # los mismos límites que el T-Deck
            pe = _num(o.get("p"), 30)
            pe = pe if 10 <= pe <= 120 else 30
            al = algos.get(_num(o.get("a")), "SHA1")
            enlace = "otpauth://totp/%s?%s" % (
                urllib.parse.quote(nombre, safe=""),
                urllib.parse.urlencode({"secret": s, "digits": dg, "period": pe, "algorithm": al}))
            partes += [nombre, "  %s: %s" % (tr("X_TOTP_CLAVE"), s), "  %s: %d" % (tr("X_TOTP_CIFRAS"), dg),
                       "  %s: %d" % (tr("X_TOTP_PERIODO"), pe), "  %s: %s" % (tr("X_TOTP_ALGO"), al),
                       "  %s: %s" % (tr("X_TOTP_ENLACE"), enlace), ""]
        self._escribir_txt(destino, tr("X_TOTP"), "\n".join(partes))

    def _exp_calc(self, destino):
        partes = [tr("X_CALC_CAB"), ""]
        partes += ["%s = %s" % (_txt(o.get("e")), _txt(o.get("r"))) for o in self.calc]
        self._escribir_txt(destino, tr("X_CALC"), "\n".join(partes) + "\n")

    def _exp_redes(self, destino):
        partes = [tr("X_REDES_CAB"), ""]
        for o in self.redes:
            partes += ["%s: %s" % (tr("X_RED"), _txt(o.get("s"))),
                       "  %s: %s" % (tr("X_CLAVE_WIFI"), _txt(o.get("k"))), ""]
        self._escribir_txt(destino, tr("X_REDES"), "\n".join(partes))


def clave_orden(c):
    """Orden de las contraseñas al exportarlas: por nombre (sin mirar mayúsculas ni tildes; sin nombre, por la
    web sin «https://» ni «www.»), y luego por la web y el usuario."""
    def plano(t):
        t = unicodedata.normalize("NFKD", t)
        return "".join(ch for ch in t if not unicodedata.combining(ch)).casefold().strip()
    web = _txt(c.get("w"))
    sin = re.sub(r"^[a-z][a-z0-9+.-]*://", "", web.strip(), flags=re.I)
    sin = re.sub(r"^www\.", "", sin, flags=re.I)
    return (plano(_txt(c.get("n"))) or plano(sin), plano(web), plano(_txt(c.get("u"))))


def fecha_hora(t):
    """Hora Unix → texto con la hora del ordenador; 0 = sin hora fiable."""
    if not t:
        return tr("X_SIN_FECHA")
    try:
        return datetime.datetime.fromtimestamp(t).strftime("%Y-%m-%d %H:%M")
    except (OverflowError, OSError, ValueError):
        return tr("X_SIN_FECHA")


_RESERVADOS = {"CON", "PRN", "AUX", "NUL"} | {"COM%d" % i for i in range(1, 10)} | \
    {"LPT%d" % i for i in range(1, 10)}


def nombre_seguro(base, maximo=80):
    """Un nombre de archivo que vale en Windows y en Linux (sin / \\ : * ? " < > | ni caracteres de control)."""
    s = "".join("_" if (c in '<>:"/\\|?*' or ord(c) < 32 or ord(c) == 127) else c for c in base)
    s = s.strip().rstrip(".")
    if len(s) > maximo:
        s = s[:maximo].rstrip().rstrip(".")
    if not s or s.upper().split(".")[0] in _RESERVADOS:
        s = "_" + s
    return s


def nombre_unico(usados, base, ext):
    ext = nombre_seguro(ext, 12) if ext else ""
    if ext and not ext.startswith("."):
        ext = "." + ext
    b = nombre_seguro(base)
    n = b + ext
    k = 2
    while n.lower() in usados:
        n = "%s_%d%s" % (b, k, ext)
        k += 1
    usados.add(n.lower())
    return n


# ======================================================================================================
# Ventana (tkinter)
# ======================================================================================================
def ventana(carpeta_inicial=None, al_empezar=None):
    """La ventana. 'carpeta_inicial': la carpeta de la bóveda ya elegida (se puede dar al abrir el lector:
    python3 lector_boveda.py <carpeta>). 'al_empezar(raiz)': solo para las pruebas."""
    try:
        import tkinter as tk
        from tkinter import filedialog, messagebox, ttk
    except ImportError:
        sys.stderr.write(tr("E_SIN_TK") + "\n")
        sys.exit(1)
    import queue
    import threading

    raiz = tk.Tk()
    raiz.minsize(640, 520)
    try:
        import tkinter.font as tkfont
        for nombre in ("TkDefaultFont", "TkTextFont", "TkFixedFont"):
            tkfont.nametofont(nombre).configure(size=12)
    except Exception:
        pass
    estilo = ttk.Style()
    estilo.configure("Grande.TButton", padding=(14, 8))
    estilo.configure("Aviso.TLabel", foreground="#b00020")

    estado = {"carpeta": os.path.normpath(carpeta_inicial) if carpeta_inicial else None, "boveda": None,
              "casillas": {}, "ocupado": False, "tarea": None}
    cola = queue.Queue()
    marco = ttk.Frame(raiz, padding=16)
    marco.pack(fill="both", expand=True)

    def limpiar():
        for w in marco.winfo_children():
            w.destroy()

    def avisar_error(texto):
        messagebox.showerror(tr("ERROR"), texto, parent=raiz)

    def en_segundo_plano(trabajo, al_acabar):
        estado["ocupado"] = True

        def hilo():
            try:
                cola.put((al_acabar, trabajo(), None))
            except ErrorLector as e:
                cola.put((al_acabar, None, e.texto()))
            except Exception as e:  # nunca con datos: solo el tipo del fallo
                cola.put((al_acabar, None, tr("E_INESPERADO", type(e).__name__)))
        threading.Thread(target=hilo, daemon=True).start()

    def mirar_cola():
        try:
            while True:
                al_acabar, res, err = cola.get_nowait()
                estado["ocupado"] = False
                al_acabar(res, err)
        except queue.Empty:
            pass
        estado["tarea"] = raiz.after(100, mirar_cola)

    def cabecera():
        fila = ttk.Frame(marco)
        fila.pack(fill="x")
        ttk.Label(fila, text=tr("TITULO") + "  " + VERSION_LECTOR, font=("TkDefaultFont", 16, "bold")).pack(
            side="left")

        def cambiar():
            if estado["ocupado"]:
                return
            poner_idioma(1 - _idioma)
            pintar()
        ttk.Button(fila, text=tr("CAMBIAR_IDIOMA"), command=cambiar).pack(side="right")
        raiz.title(tr("TITULO"))

    # --- Pantalla 1: elegir la carpeta y escribir la contraseña --------------------------------------
    def pantalla_abrir():
        limpiar()
        cabecera()
        ttk.Label(marco, text=tr("INTRO"), wraplength=600, justify="left").pack(fill="x", pady=(12, 12))
        ttk.Label(marco, text=tr("CARPETA")).pack(anchor="w")
        fila = ttk.Frame(marco)
        fila.pack(fill="x", pady=(2, 12))
        etiqueta = ttk.Label(fila, text=estado["carpeta"] or tr("SIN_CARPETA"), wraplength=460)
        etiqueta.pack(side="left", fill="x", expand=True)

        def elegir():
            c = filedialog.askdirectory(parent=raiz, title=tr("CARPETA"))
            if c:
                estado["carpeta"] = os.path.normpath(c)
                etiqueta.configure(text=estado["carpeta"])

        def elegir_tar():  # (V9) la copia de seguridad que se descarga desde Transferir
            c = filedialog.askopenfilename(parent=raiz, title=tr("ELEGIR_TAR"),
                                           filetypes=[(tr("TAR_TIPO"), "*.tar"), ("*", "*")])
            if c:
                estado["carpeta"] = os.path.normpath(c)
                etiqueta.configure(text=estado["carpeta"])
        ttk.Button(fila, text=tr("ELEGIR_TAR"), command=elegir_tar).pack(side="right", padx=(6, 0))
        ttk.Button(fila, text=tr("ELEGIR"), command=elegir).pack(side="right")

        ttk.Label(marco, text=tr("CONTRASENA")).pack(anchor="w")
        fila2 = ttk.Frame(marco)
        fila2.pack(fill="x", pady=(2, 12))
        campo = ttk.Entry(fila2, show="•")
        campo.pack(side="left", fill="x", expand=True)
        ver = tk.BooleanVar(value=False)
        ttk.Checkbutton(fila2, text=tr("VER"), variable=ver,
                        command=lambda: campo.configure(show="" if ver.get() else "•")).pack(side="right", padx=6)
        mensaje = ttk.Label(marco, text="", wraplength=600)
        boton = ttk.Button(marco, text=tr("ABRIR"), style="Grande.TButton")

        def abrir(_evento=None):
            if estado["ocupado"]:
                return
            if not estado["carpeta"]:
                return avisar_error(tr("FALTA_CARPETA"))
            contrasena = campo.get()
            if not contrasena:
                return avisar_error(tr("FALTA_CONTRASENA"))
            campo.delete(0, "end")  # no se queda escrita en la ventana
            boton.state(["disabled"])
            mensaje.configure(text=tr("ABRIENDO"))
            carpeta = estado["carpeta"]

            def hecho(bov, err):
                if err:
                    boton.state(["!disabled"])
                    mensaje.configure(text="")
                    return avisar_error(err)
                estado["boveda"] = bov
                pantalla_exportar()
            en_segundo_plano(lambda: Boveda(carpeta, contrasena), hecho)
        boton.configure(command=abrir)
        boton.pack(anchor="w")
        mensaje.pack(fill="x", pady=8)
        campo.bind("<Return>", abrir)
        campo.focus_set()

    # --- Pantalla 2: elegir qué exportar ---------------------------------------------------------------
    def pantalla_exportar():
        bov = estado["boveda"]
        limpiar()
        cabecera()
        ttk.Label(marco, text=tr("ABIERTA_MAESTRA" if bov.como == "maestra" else "ABIERTA_RECUP")).pack(
            anchor="w", pady=(12, 4))
        ttk.Label(marco, text=tr("AVISO_GRANDE"), style="Aviso.TLabel", wraplength=600, justify="left",
                  font=("TkDefaultFont", 12, "bold")).pack(fill="x", pady=(4, 8))
        if bov.avisos:
            ttk.Label(marco, text=tr("AVISOS") + "\n" + "\n".join(bov.avisos), wraplength=600,
                      justify="left").pack(fill="x", pady=(0, 8))
        ttk.Label(marco, text=tr("QUE_EXPORTAR"), font=("TkDefaultFont", 12, "bold")).pack(anchor="w")
        cuantos = bov.cuantos()
        orden = (("notas", "C_NOTAS"), ("claves", "C_CLAVES"), ("hist", "C_HIST"), ("arch", "C_ARCH"),
                 ("grab", "C_GRAB"), ("dias", "C_DIAS"), ("lugares", "C_LUGARES"), ("totp", "C_TOTP"),
                 ("calc", "C_CALC"), ("redes", "C_REDES"))
        anteriores = estado["casillas"]
        estado["casillas"] = {}
        for clave, texto in orden:
            # Las claves de dos pasos, sin marcar de entrada: son lo más delicado.
            v = tk.BooleanVar(value=anteriores[clave].get() if clave in anteriores
                              else (cuantos[clave] > 0 and clave != "totp"))
            estado["casillas"][clave] = v
            cb = ttk.Checkbutton(marco, text=tr(texto, cuantos[clave]), variable=v)
            cb.pack(anchor="w", padx=12)
            if cuantos[clave] == 0:
                v.set(False)
                cb.state(["disabled"])
            if clave == "totp":
                ttk.Label(marco, text=tr("AVISO_TOTP"), style="Aviso.TLabel", wraplength=560,
                          justify="left").pack(anchor="w", padx=36)
        fila = ttk.Frame(marco)
        fila.pack(fill="x", pady=(14, 0))
        mensaje = ttk.Label(marco, text="")

        def exportar():
            if estado["ocupado"]:
                return
            que = {k for k, v in estado["casillas"].items() if v.get()}
            if not que:
                return avisar_error(tr("NADA_ELEGIDO"))
            padre = filedialog.askdirectory(parent=raiz, title=tr("EXPORTAR"))
            if not padre:
                return
            texto = tr("CONFIRMAR", os.path.normpath(padre)) + (tr("CONFIRMAR_TOTP") if "totp" in que else "")
            if not messagebox.askyesno(tr("CONFIRMAR_TITULO"), texto, icon="warning", parent=raiz):
                return
            mensaje.configure(text=tr("EXPORTANDO"))

            def hecho(res, err):
                mensaje.configure(text="")
                if err:
                    return avisar_error(err)
                destino, avisos = res
                t = tr("HECHO", destino)
                if avisos:
                    t += tr("HECHO_AVISOS", "\n".join(avisos))
                messagebox.showinfo(tr("HECHO_TITULO"), t, parent=raiz)
            en_segundo_plano(lambda: bov.exportar(padre, que), hecho)

        def cerrar():
            if estado["ocupado"]:
                return
            bov.cerrar()
            estado["boveda"] = None
            estado["casillas"] = {}
            pantalla_abrir()
        ttk.Button(fila, text=tr("EXPORTAR"), style="Grande.TButton", command=exportar).pack(side="left")
        ttk.Button(fila, text=tr("CERRAR"), style="Grande.TButton", command=cerrar).pack(side="right")
        mensaje.pack(fill="x", pady=8)

    def pintar():
        if estado["boveda"]:
            pantalla_exportar()
        else:
            pantalla_abrir()

    def al_cerrar_ventana():
        if estado["boveda"]:
            estado["boveda"].cerrar()
        if estado["tarea"]:
            raiz.after_cancel(estado["tarea"])
        raiz.destroy()

    raiz.protocol("WM_DELETE_WINDOW", al_cerrar_ventana)
    pintar()
    estado["tarea"] = raiz.after(100, mirar_cola)
    if al_empezar:
        al_empezar(raiz, al_cerrar_ventana)
    if not HAY_CRIPTO:
        raiz.after(200, lambda: avisar_error(tr("E_SIN_CRIPTO")))
    raiz.mainloop()


def main():
    poner_idioma(idioma_del_sistema())
    if "--version" in sys.argv:
        print(VERSION_LECTOR)
        return
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    ventana(args[0] if args else None)


if __name__ == "__main__":
    main()
