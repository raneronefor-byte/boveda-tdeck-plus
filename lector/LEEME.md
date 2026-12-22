[English](README.md) · Español

# Lector de la Bóveda (para el ordenador)

Abre una **copia** de la carpeta `carpeta_segura` de la microSD del T-Deck con tu contraseña maestra (o con el
código de recuperación de papel) y exporta tus datos a una carpeta del ordenador. Sirve por si el T-Deck se
estropea o se pierde. No necesita el T-Deck.

Funciona en Linux (cualquier distribución, en PC o en ARM, como una Raspberry Pi) y en Windows (en PC o en ARM).

## Antes de nada

- **Usa siempre una copia.** Copia la carpeta `carpeta_segura` de la microSD al ordenador y abre la copia, nunca
  la tarjeta original. El lector solo lee: no cambia nada en la carpeta que abre.
- **Lo que exportes queda SIN CIFRAR** en el ordenador. Exporta solo lo que necesites y, cuando ya no haga falta,
  borra la carpeta exportada y vacía la papelera.
- **Las claves de dos pasos son de lo más delicado:** con ellas, cualquiera puede sacar tus códigos de
  verificación. Salen sin marcar: márcalas solo si de verdad las necesitas.
- El código de coacción no abre nada en el lector: dice «contraseña incorrecta», como cualquier otra.

## Qué hay que instalar

Hace falta **Python 3.9 o más nuevo** (en Windows ARM, **3.11 o más nuevo**), con **tkinter** (dibuja la ventana)
y la librería **cryptography**.

### Windows (PC normal o ARM)

1. Descarga Python de <https://www.python.org/downloads/windows/>:
   - en un PC normal, el «Windows installer (64-bit)»;
   - en Windows ARM (por ejemplo, en una máquina virtual de la Raspberry Pi), el «Windows installer (ARM64)».
2. Al instalarlo, marca **«Add python.exe to PATH»**. tkinter ya va incluido (si pulsas «Customize installation»,
   deja marcado «tcl/tk and IDLE»).
3. Abre «Símbolo del sistema» (o PowerShell) y escribe:
   ```
   py -m pip install cryptography
   ```

### Linux

En una terminal, según tu distribución:

| Distribución | Comando |
|---|---|
| Raspberry Pi OS, Debian, Ubuntu, Linux Mint | `sudo apt install python3 python3-tk python3-cryptography` |
| Fedora | `sudo dnf install python3 python3-tkinter python3-cryptography` |
| Arch, Manjaro | `sudo pacman -S python tk python-cryptography` |
| openSUSE | `sudo zypper install python3 python3-tk python3-cryptography` |

En Raspberry Pi OS con escritorio suelen venir ya instalados.

Si tu distribución no trae `python3-cryptography`, puedes instalarla solo para ti, en un entorno aparte:
```
python3 -m venv ~/lector-venv
~/lector-venv/bin/pip install cryptography
~/lector-venv/bin/python3 lector_boveda.py
```

## Cómo se usa

1. Apaga el T-Deck, saca la microSD y copia la carpeta `carpeta_segura` al ordenador (por ejemplo, a
   Documentos). Vuelve a poner la tarjeta en el T-Deck.
2. Abre el lector:
   - Windows: doble clic en `lector_boveda.py` (o `py lector_boveda.py` en «Símbolo del sistema»).
   - Linux: `python3 lector_boveda.py` en una terminal, dentro de la carpeta del lector.
3. Pulsa **«Elegir…»** y elige la copia de `carpeta_segura` (o la carpeta que la contiene).
4. Escribe tu **contraseña maestra** (o el **código de recuperación**, con o sin guiones) y pulsa **«Abrir»**.
   Tarda unos segundos.
5. Marca lo que quieras exportar y pulsa **«Exportar a una carpeta…»**. Elige dónde: el lector crea dentro una
   carpeta nueva, `Boveda_exportada_<fecha>`, y nunca pisa nada.
6. Cuando termines, pulsa **«Cerrar la bóveda»** (o cierra la ventana) y, cuando ya no lo necesites, **borra lo
   exportado y vacía la papelera**.

El botón de arriba a la derecha cambia el idioma (español / English).

### Con la copia de seguridad de Transferir

Desde la versión v0.7.18 del T-Deck, en la web de Transferir (pestaña **«Copia»**) se descarga toda la bóveda en un
solo archivo `.tar`, cifrada tal cual está. El lector la abre sin descomprimirla: en el paso 3, pulsa **«Copia
(.tar)…»** y elige ese archivo. Lo demás es igual. Al abrirla, el lector comprueba con su `MANIFIESTO.txt` que
llegó entera: si la descarga se cortó o algún archivo no coincide, avisa (E-LEC-23 o E-LEC-24) y abre lo que hay.

