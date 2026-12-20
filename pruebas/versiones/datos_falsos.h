// datos_falsos.h — Los datos FALSOS de la prueba de versiones anteriores (pruebas/prueba_versiones.sh).
// Los usan los dos lados: generar_datos.cpp (compilado con el código de cada versión publicada, crea su bóveda)
// y prueba_versiones.cpp (con el código de ahora, la abre y comprueba que está todo). Ninguno es de nadie.
#pragma once

#define VF_CONTRASENA  "Clave-Falsa-Versiones-2026"
#define VF_COACCION    "Coaccion-Falsa-Versiones"
#define VF_PREGUNTA    "Color falso preferido"
#define VF_RESPUESTA   "azul falso"
#define VF_ITERACIONES 2000u

#define VF_NOTA1_T     "Nota falsa con ñ y tildes: áéíóú"
#define VF_NOTA1_X     "Línea 1\nLínea 2: ¿signos? ¡sí! € °"
#define VF_NOTA2_T     "Segunda nota falsa"
#define VF_NOTA2_X     ""

#define VF_MIA_WEB     "https://ejemplo-falso.es/entrar"
#define VF_MIA_NOMBRE  "Ejemplo falso"
#define VF_MIA_USU     "usuario.falso"
#define VF_MIA_CLAVE   "Falsa-Mia-123!"
#define VF_MIA_NOTA    "nota de la cuenta falsa"
#define VF_GOO_WEB     "https://otro-falso.com"
#define VF_GOO_USU     "otro@falso.invalid"
#define VF_GOO_CLAVE   "Falsa-Google-456"
#define VF_PENDIENTE   "Falsa-Pendiente-789"   // desde la versión 7 de la base de datos (V3)
#define VF_VIEJA1      "Falsa-Vieja-1"
#define VF_VIEJA2      "Falsa-Vieja-2"

#define VF_DIA         20261225u
#define VF_DIA_X       "Nota de día falsa"
#define VF_LUGAR       "Lugar falso"
#define VF_LAT         404167000
#define VF_LON         (-37038000)
#define VF_OTP_NOMBRE  "Cuenta OTP falsa"
#define VF_OTP_SEC     "JBSWY3DPEHPK3PXP"   // el secreto de ejemplo de los documentos de TOTP
#define VF_CALC_E      "2+3"
#define VF_CALC_R      "5"
#define VF_RED_SSID    "RedFalsa"
#define VF_RED_CLAVE   "clave-wifi-falsa"
#define VF_WEB_CLAVE   "Q2xhdmVGYWxzYQ=="
#define VF_WEB_CERT    "Q2VydGlmaWNhZG9GYWxzbw=="
#define VF_GEN_LARGO   24
#define VF_GEN_MIOS    "-_"

#define VF_ARCH_NOMBRE "falso.txt"
#define VF_ARCH_FID    "0123456789abcdef"
#define VF_ARCH_TXT    "Archivo falso\nCon ñ y tildes: áéíóú\n"

#define VF_GRAB_NOMBRE "Grabación falsa"
#define VF_GRAB_FID    "fedcba9876543210"
#define VF_GRAB_FID2   "00112233aabbccdd"   // la que se quedó «grabando» (corte de luz)
#define VF_GRAB_BYTES  20000u                // un poco más de 2 bloques de 8 KB
#define VF_GRAB_BYTES2 17000u                // escritos antes del «corte»
#define VF_GRAB_FECHA  1765000000u
#define VF_GRAB_NIVEL  1234
// Desde la V8 (cabecera de claves v2): las grabaciones van con la clave pública, y hay dos grabaciones rápidas
// (las de la pantalla de la contraseña, aún en rapidas/): una entera, con su nombre y fecha, y otra cortada, sin ellos.
#define VF_RAP_FID     "a1b2c3d4e5f60718"
#define VF_RAP_FID2    "0f1e2d3c4b5a6978"
#define VF_RAP_NOMBRE  "Grabación rápida falsa"
#define VF_RAP_FECHA   1766000000u
#define VF_RAP_BYTES   9000u                 // un bloque lleno y un trozo
#define VF_RAP_BYTES2  12000u                // escritos antes del «corte»

// Ajustes de la NVS (valores que no son los de por defecto)
#define VF_LIMITE      7
#define VF_BLOQUEO_S   600
#define VF_FALLOS      3

// Byte i del audio falso (cada versión lo escribe igual).
static inline unsigned char vf_audio(unsigned i) { return (unsigned char)((i * 7u + (i >> 8)) & 0xFF); }
