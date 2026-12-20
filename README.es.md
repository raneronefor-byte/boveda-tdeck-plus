[English](README.md) · **Español**

> [!WARNING]
> **Versión de pruebas: úsala con datos de prueba y no como única copia de tus contraseñas.**

> [!CAUTION]
> **AVISO:** Bóveda es un proyecto personal en fase de pruebas. Se ofrece tal cual, sin ninguna garantía. Úsalo bajo tu propia responsabilidad: el autor no se hace responsable de pérdidas de datos, daños en el dispositivo ni de ningún otro problema derivado de su uso. Haz siempre copias de seguridad y no guardes todavía datos reales. Este aviso se suma a la ausencia de garantía que ya indica la licencia GPL-3.0.

# Bóveda

**Bóveda — firmware para LilyGO T-Deck Plus**

Bóveda convierte el LilyGO T-Deck Plus (ESP32-S3, con teclado, pantalla táctil, bola y GPS) en una libreta
cifrada de bolsillo: notas y contraseñas guardadas cifradas en la microSD, y unas cuantas utilidades. Funciona
sin internet, en español o en inglés, y se instala con M5Launcher. También graba notas de voz, cifradas, y escribe
tus usuarios y contraseñas en el ordenador por el cable USB, como un teclado.

## Qué hace hoy

### Dos idiomas: español e inglés (desde la v0.7.13)
- La primera vez que arranca pregunta el idioma («Español» o «English») y después el teclado de tu ordenador
  (español o inglés de EE. UU.), para escribir por USB. Se cambian cuando quieras en Configuración → Idioma y en
  Configuración → Teclado USB.
- Si ya tenías una bóveda de una versión anterior, sigue en español y no te pregunta nada.
- Todo sale en el idioma elegido: las pantallas, los mensajes, los informes de las pruebas y la web de Transferir.
- Los errores llevan un código que es igual en los dos idiomas (por ejemplo, `E-SD-01`), para poder buscarlo
  aunque el informe esté en el otro idioma.

### Seguridad
- Todo se guarda cifrado (AES-256-GCM) en la microSD, dentro de la carpeta `/carpeta_segura/`.
- La contraseña maestra no se guarda en ningún sitio: la clave sale de ella con PBKDF2-HMAC-SHA256, que tarda
  2 o 3 segundos a propósito para frenar a quien pruebe contraseñas.
- Código de recuperación, para apuntarlo en papel, por si olvidas la contraseña maestra.
- Esperas cada vez más largas tras cada fallo y un límite de fallos. Pasado el límite, hace una pregunta de
  seguridad: si también se falla, la bóveda se borra.
- Código de coacción (opcional): una contraseña falsa que borra la bóveda y enseña una vacía, como si nada.
- Grabaciones con clave pública (X25519, desde la v0.7.17): se pueden cifrar sin la contraseña, pero solo se abren
  con ella.
- Bloqueo automático tras unos minutos sin usarlo.
- Copias de seguridad cifradas (las 3 últimas) y guardado a prueba de cortes de batería.
- Bluetooth y LoRa, apagados. El Wi-Fi, también, salvo cuando hace falta.

### Notas y contraseñas
- Notas con título y color.
- Contraseñas por web, con varios usuarios en cada una y búsqueda. Van en dos grupos: «Mías» y «Google» (las
  importadas del archivo CSV de contraseñas de Google).
- «Sugerir contraseña»: el T-Deck crea una al azar, con el largo y los símbolos que elijas, o una «fácil de
  recordar».
- Contraseñas antiguas (desde la v0.7.12): las 5 últimas de cada cuenta, con la fecha del cambio si la hora era
  fiable. Se ven con el ojo y se pueden borrar. Cualquier cambio de contraseña, en el T-Deck o en la web, guarda
  la antigua.

### Escribir por USB: el T-Deck como teclado (desde la v0.7.12)
- Conecta el T-Deck al ordenador con un cable USB: se presenta como un teclado (y, desde la v0.7.15, un ratón), y
  nada más (ni puerto serie ni pendrive). Está pensado para Windows, Linux y Android (con un cable OTG). Probado con el T-Deck en una
  Raspberry Pi; en Windows y en Android se ha comprobado con sus distribuciones de teclado, pero todavía no con
  el aparato: si te falla, avisa.
- En cada contraseña guardada, tres botones: «Escribir usuario», «Escribir contraseña» y «Usuario + Tab +
  contraseña». Están en gris si no hay ningún ordenador conectado; arriba, un icono de USB dice si lo hay.
