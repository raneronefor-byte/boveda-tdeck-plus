# Formato de la bóveda en la microSD (Fases 2, 3, 4 y 5; V8; V9)

Código: `src/boveda.cpp` (formatos), `src/storage_seguro.cpp` (escritura atómica y copias),
`src/crypto.cpp` (primitivas con mbedTLS). Pruebas: Diagnóstico en el T-Deck y
`pruebas/prueba_cripto.sh` en la Pi.

## Archivos (todo dentro de `/carpeta_segura/`)
| Archivo | Qué es |
|---|---|
| `claves.bvk` | Cabecera de claves (904 bytes; desde la V8, 996: versión 2 con el par X25519 de las grabaciones) |
| `claves_copia.bvk` | Copia idéntica de la cabecera |
| `boveda.bvd` | Base de datos cifrada (Fase 4: notas y contraseñas; Fase 5: notas por día, lugares y cuentas de códigos; Fase 6: redes Wi-Fi) |
| `backup/boveda.bvd.1` … `.3` | Las 3 versiones anteriores (`.1` = la más reciente) |
| `*.tmp` | Guardado a medias: al leer se recupera o se borra |
| `archivos/` | Fase 7: archivos cifrados con nombres aleatorios + índice cifrado |
| `grabaciones/<id>.bvg` | v0.7.8: grabaciones de voz, cifradas en flujo (ver abajo); el nombre, la fecha y la duración solo están en `boveda.bvd` |
| `rapidas/<id>.bvg` y `<id>.bvi` | V8: grabaciones rápidas (desde la pantalla de la contraseña, sin la DEK): el audio y su nombre y fecha, los dos cifrados con la clave pública (modo 2). Al entrar con la contraseña pasan a `grabaciones/` y al índice |
| `formato.txt` | V8: la versión del formato, en texto y sin cifrar (no es secreta): `BOVEDA-FORMATO`, `cabecera N`, `datos N` y `firmware X.Y.Z`, una por línea. Se escribe al entrar (solo si cambia). Una versión que encuentra una bóveda más nueva lo dice (E-BOV-13) en vez de «dañada» |
| `prueba_diag/` | Solo mientras corre la prueba de Diagnóstico (se borra al terminar) |
| `borrando/` | Lo apartado tras la coacción, mientras se borra en segundo plano (Fase 3) |

Los nombres fijos no dicen nada del contenido. Los nombres reales de los archivos del usuario
irán cifrados en el índice (Fase 7).

### Copia antes de cambiar de formato (`antes/`, V9; `src/copia_antes.cpp`)
Justo antes de convertir una bóveda de un formato más viejo (cabecera o datos), antes de escribir nada, se copian
tal cual a `antes/`: `claves.bvk`, `claves_copia.bvk`, `boveda.bvd`, `backup/boveda.bvd.1` a `.3` y `formato.txt`
(allí se llama `formato_original.txt`). El audio y los archivos no (no se convierten). `antes/formato.txt` se escribe
el último (sin él la copia no cuenta): `BOVEDA-COPIA-ANTES`, `cabecera N`, `datos N`, `firmware X` (de los datos
copiados; «?» si no se sabe) y `hecha_por X.Y.Z`. Solo la de la última conversión. «Preparar para volver a la
versión anterior» la pone en su sitio (cada archivo con su `.tmp`), quita lo que la copia no tenía y borra `antes/`.
Se borra (borrado seguro) al cambiar la contraseña maestra o el código de recuperación; la autodestrucción y la
coacción destruyen su cabecera.

