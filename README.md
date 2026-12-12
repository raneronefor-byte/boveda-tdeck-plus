> [!WARNING]
> **Versión de pruebas: úsala con datos de prueba y no como única copia de tus contraseñas.**

> [!CAUTION]
> **AVISO:** Bóveda es un proyecto personal en fase de pruebas. Se ofrece tal cual, sin ninguna garantía. Úsalo bajo tu propia responsabilidad: el autor no se hace responsable de pérdidas de datos, daños en el dispositivo ni de ningún otro problema derivado de su uso. Haz siempre copias de seguridad y no guardes todavía datos reales. Este aviso se suma a la ausencia de garantía que ya indica la licencia GPL-3.0.

# Bóveda

**Bóveda — firmware para LilyGO T-Deck Plus**

Bóveda convierte el LilyGO T-Deck Plus (ESP32-S3, con teclado, pantalla táctil, bola y GPS) en una libreta
cifrada de bolsillo: notas y contraseñas guardadas cifradas en la microSD, y unas cuantas utilidades. Funciona
sin internet, está en español y se instala con M5Launcher. También graba notas de voz, cifradas.

## Qué hace hoy

### Seguridad
- Todo se guarda cifrado (AES-256-GCM) en la microSD, dentro de la carpeta `/carpeta_segura/`.
- La contraseña maestra no se guarda en ningún sitio: la clave sale de ella con PBKDF2-HMAC-SHA256, que tarda
  2 o 3 segundos a propósito para frenar a quien pruebe contraseñas.
- Código de recuperación, para apuntarlo en papel, por si olvidas la contraseña maestra.
- Esperas cada vez más largas tras cada fallo y un límite de fallos. Pasado el límite, hace una pregunta de
  seguridad: si también se falla, la bóveda se borra.
- Código de coacción (opcional): una contraseña falsa que borra la bóveda y enseña una vacía, como si nada.
- Bloqueo automático tras unos minutos sin usarlo.
- Copias de seguridad cifradas (las 3 últimas) y guardado a prueba de cortes de batería.
- Bluetooth y LoRa, apagados. El Wi-Fi, también, salvo cuando hace falta.

### Notas y contraseñas
- Notas con título y color.
- Contraseñas por web, con varios usuarios en cada una y búsqueda. Van en dos grupos: «Mías» y «Google» (las
  importadas del archivo CSV de contraseñas de Google).
- «Sugerir contraseña»: el T-Deck crea una al azar, con el largo y los símbolos que elijas.

### Utilidades
Calculadora normal y científica, calendario con los festivos nacionales y notas para cada día, GPS con lugares
guardados (distancia y dirección hasta ellos), generador de contraseñas y de frases, códigos de verificación en
dos pasos (TOTP), cronómetro y temporizador, salida y puesta del sol, linterna, estado del equipo (batería y
microSD) y dados y moneda.

### Grabadora de voz
- Graba con el micrófono del T-Deck Plus (16 kHz, mono): la tecla del micrófono (o un botón grande) empieza y
  para. Mientras graba se ve un aviso rojo con el tiempo y el nivel del sonido.
- Hasta 2 minutos por grabación (unos 3,8 MB). Antes de empezar mira el espacio de la microSD: si no cabe
  entera, avisa y graba lo que quepa; si queda muy poco, no empieza.
- Usa una pareja de micrófonos cada vez y, si por una no llega sonido, cambia sola a la otra. Quita los
  graves por debajo de 80 Hz (zumbidos y golpes).
- La sensibilidad (Baja, Media o Alta) cambia de verdad la ganancia del micrófono (desde la v0.7.11).
- Zumbido de fondo (desde la v0.7.11): Configuración → Diagnóstico («Grabadora de voz» o «Probarlo todo») escucha 2 s de silencio y,
  si oye un tono fijo, lo quita de las grabaciones siguientes con un filtro estrecho (hasta 2 tonos). Si la
  tarjeta falla una vez al escribir un trozo, se repite sin perder nada.
- El sonido nunca se guarda sin cifrar: se cifra por trozos de 8 KB mientras se graba, dentro de
  `/carpeta_segura/`. En la tarjeta solo se ve un nombre al azar; el nombre de verdad, la fecha y la duración
  van en la base de datos cifrada.
- Si se bloquea el T-Deck, se sale de la pantalla o se queda sin batería mientras graba, se guarda lo grabado
  hasta ese momento (tras un corte de luz, como mucho se pierde el último segundo).