- Al pulsar uno, una cuenta atrás de 3 segundos te deja poner el cursor en el campo del ordenador. Nunca pulsa
  Intro (la única excepción: al escribir un archivo de texto, ver «Transferir por la web»), y el Tab solo va
  entre el usuario y la contraseña.
- Lo paran cualquier tecla del T-Deck, la bola, tocar la pantalla, bloquearlo o quitar el cable. Con la bóveda
  bloqueada no escribe nada.
- **Cambiar la contraseña de una web**, paso a paso: «Escribir antigua» → «Generar nueva» → «Escribir nueva» (la
  escribe dos veces, para el campo nuevo y el de confirmar) → «Confirmar cambio». Hasta que confirmas, la nueva
  queda guardada (cifrada) como pendiente y la antigua no se borra; al confirmar, la antigua pasa a «Contraseñas
  antiguas».
- Configuración → Teclado USB: la distribución (español o inglés de EE. UU.), la velocidad (normal o lenta, para
  ordenadores que se comen letras), el ritmo natural y «Escribir un texto de prueba».
- Ritmo natural (desde la v0.7.13; viene encendido): el tiempo entre una tecla y la siguiente cambia un poco al
  azar, como cuando escribe una persona. Tarda algo más (unas décimas de segundo en una contraseña de 20 letras).
  Se apaga en Configuración → Teclado USB.
- **El ordenador tiene que tener la misma distribución que el T-Deck.** En Windows y en la Raspberry Pi es la
  distribución del teclado del sistema; en Android, la del teclado físico (Ajustes → Sistema → Teclado → Teclado
  físico; el nombre exacto cambia según el móvil). Si el ordenador tiene el Bloq Mayús puesto, el T-Deck lo quita
  antes de escribir y lo vuelve a poner después.
- Con la distribución española, cinco signos no salen igual en todos los sistemas, y el T-Deck avisa antes de
  escribirlos: `` ~ ^ ` ´ ¨ ``. En Windows deberían salir bien. En Android, `` ~ ^ ` `` salen como `˜ ˆ ˋ` (se
  parecen, pero son otros). En Linux, `´ ¨` salen como `' "` y la `~` puede llevar un espacio de más. Si una
  contraseña los lleva y la vas a escribir en Android, pon la distribución inglés (EE. UU.) en el móvil y en el
  T-Deck. Las letras, las cifras, la ñ, las tildes y los demás signos salen bien en Linux, y en Windows y en
  Android también deberían salir bien.
- Con la distribución inglesa solo se escriben las letras sin tilde, las cifras y los signos del teclado inglés:
  si un texto lleva una ñ, una tilde o un €, el T-Deck avisa y no escribe nada.
- **Conecta el cable USB solo cuando la Bóveda ya esté en marcha, y solo a ordenadores tuyos** (el porqué está
  en «Aviso», abajo).

### Teclado y ratón (desde la v0.7.15)
Utilidades → «Teclado y ratón»: el T-Deck hace de teclado y ratón del ordenador por el cable USB, por si se te
rompe el del ordenador.
- Lo que escribes en el T-Deck va al ordenador (también Intro, Retroceso, la ñ y las tildes), con la distribución
  de Configuración → Teclado USB.
- La bola mueve el ratón; pulsarla es un clic, y si la giras pulsada, arrastras. «Clic dcho.» hace que el
  siguiente clic sea derecho, y con «Desplazar» la bola mueve la página.
- Botones en la pantalla: Ctrl, Alt, Mayús, Esc, Tab, Supr, flechas, á é í ó ú ü ñ ¿ ¡ € º ª y, en «Más teclas»,
  Windows, Inicio, Fin, Re Pág, Av Pág y F1 a F12. Ctrl, Alt, Mayús y Windows valen para la siguiente tecla, así
  que Ctrl+C es tocar «Ctrl» y pulsar la C. Windows tocada dos veces abre el menú Inicio.
- Se sale con «Salir» (arriba) o con Alt+C. Al salir, al bloquear o al quitar el cable, el T-Deck suelta todo lo
  que tuviera pulsado en el ordenador. Se bloquea solo como siempre si no tocas nada durante el tiempo del bloqueo
  automático.
- Puede que no funcione en la BIOS ni en pantallas antes de que arranque el sistema (como el PIN de BitLocker): el
  T-Deck no se presenta como el teclado sencillo que usan algunas de ellas.

