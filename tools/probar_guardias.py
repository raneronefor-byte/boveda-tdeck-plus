#!/usr/bin/env python3
"""Comprueba que la guardia de compilación (tools/guardia_compilacion.py) funciona.

Ejecútalo desde la carpeta del proyecto:
    python3 tools/probar_guardias.py

No toca el T-Deck ni los archivos del proyecto: crea proyectos de prueba en una carpeta
temporal y comprueba que la compilación se para cuando debe.
"""
import importlib.util
import json
import os
import subprocess
import sys
import tempfile

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GUARDIA_COMPILACION = os.path.join(RAIZ, "tools", "guardia_compilacion.py")

BLOQUEA, PERMITE = 2, 0
fallos = []
total = 0


def comprobar(descripcion, ok):
    global total
    total += 1
    print(("  ✅ " if ok else "  ❌ ") + descripcion)
    if not ok:
        fallos.append(descripcion)


print("\n1) Guardia de compilación (tools/guardia_compilacion.py)")
if not os.path.isfile(GUARDIA_COMPILACION):
    comprobar("existe tools/guardia_compilacion.py", False)
else:
    spec = importlib.util.spec_from_file_location("guardia_compilacion", GUARDIA_COMPILACION)
    modulo = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(modulo)

    def proyecto(archivos):
        tmp = tempfile.mkdtemp(prefix="prueba_guardia_")
        for ruta, texto in archivos.items():
            completa = os.path.join(tmp, ruta)
            os.makedirs(os.path.dirname(completa), exist_ok=True)
            with open(completa, "w") as f:
                f.write(texto)
        return tmp

    def caso_compilacion(debe_abortar, descripcion, archivos):
        tmp = proyecto(archivos)
        problemas = modulo.revisar_proyecto(tmp, os.path.join(tmp, ".pio", "libdeps", "tdeck"))
        palabra = "aborta" if debe_abortar else "deja compilar"
        comprobar(palabra + ": " + descripcion, bool(problemas) == debe_abortar)

    ini_ok = "[env:tdeck]\nextra_scripts = pre:tools/guardia_compilacion.py\n"
    caso_compilacion(False, "proyecto normal", {
        "platformio.ini": ini_ok,
        "src/main.cpp": "uint8_t mac[6]; esp_efuse_mac_get_default(mac);"})
    caso_compilacion(True, "código que escribe eFuses", {
        "platformio.ini": ini_ok,
        "src/main.cpp": "esp_efuse_write_field_bit(ESP_EFUSE_DIS_DOWNLOAD_MODE);"})
    caso_compilacion(True, "Secure Boot pedido en platformio.ini", {
        "platformio.ini": ini_ok + "custom_sdkconfig = CONFIG_SECURE_BOOT=y\n"})
    caso_compilacion(False, "sdkconfig con Secure Boot desactivado", {
        "platformio.ini": ini_ok, "sdkconfig.defaults": "# CONFIG_SECURE_BOOT is not set\n"})
    caso_compilacion(True, "sdkconfig con Flash Encryption activada", {
        "platformio.ini": ini_ok, "sdkconfig.defaults": "CONFIG_SECURE_FLASH_ENC_ENABLED=y\n"})
    caso_compilacion(False, "librería que solo consulta el estado", {
        "platformio.ini": ini_ok,
        ".pio/libdeps/tdeck/lib/x.cpp": "if (esp_flash_encryption_enabled()) {}"})
    caso_compilacion(True, "librería descargada que quema eFuses", {
        "platformio.ini": ini_ok,
        ".pio/libdeps/tdeck/lib/x.cpp": "esp_efuse_burn_new_values();"})

ini = os.path.join(RAIZ, "platformio.ini")
if os.path.isfile(ini):
    with open(ini, errors="ignore") as f:
        comprobar("platformio.ini lleva la guardia de compilación",
                  "pre:tools/guardia_compilacion.py" in f.read())
else:
    comprobar("existe platformio.ini", False)

print()
if fallos:
    print("❌ %d de %d comprobaciones han FALLADO: no compiles hasta arreglarlo." % (len(fallos), total))
    sys.exit(1)
print("✅ Las %d comprobaciones han pasado: la guardia de compilación funciona." % total)
