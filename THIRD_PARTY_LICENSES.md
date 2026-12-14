# Third-party licenses

**English** · [Español](LICENCIAS_TERCEROS.md)

Bóveda's own code (`src/`, `web/`, `pruebas/`, `tools/`, `fuentes/generar_fuentes.sh`, `compilar.sh` and the
documentation) is by Israel Durán Domínguez and is published under the **GNU GPL version 3** license
([`LICENSE`](LICENSE) file).

Bóveda also uses libraries and fonts by other authors. Each one keeps its own license, and all of them can be used
inside a program licensed under the GPL-3.0 (see "Are they compatible?", at the end).

## Libraries included in `lib/`

They are copied as they are, with their exact version, from the `lib/` folder of LilyGO's repository
[`Xinyuan-LilyGO/T-Deck`](https://github.com/Xinyuan-LilyGO/T-Deck).

| Library | Version | Author | License | License text |
|---|---|---|---|---|
| [LVGL](https://lvgl.io) (`lib/lvgl`) | 8.4.0 | LVGL Kft | MIT | `lib/lvgl/LICENCE.txt` |
| QR Code generator (inside LVGL, for the QR codes of Transfer) | — | Project Nayuki | MIT | header of `lib/lvgl/src/extra/libs/qrcode/qrcodegen.c` |
| [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI) (`lib/TFT_eSPI`) | 2.5.43 | Bodmer; parts by Adafruit Industries | FreeBSD (BSD-2-Clause), with BSD and MIT parts by Adafruit | `lib/TFT_eSPI/license.txt` and `lib/TFT_eSPI/Fonts/GFXFF/license.txt` |
| [SensorLib](https://github.com/lewisxhe/SensorLib) (`lib/SensorsLib`) | 0.2.0 | Lewis He | MIT | `lib/SensorsLib/LICENSE` |
| [TinyGPSPlus](https://github.com/mikalhart/TinyGPSPlus) (`lib/TinyGPSPlus`) | 1.0.3 | Mikal Hart | LGPL-2.1 or later | header of `lib/TinyGPSPlus/src/TinyGPS++.h` and [`licencias/LGPL-2.1.txt`](licencias/LGPL-2.1.txt) |
| [ArduinoJson](https://arduinojson.org) (`lib/ArduinoJson`) | 7.4.3 | Benoît Blanchon | MIT | `lib/ArduinoJson/LICENSE.txt` |

The "GFXFF" fonts of TFT_eSPI are those of Adafruit_GFX, converted from GNU FreeFont (GPL-3.0 with a font
exception).

### The microphone driver (`lib/es7210_espressif`)

This one does not come from LilyGO's repository: it is Espressif's
[`espressif/es7210`](https://components.espressif.com/components/espressif/es7210) component (from the
[`espressif/esp-bsp`](https://github.com/espressif/esp-bsp) repository).

| Library | Version | Author | License | License text |
|---|---|---|---|---|
| es7210 (driver for the T-Deck Plus's ES7210 microphone chip) (`lib/es7210_espressif`) | 1.0.1 | Espressif Systems (Shanghai) CO LTD | Apache-2.0 | `lib/es7210_espressif/LICENSE` and [`licencias/Apache-2.0.txt`](licencias/Apache-2.0.txt) |

It is adapted: it writes the chip's registers with Arduino's `Wire` instead of the ESP-IDF I2C driver, and it
reserves its memory in the PSRAM. Each changed file says so at the beginning, and `lib/es7210_espressif/CAMBIOS.md`
explains what was changed (the Apache-2.0 license asks for changes to be stated).

## Fonts

The screen fonts (`src/fuentes/`) are generated with [lv_font_conv](https://github.com/lvgl/lv_font_conv)
(`fuentes/generar_fuentes.sh`) from these two fonts, which are in `fuentes/origen/`:

| Font | Author | License |
|---|---|---|
| Montserrat Medium (`fuentes/origen/Montserrat-Medium.ttf`) | Julieta Ulanovsky and The Montserrat Project Authors | SIL Open Font License 1.1 ([`licencias/OFL-1.1.txt`](licencias/OFL-1.1.txt)) |
| Font Awesome Free 5.9.0 (`fuentes/origen/FontAwesome5-Solid+Brands+Regular.woff`, the same one LVGL ships in `scripts/built_in_font`) | Fonticons, Inc. — [fontawesome.com](https://fontawesome.com) | font: SIL OFL 1.1; icons: CC BY 4.0 ([`licencias/CC-BY-4.0.txt`](licencias/CC-BY-4.0.txt)) |

The screen icons are from **Font Awesome Free** (https://fontawesome.com), licensed under CC BY 4.0.

## English word list

When Bóveda is in English, the "Easy to remember" passwords and the generator's phrases use, as it is, the English
list of [BIP-0039](https://github.com/bitcoin/bips/blob/master/bip-0039/english.txt) (2048 words), copied into
`src/palabras_en.cpp`. The Spanish list (`src/palabras_es.cpp`) belongs to the project itself.

| List | Authors | License | License text |
|---|---|---|---|
| BIP-0039, English list (`src/palabras_en.cpp`) | Marek Palatinus, Pavol Rusnak, Aaron Voisine and Sean Bowe | MIT ("This BIP falls under the MIT License") | header of `src/palabras_en.cpp` |

## Files that come from LilyGO

`boards/T-Deck-Plus.json` (the board for PlatformIO) and `include/lv_conf.h` (the LVGL configuration) come from
LilyGO's repository `Xinyuan-LilyGO/T-Deck`, with changes. That repository does not state any license. They are
configuration files: `lv_conf.h` starts from LVGL's `lv_conf_template.h` template (MIT). The pin numbers and the
steps to power on the T-Deck Plus also come from LilyGO's examples.

## What the compiler adds (not in this repository, but inside the `.bin`)

The firmware is compiled with PlatformIO (`espressif32@6.3.0`), which adds:

| Component | License |
|---|---|
| Arduino-ESP32 2.0.9 (the Arduino core for the ESP32) | LGPL-2.1 and Apache-2.0 (depending on the file) |
| ESP-IDF 4.4.4, with mbedTLS 2.28.1 (the encryption), FreeRTOS, lwIP and TinyUSB | Apache-2.0 (FreeRTOS and TinyUSB: MIT; lwIP: BSD) |
| Espressif's Wi-Fi and radio libraries | Espressif's license; distributed already compiled, without source code |

## Are they compatible with the GPL-3.0?

Yes:

- **MIT, BSD/FreeBSD and Apache-2.0** are permissive licenses: their code can go inside a GPL-3.0 program (the
  Apache-2.0, the microphone driver's license, is compatible with version 3 of the GPL, not with version 2).
- **LGPL-2.1 or later** (TinyGPSPlus and part of Arduino-ESP32): it can be combined with a GPL-3.0 program. As all
  the code is published, anyone can compile it again with a modified version of the library.
- **SIL OFL 1.1** (Montserrat and Font Awesome fonts): it allows including the fonts in a program; the fonts, and
  the screen fonts generated from them, keep their OFL license.
- **CC BY 4.0** (Font Awesome icons): the Free Software Foundation considers it compatible with the GPL-3.0; it
  asks for the source to be credited, which is done here.
- **GPL-3.0 with a font exception** (GNU FreeFont): it is the same license.

One caveat, the same one that almost every GPL firmware for the ESP32 has: Espressif's Wi-Fi and radio libraries
are binary, without source code. They are not part of this repository: the ESP32 build environment adds them.