### Copia de seguridad de Transferir (`.tar`, V9; `src/copia_tar.cpp`)
Un `.tar` «ustar» (POSIX.1-1988): cada archivo como `carpeta_segura/<ruta>` (cabecera de 512 B y el contenido
rellenado con ceros hasta múltiplo de 512), tal cual está en la tarjeta (cifrado). Entran la raíz, `backup/`,
`archivos/`, `grabaciones/`, `rapidas/`, `antes/` y `antes/backup/`; no entran los `.tmp`, `prueba_diag/`,
`borrando/` ni la grabación que se está grabando. «Sin grabaciones»: sin `grabaciones/` ni `rapidas/`. Al final,
`MANIFIESTO.txt` (fuera de `carpeta_segura/`): `BOVEDA-COPIA-DE-SEGURIDAD`, `version X.Y.Z`, `tipo completa` o
`tipo sin_grabaciones`, `fecha <unix>`, `archivos N` y una línea por archivo `<sha256 hex> <bytes>
carpeta_segura/<ruta>`; y dos bloques de ceros. Sin el MANIFIESTO, la descarga se cortó.

## Jerarquía de claves
- **DEK** = 32 bytes del TRNG. Nunca se guarda en claro.
- **KEK maestra** = PBKDF2-HMAC-SHA256(contraseña, sal_m, N): envuelve la DEK (AES-256-GCM).
- **KEK de recuperación** = PBKDF2(código de 25 caracteres normalizado, sal_r, N): envuelve otra copia.
- **Coacción**: verificador = HMAC-SHA256(PBKDF2(código de coacción, sal_m, N), "coaccion").
  Sin código: 32 bytes aleatorios (no se nota si hay uno). Depende de sal_m: al cambiar la
  contraseña queda desactivado y hay que volver a pedirlo.
- **Preguntas**: hash = PBKDF2(respuesta normalizada, sal propia, N). No descifran nada.
- **N**: se calibra para ~2,5 s en el T-Deck (Diagnóstico → Velocidad de PBKDF2). La bóveda de
  prueba de Diagnóstico usa N = 2000 para ir rápido.
- **Subclave de cada archivo** = HKDF-SHA256(DEK, sal del archivo, "BVDA v1"). Con una sal y un
  nonce nuevos del TRNG en cada guardado, nunca se repite un nonce con la misma clave.
- **HMAC de la cabecera** con HKDF-SHA256(DEK, sin sal, "BVDK v1 cabecera"): tras abrir la
  bóveda se comprueba que nadie ha tocado la cabecera (preguntas, MAC, N… y, desde la V8, la clave pública).
- **Par X25519 de las grabaciones** (V8): privada = 32 bytes del TRNG, envuelta con AES-256-GCM
  (clave = HKDF-SHA256(DEK, sin sal, "BVDK v2 x25519"), nonce del TRNG, AAD = `BVDK` · `X` · la pública).
  La pública va en claro en la cabecera (firmada por el HMAC). Se crea con la bóveda o, en las de antes, al
  entrar la primera vez con la V8 (la cabecera pasa a la versión 2). Cambiar la contraseña no la cambia.

## Cabecera de claves `claves.bvk` (904 bytes en la versión 1, 996 en la 2; números en little-endian)
| Pos. | Bytes | Campo |
|---|---|---|
| 0 | 4 | `BVDK` |
| 4 | 1 | versión (1; 2 desde la V8, con el par X25519) |
| 5 | 1 | KDF (1 = PBKDF2-HMAC-SHA256) |
| 6 | 1 | opciones (bit 0: respuestas en minúsculas) |
| 7 | 1 | número de preguntas (0–3) |
| 8 | 4 | N (iteraciones, 1000 … 10 000 000) |
| 12 | 4 | generación (sube en cada guardado) |
| 16 | 32 | sal maestra |
| 48 | 12 | nonce maestra |
| 60 | 32 | DEK envuelta (maestra) |
| 92 | 16 | etiqueta GCM (maestra) |
| 108 | 32 | sal de recuperación |
| 140 | 12 | nonce de recuperación |
| 172 | 32 | DEK envuelta (recuperación) |
| 204 | 16 | etiqueta GCM (recuperación) |
| 220 | 32 | verificador de coacción |
| 252 | 6 | MAC de fábrica del T-Deck (vinculación, 5.6) |
| 258 | 6 | reservado (0) |
| 264 | 3 × 192 | preguntas: texto UTF-8 (128, terminado en 0) · sal (32) · hash (32) |
| 840 | 32 | HMAC-SHA256 de los bytes 0–839 (clave derivada de la DEK) |
| 872 | 32 | SHA-256 de los bytes 0–871 (sin clave: detecta daños para usar la copia) |

