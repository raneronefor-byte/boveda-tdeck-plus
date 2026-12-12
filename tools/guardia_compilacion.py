# Guardia de compilación de la REGLA DE ORO (proyecto Bóveda T-Deck).
#
# PlatformIO la ejecuta ANTES de cada compilación gracias a esta línea de
# platformio.ini (obligatoria):
#     extra_scripts = pre:tools/guardia_compilacion.py
#
# Revisa el código del proyecto, las librerías descargadas y la configuración.
# Si encuentra algo que pueda quemar eFuses o activar Secure Boot, Flash
# Encryption o el bloqueo del modo de descarga, ABORTA la compilación: así ese
# firmware nunca llega a generarse ni a instalarse en el T-Deck.
import os
import re
import sys

# Funciones que escriben eFuses o activan las protecciones permanentes.
# (Las funciones que solo LEEN, como esp_efuse_mac_get_default o
# esp_flash_encryption_enabled, no se consideran peligrosas.)
API_PELIGROSA = re.compile(r"""
    esp_efuse_(write|burn|batch_write|set_|disable_|enable_)
  | esp_flash_encryption_enable(?!d)
  | esp_flash_encryption_set_release_mode
  | esp_flash_encrypt_
  | esp_secure_boot_(v2_)?permanently_enable
  | esp_secure_boot_enable_secure_features
  | esp_secure_boot_generate_digest
  | ets_efuse_(program|write|set|burn|clear_program)
  | efuse_hal_program
  | efuse_ll_set_pgm
  | efuse_pgm_
""", re.IGNORECASE | re.VERBOSE)

# En NUESTRO código y configuración no puede aparecer ninguna opción de seguridad.
OPCION_PELIGROSA = re.compile(r"config_(secure_|flash_encryption)", re.IGNORECASE)

# En archivos sdkconfig solo importan las opciones activadas (=y).
SDKCONFIG_ACTIVO = re.compile(
    r"^\s*CONFIG_(SECURE_BOOT|SECURE_BOOT_V[12]_ENABLED|SECURE_FLASH_ENC_ENABLED"
    r"|SECURE_DISABLE_ROM_DL_MODE|SECURE_ENABLE_SECURE_ROM_DL_MODE"
    r"|FLASH_ENCRYPTION_ENABLED)\s*=\s*y\b",
    re.MULTILINE,
)

EXT_CODIGO = (".c", ".cc", ".cpp", ".cxx", ".h", ".hh", ".hpp", ".hxx", ".ino", ".s", ".S")
EXT_CONFIG = (".ini", ".json", ".csv", ".txt", ".cmake", ".defaults", ".py")


def _leer(ruta):
    try:
        with open(ruta, "r", errors="ignore") as f:
            return f.read()
    except OSError:
        return ""


def _recorrer(carpeta):
    if carpeta and os.path.isdir(carpeta):
        for d, subcarpetas, archivos in os.walk(carpeta):
            subcarpetas[:] = [s for s in subcarpetas if s not in (".git", ".pio")]
            for a in archivos:
                yield os.path.join(d, a)


def revisar_proyecto(raiz, libdeps=None):
    """Devuelve una lista de problemas encontrados (vacía si todo está bien)."""
    problemas = []

    # 1) Nuestro código y configuración: ni APIs peligrosas ni opciones de seguridad.
    for sub in ("src", "include", "lib", "boards"):
        for ruta in _recorrer(os.path.join(raiz, sub)):
            if ruta.endswith(EXT_CODIGO + EXT_CONFIG):
                texto = _leer(ruta)
                if API_PELIGROSA.search(texto) or OPCION_PELIGROSA.search(texto):
                    problemas.append(os.path.relpath(ruta, raiz))

    texto_ini = _leer(os.path.join(raiz, "platformio.ini"))
    if API_PELIGROSA.search(texto_ini) or OPCION_PELIGROSA.search(texto_ini):
        problemas.append("platformio.ini")

    # 2) Archivos sdkconfig del proyecto (solo si alguien los añade): opciones activadas.
    for nombre in sorted(os.listdir(raiz)) if os.path.isdir(raiz) else []:
        if nombre.startswith("sdkconfig"):
            if SDKCONFIG_ACTIVO.search(_leer(os.path.join(raiz, nombre))):
                problemas.append(nombre)

    # 3) Librerías descargadas por PlatformIO: solo llamadas a funciones peligrosas.
    for ruta in _recorrer(libdeps):
        if ruta.endswith(EXT_CODIGO) and API_PELIGROSA.search(_leer(ruta)):
            problemas.append(os.path.relpath(ruta, raiz))

    return problemas


# --- Ejecución dentro de PlatformIO -------------------------------------------
try:
    Import("env")  # noqa: F821  (PlatformIO/SCons proporciona Import y env)
except NameError:
    env = None  # se está importando desde tools/probar_guardias.py

if env is not None:
    _raiz = env.subst("$PROJECT_DIR")
    _libdeps = os.path.join(env.subst("$PROJECT_LIBDEPS_DIR"), env.subst("$PIOENV"))
    _problemas = revisar_proyecto(_raiz, _libdeps)
    if _problemas:
        print("\n*** REGLA DE ORO: COMPILACIÓN ABORTADA ***", file=sys.stderr)
        print("Se ha encontrado algo que podría quemar eFuses o activar Secure Boot /"
              " Flash Encryption en:", file=sys.stderr)
        for _p in _problemas:
            print("  - " + _p, file=sys.stderr)
        print("Avisa a Israel antes de hacer nada más.\n", file=sys.stderr)
        try:
            env.Exit(1)
        except AttributeError:
            sys.exit(1)
    else:
        print("Guardia de la regla de oro: OK (nada que pueda quemar eFuses ni bloquear el chip).")