- Lista con fecha y duración. Cada grabación se escucha por el altavoz (con pausa, ±10 s y volumen), se
  renombra y se borra con borrado seguro.
- Al escuchar suena enseguida: mientras tanto, el T-Deck descifra el resto en su memoria PSRAM. Cuando acaba,
  la pausa y los saltos son instantáneos. Esa copia se pone a cero al terminar, al salir, al bloquear y al
  borrar. El volumen se ajusta al nivel de cada grabación (una grabada bajita suena más fuerte).
- Desde la web de Transferir se escuchan en el móvil y se bajan como `.wav`.

### Configuración
- Wi-Fi apagado por defecto: solo se conecta a las redes que autorices tú.
- Hora del GPS, de internet (NTP) o puesta a mano, con la zona horaria que elijas.
- El tiempo (de Open-Meteo), enviando la ubicación redondeada a unos 10 km.
- Accesibilidad: Mayús, Alt y Sym se quedan puestas sin mantenerlas pulsadas, pulsación larga para la ñ y las
  tildes, teclado en pantalla y letra grande.

### Transferir por la web
- El T-Deck crea su propia red Wi-Fi (con nombre y clave nuevos cada vez, y un código QR para conectar el móvil).
- Desde el navegador del móvil puedes ver y editar las notas y las contraseñas, subir y bajar archivos de texto,
  escuchar y bajar las grabaciones de voz (`.wav`) e importar el CSV de contraseñas de Google.
- Con http o con https (con un certificado creado en el propio T-Deck), a elegir.
- Se apaga sola: la sesión caduca a los 5 minutos sin uso y la red, a los 10 (30 como máximo).

### Diagnóstico
- Configuración → Diagnóstico → «Probarlo todo» hace más de 200 pruebas automáticas con datos falsos (cifrado,
  base de datos, pantallas, web, grabadora con audio falso…) y deja un informe de texto en la microSD.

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
5. La primera vez, Bóveda abre un asistente:
   - Elige la contraseña maestra: 12 caracteres como mínimo; mejor 4 o 5 palabras al azar.
   - **Apunta en papel el código de recuperación.** Sale una sola vez.
   - Elige las preguntas de seguridad.

Deja la microSD puesta: ahí están tus datos, cifrados. Para actualizar Bóveda, instala el `.bin` nuevo igual;
tus datos siguen en la microSD.

Bóveda nunca formatea la tarjeta. Solo usa `/carpeta_segura/`, y `/boveda_diagnostico/` para los informes de
las pruebas. M5Launcher y lo demás que tengas en la tarjeta no se tocan.

## Tu T-Deck sigue libre
Bóveda no bloquea tu T-Deck:
- **Nunca escribe eFuses.** Los eFuses son ajustes del chip que, una vez escritos, no se pueden deshacer. Bóveda
  solo los lee (por ejemplo, la MAC de fábrica, para saber si la microSD se ha puesto en otro T-Deck).
- **No activa Secure Boot ni Flash Encryption.** Las dos se quedan apagadas.
- **El `.bin` va sin cifrar.**
- **Siempre puedes borrarlo e instalar otro firmware**, con M5Launcher o con cualquier otro instalador.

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
- El borrado seguro de las grabaciones sobrescribe el archivo con ceros antes de borrarlo, pero la microSD
  reparte las escrituras por dentro y puede quedarse con copias antiguas. Esas copias van cifradas, pero el
  borrado seguro en una microSD dificulta recuperar algo; no lo hace imposible.
- Una grabación descargada desde la web ya no va cifrada en el móvil: bórrala de allí cuando no la necesites.

## Avisar de fallos
- Si algo falla, abre una incidencia (**Issues** → **New issue** → «Fallo»). Te pedirá la versión y el informe de
  «Probarlo todo» (Configuración → Diagnóstico → «Probarlo todo»; el archivo queda en la microSD, en
  `/boveda_diagnostico/`).
- **No pegues nunca contraseñas, notas, códigos de recuperación ni respuestas de seguridad**, tampoco en
  capturas de pantalla.
- Los fallos de seguridad no se publican: avísalos en privado, como explica [SECURITY.md](SECURITY.md).

## Licencia
Bóveda se publica con la licencia GNU GPL versión 3 (archivo [LICENSE](LICENSE)). Las librerías y las fuentes de
letra de otros autores que lleva tienen su propia licencia: mira [LICENCIAS_TERCEROS.md](LICENCIAS_TERCEROS.md).

---

Hecho por Israel Durán Domínguez, con ayuda de herramientas de IA.