Versión 2 (V8): igual hasta el byte 839, y después:

| Pos. | Bytes | Campo |
|---|---|---|
| 840 | 32 | clave pública X25519 de las grabaciones |
| 872 | 12 | nonce de la privada envuelta |
| 884 | 32 | privada envuelta (AES-256-GCM) |
| 916 | 16 | etiqueta GCM de la privada |
| 932 | 32 | HMAC-SHA256 de los bytes 0–931 |
| 964 | 32 | SHA-256 de los bytes 0–963 |

AAD de cada ranura (43 bytes): `BVDK` · 1 · KDF · N (4) · `M` o `R` · su sal (32). (Ese byte es siempre 1, también
en la cabecera de la versión 2: así las ranuras no cambian al convertirla.)
Al entrar con la V8 se comprueba que la privada corresponde a la pública. La pública, ya comprobada, se apunta
también en la NVS (`xpub`): grabar sin contraseña solo funciona si la de la microSD coincide con esa.
Cambiar N o una sal en el archivo impide abrir aunque se rehaga la suma (lo comprueba la prueba de la Pi).

Lectura: si la principal está dañada (falla la suma) se usa la copia y se repara la principal.
Si las dos valen pero son distintas (corte entre las dos escrituras), manda la principal y se
rehace la copia.

## Contenedor cifrado (`*.bvd`)
| Pos. | Bytes | Campo |
|---|---|---|
| 0 | 4 | `BVDA` |
| 4 | 1 | versión (1) |
| 5 | 1 | tipo (1 base de datos · 2 índice · 3 archivo · 4 grabación · 0x50 prueba) |
| 6 | 1 | modo (0 = bloque único; 1 = cifrado en flujo, ver «Cifrado en flujo») |
| 7 | 1 | reservado (0) |
| 8 | 32 | sal del archivo (TRNG) |
| 40 | 12 | nonce (TRNG) |
| 52 | 4 | longitud L de los datos |
| 56 | L | datos cifrados (AES-256-GCM) |
| 56 + L | 16 | etiqueta GCM |

AAD = los 56 bytes de la cabecera (magia, versión, tipo, sal, nonce y longitud): cambiar
cualquiera de ellos se detecta. Máximo 8 MB por contenedor.

## Cifrado en flujo (modo 1; v0.7.8: `src/flujo.cpp`)
Para lo que no cabe de una vez en la RAM (las grabaciones de voz; después, la Bóveda USB). Estilo STREAM, como
el «streaming AES-GCM-HKDF» de Tink. Cabecera de 56 bytes:

| Pos. | Bytes | Campo |
|---|---|---|
| 0 | 4 | `BVDA` |
| 4 | 1 | versión (1) |
| 5 | 1 | tipo (4 = grabación) |
| 6 | 1 | modo (1) |
| 7 | 1 | reservado (0) |
| 8 | 32 | sal del archivo (TRNG) |
| 40 | 7 | prefijo del nonce (TRNG) |
| 47 | 5 | ceros |
| 52 | 4 | tamaño del bloque en claro (8192) |

Después, los bloques: cada uno, sus datos cifrados (AES-256-GCM) + su etiqueta de 16 bytes.
- Subclave del archivo = HKDF-SHA256(DEK, sal, "BVDA v1 flujo").
- Nonce del bloque `i` = prefijo (7 B) ‖ `i` (4 B, big-endian) ‖ marca (1 B). Marca 0 = bloque intermedio
  (exactamente 8192 bytes); 1 = el último (0 a 8191 bytes); 2 = último bloque VACÍO que solo escribe la
  recuperación tras un corte de luz (así nunca se repite el nonce de un bloque «último» que ya se hubiera
  empezado a escribir).