### Utilidades sin bloqueo (desde la v0.7.16)
Opción de Configuración → Seguridad, apagada al principio. Para entrar hace falta siempre la contraseña maestra.
- Con la opción encendida, si el bloqueo automático salta mientras estás en Utilidades, la bóveda se cierra por
  detrás (las claves y los datos salen de la memoria), pero sigues en Utilidades, con un candado arriba. Tocar el
  candado pide la contraseña.
- Sin contraseña puedes usar: el calendario (sin las notas de los días), el Generador (generar y escribir por USB),
  «Teclado y ratón», la calculadora, el cronómetro y el temporizador, el GPS y el sol (sin los lugares), el estado
  del equipo, la linterna y los dados.
- Piden la contraseña: los lugares, las notas del calendario, las grabaciones, las claves de dos pasos, el
  historial guardado de la calculadora y guardar desde el Generador. Salir de Utilidades también. La pantalla de
  la contraseña es la de siempre (con sus intentos y esperas), con «Volver a Utilidades» y «Bloquear del todo».
- Con la bóveda cerrada, las cuentas nuevas de la calculadora solo se recuerdan mientras sigues en ella, y la
  contraseña que hubiera en el Generador queda oculta: verla, escribirla o guardarla pide la contraseña.
- En «Teclado y ratón», al cerrarse la bóveda el T-Deck suelta todo lo pulsado en el ordenador y puedes seguir.
- Bloquear a mano, encender el T-Deck o pasarse del límite de intentos lo bloquean del todo, como siempre. Todo
  sigue cifrado: con la bóveda cerrada no se guarda nada en la microSD.

### Grabar y «Teclado y ratón» sin contraseña (desde la v0.7.17)
En la pantalla de la contraseña, sin escribirla (como la cámara de un móvil bloqueado), hay dos botones y nada más:
«Grabar» y «Teclado y ratón».
- «Grabar» abre «Grabación rápida»: un botón grande para grabar y parar, el tiempo y el nivel. Al parar puedes
  escucharla justo después (solo sin salir de esa pantalla y durante 2 minutos sin tocar nada) o descartarla (borra
  solo esa). Después, oírla pide la contraseña maestra.
- Sin entrar con la contraseña se pueden hacer como mucho 10 grabaciones rápidas o 2 horas en total. Al entrar con
  la contraseña pasan solas a la lista de la Grabadora, con su nombre, fecha y duración.
- Van cifradas con la clave pública de la bóveda: el T-Deck puede cifrarlas sin saber tu contraseña, pero
  solo las abre con ella. Si alguien cambia esa clave en la microSD, el T-Deck lo nota y no graba.
- «Teclado y ratón» funciona igual que dentro de la Bóveda, con un aviso grande: lo que tecleas va al ordenador
  (no escribas ahí tu contraseña maestra). Se cierra solo a los 5 minutos sin usarlo.
- Los botones salen después de entrar una vez con la v0.7.17 (en las bóvedas de antes).

### Utilidades
Calculadora normal y científica, calendario con los festivos nacionales y notas para cada día, GPS con lugares
guardados (distancia y dirección hasta ellos), generador de contraseñas y de frases, códigos de verificación en
dos pasos (TOTP), cronómetro y temporizador, salida y puesta del sol, linterna, estado del equipo (batería y
microSD) y dados y moneda.

El generador hace también contraseñas «fáciles de recordar» (desde la v0.7.12), como
`Caballo.Puerta.Nube.Lento.Mar.27`: 5 palabras en español sin tildes ni ñ y un número de 2 cifras (más de 60
bits). Con la Bóveda en inglés (desde la v0.7.13), las palabras son inglesas, de la lista de BIP-0039, como
`Horse.Door.Cloud.Slow.Sea.27`, con los mismos bits. Solo letras, cifras y puntos, así que salen igual con teclado
español o inglés. «Guardar como contraseña nueva» la guarda con el nombre, el usuario y el enlace de la página.
«Escribir por USB» (desde la v0.7.13) escribe por USB la contraseña generada, como en las contraseñas guardadas; si
sales del Generador sin guardarla, pregunta si quieres guardarla.

### Grabadora de voz
- Graba con el micrófono del T-Deck Plus (16 kHz, mono): la tecla del micrófono (o un botón grande) empieza y
  para. Mientras graba se ve un aviso rojo con el tiempo y el nivel del sonido.
