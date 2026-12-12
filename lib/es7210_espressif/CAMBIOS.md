# Driver ES7210 de Espressif, adaptado para Bóveda

Driver del micrófono ES7210 (el convertidor de 4 canales del T-Deck Plus) de Espressif, con licencia
**Apache-2.0** (texto completo en [`LICENSE`](LICENSE)). Lo usa la Grabadora de Bóveda desde la v0.7.11 en lugar del
driver del repositorio de LilyGO, cuya licencia («ESPRESSIF MIT License») solo permite usarlo en productos de
Espressif y no es compatible con la GPL-3.0 de Bóveda.

## Origen

- Componente: `espressif/es7210`, versión **1.0.1~1**, del ESP Component Registry
  (https://components.espressif.com/components/espressif/es7210).
- Repositorio: https://github.com/espressif/esp-bsp, carpeta `components/es7210`, commit
  `4dabefca0599b2249d356cb6a08268dd5e56bbaf`.
- Copyright: 2022 Espressif Systems (Shanghai) CO LTD. Las cabeceras SPDX de cada archivo se conservan.
- Espressif lo marca como obsoleto («deprecated») y recomienda `esp_codec_dev`. Para Bóveda da igual: el chip es el
  mismo y el driver solo escribe sus registros.

## Cambios (2026-12-12, para Bóveda) — Changes made for Bóveda

Los archivos cambiados lo dicen al principio, como pide la sección 4(b) de la licencia Apache-2.0.

1. `src/es7210.h` — `es7210_i2c_config_t` ya no lleva el puerto I2C del ESP-IDF, sino una función que escribe un
   registro (`write_reg`) y un puntero para ella (`user_ctx`). Ya no incluye `driver/i2c.h`.
   (*The I2C port was replaced by a user function that writes one register; `driver/i2c.h` is not included.*)
2. `src/es7210.c` — `es7210_write_reg()` llama a esa función en vez de montar una orden del driver I2C del ESP-IDF
   (en Bóveda, el puerto lo ocupa ya el `Wire` de Arduino, con el teclado y la pantalla táctil). `es7210_new_codec()`
   guarda la función, comprueba que no es NULL y reserva el «handle» en la PSRAM (`heap_caps_calloc` con
   `MALLOC_CAP_SPIRAM`): Bóveda deja la RAM interna para el DMA, el cifrado y el Wi-Fi.
   (*`es7210_write_reg()` calls that function; the handle is allocated in PSRAM.*)
3. Los valores de los registros y su orden no cambian.
4. Estructura: los tres archivos van juntos en `src/` (en el original, `es7210.c` en la raíz, `es7210.h` en
   `include/` y `es7210_reg.h` en `priv_include/`). `es7210_reg.h` y `README.md` van sin tocar. No se incluyen
   `CMakeLists.txt`, `idf_component.yml` ni la carpeta `test/` (son para compilar con el ESP-IDF).
5. Se añaden `library.json` (para PlatformIO) y este archivo.

## Lo que hace Bóveda además (fuera del driver, en `src/audio_esp.cpp`)

Elegir la pareja de micrófonos (la ganancia sin el bit de entrada y los registros de encendido de la otra pareja),
la salida que habla (registro 0x12), los relojes (0x01) y apagar el chip al parar. Lo hace con escrituras enteras de
registros, sin leer antes: en el T-Deck Plus, leer del ES7210 no siempre devuelve el registro pedido.