- AAD de cada bloque = los 56 bytes de la cabecera.
- Tamaño del archivo = 56 + k·8208 + r + 16 (k bloques llenos y un último de r bytes).
- Así no se pueden cambiar, quitar, repetir ni reordenar bloques, ni cortar el final: al descifrar, si falla
  una etiqueta, se para y se descarta (en la web, la descarga se corta y la página no la da por buena).
- Única excepción: la grabación que estaba en curso cuando se cortó la
  luz. Está apuntada como «grabando» en `boveda.bvd` desde que empieza; al volver a abrir la bóveda se
  comprueban sus bloques llenos en orden, el archivo se corta tras el último que descifra y se le añade un
  bloque final vacío con marca 2. Queda como «recuperada». Cualquier otro archivo sin su final se rechaza.
- La tarjeta se sincroniza cada 4 bloques (~1 s de audio): es lo más que se pierde si se va la luz.

### Modo 2: con la clave pública (V8)
Para grabar sin la DEK (grabaciones rápidas, y que siga grabando aunque se bloquee). TODAS las grabaciones nuevas
van así; las de antes (modo 1) se siguen abriendo con la DEK.
- En el sitio de la sal (bytes 8–39) va la pública de un par efímero nuevo del TRNG.
- Secreto = X25519(efímera privada, pública de la bóveda) (se rechaza uno todo ceros). La efímera privada y el
  secreto se ponen a cero en cuanto se calcula la subclave.
- Subclave = HKDF-SHA256(sal = efímera pública ‖ pública de la bóveda, secreto, "BVDA v1 flujo x25519").
  Para abrirla: X25519(privada de la bóveda, efímera pública), la misma.
- Bloques, nonces y AAD, igual que en el modo 1.
- Una grabación que seguía grabando cuando se bloqueó la bóveda se cierra al entrar, como la del corte de luz.

### Grabaciones rápidas (`rapidas/`, V8)
- `<id>.bvg`: el audio, en modo 2 (tipo 4). `<id>` = 16 cifras hexadecimales al azar.
- `<id>.bvi`: nombre y fecha, un archivo en flujo de un solo bloque (marca 1), modo 2, tipo 5. En claro:
  `BVRI` · 1 · fecha (4, segundos Unix, 0 = sin hora fiable) · largo (1) · nombre UTF-8 (hasta 63 bytes).
- Sin entrar, como mucho 10 grabaciones o 2 horas de audio en total (por el tamaño de los archivos).
- Al entrar con la contraseña: se lee el `.bvi` con la DEK, se apunta en el índice como «grabando», se mueve el
  audio a `grabaciones/`, se cierra si le falta el final y queda «lista»; el `.bvi` se borra.

## Escritura atómica y copias
1. Escribir `x.tmp`, sincronizar (fsync) y cerrar.
2. Volver a leerlo de la tarjeta: tiene que ser idéntico y descifrar (o pasar la suma).
3. Rotar: borrar `backup/x.3`; `backup/x.2 → .3`; `backup/x.1 → .2`; `x → backup/x.1`.
4. Renombrar `x.tmp → x`.

Al leer: `x` si vale (y se borra un `.tmp` sobrante); si no, `x.tmp` si vale (corte justo
antes del paso 4); si no, `backup/x.1`, `.2` y `.3`, y la buena se restaura como `x`.
Un corte de luz en cualquier punto deja siempre una versión buena.

## Borrados
`storage_seguro` solo lee, escribe y borra dentro de `/carpeta_segura/` (rechaza `..`, `//`
y cualquier otra ruta). Destruir la cabecera = sobrescribirla (y su copia y sus `.tmp`) con
datos del TRNG, sincronizar y borrar.
Borrar una grabación (v0.7.8) = borrado seguro (7.5): sobrescribir el archivo entero con ceros por trozos,
sincronizar y borrar; después se quita del índice. Limitación de 7.5: la microSD reparte las escrituras y
puede guardar copias físicas (aunque lo que quede va cifrado). La autodestrucción y la coacción borran
`/carpeta_segura/` entera: las grabaciones se van con ella.

