# Security

**English** · [Español](#seguridad-español)

Bóveda stores passwords. If you find a security bug, tell me **privately**: do not open a public issue or describe
it anywhere else until it is fixed.

## How to report it

1. In this repository, open the **Security** tab and press **Report a vulnerability**. It is GitHub's private
   report: only I can see it.
2. Tell me:
   - the firmware version and fingerprint (shown in Settings → Diagnostics);
   - what is needed to exploit the bug (for example: holding the T-Deck, copying the microSD card or being near
     its Transfer Wi-Fi network);
   - the steps to reproduce it, **always with test data**.
3. **Never send** real passwords, notes, recovery codes, security answers or copies of your `/carpeta_segura/`
   folder.

It is a personal project that I work on in my free time: I cannot promise deadlines, but I read every report.
When the bug is fixed, a new version will come out and, if you want, I will credit you in its notes.

## Versions

Only the latest version published in **Releases** gets fixes. For now, all of them are test versions.

## Limits that are already known

There is no need to report these; they are explained in the README:

- The waits after each failure, the attempt limit and the self-destruction only slow down someone using the
  T-Deck itself. Someone who copies the microSD card to a computer can try passwords without limit: there, only a
  long master password protects you (PBKDF2-HMAC-SHA256, calibrated to take 2 or 3 seconds on the T-Deck).
- Bóveda does not encrypt the chip's internal memory, on purpose, so that the T-Deck stays free and can always be
  reprogrammed. That is why the failure counter, which is stored in the chip, can be read and changed over USB.
- Secure erasing on a microSD card is not complete: the card spreads writes internally and may keep old
  (encrypted) copies.
- In Transfer with http (the default), what travels between the T-Deck and the browser is only protected by the
  WPA2 key of the T-Deck's Wi-Fi network, which is new every time and only appears on its screen. With https, it
  is also encrypted with the T-Deck's own certificate.

---

# Seguridad (español)

[English](#security) · **Español**

Bóveda guarda contraseñas. Si encuentras un fallo de seguridad, avísame **en privado**: no abras una incidencia
pública ni lo cuentes en otro sitio hasta que esté arreglado.

## Cómo avisar

1. En este repositorio, entra en la pestaña **Security** y pulsa **Report a vulnerability** («informar de una
   vulnerabilidad»). Es el aviso privado de GitHub: solo lo veo yo.
2. Cuenta:
   - la versión y la huella del firmware (salen en Configuración → Diagnóstico);
   - qué hace falta para aprovechar el fallo (por ejemplo: tener el T-Deck en la mano, copiar la microSD o estar
     cerca de su red Wi-Fi de Transferir);
   - los pasos para reproducirlo, **siempre con datos de prueba**.
3. **No envíes nunca** contraseñas de verdad, notas, códigos de recuperación, respuestas de seguridad ni copias de
   tu carpeta `/carpeta_segura/`.

Es un proyecto personal que hago en mi tiempo libre: no puedo prometer plazos, pero leo todos los avisos. Cuando
el fallo esté arreglado, saldrá una versión nueva y, si quieres, te citaré en sus notas.

## Versiones

Solo se arregla la última versión publicada en **Releases**. Por ahora todas son versiones de pruebas.

## Límites que ya se conocen

Estos no hace falta avisarlos; están explicados en el README:

- Las esperas tras cada fallo, el límite de intentos y la autodestrucción solo frenan a quien usa el propio
  T-Deck. Quien copie la microSD a un ordenador puede probar contraseñas sin límite: ahí solo protege una
  contraseña maestra larga (PBKDF2-HMAC-SHA256, calibrado para tardar 2 o 3 segundos en el T-Deck).
- Bóveda no cifra la memoria interna del chip, a propósito, para que el T-Deck siga libre y se pueda reprogramar
  siempre. Por eso el contador de fallos, que se guarda en el chip, se puede leer y cambiar por USB.
- El borrado seguro en una microSD no es completo: la tarjeta reparte las escrituras por dentro y puede quedarse
  con copias antiguas (cifradas).
- En Transferir con http (lo que viene puesto), lo que viaja entre el T-Deck y el navegador solo lo protege la
  clave WPA2 de la red Wi-Fi del T-Deck, que es nueva cada vez y solo sale en su pantalla. Con https, además, va
  cifrado con el certificado del propio T-Deck.
