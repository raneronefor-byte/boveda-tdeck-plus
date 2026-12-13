# Librerías de la Bóveda (versiones exactas)

Origen: carpeta `lib/` del repo oficial `Xinyuan-LilyGO/T-Deck`
(commit `9aac147a313975ad063594b3fe11e28a96d94936`). Se copian tal cual
en `lib/` del proyecto para que la versión no cambie nunca.

## Plataforma
| Paquete | Versión | Para qué |
|---|---|---|
| PlatformIO Core | 6.2.0 | Compilar (instalado con `get-platformio.py` en `~/.platformio`) |
| espressif32 | 6.3.0 → framework-arduinoespressif32@3.20009.0 (Arduino-ESP32 2.0.9, ESP-IDF 4.4.4, mbedTLS 2.28.1) | La misma que usa LilyGo para el T-Deck |

Ojo: en `~/.platformio/packages/` hay también un `framework-arduinoespressif32` SIN versión
(otro, más nuevo). El que se compila es el `@3.20009.0`: mirar siempre ese.

## Librerías externas
| Librería | Versión | Fase | Para qué |
|---|---|---|---|
| TFT_eSPI (copia de LilyGo, `Setup210_LilyGo_T_Deck`) | 2.5.43 | 0 | Driver de la pantalla ST7789 320×240 (el de los ejemplos de LilyGo) |
| lvgl (sin demos ni ejemplos) + `include/lv_conf.h` de LilyGo | 8.4.0 | 1 | Interfaz gráfica (menús, listas, campos de texto). Desde la Fase 4, `lv_conf.h` usa `lv_mem_seguro` (la memoria se pone a cero al liberarse; desde la v0.4.3 va a la PSRAM) |
| SensorsLib (SensorLib) | 0.2.0 | 1 | Táctil GT911 |
| TinyGPSPlus | 1.0.3 | 1 | Leer el GPS (u-blox MIA-M10Q o Quectel L76K) |
| ArduinoJson (bblanchon, del registro de PlatformIO; copia en `lib/ArduinoJson`) | 7.4.3 | 4 | Formato de la base de datos (notas y contraseñas), dentro del contenedor cifrado `boveda.bvd`. Usa una memoria propia que se borra al liberarse (`src/basedatos.cpp`) |
| es7210 de Espressif (componente `espressif/es7210` de esp-bsp, licencia Apache-2.0; adaptado en `lib/es7210_espressif`, cambios en su `CAMBIOS.md`) | 1.0.1 | V2 (v0.7.11) | Configurar por I2C (dirección 0x40) el micrófono ES7210 del T-Deck Plus: esclavo I2S, 16 bits, ganancia según la sensibilidad (`src/audio_esp.cpp`). Escribe los registros enteros (no lee nada), con el `Wire` de Arduino. Sustituye desde la V2 al de `lib/es7210` del repo de LilyGo (v0.7.8–v0.7.10), cuya licencia no es compatible con la GPL-3.0 |

Cada librería se añade en la fase en que se usa (en `lib/`, versión fija).

## Herramientas (solo en la Raspberry Pi, no van al firmware)
| Herramienta | Versión | Para qué |
|---|---|---|
| Node.js (oficial, en `~/.local/opt/node`) | 22.23.5 | Ejecutar lv_font_conv |
| lv_font_conv (en `~/.local/opt/lv_font_conv`) | 1.5.2 | Generar las fuentes con á é í ó ú ü ñ ¿ ¡ ° (`fuentes/generar_fuentes.sh`) |
| Montserrat-Medium.ttf y FontAwesome5 (de `lvgl/scripts/built_in_font`) | — | Origen de las fuentes (`fuentes/origen/`) |
| OpenSSL (del sistema, `libssl-dev`) | 3.5.9 | Solo `pruebas/prueba_cripto.sh`: hace de mbedTLS en la Pi (`pruebas/mbedtls_pi/`), así los vectores se comparan con otra implementación |
| Python 3 + `cryptography` (del sistema) | 3.13.5 / 43.0.0 | Se usaron para comprobar todos los vectores de prueba antes de ponerlos en el firmware |

## Incluidas en el framework (no se descargan)
mbedTLS 2.28.1 (AES-256-GCM con el AES por hardware, PBKDF2, SHA-256, HMAC; viene sin
`MBEDTLS_HKDF_C`, así que HKDF se hace con HMAC según la RFC 5869 en `src/crypto.cpp`),
SD, Preferences (NVS), WiFi, WiFiClientSecure, HTTPClient y USB (TinyUSB). Desde la V3 (v0.7.12), del USB
solo el teclado: `USBHIDKeyboard` y `USBHID` de la librería USB del framework (LGPL-2.1), con informes crudos
(`src/usb_hid_esp.cpp`); sin puerto serie (`ARDUINO_USB_CDC_ON_BOOT=0`), sin pendrive (MSC) y sin DFU. La Bóveda
USB (TinyUSB MSC) se descartó el 2026-12-12.
Desde la Fase 5: HMAC-SHA1 y HMAC-SHA512 de mbedTLS (códigos TOTP) y el driver I2S de ESP-IDF
(`driver/i2s.h`, para los pitidos del altavoz; se instala solo mientras suena). Desde la v0.7.8, el mismo
driver I2S también para la Grabadora: el micrófono por `I2S_NUM_1` (16 kHz) y la voz por el altavoz por
`I2S_NUM_0`, cada uno solo mientras graba o suena.
Desde la Fase 6: WiFi (buscar y conectarse, `WiFi.persistent(false)`), WiFiUdp (NTP),
WiFiClientSecure (HTTPS a Open-Meteo validando con ISRG Root X1/X2) y `mbedtls/x509_crt.h` (la prueba
del certificado sin red). HTTPClient no se usa: la petición HTTP/1.0 se escribe a mano.
Desde la Fase 7 (Transferir por la web): WiFi en modo punto de acceso (`WiFi.softAP`, WPA2, 1 conexión),
el servidor HTTP de ESP-IDF (`esp_http_server`) con TLS de `esp-tls` (`esp_tls_server_session_create`: el
certificado y la clave son copias nuestras, que se borran al apagar), y de mbedTLS `x509write_crt`,
`pk_write_key_der` y `ecp_gen_key` (certificado ECDSA P-256 autofirmado), `ctr_drbg` (el generador mientras
la radio está encendida) y `mbedtls_platform_set_calloc_free` (búferes grandes a la PSRAM mientras tanto).
El código QR de la pantalla es el de LVGL (`LV_USE_QRCODE 1` en `include/lv_conf.h`, `lv_qrcode`, ya
incluido en lvgl 8.4.0). La página (`web/index.html`, `app.js`, `estilo.css`) va dentro del programa
(`web/generar_web.py` → `src/web_pagina.h`); sin librerías de JavaScript ni de fuera.

## Descartadas a propósito
RadioLib (LoRa) y cualquier librería BLE/Bluetooth: prohibidas por las reglas del proyecto.