## Autenticación (Fase 3: `src/auth.cpp`, pantallas en `src/ui_auth.cpp`)

### NVS (namespace propio `boveda`; nada secreto; nunca se borra la NVS entera)
| Clave | Qué es |
|---|---|
| `bola`, `tz`, `acc` | Ajustes de la bola, zona horaria y accesibilidad (Fase 1) |
| `mic` | Grabadora: la pareja de micrófonos que funcionó la última vez (1 byte; v0.7.10) |
| `zum` | Grabadora: frecuencias (Hz) de los tonos fijos de zumbido que se quitan al grabar (2 × u16; 0 = ninguno; las mide Diagnóstico; v0.7.11) |
| `usb` | Teclado USB (1 byte; v0.7.12): bit 0 = distribución (0 español, 1 inglés EE. UU.), bit 1 = velocidad (0 normal, 1 lenta) |
| `ult_fallo` | Último fallo del programa (Diagnóstico) |
| `xpub` | V8: copia de la clave pública X25519 de las grabaciones (32 bytes; no es secreta), comprobada con la firma de la cabecera al entrar |
| `auth` | Contador (6 bytes): versión, respuestas falladas en la pregunta de autodestrucción, pregunta elegida para el control (0xFF = ninguna), reservado y fallos seguidos (u16) |
| `auth_cfg` | Ajustes (8 bytes): versión, límite de fallos (10), intentos de la pregunta (1), reservado, tope del retraso (900 s) y bloqueo automático (300 s). En la Fase 3 no se escribe: se usan esos valores; la Fase 6 los podrá cambiar |

El contador se escribe ANTES de comprobar cada contraseña, código o respuesta (5.2) y solo
vuelve a 0 con una correcta. Retraso según los fallos seguidos: 1, 2, 5, 10, 30 s y
luego doblando hasta el tope; tras reiniciar se espera el retraso entero.

### Arranque: por dónde se empieza
1. Sin microSD → «Falta la microSD» (Reintentar).
2. La pregunta de autodestrucción ya no tiene intentos (se falló y no terminó el borrado,
   o se cortó la luz mientras se comprobaba la última respuesta) → se termina el borrado.
3. Cabecera válida: límite de fallos superado → pregunta de autodestrucción; MAC distinta
   → pregunta de vinculación; si no → contraseña.
4. (V8) Sin cabecera válida, pero de una versión más nueva (el byte de versión de `claves.bvk` o de
   la copia es mayor que el que conoce esta versión, o `formato.txt` dice una cabecera o unos datos
   más nuevos) → «Bóveda de una versión más nueva» (E-BOV-13), solo con Reintentar: nunca «Empezar de cero».
5. Sin cabecera válida: si hay archivos de cabecera u otros datos (sin contar `borrando/` ni
   `prueba_diag/`) → «No se puede abrir la bóveda» (Reintentar o «Empezar de cero», que pide
   pulsar dos veces); si no → asistente.
6. (V8) Tras entrar, una base de datos de una versión más nueva (`v`, o `formato.txt` si ni se
   descifra) no se toca ni se guarda encima: «Estos datos son de una versión más nueva» (E-BD-20).

### Asistente
Contraseña (mín. 12 caracteres) → 1 a 3 preguntas → código de coacción opcional (mín. 12 y
distinto de la contraseña) → N calibrada (~2,5 s) y todas las claves en la RAM → el código
de recuperación se enseña y se comprueba tecleándolo → solo entonces se escribe la cabecera.
Nunca se escribe encima de otra bóveda.

