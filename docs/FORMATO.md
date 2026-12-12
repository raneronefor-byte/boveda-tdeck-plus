# Formato de la bóveda en la microSD (Fases 2, 3, 4 y 5)

Código: `src/boveda.cpp` (formatos), `src/storage_seguro.cpp` (escritura atómica y copias),
`src/crypto.cpp` (primitivas con mbedTLS). Pruebas: Diagnóstico en el T-Deck y
`pruebas/prueba_cripto.sh` en la Pi.

## Archivos (todo dentro de `/carpeta_segura/`)
| Archivo | Qué es |
|---|---|
| `claves.bvk` | Cabecera de claves (904 bytes) |
| `claves_copia.bvk` | Copia idéntica de la cabecera |
| `boveda.bvd` | Base de datos cifrada (Fase 4: notas y contraseñas; Fase 5: notas por día, lugares y cuentas de códigos; Fase 6: redes Wi-Fi) |
| `backup/boveda.bvd.1` … `.3` | Las 3 versiones anteriores (`.1` = la más reciente) |
| `*.tmp` | Guardado a medias: al leer se recupera o se borra |
| `archivos/` | Fase 7: archivos cifrados con nombres aleatorios + índice cifrado |
| `prueba_diag/` | Solo mientras corre la prueba de Diagnóstico (se borra al terminar) |
| `borrando/` | Lo apartado tras la coacción, mientras se borra en segundo plano (Fase 3) |

Los nombres fijos no dicen nada del contenido. Los nombres reales de los archivos del usuario
irán cifrados en el índice (Fase 7).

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
  bóveda se comprueba que nadie ha tocado la cabecera (preguntas, MAC, N…).

## Cabecera de claves `claves.bvk` (904 bytes; números en little-endian)
| Pos. | Bytes | Campo |
|---|---|---|
| 0 | 4 | `BVDK` |
| 4 | 1 | versión (1) |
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

AAD de cada ranura (43 bytes): `BVDK` · versión · KDF · N (4) · `M` o `R` · su sal (32).
Cambiar N o una sal en el archivo impide abrir aunque se rehaga la suma (lo comprueba la prueba de la Pi).

Lectura: si la principal está dañada (falla la suma) se usa la copia y se repara la principal.
Si las dos valen pero son distintas (corte entre las dos escrituras), manda la principal y se
rehace la copia.

## Contenedor cifrado (`*.bvd`)
| Pos. | Bytes | Campo |
|---|---|---|
| 0 | 4 | `BVDA` |
| 4 | 1 | versión (1) |
| 5 | 1 | tipo (1 base de datos · 2 índice · 3 archivo · 0x50 prueba) |
| 6 | 1 | modo (0 = bloque único; el cifrado en flujo de 7.3 llega en la Fase 7) |
| 7 | 1 | reservado (0) |
| 8 | 32 | sal del archivo (TRNG) |
| 40 | 12 | nonce (TRNG) |
| 52 | 4 | longitud L de los datos |
| 56 | L | datos cifrados (AES-256-GCM) |
| 56 + L | 16 | etiqueta GCM |

AAD = los 56 bytes de la cabecera (magia, versión, tipo, sal, nonce y longitud): cambiar
cualquiera de ellos se detecta. Máximo 8 MB por contenedor.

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

## Autenticación (Fase 3: `src/auth.cpp`, pantallas en `src/ui_auth.cpp`)

### NVS (namespace propio `boveda`; nada secreto; nunca se borra la NVS entera)
| Clave | Qué es |
|---|---|
| `bola`, `tz`, `acc` | Ajustes de la bola, zona horaria y accesibilidad (Fase 1) |
| `ult_fallo` | Último fallo del programa (Diagnóstico) |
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
4. Sin cabecera válida: si hay archivos de cabecera u otros datos (sin contar `borrando/` ni
   `prueba_diag/`) → «No se puede abrir la bóveda» (Reintentar o «Empezar de cero», que pide
   pulsar dos veces); si no → asistente.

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