También se puede descomprimir en la raíz de la microSD (crea `carpeta_segura/`) para recuperar la bóveda en el
T-Deck.

## Qué se exporta

| Casilla | Archivo |
|---|---|
| Notas | `notas/`: un `.txt` por nota |
| Contraseñas | Un archivo por grupo, `contrasenas_mias.csv` y `contrasenas_google.csv` (las importadas del CSV de Google), con las columnas del CSV de Google (`name,url,username,password,note`): los pueden importar otros gestores de contraseñas y los navegadores. Además, `contrasenas_todas.csv`, con todas y una columna más, `grupo` («Mías» o «Google»). Van ordenadas por grupo y por nombre |
| Contraseñas antiguas y nuevas pendientes | `contrasenas_antiguas.csv` (aparte) |
| Archivos de Transferir | `archivos/`, tal cual |
| Grabaciones de voz | `grabaciones/`, en `.wav`. También las grabaciones rápidas (las de la pantalla de la contraseña) que aún no han pasado a la Grabadora |
| Notas del calendario | `calendario.txt` |
| Lugares | `lugares.txt` (latitud y longitud) |
| Claves de dos pasos | `claves_dos_pasos.txt`, con un enlace `otpauth://` por clave para pasarla a una aplicación de códigos |
| Historial de la calculadora | `calculadora.txt` |
| Redes Wi-Fi | `redes_wifi.txt` |

## Si algo sale mal

Cada mensaje lleva un código (el mismo en los dos idiomas):

| Código | Qué pasa |
|---|---|
| E-LEC-01 | En esa carpeta no está la bóveda: elige `carpeta_segura` o la que la contiene |
| E-LEC-02 | El archivo de claves y su copia están dañados |
| E-LEC-03 | La bóveda es de una versión más nueva: descarga el lector más reciente |
| E-LEC-04 | Contraseña o código de recuperación incorrectos |
| E-LEC-05 | La base de datos y todas sus copias están dañadas |
| E-LEC-06 | La base de datos es de una versión más nueva: se exporta lo que el lector conoce |
| E-LEC-07 | El archivo de claves se cambió fuera del T-Deck: comprueba que la copia es tuya |
| E-LEC-08 | Un archivo de Transferir falta o está dañado |
| E-LEC-09 | Una grabación falta o está dañada |
| E-LEC-10 | No se puede escribir en la carpeta de destino |
| E-LEC-11 | No se puede exportar dentro de la carpeta de la bóveda |
| E-LEC-12 | Falta la librería `cryptography` (ver arriba) |
| E-LEC-13 | La versión de Python es demasiado vieja |
| E-LEC-14 | Falta tkinter (ver arriba) |
| E-LEC-15 | Una grabación se cortó porque se fue la luz: se exporta lo que se guardó |
| E-LEC-16 | Un archivo principal estaba dañado: se usó su copia |
| E-LEC-17 | Ya existe una carpeta con ese nombre: prueba otra vez |
| E-LEC-18 | No se puede leer la carpeta elegida |
| E-LEC-19 | Fallo inesperado: avisa abriendo una incidencia en GitHub (sin pegar contraseñas) |
| E-LEC-20 | La clave de las grabaciones del archivo de claves está dañada: las grabaciones nuevas (desde la v0.7.17) no se exportan |
| E-LEC-21 | Una grabación rápida no terminó de guardarse (se apagó mientras grababa): se exporta lo que se guardó |
| E-LEC-22 | Ese archivo no es una copia de seguridad `.tar` que se pueda abrir |
| E-LEC-23 | La copia de seguridad está incompleta (la descarga se cortó): se abre lo que hay |
| E-LEC-24 | Algún archivo de la copia de seguridad no coincide con su `MANIFIESTO.txt`: se abre lo que hay |

## Seguridad

- Quien tenga una copia de tu microSD puede probar contraseñas en un ordenador sin límite de intentos (los
  frenos del T-Deck solo valen en el T-Deck). Lo que te protege es una contraseña maestra larga: por ejemplo,
  4 o 5 palabras al azar.
- El lector no se conecta a Internet, no guarda la contraseña y no escribe nada fuera de la carpeta que
  exportes. Python no deja borrar del todo la memoria: cierra el lector cuando acabes.