### Coacción (5.5, D3)
Con el código de coacción: (1) se destruyen la cabecera y su copia (TRNG + borrar); (2) todo
lo demás de `/carpeta_segura` se mueve a `borrando/` (renombrar es instantáneo) y se borra
en segundo plano; (3) se crea una bóveda VACÍA con la misma N, la misma sal maestra y las
mismas preguntas, que se abre con el código de coacción. Su ranura de recuperación es
inservible y no tiene código de coacción. Así, también tras reiniciar, todo parece normal.

### Cabecera manipulada
Si tras entrar el HMAC de la cabecera no cuadra (alguien la cambió fuera del T-Deck y rehízo
la suma), se avisa y se piden de nuevo las preguntas y el código de coacción; luego se
vuelve a firmar con la DEK.

## Base de datos `boveda.bvd` (Fase 4: `src/basedatos.cpp`, pantallas en `src/ui_bd.cpp`; Fase 5: `src/ui_util.cpp`)
Contenedor cifrado de tipo 1 (ver arriba) con un JSON (ArduinoJson 7.4.3) dentro. Se guarda
entero en cada cambio (escritura atómica + 3 copias en `backup/`). Los campos vacíos no se
escriben; al leer, lo que falta o tiene otro tipo toma el valor por defecto, lo que pasa del
límite se recorta y todo texto se sanea (UTF-8 válido).
```json
{"v":2, "sig":43,
 "notas":  [{"id":1, "t":"Título", "x":"Texto…", "c":2, "m":1764680000}],
 "claves": [{"id":7, "w":"https://google.com", "n":"Google", "u":"yo@correo.es",
             "p":"la contraseña", "o":"nota", "m":0}],
 "dias":    [{"id":9, "f":20261208, "x":"Nota de ese día", "m":0}],
 "lugares": [{"id":10, "n":"Casa", "la":404168000, "lo":-37038000, "m":0}],
 "totp":    [{"id":11, "n":"Correo", "s":"JBSWY3DPEHPK3PXP", "d":6, "p":30, "a":0, "m":0}],
 "calc":    [{"e":"2+3×4", "r":"14"}, {"e":"√2", "r":"1,414213562"}]}
```
| Campo | Qué es | Límite |
|---|---|---|
| `v` | versión del formato (2 desde la Fase 5; la 1 se sigue leyendo); una más nueva no se toca | — |
| `sig` | próximo id (los ids son únicos entre todo: notas, contraseñas, días, lugares y cuentas) | — |
| notas `t` / `x` | título / texto | 80 / 4000 caracteres |
| notas `c` | color de la paleta: 0 ámbar, 1 turquesa, 2 verde, 3 rojo, 4 violeta, 5 azul, 6 rosa, 7 gris | — |
| claves `w` `n` `u` `p` `o` | web, nombre, usuario, contraseña, nota | 200, 60, 120, 120, 500 |
| dias `f` / `x` | fecha AAAAMMDD (una nota por día) / texto | — / 1000 caracteres |
| lugares `n` / `la` / `lo` | nombre / latitud y longitud en diezmillonésimas de grado | 60 / ±90° y ±180° |
| totp `n` / `s` | nombre / clave en base32 (mayúsculas, sin espacios) | 60 / 128 |
| totp `d` / `p` / `a` | cifras (6-8; 6 si falta), periodo en s (10-120; 30 si falta), algoritmo (0 SHA-1, 1 SHA-256, 2 SHA-512) | — |
| calc `e` / `r` | historial de la calculadora (v0.5.1): la operación / su resultado, tal cual se ven; la más vieja primero | 100 / 40 caracteres |
| `m` | hora Unix del último cambio (0 = sin hora fiable) | — |