- Hasta 2 horas por grabación (unos 230 MB; desde la v0.7.17). Antes de empezar mira el espacio de la microSD: si
  no cabe entera, avisa y graba lo que quepa; si queda muy poco, no empieza.
- Usa una pareja de micrófonos cada vez y, si por una no llega sonido, cambia sola a la otra. Quita los
  graves por debajo de 80 Hz (zumbidos y golpes).
- La sensibilidad (Baja, Media o Alta) cambia de verdad la ganancia del micrófono (desde la v0.7.11).
- Zumbido de fondo (desde la v0.7.11): Configuración → Diagnóstico («Grabadora de voz» o «Probarlo todo») escucha 2 s de silencio y,
  si oye un tono fijo, lo quita de las grabaciones siguientes con un filtro estrecho (hasta 2 tonos). Si la
  tarjeta falla una vez al escribir un trozo, se repite sin perder nada.
- El sonido nunca se guarda sin cifrar: se cifra por trozos de 8 KB mientras se graba, dentro de
  `/carpeta_segura/`. En la tarjeta solo se ve un nombre al azar; el nombre de verdad, la fecha y la duración
  van en la base de datos cifrada.
- Desde la v0.7.17, las grabaciones nuevas se cifran con la clave pública de la bóveda: si el T-Deck se bloquea
  mientras graba (a mano o por tiempo), sigue grabando en «Grabación rápida», y al entrar la tienes en la lista.
- Grabando, la luz de la pantalla se apaga a los 30 s para ahorrar batería; cualquier tecla, toque o movimiento
  de la bola la enciende (esa pulsación solo enciende la luz).
- Si se sale de la pantalla o se queda sin batería mientras graba, se guarda lo grabado hasta ese momento (tras
  un corte de luz, como mucho se pierde el último segundo).
- Lista con fecha y duración. Cada grabación se escucha por el altavoz (con pausa, ±10 s y volumen), se
  renombra y se borra con borrado seguro.
- Al escuchar suena enseguida: mientras tanto, el T-Deck descifra el resto en su memoria PSRAM. Cuando acaba,
  la pausa y los saltos son instantáneos. Esa copia se pone a cero al terminar, al salir, al bloquear y al
  borrar. El volumen se ajusta al nivel de cada grabación (una grabada bajita suena más fuerte).
- Las de más de 2 minutos se escuchan leyendo la microSD: el T-Deck lee por adelantado trozos grandes (hasta
  32 s) y no empieza a sonar hasta tener unos segundos, para que no haya tirones.
- Desde la web de Transferir se escuchan en el móvil y se bajan como `.wav`.

### Configuración
- Wi-Fi apagado por defecto: solo se conecta a las redes que autorices tú.
- Hora del GPS, de internet (NTP) o puesta a mano, con la zona horaria que elijas.
- El tiempo (de Open-Meteo), enviando la ubicación redondeada a unos 10 km.
- Accesibilidad: Mayús, Alt y Sym se quedan puestas sin mantenerlas pulsadas, pulsación larga para la ñ y las
  tildes, teclado en pantalla y letra grande.
- Idioma: español o inglés.
- Teclado USB: distribución, velocidad, ritmo natural y texto de prueba (ver «Escribir por USB»).

### Transferir por la web
- El T-Deck crea su propia red Wi-Fi (con nombre y clave nuevos cada vez, y un código QR para conectar el móvil).
  La clave son 5 palabras y un número (como Caballo.Puerta.Nube.Lento.Mar.27), fácil de teclear.
- La red, la clave y la dirección salen en letra grande. Con el cable USB puesto, unos botones las escriben por ti
  en el ordenador (y también la contraseña web), como un teclado.
- Para entrar en la página, a elegir en Configuración → Transferir: con la contraseña web (o su código QR) o
  aprobando en el T-Deck (el navegador enseña un número y el T-Deck el mismo: entras si dices «Sí» en el T-Deck).
- Desde el navegador del móvil puedes ver y editar las notas y las contraseñas, subir y bajar archivos de texto,
  escuchar y bajar las grabaciones de voz (`.wav`) e importar el CSV de contraseñas de Google.
