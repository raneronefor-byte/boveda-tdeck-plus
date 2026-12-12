# Seguridad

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
