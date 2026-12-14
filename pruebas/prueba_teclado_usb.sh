#!/usr/bin/env bash
# prueba_teclado_usb.sh — Prueba en la Raspberry Pi «Escribir por USB» (V3). No hace falta el T-Deck
# ni el cable: nada se escribe en ningún ordenador de verdad.
#  1. pruebas/prueba_teclado_usb.cpp: src/teclado_usb.cpp con un ordenador de mentira (tablas, nunca Intro, el Tab
#     solo entre usuario y contraseña, la «~», cuenta atrás, Bloq Mayús, cancelar, quitar el cable, velocidad, borrar
#     lo escrito) y el generador «Fácil de recordar» con su lista de palabras (en el diccionario wspanish de la Pi).
#  2. pruebas/oraculo_teclado_usb.py: lo que sale de verdad con la distribución española e inglesa de la Pi
#     (xkbcommon) y en modelos de Windows y de Android, texto a texto.
#  3. Que el USB es SOLO un teclado: nadie llama a Serial (con el puerto serie apagado, Serial es la UART de los
#     pines del GPS), el código no compila si se activa el puerto serie, el pendrive o el DFU, y el firmware compilado
#     (si lo hay) no lleva nada que pueda activar otra cosa que el teclado.
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
g++ -std=gnu++17 -O1 -Wall -Wextra -Isrc -Ipruebas/mbedtls_pi \
    src/teclado_usb.cpp src/memoria.cpp src/utf8.cpp src/utilidades.cpp src/palabras_es.cpp src/palabras_en.cpp src/crypto.cpp \
    src/errores.cpp src/textos.cpp src/idioma.cpp pruebas/sustitutos_mbedtls.cpp pruebas/prueba_teclado_usb.cpp -lcrypto -o "$OUT/prueba"
FALLOS=0
"$OUT/prueba" "$OUT/informes.txt" || FALLOS=1
echo
python3 -I pruebas/oraculo_teclado_usb.py "$OUT/informes.txt" || FALLOS=1

echo
echo "El USB es SOLO un teclado"
MAL=0
bien() { echo "  OK   $1"; }
mal() { echo "  MAL  $1"; MAL=$((MAL + 1)); }
# Nadie usa Serial (ni .begin ni .print): con el puerto serie apagado sería la UART0, en los pines del GPS.
USOS="$(grep -rnE '\bSerial\.[A-Za-z_]|USBSerial|USBCDC|HWCDC|USBMSC|FirmwareMSC|USBVendor|enableDFU|webUSB\(true|usb_persist_restart' src/ || true)"
if [ -z "$USOS" ]; then bien "Nadie usa Serial, el puerto serie USB, el pendrive, el DFU ni WebUSB en src/"
else mal "Hay usos prohibidos en src/:"; echo "$USOS" | sed 's/^/         /'; fi
if grep -q '#if ARDUINO_USB_CDC_ON_BOOT || ARDUINO_USB_MSC_ON_BOOT || ARDUINO_USB_DFU_ON_BOOT || ARDUINO_USB_MODE' src/usb_hid_esp.cpp \
   && grep -q '#error' src/usb_hid_esp.cpp; then
    bien "No compila si se activa el puerto serie, el pendrive o el DFU, o sin TinyUSB (usb_hid_esp.cpp)"
else mal "Falta en src/usb_hid_esp.cpp el #error que impide compilar con otro USB que el teclado"; fi
if grep -q 'USB.serialNumber("0001")' src/usb_hid_esp.cpp; then bien "Número de serie fijo (nunca la MAC)"
else mal "El número de serie USB no es el fijo"; fi
ELF=.pio/build/tdeck-plus/firmware.elf
NM="$HOME/.platformio/packages/toolchain-xtensa-esp32s3/bin/xtensa-esp32s3-elf-nm"
if [ -f "$ELF" ] && [ -x "$NM" ]; then
    SIM="$("$NM" -C "$ELF")"
    OTROS="$(echo "$SIM" | grep -E 'ESPUSB::enableDFU|USBCDC::|USBMSC::|USBVendor::|FirmwareMSC|HWCDC::' | head -5 || true)"
    if [ -z "$OTROS" ] && echo "$SIM" | grep -q 'USBHID::begin' && echo "$SIM" | grep -q 'USBHIDKeyboard::begin'; then
        bien "El firmware compilado solo lleva lo que activa el teclado (nada de puerto serie, pendrive, DFU ni WebUSB)"
    else mal "El firmware compilado lleva algo más que el teclado:"; echo "$OTROS" | sed 's/^/         /'; fi
else
    echo "  (sin firmware compilado: ./compilar.sh y vuelve a pasar esta prueba para mirar también el .elf)"
fi
[ "$MAL" -eq 0 ] || FALLOS=1

echo
if [ "$FALLOS" -eq 0 ]; then echo "TECLADO USB: TODO BIEN"; else echo "TECLADO USB: HAY FALLOS"; exit 1; fi