- Con http o con https (con un certificado creado en el propio T-Deck), a elegir.
- Se apaga sola: la sesión caduca a los 5 minutos sin uso y la red, a los 10 (30 como máximo).
- Transferir → «Archivos guardados»: los archivos de texto se leen en el T-Deck y se pueden escribir por USB en el
  ordenador. Pon antes el cursor en un editor de texto vacío (Bloc de notas, Mousepad), nunca en una terminal ni en
  VS Code: cada salto de línea se escribe con Intro y cada tabulador con Tab. Antes dice cuánto tardará y cualquier
  tecla lo para. Si un carácter no sale con la distribución elegida en Configuración → Teclado USB, dice cuál y dónde,
  y puedes escribir el resto sin él o cambiarlo por otro parecido que sí salga («Escribir con parecidos»).

### Diagnóstico
- Configuración → Diagnóstico → «Probarlo todo» hace más de 200 pruebas automáticas con datos falsos (cifrado,
  base de datos, pantallas, web, grabadora con audio falso, teclado USB con un ordenador de mentira…) y deja un
  informe de texto en la microSD. Las pruebas del teclado USB nunca escriben nada en tu ordenador.
- Cada prueba tiene su código (por ejemplo, `P-CIF-03`): sale en el informe y, en la pantalla, junto a las que
  fallan.
- Los informes se guardan en una carpeta para cada versión, con la versión también en el nombre del archivo
  (por ejemplo, `/boveda_diagnostico/v0.7.13/probarlo_todo_v0.7.13_001.txt`). Nunca se borra ninguno: los borras
  tú cuando quieras.
- Al arrancar dice por qué se reinició la última vez, también si lo pidió un ordenador por el USB de fábrica del
  chip.

## Qué necesitas
- Un LilyGO T-Deck Plus. Solo se ha probado en ese modelo.
- Una microSD en FAT32.
- M5Launcher instalado en el T-Deck.

## Cómo instalarlo con M5Launcher
1. Si aún no tienes M5Launcher en el T-Deck, instálalo con el instalador web que enlaza su página:
   https://github.com/bmorcelli/Launcher
2. Descarga el último `boveda-vX.Y.Z.bin` de la sección **Releases** de este repositorio.
3. Copia ese `.bin` a la microSD.
4. Pon la microSD en el T-Deck y enciéndelo. En M5Launcher, abre la microSD («SD»), elige el `.bin` e
   instálalo. (También se puede subir el `.bin` con la WebUI de M5Launcher.)
5. La primera vez, Bóveda pregunta el idioma y el teclado de tu ordenador, y después abre un asistente:
   - Elige la contraseña maestra: 12 caracteres como mínimo; mejor 4 o 5 palabras al azar.
   - **Apunta en papel el código de recuperación.** Sale una sola vez.
   - Elige las preguntas de seguridad.

Deja la microSD puesta: ahí están tus datos, cifrados. Para actualizar Bóveda, instala el `.bin` nuevo igual;
tus datos siguen en la microSD.

**Antes de actualizar, haz una copia de tu bóveda**, sobre todo de la v0.7.11 a la v0.7.12 y de la v0.7.16 a la
v0.7.17: la más nueva guarda los datos con un formato nuevo, y en cuanto abra la bóveda la anterior ya no podrá
abrirla. Para hacer la copia:
1. Con la versión de antes todavía instalada, apaga el T-Deck y saca la microSD.
2. En el ordenador, copia la carpeta `carpeta_segura` (está en la raíz de la microSD) entera a una carpeta del
   ordenador. Va cifrada: sin tu contraseña maestra no se puede leer.
3. Vuelve a poner la microSD e instala la versión nueva.

Para volver a la versión de antes: instálala desde M5Launcher y, en la microSD, cambia la carpeta
`carpeta_segura` por tu copia (borra la que hay y pon la copia con el mismo nombre). Se abre con la contraseña
maestra que tenías al hacer la copia, y se pierde lo que hayas cambiado después.

Si vuelves sin la copia, no se borra nada, pero la versión anterior no puede abrir la bóveda. Desde la v0.7.17 lo
dice claramente («Bóveda de una versión más nueva», E-BOV-13). La v0.7.16 y las anteriores dicen en cambio que falta
la cabecera de claves o está dañada (E-BOV-01) y ofrecen «Empezar de cero»: **no lo pulses** (borraría toda la
bóveda); vuelve a instalar la versión nueva o pon tu copia.

Bóveda nunca formatea la tarjeta. Solo usa `/carpeta_segura/`, y `/boveda_diagnostico/` para los informes de
las pruebas (una carpeta por versión). M5Launcher y lo demás que tengas en la tarjeta no se tocan.

## Si el T-Deck se estropea: el lector para el ordenador