Como mucho 2000 notas, 5000 contraseñas, 3660 notas por día, 300 lugares y 100 cuentas de
códigos. Al leer se saltan los días con fecha imposible o repetida y los lugares fuera de rango.
Del historial de la calculadora se guardan las 100 últimas operaciones (al llegar a 100 sale la
más vieja; al leer, si hubiera más, se quedan las más nuevas). Se guarda tras cada «=» (varias
seguidas van en el mismo guardado) y solo se borra con «Borrar historial» (con confirmación):
bloquear o reiniciar no lo borran.
Un firmware anterior a la v0.5.0 ve la versión 2 como «más nueva» y no escribe encima: no se
pierde nada al volver a una versión vieja. Las contraseñas de la misma web (mismo «sitio»:
la web sin `https://`, sin `www.` y sin ruta; p. ej. `google.com`) se agrupan en la lista; no
puede haber dos con el mismo sitio y el mismo usuario. Si el archivo y sus copias no se
pueden leer, no se guarda nada encima (las listas avisan del error).

### Grabaciones en la base de datos (v0.7.8: versión 6)
Desde la v0.7.8 la base de datos es la **versión 6**: un firmware anterior la ve como «más nueva» y no
escribe encima (así no se pierde el índice de las grabaciones al volver a una versión vieja).
```json
"grab": [{"id":51, "m":1796659200, "b":288000, "e":1, "r":1, "f":"0123456789abcdef", "n":"Grabación 7 dic 18:05"}],
"aj": {"gv":6, "gs":1}
```
| Campo | Qué es | Límite |
|---|---|---|
| grab `f` | nombre del archivo en `grabaciones/` (16 cifras hexadecimales al azar) | — |
| grab `n` | nombre que se ve | 60 caracteres |
| grab `m` | hora Unix del principio (0 = sin hora fiable) | — |
| grab `b` | bytes de audio (16 kHz, mono, 16 bits: 32 000 por segundo) | 3 840 000 (2 min, desde la v0.7.10; las de antes, hasta 9 600 000 = 5 min, se siguen oyendo) |
| grab `e` | 1 = grabando (solo mientras graba o tras un corte de luz); si falta, lista | — |
| grab `r` | 1 = se cerró tras un corte de luz | — |
| grab `p` | (v0.7.10, opcional) nivel de la voz al grabar: el pico que solo supera el 2 % de los trozos de ~16 ms. Al escuchar en el T-Deck se sube hasta −6 dB (como mucho ×8). Si falta (grabaciones de antes), suena tal cual. No cambia la versión de la base de datos: un firmware anterior lo ignora | 1–32 767 |
| aj `gv` / `gs` | volumen del altavoz (0-10, 6 si falta) / sensibilidad del micrófono (0 baja, 1 media, 2 alta) | — |

Como mucho 200 grabaciones. La más vieja va primero.

### Contraseña pendiente y contraseñas antiguas (v0.7.12: versión 7)
Desde la v0.7.12 la base de datos es la **versión 7**: un firmware anterior la ve como «más nueva» y no la abre
ni escribe encima (no se pierde nada, pero la v0.7.11 ya no la entiende: por eso el README pide copiar
`/carpeta_segura/` antes de instalar la v0.7.12). Las de la versión 6 se abren igual y se guardan como 7.
```json
"claves": [{"id":7, "w":"…", "u":"…", "p":"la de ahora", "pp":"Caballo.Puerta.Nube.Lento.Mar.27",
            "h":[{"p":"la anterior", "f":1796659200}, {"p":"la de antes"}], "m":0}],
"gen": {"f":2, …}
```
| Campo | Qué es | Límite |
|---|---|---|
| claves `pp` | la contraseña nueva de «Cambiar la contraseña en la web» mientras no se confirma (si falta, no hay cambio en marcha). Se guarda nada más generarla; al confirmar pasa a `p` y la de antes, a `h` | 120 caracteres |
| claves `h` | contraseñas antiguas, la más reciente primero (`p`: la contraseña; `f`: hora Unix de cuando se dejó de usar, solo si la hora era fiable). Cualquier cambio de `p` (en el T-Deck o en la web, también al confirmar) guarda la de antes; si ya estaba, sube al principio | 5 por cuenta |
| gen `f` | qué genera el generador: 0 contraseña, 1 frase (solo en Utilidades), 2 «Fácil de recordar» (v0.7.12) | — |
