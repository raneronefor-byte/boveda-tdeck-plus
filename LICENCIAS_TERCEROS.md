# Licencias de terceros

[English](THIRD_PARTY_LICENSES.md) · **Español**

El código propio de Bóveda (`src/`, `web/`, `pruebas/`, `tools/`, `fuentes/generar_fuentes.sh`, `compilar.sh` y la
documentación) es de Israel Durán Domínguez y se publica con la licencia **GNU GPL versión 3** (archivo
[`LICENSE`](LICENSE)).

Bóveda usa también librerías y fuentes de letra de otros autores. Cada una conserva su licencia, y todas permiten
usarlas dentro de un programa con licencia GPL-3.0 (ver «¿Son compatibles?», al final).

## Librerías incluidas en `lib/`

Están copiadas tal cual, con su versión exacta, de la carpeta `lib/` del repositorio de LilyGO
[`Xinyuan-LilyGO/T-Deck`](https://github.com/Xinyuan-LilyGO/T-Deck).

| Librería | Versión | Autor | Licencia | Texto de la licencia |
|---|---|---|---|---|
| [LVGL](https://lvgl.io) (`lib/lvgl`) | 8.4.0 | LVGL Kft | MIT | `lib/lvgl/LICENCE.txt` |
| QR Code generator (dentro de LVGL, para los códigos QR de Transferir) | — | Project Nayuki | MIT | cabecera de `lib/lvgl/src/extra/libs/qrcode/qrcodegen.c` |
| [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI) (`lib/TFT_eSPI`) | 2.5.43 | Bodmer; partes de Adafruit Industries | FreeBSD (BSD-2-Clause), con partes BSD y MIT de Adafruit | `lib/TFT_eSPI/license.txt` y `lib/TFT_eSPI/Fonts/GFXFF/license.txt` |
| [SensorLib](https://github.com/lewisxhe/SensorLib) (`lib/SensorsLib`) | 0.2.0 | Lewis He | MIT | `lib/SensorsLib/LICENSE` |
| [TinyGPSPlus](https://github.com/mikalhart/TinyGPSPlus) (`lib/TinyGPSPlus`) | 1.0.3 | Mikal Hart | LGPL-2.1 o posterior | cabecera de `lib/TinyGPSPlus/src/TinyGPS++.h` y [`licencias/LGPL-2.1.txt`](licencias/LGPL-2.1.txt) |
| [ArduinoJson](https://arduinojson.org) (`lib/ArduinoJson`) | 7.4.3 | Benoît Blanchon | MIT | `lib/ArduinoJson/LICENSE.txt` |

Las fuentes «GFXFF» de TFT_eSPI son las de Adafruit_GFX, convertidas a partir de GNU FreeFont (GPL-3.0 con
excepción para fuentes).

### El driver del micrófono (`lib/es7210_espressif`)

Este no viene del repositorio de LilyGO: es el componente
[`espressif/es7210`](https://components.espressif.com/components/espressif/es7210) de Espressif (del repositorio
[`espressif/esp-bsp`](https://github.com/espressif/esp-bsp)).

| Librería | Versión | Autor | Licencia | Texto de la licencia |
|---|---|---|---|---|
| es7210 (driver del micrófono ES7210 del T-Deck Plus) (`lib/es7210_espressif`) | 1.0.1 | Espressif Systems (Shanghai) CO LTD | Apache-2.0 | `lib/es7210_espressif/LICENSE` y [`licencias/Apache-2.0.txt`](licencias/Apache-2.0.txt) |

Está adaptado: escribe los registros del chip con el `Wire` de Arduino en lugar del driver I2C del ESP-IDF, y
reserva su memoria en la PSRAM. Cada archivo cambiado lo avisa al principio, y `lib/es7210_espressif/CAMBIOS.md`
explica qué se cambió (la licencia Apache-2.0 pide avisar de los cambios).

## Fuentes de letra

Las letras de la pantalla (`src/fuentes/`) se generan con [lv_font_conv](https://github.com/lvgl/lv_font_conv)
(`fuentes/generar_fuentes.sh`) a partir de estas dos fuentes, que están en `fuentes/origen/`:

| Fuente | Autor | Licencia |
|---|---|---|
| Montserrat Medium (`fuentes/origen/Montserrat-Medium.ttf`) | Julieta Ulanovsky y The Montserrat Project Authors | SIL Open Font License 1.1 ([`licencias/OFL-1.1.txt`](licencias/OFL-1.1.txt)) |
| Font Awesome Free 5.9.0 (`fuentes/origen/FontAwesome5-Solid+Brands+Regular.woff`, la misma que trae LVGL en `scripts/built_in_font`) | Fonticons, Inc. — [fontawesome.com](https://fontawesome.com) | fuente: SIL OFL 1.1; iconos: CC BY 4.0 ([`licencias/CC-BY-4.0.txt`](licencias/CC-BY-4.0.txt)) |

Los iconos de la pantalla son de **Font Awesome Free** (https://fontawesome.com), con licencia CC BY 4.0.

## Lista de palabras en inglés

Cuando la Bóveda está en inglés, las contraseñas «Fácil de recordar» y las frases del generador usan, tal cual,
la lista inglesa de [BIP-0039](https://github.com/bitcoin/bips/blob/master/bip-0039/english.txt) (2048 palabras),
copiada en `src/palabras_en.cpp`. La lista española (`src/palabras_es.cpp`) es del propio proyecto.

| Lista | Autores | Licencia | Texto de la licencia |
|---|---|---|---|
| BIP-0039, lista inglesa (`src/palabras_en.cpp`) | Marek Palatinus, Pavol Rusnak, Aaron Voisine y Sean Bowe | MIT («This BIP falls under the MIT License») | cabecera de `src/palabras_en.cpp` |

## Archivos que vienen de LilyGO

`boards/T-Deck-Plus.json` (la placa para PlatformIO) e `include/lv_conf.h` (la configuración de LVGL) salen del
repositorio de LilyGO `Xinyuan-LilyGO/T-Deck`, con cambios. Ese repositorio no indica ninguna licencia. Son
archivos de configuración: `lv_conf.h` parte de la plantilla `lv_conf_template.h` de LVGL (MIT). Los números de
los pines y los pasos para encender el T-Deck Plus también salen de los ejemplos de LilyGO.

## Lo que añade el compilador (no está en este repositorio, pero va dentro del `.bin`)

El firmware se compila con PlatformIO (`espressif32@6.3.0`), que pone:

| Componente | Licencia |
|---|---|
| Arduino-ESP32 2.0.9 (el núcleo de Arduino para el ESP32) | LGPL-2.1 y Apache-2.0 (según el archivo) |
| ESP-IDF 4.4.4, con mbedTLS 2.28.1 (el cifrado), FreeRTOS, lwIP y TinyUSB | Apache-2.0 (FreeRTOS y TinyUSB: MIT; lwIP: BSD) |
| Librerías del Wi-Fi y de la radio de Espressif | licencia de Espressif; se distribuyen ya compiladas, sin código fuente |

## ¿Son compatibles con la GPL-3.0?

Sí:

- **MIT, BSD/FreeBSD y Apache-2.0** son licencias permisivas: su código puede ir dentro de un programa GPL-3.0
  (la Apache-2.0, la del driver del micrófono, es compatible con la versión 3 de la GPL, no con la 2).
- **LGPL-2.1 o posterior** (TinyGPSPlus y parte de Arduino-ESP32): se puede combinar con un programa GPL-3.0.
  Como todo el código está publicado, cualquiera puede volver a compilarlo con una versión cambiada de la librería.
- **SIL OFL 1.1** (fuentes Montserrat y Font Awesome): permite incluir las fuentes en un programa; las fuentes, y
  las letras generadas a partir de ellas, siguen con su licencia OFL.
- **CC BY 4.0** (iconos de Font Awesome): la Free Software Foundation la considera compatible con la GPL-3.0;
  pide citar el origen, que se hace aquí.
- **GPL-3.0 con excepción para fuentes** (GNU FreeFont): es la misma licencia.

Una salvedad, la misma que tienen casi todos los firmwares GPL para el ESP32: las librerías del Wi-Fi y de la
radio de Espressif son binarias, sin código fuente. No forman parte de este repositorio: las añade el entorno de
compilación del ESP32.