`lector/lector_boveda.py` abre en el ordenador (Linux o Windows) una copia de `carpeta_segura` con tu
contraseña maestra o con el código de recuperación, y exporta tus datos. Lo exportado queda sin cifrar.
Instrucciones: [lector/LEEME.md](lector/LEEME.md).

## Tu T-Deck sigue libre
Bóveda no bloquea tu T-Deck:
- **Nunca escribe eFuses.** Los eFuses son ajustes del chip que, una vez escritos, no se pueden deshacer. Bóveda
  solo los lee (por ejemplo, la MAC de fábrica, para saber si la microSD se ha puesto en otro T-Deck).
- **No activa Secure Boot ni Flash Encryption.** Las dos se quedan apagadas.
- **El `.bin` va sin cifrar.**
- **Siempre puedes borrarlo e instalar otro firmware**, con M5Launcher o con cualquier otro instalador.
- **El modo descarga con el botón BOOT funciona como siempre:** lo hace el propio chip al encender, antes de
  cualquier programa. Con la Bóveda en marcha, por USB solo es un teclado y un ratón: un ordenador conectado no
  puede reiniciarla ni ponerla en modo descarga (desde la v0.7.12; con la v0.7.11 sí podía, por su puerto serie).

El código lleva una protección: antes de cada compilación, `tools/guardia_compilacion.py` revisa el proyecto y
**detiene la compilación** si algo intenta escribir eFuses o bloquear el chip.

Lo que no hay que hacer nunca con este proyecto:
- Escribir eFuses con las herramientas de Espressif.
- Activar Secure Boot.
- Activar Flash Encryption.

Cualquiera de esas cosas puede dejar el T-Deck bloqueado para siempre, y Bóveda no las necesita.

## Aviso
- Es un proyecto personal, **sin auditoría de seguridad profesional**. Cada uno lo usa bajo su responsabilidad.
  Guarda también en otro sitio lo que no puedas perder.
- Límites conocidos: las esperas, el límite de fallos y el borrado solo frenan a quien usa el propio T-Deck.
  Quien copie la microSD a un ordenador puede probar contraseñas sin límite; ahí solo te protege una contraseña
  maestra larga. Y el contador de fallos, que se guarda en el chip, se puede leer y cambiar por USB.
- El USB de fábrica del chip (su puerto serie, que deja reiniciarlo y ponerlo en modo descarga) está encendido
  desde que enciendes el T-Deck hasta que arranca la Bóveda, y mientras está M5Launcher. En ese rato, un ordenador
  conectado podría ponerlo en modo descarga y grabarle otro firmware. Quitarlo del todo obligaría a tocar los
  eFuses, y eso no se hace nunca (el T-Deck tiene que seguir libre). Por eso: **conecta el cable USB solo cuando
  la Bóveda ya esté en marcha, y solo a ordenadores tuyos.**
- Lo que el T-Deck escribe por USB llega al ordenador como si lo tecleases tú: un programa espía del ordenador lo
  vería igual. Escribe tus contraseñas solo en ordenadores de confianza.
- El borrado seguro de las grabaciones sobrescribe el archivo con ceros antes de borrarlo, pero la microSD
  reparte las escrituras por dentro y puede quedarse con copias antiguas. Esas copias van cifradas, pero el
  borrado seguro en una microSD dificulta recuperar algo; no lo hace imposible.
- Una grabación descargada desde la web ya no va cifrada en el móvil: bórrala de allí cuando no la necesites.

## Avisar de fallos
- Si algo falla, abre una incidencia (**Issues** → **New issue** → «Fallo»). Te pedirá la versión y el informe de
  «Probarlo todo» (Configuración → Diagnóstico → «Probarlo todo»; el archivo queda en la microSD, en la carpeta
  de su versión dentro de `/boveda_diagnostico/`).
- **No pegues nunca contraseñas, notas, códigos de recuperación ni respuestas de seguridad**, tampoco en
  capturas de pantalla.
- Los fallos de seguridad no se publican: avísalos en privado, como explica [SECURITY.md](SECURITY.md).

## Licencia
Bóveda se publica con la licencia GNU GPL versión 3 (archivo [LICENSE](LICENSE)). Las librerías y las fuentes de
letra de otros autores que lleva tienen su propia licencia: mira [LICENCIAS_TERCEROS.md](LICENCIAS_TERCEROS.md).

---

Hecho por Israel Durán Domínguez, con ayuda de herramientas de IA.
