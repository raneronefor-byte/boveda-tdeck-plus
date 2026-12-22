// textos.cpp — GENERADO por traducciones/generar_textos.py desde traducciones/textos.txt (lo ejecuta compilar.sh):
// no lo edites. Para cambiar o añadir un texto: traducciones/textos.txt, siempre en los dos idiomas.
// Las dos tablas son constantes: van en la flash, no ocupan RAM.
#include "textos.h"

static const char *const TEXTOS_ES[TX_N + 1] = {
    "enero",   // MES_ENERO
    "febrero",   // MES_FEBRERO
    "marzo",   // MES_MARZO
    "abril",   // MES_ABRIL
    "mayo",   // MES_MAYO
    "junio",   // MES_JUNIO
    "julio",   // MES_JULIO
    "agosto",   // MES_AGOSTO
    "septiembre",   // MES_SEPTIEMBRE
    "octubre",   // MES_OCTUBRE
    "noviembre",   // MES_NOVIEMBRE
    "diciembre",   // MES_DICIEMBRE
    "ene",   // MES_CORTO_ENE
    "feb",   // MES_CORTO_FEB
    "mar",   // MES_CORTO_MAR
    "abr",   // MES_CORTO_ABR
    "may",   // MES_CORTO_MAY
    "jun",   // MES_CORTO_JUN
    "jul",   // MES_CORTO_JUL
    "ago",   // MES_CORTO_AGO
    "sep",   // MES_CORTO_SEP
    "oct",   // MES_CORTO_OCT
    "nov",   // MES_CORTO_NOV
    "dic",   // MES_CORTO_DIC
    "domingo",   // DIA_DOMINGO
    "lunes",   // DIA_LUNES
    "martes",   // DIA_MARTES
    "miércoles",   // DIA_MIERCOLES
    "jueves",   // DIA_JUEVES
    "viernes",   // DIA_VIERNES
    "sábado",   // DIA_SABADO
    "L",   // DIA_LETRA_LUNES
    "M",   // DIA_LETRA_MARTES
    "X",   // DIA_LETRA_MIERCOLES
    "J",   // DIA_LETRA_JUEVES
    "V",   // DIA_LETRA_VIERNES
    "S",   // DIA_LETRA_SABADO
    "D",   // DIA_LETRA_DOMINGO
    "E-REG-01 registro: abrir el archivo",   // REGISTRO_ABRIR_EL_ARCHIVO
    "E-REG-02 registro: escribir el archivo",   // REGISTRO_ESCRIBIR_EL_ARCHIVO
    "E-REG-03 registro: crear la carpeta",   // REGISTRO_CREAR_LA_CARPETA
    "E-REG-04 registro: leer la carpeta",   // REGISTRO_LEER_LA_CARPETA
    "RAM interna libre ",   // RAM_INTERNA_LIBRE
    " B (bloque mayor ",   // B_BLOQUE_MAYOR
    "; para DMA ",   // PARA_DMA
    ") · PSRAM libre ",   // PSRAM_LIBRE
    "%s(%lu errores anteriores ya no se recuerdan: solo se guardan los 16 últimos)\n",   // ERRORES_ANTERIORES_YA_NO_SE
    "%serror %lu: %s\n",   // ERROR
    "[OK]",   // OK
    "[Intro]",   // INTRO
    "[borrar]",   // BORRAR
    "[teclado]",   // TECLADO
    "[símbolo]",   // SIMBOLO
    "Bóveda — firmware para LilyGO T-Deck Plus · %s\n",   // BOVEDA_FIRMWARE_PARA_LILYGO_T
    "registro",   // REGISTRO
    "Firmware v%s (Fase %d) · huella %02x%02x%02x%02x\n",   // FIRMWARE_V_HUELLA
    "Encendido hace %lu h %02lu min %02lu s",   // ENCENDIDO_HACE_H_MIN_S
    " · hora local %s",   // HORA_LOCAL
    " · hora: aún desconocida (sin GPS)",   // HORA_AUN_DESCONOCIDA_SIN_GPS
    "\nEste arranque: %s\n",   // ESTE_ARRANQUE
    "Memoria: %s\n",   // MEMORIA
    "RAM interna: lo mínimo que ha quedado libre desde el arranque: %s B%s\n",   // RAM_INTERNA_LO_MINIMO_QUE_HA
    " (sin contar la prueba «Sin RAM interna…», que la llena a propósito)",   // SIN_CONTAR_LA_PRUEBA_SIN_RAM
    "LVGL (pantallas): %s B en PSRAM (%lu bloques; máximo %s B) · %s B en RAM interna (%lu bloques; máximo %s B)\n",   // LVGL_PANTALLAS_B_EN_PSRAM
    "Errores técnicos apuntados desde el arranque: %lu · reservas de memoria fallidas: %lu\n",   // ERRORES_TECNICOS_APUNTADOS_DESDE
    "reinicio por un fallo",   // REINICIO_POR_UN_FALLO
    "\nEL ARRANQUE ANTERIOR ACABÓ EN UN FALLO:\n%s\n",   // EL_ARRANQUE_ANTERIOR_ACABO_EN_UN
    "Prueba de Diagnóstico en marcha: %s\n",   // PRUEBA_DE_DIAGNOSTICO_EN_MARCHA
    "ninguna",   // NINGUNA
    "Memoria libre como mucho 1 s antes del fallo: RAM interna %s B (bloque mayor para DMA %s B) · PSRAM %s B\n",   // MEMORIA_LIBRE_COMO_MUCHO_1_S
    "Para quien revise el fallo: pruebas/decodificar_fallo.sh %02x%02x%02x%02x",   // PARA_QUIEN_REVISE_EL_FALLO
    "fallo grave (sin reinicio)",   // FALLO_GRAVE_SIN_REINICIO
    "\nQUÉ PASÓ: %s\n",   // QUE_PASO
    "  (no se apuntó ningún error técnico)\n",   // NO_SE_APUNTO_NINGUN_ERROR
    "el AES o el SHA por hardware no pudo trabajar (p. ej. sin RAM interna para el DMA)",   // EL_AES_O_EL_SHA_POR_HARDWARE_NO
    "GCM_AUTH_FAILED: la etiqueta no cuadra (otra clave o datos alterados)",   // GCM_AUTH_FAILED_LA_ETIQUETA_NO
    "MD_ALLOC_FAILED: sin RAM interna",   // MD_ALLOC_FAILED_SIN_RAM_INTERNA
    "CIPHER_ALLOC_FAILED: sin RAM interna",   // CIPHER_ALLOC_FAILED_SIN_RAM
    "ENOENT: no existe",   // ENOENT_NO_EXISTE
    "EIO: error de lectura o escritura de la tarjeta",   // EIO_ERROR_DE_LECTURA_O_ESCRITURA
    "ENOMEM: sin memoria",   // ENOMEM_SIN_MEMORIA
    "EACCES: acceso denegado",   // EACCES_ACCESO_DENEGADO
    "EBUSY: ocupado",   // EBUSY_OCUPADO
    "EEXIST: ya existe",   // EEXIST_YA_EXISTE
    "ENOTDIR: no es una carpeta",   // ENOTDIR_NO_ES_UNA_CARPETA
    "EISDIR: es una carpeta",   // EISDIR_ES_UNA_CARPETA
    "EINVAL: dato no válido",   // EINVAL_DATO_NO_VALIDO
    "ENFILE: demasiados archivos abiertos",   // ENFILE_DEMASIADOS_ARCHIVOS
    "EMFILE: demasiados archivos abiertos",   // EMFILE_DEMASIADOS_ARCHIVOS
    "ENOSPC: tarjeta llena",   // ENOSPC_TARJETA_LLENA
    "EROFS: tarjeta de solo lectura",   // EROFS_TARJETA_DE_SOLO_LECTURA
    "ENAMETOOLONG: nombre demasiado largo",   // ENAMETOOLONG_NOMBRE_DEMASIADO
    "ENOTEMPTY: la carpeta no está vacía",   // ENOTEMPTY_LA_CARPETA_NO_ESTA
    "RAM interna para DMA",   // RAM_INTERNA_PARA_DMA
    "RAM interna",   // RAM_INTERNA
    "memoria normal (malloc)",   // MEMORIA_NORMAL_MALLOC
    "memoria",   // MEMORIA_2
    "código de mbedTLS",   // CODIGO_DE_MBEDTLS
    "%s: %ld (código de mbedTLS)",   // CODIGO_DE_MBEDTLS_2
    "otro",   // OTRO
    "%s: no hubo %ld bytes de %s (caps 0x%08lX)",   // NO_HUBO_BYTES_DE_CAPS_0X
    "%s (código %ld)",   // CODIGO
    "E-MEM-01 reserva de memoria",   // RESERVA_DE_MEMORIA
    "E-CIF-01 sha256 (mbedtls_md)",   // SHA256_MBEDTLS_MD
    "E-CIF-02 hmac_sha256 (mbedtls_md_hmac)",   // HMAC_SHA256_MBEDTLS_MD_HMAC
    "E-CIF-03 hmac_alg (mbedtls_md_hmac)",   // HMAC_ALG_MBEDTLS_MD_HMAC
    "E-CIF-04 pbkdf2: mbedtls_md_setup",   // PBKDF2_MBEDTLS_MD_SETUP
    "E-CIF-05 pbkdf2: mbedtls_pkcs5_pbkdf2_hmac",   // PBKDF2_MBEDTLS_PKCS5_PBKDF2_HMAC
    "E-CIF-06 hkdf: mbedtls_md_setup",   // HKDF_MBEDTLS_MD_SETUP
    "E-CIF-07 hkdf: hmac_starts",   // HKDF_HMAC_STARTS
    "E-CIF-08 hkdf: hmac_update",   // HKDF_HMAC_UPDATE
    "E-CIF-09 hkdf: hmac_finish",   // HKDF_HMAC_FINISH
    "E-CIF-10 hkdf: mbedtls_hkdf",   // HKDF_MBEDTLS_HKDF
    "E-CIF-11 gcm_cifrar: mbedtls_gcm_setkey",   // GCM_CIFRAR_MBEDTLS_GCM_SETKEY
    "E-CIF-12 gcm_cifrar: mbedtls_gcm_crypt_and_tag",   // GCM_CIFRAR_MBEDTLS_GCM_CRYPT_AND
    "E-CIF-13 gcm_descifrar: mbedtls_gcm_setkey",   // GCM_DESCIFRAR_MBEDTLS_GCM_SETKEY
    "E-CIF-14 gcm_descifrar: mbedtls_gcm_auth_decrypt",   // GCM_DESCIFRAR_MBEDTLS_GCM_AUTH
    "E-CIF-15 x25519: mbedtls_ecp_group_load",   // X25519_MBEDTLS_ECP_GROUP_LOAD
    "E-CIF-16 x25519: mbedtls_mpi (leer o escribir)",   // X25519_MBEDTLS_MPI
    "E-CIF-17 x25519: mbedtls_ecp_mul",   // X25519_MBEDTLS_ECP_MUL
    "E-CIF-18 x25519: el secreto sale todo ceros (clave pública no válida)",   // X25519_SECRETO_CERO
    "E-TRNG-01 trng_llenar: sin iniciar",   // TRNG_LLENAR_SIN_INICIAR
    "E-TRNG-02 trng_llenar: con el Wi-Fi encendido no se usa",   // TRNG_LLENAR_CON_EL_WI_FI
    "E-TRNG-03 trng_llenar: CTR_DRBG",   // TRNG_LLENAR_CTR_DRBG
    "E-TRNG-04 trng_llenar: salida atascada (se descarta)",   // TRNG_LLENAR_SALIDA_ATASCADA_SE
    "E-TRNG-05 cripto_drbg_armar: el Wi-Fi ya estaba encendido",   // CRIPTO_DRBG_ARMAR_EL_WI_FI_YA
    "E-TRNG-06 cripto_drbg_armar: semilla",   // CRIPTO_DRBG_ARMAR_SEMILLA
    "E-SD-01 sd: abrir para leer",   // SD_ABRIR_PARA_LEER
    "E-SD-02 sd: leer",   // SD_LEER
    "E-SD-03 sd: abrir para escribir",   // SD_ABRIR_PARA_ESCRIBIR
    "E-SD-04 sd: escribir",   // SD_ESCRIBIR
    "E-SD-05 sd: vaciar al escribir (fflush)",   // SD_VACIAR_AL_ESCRIBIR_FFLUSH
    "E-SD-06 sd: sincronizar (fsync)",   // SD_SINCRONIZAR_FSYNC
    "E-SD-07 sd: cerrar",   // SD_CERRAR
    "E-SD-08 sd: crear carpeta: ya hay un archivo con ese nombre",   // SD_CREAR_CARPETA_YA_HAY_UN
    "E-SD-09 sd: crear carpeta",   // SD_CREAR_CARPETA
    "E-SD-10 sd: el .tmp releído no es igual a lo escrito",   // SD_EL_TMP_RELEIDO_NO_ES_IGUAL_A
    "E-SD-11 sd: no se pudo releer el .tmp recién escrito",   // SD_NO_SE_PUDO_RELEER_EL_TMP
    "E-SD-12 sd: el .tmp releído no pasa la comprobación (no descifra)",   // SD_EL_TMP_RELEIDO_NO_PASA_LA
    "E-SD-13 sd: guardar: a la 2.ª vez, bien (el fallo de antes fue puntual)",   // SD_GUARDAR_A_LA_2_VEZ_BIEN_EL
    "E-SD-14 sd: pasar la versión anterior a backup/ (rename)",   // SD_PASAR_LA_VERSION_ANTERIOR_A
    "E-SD-15 sd: quitar la versión anterior",   // SD_QUITAR_LA_VERSION_ANTERIOR
    "E-SD-16 sd: renombrar el .tmp (último paso)",   // SD_RENOMBRAR_EL_TMP_ULTIMO_PASO
    "E-SD-17 sd: no pasa la comprobación (1 = el archivo, 2 = su .tmp, 3-5 = copias 1-3)",   // SD_NO_PASA_LA_COMPROBACION_1_EL
    "E-SD-18 sd: abrir para borrar",   // SD_ABRIR_PARA_BORRAR
    "E-SD-19 sd: escribir ceros",   // SD_ESCRIBIR_CEROS
    "E-SD-20 sd: abrir por trozos",   // SD_ABRIR_POR_TROZOS
    "E-SD-21 sd: escribir por trozos",   // SD_ESCRIBIR_POR_TROZOS
    "E-SD-22 sd: escribir por trozos: al abrir otra vez falta lo de antes",   // SD_ESCRIBIR_POR_TROZOS_AL_ABRIR
    "E-SD-23 sd: escribir por trozos (2.ª vez)",   // SD_ESCRIBIR_POR_TROZOS_2_VEZ
    "E-SD-24 sd: escribir por trozos: a la 2.ª vez, bien (el fallo de antes fue puntual)",   // SD_ESCRIBIR_POR_TROZOS_A_LA_2
    "E-SD-25 sd: sincronizar por trozos",   // SD_SINCRONIZAR_POR_TROZOS
    "E-SD-26 sd: sincronizar por trozos (2.ª vez)",   // SD_SINCRONIZAR_POR_TROZOS_2_VEZ
    "E-SD-27 sd: sincronizar por trozos: a la 2.ª vez, bien (el fallo de antes fue puntual)",   // SD_SINCRONIZAR_POR_TROZOS_A_LA_2
    "E-SD-28 sd: ir a una posición",   // SD_IR_A_UNA_POSICION
    "E-SD-29 sd: ir a una posición para leer",   // SD_IR_A_UNA_POSICION_PARA_LEER
    "E-SD-30 sd: leer por trozos",   // SD_LEER_POR_TROZOS
    "E-SD-31 sd: recortar",   // SD_RECORTAR
    "E-SD-32 sd: cerrar por trozos",   // SD_CERRAR_POR_TROZOS
    "E-SD-33 sd: mover un archivo",   // SD_MOVER_UN_ARCHIVO
    "El programa falló (y se volvió a arrancar)",   // EL_PROGRAMA_FALLO_Y_SE_VOLVIO_A
    "Lo reinició un ordenador por USB (por el USB de fábrica del chip)",   // LO_REINICIO_UN_ORDENADOR_POR_USB
    "Encendido normal",   // ENCENDIDO_NORMAL
    "Arranque desde Launcher (normal)",   // ARRANQUE_DESDE_LAUNCHER_NORMAL
    "El programa falló y se reinició",   // EL_PROGRAMA_FALLO_Y_SE_REINICIO
    "Bloqueo: el vigilante de interrupciones reinició",   // BLOQUEO_EL_VIGILANTE_DE
    "Bloqueo: una tarea dejó de responder",   // BLOQUEO_UNA_TAREA_DEJO_DE
    "Bloqueo: un vigilante reinició el chip",   // BLOQUEO_UN_VIGILANTE_REINICIO_EL
    "Caída de tensión (¿batería baja?)",   // CAIDA_DE_TENSION_BATERIA_BAJA
    "Reinicio por el pin de reset",   // REINICIO_POR_EL_PIN_DE_RESET
    "Salida del modo de bajo consumo",   // SALIDA_DEL_MODO_DE_BAJO_CONSUMO
    "Reinicio por SDIO",   // REINICIO_POR_SDIO
    "Motivo desconocido",   // MOTIVO_DESCONOCIDO
    "punto de depuración",   // PUNTO_DE_DEPURACION
    "bloqueo con interrupciones paradas",   // BLOQUEO_CON_INTERRUPCIONES
    "una tarea dejó de responder",   // UNA_TAREA_DEJO_DE_RESPONDER
    "error interno (abort)",   // ERROR_INTERNO_ABORT
    "acceso a memoria no válido",   // ACCESO_A_MEMORIA_NO_VALIDO
    "desconocido",   // DESCONOCIDO
    "No se pudo buscar redes. (E-RED-05)",   // NO_SE_PUDO_BUSCAR_REDES
    "Ninguna red guardada está cerca.",   // NINGUNA_RED_GUARDADA_ESTA_CERCA
    "No hay redes guardadas (Configuración → Wi-Fi).",   // NO_HAY_REDES_GUARDADAS
    "La red no acepta la conexión (¿contraseña equivocada?). (E-RED-06)",   // LA_RED_NO_ACEPTA_LA_CONEXION
    "La red no responde (¿contraseña equivocada o señal débil?). (E-RED-07)",   // LA_RED_NO_RESPONDE_CONTRASENA
    "Coordenadas imposibles para el tiempo. (E-RED-08)",   // COORDENADAS_IMPOSIBLES_PARA_EL
    "E-RED-01 tiempo: respuesta (PSRAM)",   // TIEMPO_RESPUESTA_PSRAM
    "Sin memoria para la respuesta del tiempo. (E-RED-09)",   // SIN_MEMORIA_PARA_LA_RESPUESTA
    "E-RED-02 tiempo: conectar por HTTPS con Open-Meteo",   // TIEMPO_CONECTAR_POR_HTTPS_CON
    "No se pudo abrir la conexión segura con Open-Meteo. (E-RED-10)",   // NO_SE_PUDO_ABRIR_LA_CONEXION
    "Open-Meteo respondió algo que no se entiende. (E-RED-11)",   // OPEN_METEO_RESPONDIO_ALGO_QUE_NO
    "Open-Meteo no dio el tiempo (error del servidor). (E-RED-12)",   // OPEN_METEO_NO_DIO_EL_TIEMPO
    "La respuesta del tiempo llegó cortada. (E-RED-13)",   // LA_RESPUESTA_DEL_TIEMPO_LLEGO
    "No se pudo encender el Wi-Fi. (E-RED-14)",   // NO_SE_PUDO_ENCENDER_EL_WI_FI
    "Cancelado.",   // CANCELADO
    "E-RED-03 Wi-Fi: peticion y resultado (PSRAM)",   // WI_FI_PETICION_Y_RESULTADO_PSRAM
    "E-RED-04 Wi-Fi: pila de su tarea (RAM interna)",   // WI_FI_PILA_DE_SU_TAREA_RAM
    "no hay RAM interna para la tarea del audio",   // NO_HAY_RAM_INTERNA_PARA_LA_TAREA
    "no hay PSRAM para el audio",   // NO_HAY_PSRAM_PARA_EL_AUDIO
    "no hay PSRAM para el micrófono",   // NO_HAY_PSRAM_PARA_EL_MICROFONO
    "el micrófono (ES7210) no acepta la configuración",   // EL_MICROFONO_ES7210_NO_ACEPTA_LA
    "no se pudo preparar el I2S del micrófono (E-AUD-01)",   // NO_SE_PUDO_PREPARAR_EL_I2S_DEL
    "no se pudieron poner los pines del micrófono (E-AUD-02)",   // NO_SE_PUDIERON_PONER_LOS_PINES
    "el audio ya está en marcha",   // EL_AUDIO_YA_ESTA_EN_MARCHA
    "el micrófono (ES7210) no responde (E-AUD-03)",   // EL_MICROFONO_ES7210_NO_RESPONDE
    "no se pudo preparar el altavoz (E-AUD-04)",   // NO_SE_PUDO_PREPARAR_EL_ALTAVOZ
    "no se pudieron poner los pines del altavoz (E-AUD-05)",   // NO_SE_PUDIERON_PONER_LOS_PINES_2
    "Sym",   // SYM
    "Alt",   // ALT
    "Micrófono",   // MICROFONO
    "Mayús izq.",   // MAYUS_IZQ
    "Mayús der.",   // MAYUS_DER
    "Intro",   // INTRO_2
    "Retroceso",   // RETROCESO
    "Espacio",   // ESPACIO
    "Grabación %s %u:%02u",   // GRABACION
    "Grabación %u",   // GRABACION_2
    "Baja",   // BAJA
    "Media",   // MEDIA
    "Alta",   // ALTA
    "los 4",   // LOS_4
    "(sin título)",   // SIN_TITULO
    "N",   // RUMBO_N
    "NE",   // RUMBO_NE
    "E",   // RUMBO_E
    "SE",   // RUMBO_SE
    "S",   // RUMBO_S
    "SO",   // RUMBO_SO
    "O",   // RUMBO_O
    "NO",   // RUMBO_NO
    "falta un número",   // FALTA_UN_NUMERO
    "la tangente de 90° no existe",   // LA_TANGENTE_DE_90_NO_EXISTE
    "raíz de un número negativo",   // RAIZ_DE_UN_NUMERO_NEGATIVO
    "el arcoseno y el arcocoseno van de -1 a 1",   // EL_ARCOSENO_Y_EL_ARCOCOSENO_VAN
    "el logaritmo solo existe para números mayores que 0",   // EL_LOGARITMO_SOLO_EXISTE_PARA
    "función desconocida",   // FUNCION_DESCONOCIDA
    "demasiados paréntesis",   // DEMASIADOS_PARENTESIS
    "falta cerrar un paréntesis",   // FALTA_CERRAR_UN_PARENTESIS
    "nombre desconocido",   // NOMBRE_DESCONOCIDO
    "tras una función va un paréntesis: sin(30)",   // TRAS_UNA_FUNCION_VA_UN
    "la expresión está incompleta",   // LA_EXPRESION_ESTA_INCOMPLETA
    "hay un signo que no se entiende",   // HAY_UN_SIGNO_QUE_NO_SE_ENTIENDE
    "el factorial es para enteros de 0 a 170",   // EL_FACTORIAL_ES_PARA_ENTEROS_DE
    "división por cero",   // DIVISION_POR_CERO
    "potencia de un negativo con exponente no entero",   // POTENCIA_DE_UN_NEGATIVO_CON
    "escribe una operación",   // ESCRIBE_UNA_OPERACION
    "sobra un paréntesis",   // SOBRA_UN_PARENTESIS
    "falta un signo entre dos números o partes",   // FALTA_UN_SIGNO_ENTRE_DOS_NUMEROS
    "el resultado es demasiado grande",   // EL_RESULTADO_ES_DEMASIADO_GRANDE
    "Año Nuevo",   // ANO_NUEVO
    "Epifanía del Señor",   // EPIFANIA_DEL_SENOR
    "Fiesta del Trabajo",   // FIESTA_DEL_TRABAJO
    "Asunción de la Virgen",   // ASUNCION_DE_LA_VIRGEN
    "Fiesta Nacional de España",   // FIESTA_NACIONAL_DE_ESPANA
    "Todos los Santos",   // TODOS_LOS_SANTOS
    "Día de la Constitución",   // DIA_DE_LA_CONSTITUCION
    "Inmaculada Concepción",   // INMACULADA_CONCEPCION
    "Navidad",   // NAVIDAD
    "Viernes Santo",   // VIERNES_SANTO
    "débil",   // DEBIL
    "aceptable",   // ACEPTABLE
    "fuerte",   // FUERTE
    "muy fuerte",   // MUY_FUERTE
    "Escribe en «Los míos» los símbolos que quieres (p. ej. -_.!). Letras, números y espacios no valen.",   // ESCRIBE_EN_LOS_MIOS_LOS_SIMBOLOS
    "Despejado",   // DESPEJADO
    "Casi despejado",   // CASI_DESPEJADO
    "Algunas nubes",   // ALGUNAS_NUBES
    "Nublado",   // NUBLADO
    "Niebla",   // NIEBLA
    "Llovizna",   // LLOVIZNA
    "Lluvia",   // LLUVIA
    "Nieve",   // NIEVE
    "Chubascos",   // CHUBASCOS
    "Chubascos de nieve",   // CHUBASCOS_DE_NIEVE
    "Tormenta",   // TORMENTA
    "Tiempo variable",   // TIEMPO_VARIABLE
    "bien",   // BIEN
    "respuesta cortada",   // RESPUESTA_CORTADA
    "respuesta cortada (E-RED-18)",   // RESPUESTA_CORTADA_NTP
    "no es una respuesta de servidor (E-RED-19)",   // NO_ES_UNA_RESPUESTA_DE_SERVIDOR
    "no responde a nuestra pregunta (descartada) (E-RED-20)",   // NO_RESPONDE_A_NUESTRA_PREGUNTA
    "el servidor pide que no le pregunten (E-RED-21)",   // EL_SERVIDOR_PIDE_QUE_NO_LE
    "el servidor no sabe la hora (E-RED-22)",   // EL_SERVIDOR_NO_SABE_LA_HORA
    "da una fecha imposible (E-RED-23)",   // DA_UNA_FECHA_IMPOSIBLE
    "no contesta (E-RED-24)",   // NO_CONTESTA
    "no se encuentra el servidor (DNS) (E-RED-25)",   // NO_SE_ENCUENTRA_EL_SERVIDOR_DNS
    "Falta el nombre de la red.",   // FALTA_EL_NOMBRE_DE_LA_RED
    "El nombre de la red es demasiado largo (32 letras sin tilde como mucho).",   // EL_NOMBRE_DE_LA_RED_ES_DEMASIADO
    "La contraseña del Wi-Fi tiene al menos 8 caracteres (o déjala vacía si la red es abierta).",   // LA_CONTRASENA_DEL_WI_FI_TIENE_AL
    "La contraseña del Wi-Fi tiene como mucho 63 caracteres.",   // LA_CONTRASENA_DEL_WI_FI_TIENE
    "La contraseña del Wi-Fi no puede llevar ñ ni tildes.",   // LA_CONTRASENA_DEL_WI_FI_NO_PUEDE
    "excelente",   // EXCELENTE
    "buena",   // BUENA
    "regular",   // REGULAR
    "el GPS",   // EL_GPS
    "a mano",   // A_MANO
    "nadie todavía",   // NADIE_TODAVIA
    "Península, Baleares, Ceuta y Melilla",   // PENINSULA_BALEARES_CEUTA_Y
    "Canarias (y Portugal, Reino Unido)",   // CANARIAS_Y_PORTUGAL_REINO_UNIDO
    "Europa del este (Grecia, Finlandia)",   // EUROPA_DEL_ESTE_GRECIA_FINLANDIA
    "UTC (sin cambio de hora)",   // UTC_SIN_CAMBIO_DE_HORA
    "México (centro)",   // MEXICO_CENTRO
    "Colombia, Perú y Ecuador",   // COLOMBIA_PERU_Y_ECUADOR
    "Venezuela y Bolivia",   // VENEZUELA_Y_BOLIVIA
    "Argentina y Uruguay",   // ARGENTINA_Y_URUGUAY
    "Nueva York (EE. UU., este)",   // NUEVA_YORK_EE_UU_ESTE
    "Los Ángeles (EE. UU., oeste)",   // LOS_ANGELES_EE_UU_OESTE
    "E-WEB-01 Transferir: crear el certificado",   // TRANSFERIR_CREAR_EL_CERTIFICADO
    "E-WEB-02 Transferir: leer el certificado",   // TRANSFERIR_LEER_EL_CERTIFICADO
    "{\"error\":\"Transferir se está apagando.\"}",   // ERROR_TRANSFERIR_SE_ESTA
    "{\"error\":\"Es demasiado grande.\"}",   // ERROR_ES_DEMASIADO_GRANDE
    "{\"error\":\"El T-Deck está ocupado: vuelve a intentarlo.\"}",   // ERROR_EL_T_DECK_ESTA_OCUPADO
    "E-WEB-03 Transferir: cuerpo de la petición",   // TRANSFERIR_CUERPO_DE_LA_PETICION
    "{\"error\":\"No hay memoria en el T-Deck. (E-WEB-08)\"}",   // ERROR_NO_HAY_MEMORIA_EN_EL_T
    "{\"error\":\"El T-Deck no contesta. (E-WEB-09)\"}",   // ERROR_EL_T_DECK_NO_CONTESTA
    "{\"error\":\"Dirección demasiado larga.\"}",   // ERROR_DIRECCION_DEMASIADO_LARGA
    "{\"error\":\"No existe.\"}",   // ERROR_NO_EXISTE
    "No se pudo preparar el generador aleatorio. (E-TRNG-13)",   // NO_SE_PUDO_PREPARAR_EL_GENERADOR
    "No se pudo crear la red Wi-Fi. (E-WEB-10)",   // NO_SE_PUDO_CREAR_LA_RED_WI_FI
    "No se pudo encender el servidor HTTPS. (E-WEB-11)",   // NO_SE_PUDO_ENCENDER_EL_SERVIDOR
    "No se pudo encender el servidor web. (E-WEB-12)",   // NO_SE_PUDO_ENCENDER_EL_SERVIDOR_2
    "E-WEB-04 Transferir: configuración (PSRAM)",   // TRANSFERIR_CONFIGURACION_PSRAM
    "E-WEB-05 Transferir: pila de su tarea (RAM interna)",   // TRANSFERIR_PILA_DE_SU_TAREA_RAM
    "Esa nota ya no existe.",   // ESA_NOTA_YA_NO_EXISTE
    "Los datos llegaron mal: vuelve a intentarlo. (E-WEB-13)",   // LOS_DATOS_LLEGARON_MAL_VUELVE_A
    "No hay memoria para guardar. (E-BD-01)",   // NO_HAY_MEMORIA_PARA_GUARDAR
    "La nota está vacía: escribe algo (o bórrala).",   // LA_NOTA_ESTA_VACIA_ESCRIBE_ALGO
    "El título es demasiado largo (80 letras como mucho).",   // EL_TITULO_ES_DEMASIADO_LARGO_80
    "El texto es demasiado largo (4000 letras como mucho).",   // EL_TEXTO_ES_DEMASIADO_LARGO_4000
    "No caben más notas.",   // NO_CABEN_MAS_NOTAS
    "Esa contraseña ya no existe.",   // ESA_CONTRASENA_YA_NO_EXISTE
    "Escribe la web (o un nombre, p. ej. «Banco»).",   // ESCRIBE_LA_WEB_O_UN_NOMBRE_P_EJ
    "Escribe el usuario o la contraseña.",   // ESCRIBE_EL_USUARIO_O_LA
    "La web es demasiado larga (200 letras como mucho).",   // LA_WEB_ES_DEMASIADO_LARGA_200
    "El nombre es demasiado largo (60 letras como mucho).",   // EL_NOMBRE_ES_DEMASIADO_LARGO_60
    "El usuario es demasiado largo (120 letras como mucho).",   // EL_USUARIO_ES_DEMASIADO_LARGO
    "La contraseña es demasiado larga (120 letras como mucho).",   // LA_CONTRASENA_ES_DEMASIADO_LARGA
    "La nota es demasiado larga (500 letras como mucho).",   // LA_NOTA_ES_DEMASIADO_LARGA_500
    "Ya hay una contraseña de ese usuario en esa web: búscala en «Mías» o en «Google».",   // YA_HAY_UNA_CONTRASENA_DE_ESE
    "No caben más contraseñas.",   // NO_CABEN_MAS_CONTRASENAS
    "No se pudo generar: el generador aleatorio no responde. Vuelve a intentarlo. (E-TRNG-08)",   // NO_SE_PUDO_GENERAR_EL_GENERADOR
    "Ese archivo ya no existe.",   // ESE_ARCHIVO_YA_NO_EXISTE
    "El archivo está vacío.",   // EL_ARCHIVO_ESTA_VACIO
    "El archivo es demasiado grande (512 KB como mucho).",   // EL_ARCHIVO_ES_DEMASIADO_GRANDE
    "No hay memoria para importarlo: no se ha cambiado nada. (E-WEB-14)",   // NO_HAY_MEMORIA_PARA_IMPORTARLO
    "El archivo está cortado (unas comillas sin cerrar): no se ha importado nada.",   // EL_ARCHIVO_ESTA_CORTADO_UNAS
    "No parece el archivo de contraseñas de Google: falta la primera línea name,url,username,password.",   // NO_PARECE_EL_ARCHIVO_DE
    "No existe.",   // NO_EXISTE
    "Falta el nombre del archivo.",   // FALTA_EL_NOMBRE_DEL_ARCHIVO
    "El nombre del archivo no vale (80 letras como mucho).",   // EL_NOMBRE_DEL_ARCHIVO_NO_VALE_80
    "El nombre del archivo no vale (80 letras como mucho, sin / ni \\).",   // EL_NOMBRE_DEL_ARCHIVO_NO_VALE_80_2
    "Solo se pueden subir archivos de texto: .txt, .md o .csv.",   // SOLO_SE_PUEDEN_SUBIR_ARCHIVOS_DE
    "El archivo pasa de 64 KB.",   // EL_ARCHIVO_PASA_DE_64_KB
    "No es un archivo de texto en UTF-8 (guárdalo como UTF-8 y vuelve a subirlo).",   // NO_ES_UN_ARCHIVO_DE_TEXTO_EN_UTF
    "%s (fallos: %u de %u).",   // FALLOS_DE
    "El código QR no vale (ya se usó o es de otra vez): escanea el nuevo o escribe la contraseña web",   // EL_CODIGO_QR_NO_VALE_YA_SE_USO_O
    "Contraseña web incorrecta",   // CONTRASENA_WEB_INCORRECTA
    "Espera %u s para volver a intentarlo.",   // ESPERA_S_PARA_VOLVER_A
    "Espera %u min para volver a intentarlo.",   // ESPERA_MIN_PARA_VOLVER_A
    "Prueba de la Bóveda: ñ Ñ á é í ó ú ü ç ¿? ¡! @ # € | \\ [ ] { } < > º ª · 0123456789",   // TEXTO_PRUEBA_USB_ES
    "Prueba de la Boveda: abc ABC 0123456789 !@#$%^&*()-_=+[]{};:'\",.<>/?\\|`~",   // TEXTO_PRUEBA_USB_US
    "LVGL: %s B en PSRAM (%u bloques) · %s B en RAM interna (%u bloques)",   // LVGL_B_EN_PSRAM_BLOQUES_B_EN_RAM
    "libre %s B · bloque para DMA %s B · lo menos desde el arranque %s B%s",   // LIBRE_B_BLOQUE_PARA_DMA_B_LO
    " (sin contar la prueba que la llena)",   // SIN_CONTAR_LA_PRUEBA_QUE_LA
    " (hacen falta 48 KB, 16 KB y 16 KB)",   // HACEN_FALTA_48_KB_16_KB_Y_16_KB
    "no se pudo llenar la RAM interna (quedó un bloque de %u B): repítela",   // NO_SE_PUDO_LLENAR_LA_RAM_INTERNA
    "¡el AES cifró sin RAM interna para el DMA!: la causa del fallo de la v0.4.2 sería otra",   // EL_AES_CIFRO_SIN_RAM_INTERNA
    "el AES falló, pero sin apuntar ninguna reserva de memoria fallida",   // EL_AES_FALLO_PERO_SIN_APUNTAR
    "al soltar la RAM interna, el AES no volvió a funcionar",   // AL_SOLTAR_LA_RAM_INTERNA_EL_AES
    "no se devolvió toda la RAM interna (faltan %u B)",   // NO_SE_DEVOLVIO_TODA_LA_RAM
    "sin RAM interna: falla y avisa (%ld B de DMA sin sitio; mbedTLS -0x%04lX); al soltarla: bien",   // SIN_RAM_INTERNA_FALLA_Y_AVISA_B
    "sin RAM interna: falla y avisa (%ld B de DMA sin sitio); al soltarla: bien",   // SIN_RAM_INTERNA_FALLA_Y_AVISA_B_2
    "La pantalla (LVGL) usa la PSRAM, no la RAM interna",   // LA_PANTALLA_LVGL_USA_LA_PSRAM_NO
    "Queda RAM interna libre para el cifrado",   // QUEDA_RAM_INTERNA_LIBRE_PARA_EL
    "Sin RAM interna el AES falla y avisa; con RAM, vuelve",   // SIN_RAM_INTERNA_EL_AES_FALLA_Y
    "la tarea de fondo sigue ocupada tras 10 s",   // LA_TAREA_DE_FONDO_SIGUE_OCUPADA
    "no hay microSD: hace falta para probarlo",   // NO_HAY_MICROSD_HACE_FALTA_PARA
    "la pantalla va en modo SPI %u (se esperaba el 3, reloj en reposo en alto)",   // LA_PANTALLA_VA_EN_MODO_SPI_SE
    "sin memoria para leer un sector (512 B en la PSRAM)",   // SIN_MEMORIA_PARA_LEER_UN_SECTOR
    "no se pudo leer la microSD (sector 0)",   // NO_SE_PUDO_LEER_LA_MICROSD
    "tras leer la microSD el reloj está en alto (se esperaba en bajo: modo 0)",   // TRAS_LEER_LA_MICROSD_EL_RELOJ
    "el reloj ya sube sin preparar el bus: la causa no es la que creíamos (avisa abriendo una incidencia en GitHub y adjunta este archivo)",   // EL_RELOJ_YA_SUBE_SIN_PREPARAR_EL
    "con el bus preparado el reloj sigue en bajo: la pantalla perdería el primer envío",   // CON_EL_BUS_PREPARADO_EL_RELOJ
    "Tras la microSD, reloj en bajo; sin preparar seguiría en bajo al elegir la pantalla (la causa); preparado, en alto",   // TRAS_LA_MICROSD_RELOJ_EN_BAJO
    "no se dibujó nada tras usar la microSD",   // NO_SE_DIBUJO_NADA_TRAS_USAR_LA
    "tras la microSD el bus se preparó %lu veces (debía ser 1)",   // TRAS_LA_MICROSD_EL_BUS_SE
    "el bus se preparó tarde: tras %lu envíos a la pantalla",   // EL_BUS_SE_PREPARO_TARDE_TRAS
    "la segunda vez no se dibujó nada",   // LA_SEGUNDA_VEZ_NO_SE_DIBUJO_NADA
    "sin usar la microSD se volvió a preparar el bus (no hacía falta)",   // SIN_USAR_LA_MICROSD_SE_VOLVIO_A
    "Tras la microSD, bus preparado antes del primero de %lu envíos; sin la microSD entre medias, %lu envíos sin preparar",   // TRAS_LA_MICROSD_BUS_PREPARADO
    "Bus: el reloj queda listo para la pantalla tras la microSD",   // BUS_EL_RELOJ_QUEDA_LISTO_PARA_LA
    "Bus: el primer dibujo tras la microSD lo prepara antes",   // BUS_EL_PRIMER_DIBUJO_TRAS_LA
    "letra de 12",   // LETRA_DE_12
    "letra de 14",   // LETRA_DE_14
    "letra de 18",   // LETRA_DE_18
    "letra de 22",   // LETRA_DE_22
    "iconos de 26",   // ICONOS_DE_26
    "iconos de 40",   // ICONOS_DE_40
    "reloj de 56",   // RELOJ_DE_56
    "una fuente de LVGL (solo ASCII)",   // UNA_FUENTE_DE_LVGL_SOLO_ASCII
    "el icono U+%04X",   // EL_ICONO_U
    "%s %s no está en la %s: saldría un rectángulo",   // NO_ESTA_EN_LA_SALDRIA_UN
    "la prueba no sabe ver una letra que falta (la alfa griega sale como si estuviera)",   // LA_PRUEBA_NO_SABE_VER_UNA_LETRA
    "la prueba no ve ni la «A»",   // LA_PRUEBA_NO_VE_NI_LA_A
    "la letra",   // LA_LETRA
    "el símbolo",   // EL_SIMBOLO
    "ASCII y %u símbolos de los textos (− × ÷ √ π ² ° € ñ…) en las 4 letras (12, 14, 18 y 22)",   // ASCII_Y_SIMBOLOS_DE_LOS_TEXTOS_N
    "lo que escribe el teclado,",   // LO_QUE_ESCRIBE_EL_TECLADO
    "el teclado solo compone %u letras (deberían ser ñ, tildes, ü, ¿ y ¡)",   // EL_TECLADO_SOLO_COMPONE_LETRAS
    "%u letras compuestas (ñ Ñ á é í ó ú ü ¿ ¡…) y todo el ASCII, en las 4 letras",   // LETRAS_COMPUESTAS_N_N_A_E_I_O_U
    "%s en «%s» (%s)",   // EN
    "una letra que no es de los textos del programa (¿de un dato tuyo? no se apunta cuál) en «%s»",   // UNA_LETRA_QUE_NO_ES_DE_LOS
    "capa de encima (avisos, teclado en pantalla, Mayús…)",   // CAPA_DE_ENCIMA_AVISOS_TECLADO_EN
    "solo hay %u pantallas creadas (faltan)",   // SOLO_HAY_PANTALLAS_CREADAS
    "%lu letras sin dibujo; la primera: %s",   // LETRAS_SIN_DIBUJO_LA_PRIMERA
    "%u pantallas: %lu objetos y %lu letras, todas con su dibujo",   // PANTALLAS_OBJETOS_Y_LETRAS_TODAS
    "Letras: los textos del programa",   // LETRAS_LOS_TEXTOS_DEL_PROGRAMA
    "Letras: lo que escribe el teclado",   // LETRAS_LO_QUE_ESCRIBE_EL_TECLADO
    "Letras: todas las pantallas, una a una",   // LETRAS_TODAS_LAS_PANTALLAS_UNA_A
    "el Wi-Fi lleva más de 1 min trabajando",   // EL_WI_FI_LLEVA_MAS_DE_1_MIN
    "sin usarlo sigue encendido (modo %d, radio %d, aviso %d)",   // SIN_USARLO_SIGUE_ENCENDIDO_MODO
    "radio apagada",   // RADIO_APAGADA
    "el Wi-Fi está trabajando: repite la prueba en unos segundos",   // EL_WI_FI_ESTA_TRABAJANDO_REPITE
    "con el Wi-Fi encendido, la pantalla obtuvo números aleatorios (no debe)",   // CON_EL_WI_FI_ENCENDIDO_LA
    "con el Wi-Fi apagado, el generador no vuelve a funcionar",   // CON_EL_WI_FI_APAGADO_EL
    "se niega con el Wi-Fi y vuelve al apagarlo (el aviso de error es a propósito)",   // SE_NIEGA_CON_EL_WI_FI_Y_VUELVE
    "no se leen los certificados raíz (mbedTLS -0x%04X)",   // NO_SE_LEEN_LOS_CERTIFICADOS_RAIZ
    "no se lee la cadena de prueba (mbedTLS -0x%04X)",   // NO_SE_LEE_LA_CADENA_DE_PRUEBA
    "la cadena buena no se valida (mbedTLS -0x%04X, motivos 0x%lX)",   // LA_CADENA_BUENA_NO_SE_VALIDA
    "con otro nombre no falla como debe (mbedTLS -0x%04X, motivos 0x%lX)",   // CON_OTRO_NOMBRE_NO_FALLA_COMO
    "sin los intermedios no falla como debe (mbedTLS -0x%04X, motivos 0x%lX)",   // SIN_LOS_INTERMEDIOS_NO_FALLA
    "sin memoria (%u B, PSRAM)",   // SIN_MEMORIA_B_PSRAM
    "con la firma cambiada no falla como debe (mbedTLS -0x%04X, motivos 0x%lX)",   // CON_LA_FIRMA_CAMBIADA_NO_FALLA
    "4 de 4: buena, otro nombre, sin intermedios y firma cambiada",   // N_4_DE_4_BUENA_OTRO_NOMBRE_SIN
    "no se guarda la configuración de seguridad",   // NO_SE_GUARDA_LA_CONFIGURACION_DE
    "la configuración de seguridad no se lee igual de la NVS",   // LA_CONFIGURACION_DE_SEGURIDAD_NO
    "la configuración de seguridad no se aplica",   // LA_CONFIGURACION_DE_SEGURIDAD_NO_2
    "acepta un límite de 0 fallos",   // ACEPTA_UN_LIMITE_DE_0_FALLOS
    "no se deja como estaba la configuración de seguridad",   // NO_SE_DEJA_COMO_ESTABA_LA
    "no se guardan la zona o el origen de la hora",   // NO_SE_GUARDAN_LA_ZONA_O_EL
    "la zona o el origen no se leen igual de la NVS",   // LA_ZONA_O_EL_ORIGEN_NO_SE_LEEN
    "acepta un origen de la hora que no existe",   // ACEPTA_UN_ORIGEN_DE_LA_HORA_QUE
    "no se dejan como estaban la zona o el origen de la hora",   // NO_SE_DEJAN_COMO_ESTABAN_LA_ZONA
    "seguridad, zona y origen: guardar, leer, rechazar lo imposible y dejarlo como estaba",   // SEGURIDAD_ZONA_Y_ORIGEN_GUARDAR
    "sin memoria (PSRAM)",   // SIN_MEMORIA_PSRAM
    "no se lee el estado de la NVS",   // NO_SE_LEE_EL_ESTADO_DE_LA_NVS
    "no se pudo empezar (memoria o tarea)",   // NO_SE_PUDO_EMPEZAR_MEMORIA_O
    "el generador aleatorio no esperó a que se apagara el Wi-Fi",   // EL_GENERADOR_ALEATORIO_NO_ESPERO
    "no termina (más de 1 min)",   // NO_TERMINA_MAS_DE_1_MIN
    "no se encendió",   // NO_SE_ENCENDIO
    "al terminar sigue encendido",   // AL_TERMINAR_SIGUE_ENCENDIDO
    "el Wi-Fi no avisó al generador aleatorio de que se encendía",   // EL_WI_FI_NO_AVISO_AL_GENERADOR
    "la NVS cambió (%u claves antes, %u después, sin contar la calibración de la radio)",   // LA_NVS_CAMBIO_ENTRADAS_USADAS
    "la RAM interna no vuelve: %ld B menos tras la 2.ª vez",   // LA_RAM_INTERNA_NO_VUELVE_B_MENOS
    "%u redes cerca; encendido %s; el generador esperó %s; RAM interna %lu KB (mín. %lu KB con el Wi-Fi); NVS igual",   // REDES_CERCA_ENCENDIDO_EL
    "la bóveda no está lista: la parte con Internet se salta",   // LA_BOVEDA_NO_ESTA_LISTA_LA_PARTE
    "no tienes redes Wi-Fi guardadas: la parte con Internet se salta",   // NO_TIENES_REDES_WI_FI_GUARDADAS
    "con tus redes guardadas (no se enseñan)",   // CON_TUS_REDES_GUARDADAS_NO_SE
    "no tienes redes guardadas",   // NO_TIENES_REDES_GUARDADAS
    "sin redes guardadas: no se prueba con Internet (añade la de casa en Configuración → Wi-Fi)",   // SIN_REDES_GUARDADAS_NO_SE_PRUEBA
    "no se pudo empezar (Wi-Fi ocupado, NVS o memoria)",   // NO_SE_PUDO_EMPEZAR_WI_FI_OCUPADO
    "no termina (más de 90 s)",   // NO_TERMINA_MAS_DE_90_S
    "la NVS cambió al conectarse (%u claves antes, %u después, sin contar la calibración de la radio)",   // LA_NVS_CAMBIO_AL_CONECTARSE
    "ninguna de tus redes guardadas está cerca: se salta (repítela en casa)",   // NINGUNA_DE_TUS_REDES_GUARDADAS
    "no se pudo conectar a una red guardada: %s",   // NO_SE_PUDO_CONECTAR_A_UNA_RED
    "conectado, pero sin hora por Internet: %s",   // CONECTADO_PERO_SIN_HORA_POR
    "conectado, pero sin tiempo: %s (HTTP %d, mbedTLS -0x%04X)",   // CONECTADO_PERO_SIN_TIEMPO_HTTP
    "respuesta rara",   // RESPUESTA_RARA
    "el reloj (puesto por %s) y la hora de Internet se llevan %ld s",   // EL_RELOJ_PUESTO_POR_Y_LA_HORA_DE
    "el reloj difiere %s",   // EL_RELOJ_DIFIERE
    "señal %s; NTP de %s (%s); tiempo %s °C, código %d; RAM interna mín. %lu KB",   // SENAL_NTP_DE_TIEMPO_C_CODIGO_RAM
    "el Wi-Fi seguía trabajando: se le pidió que pare",   // EL_WI_FI_SEGUIA_TRABAJANDO_SE_LE
    "el Wi-Fi sigue encendido",   // EL_WI_FI_SIGUE_ENCENDIDO
    "nada de la prueba en la memoria y el Wi-Fi apagado",   // NADA_DE_LA_PRUEBA_EN_LA_MEMORIA
    "El Wi-Fi está apagado si no se usa",   // EL_WI_FI_ESTA_APAGADO_SI_NO_SE
    "Con el Wi-Fi encendido, la pantalla no usa el generador aleatorio",   // CON_EL_WI_FI_ENCENDIDO_LA_2
    "HTTPS sin red: el certificado de Open-Meteo se comprueba bien",   // HTTPS_SIN_RED_EL_CERTIFICADO_DE
    "Ajustes de seguridad y de la hora: se guardan en la NVS y se dejan como estaban",   // AJUSTES_DE_SEGURIDAD_Y_DE_LA
    "Buscar redes 2 veces: se apaga solo, la RAM vuelve, la NVS no cambia y el generador espera",   // BUSCAR_REDES_2_VECES_SE_APAGA
    "Preparar la prueba con Internet (tus redes guardadas, sin enseñarlas)",   // PREPARAR_LA_PRUEBA_CON_INTERNET
    "Con una red guardada cerca: hora por Internet y tiempo de verdad (coordenadas falsas)",   // CON_UNA_RED_GUARDADA_CERCA_HORA
    "Limpieza: nada de la prueba en la memoria y el Wi-Fi apagado",   // LIMPIEZA_NADA_DE_LA_PRUEBA_EN_LA
    "reloj sin hora fiable: no se compara",   // RELOJ_SIN_HORA_FIABLE_NO_SE
    "%d de 5 alteraciones rechazadas",   // DE_5_ALTERACIONES_RECHAZADAS
    "el TRNG no responde",   // EL_TRNG_NO_RESPONDE
    "%s unos de 20 000",   // UNOS_DE_20_000
    "%d de 12 intervalos",   // DE_12_INTERVALOS
    "la más larga: %lu bits",   // LA_MAS_LARGA_BITS
    "SHA-256 «abc» (FIPS 180-2)",   // SHA_256_ABC_FIPS_180_2
    "SHA-256 de 448 bits (FIPS 180-2)",   // SHA_256_DE_448_BITS_FIPS_180_2
    "HMAC-SHA256 (RFC 4231, caso 1)",   // HMAC_SHA256_RFC_4231_CASO_1
    "HMAC-SHA256 (RFC 4231, caso 2)",   // HMAC_SHA256_RFC_4231_CASO_2
    "AES-256-GCM NIST CAVP: sin datos",   // AES_256_GCM_NIST_CAVP_SIN_DATOS
    "AES-256-GCM NIST CAVP: 16 bytes",   // AES_256_GCM_NIST_CAVP_16_BYTES
    "AES-256-GCM NIST CAVP: solo AAD",   // AES_256_GCM_NIST_CAVP_SOLO_AAD
    "AES-256-GCM NIST CAVP: 16 bytes + AAD",   // AES_256_GCM_NIST_CAVP_16_BYTES_2
    "AES-256-GCM NIST (GCM, caso 13)",   // AES_256_GCM_NIST_GCM_CASO_13
    "AES-256-GCM NIST (GCM, caso 14)",   // AES_256_GCM_NIST_GCM_CASO_14
    "AES-256-GCM NIST (GCM, caso 15)",   // AES_256_GCM_NIST_GCM_CASO_15
    "AES-256-GCM NIST (GCM, caso 16, AAD)",   // AES_256_GCM_NIST_GCM_CASO_16_AAD
    "AES-256-GCM rechaza datos alterados",   // AES_256_GCM_RECHAZA_DATOS
    "AES-256-GCM con 200 KB en la PSRAM",   // AES_256_GCM_CON_200_KB_EN_LA
    "PBKDF2-SHA256 (RFC 7914 §11, c = 1)",   // PBKDF2_SHA256_RFC_7914_11_C_1
    "PBKDF2-SHA256 (RFC 7914 §11, c = 80 000)",   // PBKDF2_SHA256_RFC_7914_11_C_80
    "HKDF-SHA256 (RFC 5869, caso 1)",   // HKDF_SHA256_RFC_5869_CASO_1
    "HKDF-SHA256 (RFC 5869, caso 2)",   // HKDF_SHA256_RFC_5869_CASO_2
    "HKDF-SHA256 (RFC 5869, caso 3)",   // HKDF_SHA256_RFC_5869_CASO_3
    "X25519 (RFC 7748 §5.2, caso 1)",   // X25519_RFC_7748_5_2_CASO_1
    "X25519 (RFC 7748 §5.2, caso 2)",   // X25519_RFC_7748_5_2_CASO_2
    "X25519 (RFC 7748 §6.1: dos claves y su secreto)",   // X25519_RFC_7748_6_1_ALICIA_Y_BEATRIZ
    "X25519 (RFC 7748 §5.2, 1 vuelta)",   // X25519_RFC_7748_5_2_UNA_VUELTA
    "X25519: rechaza una clave pública de orden pequeño",   // X25519_RECHAZA_PUNTO_DE_ORDEN_PEQUENO
    "Código de recuperación (base32)",   // CODIGO_DE_RECUPERACION_BASE32
    "TRNG: monobit (FIPS 140-2)",   // TRNG_MONOBIT_FIPS_140_2
    "TRNG: póker (FIPS 140-2)",   // TRNG_POKER_FIPS_140_2
    "TRNG: rachas (FIPS 140-2)",   // TRNG_RACHAS_FIPS_140_2
    "TRNG: racha larga (FIPS 140-2)",   // TRNG_RACHA_LARGA_FIPS_140_2
    "TRNG: muestras siempre distintas",   // TRNG_MUESTRAS_SIEMPRE_DISTINTAS
    "%s por segundo; N = %s",   // POR_SEGUNDO_N
    "tardó %s (bien entre 2 y 3 s)",   // TARDO_BIEN_ENTRE_2_Y_3_S
    "Medir la velocidad de PBKDF2",   // MEDIR_LA_VELOCIDAD_DE_PBKDF2
    "Comprobar el tiempo con ese N",   // COMPROBAR_EL_TIEMPO_CON_ESE_N
    "no se puede escribir en la SD (¿hay tarjeta?)",   // NO_SE_PUEDE_ESCRIBIR_EN_LA_SD
    "principal y copia; N = %s (reducido)",   // PRINCIPAL_Y_COPIA_N_REDUCIDO
    "se reconoce y no da la clave",   // SE_RECONOCE_Y_NO_DA_LA_CLAVE
    "la vieja ya no abre; la DEK no cambia",   // LA_VIEJA_YA_NO_ABRE_LA_DEK_NO
    "principal dañada: se usa la copia y se repara",   // PRINCIPAL_DANADA_SE_USA_LA_COPIA
    "5 guardados: última = 5; copias = 4, 3 y 2",   // N_5_GUARDADOS_ULTIMA_5_COPIAS_4_3
    "se rechaza y se recupera la copia 1",   // SE_RECHAZA_Y_SE_RECUPERA_LA
    "nada se pierde ni se corrompe",   // NADA_SE_PIERDE_NI_SE_CORROMPE
    "sobrescrita con el TRNG y borrada",   // SOBRESCRITA_CON_EL_TRNG_Y
    "la tarjeta queda como estaba",   // LA_TARJETA_QUEDA_COMO_ESTABA
    "no se pudo borrar",   // NO_SE_PUDO_BORRAR
    "Preparar la carpeta de prueba",   // PREPARAR_LA_CARPETA_DE_PRUEBA
    "Crear la cabecera de claves",   // CREAR_LA_CABECERA_DE_CLAVES
    "Abrir con la contraseña",   // ABRIR_CON_LA_CONTRASENA
    "Rechazar una contraseña incorrecta",   // RECHAZAR_UNA_CONTRASENA
    "Código de coacción",   // CODIGO_DE_COACCION
    "Abrir con el código de recuperación",   // ABRIR_CON_EL_CODIGO_DE
    "Pregunta de seguridad",   // PREGUNTA_DE_SEGURIDAD
    "Cambiar la contraseña",   // CAMBIAR_LA_CONTRASENA
    "Cabecera dañada: usar la copia",   // CABECERA_DANADA_USAR_LA_COPIA
    "Datos cifrados y 3 copias de seguridad",   // DATOS_CIFRADOS_Y_3_COPIAS_DE
    "Datos alterados: rechazo",   // DATOS_ALTERADOS_RECHAZO
    "Corte de luz simulado al guardar",   // CORTE_DE_LUZ_SIMULADO_AL_GUARDAR
    "Destrucción de la cabecera",   // DESTRUCCION_DE_LA_CABECERA
    "Borrar la carpeta de prueba",   // BORRAR_LA_CARPETA_DE_PRUEBA
    "Prueba",   // PRUEBA
    "Contraseña de prueba",   // CONTRASENA_DE_PRUEBA
    "Nota de prueba",   // NOTA_DE_PRUEBA
    "Bloq Mayús",   // BLOQ_MAYUS
    "minúsculas",   // MINUSCULAS
    "mayúsculas",   // MAYUSCULAS
    "no hay teclado en pantalla",   // NO_HAY_TECLADO_EN_PANTALLA
    "no ocupa la mitad de abajo: (%d,%d)-(%d,%d)",   // NO_OCUPA_LA_MITAD_DE_ABAJO
    "falta «%s» en la capa %s",   // FALTA_EN_LA_CAPA
    "falta una tecla de acción en la capa %s",   // FALTA_UNA_TECLA_DE_ACCION_EN_LA
    "falta la tecla «ñá» para ir a las tildes",   // FALTA_LA_TECLA_NA_PARA_IR_A_LAS
    "falta la tecla \xEF\xA2\xA2",   // FALTA_LA_TECLA
    "la mitad de abajo (320 x %d); 4 capas, %u teclas, todas las que pediste",   // LA_MITAD_DE_ABAJO_320_X_4_CAPAS
    "no se pudo preparar la prueba",   // NO_SE_PUDO_PREPARAR_LA_PRUEBA
    "la tecla «%s» (capa %s) escribe «%s»",   // LA_TECLA_CAPA_ESCRIBE
    "tras «%s», el teclado cambió de capa",   // TRAS_EL_TECLADO_CAMBIO_DE_CAPA
    "escribir cerró el teclado",   // ESCRIBIR_CERRO_EL_TECLADO
    "%u teclas, cada una escribe lo que enseña (ñ Ñ á é í ó ú ü ¿ ¡ € °, signos y espacio)",   // TECLAS_CADA_UNA_ESCRIBE_LO_QUE
    "no se encontró una tecla",   // NO_SE_ENCONTRO_UNA_TECLA
    "se escribió «%s» en vez de «añÁ€¿»",   // SE_ESCRIBIO_EN_VEZ_DE_ANA
    "Retroceso dejó «%s» (debía quedar «%s»)",   // RETROCESO_DEJO_DEBIA_QUEDAR
    "Retroceso con el campo vacío hizo algo",   // RETROCESO_CON_EL_CAMPO_VACIO
    "con < se escribió «%s» en vez de «añb»",   // CON_SE_ESCRIBIO_EN_VEZ_DE_ANB
    "con > y Retroceso quedó «%s» en vez de «añ»",   // CON_Y_RETROCESO_QUEDO_EN_VEZ_DE
    "«añÁ€¿» y 5 veces Retroceso: cada vez una letra entera (de 1, 2 o 3 bytes); < y > mueven el cursor",   // ANA_Y_5_VECES_RETROCESO_CADA_VEZ
    "no empieza en minúsculas",   // NO_EMPIEZA_EN_MINUSCULAS
    "ABC no lleva a las mayúsculas",   // ABC_NO_LLEVA_A_LAS_MAYUSCULAS
    "1# no lleva a los números",   // N_1_NO_LLEVA_A_LOS_NUMEROS
    "abc no vuelve a las minúsculas",   // ABC_NO_VUELVE_A_LAS_MINUSCULAS
    "ñá no lleva a las tildes",   // NA_NO_LLEVA_A_LAS_TILDES
    "Bloq Mayús no fija las mayúsculas",   // BLOQ_MAYUS_NO_FIJA_LAS
    "con Bloq Mayús, abc no vuelve a las mayúsculas",   // CON_BLOQ_MAYUS_ABC_NO_VUELVE_A
    "abc en mayúsculas no quita el Bloq Mayús",   // ABC_EN_MAYUSCULAS_NO_QUITA_EL
    "el Bloq Mayús del teclado físico no pone las mayúsculas",   // EL_BLOQ_MAYUS_DEL_TECLADO_FISICO
    "al quitarlo, no vuelven las minúsculas",   // AL_QUITARLO_NO_VUELVEN_LAS
    "la Ñ de las mayúsculas escribe «%s»",   // LA_N_DE_LAS_MAYUSCULAS_ESCRIBE
    "ABC, 1#, abc y ñá cambian de capa; Bloq Mayús (el de la pantalla y el del teclado físico) pone las mayúsculas",   // ABC_1_ABC_Y_NA_CAMBIAN_DE_CAPA
    "Intro en una línea no acepta (como Intro)",   // INTRO_EN_UNA_LINEA_NO_ACEPTA
    "\xEF\x80\x8C" " en una línea no acepta",   // EN_UNA_LINEA_NO_ACEPTA
    "no pasa al otro campo",   // NO_PASA_AL_OTRO_CAMPO
    "en una nota, \xEF\xA2\xA2" " no hace un salto de línea",   // EN_UNA_NOTA_NO_HACE_UN_SALTO_DE
    "\xEF\x80\x8C" " en una nota no cierra o pierde lo escrito",   // EN_UNA_NOTA_NO_CIERRA_O_PIERDE
    "la X no cierra o pierde lo escrito",   // LA_X_NO_CIERRA_O_PIERDE_LO
    "Atrás",   // ATRAS
    "deslizar hacia abajo",   // DESLIZAR_HACIA_ABAJO
    "la pulsación larga de la bola",   // LA_PULSACION_LARGA_DE_LA_BOLA
    "%s no lo cierra bien",   // NO_LO_CIERRA_BIEN
    "cerrado, se come Alt+C (no saldría de la pantalla)",   // CERRADO_SE_COME_ALT_C_NO_SALDRIA
    "tocar el teclado o el campo lo cierra",   // TOCAR_EL_TECLADO_O_EL_CAMPO_LO
    "tocar el icono lo cierra (él decide: abre o cierra)",   // TOCAR_EL_ICONO_LO_CIERRA_EL
    "tocar fuera no lo cierra",   // TOCAR_FUERA_NO_LO_CIERRA
    "no se pudo desplazar la pantalla de prueba más allá de su final",   // NO_SE_PUDO_DESPLAZAR_LA_PANTALLA
    "con la pantalla desplazada más allá de su final, al cerrar no vuelve a su sitio (%d en vez de %d)",   // CON_LA_PANTALLA_DESPLAZADA_MAS
    "\xEF\xA2\xA2" " y \xEF\x80\x8C" " aceptan (en una nota, \xEF\xA2\xA2" " = salto y \xEF\x80\x8C" " cierra); la X, Alt+C, Atrás, deslizar hacia abajo y tocar fuera lo cierran sin perder lo escrito, y la pantalla vuelve a su sitio (también si estaba desplazada más allá de su final)",   // Y_ACEPTAN_EN_UNA_NOTA_SALTO_Y
    "en una contraseña, %u teclas llevan burbuja",   // EN_UNA_CONTRASENA_TECLAS_LLEVAN
    "en la contraseña no escribe",   // EN_LA_CONTRASENA_NO_ESCRIBE
    "en un campo normal no hay burbuja",   // EN_UN_CAMPO_NORMAL_NO_HAY
    "1# lleva burbuja",   // N_1_LLEVA_BURBUJA
    "al volver a la contraseña vuelve la burbuja",   // AL_VOLVER_A_LA_CONTRASENA_VUELVE
    "en las contraseñas, ninguna tecla se amplía (4 capas); en un campo normal sí (las letras)",   // EN_LAS_CONTRASENAS_NINGUNA_TECLA
    "no hay teclado",   // NO_HAY_TECLADO
    "«%s» actúa al tocar, no al soltar (deslizar escribiría)",   // ACTUA_AL_TOCAR_NO_AL_SOLTAR
    "«%s» %s al mantenerla",   // AL_MANTENERLA
    "se repite",   // SE_REPITE
    "no se repite",   // NO_SE_REPITE
    "%u teclas: todas al soltar el dedo; mantener solo repite \xEF\x95\x9A" " < >",   // TECLAS_TODAS_AL_SOLTAR_EL_DEDO
    "«%s» (capa %s) no cabe en su tecla: %d x %d en %d x %d",   // CAPA_NO_CABE_EN_SU_TECLA_X_EN_X
    "«%s» (capa %s): sin dibujo en su letra",   // CAPA_SIN_DIBUJO_EN_SU_LETRA
    "%u letras y símbolos de las 4 capas (también en la burbuja), todos con dibujo y dentro de su tecla",   // LETRAS_Y_SIMBOLOS_DE_LAS_4_CAPAS
    "«%s»: un campo no está hecho con crear_campo",   // UN_CAMPO_NO_ESTA_HECHO_CON_CREAR
    "«%s»: un campo de solo lectura con el icono del teclado",   // UN_CAMPO_DE_SOLO_LECTURA_CON_EL
    "«%s»: un campo sin el icono del teclado",   // UN_CAMPO_SIN_EL_ICONO_DEL
    "«%s»: el teclado no se abre en un campo",   // EL_TECLADO_NO_SE_ABRE_EN_UN
    "«%s»: un campo sin columna con scroll (no puede subir)",   // UN_CAMPO_SIN_COLUMNA_CON_SCROLL
    "«%s»: el campo queda en y %d-%d (debe verse entre %d y %d)",   // EL_CAMPO_QUEDA_EN_Y_DEBE_VERSE
    "«%s»: una contraseña con burbuja",   // UNA_CONTRASENA_CON_BURBUJA
    "«%s»: al cerrarlo, la pantalla no vuelve a como estaba",   // AL_CERRARLO_LA_PANTALLA_NO
    "solo se encontraron %u campos",   // SOLO_SE_ENCONTRARON_CAMPOS
    "%u campos en %u pantallas: %s; en %u, el teclado se abre, el campo sube y vuelve al cerrar (%u ocultos, %u de solo lectura)",   // CAMPOS_EN_PANTALLAS_EN_EL
    "todos con su icono",   // TODOS_CON_SU_ICONO
    "sin icono (apagado en Accesibilidad)",   // SIN_ICONO_APAGADO_EN
    "El teclado: la mitad de abajo y las 4 capas",   // EL_TECLADO_LA_MITAD_DE_ABAJO_Y
    "Cada tecla escribe lo que enseña (ñ y tildes)",   // CADA_TECLA_ESCRIBE_LO_QUE_ENSENA
    "Retroceso borra la letra entera; < > mueven el cursor",   // RETROCESO_BORRA_LA_LETRA_ENTERA
    "Capas: ABC, abc, 1#, ñá y Bloq Mayús",   // CAPAS_ABC_ABC_1_NA_Y_BLOQ_MAYUS
    "Intro, \xEF\x80\x8C" " y cerrar (lo escrito se queda)",   // INTRO_Y_CERRAR_LO_ESCRITO_SE
    "Contraseñas: sin burbuja",   // CONTRASENAS_SIN_BURBUJA
    "Contraseña a la vista: entera, en varias líneas",   // CONTRASENA_A_LA_VISTA_ENTERA
    "el campo no está marcado como contraseña (deslizar sobre él sería Atrás)",   // EL_CAMPO_NO_ESTA_MARCADO_COMO
    "a la vista no se ve entera en varias líneas",   // A_LA_VISTA_NO_SE_VE_ENTERA_EN
    "a la vista, Intro, \xEF\xA2\xA2" " o \xEF\x80\x8C" " no aceptan o cambian la contraseña (aceptó %d de 3 veces)",   // A_LA_VISTA_INTRO_NO_ACEPTA_O
    "al ocultarla no vuelve a una línea con puntos",   // AL_OCULTARLA_NO_VUELVE_A_UNA
    "a la vista, la contraseña se ve entera en varias líneas; Intro, \xEF\xA2\xA2" " y \xEF\x80\x8C" " aceptan sin cambiarla; al ocultarla vuelve a una línea; deslizar sobre ella no es Atrás",   // A_LA_VISTA_LA_CONTRASENA_SE_VE
    "Las teclas actúan al soltar el dedo",   // LAS_TECLAS_ACTUAN_AL_SOLTAR_EL
    "Letras de las teclas: con dibujo y caben",   // LETRAS_DE_LAS_TECLAS_CON_DIBUJO
    "Avisos Mayús, Alt y Sym: tocarlos los deja fijos",   // AVISOS_MAYUS_ALT_Y_SYM_TOCARLOS
    "Todos los campos: icono, abrir, subir y cerrar",   // TODOS_LOS_CAMPOS_ICONO_ABRIR
    "el código %d da el icono %d (debería ser %d)",   // EL_CODIGO_DA_EL_ICONO_DEBERIA
    "un código desconocido no da Sol/Nubes",   // UN_CODIGO_DESCONOCIDO_NO_DA_SOL
    "los nombres del tiempo no son los esperados",   // LOS_NOMBRES_DEL_TIEMPO_NO_SON
    "%d códigos WMO con su icono (Sol, Sol/Nubes, Lluvia; la nieve, Lluvia)",   // CODIGOS_WMO_CON_SU_ICONO_SOL_SOL
    "(%g, %g) no da dirección",   // NO_DA_DIRECCION
    "(%g, %g) da «%s»",   // DA
    "acepta coordenadas imposibles",   // ACEPTA_COORDENADAS_IMPOSIBLES
    "no avisa si la dirección no cabe",   // NO_AVISA_SI_LA_DIRECCION_NO_CABE
    "%u casos: solo 1 decimal (~10 km) sale del T-Deck",   // CASOS_SOLO_1_DECIMAL_10_KM_SALE
    "no reconoce la respuesta HTTP 200 de Open-Meteo",   // NO_RECONOCE_LA_RESPUESTA_HTTP
    "de la respuesta de Open-Meteo sale %.1f °C y código %d (debía: 8,5 °C y 1)",   // DE_LA_RESPUESTA_DE_OPEN_METEO
    "una temperatura sin decimales no se lee",   // UNA_TEMPERATURA_SIN_DECIMALES_NO
    "acepta una respuesta mala: %s",   // ACEPTA_UNA_RESPUESTA_MALA
    "no reconoce un 404",   // NO_RECONOCE_UN_404
    "da por buena una respuesta cortada",   // DA_POR_BUENA_UNA_RESPUESTA
    "da por buena una respuesta que no es HTTP",   // DA_POR_BUENA_UNA_RESPUESTA_QUE
    "Madrid: 8,5 °C, casi despejado; 7 respuestas malas rechazadas",   // MADRID_8_5_C_CASI_DESPEJADO_7
    "la petición no es de cliente v4 con la galleta",   // LA_PETICION_NO_ES_DE_CLIENTE_V4
    "la petición lleva algo más que la galleta (byte %d)",   // LA_PETICION_LLEVA_ALGO_MAS_QUE
    "respuesta buena: %s y %lld ms (debía: 1796000000500)",   // RESPUESTA_BUENA_Y_MS_DEBIA
    "después de 2036 (era 1) no da la fecha buena",   // DESPUES_DE_2036_ERA_1_NO_DA_LA
    "un paquete malo da «%s» (debía: «%s»)",   // UN_PAQUETE_MALO_DA_DEBIA
    "un paquete malo cambia la hora",   // UN_PAQUETE_MALO_CAMBIA_LA_HORA
    "petición v4 con galleta; hora exacta (también tras 2036); 6 respuestas malas rechazadas",   // PETICION_V4_CON_GALLETA_HORA
    "elige la red %d (vista %d); debía ser «MiCasa» con -50 dBm",   // ELIGE_LA_RED_VISTA_DEBIA_SER
    "se conecta a una red no autorizada",   // SE_CONECTA_A_UNA_RED_NO
    "sin redes autorizadas elige alguna",   // SIN_REDES_AUTORIZADAS_ELIGE
    "sin redes cerca elige alguna",   // SIN_REDES_CERCA_ELIGE_ALGUNA
    "elige una red oculta (sin nombre)",   // ELIGE_UNA_RED_OCULTA_SIN_NOMBRE
    "los nombres de la señal no son los esperados",   // LOS_NOMBRES_DE_LA_SENAL_NO_SON
    "solo autorizadas, la de más señal; nunca ocultas ni parecidas",   // SOLO_AUTORIZADAS_LA_DE_MAS_SENAL
    "red «%s»: da «%s» (esperado «%s»)",   // RED_DA_ESPERADO
    "%u casos: nombre de 1 a 32 bytes; contraseña vacía, de 8 a 63 o 64 hexadecimales",   // CASOS_NOMBRE_DE_1_A_32_BYTES
    "con el origen «%s», %s %s poner la hora",   // CON_EL_ORIGEN_PONER_LA_HORA
    "no puede",   // NO_PUEDE
    "la hora manual cuenta como fiable (o la del GPS/NTP no)",   // LA_HORA_MANUAL_CUENTA_COMO
    "el GPS no pisa la hora manual ni la de NTP (ni al revés); la manual no vale para los códigos TOTP",   // EL_GPS_NO_PISA_LA_HORA_MANUAL_NI
    "hay %u zonas y %u comprobadas",   // HAY_ZONAS_Y_COMPROBADAS
    "la primera zona no es la de Madrid (por defecto)",   // LA_PRIMERA_ZONA_NO_ES_LA_DE
    "encuentra una zona que no está",   // ENCUENTRA_UNA_ZONA_QUE_NO_ESTA
    "%s: a las %lld UTC da %s (debía: %s)",   // A_LAS_UTC_DA_DEBIA
    "%u zonas, invierno, verano y los dos cambios de hora de 2026",   // ZONAS_INVIERNO_VERANO_Y_LOS_DOS
    "%s, %d-%d-%d %02d:%02d da %lld (debía: %lld)",   // DA_DEBIA
    "acepta una fecha u hora imposible",   // ACEPTA_UNA_FECHA_U_HORA
    "los años bisiestos no cuadran",   // LOS_ANOS_BISIESTOS_NO_CUADRAN
    "hora puesta a mano -> UTC exacta (invierno, verano y Canarias); fechas imposibles rechazadas",   // HORA_PUESTA_A_MANO_UTC_EXACTA
    "los ajustes por defecto no valen",   // LOS_AJUSTES_POR_DEFECTO_NO_VALEN
    "los de por defecto no son 10 fallos, 1 intento, 15 min y 5 min",   // LOS_DE_POR_DEFECTO_NO_SON_10
    "el límite de %u fallos no vale",   // EL_LIMITE_DE_FALLOS_NO_VALE
    "%u intentos en la pregunta no vale",   // INTENTOS_EN_LA_PREGUNTA_NO_VALE
    "un retraso máximo de %u s no vale",   // UN_RETRASO_MAXIMO_DE_S_NO_VALE
    "un bloqueo de %u s no vale",   // UN_BLOQUEO_DE_S_NO_VALE
    "los valores por defecto no están entre los que se pueden elegir",   // LOS_VALORES_POR_DEFECTO_NO_ESTAN
    "acepta ajustes imposibles (0 fallos, 10 s)",   // ACEPTA_AJUSTES_IMPOSIBLES_0
    "con 1 min de máximo, los retrasos no cuadran",   // CON_1_MIN_DE_MAXIMO_LOS_RETRASOS
    "%u opciones válidas; las de por defecto, entre ellas",   // OPCIONES_VALIDAS_LAS_DE_POR
    "no se pudo preparar la cabecera de prueba (¿TRNG?)",   // NO_SE_PUDO_PREPARAR_LA_CABECERA
    "no se pudo poner la contraseña de prueba",   // NO_SE_PUDO_PONER_LA_CONTRASENA
    "la contraseña buena no se reconoce",   // LA_CONTRASENA_BUENA_NO_SE
    "una contraseña equivocada (o vacía) se da por buena",   // UNA_CONTRASENA_EQUIVOCADA_O
    "vale con otra DEK distinta de la de la sesión",   // VALE_CON_OTRA_DEK_DISTINTA_DE_LA
    "no se pudo poner el código de coacción",   // NO_SE_PUDO_PONER_EL_CODIGO_DE
    "el código de coacción vale para cambiar la seguridad",   // EL_CODIGO_DE_COACCION_VALE_PARA
    "tras poner la coacción, la contraseña ya no vale",   // TRAS_PONER_LA_COACCION_LA
    "acepta un código de coacción igual que la contraseña",   // ACEPTA_UN_CODIGO_DE_COACCION
    "el código de recuperación de prueba no abre",   // EL_CODIGO_DE_RECUPERACION_DE
    "no se pudo poner el código de recuperación nuevo",   // NO_SE_PUDO_PONER_EL_CODIGO_DE_2
    "el código de recuperación nuevo no abre la bóveda",   // EL_CODIGO_DE_RECUPERACION_NUEVO
    "el código de recuperación VIEJO sigue abriendo",   // EL_CODIGO_DE_RECUPERACION_VIEJO
    "cambiar el código estropea la contraseña",   // CAMBIAR_EL_CODIGO_ESTROPEA_LA
    "no se pudo cambiar la contraseña",   // NO_SE_PUDO_CAMBIAR_LA_CONTRASENA
    "la contraseña VIEJA sigue valiendo",   // LA_CONTRASENA_VIEJA_SIGUE
    "la contraseña nueva no abre la misma DEK",   // LA_CONTRASENA_NUEVA_NO_ABRE_LA
    "tras cambiar la contraseña, el código de coacción viejo sigue activo",   // TRAS_CAMBIAR_LA_CONTRASENA_EL
    "cambiar la contraseña estropea el código de recuperación",   // CAMBIAR_LA_CONTRASENA_ESTROPEA
    "comprobar la actual (la de coacción no vale), código nuevo (el viejo deja de valer) y contraseña nueva (misma DEK, coacción quitada)",   // COMPROBAR_LA_ACTUAL_LA_DE
    "sin memoria para la cabecera de prueba (%u B en la PSRAM)",   // SIN_MEMORIA_PARA_LA_CABECERA_DE
    "Tiempo: icono según el código WMO",   // TIEMPO_ICONO_SEGUN_EL_CODIGO_WMO
    "Tiempo: coordenadas redondeadas a ~10 km",   // TIEMPO_COORDENADAS_REDONDEADAS_A
    "Tiempo: leer la respuesta de Open-Meteo",   // TIEMPO_LEER_LA_RESPUESTA_DE_OPEN
    "Hora por Internet (NTP): paquetes",   // HORA_POR_INTERNET_NTP_PAQUETES
    "Wi-Fi: elegir solo redes autorizadas",   // WI_FI_ELEGIR_SOLO_REDES
    "Wi-Fi: nombre y contraseña válidos",   // WI_FI_NOMBRE_Y_CONTRASENA
    "Hora: solo manda el origen elegido",   // HORA_SOLO_MANDA_EL_ORIGEN
    "Zonas horarias (y cambios de hora)",   // ZONAS_HORARIAS_Y_CAMBIOS_DE_HORA
    "Hora puesta a mano",   // HORA_PUESTA_A_MANO
    "Seguridad: opciones de Configuración",   // SEGURIDAD_OPCIONES_DE
    "Seguridad: contraseña, coacción y código nuevos (prueba)",   // SEGURIDAD_CONTRASENA_COACCION_Y
    "puede",   // PUEDE
    "Cifrado por bloques de ida y vuelta (audio falso)",   // CIFRADO_POR_BLOQUES_DE_IDA_Y
    "Nada de audio en claro en la tarjeta; nonces nuevos",   // NADA_DE_AUDIO_EN_CLARO_EN_LA
    "Bloques alterados, movidos, cortados o de más: se rechazan",   // BLOQUES_ALTERADOS_MOVIDOS
    "Corte de luz grabando: se guarda lo grabado",   // CORTE_DE_LUZ_GRABANDO_SE_GUARDA
    "Con clave pública: cifrado por bloques de ida y vuelta",   // CON_CLAVE_PUBLICA_IDA_Y_VUELTA
    "Con clave pública: nada de audio en claro y nada repetido",   // CON_CLAVE_PUBLICA_NADA_EN_CLARO
    "Con clave pública: bloques alterados, movidos o cortados",   // CON_CLAVE_PUBLICA_MANIPULACIONES
    "Con clave pública: corte de luz grabando",   // CON_CLAVE_PUBLICA_CORTE_DE_LUZ
    "Con clave pública: solo la abre la privada de su bóveda",   // CON_CLAVE_PUBLICA_QUIEN_LA_ABRE
    "Grabaciones rápidas: nombre y fecha cifrados, lista y límite",   // GRABACIONES_RAPIDAS_NOMBRE_LIMITE
    "la cuenta de grabaciones rápidas no cuadra (%u)",   // RAPIDAS_LA_CUENTA_NO_CUADRA
    "la lista de grabaciones rápidas no cuadra",   // RAPIDAS_LA_LISTA_NO_CUADRA
    "el nombre o la fecha no se leen bien, se leen con otra DEK o se ven en claro",   // RAPIDAS_EL_NOMBRE_NO_SE_LEE_BIEN
    "el límite (10 grabaciones o 2 horas) no cuadra",   // RAPIDAS_EL_LIMITE_NO_CUADRA
    "3 grabaciones: cuenta, lista, nombre y fecha cifrados; límite de 10 o 2 h",   // RAPIDAS_BIEN
    "la cabecera no es la de clave pública, o dos archivos llevan la misma clave efímera",   // CON_CLAVE_PUBLICA_LA_CABECERA_NO
    "no se abre con la privada de su bóveda",   // CON_CLAVE_PUBLICA_NO_SE_ABRE_CON
    "se abre sin la privada de su bóveda (con otra, con la DEK sola o sin privada)",   // CON_CLAVE_PUBLICA_SE_ABRE_SIN_SU
    "efímera nueva en cada archivo; ni otra privada, ni la DEK sola, ni sin privada",   // CON_CLAVE_PUBLICA_EFIMERA_NUEVA_EN
    "Con clave pública: suena enseguida con la clave preparada al abrirla",   // MEMO_TITULO
    "con la clave preparada no se abre sin calcularla otra vez (tardaría en empezar a sonar)",   // MEMO_NO_ABRE_SIN_CALCULAR
    "la clave preparada de una grabación abre otra (o abre estando a cero)",   // MEMO_ABRE_OTRO
    "abre esa grabación sin calcular nada (también la copia para escucharla); no abre otra ni a cero",   // MEMO_BIEN
    "Borrado seguro (ceros) de una grabación",   // BORRADO_SEGURO_CEROS_DE_UNA
    "Cabecera .wav para la web",   // CABECERA_WAV_PARA_LA_WEB
    "El .wav de la web, descifrado por trozos",   // EL_WAV_DE_LA_WEB_DESCIFRADO_POR
    "Límite de 2 horas y espacio de la microSD",   // LIMITE_DE_2_HORAS_Y_ESPACIO_DE
    "Mezcla del micrófono y volumen",   // MEZCLA_DEL_MICROFONO_Y_VOLUMEN
    "Filtro de graves de 80 Hz: quita el zumbido, deja la voz",   // FILTRO_DE_GRAVES_DE_80_HZ_QUITA
    "Filtro de muesca: quita un tono fijo y deja lo demás",   // FILTRO_DE_MUESCA_QUITA_UN_TONO
    "Zumbido: halla un tono fijo en el ruido (audio falso)",   // ZUMBIDO_HALLA_UN_TONO_FIJO_EN_EL
    "Nivel de la voz: subir al escuchar las grabaciones flojas",   // NIVEL_DE_LA_VOZ_SUBIR_AL
    "Copia para escuchar: primero lo que va a sonar",   // COPIA_PARA_ESCUCHAR_PRIMERO_LO
    "Copia para escuchar: descifrar en la PSRAM, bloque a bloque",   // COPIA_PARA_ESCUCHAR_DESCIFRAR_EN
    "La microSD por trozos: exacta y rápida",   // LA_MICROSD_POR_TROZOS_EXACTA_Y
    "La microSD falla una vez: se repite sin perder nada",   // LA_MICROSD_FALLA_UNA_VEZ_SE
    "Anillo entre tareas (micrófono → cifrado)",   // ANILLO_ENTRE_TAREAS_MICROFONO
    "Nombres e índice cifrado de las grabaciones",   // NOMBRES_E_INDICE_CIFRADO_DE_LAS
    "Calculadora: operaciones y prioridad",   // CALCULADORA_OPERACIONES_Y
    "Calculadora científica",   // CALCULADORA_CIENTIFICA
    "Calculadora: errores explicados",   // CALCULADORA_ERRORES_EXPLICADOS
    "Calculadora: resultado con coma",   // CALCULADORA_RESULTADO_CON_COMA
    "Calendario: bisiestos y días de la semana",   // CALENDARIO_BISIESTOS_Y_DIAS_DE
    "Calendario: Pascua",   // CALENDARIO_PASCUA
    "Calendario: las 10 fiestas nacionales",   // CALENDARIO_LAS_10_FIESTAS
    "Calendario: sumar días y fechas guardadas",   // CALENDARIO_SUMAR_DIAS_Y_FECHAS
    "GPS: distancias y direcciones",   // GPS_DISTANCIAS_Y_DIRECCIONES
    "GPS: coordenadas escritas a mano",   // GPS_COORDENADAS_ESCRITAS_A_MANO
    "Generador: contraseñas",   // GENERADOR_CONTRASENAS
    "Generador: frases de palabras",   // GENERADOR_FRASES_DE_PALABRAS
    "Generador: fácil de recordar (5 palabras, puntos y 2 cifras)",   // GENERADOR_FACIL_DE_RECORDAR_5
    "Generador: símbolos a elegir (- _, todos, los míos)",   // GENERADOR_SIMBOLOS_A_ELEGIR
    "Generador, dados y moneda: sin sesgo",   // GENERADOR_DADOS_Y_MONEDA_SIN
    "Códigos TOTP (RFC 6238 y 4226)",   // CODIGOS_TOTP_RFC_6238_Y_4226
    "Códigos TOTP: secretos en base32",   // CODIGOS_TOTP_SECRETOS_EN_BASE32
    "Cronómetro",   // CRONOMETRO
    "Temporizador",   // TEMPORIZADOR
    "Salida y puesta de sol",   // SALIDA_Y_PUESTA_DE_SOL
    "Estado del equipo: batería y tamaños",   // ESTADO_DEL_EQUIPO_BATERIA_Y
    "Dados y moneda",   // DADOS_Y_MONEDA
    "Red, clave del Wi-Fi y contraseña web al azar",   // RED_CLAVE_DEL_WI_FI_Y_CONTRASENA
    "Código del QR de un solo uso",   // CODIGO_DEL_QR_DE_UN_SOLO_USO
    "Lo que llevan los dos códigos QR",   // LO_QUE_LLEVAN_LOS_DOS_CODIGOS_QR
    "Base64 (certificado guardado en la bóveda)",   // BASE64_CERTIFICADO_GUARDADO_EN
    "Identificación del navegador (Bearer)",   // IDENTIFICACION_DEL_NAVEGADOR
    "Sesión web: 5 min sin uso",   // SESION_WEB_5_MIN_SIN_USO
    "Punto de acceso: 10 min sin uso y 30 como mucho",   // PUNTO_DE_ACCESO_10_MIN_SIN_USO_Y
    "Huella del certificado",   // HUELLA_DEL_CERTIFICADO
    "Web: notas",   // WEB_NOTAS
    "Web: contraseñas (sin repetir usuario)",   // WEB_CONTRASENAS_SIN_REPETIR
    "Web: deshacer si no se puede guardar",   // WEB_DESHACER_SI_NO_SE_PUEDE
    "CSV: comillas, comas y saltos de línea",   // CSV_COMILLAS_COMAS_Y_SALTOS_DE
    "CSV de Google: importar sin duplicados",   // CSV_DE_GOOGLE_IMPORTAR_SIN
    "Contraseñas: grupos «Mías» y «Google (CSV)»",   // CONTRASENAS_GRUPOS_MIAS_Y_GOOGLE
    "Contraseñas: «Sugerir» (la crea el T-Deck)",   // CONTRASENAS_SUGERIR_LA_CREA_EL_T
    "Archivos de texto: subir, lista y borrar",   // ARCHIVOS_DE_TEXTO_SUBIR_LISTA_Y
    "Base de datos versión 6",   // BASE_DE_DATOS_VERSION_6
    "Lista de grabaciones para la web",   // LISTA_DE_GRABACIONES_PARA_LA_WEB
    "Entrar: contraseña web o código QR",   // ENTRAR_CONTRASENA_WEB_O_CODIGO
    "La página no guarda nada en el navegador",   // LA_PAGINA_NO_GUARDA_NADA_EN_EL
    "Certificado: P-256 para 192.168.4.1",   // CERTIFICADO_P_256_PARA_192_168_4
    "Generador aleatorio con la radio encendida",   // GENERADOR_ALEATORIO_CON_LA_RADIO
    "Apartar tus datos y preparar la prueba",   // APARTAR_TUS_DATOS_Y_PREPARAR_LA
    "Encender Transferir (Wi-Fi propio y HTTPS)",   // ENCENDER_TRANSFERIR_WI_FI_PROPIO
    "La página, por HTTPS y sin caché",   // LA_PAGINA_POR_HTTPS_Y_SIN_CACHE
    "Sin entrar: nada (401)",   // SIN_ENTRAR_NADA_401
    "Contraseña web mal: cuenta y hace esperar",   // CONTRASENA_WEB_MAL_CUENTA_Y_HACE
    "Código QR: entra una sola vez",   // CODIGO_QR_ENTRA_UNA_SOLA_VEZ
    "Contraseña web bien",   // CONTRASENA_WEB_BIEN
    "Notas desde el navegador",   // NOTAS_DESDE_EL_NAVEGADOR
    "Contraseñas desde el navegador",   // CONTRASENAS_DESDE_EL_NAVEGADOR
    "Archivos: subir, bajar y borrar",   // ARCHIVOS_SUBIR_BAJAR_Y_BORRAR
    "Importar un CSV de Google (falso)",   // IMPORTAR_UN_CSV_DE_GOOGLE_FALSO
    "Demasiado grande: 413",   // DEMASIADO_GRANDE_413
    "Reinicio simulado: todo sigue ahí",   // REINICIO_SIMULADO_TODO_SIGUE_AHI
    "Salir y sesión caducada",   // SALIR_Y_SESION_CADUCADA
    "Límite de fallos: se para",   // LIMITE_DE_FALLOS_SE_PARA
    "Otra vez: misma huella, contraseña nueva",   // OTRA_VEZ_MISMA_HUELLA_CONTRASENA
    "Bloquear el T-Deck cierra la sesión web",   // BLOQUEAR_EL_T_DECK_CIERRA_LA
    "Pila de las tareas de Transferir (https)",   // PILA_DE_LAS_TAREAS_DE_TRANSFERIR
    "Configuración: http o https, guardado cifrado",   // CONFIGURACION_HTTP_O_HTTPS
    "Encender por http (lo de por defecto)",   // ENCENDER_POR_HTTP_LO_DE_POR
    "La página por http",   // LA_PAGINA_POR_HTTP
    "Entrar por http (código QR y contraseña)",   // ENTRAR_POR_HTTP_CODIGO_QR_Y
    "Archivos guardados: lista y lector del T-Deck",   // ARCHIVOS_GUARDADOS_LISTA_Y
    "Apagar: no queda nada encendido",   // APAGAR_NO_QUEDA_NADA_ENCENDIDO
    "Devolver tus datos y borrar la prueba",   // DEVOLVER_TUS_DATOS_Y_BORRAR_LA
    "Grabar 1,5 s de audio falso: cifrado y aviso",   // GRABAR_1_5_S_DE_AUDIO_FALSO
    "Escuchar entera sin cortes, pausa y seguir",   // ESCUCHAR_ENTERA_SIN_CORTES_PAUSA
    "Escuchar sin copia (por trozos de la microSD)",   // ESCUCHAR_SIN_COPIA_POR_TROZOS_DE
    "Escuchar 8 s: empieza enseguida, salto y sin cortes",   // ESCUCHAR_8_S_EMPIEZA_ENSEGUIDA
    "La copia descifrada, a cero al salir, bloquear y borrar",   // LA_COPIA_DESCIFRADA_A_CERO_AL
    "El .wav de la web: cabecera y cada muestra",   // EL_WAV_DE_LA_WEB_CABECERA_Y_CADA
    "Tecla del micrófono: empieza y para",   // TECLA_DEL_MICROFONO_EMPIEZA_Y
    "Poco espacio en la microSD y límite",   // POCO_ESPACIO_EN_LA_MICROSD_Y
    "Bloquear mientras graba: sigue grabando y se cierra al entrar",   // BLOQUEAR_MIENTRAS_GRABA_SE
    "Corte de luz mientras graba: se recupera",   // CORTE_DE_LUZ_MIENTRAS_GRABA_SE
    "Renombrar y borrar (borrado seguro)",   // RENOMBRAR_Y_BORRAR_BORRADO
    "Autodestrucción y coacción las borran",   // AUTODESTRUCCION_Y_COACCION_LAS
    "Micrófono: registros del ES7210 (escribir, leer, ganancia y pareja)",   // MICROFONO_REGISTROS_DEL_ES7210
    "Micrófonos: cada pareja por separado (sin guardar el sonido)",   // MICROFONOS_CADA_PAREJA_POR
    "Micrófono: Baja y Alta cambian el nivel (ruido de la sala)",   // MICROFONO_BAJA_Y_ALTA_CAMBIAN_EL
    "Micrófono: zumbido (2 s en silencio; si hay un tono fijo, filtro)",   // MICROFONO_ZUMBIDO_2_S_EN
    "Micrófono de verdad: 16 kHz, sin cortes, RAM interna",   // MICROFONO_DE_VERDAD_16_KHZ_SIN
    "Altavoz de verdad: sin cortes, RAM interna",   // ALTAVOZ_DE_VERDAD_SIN_CORTES_RAM
    "Calculadora: 2+3×4, 1/0, sin(30°), historial",   // CALCULADORA_2_3_4_1_0_SIN_30
    "Calculadora: atajos del teclado",   // CALCULADORA_ATAJOS_DEL_TECLADO
    "Calculadora: historial cifrado, releer y borrar",   // CALCULADORA_HISTORIAL_CIFRADO
    "Calendario: diciembre de 2026 y festivos",   // CALENDARIO_DICIEMBRE_DE_2026_Y
    "Nota del día: guardar, releer y borrar",   // NOTA_DEL_DIA_GUARDAR_RELEER_Y
    "Nota del día: bloqueo a mitad de escribir",   // NOTA_DEL_DIA_BLOQUEO_A_MITAD_DE
    "Lugar con GPS de mentira: 505 km al E",   // LUGAR_CON_GPS_DE_MENTIRA_505_KM
    "Código de verificación (RFC 6238)",   // CODIGO_DE_VERIFICACION_RFC_6238
    "Generador: contraseña, símbolos, frase, fácil de recordar y al gestor",   // GENERADOR_CONTRASENA_SIMBOLOS
    "Dados y moneda: sin trampas",   // DADOS_Y_MONEDA_SIN_TRAMPAS
    "Temporizador de 1 s: aviso y pitidos",   // TEMPORIZADOR_DE_1_S_AVISO_Y
    "Altavoz: suelta la RAM interna al callar",   // ALTAVOZ_SUELTA_LA_RAM_INTERNA_AL
    "Sol: Madrid el 5 de diciembre",   // SOL_MADRID_EL_5_DE_DICIEMBRE
    "Batería (sin estorbar al TRNG)",   // BATERIA_SIN_ESTORBAR_AL_TRNG
    "Espacio de la microSD",   // ESPACIO_DE_LA_MICROSD
    "Crear 4 notas con el editor",   // CREAR_4_NOTAS_CON_EL_EDITOR
    "Orden: árbol, nube, Ñandú, Zapato",   // ORDEN_ARBOL_NUBE_NANDU_ZAPATO
    "Buscar «nandu» (sin ñ ni tilde)",   // BUSCAR_NANDU_SIN_N_NI_TILDE
    "Buscar una palabra del texto",   // BUSCAR_UNA_PALABRA_DEL_TEXTO
    "Editar y «Descartar»",   // EDITAR_Y_DESCARTAR
    "Editar y «Guardar»",   // EDITAR_Y_GUARDAR
    "Borrar una nota (con confirmación)",   // BORRAR_UNA_NOTA_CON_CONFIRMACION
    "Contraseña nueva para google.com",   // CONTRASENA_NUEVA_PARA_GOOGLE_COM
    "Sale oculta y el ojo la enseña",   // SALE_OCULTA_Y_EL_OJO_LA_ENSENA
    "Otro usuario: «2 usuarios»",   // OTRO_USUARIO_2_USUARIOS
    "No deja repetir el mismo usuario",   // NO_DEJA_REPETIR_EL_MISMO_USUARIO
    "Grupos «Mías» y «Google»: listas, pasar y borrar",   // GRUPOS_MIAS_Y_GOOGLE_LISTAS
    "«Sugerir contraseña» en el editor",   // SUGERIR_CONTRASENA_EN_EL_EDITOR
    "Escribir por USB desde la contraseña (ordenador de mentira)",   // ESCRIBIR_POR_USB_DESDE_LA
    "Cambiar la contraseña en la web: pendiente, confirmar y descartar",   // CAMBIAR_LA_CONTRASENA_EN_LA_WEB
    "Contraseñas antiguas: las 5 últimas, con el ojo, y borrarlas",   // CONTRASENAS_ANTIGUAS_LAS_5
    "Corte de luz al final de guardar",   // CORTE_DE_LUZ_AL_FINAL_DE_GUARDAR
    "Corte de luz a mitad de guardar",   // CORTE_DE_LUZ_A_MITAD_DE_GUARDAR
    "Bloqueo automático a mitad de escribir",   // BLOQUEO_AUTOMATICO_A_MITAD_DE
    "Base de datos dañada: aviso rojo",   // BASE_DE_DATOS_DANADA_AVISO_ROJO
    "Estrés de memoria (tarda unos segundos)",   // ESTRES_DE_MEMORIA_TARDA_UNOS
    "Solo teclado y ratón: lo que ve el ordenador",   // SOLO_UN_TECLADO_LO_QUE_VE_EL
    "Nadie puede reiniciarlo ni ponerlo en modo descarga por USB",   // NADIE_PUEDE_REINICIARLO_NI
    "Escribe lo que debe (español e inglés)",   // ESCRIBE_LO_QUE_DEBE_ESPANOL_E
    "Nunca pulsa Intro; el Tab, solo entre usuario y contraseña",   // NUNCA_PULSA_INTRO_EL_TAB_SOLO
    "Letras imposibles y signos dudosos",   // LETRAS_IMPOSIBLES_Y_SIGNOS
    "Bloq Mayús del ordenador: se quita y se vuelve a poner",   // BLOQ_MAYUS_DEL_ORDENADOR_SE
    "Cancelar, quitar el cable y ordenador que no responde",   // CANCELAR_QUITAR_EL_CABLE_Y
    "La cuenta atrás: cualquier tecla cancela",   // LA_CUENTA_ATRAS_CUALQUIER_TECLA
    "Bloqueada o sin ordenador: no escribe",   // BLOQUEADA_O_SIN_ORDENADOR_NO
    "Lo que se escribe: en la PSRAM y borrado",   // LO_QUE_SE_ESCRIBE_EN_LA_PSRAM_Y
    "Distribución, velocidad y ritmo en la NVS",   // DISTRIBUCION_Y_VELOCIDAD_EN_LA
    "Ritmo natural: pausas al azar entre teclas",   // RITMO_NATURAL_PAUSAS_AL_AZAR
    "«%s» dio error: %s",   // DIO_ERROR
    "«%s» = %.10g (debería ser %.10g)",   // DEBERIA_SER
    "%u operaciones exactas",   // OPERACIONES_EXACTAS
    "«%s» no dio error",   // NO_DIO_ERROR
    "«%s» explica «%s» (esperaba «%s»)",   // EXPLICA_ESPERABA
    "%u errores explicados (división por cero, paréntesis…)",   // ERRORES_EXPLICADOS_DIVISION_POR
    "%.10g se escribe «%s» (debería ser «%s»)",   // SE_ESCRIBE_DEBERIA_SER
    "con coma decimal: 2,5 · 0,3333333333 · 1e20",   // CON_COMA_DECIMAL_2_5_0
    "años bisiestos mal (2024 sí, 2026 no, 1900 no, 2000 sí, 2100 no)",   // ANOS_BISIESTOS_MAL_2024_SI_2026
    "días de cada mes mal",   // DIAS_DE_CADA_MES_MAL
    "%d-%02d-%02d no sale %s",   // NO_SALE
    "5 de diciembre de 2026: %s",   // N_5_DE_DICIEMBRE_DE_2026
    "Pascua de %d: %d/%d (debería ser %d/%d)",   // PASCUA_DE_DEBERIA_SER
    "8 años bien (2026: 5 de abril)",   // N_8_ANOS_BIEN_2026_5_DE_ABRIL
    "2026 tiene %d fiestas nacionales (deberían ser 10)",   // N_2026_TIENE_FIESTAS_NACIONALES
    "el Viernes Santo de 2026 (3 de abril) no sale",   // EL_VIERNES_SANTO_DE_2026_3_DE
    "sale festivo un día que no lo es",   // SALE_FESTIVO_UN_DIA_QUE_NO_LO_ES
    "faltan el 6 o el 8 de diciembre",   // FALTAN_EL_6_O_EL_8_DE_DICIEMBRE
    "10 en 2026, con el Viernes Santo el 3 de abril",   // N_10_EN_2026_CON_EL_VIERNES_SANTO
    "31-12-2026 + 1 día = %d-%d-%d",   // N_31_12_2026_1_DIA
    "28-02-2024 + 1 día no es el 29",   // N_28_02_2024_1_DIA_NO_ES_EL_29
    "01-03-2026 - 1 día no es el 28 de febrero",   // N_01_03_2026_1_DIA_NO_ES_EL_28_DE
    "la fecha guardada (AAAAMMDD) no vuelve igual",   // LA_FECHA_GUARDADA_AAAAMMDD_NO
    "acepta fechas que no existen (30 de febrero)",   // ACEPTA_FECHAS_QUE_NO_EXISTEN_30
    "cambios de mes y de año, bisiestos y fechas imposibles",   // CAMBIOS_DE_MES_Y_DE_ANO
    "Madrid-Barcelona",   // MADRID_BARCELONA
    "Madrid-Sevilla",   // MADRID_SEVILLA
    "Madrid-Bilbao",   // MADRID_BILBAO
    "100 m al norte",   // N_100_M_AL_NORTE
    "%s: %.3f km (debería ser %.3f)",   // KM_DEBERIA_SER
    "%s: rumbo %.2f° (debería ser %.2f°)",   // RUMBO_DEBERIA_SER
    "%s: dirección %s (debería ser %s)",   // DIRECCION_DEBERIA_SER
    "Madrid-Barcelona 505,1 km hacia el E (75,75°)",   // MADRID_BARCELONA_505_1_KM_HACIA
    "no lee «40,4168»",   // NO_LEE_40_4168
    "no lee «3,7038 O»",   // NO_LEE_3_7038_O
    "no lee «-3.7038»",   // NO_LEE_3_7038
    "no lee «40.4 N»",   // NO_LEE_40_4_N
    "no lee «33,9° S»",   // NO_LEE_33_9_S
    "acepta una coordenada imposible (95° o «40 E» como latitud)",   // ACEPTA_UNA_COORDENADA_IMPOSIBLE
    "coordenadas escritas «%s»",   // COORDENADAS_ESCRITAS
    "%.1f m se escribe «%s» (debería ser «%s»)",   // M_SE_ESCRIBE_DEBERIA_SER
    "40,41680° N  3,70380° O · 12,3 km",   // N_40_41680_N_3_70380_O_12_3_KM
    "no se pudo generar (¿TRNG?)",   // NO_SE_PUDO_GENERAR_TRNG
    "salió una de %u caracteres",   // SALIO_UNA_DE_CARACTERES
    "le falta un juego de caracteres",   // LE_FALTA_UN_JUEGO_DE_CARACTERES
    "lleva un carácter que no es de los juegos",   // LLEVA_UN_CARACTER_QUE_NO_ES_DE
    "¡salieron dos iguales!",   // SALIERON_DOS_IGUALES
    "no se pudo generar sin parecidos",   // NO_SE_PUDO_GENERAR_SIN_PARECIDOS
    "«sin parecidos» deja 0, O, o, 1, l o I",   // SIN_PARECIDOS_DEJA_0_O_O_1_L_O_I
    "no respeta los largos de 8 y 64",   // NO_RESPETA_LOS_LARGOS_DE_8_Y_64
    "acepta un largo o unos juegos imposibles",   // ACEPTA_UN_LARGO_O_UNOS_JUEGOS
    "bits de 20 caracteres: %.1f",   // BITS_DE_20_CARACTERES
    "200 distintas, con todos los juegos; 20 caracteres = %.0f bits",   // N_200_DISTINTAS_CON_TODOS_LOS
    "con «- _» salió una que no vale (largo %u, o le falta un tipo)",   // CON_SALIO_UNA_QUE_NO_VALE_LARGO
    "no se pudo generar sin símbolos",   // NO_SE_PUDO_GENERAR_SIN_SIMBOLOS
    "«Ninguno» o «sin ABC» deja otra cosa",   // NINGUNO_O_SIN_ABC_DEJA_OTRA_COSA
    "no se pudo generar con «Los míos»",   // NO_SE_PUDO_GENERAR_CON_LOS_MIOS
    "con «Los míos» = !? salió otro símbolo",   // CON_LOS_MIOS_SALIO_OTRO_SIMBOLO
    "«Los míos» no se limpia bien: «%s» (debería ser «-_!»)",   // LOS_MIOS_NO_SE_LIMPIA_BIEN
    "«Los míos» sin ningún símbolo válido no avisa",   // LOS_MIOS_SIN_NINGUN_SIMBOLO
    "bits de 16 caracteres con - y _: %.1f",   // BITS_DE_16_CARACTERES_CON_Y
    "un largo de 3 no se arregla a 8",   // UN_LARGO_DE_3_NO_SE_ARREGLA_A_8
    "no se pudo generar la frase",   // NO_SE_PUDO_GENERAR_LA_FRASE
    "la frase de 4 palabras no tiene 3 puntos",   // LA_FRASE_DE_4_PALABRAS_NO_TIENE
    "«- _», sin símbolos y «Los míos» (!?): solo lo elegido; 16 con - y _ = %.0f bits",   // SIN_SIMBOLOS_Y_LOS_MIOS_SOLO_LO
    "la lista solo tiene %u palabras",   // LA_LISTA_SOLO_TIENE_PALABRAS
    "«%s» no tiene de 3 a 9 letras",   // NO_TIENE_DE_3_A_9_LETRAS
    "«%s» lleva algo que no es a-z",   // LLEVA_ALGO_QUE_NO_ES_A_Z
    "lista desordenada o repetida en «%s»",   // LISTA_DESORDENADA_O_REPETIDA_EN
    "«%s» no está en la lista",   // NO_ESTA_EN_LA_LISTA
    "salieron %d palabras (deberían ser 6)",   // SALIERON_PALABRAS_DEBERIAN_SER_6
    "no se pudo generar con mayúsculas y número",   // NO_SE_PUDO_GENERAR_CON
    "con mayúsculas y número salió «%s»",   // CON_MAYUSCULAS_Y_NUMERO_SALIO
    "dice que cabe en un sitio demasiado pequeño",   // DICE_QUE_CABE_EN_UN_SITIO
    "%u palabras; 6 palabras = %.0f bits",   // PALABRAS_6_PALABRAS_BITS
    "la lista tiene %u palabras (deben ser 2048: 11 bits cada una)",   // LA_LISTA_TIENE_PALABRAS_DEBEN
    "solo %.1f bits (deben ser 60 o más)",   // SOLO_BITS_DEBEN_SER_60_O_MAS
    "bits mal calculados: %.2f",   // BITS_MAL_CALCULADOS
    "no sale como Caballo.Puerta.Nube.Lento.Mar.27",   // NO_SALE_COMO_CABALLO_PUERTA_NUBE
    "lleva algo que no es letra, cifra o punto",   // LLEVA_ALGO_QUE_NO_ES_LETRA_CIFRA
    "con el modo «fácil» no sale igual",   // CON_EL_MODO_FACIL_NO_SALE_IGUAL
    "el modo «fácil» da otros bits",   // EL_MODO_FACIL_DA_OTROS_BITS
    "un modo desconocido no se arregla",   // UN_MODO_DESCONOCIDO_NO_SE
    "no da por buena Caballo.Puerta.Nube.Lento.Mar.27",   // NO_DA_POR_BUENA_CABALLO_PUERTA
    "no da por buena «Horse.Door.Cloud.Slow.Sea.27» (palabras de la lista inglesa)",   // NO_DA_POR_BUENA_HORSE_DOOR
    "las frases no usan la lista de palabras del idioma elegido",   // LAS_FRASES_NO_USAN_LA_LISTA_DEL
    "da por buena «%s»",   // DA_POR_BUENA
    "2048 palabras; 5 con mayúscula, puntos y 2 cifras = %.1f bits; solo letras, cifras y puntos",   // N_2048_PALABRAS_5_CON_MAYUSCULA
    "el TRNG no responde o se sale del rango",   // EL_TRNG_NO_RESPONDE_O_SE_SALE
    "reparto desigual en [0, %lu) dos veces seguidas: chi² = %.1f (límite %.1f)",   // REPARTO_DESIGUAL_EN_0_DOS_VECES
    "HOTP (RFC 4226) contador %u: %06lu",   // HOTP_RFC_4226_CONTADOR
    "no se pudo calcular (HMAC)",   // NO_SE_PUDO_CALCULAR_HMAC
    "TOTP (RFC 6238) en t = %llu: %08lu %08lu %08lu",   // TOTP_RFC_6238_EN_T
    "HOTP 10 de 10 y TOTP 18 de 18 (SHA-1, SHA-256 y SHA-512)",   // HOTP_10_DE_10_Y_TOTP_18_DE_18
    "base32 «%s» no da «%s»",   // BASE32_NO_DA
    "acepta un base32 que no vale (1, 0 o algo tras el =)",   // ACEPTA_UN_BASE32_QUE_NO_VALE_1_0
    "comprueba mal los secretos (al menos 80 bits)",   // COMPRUEBA_MAL_LOS_SECRETOS_AL
    "RFC 4648, con minúsculas y espacios; secretos de 80 bits o más",   // RFC_4648_CON_MINUSCULAS_Y
    "parado sigue contando: %lu ms",   // PARADO_SIGUE_CONTANDO_MS
    "vueltas o tiempo mal (%lu ms)",   // VUELTAS_O_TIEMPO_MAL_MS
    "reiniciar no lo deja a cero",   // REINICIAR_NO_LO_DEJA_A_CERO
    "65,4 s se escribe «%s»",   // N_65_4_S_SE_ESCRIBE
    "1 h 2 min 3 s se escribe «%s»",   // N_1_H_2_MIN_3_S_SE_ESCRIBE
    "marcha, pausa, vueltas y «01:05,4»",   // MARCHA_PAUSA_VUELTAS_Y_01_05_4
    "cuenta atrás mal",   // CUENTA_ATRAS_MAL
    "en pausa sigue bajando",   // EN_PAUSA_SIGUE_BAJANDO
    "suena antes de tiempo",   // SUENA_ANTES_DE_TIEMPO
    "no suena al llegar a cero",   // NO_SUENA_AL_LLEGAR_A_CERO
    "avisa dos veces",   // AVISA_DOS_VECES
    "reiniciar no vuelve a 5 s",   // REINICIAR_NO_VUELVE_A_5_S
    "falla al dar la vuelta millis()",   // FALLA_AL_DAR_LA_VUELTA_MILLIS
    "cuenta atrás, pausa y un solo aviso al llegar a cero",   // CUENTA_ATRAS_PAUSA_Y_UN_SOLO
    "Madrid 21-jun",   // MADRID_21_JUN
    "Madrid 21-dic",   // MADRID_21_DIC
    "Madrid 5-dic",   // MADRID_5_DIC
    "Ecuador 20-mar",   // ECUADOR_20_MAR
    "Sídney 15-ene",   // SIDNEY_15_ENE
    "%s: no sale el sol",   // NO_SALE_EL_SOL
    "%s: salida %.1f y puesta %.1f min UTC (deberían ser %.1f y %.1f)",   // SALIDA_Y_PUESTA_MIN_UTC_DEBERIAN
    "Tromsø en diciembre: falta la noche polar",   // TROMS_EN_DICIEMBRE_FALTA_LA
    "Tromsø en junio: falta el sol de medianoche",   // TROMS_EN_JUNIO_FALTA_EL_SOL_DE
    "Madrid 21-jun: 6:45 y 21:49 (hora de verano); noche polar y sol de medianoche",   // MADRID_21_JUN_6_45_Y_21_49_HORA
    "porcentaje de batería mal (4,2 V = 100 %%, 3,8 V = 40 %%, 3,27 V = 0 %%)",   // PORCENTAJE_DE_BATERIA_MAL_4_2_V
    "el porcentaje baja al subir la tensión",   // EL_PORCENTAJE_BAJA_AL_SUBIR_LA
    "%llu bytes se escriben «%s» (debería ser «%s»)",   // BYTES_SE_ESCRIBEN_DEBERIA_SER
    "batería: 3,8 V = 40 %%; tarjeta: «29,7 GB»",   // BATERIA_3_7_V_30_TARJETA_29_7_GB
    "un dado de 6 dio %lu",   // UN_DADO_DE_6_DIO
    "dado cargado dos veces seguidas: chi² = %.1f (límite 20,5)",   // DADO_CARGADO_DOS_VECES_SEGUIDAS
    "un dado de %lu dio %lu",   // UN_DADO_DE_DIO
    "la moneda no responde (TRNG)",   // LA_MONEDA_NO_RESPONDE_TRNG
    "moneda trucada dos veces seguidas: %d caras de 4000",   // MONEDA_TRUCADA_DOS_VECES
    "6000 dados (chi² %.1f) y %d caras de 4000",   // N_6000_DADOS_CHI_Y_CARAS_DE_4000
    "sin memoria",   // SIN_MEMORIA
    "no se pudo crear %s",   // NO_SE_PUDO_CREAR
    "no se pudo escribir %u bytes",   // NO_SE_PUDO_ESCRIBIR_BYTES
    "%u bytes ocupan %ld (deberían %llu)",   // BYTES_OCUPAN_DEBERIAN
    "%u bytes no vuelven iguales (%llu)",   // BYTES_NO_VUELVEN_IGUALES
    "%u tamaños (de 0 a 3 bloques y pico): cifrado por bloques de %u B y de vuelta, byte a byte",   // TAMANOS_DE_0_A_3_BLOQUES_Y_PICO
    "no se pudo escribir",   // NO_SE_PUDO_ESCRIBIR
    "se ve audio sin cifrar en la tarjeta",   // SE_VE_AUDIO_SIN_CIFRAR_EN_LA
    "dos archivos con el mismo audio salen iguales (¿nonce repetido?)",   // DOS_ARCHIVOS_CON_EL_MISMO_AUDIO
    "ni un trozo del audio en claro; el mismo audio dos veces sale distinto (sal y nonce nuevos)",   // NI_UN_TROZO_DEL_AUDIO_EN_CLARO
    "no se pudo leer",   // NO_SE_PUDO_LEER
    "un bit cambiado en un bloque",   // UN_BIT_CAMBIADO_EN_UN_BLOQUE
    "la cabecera cambiada (tipo)",   // LA_CABECERA_CAMBIADA_TIPO
    "la sal cambiada",   // LA_SAL_CAMBIADA
    "dos bloques cambiados de sitio",   // DOS_BLOQUES_CAMBIADOS_DE_SITIO
    "sin el último bloque (cortado)",   // SIN_EL_ULTIMO_BLOQUE_CORTADO
    "sin los dos últimos bloques",   // SIN_LOS_DOS_ULTIMOS_BLOQUES
    "un bloque repetido de más",   // UN_BLOQUE_REPETIDO_DE_MAS
    "otra DEK (otra bóveda)",   // OTRA_DEK_OTRA_BOVEDA
    "cortado a mitad de un bloque",   // CORTADO_A_MITAD_DE_UN_BLOQUE
    "no se pudo escribir la copia",   // NO_SE_PUDO_ESCRIBIR_LA_COPIA
    "se aceptó: %s",   // SE_ACEPTO
    "9 manipulaciones rechazadas (bit cambiado, cabecera, sal, bloques de sitio, cortado, de más, otra DEK)",   // N_9_MANIPULACIONES_RECHAZADAS_BIT
    "no se pudo escribir (a)",   // NO_SE_PUDO_ESCRIBIR_A
    "a medias: resultado %d, %llu bytes",   // A_MEDIAS_RESULTADO_BYTES
    "a medias: tras cerrarlo no se lee entero (%llu, marca %u)",   // A_MEDIAS_TRAS_CERRARLO_NO_SE_LEE
    "recuperar dos veces cambia el archivo (%d)",   // RECUPERAR_DOS_VECES_CAMBIA_EL
    "no se pudo escribir (c)",   // NO_SE_PUDO_ESCRIBIR_C
    "entre bloques: %d, %llu",   // ENTRE_BLOQUES
    "no se pudo escribir (d)",   // NO_SE_PUDO_ESCRIBIR_D
    "completo: %d, %llu",   // COMPLETO
    "no se pudo escribir (e)",   // NO_SE_PUDO_ESCRIBIR_E
    "no se pudo dañar (e)",   // NO_SE_PUDO_DANAR_E
    "bloque dañado: %d, %llu",   // BLOQUE_DANADO
    "no se pudo escribir (f)",   // NO_SE_PUDO_ESCRIBIR_F
    "media cabecera: %d",   // MEDIA_CABECERA
    "sin archivo: %d",   // SIN_ARCHIVO
    "no se pudo escribir (h)",   // NO_SE_PUDO_ESCRIBIR_H
    "de otra bóveda: %d, %llu",   // DE_OTRA_BOVEDA
    "a medias, entre bloques, completo, bloque dañado, sin cabecera, sin archivo, de otra bóveda: queda lo que descifra y un bloque final nuevo",   // A_MEDIAS_ENTRE_BLOQUES_COMPLETO
    "no se pudo sobrescribir (%u %%)",   // NO_SE_PUDO_SOBRESCRIBIR
    "tras sobrescribir no todo es cero (o cambió de tamaño)",   // TRAS_SOBRESCRIBIR_NO_TODO_ES
    "si la tarjeta falla una vez al sobrescribir uno largo, no repite ese trozo (no queda todo a cero)",   // SOBRE_FALLA_NO_REPITE
    "con la tarjeta fallando siempre al sobrescribir, no lo dice o no borra el archivo",   // SOBRE_FALLA_SIEMPRE
    "no se pudo escribir (2)",   // NO_SE_PUDO_ESCRIBIR_2
    "el borrado seguro no lo quita",   // EL_BORRADO_SEGURO_NO_LO_QUITA
    "borrar lo que ya no está debería valer",   // BORRAR_LO_QUE_YA_NO_ESTA_DEBERIA
    "toca algo fuera de /carpeta_segura",   // TOCA_ALGO_FUERA_DE_CARPETA
    "%ld bytes sobrescritos con ceros (comprobado) y borrado; fuera de /carpeta_segura no toca nada",   // BYTES_SOBRESCRITOS_CON_CEROS
    "1 s de audio: el byte %u es %02X (debería %02X)",   // N_1_S_DE_AUDIO_EL_BYTE_ES_DEBERIA
    "2 h: tamaños mal (%u, %u)",   // N_2_H_TAMANOS_MAL
    "RIFF/WAVE PCM 16 bits mono 16 kHz, byte a byte; 2 h = %u bytes",   // RIFF_WAVE_PCM_16_BITS_MONO_16
    "no se abre (%u bytes)",   // NO_SE_ABRE_BYTES
    "el .wav no sale bien (%d trozos, %llu bytes, error %d)",   // EL_WAV_NO_SALE_BIEN_TROZOS_BYTES
    "no se pudo alterar",   // NO_SE_PUDO_ALTERAR
    "con un bloque alterado no se para a tiempo (%d trozos)",   // CON_UN_BLOQUE_ALTERADO_NO_SE
    "abre una que no existe",   // ABRE_UNA_QUE_NO_EXISTE
    "cabecera y 3 bloques descifrados de uno en uno, byte a byte; con un bloque alterado se para ahí",   // CABECERA_Y_3_BLOQUES_DESCIFRADOS
    "el límite no es de 2 horas (o la copia para oír enseguida no es de 2 minutos)",   // EL_LIMITE_NO_ES_DE_2_HORAS
    "con %llu bytes libres: %u s (deberían %u)",   // CON_BYTES_LIBRES_S_DEBERIAN
    "las etiquetas ocupan más de lo calculado",   // LAS_ETIQUETAS_OCUPAN_MAS_DE_LO
    "1:59 sale «%s»",   // N_1_59_SALE
    "2:00 sale «%s»",   // N_2_00_SALE
    "2:00:00 sale «%s»",   // N_2_00_00_SALE
    "5:00 sale «%s»",   // N_5_00_SALE
    "duraciones mal",   // DURACIONES_MAL
    "2 h como mucho (%u bytes); con poco espacio, solo lo que quepa dejando %u MB libres; menos de %u s: no empieza",   // N_2_H_COMO_MUCHO_BYTES_CON_POCO
    "la continua no se quita (queda %u)",   // LA_CONTINUA_NO_SE_QUITA_QUEDA
    "un solo canal: pico %u",   // UN_SOLO_CANAL_PICO
    "saturado: %d (debería 32767)",   // SATURADO_DEBERIA_32767
    "al saturar da la vuelta (muestra %d = %d)",   // AL_SATURAR_DA_LA_VUELTA_MUESTRA
    "el volumen %u no sube",   // EL_VOLUMEN_NO_SUBE
    "volumen 0 no es silencio",   // VOLUMEN_0_NO_ES_SILENCIO
    "volumen máximo mal",   // VOLUMEN_MAXIMO_MAL
    "en el mismo búfer, mal",   // EN_EL_MISMO_BUFER_MAL
    "sensibilidades del micrófono mal",   // SENSIBILIDADES_DEL_MICROFONO_MAL
    "sin continua, un canal o los dos, sin salirse de 16 bits; volumen de 0 (silencio) a %u",   // SIN_CONTINUA_UN_CANAL_O_LOS_DOS
    "un tono de %.0f Hz (10000) sale con %d (debería estar entre %d y %d)",   // UN_TONO_DE_HZ_10000_SALE_CON
    "10 Hz → %d, 50 Hz → %d, 100 Hz → %d, 150 Hz → %d, 1 kHz → %d (de 10000): quita lo grave, deja la voz",   // N_10_HZ_50_HZ_100_HZ_150_HZ_1_KHZ
    "un tono de %.0f Hz con su muesca sale con %d (sin ella, %d): no se quita",   // UN_TONO_DE_HZ_CON_SU_MUESCA_SALE
    "la muesca de %.0f Hz baja un tono de %.0f Hz %.1f dB (debería menos de 1)",   // LA_MUESCA_DE_HZ_BAJA_UN_TONO_DE
    "con dos muescas (1000 y 3000 Hz) alguna no quita su tono",   // CON_DOS_MUESCAS_1000_Y_3000_HZ
    "sin muesca (0, 100 u 8000 Hz) el tono de %.0f Hz cambia",   // SIN_MUESCA_0_100_U_8000_HZ_EL
    "200, 1000, 2500 y 6000 Hz: su tono (10000) queda en %d o menos; a una octava pierde %.2f dB como mucho; dos a la vez, bien",   // N_200_1000_2500_Y_6000_HZ_SU_TONO
    "no calcula el espectro",   // NO_CALCULA_EL_ESPECTRO
    "con solo ruido ve un tono",   // CON_SOLO_RUIDO_VE_UN_TONO
    "no halla un tono fijo de 1234,5 Hz",   // NO_HALLA_UN_TONO_FIJO_DE_1234_5
    " (halla %.1f Hz, %.1f dB)",   // HALLA_HZ_DB
    "su muesca no lo quita",   // SU_MUESCA_NO_LO_QUITA
    " (sobresale %.1f dB; antes %.1f)",   // SOBRESALE_DB_ANTES
    "con dos tonos (700 y 4321 Hz) no los halla bien",   // CON_DOS_TONOS_700_Y_4321_HZ_NO
    " (halla %u: %.0f y %.0f Hz)",   // HALLA_Y_HZ
    "un tono que no sigue (solo 1 s) cuenta como zumbido",   // UN_TONO_QUE_NO_SIGUE_SOLO_1_S
    "solo ruido: nada; 1234,5 Hz: lo halla en %.1f Hz (sobresale %.0f dB y con su muesca %.1f); dos tonos, bien; uno que cambia, no",   // SOLO_RUIDO_NADA_1234_5_HZ_LO
    "sin datos debería dar 0",   // SIN_DATOS_DEBERIA_DAR_0
    "voz floja con golpes: nivel %u (debería ~1020-1300)",   // VOZ_FLOJA_CON_GOLPES_NIVEL
    "nivel %u: ganancia %u (debería %u)",   // NIVEL_GANANCIA_DEBERIA
    "la ganancia no se aplica bien",   // LA_GANANCIA_NO_SE_APLICA_BIEN
    "voz floja → nivel %u, ganancia ×%u (como mucho ×8, nunca baja); los golpes sueltos no cuentan",   // VOZ_FLOJA_NIVEL_GANANCIA_COMO
    "acepta una copia vacía",   // ACEPTA_UNA_COPIA_VACIA
    "la copia acepta una de más de 2 min",   // ACEPTA_UNA_DE_MAS_DE_2_MIN
    "no se prepara",   // NO_SE_PREPARA
    "bloques mal",   // BLOQUES_MAL
    "al empezar no está nada",   // AL_EMPEZAR_NO_ESTA_NADA
    "no descifra primero lo que va a sonar",   // NO_DESCIFRA_PRIMERO_LO_QUE_VA_A
    "no se da por entera",   // NO_SE_DA_POR_ENTERA
    "entera: no se puede oír de un tirón",   // ENTERA_NO_SE_PUEDE_OIR_DE_UN
    "el final, mal",   // EL_FINAL_MAL
    "no respeta el máximo",   // NO_RESPETA_EL_MAXIMO
    "pasa por encima de un bloque sin descifrar",   // PASA_POR_ENCIMA_DE_UN_BLOQUE_SIN
    "da sonido de un bloque sin descifrar",   // DA_SONIDO_DE_UN_BLOQUE_SIN
    "al final no vuelve a por lo que falta",   // AL_FINAL_NO_VUELVE_A_POR_LO_QUE
    "con un múltiplo del bloque, el último vacío no cuenta",   // CON_UN_MULTIPLO_DEL_BLOQUE_EL
    "primero el bloque que suena y los siguientes, luego los de antes; solo se oye lo ya descifrado",   // PRIMERO_EL_BLOQUE_QUE_SUENA_Y
    "sin memoria para la copia",   // SIN_MEMORIA_PARA_LA_COPIA
    "no termina de llenarse (%d, %u bloques)",   // NO_TERMINA_DE_LLENARSE_BLOQUES
    "lo descifrado en la copia no es el audio que se grabó",   // LO_DESCIFRADO_EN_LA_COPIA_NO_ES
    "con un bloque alterado no se para ahí (%d, %d pasos)",   // CON_UN_BLOQUE_ALTERADO_NO_SE_2
    "llena una copia de otro tamaño",   // LLENA_UNA_COPIA_DE_OTRO_TAMANO
    "6 bloques en orden 3-4-5-0-1-2 (primero lo que suena), cada byte bien; con un bloque alterado se para ahí y no se oye",   // N_6_BLOQUES_EN_ORDEN_3_4_5_0_1_2
    "el bloque %lu no se pudo escribir ni a la 2.ª vez: la tarjeta falla seguido (no fue puntual)",   // EL_BLOQUE_NO_SE_PUDO_ESCRIBIR_NI
    "no se pudo cerrar el archivo (sincronizar)",   // NO_SE_PUDO_CERRAR_EL_ARCHIVO
    "no se pudo leer por trozos",   // NO_SE_PUDO_LEER_POR_TROZOS
    "%lu bytes leídos no son los escritos",   // BYTES_LEIDOS_NO_SON_LOS_ESCRITOS
    "al final del archivo lee de más o de menos",   // AL_FINAL_DEL_ARCHIVO_LEE_DE_MAS
    "escribir en medio o recortar no sale bien",   // ESCRIBIR_EN_MEDIO_O_RECORTAR_NO
    "lee a %lu KB/s (hacen falta 200 para escuchar sin tirones)",   // LEE_A_KB_S_HACEN_FALTA_200_PARA
    "escribe a %lu KB/s (hacen falta 40 para grabar)",   // ESCRIBE_A_KB_S_HACEN_FALTA_40
    "256 KB por bloques de 8 KB: lee a %lu KB/s y escribe a %lu KB/s; cada byte en su sitio%s",   // N_256_KB_POR_BLOQUES_DE_8_KB_LEE_A
    " (un fallo puntual de la tarjeta: a la 2.ª, bien)",   // UN_FALLO_PUNTUAL_DE_LA_TARJETA_A
    "256 KB por bloques de 8 KB, en desorden: cada byte en su sitio; final, escribir en medio y recortar%s",   // N_256_KB_POR_BLOQUES_DE_8_KB_EN
    " (un fallo puntual: a la 2.ª, bien)",   // UN_FALLO_PUNTUAL_A_LA_2_BIEN
    "con un fallo a medias %s (repetidas %lu, %lu bytes, %lu mal)",   // CON_UN_FALLO_A_MEDIAS_REPETIDAS
    "el archivo no queda exacto",   // EL_ARCHIVO_NO_QUEDA_EXACTO
    "con dos fallos seguidos no avisa del error",   // CON_DOS_FALLOS_SEGUIDOS_NO_AVISA
    "tras dos fallos seguidos se pierde lo de antes (quedan %ld bytes)",   // TRAS_DOS_FALLOS_SEGUIDOS_SE
    "fallos simulados: uno a medias se repite (archivo exacto); dos seguidos avisan del error sin perder lo de antes",   // FALLOS_SIMULADOS_UNO_A_MEDIAS_SE
    "acepta una capacidad que no es potencia de 2",   // ACEPTA_UNA_CAPACIDAD_QUE_NO_ES
    "más lleno que su capacidad",   // MAS_LLENO_QUE_SU_CAPACIDAD
    "sale desordenado en la vuelta %d",   // SALE_DESORDENADO_EN_LA_VUELTA
    "lleno: acepta de más",   // LLENO_ACEPTA_DE_MAS
    "vacío: da de más",   // VACIO_DA_DE_MAS
    "%u bytes en orden, con la vuelta de los contadores; lleno y vacío",   // BYTES_EN_ORDEN_CON_LA_VUELTA_DE
    "con hora: «%s»",   // CON_HORA
    "sin hora: «%s»",   // SIN_HORA
    "el índice de grabaciones no vuelve igual",   // EL_INDICE_DE_GRABACIONES_NO
    "una grabación de antes (sin nivel) no se lee bien",   // UNA_GRABACION_DE_ANTES_SIN_NIVEL
    "«Grabación 7 dic 18:05» o «Grabación 3» sin hora; el índice cifrado (nombre, fecha, duración, estado, nivel) de ida y vuelta",   // GRABACION_7_DIC_18_05_O
    "no se pudo borrar %s",   // NO_SE_PUDO_BORRAR_2
    "carpeta de prueba borrada",   // CARPETA_DE_PRUEBA_BORRADA
    "nombre de la red: «%s»",   // NOMBRE_DE_LA_RED
    "clave del Wi-Fi mal formada",   // CLAVE_DEL_WI_FI_MAL_FORMADA
    "contraseña web mal formada",   // CONTRASENA_WEB_MAL_FORMADA
    "no acepta «%s»",   // NO_ACEPTA
    "0/1/8 no valen por o/l/b",   // N_0_1_8_NO_VALEN_POR_O_L_B
    "acepta «%s»",   // ACEPTA
    "red, clave del Wi-Fi (5 palabras, 61 bits) y contraseña web (80 bits) bien formadas",   // RED_WI_FI_WPA2_100_BITS_Y
    "código: «%s»",   // CODIGO_2
    "código (todo unos): «%s»",   // CODIGO_TODO_UNOS
    "el generador aleatorio no responde",   // EL_GENERADOR_ALEATORIO_NO
    "ida y vuelta mal",   // IDA_Y_VUELTA_MAL
    "acepta bits de relleno",   // ACEPTA_BITS_DE_RELLENO
    "acepta un código mal escrito",   // ACEPTA_UN_CODIGO_MAL_ESCRITO
    "128 bits en 26 letras, ida y vuelta (50 al azar)",   // N_128_BITS_EN_26_LETRAS_IDA_Y
    "QR del Wi-Fi: «%s»",   // QR_DEL_WI_FI
    "QR del Wi-Fi: no escapa ; , : \" \\",   // QR_DEL_WI_FI_NO_ESCAPA
    "la clave del Wi-Fi más larga no cabe en el QR",   // LA_CLAVE_MAS_LARGA_NO_CABE_QR
    "no avisa si no cabe",   // NO_AVISA_SI_NO_CABE
    "QR de la página (https): «%s»",   // QR_DE_LA_PAGINA_HTTPS
    "QR de la página (http): «%s»",   // QR_DE_LA_PAGINA_HTTP
    "la dirección para escribir a mano no es la buena",   // LA_DIRECCION_PARA_ESCRIBIR_A
    "Wi-Fi %u y página %u caracteres con http (uno más con https; el código, tras #: no viaja en la petición)",   // WI_FI_Y_PAGINA_CARACTERES_CON
    "«%s» no vuelve",   // NO_VUELVE
    "500 bytes al azar no vuelven igual",   // N_500_BYTES_AL_AZAR_NO_VUELVEN
    "los 7 vectores de la RFC 4648 y 500 bytes al azar",   // LOS_7_VECTORES_DE_LA_RFC_4648_Y
    "no lee una cabecera buena",   // NO_LEE_UNA_CABECERA_BUENA
    "no admite espacios",   // NO_ADMITE_ESPACIOS
    "128 bits en hexadecimal; nada de cookies (sin CSRF)",   // N_128_BITS_EN_HEXADECIMAL_NADA_DE
    "sin abrir no da «ninguna»",   // SIN_ABRIR_NO_DA_NINGUNA
    "acepta otro código",   // ACEPTA_OTRO_CODIGO
    "caduca antes de 5 min",   // CADUCA_ANTES_DE_5_MIN
    "usarla no renueva los 5 min",   // USARLA_NO_RENUEVA_LOS_5_MIN
    "caduca antes (renovada)",   // CADUCA_ANTES_RENOVADA
    "no caduca a los 5 min",   // NO_CADUCA_A_LOS_5_MIN
    "tras caducar sigue abierta",   // TRAS_CADUCAR_SIGUE_ABIERTA
    "el código no se borra al caducar",   // EL_CODIGO_NO_SE_BORRA_AL_CADUCAR
    "«Salir» no la cierra",   // SALIR_NO_LA_CIERRA
    "5 min sin uso (cada petición los renueva) y también cuando millis() da la vuelta",   // N_5_MIN_SIN_USO_CADA_PETICION_LOS
    "se apaga antes de 10 min",   // SE_APAGA_ANTES_DE_10_MIN
    "no se apaga a los 10 min sin uso",   // NO_SE_APAGA_A_LOS_10_MIN_SIN_USO
    "se apaga antes de 30 min",   // SE_APAGA_ANTES_DE_30_MIN
    "pasa de 30 min",   // PASA_DE_30_MIN
    "tiempo que queda (al empezar)",   // TIEMPO_QUE_QUEDA_AL_EMPEZAR
    "tiempo que queda (al final)",   // TIEMPO_QUE_QUEDA_AL_FINAL
    "10 min sin uso y 30 min como mucho (también cuando millis() da la vuelta)",   // N_10_MIN_SIN_USO_Y_30_MIN_COMO
    "en 4 líneas: %d saltos",   // EN_4_LINEAS_SALTOS
    "SHA-256 en 32 pares AB:CD como la enseña el navegador (4 líneas en la pantalla)",   // SHA_256_EN_32_PARES_AB_CD_COMO
    "crear: %d",   // CREAR
    "lista: %d",   // LISTA
    "lista mal (orden o colores)",   // LISTA_MAL_ORDEN_O_COLORES
    "la lista lleva el texto entero",   // LA_LISTA_LLEVA_EL_TEXTO_ENTERO
    "ver: %d",   // VER
    "acepta una nota vacía",   // ACEPTA_UNA_NOTA_VACIA
    "acepta 4001 letras (%d)",   // ACEPTA_4001_LETRAS
    "JSON roto: %d",   // JSON_ROTO
    "cambia una que no existe",   // CAMBIA_UNA_QUE_NO_EXISTE
    "ver inexistente",   // VER_INEXISTENTE
    "cambiar: %d",   // CAMBIAR
    "el cambio no queda (o el color 9 se acepta)",   // EL_CAMBIO_NO_QUEDA_O_EL_COLOR_9
    "borrar: %d",   // BORRAR_2
    "ruta inexistente: %d",   // RUTA_INEXISTENTE
    "crear, lista (en orden y sin el texto), ver, cambiar, borrar y 6 errores",   // CREAR_LISTA_EN_ORDEN_Y_SIN_EL
    "deja repetir el usuario (%d)",   // DEJA_REPETIR_EL_USUARIO
    "acepta sin web",   // ACEPTA_SIN_WEB
    "acepta sin usuario ni contraseña",   // ACEPTA_SIN_USUARIO_NI_CONTRASENA
    "¡la lista lleva contraseñas!",   // LA_LISTA_LLEVA_CONTRASENAS
    "no agrupa por web",   // NO_AGRUPA_POR_WEB
    "el cambio no queda",   // EL_CAMBIO_NO_QUEDA
    "al cambiarla desde la web, la antigua no va a «Contraseñas antiguas»",   // AL_CAMBIARLA_DESDE_LA_WEB_LA
    "crear, sin repetir usuario, lista agrupada SIN contraseñas, ver, cambiar (la antigua, al historial) y borrar",   // CREAR_SIN_REPETIR_USUARIO_LISTA
    "añadir archivo",   // ANADIR_ARCHIVO
    "%s no pide guardar (%d)",   // NO_PIDE_GUARDAR
    "deshacer %s no lo deja igual",   // DESHACER_NO_LO_DEJA_IGUAL
    "añadir archivo 2",   // ANADIR_ARCHIVO_2
    "deshacer un archivo nuevo",   // DESHACER_UN_ARCHIVO_NUEVO
    "los 9 cambios posibles vuelven a dejar la base de datos idéntica (SHA-256)",   // LOS_9_CAMBIOS_POSIBLES_VUELVEN_A
    "cabecera (¿la marca BOM?)",   // CABECERA_LA_MARCA_BOM
    "comillas, comas o saltos de línea dentro de un campo",   // COMILLAS_COMAS_O_SALTOS_DE_LINEA
    "línea en blanco o campo vacío al final",   // LINEA_EN_BLANCO_O_CAMPO_VACIO_AL
    "última fila sin salto",   // ULTIMA_FILA_SIN_SALTO
    "lee de más",   // LEE_DE_MAS
    "no ve unas comillas sin cerrar",   // NO_VE_UNAS_COMILLAS_SIN_CERRAR
    "«a,b,» al final: %u campos",   // A_B_AL_FINAL_CAMPOS
    "BOM, \\r\\n, comillas con comas, \"\" y saltos de línea, filas vacías y archivo cortado",   // BOM_R_N_COMILLAS_CON_COMAS_Y
    "importar: %d",   // IMPORTAR
    "resumen: %d filas, %d nuevas, %d repetidas, %d distintas, %d vacías, %d largas",   // RESUMEN_FILAS_NUEVAS_REPETIDAS
    "añade de más o faltan avisos",   // ANADE_DE_MAS_O_FALTAN_AVISOS
    "los campos de una fila no quedan bien",   // LOS_CAMPOS_DE_UNA_FILA_NO_QUEDAN
    "el nombre no se guarda",   // EL_NOMBRE_NO_SE_GUARDA
    "¡ha pisado una contraseña que ya estaba!",   // HA_PISADO_UNA_CONTRASENA_QUE_YA
    "importa dos veces",   // IMPORTA_DOS_VECES
    "acepta un CSV que no es de Google",   // ACEPTA_UN_CSV_QUE_NO_ES_DE
    "acepta un CSV cortado",   // ACEPTA_UN_CSV_CORTADO
    "un CSV malo cambia la bóveda",   // UN_CSV_MALO_CAMBIA_LA_BOVEDA
    "la cabecera de Firefox no vale",   // LA_CABECERA_DE_FIREFOX_NO_VALE
    "2 nuevas, 1 repetida, 2 con otra contraseña (sin tocar), 1 vacía y 1 demasiado larga",   // N_2_NUEVAS_1_REPETIDA_2_CON_OTRA
    "una contraseña nueva desde la web no es «mía»",   // UNA_CONTRASENA_NUEVA_DESDE_LA
    "importar: %d nuevas y %d repetidas (deben ser 2 y 1)",   // IMPORTAR_NUEVAS_Y_REPETIDAS
    "lo importado no va a «Google», o lo que ya estaba en «Mías» se repite",   // LO_IMPORTADO_NO_VA_A_GOOGLE_O_LO
    "importar otra vez: %d nuevas, %d repetidas y %d cambiadas (deben ser 1, 2 y 1)",   // IMPORTAR_OTRA_VEZ_NUEVAS
    "al importar otra vez, repite o pisa contraseñas",   // AL_IMPORTAR_OTRA_VEZ_REPITE_O
    "la lista de la web no separa los dos grupos",   // LA_LISTA_DE_LA_WEB_NO_SEPARA_LOS
    "al editarla, una de Google cambia de grupo",   // AL_EDITARLA_UNA_DE_GOOGLE_CAMBIA
    "«Pasar a Mis contraseñas» no funciona",   // PASAR_A_MIS_CONTRASENAS_NO
    "«Borrar todas las de Google» toca las mías o deja alguna de Google",   // BORRAR_TODAS_LAS_DE_GOOGLE_TOCA
    "deshacer el borrado no lo deja todo igual",   // DESHACER_EL_BORRADO_NO_LO_DEJA
    "importa a «Google» sin repetir (ni lo de «Mías»); al reimportar, solo lo nuevo; editar no cambia el grupo; «Pasar a Mis contraseñas»; borrar y deshacer",   // IMPORTA_A_GOOGLE_SIN_REPETIR
    "las opciones de por defecto no llegan bien al navegador (%d)",   // LAS_OPCIONES_DE_POR_DEFECTO_NO
    "no genera (%d): %s",   // NO_GENERA
    "con 16, abc, 123, «- _» y sin parecidos sale una que no vale (%u caracteres)",   // CON_16_ABC_123_Y_SIN_PARECIDOS
    "las opciones del navegador no se recuerdan en la bóveda",   // LAS_OPCIONES_DEL_NAVEGADOR_NO_SE
    "dos veces seguidas sale la misma",   // DOS_VECES_SEGUIDAS_SALE_LA_MISMA
    "con «Los míos» = «a!?b 1» no salen solo ! y ? (%d)",   // CON_LOS_MIOS_A_B_1_NO_SALEN_SOLO
    "Los míos",   // LOS_MIOS
    "«Los míos» sin signos válidos no avisa (%d)",   // LOS_MIOS_SIN_SIGNOS_VALIDOS_NO
    "acepta datos rotos (%d)",   // ACEPTA_DATOS_ROTOS
    "un largo de 500 (o sin letras ni números) no se arregla",   // UN_LARGO_DE_500_O_SIN_LETRAS_NI
    "¡generar ha guardado algo en las contraseñas!",   // GENERAR_HA_GUARDADO_ALGO_EN_LAS
    "16 con abc, 123 y - _ (sin parecidos), siempre distinta; «Los míos» = !?; se recuerdan las opciones",   // N_16_CON_ABC_123_Y_SIN_PARECIDOS
    "no lee una subida buena (%s)",   // NO_LEE_UNA_SUBIDA_BUENA
    "acepta una subida mala",   // ACEPTA_UNA_SUBIDA_MALA
    "límite de 64 KB mal",   // LIMITE_DE_64_KB_MAL
    "no añade al índice",   // NO_ANADE_AL_INDICE
    "acepta un id raro",   // ACEPTA_UN_ID_RARO
    "lista mal (orden, tamaño, o enseña el id de la tarjeta)",   // LISTA_MAL_ORDEN_TAMANO_O_ENSENA
    "borrar: no dice qué archivo quitar de la tarjeta",   // BORRAR_NO_DICE_QUE_ARCHIVO
    "Content-Disposition: %s",   // CONTENT_DISPOSITION
    "nombre, .txt/.md/.csv, 64 KB, UTF-8 sin ceros; índice en orden y sin el id de la tarjeta",   // NOMBRE_TXT_MD_CSV_64_KB_UTF_8
    "lista mal (%d, %u): ¿sale la que se está grabando?",   // LISTA_MAL_SALE_LA_QUE_SE_ESTA
    "orden, duración, «recuperada» mal, o enseña el id de la tarjeta",   // ORDEN_DURACION_RECUPERADA_MAL_O
    "Content-Disposition del .wav: %s",   // CONTENT_DISPOSITION_DEL_WAV
    "la más nueva primero, con su duración; sin las que se están grabando ni el id de la tarjeta",   // LA_MAS_NUEVA_PRIMERO_CON_SU
    "añadir",   // ANADIR
    "una bóveda nueva no empieza en http",   // UNA_BOVEDA_NUEVA_NO_EMPIEZA_EN
    "ida y vuelta mal (%d)",   // IDA_Y_VUELTA_MAL_2
    "volver a http no se guarda bien",   // VOLVER_A_HTTP_NO_SE_GUARDA_BIEN
    "acepta un id de archivo raro o repetido, o un certificado que no es base64",   // ACEPTA_UN_ID_DE_ARCHIVO_RARO_O
    "no lee la versión 3",   // NO_LEE_LA_VERSION_3
    "abre una versión más nueva",   // ABRE_UNA_VERSION_MAS_NUEVA
    "la versión 3 no empieza en http",   // LA_VERSION_3_NO_EMPIEZA_EN_HTTP
    "versión %d: archivos, certificado y http/https de ida y vuelta; lee la 3; no abre la %d",   // VERSION_ARCHIVOS_CERTIFICADO_Y
    "no lee la contraseña web (con mayúsculas, espacios y guiones)",   // NO_LEE_LA_CONTRASENA_WEB_CON
    "da por buena una contraseña sin el formato (o deja algo escrito)",   // DA_POR_BUENA_UNA_CONTRASENA_SIN
    "no lee el código del QR",   // NO_LEE_EL_CODIGO_DEL_QR
    "acepta un código QR cortado",   // ACEPTA_UN_CODIGO_QR_CORTADO
    "no rechaza «%s»",   // NO_RECHAZA
    "respuesta al entrar mal: %.80s",   // RESPUESTA_AL_ENTRAR_MAL
    "(nada)",   // NADA
    "2 de 10",   // N_2_DE_10
    "respuesta a un fallo mal",   // RESPUESTA_A_UN_FALLO_MAL
    "la espera de 4,2 s no sale como 5 s",   // LA_ESPERA_DE_4_2_S_NO_SALE_COMO
    "la espera de 15 min no sale en minutos",   // LA_ESPERA_DE_15_MIN_NO_SALE_EN
    "contraseña y código QR leídos; 6 cuerpos raros rechazados; respuestas 200, 401 y 429",   // CONTRASENA_Y_CODIGO_QR_LEIDOS_6
    "falta la página, su código o su estilo",   // FALTA_LA_PAGINA_SU_CODIGO_O_SU
    "sirve algo que no es de la página",   // SIRVE_ALGO_QUE_NO_ES_DE_LA
    "etiqueta %s sin cerrar",   // ETIQUETA_SIN_CERRAR
    "un %s sin autocomplete=\"off\" (posición %u)",   // UN_SIN_AUTOCOMPLETE_OFF_POSICION
    "falta %s",   // FALTA
    "la página lleva «%s»",   // LA_PAGINA_LLEVA
    "el código usa «%s»",   // EL_CODIGO_USA
    "las peticiones no van con no-store y sin credenciales",   // LAS_PETICIONES_NO_VAN_CON_NO
    "%d campos con autocompletado desactivado; 3 contraseñas ocultas; sin formularios, código en línea ni almacenamiento (%u + %u + %u bytes)",   // CAMPOS_CON_AUTOCOMPLETADO
    "solo %d campos: ¿ha cambiado la página?",   // SOLO_CAMPOS_HA_CAMBIADO_LA
    "sin conexión (socket, errno %d)",   // SIN_CONEXION_SOCKET_ERRNO
    "no conecta por http (errno %d)",   // NO_CONECTA_POR_HTTP_ERRNO
    "sin memoria para la conexión",   // SIN_MEMORIA_PARA_LA_CONEXION
    "no conecta por HTTPS (mbedTLS -0x%04X, verificación 0x%X)",   // NO_CONECTA_POR_HTTPS_MBEDTLS_0X
    "cabeceras demasiado largas",   // CABECERAS_DEMASIADO_LARGAS
    "el T-Deck cerró la conexión",   // EL_T_DECK_CERRO_LA_CONEXION
    "error al leer (%d)",   // ERROR_AL_LEER
    "respuesta sin Content-Length",   // RESPUESTA_SIN_CONTENT_LENGTH
    "Content-Length raro",   // CONTENT_LENGTH_RARO
    "sin memoria para la respuesta",   // SIN_MEMORIA_PARA_LA_RESPUESTA_2
    "sin respuesta en 60 s",   // SIN_RESPUESTA_EN_60_S
    "sin navegador",   // SIN_NAVEGADOR
    "sin respuesta: %s",   // SIN_RESPUESTA
    "no hay memoria para el navegador de prueba",   // NO_HAY_MEMORIA_PARA_EL_NAVEGADOR
    "no sale el certificado en PEM",   // NO_SALE_EL_CERTIFICADO_EN_PEM
    "no se pudo lanzar el navegador de prueba (RAM interna)",   // NO_SE_PUDO_LANZAR_EL_NAVEGADOR
    "no hay memoria",   // NO_HAY_MEMORIA
    "no se pudo crear el certificado",   // NO_SE_PUDO_CREAR_EL_CERTIFICADO
    "no se pudo crear el segundo",   // NO_SE_PUDO_CREAR_EL_SEGUNDO
    "¡dos certificados iguales!",   // DOS_CERTIFICADOS_IGUALES
    "acepta una clave que no es la de su certificado",   // ACEPTA_UNA_CLAVE_QUE_NO_ES_LA_DE
    "no sale en PEM",   // NO_SALE_EN_PEM
    "no se valida para %s (mbedTLS -0x%04X, 0x%X)",   // NO_SE_VALIDA_PARA_MBEDTLS_0X_0X
    "¡se valida también para otra dirección!",   // SE_VALIDA_TAMBIEN_PARA_OTRA
    "no vuelve igual de la base de datos (base64)",   // NO_VUELVE_IGUAL_DE_LA_BASE_DE
    "P-256 para %s (%u bytes; creado en %u ms); dos distintos; se valida solo y no vale para otra dirección",   // P_256_PARA_BYTES_CREADO_EN_MS
    "el Wi-Fi o el generador ya estaban encendidos",   // EL_WI_FI_O_EL_GENERADOR_YA
    "el Wi-Fi está ocupado (tiempo u hora): repite en un momento",   // EL_WI_FI_ESTA_OCUPADO_TIEMPO_U
    "no se pudo sembrar el generador con el TRNG",   // NO_SE_PUDO_SEMBRAR_EL_GENERADOR
    "con la radio encendida no da bytes (o da dos veces lo mismo)",   // CON_LA_RADIO_ENCENDIDA_NO_DA
    "¡con la radio encendida y sin el generador sigue dando bytes!",   // CON_LA_RADIO_ENCENDIDA_Y_SIN_EL
    "al apagar la radio, el TRNG no vuelve",   // AL_APAGAR_LA_RADIO_EL_TRNG_NO
    "el generador sigue armado",   // EL_GENERADOR_SIGUE_ARMADO
    "sembrado con el TRNG antes de la radio; con ella encendida da bytes nuevos; desarmado, se niega; después vuelve el TRNG",   // SEMBRADO_CON_EL_TRNG_ANTES_DE_LA
    "la memoria de mbedTLS no ha vuelto a la RAM interna",   // LA_MEMORIA_DE_MBEDTLS_NO_HA
    "tras apagar, un HMAC de mbedTLS falla (mbedTLS -0x%04X)",   // TRAS_APAGAR_UN_HMAC_DE_MBEDTLS
    "encendido a medias (generador %d, radio %d, servidor %d)",   // ENCENDIDO_A_MEDIAS_GENERADOR
    "el certificado no se guardó en la bóveda (de prueba)",   // EL_CERTIFICADO_NO_SE_GUARDO_EN
    "la memoria de mbedTLS no va donde debe (grandes a la PSRAM: %d)",   // LA_MEMORIA_DE_MBEDTLS_NO_VA
    "; búferes grandes de mbedTLS en la PSRAM",   // BUFERES_GRANDES_DE_MBEDTLS_EN_LA
    "la página: %s",   // LA_PAGINA
    "la página no llega entera",   // LA_PAGINA_NO_LLEGA_ENTERA
    "falta %s: %s",   // FALTA_2
    "falta la política de seguridad (CSP)",   // FALTA_LA_POLITICA_DE_SEGURIDAD
    "/nada no da 404: %s",   // NADA_NO_DA_404
    "por HTTPS con el certificado validado; %u bytes; no-store, CSP, nosniff, sin Referer, sin marcos",   // POR_HTTPS_CON_EL_CERTIFICADO
    "sin código: %s",   // SIN_CODIGO
    "con un código inventado: %s",   // CON_UN_CODIGO_INVENTADO
    "guardar sin entrar: %s",   // GUARDAR_SIN_ENTRAR
    "sin entrar, ni leer ni guardar: 401",   // SIN_ENTRAR_NI_LEER_NI_GUARDAR
    "contraseña mal: %s",   // CONTRASENA_MAL
    "no hace esperar tras el fallo: %s",   // NO_HACE_ESPERAR_TRAS_EL_FALLO
    "la espera contó como otro intento",   // LA_ESPERA_CONTO_COMO_OTRO
    "¡ha cambiado tu contador de la NVS!",   // HA_CAMBIADO_TU_CONTADOR_DE_LA
    "401 con «fallos: 1»; el siguiente intento, 429 (espera %u ms); tu contador no cambia",   // N_401_CON_FALLOS_1_EL_SIGUIENTE
    "no hay código QR",   // NO_HAY_CODIGO_QR
    "con el QR: %s",   // CON_EL_QR
    "dentro, /api/estado: %s",   // DENTRO_API_ESTADO
    "¡el código QR vale dos veces! (%d)",   // EL_CODIGO_QR_VALE_DOS_VECES
    "la pantalla no enseña un código nuevo",   // LA_PANTALLA_NO_ENSENA_UN_CODIGO
    "entra con el código; usado otra vez, 401; en la pantalla sale uno nuevo",   // ENTRA_CON_EL_CODIGO_USADO_OTRA
    "con la contraseña web: %s",   // CON_LA_CONTRASENA_WEB
    "la sesión de antes sigue valiendo: %s",   // LA_SESION_DE_ANTES_SIGUE
    "dentro: %s",   // DENTRO
    "entrar bien no pone los fallos a 0",   // ENTRAR_BIEN_NO_PONE_LOS_FALLOS_A
    "entra (PBKDF2 en la tarea de fondo); una sesión a la vez: la de antes ya no vale",   // ENTRA_PBKDF2_EN_LA_TAREA_DE
    "crear: %s",   // CREAR_2
    "la lista: %s",   // LA_LISTA
    "ver: %s",   // VER_2
    "cambiar: %s",   // CAMBIAR_2
    "en el T-Deck no está la nota cambiada",   // EN_EL_T_DECK_NO_ESTA_LA_NOTA
    "¡la nota está sin cifrar en la tarjeta (o no se puede leer)!",   // LA_NOTA_ESTA_SIN_CIFRAR_EN_LA
    "borrar: %s",   // BORRAR_3
    "la nota que se queda: %s",   // LA_NOTA_QUE_SE_QUEDA
    "crear, lista (sin el texto), ver, cambiar y borrar; guardado cifrado en la tarjeta",   // CREAR_LISTA_SIN_EL_TEXTO_VER
    "repetida no da 409: %s",   // REPETIDA_NO_DA_409
    "la lista (¿lleva la contraseña?): %s",   // LA_LISTA_LLEVA_LA_CONTRASENA
    "¡la contraseña está sin cifrar en la tarjeta (o no se puede leer)!",   // LA_CONTRASENA_ESTA_SIN_CIFRAR_EN
    "crear, repetida (409), lista SIN contraseñas y ver; cifrada en la tarjeta",   // CREAR_REPETIDA_409_LISTA_SIN
    "acepta un .exe: %s",   // ACEPTA_UN_EXE
    "subir: %s",   // SUBIR
    "no está en el índice",   // NO_ESTA_EN_EL_INDICE
    "no está en la tarjeta",   // NO_ESTA_EN_LA_TARJETA
    "¡el archivo (o su nombre) está sin cifrar en la tarjeta!",   // EL_ARCHIVO_O_SU_NOMBRE_ESTA_SIN
    "bajar: %s",   // BAJAR
    "borrado, pero sigue en la tarjeta o en el índice",   // BORRADO_PERO_SIGUE_EN_LA_TARJETA
    "un .exe no; subir «prueba ñ.txt», cifrado con un nombre al azar; bajarlo igual; borrarlo de la tarjeta",   // UN_EXE_NO_SUBIR_PRUEBA_N_TXT
    "importar: %s",   // IMPORTAR_2
    "no están las dos contraseñas importadas",   // NO_ESTAN_LAS_DOS_CONTRASENAS
    "¡sin cifrar en la tarjeta!",   // SIN_CIFRAR_EN_LA_TARJETA
    "importarlo otra vez duplica: %s",   // IMPORTARLO_OTRA_VEZ_DUPLICA
    "2 nuevas (una con comas entre comillas); otra vez, 0 nuevas y 2 repetidas; cifradas en la tarjeta",   // N_2_NUEVAS_UNA_CON_COMAS_ENTRE
    "sin memoria para la prueba (%u B en la PSRAM)",   // SIN_MEMORIA_PARA_LA_PRUEBA_B_EN
    "no da 413: %s",   // NO_DA_413
    "después: %s",   // DESPUES
    "más de 16 KB: 413 sin guardarlo; después sigue funcionando",   // MAS_DE_16_KB_413_SIN_GUARDARLO
    "la bóveda de prueba no se abre",   // LA_BOVEDA_DE_PRUEBA_NO_SE_ABRE
    "tras el reinicio: %u notas, %u contraseñas, %u archivos, certificado %s",   // TRAS_EL_REINICIO_NOTAS
    "sí",   // SI
    "no",   // NO_MINUSCULA
    "1 nota, 3 contraseñas y el certificado siguen ahí, leídos de la tarjeta",   // N_1_NOTA_3_CONTRASENAS_Y_EL
    "salir: %s",   // SALIR
    "tras salir sigue dentro: %s",   // TRAS_SALIR_SIGUE_DENTRO
    "volver a entrar: %s",   // VOLVER_A_ENTRAR
    "la sesión no caduca: %s",   // LA_SESION_NO_CADUCA
    "salir cierra la sesión; 5 min sin usarla, caduca",   // SALIR_CIERRA_LA_SESION_5_MIN_SIN
    "el fallo %u no da 403: %s",   // EL_FALLO_NO_DA_403
    "Transferir no se para",   // TRANSFERIR_NO_SE_PARA
    "no avisa de que se pasó el límite",   // NO_AVISA_DE_QUE_SE_PASO_EL
    "¡en la prueba ha bloqueado tu T-Deck!",   // EN_LA_PRUEBA_HA_BLOQUEADO_TU_T
    "parado, pero la radio o el generador siguen",   // PARADO_PERO_LA_RADIO_O_EL
    "fallo %u de %u: 403 y se para (de verdad, el T-Deck volvería a su entrada; en la prueba no); mbedTLS vuelve a como al arrancar",   // FALLO_DE_403_Y_SE_PARA_DE_VERDAD
    "el certificado guardado no se usó: otra huella",   // EL_CERTIFICADO_GUARDADO_NO_SE
    "¡la contraseña web es la misma que la vez anterior!",   // LA_CONTRASENA_WEB_ES_LA_MISMA
    "dentro otra vez: %s",   // DENTRO_OTRA_VEZ
    "misma huella (certificado de la bóveda); contraseña web nueva; los datos siguen ahí",   // MISMA_HUELLA_CERTIFICADO_DE_LA
    "la sesión web sigue abierta",   // LA_SESION_WEB_SIGUE_ABIERTA
    "¡tras bloquear, el navegador sigue leyendo notas!",   // TRAS_BLOQUEAR_EL_NAVEGADOR_SIGUE
    "Transferir no se apaga al bloquear",   // TRANSFERIR_NO_SE_APAGA_AL
    "al bloquear, la sesión se cierra al momento y Transferir se apaga (en %u ms)",   // AL_BLOQUEAR_LA_SESION_SE_CIERRA
    "a la tarea que enciende y apaga solo le sobraron %u bytes de pila",   // A_LA_TAREA_QUE_ENCIENDE_Y_APAGA
    "a la que atiende al navegador (con TLS) solo le sobraron %u bytes",   // A_LA_QUE_ATIENDE_AL_NAVEGADOR
    "sobran %u bytes de pila al encender y apagar, y %u al atender con TLS",   // SOBRAN_BYTES_DE_PILA_AL_ENCENDER
    "Transferir sigue encendido",   // TRANSFERIR_SIGUE_ENCENDIDO
    "la bóveda de prueba no empieza en http",   // LA_BOVEDA_DE_PRUEBA_NO_EMPIEZA
    "https no sigue puesto tras el reinicio simulado",   // HTTPS_NO_SIGUE_PUESTO_TRAS_EL
    "http no sigue puesto tras el reinicio simulado",   // HTTP_NO_SIGUE_PUESTO_TRAS_EL
    "empieza en http; https y http se guardan cifrados en la bóveda y siguen tras un reinicio simulado",   // EMPIEZA_EN_HTTP_HTTPS_Y_HTTP_SE
    "con http, la memoria de mbedTLS no debería cambiar",   // CON_HTTP_LA_MEMORIA_DE_MBEDTLS
    "; mbedTLS sin tocar",   // MBEDTLS_SIN_TOCAR
    "falta no-store",   // FALTA_NO_STORE
    "sin entrar: %s",   // SIN_ENTRAR
    "por http (puerto 80): %u bytes, no-store y CSP; sin entrar, 401",   // POR_HTTP_PUERTO_80_BYTES_NO
    "entra con el QR y con la contraseña web; ve los datos de prueba (1 nota y 3 contraseñas)",   // ENTRA_CON_EL_QR_Y_CON_LA
    "la lista del T-Deck: %u archivos, el primero «%.60s»",   // LA_LISTA_DEL_T_DECK_ARCHIVOS_EL
    "el lector no lo abre",   // EL_LECTOR_NO_LO_ABRE
    "el lector no enseña el texto entero o lo cambia",   // EL_LECTOR_NO_ENSENA_EL_TEXTO
    "un trozo parte una letra en dos (UTF-8 roto)",   // UN_TROZO_PARTE_UNA_LETRA_EN_DOS
    "trozos raros: %u, el mayor de %u bytes",   // TROZOS_RAROS_EL_MAYOR_DE_BYTES
    "al cerrar el lector, el texto sigue en la pantalla",   // AL_CERRAR_EL_LECTOR_EL_TEXTO
    "%u bytes en %u trozos (el mayor, %u bytes; ninguna letra partida); en la lista con su nombre; al cerrar no queda nada",   // BYTES_EN_TROZOS_EL_MAYOR_BYTES
    "el navegador de prueba no termina",   // EL_NAVEGADOR_DE_PRUEBA_NO
    "¡la radio sigue encendida!",   // LA_RADIO_SIGUE_ENCENDIDA
    "¡el generador sigue armado!",   // EL_GENERADOR_SIGUE_ARMADO_2
    "el Wi-Fi sigue reservado",   // EL_WI_FI_SIGUE_RESERVADO
    "el servidor no está apagado",   // EL_SERVIDOR_NO_ESTA_APAGADO
    "RAM interna libre: %u antes, solo %u como mínimo con Transferir encendido",   // RAM_INTERNA_LIBRE_ANTES_SOLO
    "a la que atiende al navegador solo le sobraron %u bytes de pila",   // A_LA_QUE_ATIENDE_AL_NAVEGADOR_2
    "radio, generador y servidor apagados; mbedTLS como antes. RAM interna libre: %u antes, %u como mínimo encendido, %u ahora",   // RADIO_GENERADOR_Y_SERVIDOR
    "Transferir no está encendido para la prueba",   // TRANSFERIR_NO_ESTA_ENCENDIDO
    "el navegador de prueba se quedó esperando una respuesta antes",   // EL_NAVEGADOR_DE_PRUEBA_SE_QUEDO
    "Memoria",   // MEMORIA_3
    "Pruebas de cifrado",   // PRUEBAS_DE_CIFRADO
    "Velocidad de PBKDF2",   // VELOCIDAD_DE_PBKDF2
    "Bóveda de prueba",   // BOVEDA_DE_PRUEBA
    "Notas y Contraseñas",   // NOTAS_Y_CONTRASENAS
    "Utilidades: cálculos",   // UTILIDADES_CALCULOS
    "Utilidades: pantallas y aparato",   // UTILIDADES_PANTALLAS_Y_APARATO
    "Letras y símbolos de la pantalla",   // LETRAS_Y_SIMBOLOS_DE_LA_PANTALLA
    "Pantalla y microSD (bus compartido)",   // PANTALLA_Y_MICROSD_BUS
    "Wi-Fi, hora y tiempo: cálculos",   // WI_FI_HORA_Y_TIEMPO_CALCULOS
    "Wi-Fi, hora y tiempo en el T-Deck",   // WI_FI_HORA_Y_TIEMPO_EN_EL_T_DECK
    "Transferir: cálculos y página",   // TRANSFERIR_CALCULOS_Y_PAGINA
    "Transferir en el T-Deck (Wi-Fi propio y HTTPS)",   // TRANSFERIR_EN_EL_T_DECK_WI_FI
    "Teclado en pantalla",   // TECLADO_EN_PANTALLA
    "Grabadora: cifrado y cálculos",   // GRABADORA_CIFRADO_Y_CALCULOS
    "Grabadora en el T-Deck (audio falso)",   // GRABADORA_EN_EL_T_DECK_AUDIO
    "Teclado USB (con un ordenador de mentira)",   // TECLADO_USB_CON_UN_ORDENADOR_DE
    "Probarlo todo",   // PROBARLO_TODO
    "Hace seguidas TODAS las pruebas de Diagnóstico: memoria, cifrado, PBKDF2, bóveda de prueba, Notas y Contraseñas, Utilidades (suenan unos pitidos), la Grabadora (con audio falso; al final se oye un tono corto), Wi-Fi, hora y tiempo (si hay una red guardada cerca, se conecta un momento), Transferir (enciende un momento el Wi-Fi propio, con https y con http), el teclado en pantalla (se ve abrirse un instante), el teclado USB (con un ordenador de mentira: no escribe nada en el ordenador), las letras de todas las pantallas y el bus que comparten la pantalla y la microSD. Con datos falsos, en carpetas de prueba que se borran al terminar: tus datos no se tocan. Tarda unos cinco minutos; al final debe salir «TODO BIEN». El resultado se guarda también en la microSD, en /boveda_diagnostico/ (sin ningún dato tuyo).",   // HACE_SEGUIDAS_TODAS_LAS_PRUEBAS
    "Comprueba que la pantalla usa la PSRAM y que queda RAM interna libre para el cifrado por hardware. Después la llena un instante a propósito para ver que el cifrado avisa (la causa del fallo de la v0.4.2) y que al soltarla vuelve a funcionar. Tarda un segundo.",   // COMPRUEBA_QUE_LA_PANTALLA_USA_LA
    "Comprueba que AES-256-GCM, SHA-256, HMAC, PBKDF2 y HKDF dan exactamente los resultados publicados (NIST y RFC) y que el generador aleatorio (TRNG) funciona. Tarda unos segundos.",   // COMPRUEBA_QUE_AES_256_GCM_SHA
    "Mide cuántas iteraciones de PBKDF2 por segundo hace este T-Deck y qué N hace falta para que abrir la bóveda tarde unos 2,5 s. Tarda unos 5 s.",   // MIDE_CUANTAS_ITERACIONES_DE
    "Crea una bóveda con datos FALSOS en /carpeta_segura/prueba_diag/, la abre, la daña a propósito, simula cortes de luz y la destruye. Al final la borra: no toca nada más de la tarjeta.",   // CREA_UNA_BOVEDA_CON_DATOS_FALSOS
    "Usa las pantallas de verdad sobre una bóveda de prueba APARTE (otra carpeta, otra clave): notas, orden, búsqueda, editar, contraseñas, ojo, reinicio, cortes de luz, bloqueo, archivo dañado y memoria. Tus notas y contraseñas se apartan y vuelven intactas. Tarda menos de un minuto.",   // USA_LAS_PANTALLAS_DE_VERDAD
    "Utilidades",   // UTILIDADES
    "Primero los cálculos con resultados conocidos (calculadora, festivos, distancias, sol, códigos de verificación de la RFC 6238, generador). Después las pantallas de verdad sobre la bóveda de prueba APARTE: calculadora (atajos e historial cifrado), nota del día, lugar con un GPS de mentira, cuenta de códigos, dados, temporizador (suenan unos pitidos), altavoz, batería y microSD. Tus datos se apartan y vuelven intactos. Al final, que todas las letras y símbolos de todas las pantallas tienen dibujo (sin rectángulos) y que, tras usar la microSD, la pantalla se dibuja entera (sin restos de la anterior). Tarda unos 20 segundos.",   // PRIMERO_LOS_CALCULOS_CON
    "Wi-Fi, hora y tiempo",   // WI_FI_HORA_Y_TIEMPO
    "Primero los cálculos con resultados conocidos (iconos del tiempo, coordenadas redondeadas, respuesta de Open-Meteo, paquetes de hora por Internet, zonas horarias y cambio de hora, elegir red, ajustes de seguridad). Después, en el aparato: que el Wi-Fi está apagado, que con él encendido no se usa el generador aleatorio, el certificado de Open-Meteo sin red, los ajustes en la NVS y buscar redes dos veces (se apaga solo y no guarda nada en la NVS). Si hay una red guardada cerca, se conecta un momento para pedir la hora y el tiempo con coordenadas FALSAS (Madrid): no cambia tu reloj ni tu tiempo. Nunca se enseña el nombre ni la contraseña de ninguna red. Tarda menos de un minuto.",   // PRIMERO_LOS_CALCULOS_CON_2
    "Transferir por la web",   // TRANSFERIR_POR_LA_WEB
    "Primero los cálculos (nombres y claves al azar, códigos QR, sesión de 5 min, tiempos de 10 y 30 min, la lectura del CSV de Google y la API) y que la página no guarda nada en el navegador. Después, en el aparato: crea un certificado, comprueba el generador aleatorio con la radio encendida y enciende Transferir DE VERDAD, con el Wi-Fi propio y https, sobre una bóveda de prueba APARTE. Un «navegador» dentro del propio T-Deck entra con la contraseña mal, con el código QR y con la contraseña bien; crea notas y contraseñas, sube, baja y borra un archivo, importa un CSV falso, comprueba que nada queda sin cifrar en la tarjeta, que la sesión caduca y que bloquear la cierra. Después cambia a http (lo de por defecto), entra otra vez, sube un texto largo y lo lee con «Archivos guardados» del T-Deck. Al final lo apaga y comprueba que no queda nada encendido y que a sus tareas les sobró memoria. Tus datos se apartan y vuelven intactos; los fallos usan un contador de prueba: el tuyo no cambia. Tarda uno o dos minutos.",   // PRIMERO_LOS_CALCULOS_NOMBRES_Y
    "En unos campos de PRUEBA que no se ven: que el teclado ocupa la mitad de abajo con sus 4 capas, que cada tecla escribe lo que enseña (también ñ, Ñ, tildes, ¿ ¡ € °), que Retroceso borra la letra entera, que < y > mueven el cursor, ABC, abc, 1#, ñá y Bloq Mayús, que Intro, \xEF\x80\x8C" ", la X, Alt+C, Atrás, deslizar hacia abajo y tocar fuera lo cierran sin perder lo escrito, que en las contraseñas no sale la burbuja y que todas las letras de las teclas tienen dibujo. Después recorre TODOS los campos del programa: cada uno tiene su icono, y al abrir el teclado el campo sube y se ve; al cerrarlo, todo vuelve a su sitio. Lo que tienen escrito tus campos no se toca. Tarda un par de segundos.",   // EN_UNOS_CAMPOS_DE_PRUEBA_QUE_NO
    "Grabadora de voz",   // GRABADORA_DE_VOZ
    "Primero el cifrado por trozos con audio FALSO en una carpeta de prueba: que se descifra igual, que no se lee nada en claro, que no se repite ningún nonce, que detecta trozos cambiados, quitados o en otro orden, que tras un corte de luz se recupera lo grabado, el borrado seguro, el .wav, los filtros (graves y zumbido), que si la tarjeta falla una vez se repite sin perder nada y los cálculos. Después las pantallas de verdad sobre la bóveda de prueba APARTE, siempre con audio falso: grabar con el aviso rojo, escuchar (con la copia de la PSRAM: que empiece enseguida, pausa, saltos; y sin ella, por trozos), que la copia se ponga a cero al salir, bloquear y borrar, la tecla del micrófono, poco espacio y el límite de 2 horas, que al bloquear sigue grabando (con la clave pública) y cortar la luz mientras graba, una grabación larga leída de la microSD sin cortes, la grabación rápida de la pantalla de la contraseña (límite, oírla justo después, descartar y pasarla a la lista), la luz que se apaga grabando, renombrar, borrar y la autodestrucción. Al escuchar, la pantalla se redibuja entera sin parar y no debe perderse ni un trozo de sonido. Al final, los registros del micrófono (que el chip los acepta y, si se pueden leer, que la ganancia queda bien), cada pareja de micrófonos por separado (medio segundo cada una), que Baja y Alta cambian el nivel de verdad, el zumbido (2 segundos en silencio: si se oye un tono fijo, se quita de las grabaciones siguientes), el micrófono de verdad 3 segundos con la pantalla y la microSD trabajando a la vez (no se guarda nada: solo se cuentan los trozos perdidos) y un tono corto por el altavoz, para ver que no hay cortes y que usan poca RAM interna y la sueltan al parar. Tus grabaciones se apartan y vuelven intactas. Tarda un minuto o dos.",   // PRIMERO_EL_CIFRADO_POR_TROZOS
    "Teclado USB",   // TECLADO_USB
    "Primero, lo que el T-Deck le dice al ordenador que es: solo un teclado (303A:4004), sin puerto serie ni pendrive ni nada más, con un número de serie fijo (no la MAC), y que los cables USB del chip van al teclado y no al USB de fábrica (así ningún ordenador puede reiniciarlo ni ponerlo en modo descarga). Después, la escritura con un ORDENADOR DE MENTIRA dentro del propio T-Deck (nunca escribe nada en tu ordenador): que cada letra pulsa la tecla que debe en español y en inglés (EE. UU.), que nunca pulsa Intro, que el Tab solo va entre el usuario y la contraseña, que lo que no existe en la distribución no se escribe, que el Bloq Mayús del ordenador se quita y se vuelve a poner, cancelar, quitar el cable, la cuenta atrás (sale un momento encima), con la bóveda bloqueada, los botones en gris sin ordenador, que lo que se escribe va a la PSRAM y se borra, el ritmo natural y los ajustes. Tarda unos segundos.",   // PRIMERO_LO_QUE_EL_T_DECK_LE_DICE
    "registro de «Probarlo todo»",   // REGISTRO_DE_PROBARLO_TODO
    "Pruebas: %u (memoria, cifrado, PBKDF2, bóveda de prueba, Notas y Contraseñas, Utilidades, Grabadora, Wi-Fi, Transferir, teclado en pantalla, teclado USB, letras de la pantalla y bus pantalla/microSD)\n",   // PRUEBAS_MEMORIA_CIFRADO_PBKDF2
    "[BIEN]    ",   // BIEN_2
    "[MAL]     ",   // MAL
    "[OMITIDA] ",   // OMITIDA
    "          detalle: ",   // DETALLE
    "          memoria: ",   // MEMORIA_4
    "          (errores técnicos apuntados durante la prueba: %lu; la prueba salió bien)\n",   // ERRORES_TECNICOS_APUNTADOS
    "\n== Resultado: %s\n",   // RESULTADO
    "Duración: %lu s\n",   // DURACION_S
    "Memoria al terminar: ",   // MEMORIA_AL_TERMINAR
    "\nRAM interna: lo mínimo que ha quedado libre desde el arranque: %s B%s\n",   // RAM_INTERNA_LO_MINIMO_QUE_HA_2
    "LVGL: %s B en PSRAM (%lu bloques) · %s B en RAM interna (%lu bloques)\n",   // LVGL_B_EN_PSRAM_BLOQUES_B_EN_RAM_2
    "Durante «Probarlo todo»: %lu errores técnicos apuntados (muchos los provocan las pruebas a propósito) y %lu reservas de memoria fallidas\n",   // DURANTE_PROBARLO_TODO_ERRORES
    "%u %% · %d mal",   // MAL_2
    "%u %% (%u de %u)",   // DE
    "\xEF\x80\xA1" "  Repetir",   // REPETIR
    "\xEF\x80\x8C" "  TODO BIEN: %d de %u",   // TODO_BIEN_DE
    "TODO BIEN: %d de %u",   // TODO_BIEN_DE_2
    "\xEF\x81\xB1" "  HAY FALLOS: %d de %u bien.",   // HAY_FALLOS_DE_BIEN
    " Falló: ",   // FALLO
    " y %d más",   // Y_MAS
    " (%d sin hacer)",   // SIN_HACER
    ". Abajo, con una \xEF\x80\x8D" " roja.",   // ABAJO_CON_UNA_ROJA
    "HAY FALLOS: %d de %u bien (%d mal, %d omitidas)",   // HAY_FALLOS_DE_BIEN_MAL_OMITIDAS
    "Registro guardado en la microSD:",   // REGISTRO_GUARDADO_EN_LA_MICROSD
    "No se pudo guardar el registro en la microSD (E-REG-05)",   // NO_SE_PUDO_GUARDAR_EL_REGISTRO
    "¿está la tarjeta puesta?",   // ESTA_LA_TARJETA_PUESTA
    "Empezando…",   // EMPEZANDO
    "Probando: %s…  %s",   // PROBANDO
    "La bóveda se está bloqueando: las pruebas se paran.",   // LA_BOVEDA_SE_ESTA_BLOQUEANDO_LAS
    "omitida (falló un paso anterior)",   // OMITIDA_FALLO_UN_PASO_ANTERIOR
    "Probando: %s…",   // PROBANDO_2
    "Esperando a que el Wi-Fi termine (tiempo u hora)…",   // ESPERANDO_A_QUE_EL_WI_FI_TERMINE
    "Interrumpida: saliste de la pantalla.",   // INTERRUMPIDA_SALISTE_DE_LA
    "\n== Interrumpida: se salió de la pantalla a mitad (%d bien, %d mal, %d omitidas)\n",   // INTERRUMPIDA_SE_SALIO_DE_LA
    "\xEF\x81\x8B" "  Empezar",   // EMPEZAR
    "0 % (0 de 0)",   // N_0_0_DE_0
    "Pulsa Empezar.",   // PULSA_EMPEZAR
    "\n== Interrumpida: se rehicieron las pantallas (bloqueo o tamaño de letra)\n",   // INTERRUMPIDA_SE_REHICIERON_LAS
    "Transferir se está apagando.",   // TRANSFERIR_SE_ESTA_APAGANDO
    "El generador aleatorio del T-Deck no responde: vuelve a intentarlo. (E-TRNG-07)",   // EL_GENERADOR_ALEATORIO_DEL_T
    "Demasiados fallos: Transferir se ha parado y el T-Deck ha vuelto a su pantalla de entrada.",   // DEMASIADOS_FALLOS_TRANSFERIR_SE
    "Demasiados fallos al entrar desde el navegador.",   // DEMASIADOS_FALLOS_AL_ENTRAR
    "Demasiados fallos al entrar desde el navegador (Transferir).",   // DEMASIADOS_FALLOS_AL_ENTRAR_2
    "No se pudo guardar el contador de intentos en la NVS (Transferir) (E-NVS-01)",   // NO_SE_PUDO_GUARDAR_EL_CONTADOR
    "El T-Deck no pudo guardar el contador de intentos: no se comprueba nada.",   // EL_T_DECK_NO_PUDO_GUARDAR_EL
    "No se pudo leer ese archivo de la microSD (¿dañado?). (E-WEB-16)",   // NO_SE_PUDO_LEER_ESE_ARCHIVO_DE
    "Esa grabación ya no existe (o aún se está grabando).",   // ESA_GRABACION_YA_NO_EXISTE_O_AUN
    "No se pudo leer esa grabación de la microSD (¿dañada?). (E-WEB-17)",   // NO_SE_PUDO_LEER_ESA_GRABACION_DE
    "No se pudo guardar en la microSD: no ha cambiado nada. Revisa la tarjeta. (E-BD-12)",   // NO_SE_PUDO_GUARDAR_EN_LA_MICROSD
    "El T-Deck está ocupado guardando: vuelve a intentarlo.",   // EL_T_DECK_ESTA_OCUPADO_GUARDANDO
    "Ese archivo no se puede subir.",   // ESE_ARCHIVO_NO_SE_PUEDE_SUBIR
    "Ya hay 200 archivos en la bóveda: borra alguno antes.",   // YA_HAY_200_ARCHIVOS_EN_LA_BOVEDA
    "No se pudo guardar un archivo subido por Transferir (E-WEB-15)",   // NO_SE_PUDO_GUARDAR_UN_ARCHIVO
    "No se pudo guardar el archivo en la microSD. (E-WEB-18)",   // NO_SE_PUDO_GUARDAR_EL_ARCHIVO_EN
    "No hay memoria en el T-Deck para añadirlo. (E-WEB-19)",   // NO_HAY_MEMORIA_EN_EL_T_DECK_PARA
    "La sesión ha caducado (5 min sin usarla): vuelve a entrar.",   // LA_SESION_HA_CADUCADO_5_MIN_SIN
    "Entra primero (contraseña web o código QR del T-Deck).",   // ENTRA_PRIMERO_CONTRASENA_WEB_O
    "No se pudo crear el certificado del HTTPS. (E-WEB-20)",   // NO_SE_PUDO_CREAR_EL_CERTIFICADO_2
    "El generador aleatorio (TRNG) o PBKDF2 no responden. (E-TRNG-11)",   // EL_GENERADOR_ALEATORIO_TRNG_O
    "No se pudo encender. (E-WEB-21)",   // NO_SE_PUDO_ENCENDER
    "No se pudo lanzar el servidor (¿falta memoria?). (E-WEB-22)",   // NO_SE_PUDO_LANZAR_EL_SERVIDOR
    "La bóveda está guardando: vuelve a intentarlo.",   // LA_BOVEDA_ESTA_GUARDANDO_VUELVE
    "E-WEB-06 Transferir: datos (PSRAM)",   // TRANSFERIR_DATOS_PSRAM
    "No hay memoria. (E-WEB-23)",   // NO_HAY_MEMORIA_2
    "El Wi-Fi sigue ocupado (el tiempo o la hora): vuelve a intentarlo en un momento.",   // EL_WI_FI_SIGUE_OCUPADO_EL_TIEMPO
    "El servidor se apagó solo.",   // EL_SERVIDOR_SE_APAGO_SOLO
    "Se apagó solo: 10 min sin usarlo.",   // SE_APAGO_SOLO_10_MIN_SIN_USARLO
    "Se apagó solo: lleva encendido 30 min (el máximo).",   // SE_APAGO_SOLO_LLEVA_ENCENDIDO_30
    "Transferir",   // TRANSFERIR
    "Pasa notas, contraseñas y archivos de texto entre el T-Deck y tu móvil u ordenador.",   // PASA_NOTAS_CONTRASENAS_Y
    "\xEF\x87\xAB" "  Por la web (Wi-Fi)",   // POR_LA_WEB_WI_FI
    "El T-Deck crea su propia red Wi-Fi y una página solo para ti (http o https: se elige en Configuración → Transferir). Con el T-Deck desbloqueado y en tu mano; si sales de la pantalla, se apaga.",   // EL_T_DECK_CREA_SU_PROPIA_RED_WI
    "\xEF\x85\x9B" "  Archivos guardados",   // ARCHIVOS_GUARDADOS
    "Los archivos de texto que subiste desde el móvil: su lista y leerlos aquí.",   // LOS_ARCHIVOS_DE_TEXTO_QUE
    "\xEF\x8A\x87" "  Por el cable USB, el T-Deck es solo un teclado: en cada contraseña guardada puede escribir el usuario y la contraseña en el ordenador (Configuración → Teclado USB).",   // POR_EL_CABLE_USB_EL_T_DECK_ES
    "Detenido.",   // DETENIDO
    "Detenido al salir de la pantalla.",   // DETENIDO_AL_SALIR_DE_LA_PANTALLA
    "Modo: https (se cambia en Configuración → Transferir). La página va cifrada con el certificado de este T-Deck.",   // MODO_HTTPS_SE_CAMBIA_EN
    "Modo: http (se cambia en Configuración → Transferir). Lo que viaja solo lo protege la clave del Wi-Fi: que nadie vea esta pantalla ni le haga una foto.",   // MODO_HTTP_SE_CAMBIA_EN
    "Si el móvil no abre la página: quita un momento los datos móviles (el móvil cree que esta red no tiene Internet) y vuelve a leer el código. El navegador dirá que el certificado no es de confianza: es normal (lo ha creado este T-Deck). Comprueba que la huella es la de arriba y acepta. La sesión se cierra a los 5 min sin usarla; Transferir se apaga a los 10 min sin usarlo y a los 30 min como mucho.",   // SI_EL_MOVIL_NO_ABRE_LA_PAGINA
    "Si el móvil no abre la página: quita un momento los datos móviles (el móvil cree que esta red no tiene Internet) y vuelve a leer el código. Junto a la dirección, el navegador pondrá «No seguro»: con http es normal. La sesión se cierra a los 5 min sin usarla; Transferir se apaga a los 10 min sin usarlo y a los 30 min como mucho.",   // SI_EL_MOVIL_NO_ABRE_LA_PAGINA_2
    "Apagado. %s",   // APAGADO
    "Preparando el certificado y las claves (unos segundos; la primera vez, más)…",   // PREPARANDO_EL_CERTIFICADO_Y_LAS
    "Preparando las claves (unos segundos)…",   // PREPARANDO_LAS_CLAVES_UNOS
    "Guardando el certificado en la bóveda (cifrado)…",   // GUARDANDO_EL_CERTIFICADO_EN_LA
    "Encendiendo el Wi-Fi propio y la página (%s)…",   // ENCENDIENDO_EL_WI_FI_PROPIO_Y_LA
    "Apagando…",   // APAGANDO
    "navegador dentro",   // NAVEGADOR_DENTRO
    "móvil conectado",   // MOVIL_CONECTADO
    "esperando al móvil",   // ESPERANDO_AL_MOVIL
    " · fallos: %u de %u",   // FALLOS_DE_2
    "Encendido · %s · se apaga en %s%s",   // ENCENDIDO_SE_APAGA_EN
    "\xEF\x81\x8B" "  Encender",   // ENCENDER
    "\xEF\x81\x8D" "  Detener",   // DETENER
    "Paso 1: únete a su Wi-Fi",   // PASO_1_UNETE_A_SU_WI_FI
    "Lee el código con la cámara del móvil, o escribe la red y la clave de abajo.",   // LEE_EL_CODIGO_CON_LA_CAMARA_DEL
    "Paso 2  \xEF\x81\x94",   // PASO_2
    "USB: clave del Wi-Fi",   // USB_CLAVE_DEL_WI_FI
    "USB: dirección",   // USB_DIRECCION
    "USB: contraseña de la web",   // USB_CONTRASENA_WEB
    "Escribir la clave del Wi-Fi",   // ESCRIBIR_LA_CLAVE_DEL_WI_FI
    "Escribir la dirección",   // ESCRIBIR_LA_DIRECCION
    "Escribir la contraseña web",   // ESCRIBIR_LA_CONTRASENA_WEB
    "Sí, dejar entrar",   // SI_DEJAR_ENTRAR
    "No",   // NO_DEJAR_ENTRAR
    "¿Dejar entrar al navegador?\nNúmero: %04u\nSolo si el navegador enseña el mismo número.",   // DEJAR_ENTRAR_AL_NAVEGADOR_N
    "Lee este código o escribe en el navegador la dirección de abajo. Pulsa «Pedir permiso al T-Deck» y aquí di «Sí» si ves el mismo número.",   // APROBANDO_LEE_ESTE_CODIGO
    "Se entra aprobando en este T-Deck (sin contraseña web).",   // SE_ENTRA_APROBANDO_EN_ESTE_TDECK
    "En este T-Deck se entra aprobando: pulsa «Pedir permiso al T-Deck».",   // EN_ESTE_TDECK_SE_ENTRA_APROBANDO
    "En este T-Deck se entra con la contraseña web.",   // EN_ESTE_TDECK_SE_ENTRA_CON_CONTRASENA
    "Abre la pantalla de Transferir en el T-Deck para poder aprobarlo.",   // ABRE_TRANSFERIR_EN_EL_TDECK_PARA
    "Ya hay una petición esperando la respuesta del T-Deck.",   // YA_HAY_UNA_PETICION_ESPERANDO
    "En el T-Deck han dicho que no.",   // EN_EL_TDECK_HAN_DICHO_QUE_NO
    "La petición caducó o ya se usó: pide permiso otra vez.",   // LA_PETICION_CADUCO_O_YA_SE_USO
    "Entrar: con contraseña (pulsa para aprobar en el T-Deck)",   // ENTRAR_CON_CONTRASENA_PULSA_PARA_APROBAR
    "Entrar: aprobando en el T-Deck (pulsa para contraseña)",   // ENTRAR_APROBANDO_PULSA_PARA_CONTRASENA
    "Con contraseña: la contraseña web sale en la pantalla del T-Deck (o se entra con su código QR).",   // CON_CONTRASENA_EXPLICACION
    "Aprobando: el navegador enseña un número y el T-Deck el mismo; entras si dices «Sí» en el T-Deck. Caduca en 1 min y vale una vez; tras 3 «No» seguidos, espera 5 min.",   // APROBANDO_EXPLICACION
    "Guardado. La próxima vez se entrará aprobando en el T-Deck.",   // GUARDADO_LA_PROXIMA_VEZ_APROBANDO
    "Guardado. La próxima vez se entrará con contraseña.",   // GUARDADO_LA_PROXIMA_VEZ_CON_CONTRASENA
    "Red: %s\nClave: %s",   // GRANDE_RED_Y_CLAVE
    "Dirección: %s",   // GRANDE_DIRECCION
    "Paso 2: abre la página",   // PASO_2_ABRE_LA_PAGINA
    "Este código ya se usó. Abre la dirección de abajo y escribe la contraseña web.",   // ESTE_CODIGO_YA_SE_USO_ESCRIBE_LA
    "Lee este código: abre la página ya identificada (sirve una sola vez). O escribe en el navegador la dirección de abajo.",   // LEE_ESTE_CODIGO_ABRE_LA_PAGINA
    "\xEF\x81\x93" "  Paso 1",   // PASO_1
    "Contraseña web (si no usas el código):\n%s",   // CONTRASENA_WEB_SI_NO_USAS_EL
    "Huella del certificado (SHA-256; compárala con la del navegador):\n%s%s",   // HUELLA_DEL_CERTIFICADO_SHA_256
    "\nNo se pudo guardar en la bóveda: la próxima vez tendrá otra. (E-WEB-24)",   // NO_SE_PUDO_GUARDAR_EN_LA_BOVEDA
    "\xEF\x81\xB9" "  Página: https (pulsa para http)",   // PAGINA_HTTPS_PULSA_PARA_HTTP
    "\xEF\x81\xB9" "  Página: http (pulsa para https)",   // PAGINA_HTTP_PULSA_PARA_HTTPS
    "https: la página va cifrada con el certificado de abajo. El navegador avisa de que no es de confianza (lo ha creado este T-Deck): se compara la huella y se acepta.",   // HTTPS_LA_PAGINA_VA_CIFRADA_CON
    "http (lo de siempre): sin certificado ni aviso del navegador. Lo que viaja (contraseñas incluidas) solo lo protege la clave del Wi-Fi de Transferir: es nueva cada vez y solo sale en la pantalla del T-Deck, pero quien la vea podría leerlo todo estando cerca.",   // HTTP_LO_DE_SIEMPRE_SIN
    "Guardado: la próxima vez, https.",   // GUARDADO_LA_PROXIMA_VEZ_HTTPS
    "Guardado: la próxima vez, http.",   // GUARDADO_LA_PROXIMA_VEZ_HTTP
    "No se pudo guardar en la microSD: se queda como estaba. (E-WEB-25)",   // NO_SE_PUDO_GUARDAR_EN_LA_MICROSD_2
    "Detén Transferir primero.",   // DETEN_TRANSFERIR_PRIMERO
    "Espera a que termine lo de antes.",   // ESPERA_A_QUE_TERMINE_LO_DE_ANTES
    "No se pudo guardar: se queda como estaba. (E-WEB-26)",   // NO_SE_PUDO_GUARDAR_SE_QUEDA_COMO
    "Guardando en la bóveda (cifrado)…",   // GUARDANDO_EN_LA_BOVEDA_CIFRADO
    "Aún no hay certificado: se crea la primera vez que uses Transferir con https.",   // AUN_NO_HAY_CERTIFICADO_SE_CREA
    "Huella (SHA-256):\n%s",   // HUELLA_SHA_256
    "El certificado guardado no se puede leer: se creará otro al usar https. (E-WEB-27)",   // EL_CERTIFICADO_GUARDADO_NO_SE_2
    "\xEF\x80\xA1" "  Crear un certificado nuevo",   // CREAR_UN_CERTIFICADO_NUEVO
    "Certificado nuevo guardado (cifrado). La próxima vez, el navegador avisará otra vez: compara la huella nueva y acepta.",   // CERTIFICADO_NUEVO_GUARDADO
    "No se pudo guardar en la microSD: se queda el de antes. (E-WEB-28)",   // NO_SE_PUDO_GUARDAR_EN_LA_MICROSD_3
    "\xEF\x81\xB1" "  ¿Seguro? Pulsa otra vez",   // SEGURO_PULSA_OTRA_VEZ
    "El T-Deck está ocupado: vuelve a intentarlo en un momento.",   // EL_T_DECK_ESTA_OCUPADO_VUELVE_A
    "Creando el certificado (unos segundos)…",   // CREANDO_EL_CERTIFICADO_UNOS
    "No se pudo crear el certificado: se queda el de antes. (E-WEB-29)",   // NO_SE_PUDO_CREAR_EL_CERTIFICADO_3
    "No se pudo guardar: se queda el de antes. (E-WEB-30)",   // NO_SE_PUDO_GUARDAR_SE_QUEDA_EL
    "Certificado (para https)",   // CERTIFICADO_PARA_HTTPS
    "Lo crea este T-Deck la primera vez que se usa https y se guarda cifrado en la bóveda: el navegador ve siempre la misma huella.",   // LO_CREA_ESTE_T_DECK_LA_PRIMERA
    "Crea uno nuevo solo si crees que alguien ha copiado la bóveda y su contraseña. Después, el navegador avisará otra vez la primera vez que entres.",   // CREA_UNO_NUEVO_SOLO_SI_CREES_QUE
    "sin fecha",   // SIN_FECHA
    "Aún no hay archivos. Súbelos desde el móvil: Transferir → Por la web (Wi-Fi) → pestaña Archivos (.txt, .md y .csv, hasta 64 KB).",   // AUN_NO_HAY_ARCHIVOS_SUBELOS
    "1 archivo, cifrado en la microSD. Pulsa para leerlo.",   // N_1_ARCHIVO_CIFRADO_EN_LA_MICROSD
    "%u archivos, cifrados en la microSD. Pulsa uno para leerlo.",   // ARCHIVOS_CIFRADOS_EN_LA_MICROSD
    "No se pudo leer de la microSD (¿dañado?). (E-WEB-31)",   // NO_SE_PUDO_LEER_DE_LA_MICROSD
    "E-WEB-07 Leer un archivo (PSRAM)",   // LEER_UN_ARCHIVO_PSRAM
    "No hay memoria para abrirlo. (E-WEB-32)",   // NO_HAY_MEMORIA_PARA_ABRIRLO
    "(vacío)",   // VACIO
    "Archivos guardados",   // ARCHIVOS_GUARDADOS_2
    "Leer un archivo",   // LEER_UN_ARCHIVO
    "El T-Deck se ha bloqueado.",   // EL_T_DECK_SE_HA_BLOQUEADO
    "la bóveda de prueba no está preparada",   // LA_BOVEDA_DE_PRUEBA_NO_ESTA
    "Transferir ya estaba encendido (¿la pantalla de Transferir abierta?)",   // TRANSFERIR_YA_ESTABA_ENCENDIDO
    "no empieza: %s",   // NO_EMPIEZA
    "prueba: no encendió a tiempo",   // PRUEBA_NO_ENCENDIO_A_TIEMPO
    "no se encendió: %s",   // NO_SE_ENCENDIO_2
    "más de 90 s",   // MAS_DE_90_S
    "https encendido en %u ms (certificado %s)",   // HTTPS_ENCENDIDO_EN_MS
    "nuevo, guardado en la bóveda de prueba",   // NUEVO_GUARDADO_EN_LA_BOVEDA_DE
    "de la bóveda de prueba",   // DE_LA_BOVEDA_DE_PRUEBA
    "http encendido en %u ms (sin certificado)",   // HTTP_ENCENDIDO_EN_MS_SIN
    "no deja cambiarlo: %s",   // NO_DEJA_CAMBIARLO
    "no se guardó en la bóveda",   // NO_SE_GUARDO_EN_LA_BOVEDA
    "prueba terminada",   // PRUEBA_TERMINADA
    "no se apagó en 30 s",   // NO_SE_APAGO_EN_30_S
    "apagado en %u ms",   // APAGADO_EN_MS
    "Tiene que tener al menos 12 caracteres.",   // TIENE_QUE_TENER_AL_MENOS_12
    "Es demasiado larga (64 caracteres como mucho).",   // ES_DEMASIADO_LARGA_64_CARACTERES
    "Las dos no coinciden: vuelve a escribirlas.",   // LAS_DOS_NO_COINCIDEN_VUELVE_A
    "Borrando la bóveda",   // BORRANDO_LA_BOVEDA
    "No se pudo guardar el contador de intentos en la NVS (al entrar) (E-NVS-02)",   // NO_SE_PUDO_GUARDAR_EL_CONTADOR_2
    "No se pudo guardar el contador de intentos (NVS): no se comprueba nada. (E-NVS-03)",   // NO_SE_PUDO_GUARDAR_EL_CONTADOR_3
    "%s%sEspera %s para volver a intentarlo.",   // ESPERA_PARA_VOLVER_A_INTENTARLO
    "Falta la microSD",   // FALTA_LA_MICROSD
    "La bóveda vive en la microSD y no la encuentro.",   // LA_BOVEDA_VIVE_EN_LA_MICROSD_Y
    "Pon la tarjeta (con el T-Deck encendido vale) y pulsa Reintentar.",   // PON_LA_TARJETA_CON_EL_T_DECK
    "\xEF\x80\xA1" "  Reintentar",   // REINTENTAR
    "Empezar de cero",   // EMPEZAR_DE_CERO
    "Borrando /carpeta_segura (nada más de la tarjeta)…",   // BORRANDO_CARPETA_SEGURA_NADA_MAS
    "\xEF\x8B\xAD" "  Empezar de cero",   // EMPEZAR_DE_CERO_2
    "No se puede abrir la bóveda",   // NO_SE_PUEDE_ABRIR_LA_BOVEDA
    "Bóveda de una versión más nueva",   // VN_TITULO
    "La bóveda de esta microSD la abrió una versión más nueva de Bóveda y esta versión no sabe leerla. No está dañada y no se ha borrado nada. (E-BOV-13)",   // VN_TEXTO
    "Para usarla, vuelve a instalar esa versión (o una más nueva). Si volviste a esta a propósito, pon en la microSD la copia de /carpeta_segura que hiciste antes de instalar la nueva y pulsa «Reintentar».",   // VN_QUE_HACER
    "En /carpeta_segura falta la cabecera de claves (claves.bvk y su copia) o está dañada. Sin ella, lo que hay en esa carpeta no se puede descifrar. (E-BOV-01)",   // EN_CARPETA_SEGURA_FALTA_LA
    "Si tienes una copia de la carpeta en el ordenador, cópiala a la microSD y pulsa Reintentar.\nSi no, «Empezar de cero» borra /carpeta_segura (nada más de la tarjeta) y crea una bóveda nueva.",   // SI_TIENES_UNA_COPIA_DE_LA
    "Bóveda nueva",   // BOVEDA_NUEVA
    "No hay ninguna bóveda en esta microSD. Vamos a crearla en 4 pasos:",   // NO_HAY_NINGUNA_BOVEDA_EN_ESTA
    "1. Contraseña maestra\n2. Preguntas de seguridad\n3. Código de coacción (opcional)\n4. Código de recuperación: ten a mano papel y bolígrafo.",   // N_1_CONTRASENA_MAESTRA_2_PREGUNTAS
    "1/4 Contraseña",   // N_1_4_CONTRASENA
    "Mínimo 12 caracteres. Lo más seguro y fácil de recordar: 4 o 5 palabras al azar separadas por espacios. Si la olvidas, solo podrás entrar con el código de recuperación.",   // MINIMO_12_CARACTERES_LO_MAS
    "Contraseña maestra",   // CONTRASENA_MAESTRA
    "Repítela",   // REPITELA
    "\xEF\x81\x94" "  Siguiente",   // SIGUIENTE
    "Mayúsculas: dan igual",   // MAYUSCULAS_DAN_IGUAL
    "Mayúsculas: cuentan",   // MAYUSCULAS_CUENTAN
    "La pregunta 1 es obligatoria (con su respuesta).",   // LA_PREGUNTA_1_ES_OBLIGATORIA_CON
    "Pregunta %u: falta %s.",   // PREGUNTA_FALTA
    "la respuesta",   // LA_RESPUESTA
    "la pregunta",   // LA_PREGUNTA
    "La pregunta %u es demasiado larga.",   // LA_PREGUNTA_ES_DEMASIADO_LARGA
    "La respuesta %u es demasiado larga.",   // LA_RESPUESTA_ES_DEMASIADO_LARGA
    "2/4 Preguntas",   // N_2_4_PREGUNTAS
    "Preguntas nuevas",   // PREGUNTAS_NUEVAS
    "No abren la bóveda: sirven para comprobar que eres tú si fallas muchas veces o si la microSD pasa a otro T-Deck. La 1.ª es obligatoria; la 2.ª y la 3.ª, opcionales. Las tildes cuentan. Ejemplo: «¿Nombre de mi primera mascota?»",   // NO_ABREN_LA_BOVEDA_SIRVEN_PARA
    "Vuelve a poner tus preguntas de seguridad (pueden ser las mismas de antes). La 1.ª es obligatoria; la 2.ª y la 3.ª, opcionales.",   // VUELVE_A_PONER_TUS_PREGUNTAS_DE
    "Pregunta 1 (obligatoria)",   // PREGUNTA_1_OBLIGATORIA
    "Pregunta 2 (opcional)",   // PREGUNTA_2_OPCIONAL
    "Pregunta 3 (opcional)",   // PREGUNTA_3_OPCIONAL
    "Pregunta",   // PREGUNTA
    "Respuesta",   // RESPUESTA
    "En las respuestas, ¿«León» y «león» valen igual? Toca el botón para cambiarlo.",   // EN_LAS_RESPUESTAS_LEON_Y_LEON
    "Código de coacción: %s",   // CODIGO_DE_COACCION_2
    "El código de coacción no puede ser tu contraseña.",   // EL_CODIGO_DE_COACCION_NO_PUEDE
    "Creando la bóveda",   // CREANDO_LA_BOVEDA
    "Midiendo la velocidad de este T-Deck…",   // MIDIENDO_LA_VELOCIDAD_DE_ESTE_T
    "Guardando",   // GUARDANDO
    "Guardando las preguntas y el código de coacción…",   // GUARDANDO_LAS_PREGUNTAS_Y_EL
    "3/4 Coacción",   // N_3_4_COACCION
    "Coacción",   // COACCION
    "\xEF\x81\x94" "  Crear la bóveda",   // CREAR_LA_BOVEDA
    "\xEF\x83\x87" "  Guardar",   // GUARDAR
    "Opcional. Es una contraseña falsa para cuando alguien te obligue a abrir la bóveda: si la escribes en lugar de la verdadera, se borra todo sin avisar y se ve una bóveda vacía.\nDéjalo en blanco si no lo quieres. Mínimo 12 caracteres y que no se parezca a tu contraseña: un error al teclear podría borrarlo todo.",   // OPCIONAL_ES_UNA_CONTRASENA_FALSA
    "Código de coacción (opcional)",   // CODIGO_DE_COACCION_OPCIONAL
    "Repítelo",   // REPITELO
    "4/4 Código de recuperación",   // N_4_4_CODIGO_DE_RECUPERACION
    "Apúntalo AHORA en papel, letra a letra. Solo se enseña esta vez. Sirve para entrar si olvidas la contraseña. No lo guardes en el móvil ni en el ordenador.",   // APUNTALO_AHORA_EN_PAPEL_LETRA_A
    "Solo letras A-Z y números del 2 al 7 (no hay 0, 1, 8 ni 9).",   // SOLO_LETRAS_A_Z_Y_NUMEROS_DEL_2
    "\xEF\x80\x8C" "  Ya lo he apuntado",   // YA_LO_HE_APUNTADO
    "No coincide. Revisa el papel (con Atrás vuelves a ver el código).",   // NO_COINCIDE_REVISA_EL_PAPEL_CON
    "Guardando la bóveda",   // GUARDANDO_LA_BOVEDA
    "Guardando en la microSD…",   // GUARDANDO_EN_LA_MICROSD
    "Comprueba el código",   // COMPRUEBA_EL_CODIGO
    "Escríbelo copiándolo de tu papel (da igual mayúsculas, espacios o guiones). Así sabemos que está bien apuntado.",   // ESCRIBELO_COPIANDOLO_DE_TU_PAPEL
    "Código de recuperación",   // CODIGO_DE_RECUPERACION
    "\xEF\x80\x8C" "  Comprobar",   // COMPROBAR
    "Escribe la contraseña.",   // ESCRIBE_LA_CONTRASENA
    "Demasiado larga.",   // DEMASIADO_LARGA
    "Comprobando…",   // COMPROBANDO
    "Fallos seguidos: %u de %u.",   // FALLOS_SEGUIDOS_DE
    "\xEF\x80\x8C" "  Entrar",   // ENTRAR
    "He olvidado la contraseña",   // HE_OLVIDADO_LA_CONTRASENA
    "El código tiene 25 letras y números (A-Z y 2-7), en 5 grupos de 5.",   // EL_CODIGO_TIENE_25_LETRAS_Y
    "Recuperar",   // RECUPERAR
    "El código de 25 letras y números que apuntaste en papel. Si falla, cuenta como un intento.",   // EL_CODIGO_DE_25_LETRAS_Y_NUMEROS
    "El código de coacción no puede ser la contraseña.",   // EL_CODIGO_DE_COACCION_NO_PUEDE_2
    "Guardando la contraseña nueva…",   // GUARDANDO_LA_CONTRASENA_NUEVA
    "Contraseña nueva",   // CONTRASENA_NUEVA
    "Código correcto. Pon una contraseña nueva (mínimo 12 caracteres).",   // CODIGO_CORRECTO_PON_UNA
    "Código de coacción: al cambiar la contraseña hay que volver a ponerlo. Déjalo en blanco para no tener ninguno.",   // CODIGO_DE_COACCION_AL_CAMBIAR_LA
    "Escribe la respuesta.",   // ESCRIBE_LA_RESPUESTA
    "No se pudo guardar el contador de intentos en la NVS (pregunta) (E-NVS-04)",   // NO_SE_PUDO_GUARDAR_EL_CONTADOR_4
    "La cabecera no tiene preguntas de seguridad: se borra la bóveda…",   // LA_CABECERA_NO_TIENE_PREGUNTAS
    "Te quedan %u intentos.",   // TE_QUEDAN_INTENTOS
    "Solo tienes 1 intento.",   // SOLO_TIENES_1_INTENTO
    "Demasiados intentos",   // DEMASIADOS_INTENTOS
    "Límite de intentos superado. Si fallas esta respuesta, la bóveda se borra.",   // LIMITE_DE_INTENTOS_SUPERADO_SI
    "\xEF\x80\x8C" "  Responder",   // RESPONDER
    "(esta bóveda no tiene preguntas de seguridad)",   // ESTA_BOVEDA_NO_TIENE_PREGUNTAS
    "No se puede vincular a este T-Deck: usa el T-Deck donde se creó.",   // NO_SE_PUEDE_VINCULAR_A_ESTE_T
    "Otro T-Deck",   // OTRO_T_DECK
    "Esta bóveda es de otro T-Deck. Responde a tu pregunta de seguridad; al entrar, quedará vinculada a este.",   // ESTA_BOVEDA_ES_DE_OTRO_T_DECK
    "Aviso de seguridad",   // AVISO_DE_SEGURIDAD
    "La cabecera de claves no cuadra: alguien la ha cambiado fuera de este T-Deck, o se ha dañado. (E-BOV-02)",   // LA_CABECERA_DE_CLAVES_NO_CUADRA
    "Tu contraseña (o tu código) es correcta y tus datos están bien. Pero las preguntas de seguridad y el código de coacción podrían no ser los tuyos: vuelve a ponerlos.",   // TU_CONTRASENA_O_TU_CODIGO_ES
    "\xEF\x81\x94" "  Continuar",   // CONTINUAR
    "Borrando la bóveda…",   // BORRANDO_LA_BOVEDA_2
    "No se pudo crear la bóveda (fallo del generador aleatorio). (E-BOV-03)",   // NO_SE_PUDO_CREAR_LA_BOVEDA_FALLO
    "Volver a intentar",   // VOLVER_A_INTENTAR
    "Ya hay una bóveda en esta microSD (¿la has cambiado?): no se ha tocado. (E-BOV-04)",   // YA_HAY_UNA_BOVEDA_EN_ESTA
    "Continuar",   // CONTINUAR_2
    "No se pudo guardar en la microSD. (E-BOV-05)",   // NO_SE_PUDO_GUARDAR_EN_LA_MICROSD_4
    "Contraseña incorrecta",   // CONTRASENA_INCORRECTA
    "Código incorrecto",   // CODIGO_INCORRECTO
    "Respuesta correcta: puedes volver a intentarlo.",   // RESPUESTA_CORRECTA_PUEDES_VOLVER
    "Respuesta incorrecta: borrando la bóveda (solo /carpeta_segura)…",   // RESPUESTA_INCORRECTA_BORRANDO_LA
    "Respuesta incorrecta. Te quedan %u intentos.",   // RESPUESTA_INCORRECTA_TE_QUEDAN
    "Respuesta correcta. Al entrar, la bóveda quedará vinculada a este T-Deck.",   // RESPUESTA_CORRECTA_AL_ENTRAR_LA
    "Respuesta incorrecta",   // RESPUESTA_INCORRECTA
    "Ese código abre la bóveda: es tu contraseña. Pon otro distinto o déjalo en blanco.",   // ESE_CODIGO_ABRE_LA_BOVEDA_ES_TU
    "No se pudo terminar el borrado (¿falta la microSD?). (E-BOV-06)",   // NO_SE_PUDO_TERMINAR_EL_BORRADO
    "Reintentar",   // REINTENTAR_2
    "La bóveda anterior se ha borrado.",   // LA_BOVEDA_ANTERIOR_SE_HA_BORRADO
    "No se pudo borrar /carpeta_segura (¿falta la microSD?). (E-BOV-07)",   // NO_SE_PUDO_BORRAR_CARPETA_SEGURA
    "Volver",   // VOLVER
    "/carpeta_segura se ha borrado.",   // CARPETA_SEGURA_SE_HA_BORRADO
    "Se falló la pregunta de seguridad y el borrado no terminó (¿se apagó?). Se termina ahora…",   // SE_FALLO_LA_PREGUNTA_DE
    "Calculando las claves: paso %u de %u\n(unos %u s; cada paso tarda ~2,5 s a propósito, para frenar a quien pruebe contraseñas).",   // CALCULANDO_LAS_CLAVES_PASO_DE
    "Bloqueada tras %u min sin usarla.",   // BLOQUEADA_TRAS_MIN_SIN_USARLA
    "Lleva ~ ^ ` ´ o ¨, que según el ordenador pueden salir distintos (sobre todo en Android). Comprueba que han salido bien.",   // LLEVA_UN_SIGNO_QUE_CON_EL
    "\xEF\x8A\x87" "  Ordenador conectado",   // ORDENADOR_CONECTADO
    "\xEF\x8A\x87" "  Sin ordenador conectado",   // SIN_ORDENADOR_CONECTADO
    "Pon el cursor en el campo del ordenador. Cualquier tecla cancela.",   // PON_EL_CURSOR_EN_EL_CAMPO_DEL
    "Quitando el Bloq Mayús del ordenador…",   // QUITANDO_EL_BLOQ_MAYUS_DEL
    "Volviendo a poner el Bloq Mayús del ordenador…",   // VOLVIENDO_A_PONER_EL_BLOQ_MAYUS
    "Escribiendo… No toques el T-Deck: cualquier tecla cancela.",   // ESCRIBIENDO_NO_TOQUES_EL_T_DECK
    " Puede que se haya escrito una parte: bórrala en el ordenador.",   // PUEDE_QUE_SE_HAYA_ESCRITO_UNA
    " No se ha escrito nada.",   // NO_SE_HA_ESCRITO_NADA
    "Escrito. El T-Deck nunca pulsa Intro: púlsalo tú en el ordenador si hace falta.",   // ESCRITO_EL_T_DECK_NUNCA_PULSA
    "Cancelado.%s",   // CANCELADO_2
    "Se quitó el cable USB (o el ordenador se durmió).%s",   // SE_QUITO_EL_CABLE_USB_O_EL
    "El ordenador no quitó su Bloq Mayús: quítalo tú y vuelve a probar. No se ha escrito nada.",   // EL_ORDENADOR_NO_QUITO_SU_BLOQ
    "El ordenador dejó de recoger las teclas.%s",   // EL_ORDENADOR_DEJO_DE_RECOGER_LAS
    "La bóveda está bloqueada: no se puede escribir nada.",   // LA_BOVEDA_ESTA_BLOQUEADA_NO_SE
    "No hay ningún ordenador conectado. Conecta el cable USB (con la Bóveda ya en marcha) y espera a que el icono USB de arriba se ponga en color.",   // NO_HAY_NINGUN_ORDENADOR
    "No hay nada que escribir.",   // NO_HAY_NADA_QUE_ESCRIBIR
    "No hay usuario: usa «Escribir contraseña».",   // NO_HAY_USUARIO_USA_ESCRIBIR
    "No hay contraseña: usa «Escribir usuario».",   // NO_HAY_CONTRASENA_USA_ESCRIBIR
    "Es demasiado largo para escribirlo (más de 300 letras).",   // ES_DEMASIADO_LARGO_PARA
    "No hay memoria para preparar lo que se va a escribir. (E-USB-01)",   // NO_HAY_MEMORIA_PARA_PREPARAR_LO
    "E-USB-02 usb: copia del .txt (PSRAM)",   // ESCRIBIR_UN_TXT_PSRAM
    "No sale 1 carácter con el teclado %s: %s, en la línea %u.",   // TXT_NO_SALE_1_CARACTER
    "No salen %u caracteres con el teclado %s. El primero: %s, en la línea %u.",   // TXT_NO_SALEN_N_CARACTERES
    "«Escribir el resto» se lo salta.",   // TXT_ESCRIBIR_EL_RESTO_1
    "«Escribir el resto» se los salta.",   // TXT_ESCRIBIR_EL_RESTO_N
    "Escribir el resto",   // ESCRIBIR_EL_RESTO
    "Lleva 1 tabulador: saldrá con la tecla Tab.",   // TXT_LLEVA_1_TABULADOR
    "Lleva %u tabuladores: saldrán con la tecla Tab.",   // TXT_LLEVA_N_TABULADORES
    "El teclado se elige en Configuración → Teclado USB.",   // TXT_CAMBIAR_TECLADO
    "espacio que no se parte",   // CAR_ESPACIO_DURO
    "guion invisible",   // CAR_GUION_INVISIBLE
    "espacio invisible",   // CAR_ESPACIO_INVISIBLE
    "marca invisible de principio de archivo (BOM)",   // CAR_BOM
    "un carácter invisible",   // CAR_INVISIBLE
    "un carácter de control",   // CAR_CONTROL
    "un byte que no es UTF-8 válido",   // CAR_BYTE_MALO
    "un emoji o un símbolo",   // CAR_EMOJI
    "un carácter que la pantalla no puede enseñar",   // CAR_SIN_LETRA
    "semirraya (guion medio)",   // CAR_SEMIRRAYA
    "raya (guion largo)",   // CAR_RAYA
    "signo menos",   // CAR_MENOS
    "comilla simple curva de apertura",   // CAR_COMILLA_SIMPLE_ABRE
    "comilla simple curva de cierre (apóstrofo curvo)",   // CAR_COMILLA_SIMPLE_CIERRA
    "comillas dobles curvas de apertura",   // CAR_COMILLA_DOBLE_ABRE
    "comillas dobles curvas de cierre",   // CAR_COMILLA_DOBLE_CIERRA
    "comillas bajas",   // CAR_COMILLA_BAJA
    "comillas latinas de apertura",   // CAR_COMILLA_LATINA_ABRE
    "comillas latinas de cierre",   // CAR_COMILLA_LATINA_CIERRA
    "puntos suspensivos (un solo carácter)",   // CAR_PUNTOS_SUSPENSIVOS
    "viñeta (punto de lista)",   // CAR_VINETA
    "euro",   // CAR_EURO
    "libra",   // CAR_LIBRA
    "yen",   // CAR_YEN
    "centavo",   // CAR_CENTAVO
    "signo de grados",   // CAR_GRADOS
    "ordinal masculino",   // CAR_ORDINAL_MASC
    "ordinal femenino",   // CAR_ORDINAL_FEM
    "grados Celsius",   // CAR_CELSIUS
    "grados Fahrenheit",   // CAR_FAHRENHEIT
    "copyright",   // CAR_COPYRIGHT
    "marca registrada",   // CAR_REGISTRADA
    "marca comercial (TM)",   // CAR_MARCA
    "más o menos",   // CAR_MAS_MENOS
    "signo de multiplicar",   // CAR_POR
    "signo de dividir",   // CAR_ENTRE
    "elevado a dos",   // CAR_AL_CUADRADO
    "elevado a tres",   // CAR_AL_CUBO
    "un medio",   // CAR_UN_MEDIO
    "un cuarto",   // CAR_UN_CUARTO
    "tres cuartos",   // CAR_TRES_CUARTOS
    "micro",   // CAR_MICRO
    "signo de sección",   // CAR_SECCION
    "signo de párrafo",   // CAR_PARRAFO
    "por mil",   // CAR_POR_MIL
    "menor o igual",   // CAR_MENOR_IGUAL
    "mayor o igual",   // CAR_MAYOR_IGUAL
    "distinto de",   // CAR_DISTINTO
    "aproximadamente igual",   // CAR_APROX
    "infinito",   // CAR_INFINITO
    "raíz cuadrada",   // CAR_RAIZ
    "letra griega pi",   // CAR_PI
    "flecha a la izquierda",   // CAR_FLECHA_IZQ
    "flecha a la derecha",   // CAR_FLECHA_DER
    "flecha hacia arriba",   // CAR_FLECHA_ARRIBA
    "flecha hacia abajo",   // CAR_FLECHA_ABAJO
    "marca de visto",   // CAR_VISTO
    "aspa",   // CAR_ASPA
    "estrella",   // CAR_ESTRELLA
    "corazón",   // CAR_CORAZON
    "el aviso largo no se recorre entero o los botones no quedan a la vista",   // TXT_AVISO_LARGO_MAL
    "el aviso no enseña bien U+%04X (el carácter con su código, o su nombre si la pantalla no lo tiene)",   // TXT_NOMBRE_CARACTER_MAL
    "cambiar el idioma cambia el teclado USB",   // USB_EL_IDIOMA_CAMBIA_EL_TECLADO
    "Escrito el archivo (1 salto de línea). Guárdalo en el ordenador.",   // ESCRITO_EL_ARCHIVO_1_LINEA
    "Se saltó 1 carácter que no sale con este teclado.",   // TXT_SE_SALTO_1_CARACTER
    "Se saltaron %u caracteres que no salen con este teclado.",   // TXT_SE_SALTARON_N_CARACTERES
    "Escribir con parecidos",   // ESCRIBIR_CON_PARECIDOS
    "«Escribir con parecidos» lo cambia por «%s».",   // TXT_PARECIDOS_ESE
    "«Escribir con parecidos» cambia 1 de ellos por uno parecido que sí sale: %s por «%s».",   // TXT_PARECIDOS_1_DE_N
    "«Escribir con parecidos» cambia %u de ellos por otros parecidos que sí salen (por ejemplo, %s por «%s»).",   // TXT_PARECIDOS_N
    "Se cambió 1 carácter por uno parecido.",   // TXT_SE_CAMBIO_1_PARECIDO
    "Se cambiaron %u caracteres por otros parecidos.",   // TXT_SE_CAMBIARON_N_PARECIDOS
    "el aviso no se cierra con «Atrás» o con la tecla de retroceso (foco en %s)",   // TXT_ATRAS_O_RETROCESO_NO_SALE
    "con parecidos escribió %u teclas (debían ser %u) o no dice cuántos cambió",   // TXT_PARECIDOS_MAL
    "Pon el cursor en un editor de texto vacío (Bloc de notas, Mousepad), nunca en una terminal ni en VS Code.\nTardará %s. Cualquier tecla lo para.",   // AVISO_EDITOR_TXT_TARDARA
    "Escribiendo el archivo: %u %%\nQuedan %s. Cualquier tecla lo para.",   // ESCRIBIENDO_EL_ARCHIVO_PCT
    "Escrito el archivo (%u saltos de línea). Guárdalo en el ordenador.",   // ESCRITO_EL_ARCHIVO_N_LINEAS
    "unos %u min",   // TIEMPO_UNOS_MIN
    "unos %u s",   // TIEMPO_UNOS_S
    "\xEF\x8A\x87" "  Escribir por USB",   // ESCRIBIR_POR_USB_ARCHIVO
    "Escribir un .txt: un Intro por línea, cuenta atrás de 5 s, por trozos y parar",   // ESCRIBIR_UN_TXT_INTRO_EN_CADA
    "no sale la cuenta atrás de 5 s encima de todo",   // TXT_NO_SALE_LA_CUENTA_ATRAS_5
    "escribió %u teclas (debían ser %u) y %u Intro de salto de línea, o un Intro sin marca",   // TXT_TECLAS_E_INTRO_MAL
    "al acabar, la copia del .txt sigue en la PSRAM",   // TXT_LA_COPIA_SIGUE_EN_LA_PSRAM
    "una tecla no para la escritura del .txt a medias",   // TXT_UNA_TECLA_NO_LO_PARA
    "bloquear no para la escritura del .txt",   // TXT_BLOQUEAR_NO_LO_PARA
    "con más de 5 minutos no pregunta antes (o el foco no está en Cancelar)",   // TXT_MAS_DE_5_MIN_NO_PREGUNTA
    "Un .txt subido por la web se escribe por USB desde el lector (teclado español e inglés)",   // UN_TXT_SUBIDO_POR_LA_WEB_SE_ESCRIBE
    "el lector no abre el archivo subido o no tiene el botón «Escribir por USB»",   // TXTW_EL_BOTON_NO_ESTA
    "el archivo no llega igual: %u bytes subidos y %u al abrirlo",   // TXTW_NO_LLEGA_IGUAL
    "con el teclado español no sale todo: %u caracteres que no salen, %u tabuladores y %u signos dudosos (tendrían que ser 0)",   // TXTW_ESPANOL_NO_SALE_TODO
    "con el teclado %s no empieza a escribir: %s",   // TXTW_NO_EMPIEZA
    "con el teclado %s: %u teclas y %u Intro, en vez de %u y %u",   // TXTW_TECLAS_MAL
    "con el teclado inglés (EE. UU.): no avisa del carácter %s de la línea %u o no ofrece «Escribir el resto»: %s",   // TXTW_EN_INGLES_NO_AVISA
    "no se pudo cambiar el teclado USB para la prueba o dejarlo como estaba (Configuración → Teclado USB)",   // TXTW_NO_SE_PUDO_DEJAR_EL_TECLADO
    "prueba_es.txt (%u bytes, %u saltos de línea) llega igual; con el teclado español, entero (%u teclas); con el inglés (EE. UU.), avisa de %u caracteres (el primero, %s) y escribe el resto",   // TXTW_TODO_BIEN
    "un .txt con un Tab: no avisa antes o no lo escribe con la tecla Tab (%u Tab; %u teclas de %u)",   // TXT_EL_TAB_NO_AVISA_O_NO_SALE
    "un carácter que no sale: el aviso no dice cuál, dónde o en singular/plural, o «Escribir el resto» no se lo salta (%u teclas de %u)",   // TXT_EL_CARACTER_QUE_NO_SALE_MAL
    "3 líneas y %u líneas (%u teclas, por trozos) con un Intro por línea y ninguno más; una tecla y bloquear lo paran; %u min: pregunta antes; un Tab: avisa y sale con la tecla Tab; un carácter que no sale: lo enseña (o dice su nombre), dice dónde y se salta o se cambia por uno parecido; el aviso largo se recorre entero con los botones a la vista; «Atrás» y la tecla de retroceso lo cierran",   // TXT_TODO_BIEN_RESUMEN
    "Entrar aprobando en el T-Deck: número, caduca, un solo uso y bloqueo",   // ENTRAR_APROBANDO_EN_EL_TDECK
    "no crea la petición o el número no es el esperado (1120)",   // APR_NO_CREA_LA_PETICION
    "acepta dos peticiones a la vez",   // APR_DOS_PETICIONES_A_LA_VEZ
    "con otro código se ve la petición",   // APR_OTRO_CODIGO_VE_LA_PETICION
    "la petición no espera la respuesta del T-Deck",   // APR_NO_ESPERA_LA_RESPUESTA
    "el «Sí» no llega o vale más de una vez",   // APR_EL_SI_VALE_MAS_DE_UNA_VEZ
    "la petición no caduca a tiempo",   // APR_NO_CADUCA
    "un «Sí» no pone a cero los «No» seguidos",   // APR_UN_SI_NO_PONE_A_CERO
    "el «No» no llega al navegador",   // APR_EL_NO_NO_LLEGA
    "tras %u «No» seguidos no se bloquea 5 min",   // APR_NO_SE_BLOQUEA
    "el bloqueo no se acaba a los 5 min",   // APR_EL_BLOQUEO_NO_SE_ACABA
    "al apagar Transferir queda algo de la petición",   // APR_OLVIDAR_DEJA_ALGO
    "no lee el código de la petición",   // APR_NO_LEE_EL_CODIGO
    "número de 4 cifras; caduca a los %u s; el «Sí» vale una sola vez; %u «No» seguidos = %u min sin peticiones; un «Sí» los pone a cero",   // APR_TODO_BIEN
    "Botones «Escribir por USB» de Transferir (ordenador de mentira)",   // BOTONES_ESCRIBIR_POR_USB_DE_TRANSFERIR
    "«%s»: le llegaron %u teclas (debían ser %u), o un Intro o un Tab",   // BOTON_USB_DE_TRANSFERIR_MAL
    "clave del Wi-Fi, dirección y contraseña web: %u teclas, sin Intro ni Tab",   // BOTONES_USB_DE_TRANSFERIR_BIEN
    "Entrar aprobando en el T-Deck, con el navegador de prueba",   // ENTRAR_APROBANDO_EN_EL_TDECK_DE_VERDAD
    "la página no se entera de que se entra aprobando: %s",   // APR_MODO_MAL
    "aprobando, entra con la contraseña web (o cuenta como fallo): %s",   // APR_ENTRA_CON_LA_CONTRASENA
    "pedir permiso: %s",   // APR_PEDIR_MAL
    "el T-Deck no enseña «¿Dejar entrar?» con el número %s (o el foco no está en «No»)",   // APR_EL_PANEL_NO_ENSENA_EL_NUMERO
    "mientras el T-Deck no responde, no dice que espere: %s",   // APR_NO_ESPERA
    "el «No» no llega al navegador (o el panel sigue a la vista): %s",   // APR_EL_NO_NO_LLEGA_2
    "el «Sí» no abre la sesión: %s",   // APR_EL_SI_NO_ABRE_LA_SESION
    "el número (%s) sale en el T-Deck; «No» no deja entrar; «Sí» abre la sesión una sola vez; aprobando, la contraseña no vale",   // APR_TDECK_TODO_BIEN
    "No se puede escribir: lleva letras que no están en el teclado inglés (EE. UU.), como la ñ o las tildes. Si el ordenador tiene el teclado en español, elige «Español» en Configuración → Teclado USB.",   // NO_SE_PUEDE_ESCRIBIR_LLEVA
    "No se puede escribir: lleva algún carácter que no está en el teclado español.",   // NO_SE_PUEDE_ESCRIBIR_LLEVA_ALGUN
    "Escribir",   // ESCRIBIR
    "\xEF\x80\x8C" "  Escribir igual",   // ESCRIBIR_IGUAL
    "\xEF\x80\x8D" "  Cancelar",   // CANCELAR
    "Distribución: %s",   // DISTRIBUCION
    "inglés (EE. UU.)",   // INGLES_EE_UU
    "español (España)",   // ESPANOL_ESPANA
    "Velocidad: %s",   // VELOCIDAD
    "Ritmo natural: %s",   // RITMO_NATURAL
    "lenta",   // LENTA
    "normal",   // NORMAL
    "No se pudo guardar el ajuste. (E-NVS-06)",   // NO_SE_PUDO_GUARDAR_EL_AJUSTE
    "Inglés (EE. UU.): solo letras sin tildes ni ñ, cifras y los signos de ese teclado. El ordenador también tiene que tener el teclado en inglés (EE. UU.).",   // INGLES_EE_UU_SOLO_LETRAS_SIN
    "Español (España): el ordenador también tiene que tener el teclado en español.",   // ESPANOL_ESPANA_EL_ORDENADOR
    "Lenta: unas 8 letras por segundo, por si el ordenador se come alguna.",   // LENTA_UNAS_8_LETRAS_POR_SEGUNDO
    "Normal: unas 20 letras por segundo.",   // NORMAL_UNAS_20_LETRAS_POR
    "Ritmo natural: el tiempo entre una tecla y la siguiente cambia un poco al azar, como cuando escribe una persona. Tarda algo más: unas décimas de segundo en una contraseña de 20 letras.",   // RITMO_NATURAL_EL_TIEMPO_ENTRE
    "Sin ritmo natural: la misma pausa entre todas las teclas (lo más rápido).",   // SIN_RITMO_NATURAL_LA_MISMA
    "Texto de prueba",   // TEXTO_DE_PRUEBA
    "Por el cable USB, el T-Deck es solo un teclado: en cada contraseña guardada puede escribir en el ordenador el usuario y la contraseña. Nunca pulsa Intro.",   // POR_EL_CABLE_USB_EL_T_DECK_ES_2
    "\xEF\x84\x9C" "  Escribir un texto de prueba",   // ESCRIBIR_UN_TEXTO_DE_PRUEBA
    "El ordenador tiene que tener la misma distribución de teclado que elijas aquí: si salen letras o signos cambiados, es que no coinciden. En Android: Ajustes → Sistema → Idiomas → Teclado físico, y elige el mismo. En Windows y en la Raspberry Pi: la distribución del teclado de sus ajustes.",   // EL_ORDENADOR_TIENE_QUE_TENER_LA
    "Con el español, cinco signos pueden salir distintos según el ordenador: ~ ^ ` ´ ¨. Si lo que vas a escribir lleva alguno, el T-Deck avisa antes. Las contraseñas «Fácil de recordar» no llevan ninguno.",   // CON_EL_ESPANOL_CINCO_SIGNOS
    "El Bloq Mayús del ordenador se quita antes de escribir y se vuelve a poner después. «Lenta» sirve si el ordenador se come letras.",   // EL_BLOQ_MAYUS_DEL_ORDENADOR_SE
    "Conecta el cable USB solo cuando la Bóveda ya esté en marcha, y solo a ordenadores tuyos: antes de que arranque (y mientras está M5Launcher), el USB de fábrica del chip deja que un ordenador lo reinicie o lo ponga en modo descarga.",   // CONECTA_EL_CABLE_USB_SOLO_CUANDO
    "%s: %u teclas pulsadas, se esperaban %u",   // TECLAS_PULSADAS_SE_ESPERABAN
    "%s: la tecla %u es %02X+%02X y debía ser %02X+%02X",   // LA_TECLA_ES_Y_DEBIA_SER
    "el USB no se encendió al arrancar",   // EL_USB_NO_SE_ENCENDIO_AL
    "se presenta como %04X:%04X (debe ser 303A:4004)",   // SE_PRESENTA_COMO_DEBE_SER_303A
    "clase del dispositivo %02X (debe ser 00: la dice la interfaz)",   // CLASE_DEL_DISPOSITIVO_DEBE_SER
    "dentro hay %u teclados, %u ratones y %u cosas más (debe ser 1, 1 y 0)",   // TECLADO_Y_RATON_DENTRO_MAL
    "%u interfaces, %u de teclado (debe ser 1 y 1: nada más que el teclado y el ratón)",   // INTERFACES_DE_TECLADO_DEBE_SER_1
    "lleva un descriptor de varias funciones juntas (IAD): no debe",   // LLEVA_UN_DESCRIPTOR_DE_VARIAS
    "el número de serie es la MAC del T-Deck: no debe",   // EL_NUMERO_DE_SERIE_ES_LA_MAC_DEL
    "número de serie «%s» (debe ser «0001», fijo)",   // NUMERO_DE_SERIE_DEBE_SER_0001
    "303A:4004, versión %X.%02X, 1 interfaz (teclado y ratón), sin puerto serie ni pendrive; n.º de serie fijo (no la MAC). Ordenador: %s",   // N_303A_4004_VERSION_1_INTERFAZ
    "ninguno ahora",   // NINGUNO_AHORA
    "conectado",   // CONECTADO
    "compilado con puerto serie, pendrive o DFU por USB",   // COMPILADO_CON_PUERTO_SERIE
    "los cables USB del chip siguen en el USB de fábrica (el que deja reiniciar y poner el modo descarga)",   // LOS_CABLES_USB_DEL_CHIP_SIGUEN
    "está puesto el aviso de «arrancar en modo descarga»",   // ESTA_PUESTO_EL_AVISO_DE_ARRANCAR
    "compilado sin puerto serie, pendrive ni DFU; los cables USB van al teclado, no al USB de fábrica. Último reinicio: %s",   // COMPILADO_SIN_PUERTO_SERIE
    "LO PIDIÓ UN ORDENADOR POR USB (antes de que arrancara la Bóveda)",   // LO_PIDIO_UN_ORDENADOR_POR_USB
    "no lo pidió un ordenador por USB",   // NO_LO_PIDIO_UN_ORDENADOR_POR_USB
    "no hay memoria (PSRAM)",   // NO_HAY_MEMORIA_PSRAM
    "no se pudo preparar (español)",   // NO_SE_PUDO_PREPARAR_ESPANOL
    "no terminó de escribir (español)",   // NO_TERMINO_DE_ESCRIBIR_ESPANOL
    "español",   // ESPANOL
    "se quedó una tecla pulsada o pulsó Intro",   // SE_QUEDO_UNA_TECLA_PULSADA_O
    "no se pudo preparar (inglés)",   // NO_SE_PUDO_PREPARAR_INGLES
    "no terminó de escribir (inglés)",   // NO_TERMINO_DE_ESCRIBIR_INGLES
    "inglés",   // INGLES
    "no terminó de escribir (inglés, normal)",   // NO_TERMINO_DE_ESCRIBIR_INGLES_2
    "«Lenta» no es más lenta que «Normal»",   // LENTA_NO_ES_MAS_LENTA_QUE_NORMAL
    "«Ab1ñ@á» en español y «A@z;» en inglés: cada tecla con sus modificadores, todas sueltas al acabar; «Lenta» tarda más",   // AB1N_A_EN_ESPANOL_Y_A_Z_EN
    "no se pudo preparar",   // NO_SE_PUDO_PREPARAR
    "no terminó de escribir",   // NO_TERMINO_DE_ESCRIBIR
    "%u Tab (en la tecla %u): debe haber 1, tras «usuario»",   // TAB_EN_LA_TECLA_DEBE_HABER_1
    "pulsó Intro",   // PULSO_INTRO
    "un salto de línea o un Tab dentro del texto no se rechaza",   // UN_SALTO_DE_LINEA_O_UN_TAB
    "empieza a escribir un texto con salto de línea",   // EMPIEZA_A_ESCRIBIR_UN_TEXTO_CON
    "el teclado USB de verdad acepta un Intro",   // EL_TECLADO_USB_DE_VERDAD_ACEPTA
    "un solo Tab, entre usuario y contraseña; un texto con salto de línea o Tab no se escribe; el teclado de verdad rechaza Intro",   // UN_SOLO_TAB_ENTRE_USUARIO_Y
    "la ñ en inglés no se rechaza",   // LA_N_EN_INGLES_NO_SE_RECHAZA
    "empieza a escribir una ñ en inglés",   // EMPIEZA_A_ESCRIBIR_UNA_N_EN
    "la «~» en español no sale como dudosa",   // LA_EN_ESPANOL_NO_SALE_COMO
    "una «Fácil de recordar» no sale igual en inglés",   // UNA_FACIL_DE_RECORDAR_NO_SALE
    "el texto de prueba en español no se puede escribir entero",   // EL_TEXTO_DE_PRUEBA_EN_ESPANOL_NO
    "el texto de prueba en inglés no se puede escribir entero",   // EL_TEXTO_DE_PRUEBA_EN_INGLES_NO
    "la ñ en inglés no se escribe; la «~» en español avisa antes; «Fácil de recordar» y los textos de prueba se escriben enteros",   // LA_N_EN_INGLES_NO_SE_ESCRIBE_LA
    "con Bloq Mayús",   // CON_BLOQ_MAYUS
    "el Bloq Mayús del ordenador no quedó como estaba",   // EL_BLOQ_MAYUS_DEL_ORDENADOR_NO
    "con un Bloq Mayús que no se quita, no avisa",   // CON_UN_BLOQ_MAYUS_QUE_NO_SE
    "con un Bloq Mayús que no se quita, escribió algo",   // CON_UN_BLOQ_MAYUS_QUE_NO_SE_2
    "Bloq Mayús → «Ab» → Bloq Mayús, y queda como estaba; si el ordenador no lo quita, no escribe nada",   // BLOQ_MAYUS_AB_BLOQ_MAYUS_Y_QUEDA
    "cancelar no para",   // CANCELAR_NO_PARA
    "al cancelar: %u teclas, %s",   // AL_CANCELAR_TECLAS
    "el plan sigue en la RAM",   // EL_PLAN_SIGUE_EN_LA_RAM
    "una tecla pulsada",   // UNA_TECLA_PULSADA
    "al quitar el cable no para (o el plan sigue en la RAM)",   // AL_QUITAR_EL_CABLE_NO_PARA_O_EL
    "si el ordenador no recoge las teclas, no para",   // SI_EL_ORDENADOR_NO_RECOGE_LAS
    "cancelar para tras 3 teclas y suelta todo; quitar el cable para (a los %lu informes); si el ordenador no las recoge, para; el plan siempre sale de la RAM",   // CANCELAR_PARA_TRAS_3_TECLAS_Y
    "no sale la cuenta atrás (3) encima, con el teclado para ella",   // NO_SALE_LA_CUENTA_ATRAS_3_ENCIMA
    "se cancela sola, sin tocar nada",   // SE_CANCELA_SOLA_SIN_TOCAR_NADA
    "una tecla no la cancela (o escribió algo)",   // UNA_TECLA_NO_LA_CANCELA_O
    "al cancelar, el teclado no vuelve a la pantalla de antes",   // AL_CANCELAR_EL_TECLADO_NO_VUELVE
    "Atrás no la cancela",   // ATRAS_NO_LA_CANCELA
    "no termina de escribir: %s",   // NO_TERMINA_DE_ESCRIBIR
    "escribió %u teclas (debían ser 11, sin Intro)",   // ESCRIBIO_TECLAS_DEBIAN_SER_11
    "con «~» no avisa antes (o el foco no está en «Cancelar»)",   // CON_NO_AVISA_ANTES_O_EL_FOCO_NO
    "«Cancelar» del aviso no cancela",   // CANCELAR_DEL_AVISO_NO_CANCELA
    "cuenta atrás de 3 s encima de todo; una tecla y Atrás la cancelan sin escribir nada; entera escribe las 11 teclas y avisa; con «~», primero el aviso",   // CUENTA_ATRAS_DE_3_S_ENCIMA_DE
    "con la bóveda bloqueada empieza a escribir",   // CON_LA_BOVEDA_BLOQUEADA_EMPIEZA
    "bloquear en mitad de la cuenta atrás no la para",   // BLOQUEAR_EN_MITAD_DE_LA_CUENTA
    "sin ordenador empieza a escribir",   // SIN_ORDENADOR_EMPIEZA_A_ESCRIBIR
    "los botones no se pintan en gris sin ordenador y en color con él",   // LOS_BOTONES_NO_SE_PINTAN_EN_GRIS
    "bloqueada no empieza y bloquear la para; sin ordenador no empieza; botones en gris sin ordenador y en color con él",   // BLOQUEADA_NO_EMPIEZA_Y_BLOQUEAR
    "el plan no está en la PSRAM",   // EL_PLAN_NO_ESTA_EN_LA_PSRAM
    "no empieza",   // NO_EMPIEZA_2
    "las teclas ya escritas no se borran de la RAM",   // LAS_TECLAS_YA_ESCRITAS_NO_SE
    "al acabar, el plan sigue en la RAM",   // AL_ACABAR_EL_PLAN_SIGUE_EN_LA
    "la RAM interna libre bajó %ld bytes",   // LA_RAM_INTERNA_LIBRE_BAJO_BYTES
    "el plan va en la PSRAM, cada tecla se borra al escribirla y al acabar sale entero; RAM interna: %+ld B",   // EL_PLAN_VA_EN_LA_PSRAM_CADA
    "la distribución, la velocidad o el ritmo no se guardan en la NVS",   // LA_DISTRIBUCION_O_LA_VELOCIDAD
    "no se pudieron dejar como estaban",   // NO_SE_PUDIERON_DEJAR_COMO
    "se guardan en la NVS (clave «usb») y quedan como estaban: %s, %s, ritmo natural: %s; cambiar el idioma no los toca",   // SE_GUARDAN_EN_LA_NVS_CLAVE_USB_Y
    "sin ritmo natural, las pausas no son todas iguales (%u y %u ms)",   // SIN_RITMO_NATURAL_LAS_PAUSAS_NO
    "con ritmo natural, una pausa se sale de lo previsto: %u ms (debe ir de %u a %u)",   // CON_RITMO_NATURAL_UNA_PAUSA_SE
    "con ritmo natural, las pausas casi no cambian (%u distintas)",   // CON_RITMO_NATURAL_LAS_PAUSAS_CASI
    "con ritmo natural, la media de las pausas es %u ms (debe ir de %u a %u)",   // CON_RITMO_NATURAL_LA_MEDIA
    "pausas de %u a %u ms (media: %u; sin ritmo natural, siempre %u), %u distintas",   // PAUSAS_DE_A_MS_MEDIA_SIN_RITMO
    "%s%sgrabando… (si se cortó la luz, se cerrará con lo grabado)",   // GRABANDO_SI_SE_CORTO_LA_LUZ_SE
    " · recuperada tras un corte",   // RECUPERADA_TRAS_UN_CORTE
    "No se pudo guardar en la microSD: no se ha grabado nada. (E-AUD-06)",   // NO_SE_PUDO_GUARDAR_EN_LA_MICROSD_5
    "Un momento: está terminando otra cosa.",   // UN_MOMENTO_ESTA_TERMINANDO_OTRA
    "Guardando… Vuelve a intentarlo en un momento.",   // GUARDANDO_VUELVE_A_INTENTARLO_EN
    "Ya hay 200 grabaciones: borra alguna para grabar otra.",   // YA_HAY_200_GRABACIONES_BORRA
    "No se puede leer el espacio libre de la microSD. (E-AUD-07)",   // NO_SE_PUEDE_LEER_EL_ESPACIO
    "Queda muy poco espacio en la microSD: no se puede grabar. Borra algo primero.",   // QUEDA_MUY_POCO_ESPACIO_EN_LA
    "No hay memoria (PSRAM) para grabar. (E-AUD-08)",   // NO_HAY_MEMORIA_PSRAM_PARA_GRABAR
    "El generador aleatorio no responde: no se puede cifrar. (E-TRNG-12)",   // EL_GENERADOR_ALEATORIO_NO_2
    "No se pudo crear la carpeta de las grabaciones en la microSD. (E-AUD-09)",   // NO_SE_PUDO_CREAR_LA_CARPETA_DE
    "No se puede grabar: %s.",   // NO_SE_PUEDE_GRABAR
    "No hay memoria para grabar. (E-AUD-10)",   // NO_HAY_MEMORIA_PARA_GRABAR
    "Poco espacio en la microSD: solo caben %s. Se parará sola entonces.",   // POCO_ESPACIO_EN_LA_MICROSD_SOLO
    " Ojo: la microSD iba lenta y se perdió sonido.",   // OJO_LA_MICROSD_IBA_LENTA_Y_SE
    " Ojo: se perdieron %lu trocitos de sonido.",   // OJO_SE_PERDIERON_TROCITOS_DE
    " Sin cortes.",   // SIN_CORTES
    "Grabación guardada (%s).%s%s",   // GRABACION_GUARDADA
    " El sonido llegó al tope (sonará rasgado): prueba «Micrófono: Baja».",   // EL_SONIDO_LLEGO_AL_TOPE_SONARA
    "La grabación está en la microSD, pero no se pudo apuntar en la lista: se arreglará sola en un momento o al volver a entrar. (E-AUD-11)",   // LA_GRABACION_ESTA_EN_LA_MICROSD
    "La microSD falló al guardar el sonido: se conservará lo grabado hasta ese momento. (E-AUD-12)",   // LA_MICROSD_FALLO_AL_GUARDAR_EL
    "No se puede escuchar: %s.",   // NO_SE_PUEDE_ESCUCHAR
    "No hay memoria (PSRAM) para escuchar. (E-AUD-13)",   // NO_HAY_MEMORIA_PSRAM_PARA
    "Un momento: la tarea de fondo está ocupada.",   // UN_MOMENTO_LA_TAREA_DE_FONDO
    "Esta grabación está dañada a partir de aquí (no descifra): se ha parado. (E-AUD-14)",   // ESTA_GRABACION_ESTA_DANADA_A
    "Esta grabación está dañada (un trozo no descifra): se ha parado. (E-AUD-15)",   // ESTA_GRABACION_ESTA_DANADA_UN
    "Al sonar se cortó %lu veces (%lu sin sonido a tiempo).",   // AL_SONAR_SE_CORTO_VECES_SIN
    "Ha sonado entera, sin cortes.",   // HA_SONADO_ENTERA_SIN_CORTES
    "Grabación borrada (sobrescrita con ceros y borrada).",   // GRABACION_BORRADA_SOBRESCRITA
    "Grabación borrada de la microSD; la lista se arreglará al volver a entrar.",   // GRABACION_BORRADA_DE_LA_MICROSD
    "Borrada de la microSD, pero la tarjeta falló al sobrescribirla con ceros antes. Va cifrada: sin tu contraseña no se puede oír. (E-AUD-18)",   // BORRADA_SIN_SOBRESCRIBIR_ENTERA
    "Borrando en un momento…",   // BORRANDO_EN_UN_MOMENTO
    "Borrando de forma segura (sobrescribiendo con ceros)…",   // BORRANDO_DE_FORMA_SEGURA
    "Borrando de forma segura… %u %%",   // BORRANDO_DE_FORMA_SEGURA_2
    "No se pudo borrar de la microSD (¿se ha quitado?). La grabación sigue en la lista. (E-AUD-16)",   // NO_SE_PUDO_BORRAR_DE_LA_MICROSD
    "¿Borrar «%s»? Se sobrescribe con ceros y se borra. No se puede deshacer.",   // BORRAR_SE_SOBRESCRIBE_CON_CEROS
    "\xEF\x8B\xAD" "  Borrar",   // BORRAR_4
    "Cancelar",   // CANCELAR_2
    "Nombre guardado.",   // NOMBRE_GUARDADO
    "No se pudo guardar el nombre en la microSD. (E-AUD-17)",   // NO_SE_PUDO_GUARDAR_EL_NOMBRE_EN
    "Escribe un nombre.",   // ESCRIBE_UN_NOMBRE
    "Guardando otra cosa: vuelve a intentarlo en un momento.",   // GUARDANDO_OTRA_COSA_VUELVE_A
    "Parar y guardar",   // PARAR_Y_GUARDAR
    "Guardando…",   // GUARDANDO_2
    "Grabar",   // GRABAR
    "Tecla del micrófono: empieza y para. Hasta 2 horas.",   // TECLA_DEL_MICROFONO_EMPIEZA_Y_2
    "Tecla del micrófono: empieza y para. Queda muy poco espacio en la microSD.",   // TECLA_DEL_MICROFONO_EMPIEZA_Y_3
    "Tecla del micrófono: empieza y para. Hasta 2 horas por grabación.",   // TECLA_DEL_MICROFONO_EMPIEZA_Y_4
    "Tecla del micrófono: empieza y para. Hasta %s (lo que cabe en la microSD).",   // TECLA_DEL_MICROFONO_EMPIEZA_Y_5
    "Cifrado mientras graba. Salir o la tecla del micrófono lo paran y lo guardan. Si se bloquea, sigue grabando.",   // CIFRADO_MIENTRAS_GRABA_BLOQUEAR
    "GRABANDO  %s / %s",   // GRABANDO_TIEMPO
    "Aún no hay grabaciones.",   // AUN_NO_HAY_GRABACIONES
    "Grabadora",   // GRABADORA
    "GRABANDO  0:00",   // GRABANDO_0_00
    "Micrófono:",   // MICROFONO_2
    "Grabaciones",   // GRABACIONES
    "(ya no está)",   // YA_NO_ESTA
    "\xEF\x81\x8C" "  Pausa",   // PAUSA
    "\xEF\x81\x8B" "  Escuchar",   // ESCUCHAR
    "Volumen %u",   // VOLUMEN
    "¿Guardar o descartar cambios? Has cambiado el nombre de la grabación.",   // GUARDAR_O_DESCARTAR_CAMBIOS_HAS
    "Descartar",   // DESCARTAR
    "Seguir aquí",   // SEGUIR_AQUI
    "Escuchar",   // ESCUCHAR_2
    "Volumen",   // VOLUMEN_2
    "Nombre:",   // NOMBRE
    "Nombre de la grabación",   // NOMBRE_DE_LA_GRABACION
    "\xEF\x83\x87" "  Guardar nombre",   // GUARDAR_NOMBRE
    "\xEF\x8B\xAD" "  Borrar (borrado seguro)",   // BORRAR_BORRADO_SEGURO
    "Ya van 2 horas (lo máximo): se ha parado y guardado.",   // YA_VAN_2_HORAS_LO_MAXIMO_SE_HA
    "No cabe más en la microSD: se ha parado y guardado.",   // NO_CABE_MAS_EN_LA_MICROSD_SE_HA
    "Batería muy baja: se ha parado y guardado lo grabado.",   // BATERIA_MUY_BAJA_SE_HA_PARADO_Y
    "No llega sonido del micrófono (por ninguna de sus dos parejas).",   // NO_LLEGA_SONIDO_DEL_MICROFONO
    "la Grabadora sigue ocupada (guardando, recuperando o borrando) tras 30 s",   // LA_GRABADORA_SIGUE_OCUPADA
    "la bóveda de prueba no está lista",   // LA_BOVEDA_DE_PRUEBA_NO_ESTA_2
    "bóveda de prueba en %s",   // BOVEDA_DE_PRUEBA_EN
    "la prueba se cortó (¿se bloqueó la bóveda?): no se ha tocado nada",   // LA_PRUEBA_SE_CORTO_SE_BLOQUEO_LA
    "al terminar, la Grabadora se queda ocupada",   // AL_TERMINAR_LA_GRABADORA_SE
    "no empieza a grabar: %s",   // NO_EMPIEZA_A_GRABAR
    "no llega a grabar (paso %d)",   // NO_LLEGA_A_GRABAR_PASO
    "no termina de guardar (paso %d)",   // NO_TERMINA_DE_GUARDAR_PASO
    "no está en la lista",   // NO_ESTA_EN_LA_LISTA_2
    "sigue «grabando» en la lista",   // SIGUE_GRABANDO_EN_LA_LISTA
    "la grabación no está en la lista",   // LA_GRABACION_NO_ESTA_EN_LA_LISTA
    "el .wav no se abre (¿no descifra o le falta el final?)",   // EL_WAV_NO_SE_ABRE_NO_DESCIFRA_O
    "la lista dice %lu bytes y el archivo %lu",   // LA_LISTA_DICE_BYTES_Y_EL_ARCHIVO
    "un bloque no descifra (a partir del byte %lu del .wav)",   // UN_BLOQUE_NO_DESCIFRA_A_PARTIR
    "el .wav tiene %lu bytes y debería tener %lu",   // EL_WAV_TIENE_BYTES_Y_DEBERIA
    "la cabecera del .wav no es la esperada",   // LA_CABECERA_DEL_WAV_NO_ES_LA
    "la muestra %lu no es la que se grabó",   // LA_MUESTRA_NO_ES_LA_QUE_SE_GRABO
    "GRABANDO",   // GRABANDO
    "mientras graba no está apuntada como «grabando» en la lista",   // MIENTRAS_GRABA_NO_ESTA_APUNTADA
    "mientras graba no se ve el aviso «GRABANDO»",   // MIENTRAS_GRABA_NO_SE_VE_EL_AVISO
    "mientras graba el botón no dice «Parar y guardar»",   // MIENTRAS_GRABA_EL_BOTON_NO_DICE
    "al parar sigue el aviso «GRABANDO»",   // AL_PARAR_SIGUE_EL_AVISO_GRABANDO
    "hay %u grabaciones nuevas en vez de 1",   // HAY_GRABACIONES_NUEVAS_EN_VEZ_DE
    "no queda como guardada en la lista",   // NO_QUEDA_COMO_GUARDADA_EN_LA
    "tiene %lu bytes de audio (esperaba ~1,5–3 s)",   // TIENE_BYTES_DE_AUDIO_ESPERABA_1
    "se perdieron %lu bytes de audio",   // SE_PERDIERON_BYTES_DE_AUDIO
    "el archivo mide %ld bytes y debería medir %lu",   // EL_ARCHIVO_MIDE_BYTES_Y_DEBERIA
    "no se puede leer el archivo",   // NO_SE_PUEDE_LEER_EL_ARCHIVO
    "la cabecera del archivo no es la de una grabación cifrada",   // LA_CABECERA_DEL_ARCHIVO_NO_ES_LA
    "¡el sonido se lee sin cifrar en la microSD!",   // EL_SONIDO_SE_LEE_SIN_CIFRAR_EN
    "%s cifrados en %lu bloques; aviso rojo visible; descifra igual, sin nada en claro",   // CIFRADOS_EN_BLOQUES_AVISO_ROJO
    "falta la grabación de la prueba anterior",   // FALTA_LA_GRABACION_DE_LA_PRUEBA
    "no empieza a sonar: %s",   // NO_EMPIEZA_A_SONAR
    "no usa la copia de la PSRAM (¿no hay memoria?)",   // NO_USA_LA_COPIA_DE_LA_PSRAM_NO
    "Pausa",   // PAUSA_2
    "mientras suena, el botón no dice «Pausa»",   // MIENTRAS_SUENA_EL_BOTON_NO_DICE
    "tarda más de 0,5 s en empezar a sonar",   // TARDA_MAS_DE_0_5_S_EN_EMPEZAR_A
    "al abrir la grabación no se prepara su clave (así tardaría en empezar a sonar)",   // GP_LLAVE_NO_SE_PREPARA
    "tarda %lu ms en empezar a sonar (con la clave preparada no debería pasar de 150 ms)",   // GP_TARDA_EN_EMPEZAR
    "«Pausa» no para",   // PAUSA_NO_PARA
    "con la pausa se suelta la copia (debe quedarse hasta terminar o salir)",   // CON_LA_PAUSA_SE_SUELTA_LA_COPIA
    "la pausa no recuerda por dónde iba (byte %lu; iba por el %lu)",   // LA_PAUSA_NO_RECUERDA_POR_DONDE
    "no termina de sonar",   // NO_TERMINA_DE_SONAR
    "no llega al final: %s",   // NO_LLEGA_AL_FINAL
    "al sonar se cortó %lu veces (%lu sin sonido a tiempo)",   // AL_SONAR_SE_CORTO_VECES_SIN_2
    "al terminar no vuelve al principio",   // AL_TERMINAR_NO_VUELVE_AL
    "al terminar no se suelta la copia de la PSRAM",   // AL_TERMINAR_NO_SE_SUELTA_LA
    "tras escuchar faltan %ld B de RAM interna",   // TRAS_ESCUCHAR_FALTAN_B_DE_RAM
    "empieza en %lu ms; entera sin cortes desde la copia de la PSRAM (redibujando la pantalla); pausa y sigue en el byte %lu; copia soltada al final",   // EMPIEZA_EN_MS_ENTERA_SIN_CORTES
    "falta la grabación de la primera prueba",   // FALTA_LA_GRABACION_DE_LA_PRIMERA
    "usa la copia aunque se pidió sin ella",   // USA_LA_COPIA_AUNQUE_SE_PIDIO_SIN
    "sin copia (como las grabaciones de más de 2 min): descifrando de la microSD por trozos, entera y sin cortes, redibujando la pantalla",   // SIN_COPIA_COMO_LAS_GRABACIONES
    "no se pudo escribir la grabación de prueba en la microSD",   // NO_SE_PUDO_ESCRIBIR_LA_GRABACION
    "Prueba larga",   // PRUEBA_LARGA
    "no empieza a sonar con la copia: %s",   // NO_EMPIEZA_A_SONAR_CON_LA_COPIA
    "el salto atrás para el sonido",   // EL_SALTO_ATRAS_PARA_EL_SONIDO
    "−10 s no vuelve al principio (byte %lu)",   // N_10_S_NO_VUELVE_AL_PRINCIPIO_BYTE
    "lo descifrado en la PSRAM no es lo que se grabó",   // LO_DESCIFRADO_EN_LA_PSRAM_NO_ES
    "la copia no llega a estar entera mientras suena",   // LA_COPIA_NO_LLEGA_A_ESTAR_ENTERA
    "8 s: empieza en %lu ms, descifrada entera en %lu ms mientras suena (cada muestra bien); −10 s al momento; sin cortes",   // N_8_S_EMPIEZA_EN_MS_DESCIFRADA
    "no suena con la copia: %s",   // NO_SUENA_CON_LA_COPIA
    "al salir, la copia no se suelta",   // AL_SALIR_LA_COPIA_NO_SE_SUELTA
    "al salir, la copia no queda a cero (%lu de %lu bytes)",   // AL_SALIR_LA_COPIA_NO_QUEDA_A
    "en la pausa no se queda la copia",   // EN_LA_PAUSA_NO_SE_QUEDA_LA_COPIA
    "al bloquear, la copia no se suelta",   // AL_BLOQUEAR_LA_COPIA_NO_SE
    "al bloquear, la copia no queda a cero (%lu de %lu bytes)",   // AL_BLOQUEAR_LA_COPIA_NO_QUEDA_A
    "la segunda no suena con la copia",   // LA_SEGUNDA_NO_SUENA_CON_LA_COPIA
    "el borrado no termina",   // EL_BORRADO_NO_TERMINA
    "al borrarla, la copia no queda a cero (%lu de %lu bytes)",   // AL_BORRARLA_LA_COPIA_NO_QUEDA_A
    "la grabación borrada sigue en la lista",   // LA_GRABACION_BORRADA_SIGUE_EN_LA
    "faltan %ld B de PSRAM tras soltar las copias",   // FALTAN_B_DE_PSRAM_TRAS_SOLTAR
    "a cero (comprobado byte a byte: %lu bytes) y soltada al salir, al bloquear y al borrar la que suena",   // A_CERO_COMPROBADO_BYTE_A_BYTE
    ".wav de %lu bytes (16 kHz, mono): cabecera bien y cada muestra igual, descifrado por trozos",   // WAV_DE_BYTES_16_KHZ_MONO
    "fuera de la Grabadora, la tecla del micrófono se pone a grabar",   // FUERA_DE_LA_GRABADORA_LA_TECLA
    "la tecla no empieza a grabar: %s",   // LA_TECLA_NO_EMPIEZA_A_GRABAR
    "la tecla no para la grabación",   // LA_TECLA_NO_PARA_LA_GRABACION
    "no aparece la grabación nueva en la lista",   // NO_APARECE_LA_GRABACION_NUEVA_EN
    "la grabación no se guardó bien",   // LA_GRABACION_NO_SE_GUARDO_BIEN
    "empieza y para con la tecla (%s); fuera de su pantalla no hace nada",   // EMPIEZA_Y_PARA_CON_LA_TECLA
    "con la microSD casi llena se pone a grabar",   // CON_LA_MICROSD_CASI_LLENA_SE
    "muy poco espacio",   // MUY_POCO_ESPACIO
    "con la microSD casi llena no avisa (dice «%s»)",   // CON_LA_MICROSD_CASI_LLENA_NO
    "con la microSD casi llena apunta una grabación",   // CON_LA_MICROSD_CASI_LLENA_APUNTA
    "con 1 GB libre no empieza: %s",   // CON_1_GB_LIBRE_NO_EMPIEZA
    "no termina de guardar",   // NO_TERMINA_DE_GUARDAR
    "con 1 GB libre el límite es %lu bytes, no 2 h",   // CON_1_GB_LIBRE_EL_LIMITE_ES
    "con 1 GB libre avisa de poco espacio",   // CON_1_GB_LIBRE_AVISA_DE_POCO
    "con 40 s libres no empieza: %s",   // CON_40_S_LIBRES_NO_EMPIEZA
    "solo caben 0:40",   // SOLO_CABEN_0_40
    "con 40 s libres el límite es %lu bytes",   // CON_40_S_LIBRES_EL_LIMITE_ES
    "con 40 s libres no avisa («%s»)",   // CON_40_S_LIBRES_NO_AVISA
    "no se para sola al llegar al límite",   // NO_SE_PARA_SOLA_AL_LLEGAR_AL
    "al llegar al límite no se guarda",   // AL_LLEGAR_AL_LIMITE_NO_SE_GUARDA
    "al llegar al límite guarda %lu bytes en vez de 40000",   // AL_LLEGAR_AL_LIMITE_GUARDA_BYTES
    "casi llena: avisa y no graba; con 40 s: avisa y para ahí; el límite corta justo y guarda",   // CASI_LLENA_AVISA_Y_NO_GRABA_CON
    "no llega a grabar",   // NO_LLEGA_A_GRABAR
    "el bloqueo se queda esperando a la Grabadora",   // EL_BLOQUEO_SE_QUEDA_ESPERANDO_A
    "al bloquear no se guarda lo grabado",   // AL_BLOQUEAR_NO_SE_GUARDA_LO
    "tras releer la base de datos no está como guardada",   // TRAS_RELEER_LA_BASE_DE_DATOS_NO
    "con la clave pública; al bloquear sigue grabando sin la bóveda y, al volver a entrar, queda entera en la lista (%s)",   // AL_BLOQUEAR_SIGUE_GRABANDO
    "no escribe en la microSD",   // NO_ESCRIBE_EN_LA_MICROSD
    "el escritor no para",   // EL_ESCRITOR_NO_PARA
    "no se pudo preparar el corte en la tarjeta",   // NO_SE_PUDO_PREPARAR_EL_CORTE_EN
    "tras el corte no está como «grabando» en la lista",   // TRAS_EL_CORTE_NO_ESTA_COMO
    "la grabación cortada se borró en vez de recuperarse",   // LA_GRABACION_CORTADA_SE_BORRO_EN
    "la grabación cortada no se recupera",   // LA_GRABACION_CORTADA_NO_SE
    "no queda marcada como «recuperada»",   // NO_QUEDA_MARCADA_COMO_RECUPERADA
    "recupera %lu bytes y había %lu enteros",   // RECUPERA_BYTES_Y_HABIA_ENTEROS
    "lo recuperado no se guardó en la lista",   // LO_RECUPERADO_NO_SE_GUARDO_EN_LA
    "se cerró con lo grabado (%s, %lu bloques enteros); el trozo a medias, fuera",   // SE_CERRO_CON_LO_GRABADO_BLOQUES
    "no nota que el nombre ha cambiado",   // NO_NOTA_QUE_EL_NOMBRE_HA
    "sale sin preguntar «¿Guardar o descartar?»",   // SALE_SIN_PREGUNTAR_GUARDAR_O
    "«Descartar» no deja el nombre de antes",   // DESCARTAR_NO_DEJA_EL_NOMBRE_DE
    "la segunda vez sale sin preguntar",   // LA_SEGUNDA_VEZ_SALE_SIN
    "el nombre no termina de guardarse",   // EL_NOMBRE_NO_TERMINA_DE
    "«Guardar» no cambia el nombre",   // GUARDAR_NO_CAMBIA_EL_NOMBRE
    "el nombre nuevo no llegó a la tarjeta",   // EL_NOMBRE_NUEVO_NO_LLEGO_A_LA
    "«Borrar» no pregunta antes",   // BORRAR_NO_PREGUNTA_ANTES
    "el archivo sigue en la microSD",   // EL_ARCHIVO_SIGUE_EN_LA_MICROSD
    "sigue en la lista",   // SIGUE_EN_LA_LISTA
    "tras releer la base de datos vuelve a salir",   // TRAS_RELEER_LA_BASE_DE_DATOS
    "nombre con ñ y tildes guardado; pregunta al salir; borrada (con ceros) del índice y de la tarjeta",   // NOMBRE_CON_N_Y_TILDES_GUARDADO
    "no queda ninguna grabación de prueba",   // NO_QUEDA_NINGUNA_GRABACION_DE
    "la grabación no está dentro de la carpeta de la bóveda",   // LA_GRABACION_NO_ESTA_DENTRO_DE
    "no se puede leer la grabación",   // NO_SE_PUEDE_LEER_LA_GRABACION
    "no se pudo preparar la copia de prueba",   // NO_SE_PUDO_PREPARAR_LA_COPIA_DE
    "al borrar la carpeta de la bóveda queda la grabación",   // AL_BORRAR_LA_CARPETA_DE_LA
    "al apartar la carpeta de la bóveda, la grabación no se va con ella",   // AL_APARTAR_LA_CARPETA_DE_LA
    "al borrar lo apartado queda la grabación",   // AL_BORRAR_LO_APARTADO_QUEDA_LA
    "no se pudo borrar la carpeta de prueba",   // NO_SE_PUDO_BORRAR_LA_CARPETA_DE
    "están dentro de la carpeta de la bóveda: la autodestrucción y la coacción se las llevan",   // ESTAN_DENTRO_DE_LA_CARPETA_DE_LA
    "el micrófono (ES7210) no responde por I2C",   // EL_MICROFONO_ES7210_NO_RESPONDE_2
    "no hay PSRAM para la prueba",   // NO_HAY_PSRAM_PARA_LA_PRUEBA
    "con la pareja %s el micrófono no empieza: %s",   // CON_LA_PAREJA_EL_MICROFONO_NO
    "el chip no confirmó %u de %u escrituras (id %s, con reloj %s, con STOP %s)",   // EL_CHIP_NO_CONFIRMO_DE
    "no se lee (id %s, con reloj %s, con STOP %s): se escribe entero; %u escrituras con ACK; ganancia %s, 0x12 %02X",   // NO_SE_LEE_ID_CON_RELOJ_CON_STOP
    "pareja %s: ganancia leída %s, escrita %s (id %s, con reloj %s, con STOP %s)",   // PAREJA_GANANCIA_LEIDA_ESCRITA_ID
    "se lee %s (id %s/%s/%s); ganancia %s bien en %u parejas; 0x12 %s; %u escrituras con ACK",   // SE_LEE_ID_GANANCIA_BIEN_EN
    "con reloj",   // CON_RELOJ
    "con STOP",   // CON_STOP
    "no se queda",   // NO_SE_QUEDA
    "el micrófono no empieza o no llega sonido: %s",   // EL_MICROFONO_NO_EMPIEZA_O_NO
    "con Alta llega solo %d dB más que con Baja (Baja %d/%d, Alta %d/%d dBFS; ganancias %d y %d dB): la ganancia no cambia",   // CON_ALTA_LLEGA_SOLO_DB_MAS_QUE
    "Baja %d/%d dBFS, Alta %d/%d dBFS: Alta llega %d dB más fuerte (ganancias %d y %d dB)",   // BAJA_DBFS_ALTA_DBFS_ALTA_LLEGA
    "no se pudo grabar el silencio (%u muestras): %s",   // NO_SE_PUDO_GRABAR_EL_SILENCIO
    "no se pudo guardar en la NVS",   // NO_SE_PUDO_GUARDAR_EN_LA_NVS
    "sin tonos fijos (el que más: %d Hz, +%d dB; hacen falta %d): no hace falta filtro",   // SIN_TONOS_FIJOS_EL_QUE_MAS_HZ_DB
    "sin tonos fijos: no hace falta filtro",   // SIN_TONOS_FIJOS_NO_HACE_FALTA
    "%s%s%s: no se pudo grabar con el filtro: %s",   // NO_SE_PUDO_GRABAR_CON_EL_FILTRO
    "tono fijo %s%s%s: el filtro no lo quita (no se guarda)",   // TONO_FIJO_EL_FILTRO_NO_LO_QUITA
    "2 tonos fijos: %s, %s con el filtro; guardado: la Grabadora los quita",   // N_2_TONOS_FIJOS_CON_EL_FILTRO
    "1 tono fijo: %s con el filtro; guardado: la Grabadora lo quita",   // N_1_TONO_FIJO_CON_EL_FILTRO
    "llegó menos de 0,25 s de sonido",   // LLEGO_MENOS_DE_0_25_S_DE_SONIDO
    "la pareja %s no empieza o no llega a tiempo: %s",   // LA_PAREJA_NO_EMPIEZA_O_NO_LLEGA
    "%s: mudos",   // MUDOS
    "%s: %d/%d dB, %lu saltos",   // DB_SALTOS
    "no llega nada por ninguna pareja (%s; %s)",   // NO_LLEGA_NADA_POR_NINGUNA_PAREJA
    "%s; %s; %s. Se usa la %s",   // SE_USA_LA
    "el micrófono no empieza o no para: %s",   // EL_MICROFONO_NO_EMPIEZA_O_NO_2
    "la segunda vez el micrófono falla: %s",   // LA_SEGUNDA_VEZ_EL_MICROFONO
    "no se pudo escribir en la microSD a la vez (la carga de la prueba)",   // NO_SE_PUDO_ESCRIBIR_EN_LA
    "con la pantalla y la microSD trabajando se perdieron %lu trozos de sonido",   // CON_LA_PANTALLA_Y_LA_MICROSD
    "se perdieron %lu trozos de sonido",   // SE_PERDIERON_TROZOS_DE_SONIDO
    "llegan %lu bytes por segundo en vez de 32000 (16 kHz)",   // LLEGAN_BYTES_POR_SEGUNDO_EN_VEZ
    "mientras graba usa %ld B de RAM interna (lo acordado: unos 5 KB)",   // MIENTRAS_GRABA_USA_B_DE_RAM
    "tras grabar la primera vez faltan %ld B de RAM interna",   // TRAS_GRABAR_LA_PRIMERA_VEZ
    "cada vez que graba se queda %ld B de RAM interna",   // CADA_VEZ_QUE_GRABA_SE_QUEDA_B_DE
    "%lu B/s, 0 cortes con carga; RAM interna %ld B solo al grabar; pila libre %lu B; pico %d dBFS, tope %lu/1000; micros %s",   // B_S_0_CORTES_CON_CARGA_RAM
    "el altavoz no suena o no termina: %s",   // EL_ALTAVOZ_NO_SUENA_O_NO_TERMINA
    "desde la copia, el altavoz falla: %s",   // DESDE_LA_COPIA_EL_ALTAVOZ_FALLA
    "mientras suena usa %ld B de RAM interna (lo acordado: unos 5 KB)",   // MIENTRAS_SUENA_USA_B_DE_RAM
    "tras sonar la primera vez faltan %ld B de RAM interna",   // TRAS_SONAR_LA_PRIMERA_VEZ_FALTAN
    "cada vez que suena se queda %ld B de RAM interna",   // CADA_VEZ_QUE_SUENA_SE_QUEDA_B_DE
    "0,5 s de sonido tardan %lu ms (anillo) y %lu ms (copia) en sonar",   // N_0_5_S_DE_SONIDO_TARDAN_MS_ANILLO
    "por el anillo, el sonido se cortó %lu veces (redibujando)",   // POR_EL_ANILLO_EL_SONIDO_SE_CORTO
    "desde la copia, el sonido se cortó %lu veces (redibujando)",   // DESDE_LA_COPIA_EL_SONIDO_SE
    "0,5 s enteros en %lu ms (anillo) y %lu ms (copia), sin cortes redibujando; %ld B de RAM interna solo mientras suena",   // N_0_5_S_ENTEROS_EN_MS_ANILLO_Y_MS
    "Borrada.",   // BORRADA
    "Guardado (cifrado en la microSD).",   // GUARDADO_CIFRADO_EN_LA_MICROSD
    "Guardando lo anterior… Un momento.",   // GUARDANDO_LO_ANTERIOR_UN_MOMENTO
    "No hay memoria para guardar o la bóveda está ocupada: no ha cambiado nada. (E-BD-04)",   // NO_HAY_MEMORIA_PARA_GUARDAR_O_LA
    "La bóveda no está abierta",   // LA_BOVEDA_NO_ESTA_ABIERTA
    "El lugar elegido ya no existe",   // EL_LUGAR_ELEGIDO_YA_NO_EXISTE
    "Sin posición del GPS",   // SIN_POSICION_DEL_GPS
    "El Wi-Fi ya está trabajando: espera unos segundos.",   // EL_WI_FI_YA_ESTA_TRABAJANDO
    "Sin memoria para el Wi-Fi. (E-RED-15)",   // SIN_MEMORIA_PARA_EL_WI_FI
    "No se pudo encender el Wi-Fi (¿memoria?). (E-RED-16)",   // NO_SE_PUDO_ENCENDER_EL_WI_FI_2
    "%u redes encontradas (el Wi-Fi ya está apagado).",   // REDES_ENCONTRADAS_EL_WI_FI_YA
    "No se pudo conectar. (E-RED-17)",   // NO_SE_PUDO_CONECTAR
    "Sin redes guardadas",   // SIN_REDES_GUARDADAS
    "Sin red guardada cerca",   // SIN_RED_GUARDADA_CERCA
    "Sin conexión",   // SIN_CONEXION
    "Conectado a «%s» (señal %s).",   // CONECTADO_A_SENAL
    "Hora puesta por Internet.",   // HORA_PUESTA_POR_INTERNET
    "Hora de Internet: bien.",   // HORA_DE_INTERNET_BIEN
    "Hora de Internet: %s.",   // HORA_DE_INTERNET
    "Tiempo: %s °C, %s.",   // TIEMPO_C
    "Sin respuesta del tiempo",   // SIN_RESPUESTA_DEL_TIEMPO
    "Wi-Fi apagado.",   // WI_FI_APAGADO
    "Wi-Fi ocupado",   // WI_FI_OCUPADO
    "Sin datos",   // SIN_DATOS
    "Sin redes Wi-Fi guardadas",   // SIN_REDES_WI_FI_GUARDADAS
    "¿Encender el Wi-Fi un momento para poner la hora por Internet?",   // ENCENDER_EL_WI_FI_UN_MOMENTO
    "¿Encender el Wi-Fi un momento para actualizar el tiempo y la hora?",   // ENCENDER_EL_WI_FI_UN_MOMENTO_2
    "¿Encender el Wi-Fi un momento para actualizar el tiempo?",   // ENCENDER_EL_WI_FI_UN_MOMENTO_3
    "\xEF\x87\xAB" "  Sí, conectar",   // SI_CONECTAR
    "\xEF\x80\x8D" "  Ahora no",   // AHORA_NO
    "Actualizando…",   // ACTUALIZANDO
    "Esperando la hora de Internet…",   // ESPERANDO_LA_HORA_DE_INTERNET
    "Pon la hora en Configuración",   // PON_LA_HORA_EN_CONFIGURACION
    "Esperando la hora del GPS…",   // ESPERANDO_LA_HORA_DEL_GPS
    "Conectarse: preguntando antes",   // CONECTARSE_PREGUNTANDO_ANTES
    "Conectarse: solo (sin preguntar)",   // CONECTARSE_SOLO_SIN_PREGUNTAR
    "Redes guardadas (%u de %u)",   // REDES_GUARDADAS_DE
    "Abierta (sin contraseña)",   // ABIERTA_SIN_CONTRASENA
    "Con contraseña",   // CON_CONTRASENA
    "Ninguna todavía: busca las redes cercanas o añade una a mano.",   // NINGUNA_TODAVIA_BUSCA_LAS_REDES
    "Probando: el Wi-Fi se enciende unos segundos…",   // PROBANDO_EL_WI_FI_SE_ENCIENDE
    "El Wi-Fi está apagado. Se enciende solo un momento para el tiempo, la hora por Internet o buscar redes, y se apaga al terminar. Solo se conecta a las redes de esta lista (guardadas cifradas en la bóveda, con su contraseña).",   // EL_WI_FI_ESTA_APAGADO_SE
    "Buscar redes cercanas",   // BUSCAR_REDES_CERCANAS
    "Para añadir una",   // PARA_ANADIR_UNA
    "Añadir una red a mano",   // ANADIR_UNA_RED_A_MANO
    "Si no aparece al buscar (red oculta)",   // SI_NO_APARECE_AL_BUSCAR_RED
    "Toca para cambiarlo",   // TOCA_PARA_CAMBIARLO
    "Probar la conexión",   // PROBAR_LA_CONEXION
    "Se conecta a la red guardada con más señal, pide la hora y el tiempo, y apaga",   // SE_CONECTA_A_LA_RED_GUARDADA_CON
    "Señal %s · %s%s",   // SENAL
    "abierta",   // ABIERTA
    "con contraseña",   // CON_CONTRASENA_2
    " · ya guardada",   // YA_GUARDADA
    "Buscando redes… (el Wi-Fi se enciende unos segundos)",   // BUSCANDO_REDES_EL_WI_FI_SE
    "Redes cercanas",   // REDES_CERCANAS
    "\xEF\x80\xA1" "  Buscar otra vez",   // BUSCAR_OTRA_VEZ
    "Toca una red para guardarla (te pedirá su contraseña).",   // TOCA_UNA_RED_PARA_GUARDARLA_TE
    "Red guardada",   // RED_GUARDADA
    "Red nueva",   // RED_NUEVA
    "Ya hay una red guardada con ese nombre.",   // YA_HAY_UNA_RED_GUARDADA_CON_ESE
    "Ya hay 20 redes guardadas: borra alguna antes.",   // YA_HAY_20_REDES_GUARDADAS_BORRA
    "Sin memoria: no se ha guardado. (E-BD-05)",   // SIN_MEMORIA_NO_SE_HA_GUARDADO
    "¿Borrar esta red? El T-Deck ya no se conectará a ella.",   // BORRAR_ESTA_RED_EL_T_DECK_YA_NO
    "¿Guardar o descartar cambios?",   // GUARDAR_O_DESCARTAR_CAMBIOS
    "\xEF\x80\x8D" "  Descartar",   // DESCARTAR_2
    "\xEF\x8C\x84" "  Seguir editando",   // SEGUIR_EDITANDO
    "Nombre de la red (SSID)",   // NOMBRE_DE_LA_RED_SSID
    "Nombre exacto (mayúsculas incluidas)",   // NOMBRE_EXACTO_MAYUSCULAS
    "Contraseña del Wi-Fi",   // CONTRASENA_DEL_WI_FI
    "Vacía si la red es abierta",   // VACIA_SI_LA_RED_ES_ABIERTA
    "Se guarda cifrada en la bóveda (nunca en la NVS). Sin ñ ni tildes: el Wi-Fi no las admite.",   // SE_GUARDA_CIFRADA_EN_LA_BOVEDA
    "Por Internet (NTP), con una red guardada. Vale para los códigos de verificación.",   // POR_INTERNET_NTP_CON_UNA_RED
    "La pones tú. Se pierde al apagar y no vale para los códigos de verificación.",   // LA_PONES_TU_SE_PIERDE_AL_APAGAR
    "La da el GPS al ver los satélites. Vale para los códigos de verificación.",   // LA_DA_EL_GPS_AL_VER_LOS
    "%02d:%02d:%02d · %s\nPuesta por %s",   // PUESTA_POR
    "Sin hora todavía. %s",   // SIN_HORA_TODAVIA
    "Origen: %s",   // ORIGEN
    "Otra",   // OTRA
    "No se pudo guardar el ajuste (NVS). (E-NVS-07)",   // NO_SE_PUDO_GUARDAR_EL_AJUSTE_NVS
    "Pidiendo la hora por Internet: el Wi-Fi se enciende unos segundos…",   // PIDIENDO_LA_HORA_POR_INTERNET_EL
    "Hora y zona horaria",   // HORA_Y_ZONA_HORARIA
    "Zona horaria",   // ZONA_HORARIA
    "Poner la hora por Internet ahora",   // PONER_LA_HORA_POR_INTERNET_AHORA
    "Con una red guardada cercana",   // CON_UNA_RED_GUARDADA_CERCANA
    "Poner la hora a mano",   // PONER_LA_HORA_A_MANO
    "Día, mes, año, hora y minutos",   // DIA_MES_ANO_HORA_Y_MINUTOS
    "Toca «Origen» para cambiarlo. Solo el origen elegido pone el reloj en hora. El T-Deck no tiene pila para el reloj: al apagarlo, la hora se pierde.",   // TOCA_ORIGEN_PARA_CAMBIARLO_SOLO
    "No se pudo guardar la zona (NVS). (E-NVS-08)",   // NO_SE_PUDO_GUARDAR_LA_ZONA_NVS
    "Zona horaria cambiada.",   // ZONA_HORARIA_CAMBIADA
    "El cambio de hora de verano e invierno se hace solo.",   // EL_CAMBIO_DE_HORA_DE_VERANO_E
    "Esa fecha u hora no existe.",   // ESA_FECHA_U_HORA_NO_EXISTE
    "El origen de la hora ya no es «Manual».",   // EL_ORIGEN_DE_LA_HORA_YA_NO_ES
    "Hora puesta a mano.",   // HORA_PUESTA_A_MANO_2
    "Hora a mano",   // HORA_A_MANO
    "Día",   // DIA
    "Mes",   // MES
    "Año",   // ANO
    "Hora",   // HORA
    "Minutos",   // MINUTOS
    "\xEF\x80\x8C" "  Poner esta hora",   // PONER_ESTA_HORA
    "Hora de la zona elegida. Se pierde al apagar y no vale para los códigos de verificación.",   // HORA_DE_LA_ZONA_ELEGIDA_SE
    "%s °C · %s\nActualizado a las %s (hace %lu min)",   // C_ACTUALIZADO_A_LAS_HACE_MIN
    "%s °C · %s\nActualizado hace %lu min",   // C_ACTUALIZADO_HACE_MIN
    "Sin datos todavía (%s).",   // SIN_DATOS_TODAVIA
    "sin actualizar",   // SIN_ACTUALIZAR
    "Posición del GPS (redondeada a ~10 km)",   // POSICION_DEL_GPS_REDONDEADA_A_10
    "%s (lugar guardado)",   // LUGAR_GUARDADO
    "%s: elige un lugar guardado o espera a que el GPS vea los satélites.",   // ELIGE_UN_LUGAR_GUARDADO_O_ESPERA
    "Actualizando: el Wi-Fi se enciende unos segundos…",   // ACTUALIZANDO_EL_WI_FI_SE
    "Tiempo",   // TIEMPO
    "Dónde",   // DONDE
    "Actualizar ahora",   // ACTUALIZAR_AHORA
    "Datos de Open-Meteo (sin cuenta ni clave), por HTTPS comprobando su certificado. Solo se envían las coordenadas redondeadas a 1 decimal (unos 10 km). Al ver el menú principal se actualiza solo si el dato tiene más de 30 min y hay una red guardada cerca.",   // DATOS_DE_OPEN_METEO_SIN_CUENTA
    "Posición del GPS",   // POSICION_DEL_GPS
    "Donde estés (redondeada a ~10 km)",   // DONDE_ESTES_REDONDEADA_A_10_KM
    "(sin nombre)",   // SIN_NOMBRE
    "Puedes guardar lugares en Utilidades → GPS y lugares.",   // PUEDES_GUARDAR_LUGARES_EN
    "Tiempo de dónde",   // TIEMPO_DE_DONDE
    "Fallos antes de la pregunta final: %u",   // FALLOS_ANTES_DE_LA_PREGUNTA
    "Respuestas que se pueden fallar en ella: %u",   // RESPUESTAS_QUE_SE_PUEDEN_FALLAR
    "Espera máxima entre intentos: %u min",   // ESPERA_MAXIMA_ENTRE_INTENTOS_MIN
    "Bloqueo automático: %u min sin usarla",   // BLOQUEO_AUTOMATICO_MIN_SIN
    "No se pudo guardar el ajuste (NVS): no ha cambiado. (E-NVS-09)",   // NO_SE_PUDO_GUARDAR_EL_AJUSTE_NVS_2
    "Seguridad",   // SEGURIDAD
    "Toca una opción para cambiarla (se guarda al momento).",   // TOCA_UNA_OPCION_PARA_CAMBIARLA
    "Después, una pregunta de seguridad; si se falla, la bóveda se borra",   // DESPUES_UNA_PREGUNTA_DE
    "En esa pregunta final",   // EN_ESA_PREGUNTA_FINAL
    "Tras cada fallo hay que esperar más (1 s, 2 s, 5 s…), hasta este máximo",   // TRAS_CADA_FALLO_HAY_QUE_ESPERAR
    "Sin tocar nada, se cierra y vuelve a pedir la contraseña",   // SIN_TOCAR_NADA_SE_CIERRA_Y
    "Cambios que piden tu contraseña",   // CAMBIOS_QUE_PIDEN_TU_CONTRASENA
    "Cambiar la contraseña maestra",   // CAMBIAR_LA_CONTRASENA_MAESTRA
    "Y el código de coacción (o quitarlo)",   // Y_EL_CODIGO_DE_COACCION_O
    "Preguntas de seguridad",   // PREGUNTAS_DE_SEGURIDAD
    "De 1 a 3, con sus respuestas",   // DE_1_A_3_CON_SUS_RESPUESTAS
    "Ponerlo, cambiarlo o quitarlo",   // PONERLO_CAMBIARLO_O_QUITARLO
    "Código de recuperación nuevo",   // CODIGO_DE_RECUPERACION_NUEVO
    "El de papel; el anterior deja de valer",   // EL_DE_PAPEL_EL_ANTERIOR_DEJA_DE
    "Antes de estos cambios se vuelve a pedir la contraseña actual: cuenta como intento (si se falla muchas veces, la bóveda se bloquea y sale la pregunta de seguridad).",   // ANTES_DE_ESTOS_CAMBIOS_SE_VUELVE
    "cambiar la contraseña",   // CAMBIAR_LA_CONTRASENA_2
    "cambiar las preguntas",   // CAMBIAR_LAS_PREGUNTAS
    "cambiar el código de coacción",   // CAMBIAR_EL_CODIGO_DE_COACCION
    "crear un código de recuperación nuevo",   // CREAR_UN_CODIGO_DE_RECUPERACION
    "seguir",   // SEGUIR
    "Escribe tu contraseña actual.",   // ESCRIBE_TU_CONTRASENA_ACTUAL
    "Sin memoria. (E-BOV-08)",   // SIN_MEMORIA_2
    "No se pudo guardar el contador de intentos en la NVS (Configuración) (E-NVS-05)",   // NO_SE_PUDO_GUARDAR_EL_CONTADOR_5
    "Demasiados fallos: contesta la pregunta de seguridad.",   // DEMASIADOS_FALLOS_CONTESTA_LA
    "Contraseña incorrecta (fallos: %u de %u).",   // CONTRASENA_INCORRECTA_FALLOS_DE
    "Para %s, escribe tu contraseña maestra actual.",   // PARA_ESCRIBE_TU_CONTRASENA
    "Tu contraseña",   // TU_CONTRASENA
    "Contraseña actual",   // CONTRASENA_ACTUAL
    "Cuenta como un intento, igual que al entrar. Tarda unos segundos a propósito.",   // CUENTA_COMO_UN_INTENTO_IGUAL_QUE
    "Vuelve a Seguridad y empieza otra vez (hay que escribir antes la contraseña actual).",   // VUELVE_A_SEGURIDAD_Y_EMPIEZA
    "Contraseña cambiada. La próxima vez, entra con la nueva.",   // CONTRASENA_CAMBIADA_LA_PROXIMA
    "Preguntas de seguridad guardadas.",   // PREGUNTAS_DE_SEGURIDAD_GUARDADAS
    "Código de coacción guardado.",   // CODIGO_DE_COACCION_GUARDADO
    "Código de recuperación nuevo guardado: el anterior ya no vale.",   // CODIGO_DE_RECUPERACION_NUEVO_2
    "Ese código de coacción abre la bóveda: es tu contraseña. Pon otro distinto.",   // ESE_CODIGO_DE_COACCION_ABRE_LA
    "No se pudo guardar la cabecera de claves (Configuración, Seguridad) (E-BOV-09)",   // NO_SE_PUDO_GUARDAR_LA_CABECERA
    "No se pudo guardar en la microSD. Revisa la tarjeta y vuelve a intentarlo. (E-BOV-10)",   // NO_SE_PUDO_GUARDAR_EN_LA_MICROSD_6
    "tiene que tener al menos 12 caracteres.",   // TIENE_QUE_TENER_AL_MENOS_12_2
    "es demasiado larga (64 caracteres como mucho).",   // ES_DEMASIADO_LARGA_64_CARACTERES_2
    "las dos no coinciden: vuelve a escribirlas.",   // LAS_DOS_NO_COINCIDEN_VUELVE_A_2
    "Contraseña nueva: %s",   // CONTRASENA_NUEVA_2
    "Guardando la contraseña nueva… (unos segundos)",   // GUARDANDO_LA_CONTRASENA_NUEVA_2
    "Mínimo 12 caracteres; lo más fácil de recordar: 4 o 5 palabras al azar. Tus datos no se tocan.",   // MINIMO_12_CARACTERES_LO_MAS_2
    "Código de coacción: al cambiar la contraseña hay que volver a ponerlo (puede ser el mismo). Déjalo en blanco para no tener ninguno.",   // CODIGO_DE_COACCION_AL_CAMBIAR_LA_2
    "Guardando las preguntas… (unos segundos por pregunta)",   // GUARDANDO_LAS_PREGUNTAS_UNOS
    "No abren la bóveda: sirven para comprobar que eres tú si fallas muchas veces o si la microSD pasa a otro T-Deck. Escribe otra vez las respuestas (no se guardan, solo su huella). La 1.ª es obligatoria. Las tildes cuentan.",   // NO_ABREN_LA_BOVEDA_SIRVEN_PARA_2
    "Quitando…",   // QUITANDO
    "Guardando… (unos segundos)",   // GUARDANDO_UNOS_SEGUNDOS
    "Si alguien te obliga a abrir la bóveda, escribe este código en lugar de tu contraseña: se borra todo sin avisar y aparece una bóveda vacía. Mínimo 12 caracteres y distinto de la contraseña. Por seguridad, aquí no se dice si ya tienes uno.",   // SI_ALGUIEN_TE_OBLIGA_A_ABRIR_LA
    "\xEF\x8B\xAD" "  Quitar el código",   // QUITAR_EL_CODIGO
    "Vuelve a Seguridad y empieza otra vez.",   // VUELVE_A_SEGURIDAD_Y_EMPIEZA_2
    "El Wi-Fi está encendido unos segundos: vuelve atrás e inténtalo enseguida.",   // EL_WI_FI_ESTA_ENCENDIDO_UNOS
    "No se pudo generar el código (generador aleatorio). Inténtalo otra vez. (E-BOV-11)",   // NO_SE_PUDO_GENERAR_EL_CODIGO
    "Apúntalo AHORA en papel. Hasta que lo compruebes y lo guardes, sigue valiendo el anterior.",   // APUNTALO_AHORA_EN_PAPEL_HASTA
    "Tu código de recuperación NUEVO. Es la única forma de entrar si olvidas la contraseña. No se volverá a enseñar.",   // TU_CODIGO_DE_RECUPERACION_NUEVO
    "No coincide. Vuelve atrás para verlo otra vez.",   // NO_COINCIDE_VUELVE_ATRAS_PARA
    "Guardando el código nuevo… (unos segundos)",   // GUARDANDO_EL_CODIGO_NUEVO_UNOS
    "Comprobar el código",   // COMPROBAR_EL_CODIGO
    "Escribe el código que acabas de apuntar (sin guiones vale; mayúsculas o minúsculas, da igual). Atrás = verlo otra vez.",   // ESCRIBE_EL_CODIGO_QUE_ACABAS_DE
    "\xEF\x83\x87" "  Comprobar y guardar",   // COMPROBAR_Y_GUARDAR
    "Espera %s para volver a intentarlo.",   // ESPERA_PARA_VOLVER_A_INTENTARLO_2
    "Inicio",   // INICIO
    "Notas",   // NOTAS
    "Contraseñas",   // CONTRASENAS
    "Configuración",   // CONFIGURACION
    "Escribir con ñ",   // ESCRIBIR_CON_N
    "Información",   // INFORMACION
    "Arranque",   // ARRANQUE
    "Diagnóstico",   // DIAGNOSTICO
    "Códigos de teclas",   // CODIGOS_DE_TECLAS
    "Último reinicio",   // ULTIMO_REINICIO
    "Accesibilidad",   // ACCESIBILIDAD
    "Cabecera dañada",   // CABECERA_DANADA
    "Asistente: contraseña",   // ASISTENTE_CONTRASENA
    "Asistente: preguntas",   // ASISTENTE_PREGUNTAS
    "Asistente: coacción",   // ASISTENTE_COACCION
    "Espera",   // ESPERA
    "Contraseña (al entrar)",   // CONTRASENA_AL_ENTRAR
    "Pregunta (límite)",   // PREGUNTA_LIMITE
    "Vincular",   // VINCULAR
    "Aviso de la cabecera",   // AVISO_DE_LA_CABECERA
    "Nota",   // NOTA
    "Web (usuarios)",   // WEB_USUARIOS
    "Contraseña (editar)",   // CONTRASENA_EDITAR
    "Pruebas de Notas y Contraseñas",   // PRUEBAS_DE_NOTAS_Y_CONTRASENAS
    "Pruebas de memoria",   // PRUEBAS_DE_MEMORIA
    "Calculadora",   // CALCULADORA
    "Calendario",   // CALENDARIO
    "Nota del día",   // NOTA_DEL_DIA
    "GPS y lugares",   // GPS_Y_LUGARES
    "Lugar",   // LUGAR
    "Generador",   // GENERADOR
    "Códigos de verificación",   // CODIGOS_DE_VERIFICACION
    "Cuenta (códigos)",   // CUENTA_CODIGOS
    "Cronómetro y temporizador",   // CRONOMETRO_Y_TEMPORIZADOR
    "Sol",   // SOL
    "Estado del equipo",   // ESTADO_DEL_EQUIPO
    "Linterna",   // LINTERNA
    "Pruebas de las Utilidades",   // PRUEBAS_DE_LAS_UTILIDADES
    "Wi-Fi",   // WI_FI
    "Red Wi-Fi",   // RED_WI_FI
    "Seguridad: tu contraseña",   // SEGURIDAD_TU_CONTRASENA
    "Seguridad: contraseña nueva",   // SEGURIDAD_CONTRASENA_NUEVA
    "Seguridad: preguntas",   // SEGURIDAD_PREGUNTAS
    "Seguridad: coacción",   // SEGURIDAD_COACCION
    "Seguridad: código nuevo",   // SEGURIDAD_CODIGO_NUEVO
    "Seguridad: comprobar el código",   // SEGURIDAD_COMPROBAR_EL_CODIGO
    "Pruebas del Wi-Fi, la hora y el tiempo",   // PRUEBAS_DEL_WI_FI_LA_HORA_Y_EL
    "Ajustes de Transferir",   // AJUSTES_DE_TRANSFERIR
    "Pruebas de Transferir",   // PRUEBAS_DE_TRANSFERIR
    "Pruebas del teclado en pantalla",   // PRUEBAS_DEL_TECLADO_EN_PANTALLA
    "Escuchar una grabación",   // ESCUCHAR_UNA_GRABACION
    "Pruebas de la Grabadora",   // PRUEBAS_DE_LA_GRABADORA
    "Pruebas del teclado USB",   // PRUEBAS_DEL_TECLADO_USB
    "Contraseñas antiguas",   // CONTRASENAS_ANTIGUAS
    "\xEF\x81\x93" " Atrás",   // ATRAS_2
    "cifrado",   // CIFRADO
    "ajustes",   // PASO_AJUSTES
    "microSD",   // PASO_MICROSD
    "GPS",   // GPS
    "interfaz",   // PASO_INTERFAZ
    "LVGL",   // LVGL
    "teclado y bola",   // TECLADO_Y_BOLA
    "pantallas",   // PASO_PANTALLAS
    "primera imagen",   // PRIMERA_IMAGEN
    "Tipo: %s",   // TIPO
    "\nDirección: 0x%08lX  (núcleo %lu)\nPila:",   // DIRECCION_0X_NUCLEO_PILA
    "Sin detalle del programa (bloqueo o tensión)",   // SIN_DETALLE_DEL_PROGRAMA_BLOQUEO
    "\nArrancando (paso %lu: %s), a los %lu s encendido",   // ARRANCANDO_PASO_A_LOS_S
    "\nPantalla: %s, a los %lu s encendido",   // PANTALLA_A_LOS_S_ENCENDIDO
    "\nFirmware %02x%02x%02x%02x · fallos seguidos: %lu",   // FIRMWARE_FALLOS_SEGUIDOS
    "v%s · Fase %d",   // V_FASE
    "Último reinicio:",   // ULTIMO_REINICIO_2
    "Sigue en %lu s · pulsa una tecla para continuar",   // SIGUE_EN_S_PULSA_UNA_TECLA_PARA
    "\xEF\x84\xA4" "  Buscando el GPS…",   // BUSCANDO_EL_GPS
    "\xEF\x84\xA4" "  GPS no detectado",   // GPS_NO_DETECTADO
    "\xEF\x84\xA4" "  GPS sin señal (%u sat.)",   // GPS_SIN_SENAL_SAT
    "\xEF\x84\xA4" "  GPS: %u satélites",   // GPS_SATELITES
    "\xEF\x9F\x82" "  Sin SD",   // SIN_SD
    "Bola: ratón (flechita)",   // BOLA_RATON_FLECHITA
    "Bola: navegación / scroll",   // BOLA_NAVEGACION_SCROLL
    "Bóveda bloqueada.",   // BOVEDA_BLOQUEADA
    "Transferir (http o https)",   // TRANSFERIR_HTTP_O_HTTPS
    "Bloquear ahora",   // BLOQUEAR_AHORA
    "Seguridad: límite de fallos, bloqueo automático, contraseña, preguntas, código de coacción y código de recuperación nuevo.",   // SEGURIDAD_LIMITE_DE_FALLOS
    "#66BB6A Sí#",   // N_66BB6A_SI
    "Teclas persistentes: %s",   // TECLAS_PERSISTENTES
    "Pulsación larga = tilde: %s",   // PULSACION_LARGA_TILDE
    "Tiempo de pulsación: #26C6DA %s#",   // TIEMPO_DE_PULSACION_26C6DA
    "Teclado en pantalla: %s",   // TECLADO_EN_PANTALLA_2
    "Botón Atrás grande: %s",   // BOTON_ATRAS_GRANDE
    "Ojo en contraseñas: %s",   // OJO_EN_CONTRASENAS
    "Tamaño de letra: #26C6DA %s#",   // TAMANO_DE_LETRA_26C6DA
    "Grande",   // GRANDE
    "Normal",   // NORMAL_2
    "Lenta",   // LENTA_2
    "Rápida",   // RAPIDA
    "Velocidad de la bola: #26C6DA %s#",   // VELOCIDAD_DE_LA_BOLA_26C6DA
    "Ignorar repeticiones: %s",   // IGNORAR_REPETICIONES
    "Ignorar repeticiones: #26C6DA %s#",   // IGNORAR_REPETICIONES_26C6DA
    "Para escribir con los pulgares sin pulsar varias teclas a la vez. Toca una opción para cambiarla.",   // PARA_ESCRIBIR_CON_LOS_PULGARES
    "Aviso: el teclado no está en modo raw; las teclas persistentes y la pulsación larga no funcionan (usa $ + letra o la capa «ñá» del teclado en pantalla).",   // AVISO_EL_TECLADO_NO_ESTA_EN_MODO
    "Teclas persistentes: toca Mayús, Alt o Sym y suéltala; vale para la siguiente tecla. Doble toque = fija (Mayús fija = Bloq Mayús). Otro toque la quita. Arriba a la derecha se ve cuál está activa (tócala para quitarla).\nPulsación larga: mantén n, a, e, i, o, u, ? o ! para ñ, á, é, í, ó, ú, ¿, ¡.\nTeclado en pantalla: toca el icono del teclado a la derecha de un campo. La tecla «ñá» lleva a las tildes, la ñ, ¿ ¡ € ° y Bloq Mayús. Se cierra con la X, Alt+C, deslizando el dedo hacia abajo sobre él o tocando fuera; lo escrito se queda.\nIgnorar repeticiones: la misma tecla pulsada otra vez antes de ese tiempo no cuenta (ojo con las letras dobles: ll, rr, cc).\nDesplazar en los bordes: con la flecha de la bola, déjala junto al borde de arriba o de abajo de una lista, una nota o un aviso largo y se desplaza sola (despacio y luego más rápido); para al apartarla.",   // TECLAS_PERSISTENTES_TOCA_MAYUS
    "Memoria (RAM interna y PSRAM)",   // MEMORIA_RAM_INTERNA_Y_PSRAM
    "Pruebas de cifrado (NIST, RFC)",   // PRUEBAS_DE_CIFRADO_NIST_RFC
    "Bóveda de prueba en la SD",   // BOVEDA_DE_PRUEBA_EN_LA_SD
    "Códigos de teclas (modo raw)",   // CODIGOS_DE_TECLAS_MODO_RAW
    "Escribir con ñ y tildes",   // ESCRIBIR_CON_N_Y_TILDES
    "Último reinicio y fallo",   // ULTIMO_REINICIO_Y_FALLO
    "Información del equipo",   // INFORMACION_DEL_EQUIPO
    "tecla muerta $: falta la letra",   // TECLA_MUERTA_FALTA_LA_LETRA
    "activa para la siguiente tecla",   // ACTIVA_PARA_LA_SIGUIENTE_TECLA
    "FIJADA (doble toque)",   // FIJADA_DOBLE_TOQUE
    "ignorada (repetida muy rápido)",   // IGNORADA_REPETIDA_MUY_RAPIDO
    "luz del teclado",   // LUZ_DEL_TECLADO
    "micrófono (Grabadora)",   // MICROFONO_GRABADORA
    "Salir",   // SALIR_2
    "foco anterior",   // FOCO_ANTERIOR
    "foco siguiente",   // FOCO_SIGUIENTE
    "espacio",   // ESPACIO_2
    "Mayús+",   // MAYUS
    "Modo raw: ACTIVO \xEF\x80\x8C" "  (Alt+n = ñ)",   // MODO_RAW_ACTIVO_ALT_N_N
    "Modo raw: NO  (tecla muerta: $ y luego n = ñ)",   // MODO_RAW_NO_TECLA_MUERTA_Y_LUEGO
    "Modo raw: detectando… pulsa una letra",   // MODO_RAW_DETECTANDO_PULSA_UNA
    "Teclado no detectado",   // TECLADO_NO_DETECTADO
    "I2C %u bytes: %02X %02X %02X %02X %02X   %s Sym# %s Alt# %s Mayús#",   // I2C_BYTES_SYM_ALT_MAYUS
    "Pulsa teclas: aquí sale el código de cada una.\nEn esta pantalla las teclas no actúan.",   // PULSA_TECLAS_AQUI_SALE_EL_CODIGO
    "Salir: Alt+C, deslizar → o mantener la bola",   // SALIR_ALT_C_DESLIZAR_O_MANTENER
    "Este arranque: %s",   // ESTE_ARRANQUE_2
    "No hay ningún fallo guardado.",   // NO_HAY_NINGUN_FALLO_GUARDADO
    "Último fallo guardado:",   // ULTIMO_FALLO_GUARDADO
    "\xEF\x8B\xAD" "  Borrar registro",   // BORRAR_REGISTRO
    "Teclado: no detectado",   // TECLADO_NO_DETECTADO_2
    "Teclado: pulsa una letra para detectar el modo",   // TECLADO_PULSA_UNA_LETRA_PARA
    "Teclado: modo raw \xEF\x80\x8C",   // TECLADO_MODO_RAW
    "Alt+n = ñ · Alt+vocal = tilde · Alt+y = ü · Alt+C = Salir%s%s%s%s%s",   // ALT_N_N_ALT_VOCAL_TILDE_ALT_Y_U
    "\nMantén n a e i o u ? ! (",   // MANTEN_N_A_E_I_O_U
    "\nMayús, Alt, Sym: toca y suelta (2 toques = fija)",   // MAYUS_ALT_SYM_TOCA_Y_SUELTA_2
    "\nRetroceso con el campo vacío = Atrás",   // RETROCESO_CON_EL_CAMPO_VACIO_2
    "Teclado: $ pulsado, escribe la letra…",   // TECLADO_PULSADO_ESCRIBE_LA_LETRA
    "Teclado: modo tecla muerta ($)",   // TECLADO_MODO_TECLA_MUERTA
    "$ n = ñ · $ vocal = tilde · $ y = ü · $ ? = ¿ · $ ! = ¡ · $ $ = $\nAlt+C = Salir · Retroceso con el campo vacío = Atrás",   // N_N_VOCAL_TILDE_Y_U_ALT_C_SALIR
    "Intro \xEF\x80\x8C" "  contraseña de %u caracteres",   // INTRO_CONTRASENA_DE_CARACTERES
    "Intro \xEF\x80\x8C" "  %s",   // INTRO_3
    "Escribe: ¿Qué tal? Año, ñandú…",   // ESCRIBE_QUE_TAL_ANO_NANDU
    "Contraseña de prueba (el ojo la enseña):",   // CONTRASENA_DE_PRUEBA_EL_OJO_LA
    "Contraseña",   // CONTRASENA
    "Bóveda v%s (Fase %d) · %02x%02x%02x%02x",   // BOVEDA_V_FASE
    "no detectado",   // NO_DETECTADO
    "detectando (pulsa una tecla)",   // DETECTANDO_PULSA_UNA_TECLA
    "modo raw (Alt+n = ñ)",   // MODO_RAW_ALT_N_N
    "tecla muerta ($ + n = ñ)",   // TECLA_MUERTA_N_N
    "Teclado: %s",   // TECLADO_2
    "Táctil GT911: %s",   // TACTIL_GT911
    "Bola: %s",   // BOLA
    "ratón",   // RATON
    "navegación",   // NAVEGACION
    "sin posición",   // SIN_POSICION
    "con posición",   // CON_POSICION
    "GPS: %s, %lu baudios, %u sat.",   // GPS_BAUDIOS_SAT
    "SD: %lu MB usados de %lu MB",   // SD_MB_USADOS_DE_MB
    "SD: no hay tarjeta",   // SD_NO_HAY_TARJETA
    "PSRAM libre: %lu KB de %lu KB",   // PSRAM_LIBRE_KB_DE_KB
    "RAM interna libre: %lu KB",   // RAM_INTERNA_LIBRE_KB
    "LoRa: %s   Bluetooth: apagado",   // LORA_BLUETOOTH_APAGADO
    "dormido",   // DORMIDO
    "apagado (CS en alto)",   // APAGADO_CS_EN_ALTO
    "Mayús",   // MAYUS_2
    "BLOQ MAYÚS",   // BLOQ_MAYUS_2
    "ALT FIJO",   // ALT_FIJO
    "SYM FIJO",   // SYM_FIJO
    "no sale el aviso «%s»",   // NO_SALE_EL_AVISO
    "tocar «%s» no lo deja fijo («%s»)",   // TOCAR_NO_LO_DEJA_FIJO
    "tocar «%s» no lo quita",   // TOCAR_NO_LO_QUITA
    "Mayús → BLOQ MAYÚS, Alt → ALT FIJO, Sym → SYM FIJO; otro toque los quita",   // MAYUS_BLOQ_MAYUS_ALT_ALT_FIJO
    "Boveda v%s (Fase %d) - huella %02x%02x%02x%02x",   // BOVEDA_V_FASE_HUELLA
    "Arrancando...",   // ARRANCANDO
    "EL ARRANQUE ANTERIOR FALLO:",   // EL_ARRANQUE_ANTERIOR_FALLO
    "Falla %lu veces seguidas. Pulsa la bola o espera %d s.",   // FALLA_VECES_SEGUIDAS_PULSA_LA
    "Arrancando: %s...",   // ARRANCANDO_2
    "No se pudo guardar en la microSD: no ha cambiado nada. Revisa la tarjeta y vuelve a intentarlo. (E-BD-13)",   // NO_SE_PUDO_GUARDAR_EN_LA_MICROSD_7
    "Borrado.",   // BORRADO
    "Normal y científica, con historial",   // NORMAL_Y_CIENTIFICA_CON
    "Festivos de España y notas por día (cifradas)",   // FESTIVOS_DE_ESPANA_Y_NOTAS_POR
    "Posición, altitud, velocidad y lugares guardados",   // POSICION_ALTITUD_VELOCIDAD_Y
    "Contraseñas y frases al azar (TRNG)",   // CONTRASENAS_Y_FRASES_AL_AZAR
    "Dos pasos (TOTP), con la hora del GPS",   // DOS_PASOS_TOTP_CON_LA_HORA_DEL
    "Con aviso en pantalla y sonido",   // CON_AVISO_EN_PANTALLA_Y_SONIDO
    "Según el GPS o un lugar guardado",   // SEGUN_EL_GPS_O_UN_LUGAR_GUARDADO
    "Estado y linterna",   // ESTADO_Y_LINTERNA
    "Batería, microSD y linterna",   // BATERIA_MICROSD_Y_LINTERNA
    "Al azar de verdad (TRNG)",   // AL_AZAR_DE_VERDAD_TRNG
    "Graba y escucha; cifrada en la microSD",   // GRABA_Y_ESCUCHA_CIFRADA_EN_LA
    "(vacío: los resultados salen aquí y se guardan cifrados)",   // VACIO_LOS_RESULTADOS_SALEN_AQUI
    "No se pudo guardar el historial en la microSD. Se volverá a intentar en la próxima operación. (E-BD-15)",   // NO_SE_PUDO_GUARDAR_EL_HISTORIAL
    "No hay memoria para guardar el historial. Se volverá a intentar en la próxima operación. (E-BD-16)",   // NO_HAY_MEMORIA_PARA_GUARDAR_EL
    "Esta operación no va al historial: la bóveda no está lista.",   // ESTA_OPERACION_NO_VA_AL
    "No hay memoria para el historial. (E-BD-17)",   // NO_HAY_MEMORIA_PARA_EL_HISTORIAL
    "Grados",   // GRADOS
    "Radianes",   // RADIANES
    "Científica \xEF\x81\xB7",   // CIENTIFICA
    "Científica \xEF\x81\xB8",   // CIENTIFICA_2
    "S +   R −   M ×   D ÷   P %   E potencia\nC borra todo · Intro = · Retroceso borra\nCifras y ( ) , con Sym (un toque, o dos para dejarlo fijo)\nN sin · O cos · T tan (con Mayús delante: arco)\nL log (Mayús: ln) · X exp · V √ · Q x² · F n!\nI π · Mayús+E: e · A Ans · G grados/radianes",   // S_R_M_D_P_POTENCIA_C_BORRA_TODO
    "Historial borrado.",   // HISTORIAL_BORRADO
    "El historial ya está vacío.",   // EL_HISTORIAL_YA_ESTA_VACIO
    "¿Borrar todo el historial de la calculadora? No se puede deshacer.",   // BORRAR_TODO_EL_HISTORIAL_DE_LA
    "Cifras con Sym; S + R − M × D ÷",   // CIFRAS_CON_SYM_S_R_M_D
    "Atajos del teclado",   // ATAJOS_DEL_TECLADO
    "Historial (cifrado en la bóveda)",   // HISTORIAL_CIFRADO_EN_LA_BOVEDA
    "\xEF\x8B\xAD" "  Borrar historial",   // BORRAR_HISTORIAL
    "\nFiesta nacional: %s",   // FIESTA_NACIONAL
    "\nNota: %s%s",   // NOTA_2
    "\xEF\x8C\x84" "  Ver o cambiar la nota",   // VER_O_CAMBIAR_LA_NOTA
    "\xEF\x8C\x84" "  Escribir una nota",   // ESCRIBIR_UNA_NOTA
    "Hoy",   // HOY
    "En rojo: domingos y fiestas nacionales. Raya ámbar: día con nota (cifrada).",   // EN_ROJO_DOMINGOS_Y_FIESTAS
    "Fiesta nacional: ",   // FIESTA_NACIONAL_2
    "No hay memoria: no ha cambiado nada. (E-BD-18)",   // NO_HAY_MEMORIA_NO_HA_CAMBIADO
    "¿Borrar la nota de este día?",   // BORRAR_LA_NOTA_DE_ESTE_DIA
    "Escribe la nota de este día",   // ESCRIBE_LA_NOTA_DE_ESTE_DIA
    "%s hacia el %s (%d°)",   // HACIA_EL
    "Aún no hay lugares. «Guardar aquí» guarda donde estás (cifrado).",   // AUN_NO_HAY_LUGARES_GUARDAR_AQUI
    "buscando el módulo…",   // BUSCANDO_EL_MODULO
    "no se encuentra el módulo",   // NO_SE_ENCUENTRA_EL_MODULO
    "sin posición (mejor al aire libre)",   // SIN_POSICION_MEJOR_AL_AIRE_LIBRE
    "GPS %s · %u satélites%s%s",   // GPS_SATELITES_2
    " · precisión ",   // PRECISION
    " · rumbo %d° (%s)",   // RUMBO
    "Altitud %s · velocidad %s km/h%s",   // ALTITUD_VELOCIDAD_KM_H
    "Sin posición todavía: tarda de 1 a 5 minutos al aire libre.",   // SIN_POSICION_TODAVIA_TARDA_DE_1
    "\xEF\x83\x87" "  Guardar aquí",   // GUARDAR_AQUI
    "\xEF\x81\xA7" "  Lugar nuevo",   // LUGAR_NUEVO
    "Lugares guardados (cifrados)",   // LUGARES_GUARDADOS_CIFRADOS
    "Lugar nuevo",   // LUGAR_NUEVO_2
    "Coordenadas en grados: «40,4168» y «-3,7038» (o «3,7038 O»).",   // COORDENADAS_EN_GRADOS_40_4168_Y
    "Con tu posición del GPS. Ponle un nombre y pulsa Guardar.",   // CON_TU_POSICION_DEL_GPS_PONLE_UN
    "El GPS aún no tiene posición.",   // EL_GPS_AUN_NO_TIENE_POSICION
    "Puesta tu posición del GPS.",   // PUESTA_TU_POSICION_DEL_GPS
    "Falta el nombre del lugar.",   // FALTA_EL_NOMBRE_DEL_LUGAR
    "Las coordenadas no valen: latitud de -90 a 90 y longitud de -180 a 180.",   // LAS_COORDENADAS_NO_VALEN_LATITUD
    "Ya hay 300 lugares: borra alguno antes.",   // YA_HAY_300_LUGARES_BORRA_ALGUNO
    "¿Borrar este lugar?",   // BORRAR_ESTE_LUGAR
    "Nombre (p. ej. Casa)",   // NOMBRE_P_EJ_CASA
    "Latitud (40,4168)",   // LATITUD_40_4168
    "Longitud (-3,7038)",   // LONGITUD_3_7038
    "\xEF\x84\xA4" "  Usar mi posición",   // USAR_MI_POSICION
    "Del generador aleatorio de verdad (TRNG) del T-Deck.",   // DEL_GENERADOR_ALEATORIO_DE
    "Largo: %d caracteres",   // LARGO_CARACTERES
    "Palabras: %d",   // PALABRAS
    "Separador: %s",   // SEPARADOR
    "El Wi-Fi está encendido unos segundos (tiempo u hora): vuelve a intentarlo enseguida.",   // EL_WI_FI_ESTA_ENCENDIDO_UNOS_2
    "No se pudo generar: el generador aleatorio (TRNG) no responde. (E-TRNG-09)",   // NO_SE_PUDO_GENERAR_EL_GENERADOR_2
    "Unos %d bits de azar: %s. Toca el ojo para verla.",   // UNOS_BITS_DE_AZAR_TOCA_EL_OJO
    "Primero pulsa Generar.",   // PRIMERO_PULSA_GENERAR
    "Símbolos:",   // SIMBOLOS
    "Ninguno",   // NINGUNO
    "Todos",   // TODOS
    "Tus símbolos, p. ej. -_.!",   // TUS_SIMBOLOS_P_EJ
    "«Todos»: ! # $ % & * + - = ? @ _ . :",   // TODOS_2
    "Sin parecidos (0 O 1 l I)",   // SIN_PARECIDOS_0_O_1_L_I
    "5 palabras en español sin tildes ni ñ, con la primera letra en mayúscula, separadas por puntos y con un número de 2 cifras al final, como Caballo.Puerta.Nube.Lento.Mar.27. Unos 61 bits de azar. Solo letras, cifras y puntos: sale igual con teclado español o inglés (también al escribirla por USB).",   // N_5_PALABRAS_EN_ESPANOL_SIN_TILDES
    "-1 palabra",   // N_1_PALABRA
    "+1 palabra",   // N_1_PALABRA_2
    "Mayúsculas",   // MAYUSCULAS_2
    "Con número",   // CON_NUMERO
    "Palabras sin tildes ni ñ: se escriben en cualquier teclado.",   // PALABRAS_SIN_TILDES_NI_N_SE
    "Frase",   // FRASE
    "Fácil de recordar",   // FACIL_DE_RECORDAR
    "\xEF\x80\xA1" "  Generar",   // GENERAR
    "Pulsa Generar",   // PULSA_GENERAR
    "\xEF\x83\x87" "  Guardar como contraseña nueva",   // GUARDAR_COMO_CONTRASENA_NUEVA
    "\xEF\x80\xA1" "  Otra",   // OTRA_2
    "\xEF\x80\x8C" "  Usar esta",   // USAR_ESTA
    "clave no válida",   // CLAVE_NO_VALIDA
    "Con la hora del GPS. Cada código vale unos segundos (los que salen entre paréntesis).",   // CON_LA_HORA_DEL_GPS_CADA_CODIGO
    "Sin hora fiable no hay códigos: hace falta la hora del GPS (sal al aire libre). Con la hora puesta a mano, nunca: con la hora mal, los códigos no sirven.",   // SIN_HORA_FIABLE_NO_HAY_CODIGOS
    "Aún no hay cuentas. Pulsa «Cuenta nueva» y escribe la clave que da la web.",   // AUN_NO_HAY_CUENTAS_PULSA_CUENTA
    "\xEF\x81\xA7" "  Cuenta nueva",   // CUENTA_NUEVA
    "%u cifras",   // CIFRAS
    "Cada %u s",   // CADA_S
    "Cuenta",   // CUENTA
    "Cuenta nueva",   // CUENTA_NUEVA_2
    "La clave la da la web al activar la verificación en dos pasos (letras A-Z y cifras 2-7). Casi siempre: 6 cifras, cada 30 s y SHA-1.",   // LA_CLAVE_LA_DA_LA_WEB_AL_ACTIVAR
    "Falta el nombre de la cuenta.",   // FALTA_EL_NOMBRE_DE_LA_CUENTA
    "La clave no vale: solo letras A-Z y cifras 2-7, y al menos 16.",   // LA_CLAVE_NO_VALE_SOLO_LETRAS_A_Z
    "Ya hay 100 cuentas: borra alguna antes.",   // YA_HAY_100_CUENTAS_BORRA_ALGUNA
    "¿Borrar esta cuenta? Sin su clave ya no saldrán sus códigos.",   // BORRAR_ESTA_CUENTA_SIN_SU_CLAVE
    "Nombre (p. ej. Correo)",   // NOMBRE_P_EJ_CORREO
    "Clave (letras y cifras)",   // CLAVE_LETRAS_Y_CIFRAS
    "\xEF\x81\x8C" "  Pausar",   // PAUSAR
    "\xEF\x81\x8B" "  Iniciar",   // INICIAR
    "%sVuelta %u: %s (+%s)",   // VUELTA
    "¡Se acabó el tiempo!",   // SE_ACABO_EL_TIEMPO
    "\xEF\x81\x8D" "  Parar",   // PARAR
    "\xEF\x81\xB9" "  Vuelta",   // VUELTA_2
    "\xEF\x80\xA1" "  A cero",   // A_CERO
    "\xEF\x80\xA1" "  Reiniciar",   // REINICIAR
    "El aviso sale aunque estés en otra pantalla o con la bóveda bloqueada, con tres pitidos que se repiten unos 40 s. Los tiempos solo cambian con el temporizador en pausa.",   // EL_AVISO_SALE_AUNQUE_ESTES_EN
    " (aún sin hora)",   // AUN_SIN_HORA
    "En: %s",   // EN_2
    "En: tu posición del GPS",   // EN_TU_POSICION_DEL_GPS
    "En: la última posición del GPS",   // EN_LA_ULTIMA_POSICION_DEL_GPS
    "Sin posición: espera al GPS o elige un lugar guardado.",   // SIN_POSICION_ESPERA_AL_GPS_O
    "Noche polar: hoy el sol no sale.\nMediodía solar: %s",   // NOCHE_POLAR_HOY_EL_SOL_NO_SALE
    "Sol de medianoche: hoy no se pone.\nMediodía solar: %s",   // SOL_DE_MEDIANOCHE_HOY_NO_SE_PONE
    "Salida: %s\nPuesta: %s\nMediodía: %s\nLuz del día: %d h %02d min",   // SALIDA_PUESTA_MEDIODIA_LUZ_DEL
    "\xEF\x81\x93" " Día",   // DIA_2
    "Día \xEF\x81\x94",   // DIA_3
    "\xEF\x84\xA4" "  Otro sitio (GPS o lugares)",   // OTRO_SITIO_GPS_O_LUGARES
    "Hora de aquí (España), con 1 o 2 minutos de error (método de la NOAA).",   // HORA_DE_AQUI_ESPANA_CON_1_O_2
    "Batería: %s V · %d %%%s",   // BATERIA_V
    "Batería: no se puede leer",   // BATERIA_NO_SE_PUEDE_LEER
    "microSD: %s libres de %s (usados %s)",   // MICROSD_LIBRES_DE_USADOS
    "microSD: no se puede leer (¿está puesta?)",   // MICROSD_NO_SE_PUEDE_LEER_ESTA
    "Memoria libre: RAM interna %lu KB · PSRAM %lu KB",   // MEMORIA_LIBRE_RAM_INTERNA_KB
    "Bóveda v%s (Fase %d) · huella %02x%02x%02x%02x · encendido hace %lu h %02lu min",   // BOVEDA_V_FASE_HUELLA_ENCENDIDO
    "\xEF\x80\xA1" "  Actualizar",   // ACTUALIZAR
    "Toca la pantalla o pulsa Intro para salir",   // TOCA_LA_PANTALLA_O_PULSA_INTRO
    "1 dado",   // N_1_DADO
    "%d dados",   // DADOS
    "Caras: %lu",   // CARAS
    "El generador aleatorio (TRNG) no responde. (E-TRNG-10)",   // EL_GENERADOR_ALEATORIO_TRNG_NO
    "Suma: %lu",   // SUMA
    "%dd%lu: %s (suma %lu)",   // D_SUMA
    "CARA",   // CARA
    "CRUZ",   // CRUZ
    "Moneda",   // MONEDA
    "Moneda: cara",   // MONEDA_CARA
    "Moneda: cruz",   // MONEDA_CRUZ
    "\xEF\x81\xB4" "  Tirar dados",   // TIRAR_DADOS
    "-1 dado",   // N_1_DADO_2
    "+1 dado",   // N_1_DADO_3
    "Últimas tiradas",   // ULTIMAS_TIRADAS
    "Del generador aleatorio de verdad (TRNG): todas las caras salen igual de a menudo.",   // DEL_GENERADOR_ALEATORIO_DE_2
    "el historial no termina de guardarse en la tarjeta",   // EL_HISTORIAL_NO_TERMINA_DE
    "2+3×4 da «%s» en vez de «= 14»",   // N_2_3_4_DA_EN_VEZ_DE_14
    "1/0 no avisa de la división por cero («%s»)",   // N_1_0_NO_AVISA_DE_LA_DIVISION_POR
    "sin(30°) da «%s» en vez de «%s»",   // SIN_30_DA_EN_VEZ_DE
    "el historial tiene %u líneas (deberían ser 2: 14 y %s)",   // EL_HISTORIAL_TIENE_LINEAS
    "repetir «=» repite la línea en el historial",   // REPETIR_REPITE_LA_LINEA_EN_EL
    "«Ans» pone «%s» en vez de «%s»",   // ANS_PONE_EN_VEZ_DE
    "2+3×4 = 14, 1/0 avisa, sin(30°) = 0,5; historial con 2 líneas (sin repetir) y Ans",   // N_2_3_4_14_1_0_AVISA_SIN_30_0_5
    "las teclas «%s» escriben «%s» en vez de «%s»",   // LAS_TECLAS_ESCRIBEN_EN_VEZ_DE
    "«%s» e Intro dan «%s» en vez de «%s»",   // E_INTRO_DAN_EN_VEZ_DE
    "«C» no lo borra todo",   // C_NO_LO_BORRA_TODO
    "Retroceso no borra la última cifra («%s»)",   // RETROCESO_NO_BORRA_LA_ULTIMA
    "«G» no cambia a radianes",   // G_NO_CAMBIA_A_RADIANES
    "«G» no vuelve a grados",   // G_NO_VUELVE_A_GRADOS
    "la «é» escribe «%s» (debería ser «2^»)",   // LA_E_ESCRIBE_DEBERIA_SER_2
    "los botones «sin» y «e» escriben «%s» (debería ser «sin(e»)",   // LOS_BOTONES_SIN_Y_E_ESCRIBEN
    "básicas, científicas, Mayús, Ans, grados, Retroceso y la «é» de una pulsación larga; los botones siguen igual",   // BASICAS_CIENTIFICAS_MAYUS_ANS
    "no se pudo leer el archivo de la prueba",   // NO_SE_PUDO_LEER_EL_ARCHIVO_DE_LA
    "¡el historial se lee sin cifrar en la tarjeta!",   // EL_HISTORIAL_SE_LEE_SIN_CIFRAR
    "tras releer la tarjeta, el historial no está igual (%u líneas)",   // TRAS_RELEER_LA_TARJETA_EL
    "la pantalla no enseña el historial releído (la más nueva arriba)",   // LA_PANTALLA_NO_ENSENA_EL
    "tras releer, «Ans» no es el último resultado (42)",   // TRAS_RELEER_ANS_NO_ES_EL_ULTIMO
    "«Borrar historial» no pide confirmación",   // BORRAR_HISTORIAL_NO_PIDE
    "«Cancelar» borra el historial o no cierra la pregunta",   // CANCELAR_BORRA_EL_HISTORIAL_O_NO
    "Atrás con la pregunta abierta borra el historial o sale",   // ATRAS_CON_LA_PREGUNTA_ABIERTA
    "«Borrar» no vacía el historial",   // BORRAR_NO_VACIA_EL_HISTORIAL
    "tras borrar y releer la tarjeta, vuelve el historial",   // TRAS_BORRAR_Y_RELEER_LA_TARJETA
    "cifrado (sin «12345+1» legible en la tarjeta), sigue tras releerla y da el Ans; «Borrar historial» pregunta y «Cancelar» y Atrás no borran",   // CIFRADO_SIN_12345_1_LEGIBLE_EN
    "Diciembre de 2026",   // DICIEMBRE_DE_2026
    "el título es «%s»",   // EL_TITULO_ES
    "el día 1 no cae en martes",   // EL_DIA_1_NO_CAE_EN_MARTES
    "salen %d días (deberían ser 31)",   // SALEN_DIAS_DEBERIAN_SER_31
    "los festivos de diciembre no salen bien (6, 8 y 25)",   // LOS_FESTIVOS_DE_DICIEMBRE_NO
    "la casilla del día 6 dice «%s»",   // LA_CASILLA_DEL_DIA_6_DICE
    "el 8 no dice «Inmaculada Concepción»",   // EL_8_NO_DICE_INMACULADA
    "el Viernes Santo de 2027 (26 de marzo) no sale",   // EL_VIERNES_SANTO_DE_2027_26_DE
    "diciembre de 2026 empieza en martes; 6, 8 y 25 en rojo; Viernes Santo 2027 bien",   // DICIEMBRE_DE_2026_EMPIEZA_EN
    "no se abre el editor del día",   // NO_SE_ABRE_EL_EDITOR_DEL_DIA
    "Atrás con cambios no pregunta",   // ATRAS_CON_CAMBIOS_NO_PREGUNTA
    "no empieza a guardar: %s",   // NO_EMPIEZA_A_GUARDAR
    "la nota no está en la base de datos",   // LA_NOTA_NO_ESTA_EN_LA_BASE_DE
    "tras guardar sigue diciendo que hay cambios",   // TRAS_GUARDAR_SIGUE_DICIENDO_QUE
    "tras releer la tarjeta, la nota no está",   // TRAS_RELEER_LA_TARJETA_LA_NOTA
    "el día 8 no sale marcado con nota",   // EL_DIA_8_NO_SALE_MARCADO_CON
    "Borrar no pide confirmación",   // BORRAR_NO_PIDE_CONFIRMACION
    "la nota no se borra",   // LA_NOTA_NO_SE_BORRA
    "guardada cifrada, sigue tras releer la tarjeta, raya en el día 8, pregunta al salir y se borra",   // GUARDADA_CIFRADA_SIGUE_TRAS
    "deja bloquear sin guardar lo escrito",   // DEJA_BLOQUEAR_SIN_GUARDAR_LO
    "tras guardar, sigue sin dejar bloquear",   // TRAS_GUARDAR_SIGUE_SIN_DEJAR
    "lo escrito no se guardó",   // LO_ESCRITO_NO_SE_GUARDO
    "lo escrito se guarda solo antes de bloquear",   // LO_ESCRITO_SE_GUARDA_SOLO_ANTES
    "las coordenadas salen como «%s»",   // LAS_COORDENADAS_SALEN_COMO
    "no sale la altitud (657 m)",   // NO_SALE_LA_ALTITUD_657_M
    "«Guardar aquí» no pone la posición (%s, %s)",   // GUARDAR_AQUI_NO_PONE_LA_POSICION
    "el lugar no está bien en la base de datos tras releerla",   // EL_LUGAR_NO_ESTA_BIEN_EN_LA_BASE
    "la lista tiene %u lugares",   // LA_LISTA_TIENE_LUGARES
    "el E ",   // EL_E
    "dice «%s» (debería: 505 km hacia el E)",   // DICE_DEBERIA_505_KM_HACIA_EL_E
    "el lugar no se borra",   // EL_LUGAR_NO_SE_BORRA
    "Madrid → Barcelona: «%s»; cifrado, releído y borrado",   // MADRID_BARCELONA_CIFRADO_RELEIDO
    "no se abre el editor de cuentas",   // NO_SE_ABRE_EL_EDITOR_DE_CUENTAS
    "la clave no va en un campo oculto",   // LA_CLAVE_NO_VA_EN_UN_CAMPO
    "acepta una clave que no vale («ABC1»)",   // ACEPTA_UNA_CLAVE_QUE_NO_VALE
    "no guarda: %s",   // NO_GUARDA
    "la cuenta no está bien guardada (la clave, en mayúsculas y sin espacios)",   // LA_CUENTA_NO_ESTA_BIEN_GUARDADA
    "el código en t = 59 s no es 287 082",   // EL_CODIGO_EN_T_59_S_NO_ES_287
    "Sin hora fiable",   // SIN_HORA_FIABLE
    "sin hora fiable debería salir «--- ---» y el aviso",   // SIN_HORA_FIABLE_DEBERIA_SALIR_Y
    "¡la clave se ve en claro en la pantalla!",   // LA_CLAVE_SE_VE_EN_CLARO_EN_LA
    "la cuenta no se borra",   // LA_CUENTA_NO_SE_BORRA
    "RFC 6238: 287 082; clave oculta y cifrada; sin hora fiable no hay códigos",   // RFC_6238_287_082_CLAVE_OCULTA_Y
    "no genera (¿TRNG?)",   // NO_GENERA_TRNG
    "la contraseña no tiene 24 caracteres de los 4 tipos",   // LA_CONTRASENA_NO_TIENE_24
    "con «Sin parecidos» sale un 0, O, o, 1, l o I",   // CON_SIN_PARECIDOS_SALE_UN_0_O_O
    "la contraseña generada no sale oculta",   // LA_CONTRASENA_GENERADA_NO_SALE
    "«Guardar como contraseña nueva» no la pone en el editor",   // GUARDAR_COMO_CONTRASENA_NUEVA_NO
    "el botón «- _» no queda marcado (o «Todos» sigue marcado)",   // EL_BOTON_NO_QUEDA_MARCADO_O
    "con «- _» sale otro símbolo (o ninguno)",   // CON_SALE_OTRO_SIMBOLO_O_NINGUNO
    "«Los míos» #%%&* se corta al abrir el panel («%s»)",   // LOS_MIOS_SE_CORTA_AL_ABRIR_EL
    "con «Los míos» no sale el campo para escribirlos",   // CON_LOS_MIOS_NO_SALE_EL_CAMPO
    "«a!?b 1» en «Los míos» no se queda en «!?» («%s»)",   // A_B_1_EN_LOS_MIOS_NO_SE_QUEDA_EN
    "con «Los míos» = !? sale otro símbolo (o ninguno)",   // CON_LOS_MIOS_SALE_OTRO_SIMBOLO_O
    "«Los míos» sin signos válidos no avisa",   // LOS_MIOS_SIN_SIGNOS_VALIDOS_NO_2
    "no genera la frase",   // NO_GENERA_LA_FRASE
    "la frase no tiene 6 palabras (%d guiones)",   // LA_FRASE_NO_TIENE_6_PALABRAS
    "el botón «Fácil de recordar» no la elige (o no se ven sus opciones)",   // EL_BOTON_FACIL_DE_RECORDAR_NO_LA
    "«Fácil de recordar» no sale como Caballo.Puerta.Nube.Lento.Mar.27",   // FACIL_DE_RECORDAR_NO_SALE_COMO
    "24 caracteres de 4 tipos, oculta, pasa al gestor; «- _» y «Los míos»; frase de 6 palabras; fácil de recordar",   // N_24_CARACTERES_DE_4_TIPOS_OCULTA
    "3 dados de 6 dan %lu",   // N_3_DADOS_DE_6_DAN
    "un dado da %lu",   // UN_DADO_DA
    "la cara %d sale %lu veces de 600",   // LA_CARA_SALE_VECES_DE_600
    "la moneda no responde",   // LA_MONEDA_NO_RESPONDE
    "la moneda sale cara %lu de 400 veces",   // LA_MONEDA_SALE_CARA_DE_400_VECES
    "600 tiradas: %lu %lu %lu %lu %lu %lu; moneda: %lu caras de 400",   // N_600_TIRADAS_MONEDA_CARAS_DE_400
    "el temporizador de 1 s no avisa",   // EL_TEMPORIZADOR_DE_1_S_NO_AVISA
    "avisa a los %lu ms (debería, a los 1000)",   // AVISA_A_LOS_MS_DEBERIA_A_LOS
    "no sale el aviso en la pantalla",   // NO_SALE_EL_AVISO_EN_LA_PANTALLA
    "el altavoz no responde (I2S)",   // EL_ALTAVOZ_NO_RESPONDE_I2S
    "«Parar» no quita el aviso o el sonido",   // PARAR_NO_QUITA_EL_AVISO_O_EL
    "avisa a los %lu ms con pitidos; «Parar» lo quita",   // AVISA_A_LOS_MS_CON_PITIDOS_PARAR
    "el altavoz no responde o no se suelta",   // EL_ALTAVOZ_NO_RESPONDE_O_NO_SE
    "el segundo pitido falla",   // EL_SEGUNDO_PITIDO_FALLA
    "tras el primer pitido faltan %ld B de RAM interna",   // TRAS_EL_PRIMER_PITIDO_FALTAN_B
    "cada pitido se queda %ld B de RAM interna",   // CADA_PITIDO_SE_QUEDA_B_DE_RAM
    "mientras suena usa %ld B de RAM interna y los suelta al callar (libres: %u B)",   // MIENTRAS_SUENA_USA_B_DE_RAM_2
    "Salida: 8:22",   // SALIDA_8_22
    "Puesta: 17:48",   // PUESTA_17_48
    "Salida: ",   // SALIDA
    "en Madrid el 5-12-2026 sale «%s» (debería: salida 8:22, puesta 17:48)",   // EN_MADRID_EL_5_12_2026_SALE
    "Madrid, 5-12-2026: %s",   // MADRID_5_12_2026
    "la lectura no tiene sentido (%lu mV)",   // LA_LECTURA_NO_TIENE_SENTIDO_MV
    "la batería marca %lu mV (fuera de 2,5-4,7 V)",   // LA_BATERIA_MARCA_MV_FUERA_DE_2_5
    "tras leer la batería, el TRNG no funciona",   // TRAS_LEER_LA_BATERIA_EL_TRNG_NO
    "%s V (%d %%); el TRNG sigue bien después",   // V_EL_TRNG_SIGUE_BIEN_DESPUES
    "no se puede leer el espacio de la microSD",   // NO_SE_PUEDE_LEER_EL_ESPACIO_DE
    "los números no tienen sentido (%llu de %llu bytes)",   // LOS_NUMEROS_NO_TIENEN_SENTIDO_DE
    "%s en total, %s libres",   // EN_TOTAL_LIBRES
    "Ámbar",   // AMBAR
    "Turquesa",   // TURQUESA
    "Verde",   // VERDE
    "Rojo",   // ROJO
    "Violeta",   // VIOLETA
    "Azul",   // AZUL
    "Rosa",   // ROSA
    "Gris",   // GRIS
    "Último cambio: ",   // ULTIMO_CAMBIO
    "No hay memoria para guardar: no ha cambiado nada. (E-BD-02)",   // NO_HAY_MEMORIA_PARA_GUARDAR_NO
    "Abriendo la bóveda…",   // ABRIENDO_LA_BOVEDA
    "No se puede leer la base de datos de la microSD (ni sus copias). Para no perder nada, no se puede guardar. Apaga y revisa la tarjeta en el ordenador. (E-BD-06)",   // NO_SE_PUEDE_LEER_LA_BASE_DE
    "Aún no hay notas: crea una con «Nueva nota».",   // AUN_NO_HAY_NOTAS_CREA_UNA_CON
    "No hay contraseñas del CSV de Google. Se importan desde Transferir → Web → Importar.",   // NO_HAY_CONTRASENAS_DEL_CSV_DE
    "Aún no hay contraseñas tuyas: añade una con «Nueva contraseña».",   // AUN_NO_HAY_CONTRASENAS_TUYAS
    "Encontradas: %u. Intro = ir a la lista.",   // ENCONTRADAS_INTRO_IR_A_LA_LISTA
    "1 nota. Escribe para buscar; Intro = ir a la lista.",   // N_1_NOTA_ESCRIBE_PARA_BUSCAR_INTRO
    "%u notas. Escribe para buscar; Intro = ir a la lista.",   // NOTAS_ESCRIBE_PARA_BUSCAR_INTRO
    "1 web",   // N_1_WEB
    "%u webs",   // WEBS
    "1 contraseña",   // N_1_CONTRASENA
    "%u contraseñas",   // CONTRASENAS_2
    "%s, %s%s. Escribe para buscar; Intro = ir a la lista.",   // ESCRIBE_PARA_BUSCAR_INTRO_IR_A
    " del CSV de Google",   // DEL_CSV_DE_GOOGLE
    "\xEF\x81\xB8" "  Ver %u más",   // VER_MAS
    "Mías",   // MIAS
    "\xEF\x8B\xAD" "  Borrar todas las de Google",   // BORRAR_TODAS_LAS_DE_GOOGLE
    "\xEF\x81\xA7" "  Nueva contraseña",   // NUEVA_CONTRASENA
    "(sin usuario)",   // SIN_USUARIO
    "%u usuarios",   // USUARIOS
    "Nota nueva",   // NOTA_NUEVA
    "\xEF\x80\xA1" "  Cambio de contraseña pendiente: termínalo",   // CAMBIO_DE_CONTRASENA_PENDIENTE
    "\xEF\x80\xA1" "  Cambiar la contraseña en la web",   // CAMBIAR_LA_CONTRASENA_EN_LA_WEB_2
    "\xEF\x80\x8B" "  Contraseñas antiguas · %u",   // CONTRASENAS_ANTIGUAS_2
    "Contraseña · Google",   // CONTRASENA_GOOGLE
    "No hay memoria para guardar: no se ha borrado nada. (E-BD-03)",   // NO_HAY_MEMORIA_PARA_GUARDAR_NO_2
    "Borrando…",   // BORRANDO
    "¿Borrar la contraseña importada del CSV de Google? Las de «Mías» no se tocan. No se podrá deshacer.",   // BORRAR_LA_CONTRASENA_IMPORTADA
    "¿Borrar las %u contraseñas importadas del CSV de Google? Las de «Mías» no se tocan. No se podrá deshacer.",   // BORRAR_LAS_CONTRASENAS
    "\xEF\x8B\xAD" "  Borrar todas",   // BORRAR_TODAS
    "Buscar…",   // BUSCAR
    "1 usuario en %s",   // N_1_USUARIO_EN
    "%u usuarios en %s",   // USUARIOS_EN
    "Ya no queda ningún usuario en esta web.",   // YA_NO_QUEDA_NINGUN_USUARIO_EN
    "\xEF\x81\xA7" "  Añadir usuario",   // ANADIR_USUARIO
    "¿Borrar esta nota? No se podrá recuperar.",   // BORRAR_ESTA_NOTA_NO_SE_PODRA
    "¿Tirar esta nota nueva?",   // TIRAR_ESTA_NOTA_NUEVA
    "Título",   // TITULO
    "Escribe aquí…",   // ESCRIBE_AQUI
    "¿Borrar esta contraseña? No se podrá recuperar.",   // BORRAR_ESTA_CONTRASENA_NO_SE
    "¿Tirar esta contraseña nueva?",   // TIRAR_ESTA_CONTRASENA_NUEVA
    "Escribir usuario",   // ESCRIBIR_USUARIO
    "Escribir contraseña",   // ESCRIBIR_CONTRASENA
    "Usuario + Tab + contraseña",   // USUARIO_TAB_CONTRASENA
    "Contraseña puesta: pulsa Guardar para guardarla.",   // CONTRASENA_PUESTA_PULSA_GUARDAR
    "Sugerir contraseña",   // SUGERIR_CONTRASENA
    "Esta contraseña ya no está.",   // ESTA_CONTRASENA_YA_NO_ESTA
    "Web o enlace (p. ej. google.com)",   // WEB_O_ENLACE_P_EJ_GOOGLE_COM
    "Usuario o correo",   // USUARIO_O_CORREO
    "\xEF\x84\x9C" "  Escribir usuario",   // ESCRIBIR_USUARIO_2
    "\xEF\x84\x9C" "  Escribir contraseña",   // ESCRIBIR_CONTRASENA_2
    "\xEF\x84\x9C" "  Usuario + Tab + contraseña",   // USUARIO_TAB_CONTRASENA_2
    "\xEF\x80\xA1" "  Sugerir contraseña",   // SUGERIR_CONTRASENA_2
    "Pasar a «Mis contraseñas»",   // PASAR_A_MIS_CONTRASENAS
    "Nombre (opcional)",   // NOMBRE_OPCIONAL
    "Nota (opcional)",   // NOTA_OPCIONAL
    "Ya hay una contraseña nueva pendiente. Si ya la has escrito en la web, no hagas otra: usa «Escribir nueva» o «Confirmar cambio». ¿Hacer otra?",   // YA_HAY_UNA_CONTRASENA_NUEVA
    "\xEF\x80\xA1" "  Hacer otra",   // HACER_OTRA
    "Escrita dos veces (nueva, Tab y nueva). Pulsa tú Intro en el ordenador: el T-Deck nunca lo pulsa. Cuando la web diga que ha cambiado, «Confirmar cambio».",   // ESCRITA_DOS_VECES_NUEVA_TAB_Y
    "Escrita una vez. Pulsa tú Intro en el ordenador: el T-Deck nunca lo pulsa. Cuando la web diga que ha cambiado, «Confirmar cambio».",   // ESCRITA_UNA_VEZ_PULSA_TU_INTRO
    "Escribir antigua",   // ESCRIBIR_ANTIGUA
    "Primero, «Generar nueva».",   // PRIMERO_GENERAR_NUEVA
    "Escribir nueva (dos veces)",   // ESCRIBIR_NUEVA_DOS_VECES
    "Escribir nueva (una vez)",   // ESCRIBIR_NUEVA_UNA_VEZ
    "¿La web ya ha aceptado la contraseña nueva? Al confirmar, la nueva pasa a ser la contraseña de esta cuenta y la antigua se guarda en «Contraseñas antiguas».",   // LA_WEB_YA_HA_ACEPTADO_LA
    "\xEF\x80\x8C" "  Sí, confirmar",   // SI_CONFIRMAR
    "¿Descartar la contraseña nueva? Si ya la has cambiado en la web, no la descartes: la web solo aceptará la nueva.",   // DESCARTAR_LA_CONTRASENA_NUEVA_SI
    "\xEF\x8B\xAD" "  Descartar la nueva",   // DESCARTAR_LA_NUEVA
    "Hay una contraseña nueva pendiente de antes: sigue con «Escribir nueva» y «Confirmar cambio», o descártala.",   // HAY_UNA_CONTRASENA_NUEVA
    "En el ordenador, abre en la web la página de cambiar la contraseña. Antes de cada paso, pon el cursor en su campo.",   // EN_EL_ORDENADOR_ABRE_EN_LA_WEB
    "\xEF\x84\x9C" "  1. Escribir antigua",   // N_1_ESCRIBIR_ANTIGUA
    "\xEF\x80\xA1" "  2. Generar nueva",   // N_2_GENERAR_NUEVA
    "Otro tipo (si la web pide otra cosa)",   // OTRO_TIPO_SI_LA_WEB_PIDE_OTRA
    "Nueva, pendiente: hasta «Confirmar cambio», la contraseña de esta cuenta sigue siendo la antigua.",   // NUEVA_PENDIENTE_HASTA_CONFIRMAR
    "«Escribir nueva» la escribe dos veces (nueva, Tab y nueva), para el campo nuevo y el de confirmar. Si la web solo tiene un campo, «Solo una vez».",   // ESCRIBIR_NUEVA_LA_ESCRIBE_DOS
    "\xEF\x84\x9C" "  3. Escribir nueva",   // N_3_ESCRIBIR_NUEVA
    "\xEF\x84\x9C" "  Solo una vez",   // SOLO_UNA_VEZ
    "Cuando la web diga que la contraseña ha cambiado:",   // CUANDO_LA_WEB_DIGA_QUE_LA
    "\xEF\x80\x8C" "  4. Confirmar cambio",   // N_4_CONFIRMAR_CAMBIO
    "Usada hasta el ",   // USADA_HASTA_EL
    "Sin fecha (la hora no era fiable)",   // SIN_FECHA_LA_HORA_NO_ERA_FIABLE
    "¿Borrar la contraseña antigua de esta cuenta? No se podrá recuperar.",   // BORRAR_LA_CONTRASENA_ANTIGUA_DE
    "¿Borrar las %u contraseñas antiguas de esta cuenta? No se podrán recuperar.",   // BORRAR_LAS_CONTRASENAS_ANTIGUAS
    "Las 5 últimas contraseñas de esta cuenta, de la más reciente a la más antigua. Toca el ojo para ver una.",   // LAS_5_ULTIMAS_CONTRASENAS_DE
    "Esta cuenta no tiene contraseñas antiguas.",   // ESTA_CUENTA_NO_TIENE_CONTRASENAS
    "\xEF\x8B\xAD" "  Borrar las contraseñas antiguas",   // BORRAR_LAS_CONTRASENAS_ANTIGUAS_2
    "Contraseñas antiguas borradas.",   // CONTRASENAS_ANTIGUAS_BORRADAS
    "Nueva contraseña guardada (cifrada) como pendiente. Ahora, «Escribir nueva».",   // NUEVA_CONTRASENA_GUARDADA
    "Cambio confirmado: la nueva ya es la contraseña de esta cuenta, y la antigua está en «Contraseñas antiguas».",   // CAMBIO_CONFIRMADO_LA_NUEVA_YA_ES
    "Nueva descartada: la contraseña sigue siendo la de antes.",   // NUEVA_DESCARTADA_LA_CONTRASENA
    "No se pudo leer la base de datos de notas y contraseñas (ni su .tmp ni sus copias): aviso rojo, no se guarda nada encima (E-BD-08)",   // NO_SE_PUDO_LEER_LA_BASE_DE_DATOS
    "La base de datos se descifró, pero su contenido no es válido (E-BD-19)",   // LA_BASE_DE_DATOS_SE_DESCIFRO
    "Se terminó de guardar un cambio que quedó a medias (corte de luz).",   // SE_TERMINO_DE_GUARDAR_UN_CAMBIO
    "El archivo estaba dañado: se ha recuperado la copia de seguridad más reciente. (E-BD-09)",   // EL_ARCHIVO_ESTABA_DANADO_SE_HA
    "No se pudo guardar la base de datos (Utilidades; no ha cambiado nada) (E-BD-10)",   // NO_SE_PUDO_GUARDAR_LA_BASE_DE
    "No se pudo guardar la base de datos de notas y contraseñas (no ha cambiado nada) (E-BD-11)",   // NO_SE_PUDO_GUARDAR_LA_BASE_DE_2
    "No se pudo guardar en la microSD: no se ha borrado nada. Revisa la tarjeta. (E-BD-14)",   // NO_SE_PUDO_GUARDAR_EN_LA_MICROSD_8
    "Nota guardada.",   // NOTA_GUARDADA
    "Nota borrada.",   // NOTA_BORRADA
    "Pasada a «Mis contraseñas».",   // PASADA_A_MIS_CONTRASENAS
    "Contraseña guardada.",   // CONTRASENA_GUARDADA
    "Borrada 1 contraseña del CSV de Google.",   // BORRADA_1_CONTRASENA_DEL_CSV_DE
    "Borradas %u contraseñas del CSV de Google.",   // BORRADAS_CONTRASENAS_DEL_CSV_DE
    "Contraseña borrada.",   // CONTRASENA_BORRADA
    "Guardado.",   // GUARDADO
    "\xEF\x81\xA7" "  Nueva nota",   // NUEVA_NOTA
    "la tarea de fondo no termina (más de 30 s)",   // LA_TAREA_DE_FONDO_NO_TERMINA_MAS
    "la prueba se cortó: no se toca nada",   // LA_PRUEBA_SE_CORTO_NO_SE_TOCA
    "la bóveda no está abierta",   // LA_BOVEDA_NO_ESTA_ABIERTA_2
    "tu bóveda aún se está abriendo o guardando: espera un momento y repite",   // TU_BOVEDA_AUN_SE_ESTA_ABRIENDO_O
    "no hay memoria para tomar la huella de tus datos",   // NO_HAY_MEMORIA_PARA_TOMAR_LA
    "el generador aleatorio (TRNG) no responde",   // EL_GENERADOR_ALEATORIO_TRNG_NO_2
    "no se puede escribir en la microSD",   // NO_SE_PUEDE_ESCRIBIR_EN_LA
    "tus notas y contraseñas, apartadas; la prueba va en %s/",   // TUS_NOTAS_Y_CONTRASENAS
    "el editor no abre una nota nueva",   // EL_EDITOR_NO_ABRE_UNA_NOTA_NUEVA
    "«%s» no se guardó: %s",   // NO_SE_GUARDO
    "«%s» no está tras guardarla: %s",   // NO_ESTA_TRAS_GUARDARLA
    "Zapato, árbol, Ñandú y nube: guardadas (cifradas) en la carpeta de prueba",   // ZAPATO_ARBOL_NANDU_Y_NUBE
    "en la lista",   // EN_LA_LISTA
    "sale (y debía ser árbol, nube, Ñandú, Zapato)",   // SALE_Y_DEBIA_SER_ARBOL_NUBE
    "«nandu» encuentra: %s",   // NANDU_ENCUENTRA
    "nada",   // NADA_2
    "«blanca» (dentro del texto de «nube») encuentra: %s",   // BLANCA_DENTRO_DEL_TEXTO_DE_NUBE
    "no se abre la nota «nube»",   // NO_SE_ABRE_LA_NOTA_NUBE
    "no se dio cuenta de que la nota había cambiado",   // NO_SE_DIO_CUENTA_DE_QUE_LA_NOTA
    "Atrás no preguntó «¿Guardar o descartar cambios?» con sus botones",   // ATRAS_NO_PREGUNTO_GUARDAR_O
    "tras «Descartar», la nota cambió o la pregunta siguió abierta",   // TRAS_DESCARTAR_LA_NOTA_CAMBIO_O
    "preguntó «¿Guardar o descartar cambios?» y, al descartar, la nota sigue igual",   // PREGUNTO_GUARDAR_O_DESCARTAR
    "Atrás no preguntó «¿Guardar o descartar cambios?»",   // ATRAS_NO_PREGUNTO_GUARDAR_O_2
    "tras «Guardar» el texto no cambió (%s)",   // TRAS_GUARDAR_EL_TEXTO_NO_CAMBIO
    "guardada desde la pregunta: «%s»",   // GUARDADA_DESDE_LA_PREGUNTA
    "no se abre la nota «Zapato»",   // NO_SE_ABRE_LA_NOTA_ZAPATO
    "¿Borrar esta nota?",   // BORRAR_ESTA_NOTA
    "no pidió confirmación antes de borrar",   // NO_PIDIO_CONFIRMACION_ANTES_DE
    "«Zapato» sigue ahí tras borrarla",   // ZAPATO_SIGUE_AHI_TRAS_BORRARLA
    "pidió confirmación y «Zapato» ya no está (quedan 3)",   // PIDIO_CONFIRMACION_Y_ZAPATO_YA
    "no se guardó: %s",   // NO_SE_GUARDO_2
    "no está tras guardarla",   // NO_ESTA_TRAS_GUARDARLA_2
    "google.com · ana@correo.es: guardada",   // GOOGLE_COM_ANA_CORREO_ES
    "no se abre la contraseña de google.com",   // NO_SE_ABRE_LA_CONTRASENA_DE
    "la contraseña NO sale oculta al abrirla",   // LA_CONTRASENA_NO_SALE_OCULTA_AL
    "sale oculta (el ojo está desactivado en Accesibilidad: no se prueba)",   // SALE_OCULTA_EL_OJO_ESTA
    "el ojo no la enseña",   // EL_OJO_NO_LA_ENSENA
    "al pulsar otra vez el ojo no se oculta",   // AL_PULSAR_OTRA_VEZ_EL_OJO_NO_SE
    "sale oculta (solo puntos), el ojo la enseña y la vuelve a ocultar",   // SALE_OCULTA_SOLO_PUNTOS_EL_OJO
    "no se abre el editor",   // NO_SE_ABRE_EL_EDITOR
    "«Sugerir contraseña» no abre su panel",   // SUGERIR_CONTRASENA_NO_ABRE_SU
    "al abrir el panel, «Los míos» (#%%&*) se corta: «%s»",   // AL_ABRIR_EL_PANEL_LOS_MIOS_SE
    "la sugerida no tiene 18 caracteres con - o _ (tiene %u)",   // LA_SUGERIDA_NO_TIENE_18
    "al abrirse, el foco no está en «Usar esta»",   // AL_ABRIRSE_EL_FOCO_NO_ESTA_EN
    "Atrás no cierra el panel, o toca la contraseña",   // ATRAS_NO_CIERRA_EL_PANEL_O_TOCA
    "al cerrarlo, lo sugerido se queda en el panel",   // AL_CERRARLO_LO_SUGERIDO_SE_QUEDA
    "«Usar esta» no la pone (oculta) en el campo de la contraseña",   // USAR_ESTA_NO_LA_PONE_OCULTA_EN
    "tras guardar y leer de la tarjeta, no está (o no es «Mía», o es otra contraseña)",   // TRAS_GUARDAR_Y_LEER_DE_LA
    "las opciones (18 caracteres, - _, «Los míos» #%%&*) no se guardaron con ella",   // LAS_OPCIONES_18_CARACTERES_LOS
    "18 caracteres con - o _; «Los míos» intactos; Atrás no toca nada; «Usar esta» la pone oculta; se guarda «Mía»",   // N_18_CARACTERES_CON_O_LOS_MIOS
    "el segundo usuario no se guardó: %s",   // EL_SEGUNDO_USUARIO_NO_SE_GUARDO
    "(no sale google.com)",   // NO_SALE_GOOGLE_COM
    "2 usuarios",   // N_2_USUARIOS
    "la lista enseña «google.com: %s»%s",   // LA_LISTA_ENSENA_GOOGLE_COM
    " (debía ser «2 usuarios»)",   // DEBIA_SER_2_USUARIOS
    "dejó guardar el mismo usuario otra vez",   // DEJO_GUARDAR_EL_MISMO_USUARIO
    "Ya hay una contraseña de ese usuario",   // YA_HAY_UNA_CONTRASENA_DE_ESE_2
    "no avisó: «%s»",   // NO_AVISO
    "«ANA@correo.es» en google.com: avisa «Ya hay una contraseña de ese usuario…»",   // ANA_CORREO_ES_EN_GOOGLE_COM
    "Borrar todas",   // BORRAR_TODAS_2
    "google.com: 2 usuarios",   // GOOGLE_COM_2_USUARIOS
    "Nueva contraseña",   // NUEVA_CONTRASENA_2
    "la lista de «Google» enseña «%s»",   // LA_LISTA_DE_GOOGLE_ENSENA
    "la lista de «Mías» enseña «%s»",   // LA_LISTA_DE_MIAS_ENSENA
    "el botón grande no cambia («Nueva contraseña» / «Borrar todas»)",   // EL_BOTON_GRANDE_NO_CAMBIA_NUEVA
    "no se abre una de «Google»",   // NO_SE_ABRE_UNA_DE_GOOGLE
    "no se guarda una de «Google»",   // NO_SE_GUARDA_UNA_DE_GOOGLE
    "no se abre tras pasarla",   // NO_SE_ABRE_TRAS_PASARLA
    "«Pasar a Mis contraseñas» no sale (solo) en las de «Google»",   // PASAR_A_MIS_CONTRASENAS_NO_SALE
    "al editarla en el T-Deck, una de «Google» cambia de grupo",   // AL_EDITARLA_EN_EL_T_DECK_UNA_DE
    "«Pasar a Mis contraseñas» no la pasa",   // PASAR_A_MIS_CONTRASENAS_NO_LA
    "¿Borrar las 2 contraseñas",   // BORRAR_LAS_2_CONTRASENAS
    "no pregunta antes de borrar («%s»)",   // NO_PREGUNTA_ANTES_DE_BORRAR
    "«Borrar todas las de Google» toca las mías o deja alguna",   // BORRAR_TODAS_LAS_DE_GOOGLE_TOCA_2
    "tras volver a abrir la bóveda, el borrado no está guardado",   // TRAS_VOLVER_A_ABRIR_LA_BOVEDA_EL
    "cada grupo con su lista; editar no cambia de grupo; «Pasar a Mis contraseñas»; «Borrar todas las de Google» pregunta, deja las %u mías y queda guardado",   // CADA_GRUPO_CON_SU_LISTA_EDITAR
    "el editor no abre una contraseña nueva",   // EL_EDITOR_NO_ABRE_UNA_CONTRASENA
    "en una contraseña nueva (aún sin guardar) salen los botones de escribir por USB",   // EN_UNA_CONTRASENA_NUEVA_AUN_SIN
    "no hay memoria (PSRAM) para el ordenador de mentira",   // NO_HAY_MEMORIA_PSRAM_PARA_EL
    "en una contraseña guardada no salen los botones de escribir por USB",   // EN_UNA_CONTRASENA_GUARDADA_NO
    "«Usuario + Tab + contraseña»: %u teclas (debían ser %u), %u Tab (en la tecla %d)%s. %s",   // USUARIO_TAB_CONTRASENA_TECLAS
    ", ¡y pulsó Intro!",   // Y_PULSO_INTRO
    "con cambios sin guardar, no pregunta «¿Guardar o descartar cambios?» antes de escribir",   // CON_CAMBIOS_SIN_GUARDAR_NO
    "tras «Descartar», el usuario no vuelve a ser el guardado",   // TRAS_DESCARTAR_EL_USUARIO_NO
    "tras «Descartar», «Escribir usuario» escribe %u teclas (debían ser %u)",   // TRAS_DESCARTAR_ESCRIBIR_USUARIO
    "con cambios sin guardar, no pregunta antes de escribir",   // CON_CAMBIOS_SIN_GUARDAR_NO_2
    "«Guardar» (en la pregunta) no guarda antes de escribir",   // GUARDAR_EN_LA_PREGUNTA_NO_GUARDA
    "tras «Guardar», «Escribir contraseña» escribe %u teclas (debían ser %u)",   // TRAS_GUARDAR_ESCRIBIR_CONTRASENA
    "solo en las guardadas; «Usuario + Tab + contraseña» = %u teclas, un Tab y sin Intro; con cambios sin guardar, primero la pregunta y escribe lo guardado",   // SOLO_EN_LAS_GUARDADAS_USUARIO
    "no está la contraseña de google.com",   // NO_ESTA_LA_CONTRASENA_DE_GOOGLE
    "sin cambio en marcha ya salen los pasos 3 y 4",   // SIN_CAMBIO_EN_MARCHA_YA_SALEN
    "«Escribir antigua» escribe %u teclas (debían ser %u)",   // ESCRIBIR_ANTIGUA_ESCRIBE_TECLAS
    "tras volver a abrir la bóveda, la contraseña no está",   // TRAS_VOLVER_A_ABRIR_LA_BOVEDA_LA
    "la nueva pendiente no es «Fácil de recordar» (o no se guardó en la tarjeta)",   // LA_NUEVA_PENDIENTE_NO_ES_FACIL
    "al generar la nueva, la antigua ha cambiado: debe seguir hasta «Confirmar cambio»",   // AL_GENERAR_LA_NUEVA_LA_ANTIGUA
    "la nueva no sale oculta en su campo, con los pasos 3 y 4",   // LA_NUEVA_NO_SALE_OCULTA_EN_SU
    "se puede escribir o borrar en el campo de la nueva",   // SE_PUEDE_ESCRIBIR_O_BORRAR_EN_EL
    "Ya hay una contraseña nueva pendiente",   // YA_HAY_UNA_CONTRASENA_NUEVA_2
    "con una nueva pendiente, «Generar nueva» no pregunta antes",   // CON_UNA_NUEVA_PENDIENTE_GENERAR
    "«Cancelar» ha cambiado la nueva",   // CANCELAR_HA_CAMBIADO_LA_NUEVA
    "«Escribir nueva»: %u teclas (debían ser %u: nueva, Tab y nueva), %u Tab (en la tecla %d)",   // ESCRIBIR_NUEVA_TECLAS_DEBIAN_SER
    "«Solo una vez»: %u teclas (debían ser %u)",   // SOLO_UNA_VEZ_TECLAS_DEBIAN_SER
    "¿La web ya ha aceptado",   // LA_WEB_YA_HA_ACEPTADO
    "«Confirmar cambio» no pregunta antes",   // CONFIRMAR_CAMBIO_NO_PREGUNTA
    "tras confirmar, la contraseña ya no está",   // TRAS_CONFIRMAR_LA_CONTRASENA_YA
    "tras confirmar, la contraseña no es la nueva (o la nueva sigue pendiente)",   // TRAS_CONFIRMAR_LA_CONTRASENA_NO
    "tras confirmar, la antigua no está la primera en «Contraseñas antiguas»",   // TRAS_CONFIRMAR_LA_ANTIGUA_NO
    "tras confirmar, la nueva sigue en la pantalla como pendiente",   // TRAS_CONFIRMAR_LA_NUEVA_SIGUE_EN
    "«Otro tipo» no abre el panel del generador (o su «Fácil de recordar» no sale bien)",   // OTRO_TIPO_NO_ABRE_EL_PANEL_DEL
    "«Usar esta» no cierra el panel",   // USAR_ESTA_NO_CIERRA_EL_PANEL
    "«Usar esta» (en «Otro tipo») no la deja como nueva pendiente",   // USAR_ESTA_EN_OTRO_TIPO_NO_LA
    "¿Descartar la contraseña nueva?",   // DESCARTAR_LA_CONTRASENA_NUEVA
    "«Descartar la nueva» no pregunta antes",   // DESCARTAR_LA_NUEVA_NO_PREGUNTA
    "tras descartar, la contraseña ya no está",   // TRAS_DESCARTAR_LA_CONTRASENA_YA
    "«Descartar la nueva» ha tocado algo más que la nueva",   // DESCARTAR_LA_NUEVA_HA_TOCADO
    "escribe la antigua; nueva fácil de recordar, pendiente y cifrada; nueva + Tab + nueva; al confirmar, la antigua va al historial; «Otro tipo» y «Descartar»",   // ESCRIBE_LA_ANTIGUA_NUEVA_FACIL
    "no se guardó el cambio %d: %s",   // NO_SE_GUARDO_EL_CAMBIO
    "la contraseña de google.com ya no está",   // LA_CONTRASENA_DE_GOOGLE_COM_YA
    "tras 6 cambios no quedan las 5 últimas antiguas, de la más reciente a la más antigua (hay %u)",   // TRAS_6_CAMBIOS_NO_QUEDAN_LAS_5
    "Sin fecha",   // SIN_FECHA_2
    "¿Borrar las 5 contraseñas antiguas",   // BORRAR_LAS_5_CONTRASENAS
    "el editor no enseña «Contraseñas antiguas · 5»",   // EL_EDITOR_NO_ENSENA_CONTRASENAS
    "las antiguas no salen ocultas (solo puntos) en sus campos",   // LAS_ANTIGUAS_NO_SALEN_OCULTAS
    "las antiguas no llevan su número y su fecha («1. Usada hasta el…» o «Sin fecha»)",   // LAS_ANTIGUAS_NO_LLEVAN_SU_NUMERO
    "se puede escribir en el campo de una antigua",   // SE_PUEDE_ESCRIBIR_EN_EL_CAMPO_DE
    "el ojo no enseña (y vuelve a ocultar) una antigua",   // EL_OJO_NO_ENSENA_Y_VUELVE_A
    "«Borrar las contraseñas antiguas» no pregunta antes",   // BORRAR_LAS_CONTRASENAS_ANTIGUAS_3
    "tras borrarlas (y volver a abrir la bóveda) siguen ahí, o la contraseña cambió",   // TRAS_BORRARLAS_Y_VOLVER_A_ABRIR
    "la pantalla no se queda vacía, o las antiguas siguen en sus campos al salir",   // LA_PANTALLA_NO_SE_QUEDA_VACIA_O
    "tras 6 cambios, las 5 últimas (la más reciente primero), ocultas, de solo lectura y con su fecha; el ojo las enseña; «Borrar» pregunta y se guarda",   // TRAS_6_CAMBIOS_LAS_5_ULTIMAS_LA
    "no se pudo volver a abrir",   // NO_SE_PUDO_VOLVER_A_ABRIR
    "al volver a abrirla, algo ha cambiado",   // AL_VOLVER_A_ABRIRLA_ALGO_HA
    "cerrada y abierta otra vez: %u notas y %u contraseñas, iguales",   // CERRADA_Y_ABIERTA_OTRA_VEZ_NOTAS
    "a medias",   // A_MEDIAS
    "al abrir no se terminó el guardado que quedó a medias",   // AL_ABRIR_NO_SE_TERMINO_EL
    "al abrir se terminó el guardado («Corte de luz» está) y avisa del corte",   // AL_ABRIR_SE_TERMINO_EL_GUARDADO
    "no se pudo preparar el .tmp a medias",   // NO_SE_PUDO_PREPARAR_EL_TMP_A
    "no quedó la versión anterior entera (o el .tmp roto sigue ahí)",   // NO_QUEDO_LA_VERSION_ANTERIOR
    "queda la versión anterior, entera; el .tmp roto se descarta",   // QUEDA_LA_VERSION_ANTERIOR_ENTERA
    "se habría bloqueado sin guardar lo escrito",   // SE_HABRIA_BLOQUEADO_SIN_GUARDAR
    "después de guardar aún no dejaba bloquear",   // DESPUES_DE_GUARDAR_AUN_NO_DEJABA
    "lo escrito no está tras volver a abrir",   // LO_ESCRITO_NO_ESTA_TRAS_VOLVER_A
    "lo escrito se guardó antes de bloquear (comprobado tras volver a abrir)",   // LO_ESCRITO_SE_GUARDO_ANTES_DE
    "no había archivo y copias que dañar",   // NO_HABIA_ARCHIVO_Y_COPIAS_QUE
    "No se puede leer la base de datos",   // NO_SE_PUEDE_LEER_LA_BASE_DE_2
    "con el archivo y sus copias dañados, se abrió como si nada",   // CON_EL_ARCHIVO_Y_SUS_COPIAS
    "no sale el aviso rojo «No se puede leer la base de datos…»",   // NO_SALE_EL_AVISO_ROJO_NO_SE
    "con la base de datos dañada aún se podía crear o guardar",   // CON_LA_BASE_DE_DATOS_DANADA_AUN
    "¡se escribió encima de los archivos dañados!",   // SE_ESCRIBIO_ENCIMA_DE_LOS
    "aviso rojo, «Nueva nota» desactivado y los %d archivos dañados, sin tocar",   // AVISO_ROJO_NUEVA_NOTA
    "no se pudo empezar a guardar: %s",   // NO_SE_PUDO_EMPEZAR_A_GUARDAR
    "no se pudo guardar en la microSD",   // NO_SE_PUDO_GUARDAR_EN_LA_MICROSD_9
    "¡la memoria está dañada (marcas de control rotas)!",   // LA_MEMORIA_ESTA_DANADA_MARCAS_DE
    "LVGL ha usado la RAM interna (%u bloques ahora, máximo %u bytes): debería ir todo a la PSRAM",   // LVGL_HA_USADO_LA_RAM_INTERNA
    "la memoria libre va bajando: %ld B de RAM interna y %ld de PSRAM en %d rondas (%s tras cada una: %u %u %u %u)",   // LA_MEMORIA_LIBRE_VA_BAJANDO_B_DE
    "interna",   // INTERNA
    "%d rondas de 120 notas y 120 contraseñas. Libre: RAM interna %u → %u, PSRAM %u → %u; íntegra",   // RONDAS_DE_120_NOTAS_Y_120
    "carpeta de prueba borrada (tus datos no se llegaron a apartar)",   // CARPETA_DE_PRUEBA_BORRADA_TUS
    "¡tus notas y contraseñas en la RAM no son iguales que al empezar!",   // TUS_NOTAS_Y_CONTRASENAS_EN_LA
    "¡tu base de datos de la tarjeta (o sus copias) ha cambiado!",   // TU_BASE_DE_DATOS_DE_LA_TARJETA_O
    "tus notas y contraseñas, iguales que antes (también tus archivos de la tarjeta)",   // TUS_NOTAS_Y_CONTRASENAS_IGUALES
    "La bóveda no está abierta.",   // LA_BOVEDA_NO_ESTA_ABIERTA_3
    "Abriendo la bóveda… Un momento.",   // ABRIENDO_LA_BOVEDA_UN_MOMENTO
    "Estos datos son de una versión más nueva de Bóveda: esta no sabe leerlos y no guarda nada encima. Vuelve a instalar esa versión (o una más nueva). (E-BD-20)",   // BD_NUEVA_AVISO
    "No se puede leer la base de datos: no se guarda nada encima (mira Notas). (E-BD-07)",   // NO_SE_PUEDE_LEER_LA_BASE_DE_3
    "Guardando… Un momento.",   // GUARDANDO_UN_MOMENTO
    "Idioma · Language",   // IDIOMA_LANGUAGE
    "Elige el idioma · Choose your language",   // ELIGE_EL_IDIOMA_CHOOSE
    "Se puede cambiar después en Configuración → Idioma.\nYou can change it later in Settings → Language.",   // SE_PUEDE_CAMBIAR_DESPUES_IDIOMA
    "Teclado del ordenador",   // TECLADO_DEL_ORDENADOR
    "¿Qué teclado tiene tu ordenador?",   // QUE_TECLADO_TIENE_TU_ORDENADOR
    "Español (España)",   // TECLADO_ESPANOL_ESPANA
    "Inglés (EE. UU.)",   // TECLADO_INGLES_EE_UU
    "El T-Deck puede escribir tus usuarios y contraseñas por el cable USB, como un teclado: tiene que usar la misma distribución que el ordenador. Se puede cambiar en Configuración → Teclado USB.",   // EL_T_DECK_PUEDE_ESCRIBIR_POR_USB
    "El idioma de las pantallas, los mensajes, los informes de Diagnóstico y la web de Transferir. Se cambia al momento.",   // EL_IDIOMA_DE_LAS_PANTALLAS
    "El teclado del ordenador (para escribir por USB) se elige aparte, en Configuración → Teclado USB.",   // EL_TECLADO_DEL_ORDENADOR_APARTE
    "No se pudo guardar el idioma: se usa hasta que se apague el T-Deck. (E-NVS-10)",   // NO_SE_PUDO_GUARDAR_EL_IDIOMA
    "Idioma (primer arranque)",   // PANT_IDIOMA_INICIAL
    "Teclado del ordenador (primer arranque)",   // PANT_TECLADO_INICIAL
    "Idioma: español e inglés",   // IDIOMA_DOS_IDIOMAS
    "Comprueba que cada texto de la Bóveda está en español y en inglés, con los mismos huecos para los números y los nombres, que cada código de error (E-…) es el mismo en los dos y no se repite, que las fechas y los números salen según el idioma y que los errores técnicos llevan su código en los dos. No cambia tu idioma ni toca tus datos. Tarda un segundo.",   // COMPRUEBA_QUE_CADA_TEXTO_ESTA_EN
    "Todos los textos, en los dos idiomas",   // TODOS_LOS_TEXTOS_EN_LOS_DOS
    "Los mismos huecos (números, nombres) en los dos",   // LOS_MISMOS_HUECOS_D_S_EN_LOS
    "Los mismos códigos de error en los dos",   // LOS_MISMOS_CODIGOS_DE_ERROR
    "Fechas y números, en cada idioma",   // FECHAS_Y_NUMEROS_EN_CADA
    "Errores técnicos, con su código en los dos",   // ERRORES_TECNICOS_EN_LOS_DOS
    "al texto %u le falta un idioma",   // EL_TEXTO_N_FALTA_EN_UN_IDIOMA
    "%u textos, en español y en inglés",   // TEXTOS_EN_ESPANOL_Y_EN_INGLES
    "el texto %u no tiene los mismos huecos: «%s» y «%s»",   // EL_TEXTO_N_NO_TIENE_LOS_MISMOS
    "en cada texto, los mismos huecos y en el mismo orden en los dos idiomas",   // LOS_MISMOS_HUECOS_EN_LOS_DOS
    "el código de error del texto %u no es el mismo en los dos idiomas",   // EL_CODIGO_DEL_TEXTO_N_NO_ES_EL
    "el código %s está en dos textos",   // EL_CODIGO_ESTA_EN_DOS_TEXTOS
    "%u códigos de error: cada uno en un solo texto e igual en los dos idiomas",   // CODIGOS_DE_ERROR_CADA_UNO_EN_UN
    "las fechas o los números no salen según el idioma",   // LAS_FECHAS_O_LOS_NUMEROS_NO
    "«5 de diciembre de 2026» y «December 5, 2026»; 13,5 y 20 000 · 13.5 y 20,000",   // FECHAS_Y_NUMEROS_SEGUN_EL_IDIOMA
    "un error técnico no lleva el mismo código en los dos idiomas",   // UN_ERROR_TECNICO_NO_LLEVA_EL_MISMO
    "un error de la microSD sale con %s en español y en inglés, con su texto traducido",   // UN_ERROR_TECNICO_LLEVA_EL_MISMO
    "Pruebas del idioma",   // PRUEBAS_DEL_IDIOMA
    "Escribir por USB",   // ESCRIBIR_POR_USB
    "Escribiste esta contraseña por USB y no está guardada. ¿Guardarla como contraseña nueva?",   // LA_ESCRIBISTE_POR_USB_Y_NO_ESTA
    "Seguir aquí",   // SEGUIR_EN_EL_GENERADOR
    "Generador: escribir por USB y preguntar al salir",   // GENERADOR_ESCRIBIR_POR_USB_Y
    "«Escribir por USB» mandó %u y %u teclas en vez de %u (o pulsó Intro o Tab, o cambió la contraseña)",   // ESCRIBIR_POR_USB_TECLAS_EN_VEZ_DE
    "tras escribirla por USB, al salir no pregunta si guardarla",   // AL_SALIR_NO_PREGUNTA_SI_GUARDARLA
    "«Seguir aquí» no cierra la pregunta o se olvida de que se escribió",   // SEGUIR_AQUI_NO_CIERRA_LA_PREGUNTA
    "«Guardar» en la pregunta no abre la contraseña nueva con la generada",   // GUARDAR_EN_LA_PREGUNTA_NO_ABRE_LA
    "tras guardarla, al salir sigue preguntando",   // TRAS_GUARDARLA_SIGUE_PREGUNTANDO
    "escribe la misma contraseña dos veces (%u teclas cada vez, sin Intro ni Tab); al salir pregunta si guardarla; «Seguir aquí» y «Guardar» funcionan",   // ESCRIBE_LA_MISMA_DOS_VECES_SIN
    "Teclado y ratón: letras y signos (español e inglés)",   // TR_P_LETRAS
    "Teclado y ratón: Intro, Retroceso, Tab, Esc, Supr, flechas y F1–F12",   // TR_P_ESPECIALES
    "Teclado y ratón: Ctrl, Alt, Mayús y Windows, para la siguiente tecla",   // TR_P_MODIFICADORES
    "Teclado y ratón: mover el ratón con aceleración",   // TR_P_MOVER
    "Teclado y ratón: clic, arrastrar, clic derecho y Ctrl+clic",   // TR_P_CLIC
    "Teclado y ratón: «Desplazar» mueve la página",   // TR_P_DESPLAZAR
    "Teclado y ratón: soltar todo, sin ordenador y si deja de responder",   // TR_P_SOLTAR
    "no hay memoria para el ordenador de mentira",   // TR_SIN_MEMORIA_PRUEBA
    "%s: %u teclas pulsadas, debían ser %u",   // TR_TECLAS_N_DEBIAN_SER
    "%s: la tecla %u es %02X:%02X y debía ser %02X:%02X",   // TR_TECLA_ES_DEBIA_SER
    "%s: quedó algo pulsado en el ordenador",   // TR_QUEDO_ALGO_PULSADO
    "U+%04X no existe en esta distribución y aun así se envió algo",   // TR_NO_SALE_Y_ENVIO
    "%s: no se envió",   // TR_NO_SE_ENVIO
    "13 caracteres con las dos distribuciones: las mismas teclas que «Escribir por USB»; lo que no existe (ñ € en inglés) no se envía",   // TR_LETRAS_BIEN
    "tecla especial %d: código %02X, debía ser %02X",   // TR_CODIGO_MAL
    "%u teclas especiales con su código, también Intro; nada queda pulsado",   // TR_ESPECIALES_BIEN
    "tocar Ctrl no lo pone",   // TR_CTRL_NO_SE_PUSO
    "tocar Ctrl dos veces no lo quita (o envía algo)",   // TR_CTRL_NO_SE_QUITO
    "Ctrl sigue puesto después de una tecla",   // TR_CTRL_NO_SE_GASTO
    "tocar Windows una vez ya envía algo",   // TR_WIN_ENVIO_ANTES
    "Windows dos veces no envía la tecla de Windows sola (o no la suelta)",   // TR_WIN_SOLA_MAL
    "Ctrl+C, Ctrl+Alt+Supr, Mayús+á = Á; valen para una tecla, otro toque los quita y Windows dos veces = Windows sola",   // TR_MODIFICADORES_BIEN
    "con %d pulsos (velocidad %d) no se mueve bien",   // TR_PIXELES_MAL
    "sin aceleración con %d pulsos (velocidad %d)",   // TR_SIN_ACELERACION
    "la velocidad %d no es más rápida que la anterior",   // TR_VELOCIDAD_MAL
    "al mover llegó un informe que no es solo de mover",   // TR_INFORME_RATON_RARO
    "se movió %d, %d y debía ser %d, -%d (en %u informes)",   // TR_SUMA_MAL
    "con aceleración: 1 pulso = %d px, 5 pulsos = %d px (normal); partido en trozos de 127 como mucho",   // TR_MOVER_BIEN
    "al pulsar la bola no llega el botón izquierdo",   // TR_CLIC_MAL
    "al girar la bola pulsada no arrastra",   // TR_ARRASTRAR_MAL
    "al soltar la bola no se suelta el botón",   // TR_CLIC_NO_SE_SOLTO
    "con «Clic derecho» no llega el botón derecho",   // TR_CLIC_DERECHO_MAL
    "«Clic derecho» sigue puesto después de un clic",   // TR_CLIC_DERECHO_SIGUE
    "Ctrl+clic no pulsa Ctrl durante el clic o no lo suelta",   // TR_CTRL_CLIC_MAL
    "clic izquierdo, arrastrar con la bola pulsada, «Clic derecho» para un clic y Ctrl+clic",   // TR_CLIC_BIEN
    "con «Desplazar» se movió la flecha",   // TR_DESPLAZAR_MOVIO
    "con «Desplazar», rueda %d y a los lados %d (debían ser 1 y 1)",   // TR_DESPLAZAR_MAL
    "sin «Desplazar» la bola sigue moviendo la página",   // TR_DESPLAZAR_NO_SE_QUITO
    "la bola mueve la página arriba, abajo y a los lados (un paso cada %d pulsos) sin mover la flecha",   // TR_DESPLAZAR_BIEN
    "antes de soltar todo no había nada pulsado",   // TR_NADA_PULSADO_ANTES
    "«soltar todo» deja algo pulsado",   // TR_NO_SOLTO_TODO
    "sin ordenador se envió algo (o no lo dice)",   // TR_SIN_ORDENADOR_ENVIO
    "cuando el ordenador deja de responder no lo dice",   // TR_FALLO_NO_DICHO
    "todo se suelta (teclas, botones, Ctrl, «Clic derecho»); sin ordenador no envía nada; si deja de responder, lo dice",   // TR_SOLTAR_BIEN
    "Teclado y ratón",   // TECLADO_Y_RATON
    "Pruebas de teclado y ratón",   // PRUEBAS_DE_TECLADO_Y_RATON
    "El T-Deck como teclado y ratón del ordenador (cable USB)",   // EL_T_DECK_COMO_TECLADO_Y_RATON
    "Teclado y ratón: la lógica",   // TECLADO_Y_RATON_LOGICA
    "Teclado y ratón: la pantalla y el aparato",   // TECLADO_Y_RATON_EN_EL_T_DECK
    "Primero la lógica (teclas, Ctrl, Alt, Mayús, Windows, ratón, clic, Desplazar y soltar todo) y después la pantalla y el aparato, siempre con un ordenador de mentira: nunca escribe en el tuyo.",   // PRIMERO_LA_LOGICA_TR
    "Conectado: lo que escribes y la bola van al ordenador.",   // TR_CONECTADO_VA_AL_ORDENADOR
    "Conecta el cable USB a un ordenador tuyo.",   // TR_CONECTA_EL_CABLE
    "«%s» no existe en el teclado %s del ordenador: no se ha enviado.",   // TR_NO_EXISTE_EN_EL_TECLADO
    "inglés (EE. UU.)",   // TR_DIST_INGLES
    "español",   // TR_DIST_ESPANOL
    "El ordenador no recoge las teclas: se ha soltado todo. (E-USB-03)",   // TR_EL_ORDENADOR_NO_RESPONDE
    "No hay memoria para el modo teclado y ratón. (E-USB-04)",   // TR_SIN_MEMORIA
    "Salir",   // TR_SALIR
    "Ctrl",   // TR_CTRL
    "Alt",   // TR_ALT
    "Mayús",   // TR_MAYUS
    "Clic dcho.",   // TR_CLIC_DERECHO
    "Desplazar",   // TR_DESPLAZAR
    "Esc",   // TR_ESC
    "Tab",   // TR_TAB
    "Supr",   // TR_SUPR
    "Más teclas: Windows, Inicio, Fin, F1–F12 \xEF\x81\x94",   // TR_MAS_TECLAS
    "Windows",   // TR_WIN
    "Inicio",   // TR_INICIO
    "Fin",   // TR_FIN
    "Re Pág",   // TR_REPAG
    "Av Pág",   // TR_AVPAG
    "\xEF\x81\x93" " Volver a las teclas",   // TR_VOLVER_A_LAS_TECLAS
    "La bola mueve el ratón; pulsarla es un clic, y si la giras pulsada, arrastras. «Clic dcho.»: el siguiente clic es derecho. «Desplazar»: la bola mueve la página. Ctrl, Alt, Mayús y Windows valen para la siguiente tecla (otro toque las quita); Windows dos veces abre el menú Inicio. Las tildes y la ñ, como siempre. Salir: «Salir» o Alt+C. Puede que no funcione en la BIOS ni antes de que arranque el sistema.",   // TR_AYUDA
    "Teclado y ratón: las teclas del T-Deck van al ordenador; Alt+C sale",   // TR_P_TECLAS_AL_ORDENADOR
    "Teclado y ratón: la bola mueve, hace clic y arrastra",   // TR_P_LA_BOLA
    "Teclado y ratón: los botones de la pantalla",   // TR_P_BOTONES
    "Teclado y ratón: salir, bloquear y quitar el cable lo sueltan todo",   // TR_P_SALIR
    "Teclado y ratón: lo que ve el ordenador y la memoria",   // TR_P_MEMORIA
    "no se encendió el modo teclado y ratón (o el envío libre)",   // TR_NO_SE_ENCENDIO_EL_MODO
    "una tecla fue a la pantalla del T-Deck en vez de al ordenador",   // TR_TECLA_FUE_A_LA_PANTALLA
    "el ordenador recibió %u teclas en vez de %u (o sin Intro y Retroceso al final, o quedó algo pulsado)",   // TR_TECLAS_RECIBIDAS_MAL
    "Retroceso hizo Atrás en el T-Deck",   // TR_RETROCESO_FUE_ATRAS
    "deslizar el dedo sería Atrás (debe no salir)",   // TR_DESLIZAR_FUE_ATRAS
    "Alt+C no sale (o fue al ordenador)",   // TR_ALT_C_NO_SALE
    "«hola», ñ, Intro y Retroceso llegan al ordenador; Retroceso y deslizar no salen; Alt+C sale",   // TR_TECLAS_BIEN
    "girar la bola no mueve el ratón (o hacia el lado contrario)",   // TR_BOLA_NO_MUEVE
    "con la bola pulsada no arrastra",   // TR_BOLA_NO_ARRASTRA
    "al soltar la bola no se suelta el botón",   // TR_BOLA_NO_SUELTA
    "la bola pulsada pidió algo al T-Deck (menú o clic)",   // TR_BOLA_FUE_AL_MENU
    "la bola mueve el ratón, pulsada hace clic y arrastra, y nunca va al menú del T-Deck",   // TR_BOLA_BIEN
    "el botón Ctrl no se marca al tocarlo",   // TR_CTRL_NO_SE_MARCA
    "Ctrl de la pantalla + c no da Ctrl+C (o Ctrl sigue marcado)",   // TR_CTRL_C_PANTALLA_MAL
    "«Clic dcho.» de la pantalla no hace un clic derecho (o sigue marcado)",   // TR_CLIC_DERECHO_PANTALLA_MAL
    "«Desplazar» de la pantalla no mueve la página",   // TR_DESPLAZAR_PANTALLA_MAL
    "la ñ de la pantalla no envía lo que debe con este teclado",   // TR_ENE_PANTALLA_MAL
    "«Más teclas» no enseña la segunda página",   // TR_PAGINA_2_MAL
    "F5 de la segunda página no envía F5",   // TR_F5_MAL
    "Ctrl+C, «Clic dcho.», «Desplazar», la ñ y F5 de la segunda página funcionan",   // TR_BOTONES_BIEN
    "caso %d (1 salir, 2 bloquear, 3 quitar el cable): quedó algo pulsado o encendido",   // TR_NO_SOLTO_AL_SALIR
    "sin la pantalla abierta, el envío libre aún manda teclas o el ratón",   // TR_LIBRE_FUERA_MAL
    "salir, bloquear y quitar el cable lo sueltan todo; fuera de la pantalla no se envía nada (ni Intro ni el ratón)",   // TR_SALIR_BIEN
    "el ratón no se apuntó al encender el USB (sin PSRAM)",   // TR_SIN_RATON
    "abrir y cerrar el modo 3 veces gasta %ld B de RAM interna",   // TR_RAM_INTERNA_CRECE
    "el ordenador ve 1 teclado y 1 ratón; abrir y cerrar no gasta RAM interna (estado de %u B en la PSRAM)",   // TR_MEMORIA_BIEN
    "La bóveda está cerrada. Sin contraseña puedes seguir en Utilidades: pulsa «Volver a Utilidades».",   // SB_LOGIN_CERRADA
    "Volver a Utilidades",   // SB_VOLVER_A_UTILIDADES
    "Bloquear del todo",   // SB_BLOQUEAR_DEL_TODO_BOTON
    "Bloqueada del todo: Utilidades ya no se abre sin la contraseña.",   // SB_BLOQUEADA_DEL_TODO
    "La bóveda está cerrada. Para ver lo guardado, escribe la contraseña (toca el candado de arriba).",   // SB_CERRADA_LO_GUARDADO
    "Bóveda cerrada: estas cuentas no se guardan y se borran al salir de la calculadora.",   // SB_CALC_SOLO_MEMORIA
    "La contraseña de antes está oculta. Para verla, escribirla por USB o guardarla, escribe la contraseña de la bóveda. «Generar» hace otra.",   // SB_GEN_OCULTA
    "La contraseña de antes la escribiste por USB y no está guardada. ¿Guardarla? (pide la contraseña de la bóveda)",   // SB_GEN_OCULTA_ESCRITA
    "Aquí está la contraseña de antes (oculta: toca el ojo para verla).",   // SB_GEN_RECUPERADA
    "Ver la de antes (pide la contraseña)",   // SB_GEN_VER_LA_DE_ANTES
    "Utilidades sin bloqueo: sí",   // SB_OPCION_SI
    "Utilidades sin bloqueo: no",   // SB_OPCION_NO
    "Si se cierra estando en Utilidades, sigues allí sin contraseña (calendario, Generador, Teclado y ratón…). Lo guardado la pide. Todo sigue cifrado.",   // SB_OPCION_EXPLICACION
    "Encendida. Ojo: quien coja el T-Deck en Utilidades podrá usar «Teclado y ratón» en tu ordenador, generar y escribir contraseñas por USB y ver dónde está (GPS). Bloquear a mano sigue bloqueándolo todo.",   // SB_ENCENDIDA_AVISO
    "Apagada: al cerrarse, la bóveda se bloquea entera, como siempre.",   // SB_APAGADA
    "Utilidades sin bloqueo",   // SB_PRUEBAS_TITULO
    "Primero las reglas (qué se abre sin contraseña, cuándo se cierra por detrás, a dónde se va y se vuelve, la opción en la bóveda). Después, en el T-Deck, como si la bóveda estuviera cerrada (sin cerrarla): calculadora, Generador, la pantalla de la contraseña y Teclado y ratón. Datos falsos; el ordenador, de mentira.",   // SB_PRUEBAS_EXPLICACION
    "Utilidades sin bloqueo: reglas",   // SB_SECCION_REGLAS
    "Utilidades sin bloqueo: en el T-Deck",   // SB_SECCION_EQUIPO
    "Sin contraseña, solo las utilidades que no usan lo guardado",   // SB_P_LIBRES
    "Solo el bloqueo automático en Utilidades, con la opción, cierra por detrás",   // SB_P_CUANDO
    "A dónde se va al cerrarse y a dónde se vuelve tras la contraseña",   // SB_P_DESTINOS
    "La opción se guarda cifrada en la bóveda (y sin ella, apagada)",   // SB_P_OPCION
    "Historial de la calculadora en memoria: el mismo límite",   // SB_P_CALC_MEMORIA
    "la pantalla %d debería abrirse sin contraseña",   // SB_P_DEBERIA_LIBRE
    "la pantalla %d se abriría sin contraseña y no debe",   // SB_P_NO_DEBERIA_LIBRE
    "se abren %d pantallas sin contraseña (tienen que ser 11)",   // SB_P_CUANTAS_LIBRES
    "%d pantallas de Utilidades sin contraseña; Notas, Contraseñas, Configuración, Transferir, Lugares, claves de dos pasos y grabaciones la piden",   // SB_P_LIBRES_BIEN
    "el bloqueo automático en Utilidades con la opción encendida no cierra por detrás",   // SB_P_NO_CIERRA_DETRAS
    "bloquear a mano cerraría por detrás (tiene que bloquearlo todo)",   // SB_P_A_MANO_DETRAS
    "con la opción apagada cerraría por detrás",   // SB_P_APAGADA_DETRAS
    "fuera de Utilidades (pantalla %d) cerraría por detrás",   // SB_P_FUERA_DETRAS
    "solo el automático, con la opción y en Utilidades; a mano o fuera de Utilidades, se bloquea todo",   // SB_P_CUANDO_BIEN
    "cerrándose en la pantalla %d va a la %d",   // SB_P_DESTINO_MAL
    "tras la contraseña pedida en la pantalla %d vuelve a la %d",   // SB_P_VOLVER_MAL
    "la nota de un día vuelve al calendario, un lugar al GPS, las claves y grabaciones a la lista; tras la contraseña, a lo que se quería abrir",   // SB_P_DESTINOS_BIEN
    "no hay memoria para la prueba",   // SB_P_SIN_MEMORIA
    "guardada como %d, al leerla no sale igual",   // SB_P_OPCION_NO_VUELVE
    "el JSON lleva «ul» cuando está apagada o no lo lleva cuando está encendida",   // SB_P_OPCION_JSON_MAL
    "una bóveda de antes (sin la opción) no sale apagada",   // SB_P_OPCION_VIEJA_MAL
    "al vaciar la base de datos, la opción no vuelve a apagada",   // SB_P_OPCION_VACIAR_MAL
    "encendida y apagada se leen igual; las bóvedas de antes la tienen apagada",   // SB_P_OPCION_BIEN
    "tras 105 cuentas hay %u (o no salen las más viejas)",   // SB_P_CALC_LIMITE_MAL
    "acepta una cuenta vacía",   // SB_P_CALC_VACIA_MAL
    "como mucho %u cuentas; las más viejas salen",   // SB_P_CALC_BIEN
    "Calculadora con la bóveda cerrada: solo en memoria",   // SB_P_E_CALC
    "Generador: la de antes, oculta hasta escribir la contraseña",   // SB_P_E_GEN_OCULTA
    "Generador con la bóveda cerrada: generar y escribir por USB",   // SB_P_E_GEN_USB
    "Pantalla de la contraseña: «Volver a Utilidades» y «Bloquear del todo»",   // SB_P_E_LOGIN
    "Teclado y ratón: al cerrarse suelta todo y sigue",   // SB_P_E_TR
    "simulando la bóveda cerrada, las Utilidades aún ven lo guardado",   // SB_P_VE_LA_BOVEDA
    "la cuenta no fue al historial de memoria (hay %u) o quiso guardarse",   // SB_P_CALC_NO_A_MEMORIA
    "al salir de la calculadora, el historial de memoria no se borra",   // SB_P_CALC_NO_SE_BORRA
    "la cuenta hecha con la bóveda cerrada llegó al historial guardado",   // SB_P_CALC_A_LA_BOVEDA
    "la cuenta va al historial de memoria, nunca a la bóveda, y se borra al salir",   // SB_P_CALC_BIEN_EQUIPO
    "con la bóveda cerrada, la contraseña de antes no queda oculta (o falta «Ver la de antes»)",   // SB_P_GEN_NO_OCULTA
    "al abrir la bóveda, la contraseña de antes no vuelve igual a su campo",   // SB_P_GEN_NO_VUELVE
    "oculta mientras está cerrada; al abrirla vuelve la misma (y si se escribió por USB, se recuerda)",   // SB_P_GEN_OCULTA_BIEN
    "llegaron %u teclas en vez de %u (o un Intro o un Tab)",   // SB_P_GEN_USB_MAL
    "genera y la escribe entera, sin Intro; al salir pregunta si guardarla",   // SB_P_GEN_USB_BIEN
    "sin estar cerrada por detrás salen «Volver a Utilidades» o «Bloquear del todo»",   // SB_P_LOGIN_SIN_CERRAR
    "cerrada por detrás no salen «Volver a Utilidades» y «Bloquear del todo»",   // SB_P_LOGIN_CERRADA_MAL
    "los dos botones solo salen con la bóveda cerrada por detrás",   // SB_P_LOGIN_BIEN
    "al cerrarse se queda algo pulsado en el ordenador",   // SB_P_TR_NO_SUELTA
    "después de cerrarse ya no envía las teclas al ordenador",   // SB_P_TR_NO_SIGUE
    "suelta Ctrl y el botón, y las teclas siguen yendo al ordenador",   // SB_P_TR_BIEN
    "Grabación rápida",   // RAPIDA_TITULO
    "Guardada y cifrada (%s). Puedes oírla aquí ahora; al entrar con tu contraseña, estará en la Grabadora.",   // RAPIDA_GUARDADA
    "Guardada y cifrada. Al entrar con tu contraseña, estará en la lista de la Grabadora.",   // RAPIDA_GUARDADA_AL_ENTRAR
    "Se llegó al límite sin contraseña (10 grabaciones o 2 horas en total): se ha parado y guardado.",   // RAPIDA_LIMITE_PARADA
    "No se puede grabar sin contraseña: la clave de las grabaciones de la microSD no es la que apuntó este T-Deck. Entra con tu contraseña. (E-BOV-12)",   // RAPIDA_CLAVE_NO_COINCIDE
    "Entra con tu contraseña para grabar más.",   // RAPIDA_ENTRA_PARA_GRABAR_MAS
    "Sin contraseña: hasta 10 grabaciones o 2 horas en total. Queda: %s. Se guardan cifradas; oírlas después pide la contraseña.",   // RAPIDA_INFO
    "Cifrado mientras graba. A los 30 s se apaga la luz de la pantalla: toca cualquier tecla para verla.",   // RAPIDA_INFO_GRABANDO
    "Sigue la grabación de la Grabadora (la bóveda está bloqueada). Al parar se guarda; al entrar, estará en su lista.",   // RAPIDA_INFO_SUELTA
    "Para primero la grabación.",   // RAPIDA_PARA_PRIMERO
    "Descartar",   // RAPIDA_DESCARTAR
    "¿Descartar la grabación que acabas de hacer? Se borra de forma segura. Las anteriores no se tocan.",   // RAPIDA_DESCARTAR_PREGUNTA
    "Descartada: borrada de forma segura.",   // RAPIDA_DESCARTADA
    "No se pudo borrar de la microSD (¿se ha quitado?). Sigue cifrada en la tarjeta: al entrar con tu contraseña pasará a la Grabadora y podrás borrarla allí. (E-AUD-19)",   // RAPIDA_NO_SE_PUDO_DESCARTAR
    "Ya no se puede oír aquí: entra con tu contraseña para oírla en la Grabadora.",   // RAPIDA_YA_NO_SE_PUEDE_OIR
    "Grabación rápida",   // RAPIDA_NOMBRE_SIN_HORA
    "¡Ojo! Lo que escribas va al ORDENADOR, no a la Bóveda: nunca escribas aquí tu contraseña. Se cierra solo a los 5 min sin usar.",   // TR_AVISO_DESDE_LOGIN
    "no graba con la clave pública de la bóveda (modo 2)",   // NO_VA_CON_LA_CLAVE_PUBLICA
    "al bloquear se para la grabación (tenía que seguir)",   // AL_BLOQUEAR_SE_PARA_LA_GRABACION
    "con la bóveda cerrada no sigue escribiendo en la microSD",   // CON_LA_BOVEDA_CERRADA_NO_SIGUE
    "Escuchar una de más de 2 min leyendo la microSD (pantalla redibujándose): ni un corte",   // ESCUCHAR_MAS_DE_2_MIN_LEYENDO
    "no empieza a sonar leyendo la microSD: %s",   // NO_EMPIEZA_LEYENDO_LA_MICROSD
    "tarda más de 3 s en empezar a sonar",   // TARDA_MAS_DE_3_S_EN_EMPEZAR
    "2 min 5 s leyendo la microSD por trozos grandes: empieza en %lu ms y suena hasta el final sin cortes",   // LARGA_DE_LA_MICROSD_BIEN
    "Grabación rápida: sin índice, oírla solo con su clave, «Descartar» y pasar a la lista",   // GRABACION_RAPIDA_PRUEBA
    "al parar no queda para oírla justo después",   // RAPIDA_P_NO_QUEDA_PARA_OIR
    "la rápida aparece en el índice antes de entrar",   // RAPIDA_P_VA_AL_INDICE
    "el nombre y la fecha no se leen con la DEK",   // RAPIDA_P_NOMBRE
    "no se oye entera justo después: %s",   // RAPIDA_P_NO_SE_OYE
    "después de olvidarla, se abre sin la DEK",   // RAPIDA_P_SE_ABRE_SIN_CLAVE
    "«Descartar» no la borra",   // RAPIDA_P_DESCARTAR_NO_BORRA
    "«Descartar» dice: «%s»",   // RAPIDA_P_DESCARTAR_AVISO
    "«Descartar» borra también la anterior",   // RAPIDA_P_DESCARTAR_BORRA_OTRA
    "al entrar no pasa a la lista de la Grabadora",   // RAPIDA_P_NO_PASA
    "en la lista, el nombre, la fecha o la duración no cuadran",   // RAPIDA_P_NOMBRE_O_DURACION
    "se queda también en la carpeta de las rápidas",   // RAPIDA_P_SE_QUEDA
    "graba sin índice, se oye entera solo con su clave, después ya no; «Descartar» borra solo esa; al entrar pasa a la lista (%s)",   // RAPIDA_P_BIEN
    "La luz al grabar: la primera tecla, toque o movimiento solo la enciende",   // LUZ_AL_GRABAR_PRUEBA
    "con la luz encendida se traga una tecla o un toque",   // LUZ_P_CON_LUZ
    "con la luz apagada, una tecla no la enciende",   // LUZ_P_TECLA
    "la tecla siguiente también se pierde",   // LUZ_P_SEGUNDA
    "el toque o el botón (%d) no se traga entero hasta soltarlo",   // LUZ_P_TOQUE
    "mover la bola no enciende la luz",   // LUZ_P_MOVER
    "apagada, la primera tecla, toque, clic o movimiento solo la enciende; lo siguiente ya funciona",   // LUZ_P_BIEN
    "Desde la pantalla de la contraseña: aviso, se cierra a los 5 min sin usar",   // TR_P_DESDE_LOGIN
    "se ve sin entrar cuando no se abrió desde la pantalla de la contraseña (o al revés)",   // TR_P_LOGIN_PUBLICA
    "no sale el aviso de que lo tecleado va al ordenador",   // TR_P_LOGIN_AVISO
    "la cuenta de los 5 minutos sin usar no cuadra",   // TR_P_LOGIN_CADUCA
    "una tecla no cuenta como uso",   // TR_P_LOGIN_USO
    "se ve sin entrar solo si se abrió desde allí, con el aviso; se cierra a los 5 min sin usar y cada tecla cuenta como uso",   // TR_P_LOGIN_BIEN
    "con cable",   // BAT_CON_CABLE
    "%d %%",   // BAT_PCT
    "%s%s%s V",   // BAT_ICONO_V
    "%s%s%s\n%s V",   // BAT_ICONO_PCT_V
    "Calibración de la batería (descarga)",   // BAT_CAL_TITULO
    "Factor: %u (×10000) · calibración de fábrica del ADC: %u\nUna línea por minuto: minuto;mV (crudos: ×2, sin el factor)\n",   // BAT_CAL_CABECERA
    "# Cancelada\n",   // BAT_CAL_CANCELADA_LINEA
    "# Parada: se puso el cable\n",   // BAT_CAL_CABLE_LINEA
    "# Parada: más de 48 horas\n",   // BAT_CAL_DEMASIADO_LINEA
    "# Curva guardada (%u minutos). mV crudos del 100 %% al 0 %%:",   // BAT_CAL_RESULTADO_LINEA
    "# No vale para calibrar (%u minutos): muy corta, con muchos huecos o sin bajar lo normal\n",   // BAT_CAL_NO_VALE_LINEA
    "Batería",   // BAT_TITULO
    "No hay memoria para medir la batería.",   // BAT_SIN_MEMORIA
    "Con cable: con el cable puesto no se puede medir la batería. Si carga, lo dice la luz azul del lateral.",   // BAT_ESTADO_CABLE
    "Midiendo la batería…",   // BAT_ESTADO_MIDIENDO
    "%d %% · %s V",   // BAT_ESTADO_PCT_V
    "la de esta batería (descarga de %u h %u min)",   // BAT_CURVA_PROPIA
    "la normal de una batería de litio",   // BAT_CURVA_LITIO_TXT
    "ninguna (valores por defecto)",   // BAT_ADC_NINGUNA
    "tensión de referencia",   // BAT_ADC_VREF
    "dos puntos",   // BAT_ADC_DOS_PUNTOS
    "dos puntos y curva",   // BAT_ADC_CURVA
    "ajustado con «Batería llena ahora»",   // BAT_AJUSTADO
    "sin ajustar",   // BAT_SIN_AJUSTAR
    "Lectura: %s V (sin corregir) · corrección ×%s (%s)\nCurva: %s\nCalibración de fábrica del ADC: %s",   // BAT_DETALLE
    "Arriba a la derecha se ve:",   // BAT_MOSTRAR_TXT
    "Porcentaje",   // BAT_VER_PCT_BOTON
    "Voltaje",   // BAT_VER_V_BOTON
    "Los dos",   // BAT_VER_AMBOS_BOTON
    "Para afinar el voltaje: carga el T-Deck hasta que se apague la luz azul del lateral, quita el cable, espera un minuto sin tocar nada y pulsa «Batería llena ahora».",   // BAT_LLENA_EXPLICA
    "Batería llena ahora",   // BAT_LLENA_BOTON
    "Quitar el ajuste",   // BAT_QUITAR_AJUSTE_BOTON
    "Ajustado: la corrección es ×%s. A partir de ahora marca 4,20 V con la batería llena.",   // BAT_LLENA_HECHO
    "Quita el cable primero: con él no se puede medir la batería.",   // BAT_LLENA_QUITA_CABLE
    "Espera un poco más: hace falta medir 30 segundos sin cable y sin Wi-Fi, grabar ni sonido.",   // BAT_LLENA_ESPERA_TXT
    "La lectura no es la de una batería llena (está muy lejos de 4,20 V). No se ha cambiado nada.",   // BAT_LLENA_RARA_TXT
    "Ajuste quitado: vuelve la corrección normal.",   // BAT_AJUSTE_QUITADO
    "Calibrar con una descarga (mejor de noche): carga el T-Deck del todo, quita el cable y pulsa el botón. Apunta el voltaje cada minuto en la microSD hasta que se apague solo; no lo uses mientras tanto. Al encenderlo otra vez, calcula la curva de tu batería.",   // BAT_CAL_EXPLICA
    "Calibrar con una descarga",   // BAT_CAL_EMPEZAR_BOTON
    "Cancelar la calibración (%lu min)",   // BAT_CAL_CANCELAR_BOTON
    "Calibrando. Déjalo así hasta que se apague solo. Se apunta en %s",   // BAT_CAL_EMPEZADA
    "Calibración cancelada.",   // BAT_CAL_CANCELADA
    "Quita el cable primero: la calibración mide cómo se descarga la batería.",   // BAT_CAL_QUITA_CABLE
    "Volver a la curva normal",   // BAT_QUITAR_CURVA_BOTON
    "Vuelve la curva normal de una batería de litio.",   // BAT_CURVA_QUITADA
    "No se pudo guardar el ajuste de la batería (E-BAT-01)",   // BAT_E_GUARDAR
    "No se pudo empezar: no se puede escribir en la microSD (E-BAT-02)",   // BAT_E_CAL_ARCHIVO
    "Con Transferir encendido no se puede grabar. Pulsa «Detener» en Transferir y vuelve a pulsar dos veces la tecla del micrófono.",   // ATAJO_CON_TRANSFERIR
    "Desplazar en los bordes: %s",   // DESPLAZAR_EN_LOS_BORDES
    "Batería: media, corrección y filtro",   // BAT_P_NOMBRE_MEDIDA
    "Batería: cable, carga y texto",   // BAT_P_NOMBRE_CABLE
    "Batería: curva de una descarga",   // BAT_P_NOMBRE_CURVA
    "la media sin las lecturas raras da %lu mV (debería ser 3900)",   // BAT_P_MEDIA
    "4000 mV corregidos dan %lu (deberían ser 4200)",   // BAT_P_CORREGIR
    "«Batería llena ahora» no calcula bien el ajuste (o acepta uno disparatado)",   // BAT_P_LLENA
    "la primera medida no sale bien (%d %%, %u mV)",   // BAT_P_PRIMERA
    "sin cable, el porcentaje sube con una lectura rara (%d %% tras %d %%)",   // BAT_P_SUBE
    "una lectura rara hace saltar el porcentaje (%d %% → %d %%)",   // BAT_P_SALTO
    "la batería baja y el porcentaje no (%d %% → %d %%)",   // BAT_P_NO_BAJA
    "media y filtro bien; %d %% → %d %% al bajar",   // BAT_P_MEDIDA_BIEN
    "con el cable no sale el rayo con «con cable» (sale «%s»)",   // BAT_P_CABLE
    "entre los dos umbrales deja de ver el cable",   // BAT_P_CABLE_BAILA
    "al quitar el cable da un número antes de asentarse",   // BAT_P_SIN_CABLE
    "al quitar el cable el número no vuelve",   // BAT_P_VUELVE
    "con carga (Wi-Fi, grabar) el porcentaje cambia de golpe (%d %% → %d %%)",   // BAT_P_CARGA
    "el texto del indicador no es el elegido («%s»)",   // BAT_P_TEXTO
    "cable, carga y textos bien (%d %%)",   // BAT_P_CABLE_BIEN
    "no saca la curva de una descarga buena",   // BAT_P_CURVA_NO
    "la curva sube en el punto %d",   // BAT_P_CURVA_SUBE
    "la curva empieza en %u mV y acaba en %u mV (debería ser unos 4040 y 3310)",   // BAT_P_CURVA_EXTREMOS
    "a mitad de la descarga marca %d %% (debería ser unos 50 %%)",   // BAT_P_CURVA_MITAD
    "acepta una descarga demasiado corta",   // BAT_P_CURVA_CORTA
    "acepta una descarga que no baja",   // BAT_P_CURVA_PLANA
    "acepta una descarga con la mitad de los minutos sin lectura",   // BAT_P_CURVA_HUECOS
    "no lee bien las líneas «minuto;mV» del archivo",   // BAT_P_LINEAS
    "curva de %u minutos bien: siempre baja y a mitad marca la mitad",   // BAT_P_CURVA_BIEN
    "la tarea de fondo está ocupada: vuelve a probar",   // BAT_P_TAREA_OCUPADA
    "la batería se leyó mientras el TRNG tenía el cerrojo",   // BAT_P_A_LA_VEZ_TRNG
    "Atajo: dos pulsaciones del micrófono graban y paran",   // ATAJO_P_NOMBRE
    "una pulsación sola (o dos separadas) hace algo fuera de la Grabadora",   // ATAJO_P_UNA
    "escribiendo por USB, las dos pulsaciones no cancelan la escritura (o graban)",   // ATAJO_P_USB
    "dos pulsaciones no empiezan a grabar (%s)",   // ATAJO_P_NO_GRABA
    "otras dos pulsaciones no paran la grabación",   // ATAJO_P_NO_PARA
    "una no graba, dos graban y otras dos paran; escribiendo por USB, solo cancelan",   // ATAJO_P_BIEN
    "Desplazar en los bordes con la flecha de la bola",   // BORDE_P_NOMBRE
    "arriba del todo, con la flecha en el borde de arriba, se desplaza",   // BORDE_P_ARRIBA
    "empieza a desplazar antes de 0,4 s",   // BORDE_P_ESPERA
    "no empieza despacio y luego más rápido (%d px y luego %d px en medio segundo)",   // BORDE_P_ACELERA
    "al apartar la flecha sigue desplazando",   // BORDE_P_APARTAR
    "no llega al final o sigue al llegar",   // BORDE_P_FINAL
    "apagado en Accesibilidad, se desplaza igual",   // BORDE_P_APAGADO
    "con la flecha a 25 px del borde de arriba de la lista, no sube (la franja de arriba es de 30 px)",   // BORDE_P_ARRIBA_ANCHA
    "con la flecha sobre la barra (a %d px de arriba) se desplaza la lista (no debería: ahí está «Atrás»)",   // BORDE_P_BARRA
    "con una lista dentro de otra no se mueve la de dentro (o se mueve también la de fuera)",   // BORDE_P_DENTRO
    "espera 0,4 s, empieza despacio (%d px) y acelera (%d px); para al apartarla y al final; primero la de dentro",   // BORDE_P_BIEN
    "Copia de antes de cambiar de formato",   // ANTES_TITULO
    "No hay copia de antes: esta versión no ha tenido que convertir tus datos (tienen el mismo formato que la versión anterior). Se hará sola la próxima vez que una versión nueva cambie el formato, y entonces saldrán aquí «Preparar para volver a la versión anterior» y «Borrar la copia de antes».",   // ANTES_NO_HAY_COPIA
    "Esta versión convirtió tus datos a un formato nuevo y antes guardó una copia de cómo estaban (de %s). Sirve para volver a esa versión.",   // ANTES_HAY_COPIA
    "la versión que usabas antes, de la V1 a la V7; si no lo sabes, la V7: v0.7.16",   // ANTES_VERSION_SIN_APUNTAR
    "Preparar para volver a la versión anterior",   // ANTES_VOLVER_BOTON
    "Pone la copia en su sitio; luego instalas la otra versión desde Launcher",   // ANTES_VOLVER_SUB
    "Borrar la copia de antes",   // ANTES_BORRAR_BOTON
    "Con borrado seguro; ya no podrás volver a la versión anterior",   // ANTES_BORRAR_SUB
    "¿Volver a como estaban tus datos antes de la conversión? Se pierde TODO lo que hayas cambiado desde entonces (notas, contraseñas, grabaciones nuevas en la lista…). Después tendrás que instalar %s desde Launcher.",   // ANTES_VOLVER_PREGUNTA
    "\xEF\x81\xB9" "  Sí, preparar",   // ANTES_VOLVER_SI
    "Listo: tus datos están como antes de la conversión. Ahora apaga el T-Deck e instala %s desde Launcher. Si vuelves a entrar con esta versión, los convertirá otra vez (y hará otra copia).",   // ANTES_VUELTA_LISTA
    "\xEF\x80\x8C" "  Aceptar (se bloquea)",   // ANTES_ACEPTAR_BLOQUEAR
    "Lista para volver a la versión anterior.",   // ANTES_LISTA_BLOQUEO
    "¿Borrar la copia de antes de cambiar de formato? Se sobrescribe y se borra: ya no podrás volver a la versión anterior. No se puede deshacer.",   // ANTES_BORRAR_PREGUNTA
    "Copia de antes borrada.",   // ANTES_BORRADA
    "No se pudo borrar del todo la copia de antes: vuelve a intentarlo. (E-BOV-14)",   // ANTES_E_BORRAR
    "E-BOV-15 copia de antes: no se pudo poner en su sitio",   // ANTES_E_VOLVER
    "Al cambiar la contraseña maestra o el código de recuperación se borra la copia de antes de cambiar de formato (lleva los de ahora): ya no podrás volver a la versión anterior. ¿Seguir?",   // ANTES_AVISO_CAMBIO
    "Espera a que la Grabadora termine (grabar o escuchar).",   // ANTES_GRABADORA_OCUPADA
    "Detén Transferir antes.",   // ANTES_TRANSFERIR_ENCENDIDO
    "\xEF\x81\x94" "  Sí, seguir",   // ANTES_SEGUIR
    "No se pudo hacer la copia de antes de cambiar de formato: tus datos siguen en el formato de antes y se volverá a intentar al entrar. (E-BOV-16)",   // ANTES_E_COPIAR_AVISO
    "La copia de seguridad ya se está descargando: espera a que termine.",   // COPIA_YA_SE_ESTA_DESCARGANDO
    "Ese enlace de descarga ya no vale: vuelve a pedir la copia de seguridad.",   // COPIA_ENLACE_YA_NO_VALE
    "E-WEB-33 copia de seguridad: no se pudo leer la carpeta de la bóveda",   // COPIA_E_LEER
    "Descargando la copia de seguridad: %s de %s.\nMientras tanto no se guarda nada. «Detener» la corta.",   // COPIA_DESCARGANDO
    "¿Dejar descargar la copia de seguridad (%s)?\nNúmero: %04u\nVa cifrada, pero quien la tenga puede probar contraseñas sin límite en un ordenador.",   // COPIA_DEJAR_DESCARGAR
    "completa",   // COPIA_TIPO_COMPLETA
    "sin grabaciones",   // COPIA_TIPO_SIN_GRABACIONES
    "Sí, dejar descargar",   // COPIA_SI_DEJAR
    "Copia de seguridad enviada entera.",   // COPIA_ENVIADA
    "La descarga de la copia de seguridad se cortó: la del ordenador está incompleta. (E-WEB-34)",   // COPIA_CORTADA
    "Descargar copia de seguridad (de verdad, por la web)",   // COPIA_P_NOMBRE
    "Un enlace de descarga inventado se acepta: %s",   // COPIA_P_ENLACE_INVENTADO
    "Se puede pedir la copia sin la sesión: %s",   // COPIA_P_SIN_SESION
    "Tras el «Sí» no llega el enlace de descarga: %s",   // COPIA_P_SIN_ENLACE
    "La copia no se descarga: %s",   // COPIA_P_NO_LLEGA
    "Lo descargado no es un .tar entero (%u bytes)",   // COPIA_P_NO_ES_UN_TAR
    "El MANIFIESTO falta o no cuadra con lo que llegó en el .tar (%s)",   // COPIA_P_MANIFIESTO_MAL
    "El enlace de descarga vale más de una vez (o la descarga sigue «en marcha»): %s",   // COPIA_P_ENLACE_DOS_VECES
    "La copia «sin grabaciones» lleva grabaciones",   // COPIA_P_LLEVA_GRABACIONES
    "Copia de seguridad bien: el T-Deck pregunta, el enlace vale una vez y el .tar llega entero (%u bytes, %u archivos y el MANIFIESTO)",   // COPIA_P_BIEN
    "Copia antes de cambiar de formato (bóveda falsa de formato viejo)",   // ANTES_P_NOMBRE
    "No hay memoria para la prueba",   // ANTES_P_SIN_MEMORIA
    "No ve que la bóveda falsa es de un formato viejo",   // ANTES_P_NO_VE_EL_FORMATO_VIEJO
    "No hace la copia (o su formato.txt no dice de qué versión es)",   // ANTES_P_NO_COPIA
    "La copia no es igual a los archivos de antes",   // ANTES_P_COPIA_DISTINTA
    "«Volver a la versión anterior» no lo deja todo como estaba",   // ANTES_P_NO_RESTAURA
    "La copia no se destruye o no se borra entera",   // ANTES_P_NO_BORRA
    "Se copia igual, vuelve a como estaba y se borra (también con la destrucción de la cabecera)",   // ANTES_P_BIEN
    "Si hay una copia de antes de cambiar de formato, se borra al guardar la contraseña nueva (lleva la de antes): ya no podrás volver a la versión anterior.",   // ANTES_AVISO_RECUPERAR
    "conectado, pidiendo dirección (señal %d dBm)",   // AP_ESPERANDO_DIRECCION
    "E-WEB-35 Wi-Fi: un aparato se ha conectado, pero al T-Deck no le llega su petición de dirección",   // AP_NO_PIDE_DIRECCION
    "E-WEB-36 Wi-Fi: un aparato se ha conectado y ha pedido dirección, pero no acepta la que le da el T-Deck",   // AP_NO_LLEGA_LA_DIRECCION
    "El T-Deck da dirección a quien se conecta (DHCP)",   // AP_P_NOMBRE
    "el T-Deck no contesta a una petición de dirección falsa (%d)",   // AP_P_NO_CONTESTA
    "contesta en %u ms, en difusión y también directa al aparato",   // AP_P_BIEN
    "Respuesta DHCP directa (cabeceras y sumas)",   // WEB_P_DHCP_NOMBRE
    "la respuesta DHCP directa está mal hecha (paso %d)",   // WEB_P_DHCP_MAL
    "va al aparato que la pidió, con sus sumas bien; lo que no es una respuesta DHCP no se envía",   // WEB_P_DHCP_BIEN
    "",
};

static const char *const TEXTOS_EN[TX_N + 1] = {
    "January",   // MES_ENERO
    "February",   // MES_FEBRERO
    "March",   // MES_MARZO
    "April",   // MES_ABRIL
    "May",   // MES_MAYO
    "June",   // MES_JUNIO
    "July",   // MES_JULIO
    "August",   // MES_AGOSTO
    "September",   // MES_SEPTIEMBRE
    "October",   // MES_OCTUBRE
    "November",   // MES_NOVIEMBRE
    "December",   // MES_DICIEMBRE
    "Jan",   // MES_CORTO_ENE
    "Feb",   // MES_CORTO_FEB
    "Mar",   // MES_CORTO_MAR
    "Apr",   // MES_CORTO_ABR
    "May",   // MES_CORTO_MAY
    "Jun",   // MES_CORTO_JUN
    "Jul",   // MES_CORTO_JUL
    "Aug",   // MES_CORTO_AGO
    "Sep",   // MES_CORTO_SEP
    "Oct",   // MES_CORTO_OCT
    "Nov",   // MES_CORTO_NOV
    "Dec",   // MES_CORTO_DIC
    "Sunday",   // DIA_DOMINGO
    "Monday",   // DIA_LUNES
    "Tuesday",   // DIA_MARTES
    "Wednesday",   // DIA_MIERCOLES
    "Thursday",   // DIA_JUEVES
    "Friday",   // DIA_VIERNES
    "Saturday",   // DIA_SABADO
    "M",   // DIA_LETRA_LUNES
    "T",   // DIA_LETRA_MARTES
    "W",   // DIA_LETRA_MIERCOLES
    "T",   // DIA_LETRA_JUEVES
    "F",   // DIA_LETRA_VIERNES
    "S",   // DIA_LETRA_SABADO
    "S",   // DIA_LETRA_DOMINGO
    "E-REG-01 log: open the file",   // REGISTRO_ABRIR_EL_ARCHIVO
    "E-REG-02 log: write the file",   // REGISTRO_ESCRIBIR_EL_ARCHIVO
    "E-REG-03 log: create the folder",   // REGISTRO_CREAR_LA_CARPETA
    "E-REG-04 log: read the folder",   // REGISTRO_LEER_LA_CARPETA
    "Free internal RAM ",   // RAM_INTERNA_LIBRE
    " B (largest block ",   // B_BLOQUE_MAYOR
    "; for DMA ",   // PARA_DMA
    ") · free PSRAM ",   // PSRAM_LIBRE
    "%s(%lu earlier errors are no longer remembered: only the last 16 are kept)\n",   // ERRORES_ANTERIORES_YA_NO_SE
    "%serror %lu: %s\n",   // ERROR
    "[OK]",   // OK
    "[Enter]",   // INTRO
    "[backspace]",   // BORRAR
    "[keyboard]",   // TECLADO
    "[symbol]",   // SIMBOLO
    "Bóveda — firmware for LilyGO T-Deck Plus · %s\n",   // BOVEDA_FIRMWARE_PARA_LILYGO_T
    "log",   // REGISTRO
    "Firmware v%s (Phase %d) · fingerprint %02x%02x%02x%02x\n",   // FIRMWARE_V_HUELLA
    "On for %lu h %02lu min %02lu s",   // ENCENDIDO_HACE_H_MIN_S
    " · local time %s",   // HORA_LOCAL
    " · time: still unknown (no GPS)",   // HORA_AUN_DESCONOCIDA_SIN_GPS
    "\nThis boot: %s\n",   // ESTE_ARRANQUE
    "Memory: %s\n",   // MEMORIA
    "Internal RAM: the least that has been free since boot: %s B%s\n",   // RAM_INTERNA_LO_MINIMO_QUE_HA
    " (not counting the \"No internal RAM\" test, which fills it on purpose)",   // SIN_CONTAR_LA_PRUEBA_SIN_RAM
    "LVGL (screens): %s B in PSRAM (%lu blocks; largest %s B) · %s B in internal RAM (%lu blocks; largest %s B)\n",   // LVGL_PANTALLAS_B_EN_PSRAM
    "Technical errors logged since boot: %lu · failed memory allocations: %lu\n",   // ERRORES_TECNICOS_APUNTADOS_DESDE
    "restart after a crash",   // REINICIO_POR_UN_FALLO
    "\nTHE PREVIOUS BOOT ENDED IN A CRASH:\n%s\n",   // EL_ARRANQUE_ANTERIOR_ACABO_EN_UN
    "Diagnostics test running: %s\n",   // PRUEBA_DE_DIAGNOSTICO_EN_MARCHA
    "none",   // NINGUNA
    "Free memory at most 1 s before the crash: internal RAM %s B (largest DMA block %s B) · PSRAM %s B\n",   // MEMORIA_LIBRE_COMO_MUCHO_1_S
    "For whoever reviews the crash: pruebas/decodificar_fallo.sh %02x%02x%02x%02x",   // PARA_QUIEN_REVISE_EL_FALLO
    "serious error (no restart)",   // FALLO_GRAVE_SIN_REINICIO
    "\nWHAT HAPPENED: %s\n",   // QUE_PASO
    "  (no technical error was logged)\n",   // NO_SE_APUNTO_NINGUN_ERROR
    "the hardware AES or SHA could not work (e.g. no internal RAM for DMA)",   // EL_AES_O_EL_SHA_POR_HARDWARE_NO
    "GCM_AUTH_FAILED: the tag does not match (another key or altered data)",   // GCM_AUTH_FAILED_LA_ETIQUETA_NO
    "MD_ALLOC_FAILED: no internal RAM",   // MD_ALLOC_FAILED_SIN_RAM_INTERNA
    "CIPHER_ALLOC_FAILED: no internal RAM",   // CIPHER_ALLOC_FAILED_SIN_RAM
    "ENOENT: does not exist",   // ENOENT_NO_EXISTE
    "EIO: card read or write error",   // EIO_ERROR_DE_LECTURA_O_ESCRITURA
    "ENOMEM: out of memory",   // ENOMEM_SIN_MEMORIA
    "EACCES: access denied",   // EACCES_ACCESO_DENEGADO
    "EBUSY: busy",   // EBUSY_OCUPADO
    "EEXIST: already exists",   // EEXIST_YA_EXISTE
    "ENOTDIR: not a folder",   // ENOTDIR_NO_ES_UNA_CARPETA
    "EISDIR: is a folder",   // EISDIR_ES_UNA_CARPETA
    "EINVAL: invalid data",   // EINVAL_DATO_NO_VALIDO
    "ENFILE: too many open files",   // ENFILE_DEMASIADOS_ARCHIVOS
    "EMFILE: too many open files",   // EMFILE_DEMASIADOS_ARCHIVOS
    "ENOSPC: card full",   // ENOSPC_TARJETA_LLENA
    "EROFS: read-only card",   // EROFS_TARJETA_DE_SOLO_LECTURA
    "ENAMETOOLONG: name too long",   // ENAMETOOLONG_NOMBRE_DEMASIADO
    "ENOTEMPTY: the folder is not empty",   // ENOTEMPTY_LA_CARPETA_NO_ESTA
    "internal RAM for DMA",   // RAM_INTERNA_PARA_DMA
    "internal RAM",   // RAM_INTERNA
    "normal memory (malloc)",   // MEMORIA_NORMAL_MALLOC
    "memory",   // MEMORIA_2
    "mbedTLS code",   // CODIGO_DE_MBEDTLS
    "%s: %ld (mbedTLS code)",   // CODIGO_DE_MBEDTLS_2
    "other",   // OTRO
    "%s: could not get %ld bytes of %s (caps 0x%08lX)",   // NO_HUBO_BYTES_DE_CAPS_0X
    "%s (code %ld)",   // CODIGO
    "E-MEM-01 memory allocation",   // RESERVA_DE_MEMORIA
    "E-CIF-01 sha256 (mbedtls_md)",   // SHA256_MBEDTLS_MD
    "E-CIF-02 hmac_sha256 (mbedtls_md_hmac)",   // HMAC_SHA256_MBEDTLS_MD_HMAC
    "E-CIF-03 hmac_alg (mbedtls_md_hmac)",   // HMAC_ALG_MBEDTLS_MD_HMAC
    "E-CIF-04 pbkdf2: mbedtls_md_setup",   // PBKDF2_MBEDTLS_MD_SETUP
    "E-CIF-05 pbkdf2: mbedtls_pkcs5_pbkdf2_hmac",   // PBKDF2_MBEDTLS_PKCS5_PBKDF2_HMAC
    "E-CIF-06 hkdf: mbedtls_md_setup",   // HKDF_MBEDTLS_MD_SETUP
    "E-CIF-07 hkdf: hmac_starts",   // HKDF_HMAC_STARTS
    "E-CIF-08 hkdf: hmac_update",   // HKDF_HMAC_UPDATE
    "E-CIF-09 hkdf: hmac_finish",   // HKDF_HMAC_FINISH
    "E-CIF-10 hkdf: mbedtls_hkdf",   // HKDF_MBEDTLS_HKDF
    "E-CIF-11 gcm_cifrar: mbedtls_gcm_setkey",   // GCM_CIFRAR_MBEDTLS_GCM_SETKEY
    "E-CIF-12 gcm_cifrar: mbedtls_gcm_crypt_and_tag",   // GCM_CIFRAR_MBEDTLS_GCM_CRYPT_AND
    "E-CIF-13 gcm_descifrar: mbedtls_gcm_setkey",   // GCM_DESCIFRAR_MBEDTLS_GCM_SETKEY
    "E-CIF-14 gcm_descifrar: mbedtls_gcm_auth_decrypt",   // GCM_DESCIFRAR_MBEDTLS_GCM_AUTH
    "E-CIF-15 x25519: mbedtls_ecp_group_load",   // X25519_MBEDTLS_ECP_GROUP_LOAD
    "E-CIF-16 x25519: mbedtls_mpi (read or write)",   // X25519_MBEDTLS_MPI
    "E-CIF-17 x25519: mbedtls_ecp_mul",   // X25519_MBEDTLS_ECP_MUL
    "E-CIF-18 x25519: the shared secret is all zeros (invalid public key)",   // X25519_SECRETO_CERO
    "E-TRNG-01 trng_llenar: not started",   // TRNG_LLENAR_SIN_INICIAR
    "E-TRNG-02 trng_llenar: not used while Wi-Fi is on",   // TRNG_LLENAR_CON_EL_WI_FI
    "E-TRNG-03 trng_llenar: CTR_DRBG",   // TRNG_LLENAR_CTR_DRBG
    "E-TRNG-04 trng_llenar: output stuck (discarded)",   // TRNG_LLENAR_SALIDA_ATASCADA_SE
    "E-TRNG-05 cripto_drbg_armar: Wi-Fi was already on",   // CRIPTO_DRBG_ARMAR_EL_WI_FI_YA
    "E-TRNG-06 cripto_drbg_armar: seed",   // CRIPTO_DRBG_ARMAR_SEMILLA
    "E-SD-01 sd: open for reading",   // SD_ABRIR_PARA_LEER
    "E-SD-02 sd: read",   // SD_LEER
    "E-SD-03 sd: open for writing",   // SD_ABRIR_PARA_ESCRIBIR
    "E-SD-04 sd: write",   // SD_ESCRIBIR
    "E-SD-05 sd: flush when writing (fflush)",   // SD_VACIAR_AL_ESCRIBIR_FFLUSH
    "E-SD-06 sd: sync (fsync)",   // SD_SINCRONIZAR_FSYNC
    "E-SD-07 sd: close",   // SD_CERRAR
    "E-SD-08 sd: create folder: there is already a file with that name",   // SD_CREAR_CARPETA_YA_HAY_UN
    "E-SD-09 sd: create folder",   // SD_CREAR_CARPETA
    "E-SD-10 sd: the re-read .tmp is not the same as what was written",   // SD_EL_TMP_RELEIDO_NO_ES_IGUAL_A
    "E-SD-11 sd: could not re-read the .tmp just written",   // SD_NO_SE_PUDO_RELEER_EL_TMP
    "E-SD-12 sd: the re-read .tmp does not pass the check (does not decrypt)",   // SD_EL_TMP_RELEIDO_NO_PASA_LA
    "E-SD-13 sd: save: fine the 2nd time (the earlier failure was a one-off)",   // SD_GUARDAR_A_LA_2_VEZ_BIEN_EL
    "E-SD-14 sd: move the previous version to backup/ (rename)",   // SD_PASAR_LA_VERSION_ANTERIOR_A
    "E-SD-15 sd: remove the previous version",   // SD_QUITAR_LA_VERSION_ANTERIOR
    "E-SD-16 sd: rename the .tmp (last step)",   // SD_RENOMBRAR_EL_TMP_ULTIMO_PASO
    "E-SD-17 sd: does not pass the check (1 = the file, 2 = its .tmp, 3-5 = backups 1-3)",   // SD_NO_PASA_LA_COMPROBACION_1_EL
    "E-SD-18 sd: open for erasing",   // SD_ABRIR_PARA_BORRAR
    "E-SD-19 sd: write zeros",   // SD_ESCRIBIR_CEROS
    "E-SD-20 sd: open in chunks",   // SD_ABRIR_POR_TROZOS
    "E-SD-21 sd: write in chunks",   // SD_ESCRIBIR_POR_TROZOS
    "E-SD-22 sd: write in chunks: on reopening, the earlier data is missing",   // SD_ESCRIBIR_POR_TROZOS_AL_ABRIR
    "E-SD-23 sd: write in chunks (2nd time)",   // SD_ESCRIBIR_POR_TROZOS_2_VEZ
    "E-SD-24 sd: write in chunks: fine the 2nd time (the earlier failure was a one-off)",   // SD_ESCRIBIR_POR_TROZOS_A_LA_2
    "E-SD-25 sd: sync in chunks",   // SD_SINCRONIZAR_POR_TROZOS
    "E-SD-26 sd: sync in chunks (2nd time)",   // SD_SINCRONIZAR_POR_TROZOS_2_VEZ
    "E-SD-27 sd: sync in chunks: fine the 2nd time (the earlier failure was a one-off)",   // SD_SINCRONIZAR_POR_TROZOS_A_LA_2
    "E-SD-28 sd: seek to a position",   // SD_IR_A_UNA_POSICION
    "E-SD-29 sd: seek to a position for reading",   // SD_IR_A_UNA_POSICION_PARA_LEER
    "E-SD-30 sd: read in chunks",   // SD_LEER_POR_TROZOS
    "E-SD-31 sd: truncate",   // SD_RECORTAR
    "E-SD-32 sd: close in chunks",   // SD_CERRAR_POR_TROZOS
    "E-SD-33 sd: move a file",   // SD_MOVER_UN_ARCHIVO
    "The program crashed (and was restarted)",   // EL_PROGRAMA_FALLO_Y_SE_VOLVIO_A
    "Restarted by a computer over USB (through the chip's factory USB)",   // LO_REINICIO_UN_ORDENADOR_POR_USB
    "Normal power-on",   // ENCENDIDO_NORMAL
    "Started from Launcher (normal)",   // ARRANQUE_DESDE_LAUNCHER_NORMAL
    "The program crashed and restarted",   // EL_PROGRAMA_FALLO_Y_SE_REINICIO
    "Hang: the interrupt watchdog restarted it",   // BLOQUEO_EL_VIGILANTE_DE
    "Hang: a task stopped responding",   // BLOQUEO_UNA_TAREA_DEJO_DE
    "Hang: a watchdog restarted the chip",   // BLOQUEO_UN_VIGILANTE_REINICIO_EL
    "Voltage drop (low battery?)",   // CAIDA_DE_TENSION_BATERIA_BAJA
    "Restart by the reset pin",   // REINICIO_POR_EL_PIN_DE_RESET
    "Wake-up from low-power mode",   // SALIDA_DEL_MODO_DE_BAJO_CONSUMO
    "Restart by SDIO",   // REINICIO_POR_SDIO
    "Unknown reason",   // MOTIVO_DESCONOCIDO
    "debug breakpoint",   // PUNTO_DE_DEPURACION
    "hang with interrupts stopped",   // BLOQUEO_CON_INTERRUPCIONES
    "a task stopped responding",   // UNA_TAREA_DEJO_DE_RESPONDER
    "internal error (abort)",   // ERROR_INTERNO_ABORT
    "invalid memory access",   // ACCESO_A_MEMORIA_NO_VALIDO
    "unknown",   // DESCONOCIDO
    "Could not scan for networks. (E-RED-05)",   // NO_SE_PUDO_BUSCAR_REDES
    "No saved network is nearby.",   // NINGUNA_RED_GUARDADA_ESTA_CERCA
    "There are no saved networks (Settings → Wi-Fi).",   // NO_HAY_REDES_GUARDADAS
    "The network does not accept the connection (wrong password?). (E-RED-06)",   // LA_RED_NO_ACEPTA_LA_CONEXION
    "The network does not respond (wrong password or weak signal?). (E-RED-07)",   // LA_RED_NO_RESPONDE_CONTRASENA
    "Impossible coordinates for the weather. (E-RED-08)",   // COORDENADAS_IMPOSIBLES_PARA_EL
    "E-RED-01 weather: response (PSRAM)",   // TIEMPO_RESPUESTA_PSRAM
    "Not enough memory for the weather response. (E-RED-09)",   // SIN_MEMORIA_PARA_LA_RESPUESTA
    "E-RED-02 weather: connect to Open-Meteo over HTTPS",   // TIEMPO_CONECTAR_POR_HTTPS_CON
    "Could not open the secure connection to Open-Meteo. (E-RED-10)",   // NO_SE_PUDO_ABRIR_LA_CONEXION
    "Open-Meteo sent a reply that could not be understood. (E-RED-11)",   // OPEN_METEO_RESPONDIO_ALGO_QUE_NO
    "Open-Meteo did not give the weather (server error). (E-RED-12)",   // OPEN_METEO_NO_DIO_EL_TIEMPO
    "The weather response arrived cut off. (E-RED-13)",   // LA_RESPUESTA_DEL_TIEMPO_LLEGO
    "Could not turn on Wi-Fi. (E-RED-14)",   // NO_SE_PUDO_ENCENDER_EL_WI_FI
    "Cancelled.",   // CANCELADO
    "E-RED-03 Wi-Fi: request and result (PSRAM)",   // WI_FI_PETICION_Y_RESULTADO_PSRAM
    "E-RED-04 Wi-Fi: its task's stack (internal RAM)",   // WI_FI_PILA_DE_SU_TAREA_RAM
    "no internal RAM for the audio task",   // NO_HAY_RAM_INTERNA_PARA_LA_TAREA
    "no PSRAM for the audio",   // NO_HAY_PSRAM_PARA_EL_AUDIO
    "no PSRAM for the microphone",   // NO_HAY_PSRAM_PARA_EL_MICROFONO
    "the microphone (ES7210) does not accept the configuration",   // EL_MICROFONO_ES7210_NO_ACEPTA_LA
    "could not set up the microphone's I2S (E-AUD-01)",   // NO_SE_PUDO_PREPARAR_EL_I2S_DEL
    "could not set the microphone pins (E-AUD-02)",   // NO_SE_PUDIERON_PONER_LOS_PINES
    "audio is already running",   // EL_AUDIO_YA_ESTA_EN_MARCHA
    "the microphone (ES7210) does not respond (E-AUD-03)",   // EL_MICROFONO_ES7210_NO_RESPONDE
    "could not set up the speaker (E-AUD-04)",   // NO_SE_PUDO_PREPARAR_EL_ALTAVOZ
    "could not set the speaker pins (E-AUD-05)",   // NO_SE_PUDIERON_PONER_LOS_PINES_2
    "Sym",   // SYM
    "Alt",   // ALT
    "Microphone",   // MICROFONO
    "Left Shift",   // MAYUS_IZQ
    "Right Shift",   // MAYUS_DER
    "Enter",   // INTRO_2
    "Backspace",   // RETROCESO
    "Space",   // ESPACIO
    "Recording %s %u:%02u",   // GRABACION
    "Recording %u",   // GRABACION_2
    "Low",   // BAJA
    "Medium",   // MEDIA
    "High",   // ALTA
    "all 4",   // LOS_4
    "(untitled)",   // SIN_TITULO
    "N",   // RUMBO_N
    "NE",   // RUMBO_NE
    "E",   // RUMBO_E
    "SE",   // RUMBO_SE
    "S",   // RUMBO_S
    "SW",   // RUMBO_SO
    "W",   // RUMBO_O
    "NW",   // RUMBO_NO
    "a number is missing",   // FALTA_UN_NUMERO
    "the tangent of 90° does not exist",   // LA_TANGENTE_DE_90_NO_EXISTE
    "square root of a negative number",   // RAIZ_DE_UN_NUMERO_NEGATIVO
    "arcsine and arccosine only go from -1 to 1",   // EL_ARCOSENO_Y_EL_ARCOCOSENO_VAN
    "the logarithm only exists for numbers greater than 0",   // EL_LOGARITMO_SOLO_EXISTE_PARA
    "unknown function",   // FUNCION_DESCONOCIDA
    "too many parentheses",   // DEMASIADOS_PARENTESIS
    "a parenthesis is not closed",   // FALTA_CERRAR_UN_PARENTESIS
    "unknown name",   // NOMBRE_DESCONOCIDO
    "a function must be followed by a parenthesis: sin(30)",   // TRAS_UNA_FUNCION_VA_UN
    "the expression is incomplete",   // LA_EXPRESION_ESTA_INCOMPLETA
    "there is a sign that cannot be understood",   // HAY_UN_SIGNO_QUE_NO_SE_ENTIENDE
    "factorial is only for whole numbers from 0 to 170",   // EL_FACTORIAL_ES_PARA_ENTEROS_DE
    "division by zero",   // DIVISION_POR_CERO
    "power of a negative number with a non-whole exponent",   // POTENCIA_DE_UN_NEGATIVO_CON
    "type a calculation",   // ESCRIBE_UNA_OPERACION
    "there is one parenthesis too many",   // SOBRA_UN_PARENTESIS
    "a sign is missing between two numbers or parts",   // FALTA_UN_SIGNO_ENTRE_DOS_NUMEROS
    "the result is too large",   // EL_RESULTADO_ES_DEMASIADO_GRANDE
    "New Year's Day",   // ANO_NUEVO
    "Epiphany",   // EPIFANIA_DEL_SENOR
    "Labor Day",   // FIESTA_DEL_TRABAJO
    "Assumption of Mary",   // ASUNCION_DE_LA_VIRGEN
    "National Day of Spain",   // FIESTA_NACIONAL_DE_ESPANA
    "All Saints' Day",   // TODOS_LOS_SANTOS
    "Constitution Day",   // DIA_DE_LA_CONSTITUCION
    "Immaculate Conception",   // INMACULADA_CONCEPCION
    "Christmas Day",   // NAVIDAD
    "Good Friday",   // VIERNES_SANTO
    "weak",   // DEBIL
    "fair",   // ACEPTABLE
    "strong",   // FUERTE
    "very strong",   // MUY_FUERTE
    "Type the symbols you want in \"My own\" (e.g. -_.!). Letters, numbers and spaces don't count.",   // ESCRIBE_EN_LOS_MIOS_LOS_SIMBOLOS
    "Clear",   // DESPEJADO
    "Mainly clear",   // CASI_DESPEJADO
    "Partly cloudy",   // ALGUNAS_NUBES
    "Overcast",   // NUBLADO
    "Fog",   // NIEBLA
    "Drizzle",   // LLOVIZNA
    "Rain",   // LLUVIA
    "Snow",   // NIEVE
    "Showers",   // CHUBASCOS
    "Snow showers",   // CHUBASCOS_DE_NIEVE
    "Thunderstorm",   // TORMENTA
    "Changeable weather",   // TIEMPO_VARIABLE
    "OK",   // BIEN
    "reply cut short",   // RESPUESTA_CORTADA
    "reply cut short (E-RED-18)",   // RESPUESTA_CORTADA_NTP
    "not a server reply (E-RED-19)",   // NO_ES_UNA_RESPUESTA_DE_SERVIDOR
    "does not answer our request (discarded) (E-RED-20)",   // NO_RESPONDE_A_NUESTRA_PREGUNTA
    "the server asks not to be queried (E-RED-21)",   // EL_SERVIDOR_PIDE_QUE_NO_LE
    "the server does not know the time (E-RED-22)",   // EL_SERVIDOR_NO_SABE_LA_HORA
    "gives an impossible date (E-RED-23)",   // DA_UNA_FECHA_IMPOSIBLE
    "no answer (E-RED-24)",   // NO_CONTESTA
    "server not found (DNS) (E-RED-25)",   // NO_SE_ENCUENTRA_EL_SERVIDOR_DNS
    "The network name is missing.",   // FALTA_EL_NOMBRE_DE_LA_RED
    "The network name is too long (32 letters without accents at most).",   // EL_NOMBRE_DE_LA_RED_ES_DEMASIADO
    "The Wi-Fi password has at least 8 characters (or leave it empty if the network is open).",   // LA_CONTRASENA_DEL_WI_FI_TIENE_AL
    "The Wi-Fi password has 63 characters at most.",   // LA_CONTRASENA_DEL_WI_FI_TIENE
    "The Wi-Fi password cannot contain ñ or accents.",   // LA_CONTRASENA_DEL_WI_FI_NO_PUEDE
    "excellent",   // EXCELENTE
    "good",   // BUENA
    "fair",   // REGULAR
    "the GPS",   // EL_GPS
    "manual entry",   // A_MANO
    "nobody yet",   // NADIE_TODAVIA
    "Spain (except the Canary Islands)",   // PENINSULA_BALEARES_CEUTA_Y
    "Canary Islands (and Portugal, UK)",   // CANARIAS_Y_PORTUGAL_REINO_UNIDO
    "Eastern Europe (Greece, Finland)",   // EUROPA_DEL_ESTE_GRECIA_FINLANDIA
    "UTC (no clock changes)",   // UTC_SIN_CAMBIO_DE_HORA
    "Mexico (central)",   // MEXICO_CENTRO
    "Colombia, Peru and Ecuador",   // COLOMBIA_PERU_Y_ECUADOR
    "Venezuela and Bolivia",   // VENEZUELA_Y_BOLIVIA
    "Argentina and Uruguay",   // ARGENTINA_Y_URUGUAY
    "New York (US, east)",   // NUEVA_YORK_EE_UU_ESTE
    "Los Angeles (US, west)",   // LOS_ANGELES_EE_UU_OESTE
    "E-WEB-01 Transfer: create the certificate",   // TRANSFERIR_CREAR_EL_CERTIFICADO
    "E-WEB-02 Transfer: read the certificate",   // TRANSFERIR_LEER_EL_CERTIFICADO
    "{\"error\":\"Transfer is shutting down.\"}",   // ERROR_TRANSFERIR_SE_ESTA
    "{\"error\":\"It is too big.\"}",   // ERROR_ES_DEMASIADO_GRANDE
    "{\"error\":\"The T-Deck is busy: try again.\"}",   // ERROR_EL_T_DECK_ESTA_OCUPADO
    "E-WEB-03 Transfer: request body",   // TRANSFERIR_CUERPO_DE_LA_PETICION
    "{\"error\":\"The T-Deck is out of memory. (E-WEB-08)\"}",   // ERROR_NO_HAY_MEMORIA_EN_EL_T
    "{\"error\":\"The T-Deck does not respond. (E-WEB-09)\"}",   // ERROR_EL_T_DECK_NO_CONTESTA
    "{\"error\":\"Address too long.\"}",   // ERROR_DIRECCION_DEMASIADO_LARGA
    "{\"error\":\"It does not exist.\"}",   // ERROR_NO_EXISTE
    "Could not prepare the random generator. (E-TRNG-13)",   // NO_SE_PUDO_PREPARAR_EL_GENERADOR
    "Could not create the Wi-Fi network. (E-WEB-10)",   // NO_SE_PUDO_CREAR_LA_RED_WI_FI
    "Could not start the HTTPS server. (E-WEB-11)",   // NO_SE_PUDO_ENCENDER_EL_SERVIDOR
    "Could not start the web server. (E-WEB-12)",   // NO_SE_PUDO_ENCENDER_EL_SERVIDOR_2
    "E-WEB-04 Transfer: settings (PSRAM)",   // TRANSFERIR_CONFIGURACION_PSRAM
    "E-WEB-05 Transfer: stack of its task (internal RAM)",   // TRANSFERIR_PILA_DE_SU_TAREA_RAM
    "That note no longer exists.",   // ESA_NOTA_YA_NO_EXISTE
    "The data arrived damaged: try again. (E-WEB-13)",   // LOS_DATOS_LLEGARON_MAL_VUELVE_A
    "Not enough memory to save. (E-BD-01)",   // NO_HAY_MEMORIA_PARA_GUARDAR
    "The note is empty: write something (or delete it).",   // LA_NOTA_ESTA_VACIA_ESCRIBE_ALGO
    "The title is too long (80 letters at most).",   // EL_TITULO_ES_DEMASIADO_LARGO_80
    "The text is too long (4000 letters at most).",   // EL_TEXTO_ES_DEMASIADO_LARGO_4000
    "There is no room for more notes.",   // NO_CABEN_MAS_NOTAS
    "That password no longer exists.",   // ESA_CONTRASENA_YA_NO_EXISTE
    "Type the website (or a name, e.g. \"Bank\").",   // ESCRIBE_LA_WEB_O_UN_NOMBRE_P_EJ
    "Type the username or the password.",   // ESCRIBE_EL_USUARIO_O_LA
    "The website is too long (200 letters at most).",   // LA_WEB_ES_DEMASIADO_LARGA_200
    "The name is too long (60 letters at most).",   // EL_NOMBRE_ES_DEMASIADO_LARGO_60
    "The username is too long (120 letters at most).",   // EL_USUARIO_ES_DEMASIADO_LARGO
    "The password is too long (120 letters at most).",   // LA_CONTRASENA_ES_DEMASIADO_LARGA
    "The note is too long (500 letters at most).",   // LA_NOTA_ES_DEMASIADO_LARGA_500
    "There is already a password for that username on that website: look for it in \"Mine\" or in \"Google\".",   // YA_HAY_UNA_CONTRASENA_DE_ESE
    "There is no room for more passwords.",   // NO_CABEN_MAS_CONTRASENAS
    "Could not generate: the random generator does not respond. Try again. (E-TRNG-08)",   // NO_SE_PUDO_GENERAR_EL_GENERADOR
    "That file no longer exists.",   // ESE_ARCHIVO_YA_NO_EXISTE
    "The file is empty.",   // EL_ARCHIVO_ESTA_VACIO
    "The file is too big (512 KB at most).",   // EL_ARCHIVO_ES_DEMASIADO_GRANDE
    "Not enough memory to import it: nothing has been changed. (E-WEB-14)",   // NO_HAY_MEMORIA_PARA_IMPORTARLO
    "The file is cut off (unclosed quotes): nothing has been imported.",   // EL_ARCHIVO_ESTA_CORTADO_UNAS
    "It does not look like the Google passwords file: the first line name,url,username,password is missing.",   // NO_PARECE_EL_ARCHIVO_DE
    "It does not exist.",   // NO_EXISTE
    "The file name is missing.",   // FALTA_EL_NOMBRE_DEL_ARCHIVO
    "The file name is not valid (80 letters at most).",   // EL_NOMBRE_DEL_ARCHIVO_NO_VALE_80
    "The file name is not valid (80 letters at most, without / or \\).",   // EL_NOMBRE_DEL_ARCHIVO_NO_VALE_80_2
    "Only text files can be uploaded: .txt, .md or .csv.",   // SOLO_SE_PUEDEN_SUBIR_ARCHIVOS_DE
    "The file is over 64 KB.",   // EL_ARCHIVO_PASA_DE_64_KB
    "It is not a UTF-8 text file (save it as UTF-8 and upload it again).",   // NO_ES_UN_ARCHIVO_DE_TEXTO_EN_UTF
    "%s (failed attempts: %u of %u).",   // FALLOS_DE
    "The QR code is not valid (already used or from an earlier session): scan the new one or type the web password",   // EL_CODIGO_QR_NO_VALE_YA_SE_USO_O
    "Wrong web password",   // CONTRASENA_WEB_INCORRECTA
    "Wait %u s before trying again.",   // ESPERA_S_PARA_VOLVER_A
    "Wait %u min before trying again.",   // ESPERA_MIN_PARA_VOLVER_A
    "Bóveda test: ñ Ñ á é í ó ú ü ç ¿? ¡! @ # € | \\ [ ] { } < > º ª · 0123456789",   // TEXTO_PRUEBA_USB_ES
    "Boveda test: abc ABC 0123456789 !@#$%^&*()-_=+[]{};:'\",.<>/?\\|`~",   // TEXTO_PRUEBA_USB_US
    "LVGL: %s B in PSRAM (%u blocks) · %s B in internal RAM (%u blocks)",   // LVGL_B_EN_PSRAM_BLOQUES_B_EN_RAM
    "free %s B · DMA block %s B · lowest since boot %s B%s",   // LIBRE_B_BLOQUE_PARA_DMA_B_LO
    " (not counting the test that fills it)",   // SIN_CONTAR_LA_PRUEBA_QUE_LA
    " (48 KB, 16 KB and 16 KB are needed)",   // HACEN_FALTA_48_KB_16_KB_Y_16_KB
    "could not fill the internal RAM (a block of %u B was left): run it again",   // NO_SE_PUDO_LLENAR_LA_RAM_INTERNA
    "AES encrypted without internal RAM for DMA!: the cause of the v0.4.2 crash would be something else",   // EL_AES_CIFRO_SIN_RAM_INTERNA
    "AES failed, but without logging any failed memory allocation",   // EL_AES_FALLO_PERO_SIN_APUNTAR
    "after releasing the internal RAM, AES did not work again",   // AL_SOLTAR_LA_RAM_INTERNA_EL_AES
    "not all the internal RAM was returned (%u B missing)",   // NO_SE_DEVOLVIO_TODA_LA_RAM
    "without internal RAM: fails and reports it (%ld B of DMA with no room; mbedTLS -0x%04lX); after releasing it: OK",   // SIN_RAM_INTERNA_FALLA_Y_AVISA_B
    "without internal RAM: fails and reports it (%ld B of DMA with no room); after releasing it: OK",   // SIN_RAM_INTERNA_FALLA_Y_AVISA_B_2
    "The screen (LVGL) uses PSRAM, not internal RAM",   // LA_PANTALLA_LVGL_USA_LA_PSRAM_NO
    "Internal RAM is left free for encryption",   // QUEDA_RAM_INTERNA_LIBRE_PARA_EL
    "Without internal RAM, AES fails and reports it; with RAM, it works again",   // SIN_RAM_INTERNA_EL_AES_FALLA_Y
    "the background task is still busy after 10 s",   // LA_TAREA_DE_FONDO_SIGUE_OCUPADA
    "no microSD: it is needed for this test",   // NO_HAY_MICROSD_HACE_FALTA_PARA
    "the screen is in SPI mode %u (mode 3 was expected, clock idle high)",   // LA_PANTALLA_VA_EN_MODO_SPI_SE
    "no memory to read a sector (512 B in PSRAM)",   // SIN_MEMORIA_PARA_LEER_UN_SECTOR
    "could not read the microSD (sector 0)",   // NO_SE_PUDO_LEER_LA_MICROSD
    "after reading the microSD the clock is high (low was expected: mode 0)",   // TRAS_LEER_LA_MICROSD_EL_RELOJ
    "the clock already goes high without preparing the bus: the cause is not what we thought (report it by opening an issue on GitHub and attach this file)",   // EL_RELOJ_YA_SUBE_SIN_PREPARAR_EL
    "with the bus prepared the clock is still low: the screen would lose the first transfer",   // CON_EL_BUS_PREPARADO_EL_RELOJ
    "After the microSD, clock low; unprepared it would stay low when selecting the screen (the cause); prepared, high",   // TRAS_LA_MICROSD_RELOJ_EN_BAJO
    "nothing was drawn after using the microSD",   // NO_SE_DIBUJO_NADA_TRAS_USAR_LA
    "after the microSD the bus was prepared %lu times (it should be 1)",   // TRAS_LA_MICROSD_EL_BUS_SE
    "the bus was prepared late: after %lu transfers to the screen",   // EL_BUS_SE_PREPARO_TARDE_TRAS
    "the second time nothing was drawn",   // LA_SEGUNDA_VEZ_NO_SE_DIBUJO_NADA
    "without using the microSD the bus was prepared again (not needed)",   // SIN_USAR_LA_MICROSD_SE_VOLVIO_A
    "After the microSD, bus prepared before the first of %lu transfers; with no microSD in between, %lu transfers without preparing",   // TRAS_LA_MICROSD_BUS_PREPARADO
    "Bus: the clock is ready for the screen after the microSD",   // BUS_EL_RELOJ_QUEDA_LISTO_PARA_LA
    "Bus: the first drawing after the microSD prepares it first",   // BUS_EL_PRIMER_DIBUJO_TRAS_LA
    "size 12 font",   // LETRA_DE_12
    "size 14 font",   // LETRA_DE_14
    "size 18 font",   // LETRA_DE_18
    "size 22 font",   // LETRA_DE_22
    "size 26 icons",   // ICONOS_DE_26
    "size 40 icons",   // ICONOS_DE_40
    "size 56 clock",   // RELOJ_DE_56
    "an LVGL font (ASCII only)",   // UNA_FUENTE_DE_LVGL_SOLO_ASCII
    "the icon U+%04X",   // EL_ICONO_U
    "%s %s is not in the %s: a rectangle would appear",   // NO_ESTA_EN_LA_SALDRIA_UN
    "the test cannot see a missing letter (the Greek alpha shows up as if it were there)",   // LA_PRUEBA_NO_SABE_VER_UNA_LETRA
    "the test does not even see the \"A\"",   // LA_PRUEBA_NO_VE_NI_LA_A
    "the letter",   // LA_LETRA
    "the symbol",   // EL_SIMBOLO
    "ASCII and %u symbols of the texts (− × ÷ √ π ² ° € ñ…) in the 4 fonts (12, 14, 18 and 22)",   // ASCII_Y_SIMBOLOS_DE_LOS_TEXTOS_N
    "what the keyboard types,",   // LO_QUE_ESCRIBE_EL_TECLADO
    "the keyboard only composes %u letters (they should be ñ, accents, ü, ¿ and ¡)",   // EL_TECLADO_SOLO_COMPONE_LETRAS
    "%u composed letters (ñ Ñ á é í ó ú ü ¿ ¡…) and all of ASCII, in the 4 fonts",   // LETRAS_COMPUESTAS_N_N_A_E_I_O_U
    "%s in \"%s\" (%s)",   // EN
    "a letter that is not from the program's texts (from your data? which one is not logged) in \"%s\"",   // UNA_LETRA_QUE_NO_ES_DE_LOS
    "top layer (notices, on-screen keyboard, Shift…)",   // CAPA_DE_ENCIMA_AVISOS_TECLADO_EN
    "only %u screens are created (some are missing)",   // SOLO_HAY_PANTALLAS_CREADAS
    "%lu letters without a glyph; the first one: %s",   // LETRAS_SIN_DIBUJO_LA_PRIMERA
    "%u screens: %lu objects and %lu letters, all with their glyph",   // PANTALLAS_OBJETOS_Y_LETRAS_TODAS
    "Letters: the program's texts",   // LETRAS_LOS_TEXTOS_DEL_PROGRAMA
    "Letters: what the keyboard types",   // LETRAS_LO_QUE_ESCRIBE_EL_TECLADO
    "Letters: every screen, one by one",   // LETRAS_TODAS_LAS_PANTALLAS_UNA_A
    "the Wi-Fi has been busy for more than 1 min",   // EL_WI_FI_LLEVA_MAS_DE_1_MIN
    "it stays on without being used (mode %d, radio %d, notice %d)",   // SIN_USARLO_SIGUE_ENCENDIDO_MODO
    "radio off",   // RADIO_APAGADA
    "the Wi-Fi is busy: repeat the test in a few seconds",   // EL_WI_FI_ESTA_TRABAJANDO_REPITE
    "with the Wi-Fi on, the screen got random numbers (it must not)",   // CON_EL_WI_FI_ENCENDIDO_LA
    "with the Wi-Fi off, the generator does not work again",   // CON_EL_WI_FI_APAGADO_EL
    "it refuses with the Wi-Fi on and works again when it is turned off (the error notice is on purpose)",   // SE_NIEGA_CON_EL_WI_FI_Y_VUELVE
    "the root certificates cannot be read (mbedTLS -0x%04X)",   // NO_SE_LEEN_LOS_CERTIFICADOS_RAIZ
    "the test chain cannot be read (mbedTLS -0x%04X)",   // NO_SE_LEE_LA_CADENA_DE_PRUEBA
    "the good chain is not validated (mbedTLS -0x%04X, reasons 0x%lX)",   // LA_CADENA_BUENA_NO_SE_VALIDA
    "with another name it does not fail as it should (mbedTLS -0x%04X, reasons 0x%lX)",   // CON_OTRO_NOMBRE_NO_FALLA_COMO
    "without the intermediates it does not fail as it should (mbedTLS -0x%04X, reasons 0x%lX)",   // SIN_LOS_INTERMEDIOS_NO_FALLA
    "out of memory (%u B, PSRAM)",   // SIN_MEMORIA_B_PSRAM
    "with the signature changed it does not fail as it should (mbedTLS -0x%04X, reasons 0x%lX)",   // CON_LA_FIRMA_CAMBIADA_NO_FALLA
    "4 of 4: good, another name, no intermediates and changed signature",   // N_4_DE_4_BUENA_OTRO_NOMBRE_SIN
    "the security settings are not saved",   // NO_SE_GUARDA_LA_CONFIGURACION_DE
    "the security settings are not read back the same from the NVS",   // LA_CONFIGURACION_DE_SEGURIDAD_NO
    "the security settings are not applied",   // LA_CONFIGURACION_DE_SEGURIDAD_NO_2
    "it accepts a limit of 0 failed attempts",   // ACEPTA_UN_LIMITE_DE_0_FALLOS
    "the security settings are not restored",   // NO_SE_DEJA_COMO_ESTABA_LA
    "the time zone or the time source are not saved",   // NO_SE_GUARDAN_LA_ZONA_O_EL
    "the time zone or the source are not read back the same from the NVS",   // LA_ZONA_O_EL_ORIGEN_NO_SE_LEEN
    "it accepts a time source that does not exist",   // ACEPTA_UN_ORIGEN_DE_LA_HORA_QUE
    "the time zone or the time source are not restored",   // NO_SE_DEJAN_COMO_ESTABAN_LA_ZONA
    "security, time zone and source: save, read, reject the impossible and restore",   // SEGURIDAD_ZONA_Y_ORIGEN_GUARDAR
    "out of memory (PSRAM)",   // SIN_MEMORIA_PSRAM
    "the NVS status cannot be read",   // NO_SE_LEE_EL_ESTADO_DE_LA_NVS
    "could not start (memory or task)",   // NO_SE_PUDO_EMPEZAR_MEMORIA_O
    "the random generator did not wait for the Wi-Fi to turn off",   // EL_GENERADOR_ALEATORIO_NO_ESPERO
    "it does not finish (more than 1 min)",   // NO_TERMINA_MAS_DE_1_MIN
    "it did not turn on",   // NO_SE_ENCENDIO
    "it is still on after finishing",   // AL_TERMINAR_SIGUE_ENCENDIDO
    "the Wi-Fi did not tell the random generator that it was turning on",   // EL_WI_FI_NO_AVISO_AL_GENERADOR
    "the NVS changed (%u keys before, %u after, not counting the radio calibration)",   // LA_NVS_CAMBIO_ENTRADAS_USADAS
    "the internal RAM does not come back: %ld B less after the 2nd time",   // LA_RAM_INTERNA_NO_VUELVE_B_MENOS
    "%u networks nearby; on for %s; the generator waited %s; internal RAM %lu KB (min. %lu KB with the Wi-Fi); NVS unchanged",   // REDES_CERCA_ENCENDIDO_EL
    "the vault is not ready: the Internet part is skipped",   // LA_BOVEDA_NO_ESTA_LISTA_LA_PARTE
    "you have no saved Wi-Fi networks: the Internet part is skipped",   // NO_TIENES_REDES_WI_FI_GUARDADAS
    "with your saved networks (not shown)",   // CON_TUS_REDES_GUARDADAS_NO_SE
    "you have no saved networks",   // NO_TIENES_REDES_GUARDADAS
    "no saved networks: not tested with the Internet (add your home one in Settings → Wi-Fi)",   // SIN_REDES_GUARDADAS_NO_SE_PRUEBA
    "could not start (Wi-Fi busy, NVS or memory)",   // NO_SE_PUDO_EMPEZAR_WI_FI_OCUPADO
    "it does not finish (more than 90 s)",   // NO_TERMINA_MAS_DE_90_S
    "the NVS changed when connecting (%u keys before, %u after, not counting the radio calibration)",   // LA_NVS_CAMBIO_AL_CONECTARSE
    "none of your saved networks is nearby: skipped (repeat it at home)",   // NINGUNA_DE_TUS_REDES_GUARDADAS
    "could not connect to a saved network: %s",   // NO_SE_PUDO_CONECTAR_A_UNA_RED
    "connected, but no Internet time: %s",   // CONECTADO_PERO_SIN_HORA_POR
    "connected, but no weather: %s (HTTP %d, mbedTLS -0x%04X)",   // CONECTADO_PERO_SIN_TIEMPO_HTTP
    "odd reply",   // RESPUESTA_RARA
    "the clock (set by %s) and the Internet time differ by %ld s",   // EL_RELOJ_PUESTO_POR_Y_LA_HORA_DE
    "the clock differs by %s",   // EL_RELOJ_DIFIERE
    "signal %s; NTP from %s (%s); weather %s °C, code %d; internal RAM min. %lu KB",   // SENAL_NTP_DE_TIEMPO_C_CODIGO_RAM
    "the Wi-Fi was still busy: it was asked to stop",   // EL_WI_FI_SEGUIA_TRABAJANDO_SE_LE
    "the Wi-Fi is still on",   // EL_WI_FI_SIGUE_ENCENDIDO
    "nothing from the test in memory and the Wi-Fi off",   // NADA_DE_LA_PRUEBA_EN_LA_MEMORIA
    "The Wi-Fi is off when not in use",   // EL_WI_FI_ESTA_APAGADO_SI_NO_SE
    "With the Wi-Fi on, the screen does not use the random generator",   // CON_EL_WI_FI_ENCENDIDO_LA_2
    "HTTPS without a network: the Open-Meteo certificate is checked correctly",   // HTTPS_SIN_RED_EL_CERTIFICADO_DE
    "Security and time settings: saved in the NVS and restored",   // AJUSTES_DE_SEGURIDAD_Y_DE_LA
    "Scan for networks twice: it turns itself off, the RAM comes back, the NVS does not change and the generator waits",   // BUSCAR_REDES_2_VECES_SE_APAGA
    "Prepare the Internet test (your saved networks, without showing them)",   // PREPARAR_LA_PRUEBA_CON_INTERNET
    "With a saved network nearby: real Internet time and weather (fake coordinates)",   // CON_UNA_RED_GUARDADA_CERCA_HORA
    "Cleanup: nothing from the test in memory and the Wi-Fi off",   // LIMPIEZA_NADA_DE_LA_PRUEBA_EN_LA
    "clock without reliable time: not compared",   // RELOJ_SIN_HORA_FIABLE_NO_SE
    "%d of 5 tamperings rejected",   // DE_5_ALTERACIONES_RECHAZADAS
    "the TRNG does not respond",   // EL_TRNG_NO_RESPONDE
    "%s ones out of 20,000",   // UNOS_DE_20_000
    "%d of 12 intervals",   // DE_12_INTERVALOS
    "the longest: %lu bits",   // LA_MAS_LARGA_BITS
    "SHA-256 \"abc\" (FIPS 180-2)",   // SHA_256_ABC_FIPS_180_2
    "SHA-256 of 448 bits (FIPS 180-2)",   // SHA_256_DE_448_BITS_FIPS_180_2
    "HMAC-SHA256 (RFC 4231, case 1)",   // HMAC_SHA256_RFC_4231_CASO_1
    "HMAC-SHA256 (RFC 4231, case 2)",   // HMAC_SHA256_RFC_4231_CASO_2
    "AES-256-GCM NIST CAVP: no data",   // AES_256_GCM_NIST_CAVP_SIN_DATOS
    "AES-256-GCM NIST CAVP: 16 bytes",   // AES_256_GCM_NIST_CAVP_16_BYTES
    "AES-256-GCM NIST CAVP: AAD only",   // AES_256_GCM_NIST_CAVP_SOLO_AAD
    "AES-256-GCM NIST CAVP: 16 bytes + AAD",   // AES_256_GCM_NIST_CAVP_16_BYTES_2
    "AES-256-GCM NIST (GCM, case 13)",   // AES_256_GCM_NIST_GCM_CASO_13
    "AES-256-GCM NIST (GCM, case 14)",   // AES_256_GCM_NIST_GCM_CASO_14
    "AES-256-GCM NIST (GCM, case 15)",   // AES_256_GCM_NIST_GCM_CASO_15
    "AES-256-GCM NIST (GCM, case 16, AAD)",   // AES_256_GCM_NIST_GCM_CASO_16_AAD
    "AES-256-GCM rejects tampered data",   // AES_256_GCM_RECHAZA_DATOS
    "AES-256-GCM with 200 KB in PSRAM",   // AES_256_GCM_CON_200_KB_EN_LA
    "PBKDF2-SHA256 (RFC 7914 §11, c = 1)",   // PBKDF2_SHA256_RFC_7914_11_C_1
    "PBKDF2-SHA256 (RFC 7914 §11, c = 80,000)",   // PBKDF2_SHA256_RFC_7914_11_C_80
    "HKDF-SHA256 (RFC 5869, case 1)",   // HKDF_SHA256_RFC_5869_CASO_1
    "HKDF-SHA256 (RFC 5869, case 2)",   // HKDF_SHA256_RFC_5869_CASO_2
    "HKDF-SHA256 (RFC 5869, case 3)",   // HKDF_SHA256_RFC_5869_CASO_3
    "X25519 (RFC 7748 §5.2, case 1)",   // X25519_RFC_7748_5_2_CASO_1
    "X25519 (RFC 7748 §5.2, case 2)",   // X25519_RFC_7748_5_2_CASO_2
    "X25519 (RFC 7748 §6.1: two keys and their secret)",   // X25519_RFC_7748_6_1_ALICIA_Y_BEATRIZ
    "X25519 (RFC 7748 §5.2, 1 iteration)",   // X25519_RFC_7748_5_2_UNA_VUELTA
    "X25519: rejects a small-order public key",   // X25519_RECHAZA_PUNTO_DE_ORDEN_PEQUENO
    "Recovery code (base32)",   // CODIGO_DE_RECUPERACION_BASE32
    "TRNG: monobit (FIPS 140-2)",   // TRNG_MONOBIT_FIPS_140_2
    "TRNG: poker (FIPS 140-2)",   // TRNG_POKER_FIPS_140_2
    "TRNG: runs (FIPS 140-2)",   // TRNG_RACHAS_FIPS_140_2
    "TRNG: long run (FIPS 140-2)",   // TRNG_RACHA_LARGA_FIPS_140_2
    "TRNG: samples always different",   // TRNG_MUESTRAS_SIEMPRE_DISTINTAS
    "%s per second; N = %s",   // POR_SEGUNDO_N
    "took %s (OK between 2 and 3 s)",   // TARDO_BIEN_ENTRE_2_Y_3_S
    "Measure the PBKDF2 speed",   // MEDIR_LA_VELOCIDAD_DE_PBKDF2
    "Check the time with that N",   // COMPROBAR_EL_TIEMPO_CON_ESE_N
    "cannot write to the SD (is there a card?)",   // NO_SE_PUEDE_ESCRIBIR_EN_LA_SD
    "main and backup; N = %s (reduced)",   // PRINCIPAL_Y_COPIA_N_REDUCIDO
    "it is recognized and does not give the key",   // SE_RECONOCE_Y_NO_DA_LA_CLAVE
    "the old one no longer opens; the DEK does not change",   // LA_VIEJA_YA_NO_ABRE_LA_DEK_NO
    "main one damaged: the backup is used and it is repaired",   // PRINCIPAL_DANADA_SE_USA_LA_COPIA
    "5 saves: last = 5; backups = 4, 3 and 2",   // N_5_GUARDADOS_ULTIMA_5_COPIAS_4_3
    "it is rejected and backup 1 is recovered",   // SE_RECHAZA_Y_SE_RECUPERA_LA
    "nothing is lost or corrupted",   // NADA_SE_PIERDE_NI_SE_CORROMPE
    "overwritten with the TRNG and deleted",   // SOBRESCRITA_CON_EL_TRNG_Y
    "the card is left as it was",   // LA_TARJETA_QUEDA_COMO_ESTABA
    "could not delete",   // NO_SE_PUDO_BORRAR
    "Prepare the test folder",   // PREPARAR_LA_CARPETA_DE_PRUEBA
    "Create the key header",   // CREAR_LA_CABECERA_DE_CLAVES
    "Open with the password",   // ABRIR_CON_LA_CONTRASENA
    "Reject a wrong password",   // RECHAZAR_UNA_CONTRASENA
    "Duress code",   // CODIGO_DE_COACCION
    "Open with the recovery code",   // ABRIR_CON_EL_CODIGO_DE
    "Security question",   // PREGUNTA_DE_SEGURIDAD
    "Change the password",   // CAMBIAR_LA_CONTRASENA
    "Damaged header: use the backup",   // CABECERA_DANADA_USAR_LA_COPIA
    "Encrypted data and 3 backups",   // DATOS_CIFRADOS_Y_3_COPIAS_DE
    "Tampered data: rejected",   // DATOS_ALTERADOS_RECHAZO
    "Simulated power cut while saving",   // CORTE_DE_LUZ_SIMULADO_AL_GUARDAR
    "Header destruction",   // DESTRUCCION_DE_LA_CABECERA
    "Delete the test folder",   // BORRAR_LA_CARPETA_DE_PRUEBA
    "Test",   // PRUEBA
    "Test password",   // CONTRASENA_DE_PRUEBA
    "Test note",   // NOTA_DE_PRUEBA
    "Caps Lock",   // BLOQ_MAYUS
    "lowercase",   // MINUSCULAS
    "uppercase",   // MAYUSCULAS
    "there is no on-screen keyboard",   // NO_HAY_TECLADO_EN_PANTALLA
    "it does not take up the bottom half: (%d,%d)-(%d,%d)",   // NO_OCUPA_LA_MITAD_DE_ABAJO
    "\"%s\" is missing in the %s layer",   // FALTA_EN_LA_CAPA
    "an action key is missing in the %s layer",   // FALTA_UNA_TECLA_DE_ACCION_EN_LA
    "the \"ñá\" key to go to the accents is missing",   // FALTA_LA_TECLA_NA_PARA_IR_A_LAS
    "the key \xEF\xA2\xA2" " is missing",   // FALTA_LA_TECLA
    "the bottom half (320 x %d); 4 layers, %u keys, all the ones you asked for",   // LA_MITAD_DE_ABAJO_320_X_4_CAPAS
    "could not prepare the test",   // NO_SE_PUDO_PREPARAR_LA_PRUEBA
    "the \"%s\" key (%s layer) types \"%s\"",   // LA_TECLA_CAPA_ESCRIBE
    "after \"%s\", the keyboard changed layer",   // TRAS_EL_TECLADO_CAMBIO_DE_CAPA
    "typing closed the keyboard",   // ESCRIBIR_CERRO_EL_TECLADO
    "%u keys, each one types what it shows (ñ Ñ á é í ó ú ü ¿ ¡ € °, signs and space)",   // TECLAS_CADA_UNA_ESCRIBE_LO_QUE
    "a key was not found",   // NO_SE_ENCONTRO_UNA_TECLA
    "\"%s\" was typed instead of \"añÁ€¿\"",   // SE_ESCRIBIO_EN_VEZ_DE_ANA
    "Backspace left \"%s\" (\"%s\" should remain)",   // RETROCESO_DEJO_DEBIA_QUEDAR
    "Backspace with the field empty did something",   // RETROCESO_CON_EL_CAMPO_VACIO
    "with < \"%s\" was typed instead of \"añb\"",   // CON_SE_ESCRIBIO_EN_VEZ_DE_ANB
    "with > and Backspace \"%s\" remained instead of \"añ\"",   // CON_Y_RETROCESO_QUEDO_EN_VEZ_DE
    "\"añÁ€¿\" and Backspace 5 times: a whole letter each time (1, 2 or 3 bytes); < and > move the cursor",   // ANA_Y_5_VECES_RETROCESO_CADA_VEZ
    "it does not start in lowercase",   // NO_EMPIEZA_EN_MINUSCULAS
    "ABC does not go to uppercase",   // ABC_NO_LLEVA_A_LAS_MAYUSCULAS
    "1# does not go to the numbers",   // N_1_NO_LLEVA_A_LOS_NUMEROS
    "abc does not go back to lowercase",   // ABC_NO_VUELVE_A_LAS_MINUSCULAS
    "ñá does not go to the accents",   // NA_NO_LLEVA_A_LAS_TILDES
    "Caps Lock does not lock uppercase",   // BLOQ_MAYUS_NO_FIJA_LAS
    "with Caps Lock, abc does not go back to uppercase",   // CON_BLOQ_MAYUS_ABC_NO_VUELVE_A
    "abc in uppercase does not turn off Caps Lock",   // ABC_EN_MAYUSCULAS_NO_QUITA_EL
    "the Caps Lock of the physical keyboard does not switch to uppercase",   // EL_BLOQ_MAYUS_DEL_TECLADO_FISICO
    "when it is turned off, lowercase does not come back",   // AL_QUITARLO_NO_VUELVEN_LAS
    "the uppercase Ñ types \"%s\"",   // LA_N_DE_LAS_MAYUSCULAS_ESCRIBE
    "ABC, 1#, abc and ñá change layer; Caps Lock (the on-screen one and the physical keyboard's) switches to uppercase",   // ABC_1_ABC_Y_NA_CAMBIAN_DE_CAPA
    "Enter in a single line does not accept (like Enter)",   // INTRO_EN_UNA_LINEA_NO_ACEPTA
    "\xEF\x80\x8C" " in a single line does not accept",   // EN_UNA_LINEA_NO_ACEPTA
    "it does not move to the other field",   // NO_PASA_AL_OTRO_CAMPO
    "in a note, \xEF\xA2\xA2" " does not make a line break",   // EN_UNA_NOTA_NO_HACE_UN_SALTO_DE
    "\xEF\x80\x8C" " in a note does not close or loses what was typed",   // EN_UNA_NOTA_NO_CIERRA_O_PIERDE
    "the X does not close or loses what was typed",   // LA_X_NO_CIERRA_O_PIERDE_LO
    "Back",   // ATRAS
    "swiping down",   // DESLIZAR_HACIA_ABAJO
    "the long press of the trackball",   // LA_PULSACION_LARGA_DE_LA_BOLA
    "%s does not close it properly",   // NO_LO_CIERRA_BIEN
    "when closed, it swallows Alt+C (it would not leave the screen)",   // CERRADO_SE_COME_ALT_C_NO_SALDRIA
    "touching the keyboard or the field closes it",   // TOCAR_EL_TECLADO_O_EL_CAMPO_LO
    "touching the icon closes it (it decides: open or close)",   // TOCAR_EL_ICONO_LO_CIERRA_EL
    "touching outside does not close it",   // TOCAR_FUERA_NO_LO_CIERRA
    "could not scroll the test screen past its end",   // NO_SE_PUDO_DESPLAZAR_LA_PANTALLA
    "with the screen scrolled past its end, it does not go back to its place when closing (%d instead of %d)",   // CON_LA_PANTALLA_DESPLAZADA_MAS
    "\xEF\xA2\xA2" " and \xEF\x80\x8C" " accept (in a note, \xEF\xA2\xA2" " = line break and \xEF\x80\x8C" " closes); the X, Alt+C, Back, swiping down and touching outside close it without losing what was typed, and the screen goes back to its place (also if it was scrolled past its end)",   // Y_ACEPTAN_EN_UNA_NOTA_SALTO_Y
    "in a password, %u keys have a bubble",   // EN_UNA_CONTRASENA_TECLAS_LLEVAN
    "it does not type in the password",   // EN_LA_CONTRASENA_NO_ESCRIBE
    "in a normal field there is no bubble",   // EN_UN_CAMPO_NORMAL_NO_HAY
    "1# has a bubble",   // N_1_LLEVA_BURBUJA
    "when going back to the password the bubble comes back",   // AL_VOLVER_A_LA_CONTRASENA_VUELVE
    "in passwords, no key is enlarged (4 layers); in a normal field they are (the letters)",   // EN_LAS_CONTRASENAS_NINGUNA_TECLA
    "there is no keyboard",   // NO_HAY_TECLADO
    "\"%s\" acts on touch, not on release (sliding would type)",   // ACTUA_AL_TOCAR_NO_AL_SOLTAR
    "\"%s\" %s when held",   // AL_MANTENERLA
    "repeats",   // SE_REPITE
    "does not repeat",   // NO_SE_REPITE
    "%u keys: all on finger release; holding only repeats \xEF\x95\x9A" " < >",   // TECLAS_TODAS_AL_SOLTAR_EL_DEDO
    "\"%s\" (%s layer) does not fit in its key: %d x %d in %d x %d",   // CAPA_NO_CABE_EN_SU_TECLA_X_EN_X
    "\"%s\" (%s layer): no glyph in its font",   // CAPA_SIN_DIBUJO_EN_SU_LETRA
    "%u letters and symbols of the 4 layers (also in the bubble), all with a glyph and inside their key",   // LETRAS_Y_SIMBOLOS_DE_LAS_4_CAPAS
    "\"%s\": a field is not made with crear_campo",   // UN_CAMPO_NO_ESTA_HECHO_CON_CREAR
    "\"%s\": a read-only field with the keyboard icon",   // UN_CAMPO_DE_SOLO_LECTURA_CON_EL
    "\"%s\": a field without the keyboard icon",   // UN_CAMPO_SIN_EL_ICONO_DEL
    "\"%s\": the keyboard does not open in a field",   // EL_TECLADO_NO_SE_ABRE_EN_UN
    "\"%s\": a field without a scrolling column (it cannot move up)",   // UN_CAMPO_SIN_COLUMNA_CON_SCROLL
    "\"%s\": the field ends up at y %d-%d (it must be visible between %d and %d)",   // EL_CAMPO_QUEDA_EN_Y_DEBE_VERSE
    "\"%s\": a password with a bubble",   // UNA_CONTRASENA_CON_BURBUJA
    "\"%s\": when closing it, the screen does not go back to how it was",   // AL_CERRARLO_LA_PANTALLA_NO
    "only %u fields were found",   // SOLO_SE_ENCONTRARON_CAMPOS
    "%u fields on %u screens: %s; in %u, the keyboard opens, the field moves up and comes back when closing (%u hidden, %u read-only)",   // CAMPOS_EN_PANTALLAS_EN_EL
    "all with their icon",   // TODOS_CON_SU_ICONO
    "no icon (turned off in Accessibility)",   // SIN_ICONO_APAGADO_EN
    "The keyboard: the bottom half and the 4 layers",   // EL_TECLADO_LA_MITAD_DE_ABAJO_Y
    "Each key types what it shows (ñ and accents)",   // CADA_TECLA_ESCRIBE_LO_QUE_ENSENA
    "Backspace deletes the whole letter; < > move the cursor",   // RETROCESO_BORRA_LA_LETRA_ENTERA
    "Layers: ABC, abc, 1#, ñá and Caps Lock",   // CAPAS_ABC_ABC_1_NA_Y_BLOQ_MAYUS
    "Enter, \xEF\x80\x8C" " and close (what was typed stays)",   // INTRO_Y_CERRAR_LO_ESCRITO_SE
    "Passwords: no bubble",   // CONTRASENAS_SIN_BURBUJA
    "Visible password: whole, on several lines",   // CONTRASENA_A_LA_VISTA_ENTERA
    "the field is not marked as a password (swiping on it would be Back)",   // EL_CAMPO_NO_ESTA_MARCADO_COMO
    "when visible it is not shown whole on several lines",   // A_LA_VISTA_NO_SE_VE_ENTERA_EN
    "when visible, Enter, \xEF\xA2\xA2" " or \xEF\x80\x8C" " do not accept or they change the password (accepted %d of 3 times)",   // A_LA_VISTA_INTRO_NO_ACEPTA_O
    "when hidden it does not go back to one line with dots",   // AL_OCULTARLA_NO_VUELVE_A_UNA
    "when visible, the password is shown whole on several lines; Enter, \xEF\xA2\xA2" " and \xEF\x80\x8C" " accept without changing it; when hidden it goes back to one line; swiping on it is not Back",   // A_LA_VISTA_LA_CONTRASENA_SE_VE
    "Keys act on finger release",   // LAS_TECLAS_ACTUAN_AL_SOLTAR_EL
    "Key letters: with a glyph and they fit",   // LETRAS_DE_LAS_TECLAS_CON_DIBUJO
    "Shift, Alt and Sym indicators: touching them locks them",   // AVISOS_MAYUS_ALT_Y_SYM_TOCARLOS
    "All fields: icon, open, move up and close",   // TODOS_LOS_CAMPOS_ICONO_ABRIR
    "code %d gives icon %d (it should be %d)",   // EL_CODIGO_DA_EL_ICONO_DEBERIA
    "an unknown code does not give Sun/Clouds",   // UN_CODIGO_DESCONOCIDO_NO_DA_SOL
    "the weather names are not the expected ones",   // LOS_NOMBRES_DEL_TIEMPO_NO_SON
    "%d WMO codes with their icon (Sun, Sun/Clouds, Rain; snow, Rain)",   // CODIGOS_WMO_CON_SU_ICONO_SOL_SOL
    "(%g, %g) gives no address",   // NO_DA_DIRECCION
    "(%g, %g) gives \"%s\"",   // DA
    "it accepts impossible coordinates",   // ACEPTA_COORDENADAS_IMPOSIBLES
    "it does not warn if the address does not fit",   // NO_AVISA_SI_LA_DIRECCION_NO_CABE
    "%u cases: only 1 decimal (~10 km) leaves the T-Deck",   // CASOS_SOLO_1_DECIMAL_10_KM_SALE
    "it does not recognize the HTTP 200 reply from Open-Meteo",   // NO_RECONOCE_LA_RESPUESTA_HTTP
    "the Open-Meteo reply gives %.1f °C and code %d (it should be: 8.5 °C and 1)",   // DE_LA_RESPUESTA_DE_OPEN_METEO
    "a temperature without decimals is not read",   // UNA_TEMPERATURA_SIN_DECIMALES_NO
    "it accepts a bad reply: %s",   // ACEPTA_UNA_RESPUESTA_MALA
    "it does not recognize a 404",   // NO_RECONOCE_UN_404
    "it accepts a cut-off reply",   // DA_POR_BUENA_UNA_RESPUESTA
    "it accepts a reply that is not HTTP",   // DA_POR_BUENA_UNA_RESPUESTA_QUE
    "Madrid: 8.5 °C, mainly clear; 7 bad replies rejected",   // MADRID_8_5_C_CASI_DESPEJADO_7
    "the request is not a v4 client request with the cookie",   // LA_PETICION_NO_ES_DE_CLIENTE_V4
    "the request carries something besides the cookie (byte %d)",   // LA_PETICION_LLEVA_ALGO_MAS_QUE
    "good reply: %s and %lld ms (it should be: 1796000000500)",   // RESPUESTA_BUENA_Y_MS_DEBIA
    "after 2036 (era 1) it does not give the right date",   // DESPUES_DE_2036_ERA_1_NO_DA_LA
    "a bad packet gives \"%s\" (it should be: \"%s\")",   // UN_PAQUETE_MALO_DA_DEBIA
    "a bad packet changes the time",   // UN_PAQUETE_MALO_CAMBIA_LA_HORA
    "v4 request with cookie; exact time (also after 2036); 6 bad replies rejected",   // PETICION_V4_CON_GALLETA_HORA
    "it chooses network %d (seen %d); it should be \"MiCasa\" with -50 dBm",   // ELIGE_LA_RED_VISTA_DEBIA_SER
    "it connects to an unauthorized network",   // SE_CONECTA_A_UNA_RED_NO
    "with no authorized networks it chooses one",   // SIN_REDES_AUTORIZADAS_ELIGE
    "with no networks nearby it chooses one",   // SIN_REDES_CERCA_ELIGE_ALGUNA
    "it chooses a hidden network (no name)",   // ELIGE_UNA_RED_OCULTA_SIN_NOMBRE
    "the signal names are not the expected ones",   // LOS_NOMBRES_DE_LA_SENAL_NO_SON
    "only authorized ones, the strongest signal; never hidden or similar ones",   // SOLO_AUTORIZADAS_LA_DE_MAS_SENAL
    "network \"%s\": gives \"%s\" (expected \"%s\")",   // RED_DA_ESPERADO
    "%u cases: name of 1 to 32 bytes; password empty, of 8 to 63 or 64 hexadecimal digits",   // CASOS_NOMBRE_DE_1_A_32_BYTES
    "with the source \"%s\", %s %s set the time",   // CON_EL_ORIGEN_PONER_LA_HORA
    "cannot",   // NO_PUEDE
    "the manual time counts as reliable (or the GPS/NTP one does not)",   // LA_HORA_MANUAL_CUENTA_COMO
    "the GPS does not override the manual or NTP time (nor the other way round); the manual one is not valid for TOTP codes",   // EL_GPS_NO_PISA_LA_HORA_MANUAL_NI
    "there are %u zones and %u checked",   // HAY_ZONAS_Y_COMPROBADAS
    "the first zone is not Madrid's (the default)",   // LA_PRIMERA_ZONA_NO_ES_LA_DE
    "it finds a zone that does not exist",   // ENCUENTRA_UNA_ZONA_QUE_NO_ESTA
    "%s: at %lld UTC it gives %s (it should be: %s)",   // A_LAS_UTC_DA_DEBIA
    "%u zones, winter, summer and the two clock changes of 2026",   // ZONAS_INVIERNO_VERANO_Y_LOS_DOS
    "%s, %d-%d-%d %02d:%02d gives %lld (it should be: %lld)",   // DA_DEBIA
    "it accepts an impossible date or time",   // ACEPTA_UNA_FECHA_U_HORA
    "leap years do not add up",   // LOS_ANOS_BISIESTOS_NO_CUADRAN
    "time set by hand -> exact UTC (winter, summer and the Canary Islands); impossible dates rejected",   // HORA_PUESTA_A_MANO_UTC_EXACTA
    "the default settings are not valid",   // LOS_AJUSTES_POR_DEFECTO_NO_VALEN
    "the defaults are not 10 failed attempts, 1 try, 15 min and 5 min",   // LOS_DE_POR_DEFECTO_NO_SON_10
    "the limit of %u failed attempts is not valid",   // EL_LIMITE_DE_FALLOS_NO_VALE
    "%u tries at the question is not valid",   // INTENTOS_EN_LA_PREGUNTA_NO_VALE
    "a maximum delay of %u s is not valid",   // UN_RETRASO_MAXIMO_DE_S_NO_VALE
    "an auto-lock of %u s is not valid",   // UN_BLOQUEO_DE_S_NO_VALE
    "the default values are not among the ones that can be chosen",   // LOS_VALORES_POR_DEFECTO_NO_ESTAN
    "it accepts impossible settings (0 failed attempts, 10 s)",   // ACEPTA_AJUSTES_IMPOSIBLES_0
    "with 1 min maximum, the delays do not add up",   // CON_1_MIN_DE_MAXIMO_LOS_RETRASOS
    "%u valid options; the defaults among them",   // OPCIONES_VALIDAS_LAS_DE_POR
    "could not prepare the test header (TRNG?)",   // NO_SE_PUDO_PREPARAR_LA_CABECERA
    "could not set the test password",   // NO_SE_PUDO_PONER_LA_CONTRASENA
    "the right password is not recognized",   // LA_CONTRASENA_BUENA_NO_SE
    "a wrong (or empty) password is accepted",   // UNA_CONTRASENA_EQUIVOCADA_O
    "it works with a DEK different from the session's",   // VALE_CON_OTRA_DEK_DISTINTA_DE_LA
    "could not set the duress code",   // NO_SE_PUDO_PONER_EL_CODIGO_DE
    "the duress code works to change the security",   // EL_CODIGO_DE_COACCION_VALE_PARA
    "after setting the duress code, the password no longer works",   // TRAS_PONER_LA_COACCION_LA
    "it accepts a duress code equal to the password",   // ACEPTA_UN_CODIGO_DE_COACCION
    "the test recovery code does not open",   // EL_CODIGO_DE_RECUPERACION_DE
    "could not set the new recovery code",   // NO_SE_PUDO_PONER_EL_CODIGO_DE_2
    "the new recovery code does not open the vault",   // EL_CODIGO_DE_RECUPERACION_NUEVO
    "the OLD recovery code still opens it",   // EL_CODIGO_DE_RECUPERACION_VIEJO
    "changing the code breaks the password",   // CAMBIAR_EL_CODIGO_ESTROPEA_LA
    "could not change the password",   // NO_SE_PUDO_CAMBIAR_LA_CONTRASENA
    "the OLD password still works",   // LA_CONTRASENA_VIEJA_SIGUE
    "the new password does not open the same DEK",   // LA_CONTRASENA_NUEVA_NO_ABRE_LA
    "after changing the password, the old duress code is still active",   // TRAS_CAMBIAR_LA_CONTRASENA_EL
    "changing the password breaks the recovery code",   // CAMBIAR_LA_CONTRASENA_ESTROPEA
    "check the current one (the duress one does not work), new code (the old one stops working) and new password (same DEK, duress removed)",   // COMPROBAR_LA_ACTUAL_LA_DE
    "no memory for the test header (%u B in PSRAM)",   // SIN_MEMORIA_PARA_LA_CABECERA_DE
    "Weather: icon according to the WMO code",   // TIEMPO_ICONO_SEGUN_EL_CODIGO_WMO
    "Weather: coordinates rounded to ~10 km",   // TIEMPO_COORDENADAS_REDONDEADAS_A
    "Weather: read the Open-Meteo reply",   // TIEMPO_LEER_LA_RESPUESTA_DE_OPEN
    "Internet time (NTP): packets",   // HORA_POR_INTERNET_NTP_PAQUETES
    "Wi-Fi: choose only authorized networks",   // WI_FI_ELEGIR_SOLO_REDES
    "Wi-Fi: valid name and password",   // WI_FI_NOMBRE_Y_CONTRASENA
    "Time: only the chosen source sets it",   // HORA_SOLO_MANDA_EL_ORIGEN
    "Time zones (and clock changes)",   // ZONAS_HORARIAS_Y_CAMBIOS_DE_HORA
    "Time set by hand",   // HORA_PUESTA_A_MANO
    "Security: Settings options",   // SEGURIDAD_OPCIONES_DE
    "Security: new password, duress code and recovery code (test)",   // SEGURIDAD_CONTRASENA_COACCION_Y
    "can",   // PUEDE
    "Block encryption round trip (fake audio)",   // CIFRADO_POR_BLOQUES_DE_IDA_Y
    "No plain audio on the card; new nonces",   // NADA_DE_AUDIO_EN_CLARO_EN_LA
    "Tampered, moved, cut or extra blocks: rejected",   // BLOQUES_ALTERADOS_MOVIDOS
    "Power cut while recording: what was recorded is saved",   // CORTE_DE_LUZ_GRABANDO_SE_GUARDA
    "With public key: block encryption round trip",   // CON_CLAVE_PUBLICA_IDA_Y_VUELTA
    "With public key: no plain audio and nothing repeated",   // CON_CLAVE_PUBLICA_NADA_EN_CLARO
    "With public key: altered, moved or cut blocks",   // CON_CLAVE_PUBLICA_MANIPULACIONES
    "With public key: power cut while recording",   // CON_CLAVE_PUBLICA_CORTE_DE_LUZ
    "With public key: only its vault's private key opens it",   // CON_CLAVE_PUBLICA_QUIEN_LA_ABRE
    "Quick recordings: encrypted name and date, list and limit",   // GRABACIONES_RAPIDAS_NOMBRE_LIMITE
    "the quick recordings count does not match (%u)",   // RAPIDAS_LA_CUENTA_NO_CUADRA
    "the quick recordings list does not match",   // RAPIDAS_LA_LISTA_NO_CUADRA
    "the name or date are not read correctly, are read with another DEK or are visible in plain text",   // RAPIDAS_EL_NOMBRE_NO_SE_LEE_BIEN
    "the limit (10 recordings or 2 hours) does not match",   // RAPIDAS_EL_LIMITE_NO_CUADRA
    "3 recordings: count, list, encrypted name and date; limit of 10 or 2 h",   // RAPIDAS_BIEN
    "the header is not the public-key one, or two files have the same ephemeral key",   // CON_CLAVE_PUBLICA_LA_CABECERA_NO
    "it does not open with its vault's private key",   // CON_CLAVE_PUBLICA_NO_SE_ABRE_CON
    "it opens without its vault's private key (with another one, with the DEK alone or with none)",   // CON_CLAVE_PUBLICA_SE_ABRE_SIN_SU
    "new ephemeral key in each file; not another private key, nor the DEK alone, nor without a private key",   // CON_CLAVE_PUBLICA_EFIMERA_NUEVA_EN
    "With public key: plays at once with the key prepared when opening it",   // MEMO_TITULO
    "with the prepared key it does not open without computing it again (it would be slow to start playing)",   // MEMO_NO_ABRE_SIN_CALCULAR
    "the prepared key of one recording opens another (or opens when zeroed)",   // MEMO_ABRE_OTRO
    "opens that recording without computing anything (also the copy for playing it); does not open another nor when zeroed",   // MEMO_BIEN
    "Secure erase (zeros) of a recording",   // BORRADO_SEGURO_CEROS_DE_UNA
    ".wav header for the web",   // CABECERA_WAV_PARA_LA_WEB
    "The web .wav, decrypted in chunks",   // EL_WAV_DE_LA_WEB_DESCIFRADO_POR
    "2-hour limit and microSD space",   // LIMITE_DE_2_HORAS_Y_ESPACIO_DE
    "Microphone mix and volume",   // MEZCLA_DEL_MICROFONO_Y_VOLUMEN
    "80 Hz low-cut filter: removes the hum, keeps the voice",   // FILTRO_DE_GRAVES_DE_80_HZ_QUITA
    "Notch filter: removes a fixed tone and keeps the rest",   // FILTRO_DE_MUESCA_QUITA_UN_TONO
    "Hum: finds a fixed tone in the noise (fake audio)",   // ZUMBIDO_HALLA_UN_TONO_FIJO_EN_EL
    "Voice level: raise quiet recordings when playing",   // NIVEL_DE_LA_VOZ_SUBIR_AL
    "Playback copy: first what is about to play",   // COPIA_PARA_ESCUCHAR_PRIMERO_LO
    "Playback copy: decrypt into PSRAM, block by block",   // COPIA_PARA_ESCUCHAR_DESCIFRAR_EN
    "The microSD in chunks: exact and fast",   // LA_MICROSD_POR_TROZOS_EXACTA_Y
    "The microSD fails once: it retries without losing anything",   // LA_MICROSD_FALLA_UNA_VEZ_SE
    "Ring buffer between tasks (microphone → encryption)",   // ANILLO_ENTRE_TAREAS_MICROFONO
    "Names and encrypted index of the recordings",   // NOMBRES_E_INDICE_CIFRADO_DE_LAS
    "Calculator: operations and precedence",   // CALCULADORA_OPERACIONES_Y
    "Scientific calculator",   // CALCULADORA_CIENTIFICA
    "Calculator: errors explained",   // CALCULADORA_ERRORES_EXPLICADOS
    "Calculator: result with the decimal separator",   // CALCULADORA_RESULTADO_CON_COMA
    "Calendar: leap years and weekdays",   // CALENDARIO_BISIESTOS_Y_DIAS_DE
    "Calendar: Easter",   // CALENDARIO_PASCUA
    "Calendar: the 10 national holidays",   // CALENDARIO_LAS_10_FIESTAS
    "Calendar: adding days and saved dates",   // CALENDARIO_SUMAR_DIAS_Y_FECHAS
    "GPS: distances and directions",   // GPS_DISTANCIAS_Y_DIRECCIONES
    "GPS: coordinates typed by hand",   // GPS_COORDENADAS_ESCRITAS_A_MANO
    "Generator: passwords",   // GENERADOR_CONTRASENAS
    "Generator: word phrases",   // GENERADOR_FRASES_DE_PALABRAS
    "Generator: easy to remember (5 words, dots and 2 digits)",   // GENERADOR_FACIL_DE_RECORDAR_5
    "Generator: chosen symbols (- _, all, my own)",   // GENERADOR_SIMBOLOS_A_ELEGIR
    "Generator, dice and coin: no bias",   // GENERADOR_DADOS_Y_MONEDA_SIN
    "TOTP codes (RFC 6238 and 4226)",   // CODIGOS_TOTP_RFC_6238_Y_4226
    "TOTP codes: base32 secrets",   // CODIGOS_TOTP_SECRETOS_EN_BASE32
    "Stopwatch",   // CRONOMETRO
    "Timer",   // TEMPORIZADOR
    "Sunrise and sunset",   // SALIDA_Y_PUESTA_DE_SOL
    "Device status: battery and sizes",   // ESTADO_DEL_EQUIPO_BATERIA_Y
    "Dice and coin",   // DADOS_Y_MONEDA
    "Random network, Wi-Fi key and web password",   // RED_CLAVE_DEL_WI_FI_Y_CONTRASENA
    "One-time QR code",   // CODIGO_DEL_QR_DE_UN_SOLO_USO
    "What the two QR codes contain",   // LO_QUE_LLEVAN_LOS_DOS_CODIGOS_QR
    "Base64 (certificate saved in the vault)",   // BASE64_CERTIFICADO_GUARDADO_EN
    "Browser identification (Bearer)",   // IDENTIFICACION_DEL_NAVEGADOR
    "Web session: 5 min without use",   // SESION_WEB_5_MIN_SIN_USO
    "Access point: 10 min without use and 30 at most",   // PUNTO_DE_ACCESO_10_MIN_SIN_USO_Y
    "Certificate fingerprint",   // HUELLA_DEL_CERTIFICADO
    "Web: notes",   // WEB_NOTAS
    "Web: passwords (no repeated username)",   // WEB_CONTRASENAS_SIN_REPETIR
    "Web: undo if it cannot be saved",   // WEB_DESHACER_SI_NO_SE_PUEDE
    "CSV: quotes, commas and line breaks",   // CSV_COMILLAS_COMAS_Y_SALTOS_DE
    "Google CSV: import without duplicates",   // CSV_DE_GOOGLE_IMPORTAR_SIN
    "Passwords: \"Mine\" and \"Google (CSV)\" groups",   // CONTRASENAS_GRUPOS_MIAS_Y_GOOGLE
    "Passwords: \"Suggest\" (the T-Deck creates it)",   // CONTRASENAS_SUGERIR_LA_CREA_EL_T
    "Text files: upload, list and delete",   // ARCHIVOS_DE_TEXTO_SUBIR_LISTA_Y
    "Database version 6",   // BASE_DE_DATOS_VERSION_6
    "List of recordings for the web",   // LISTA_DE_GRABACIONES_PARA_LA_WEB
    "Log in: web password or QR code",   // ENTRAR_CONTRASENA_WEB_O_CODIGO
    "The page stores nothing in the browser",   // LA_PAGINA_NO_GUARDA_NADA_EN_EL
    "Certificate: P-256 for 192.168.4.1",   // CERTIFICADO_P_256_PARA_192_168_4
    "Random generator with the radio on",   // GENERADOR_ALEATORIO_CON_LA_RADIO
    "Set your data aside and prepare the test",   // APARTAR_TUS_DATOS_Y_PREPARAR_LA
    "Turn on Transfer (own Wi-Fi and HTTPS)",   // ENCENDER_TRANSFERIR_WI_FI_PROPIO
    "The page, over HTTPS and without cache",   // LA_PAGINA_POR_HTTPS_Y_SIN_CACHE
    "Without logging in: nothing (401)",   // SIN_ENTRAR_NADA_401
    "Wrong web password: counted and makes you wait",   // CONTRASENA_WEB_MAL_CUENTA_Y_HACE
    "QR code: logs in only once",   // CODIGO_QR_ENTRA_UNA_SOLA_VEZ
    "Right web password",   // CONTRASENA_WEB_BIEN
    "Notes from the browser",   // NOTAS_DESDE_EL_NAVEGADOR
    "Passwords from the browser",   // CONTRASENAS_DESDE_EL_NAVEGADOR
    "Files: upload, download and delete",   // ARCHIVOS_SUBIR_BAJAR_Y_BORRAR
    "Import a Google CSV (fake)",   // IMPORTAR_UN_CSV_DE_GOOGLE_FALSO
    "Too big: 413",   // DEMASIADO_GRANDE_413
    "Simulated restart: everything is still there",   // REINICIO_SIMULADO_TODO_SIGUE_AHI
    "Log out and expired session",   // SALIR_Y_SESION_CADUCADA
    "Failed attempts limit: it stops",   // LIMITE_DE_FALLOS_SE_PARA
    "Again: same fingerprint, new password",   // OTRA_VEZ_MISMA_HUELLA_CONTRASENA
    "Locking the T-Deck closes the web session",   // BLOQUEAR_EL_T_DECK_CIERRA_LA
    "Stack of the Transfer tasks (https)",   // PILA_DE_LAS_TAREAS_DE_TRANSFERIR
    "Settings: http or https, saved encrypted",   // CONFIGURACION_HTTP_O_HTTPS
    "Turn on over http (the default)",   // ENCENDER_POR_HTTP_LO_DE_POR
    "The page over http",   // LA_PAGINA_POR_HTTP
    "Log in over http (QR code and password)",   // ENTRAR_POR_HTTP_CODIGO_QR_Y
    "Saved files: list and T-Deck reader",   // ARCHIVOS_GUARDADOS_LISTA_Y
    "Turn off: nothing is left on",   // APAGAR_NO_QUEDA_NADA_ENCENDIDO
    "Give back your data and delete the test",   // DEVOLVER_TUS_DATOS_Y_BORRAR_LA
    "Record 1.5 s of fake audio: encryption and notice",   // GRABAR_1_5_S_DE_AUDIO_FALSO
    "Play it whole without gaps, pause and resume",   // ESCUCHAR_ENTERA_SIN_CORTES_PAUSA
    "Play without a copy (microSD chunks)",   // ESCUCHAR_SIN_COPIA_POR_TROZOS_DE
    "Play 8 s: starts at once, skip and no gaps",   // ESCUCHAR_8_S_EMPIEZA_ENSEGUIDA
    "The decrypted copy, zeroed on exit, lock and delete",   // LA_COPIA_DESCIFRADA_A_CERO_AL
    "The web .wav: header and every sample",   // EL_WAV_DE_LA_WEB_CABECERA_Y_CADA
    "Microphone key: starts and stops",   // TECLA_DEL_MICROFONO_EMPIEZA_Y
    "Little space on the microSD and limit",   // POCO_ESPACIO_EN_LA_MICROSD_Y
    "Lock while recording: it keeps recording and is closed on sign-in",   // BLOQUEAR_MIENTRAS_GRABA_SE
    "Power cut while recording: it is recovered",   // CORTE_DE_LUZ_MIENTRAS_GRABA_SE
    "Rename and delete (secure erase)",   // RENOMBRAR_Y_BORRAR_BORRADO
    "Self-destruct and duress delete them",   // AUTODESTRUCCION_Y_COACCION_LAS
    "Microphone: ES7210 registers (write, read, gain and pair)",   // MICROFONO_REGISTROS_DEL_ES7210
    "Microphones: each pair separately (without saving the sound)",   // MICROFONOS_CADA_PAREJA_POR
    "Microphone: Low and High change the level (room noise)",   // MICROFONO_BAJA_Y_ALTA_CAMBIAN_EL
    "Microphone: hum (2 s of silence; if there is a fixed tone, filter)",   // MICROFONO_ZUMBIDO_2_S_EN
    "Real microphone: 16 kHz, no gaps, internal RAM",   // MICROFONO_DE_VERDAD_16_KHZ_SIN
    "Real speaker: no gaps, internal RAM",   // ALTAVOZ_DE_VERDAD_SIN_CORTES_RAM
    "Calculator: 2+3×4, 1/0, sin(30°), history",   // CALCULADORA_2_3_4_1_0_SIN_30
    "Calculator: keyboard shortcuts",   // CALCULADORA_ATAJOS_DEL_TECLADO
    "Calculator: encrypted history, read back and delete",   // CALCULADORA_HISTORIAL_CIFRADO
    "Calendar: December 2026 and holidays",   // CALENDARIO_DICIEMBRE_DE_2026_Y
    "Day note: save, read back and delete",   // NOTA_DEL_DIA_GUARDAR_RELEER_Y
    "Day note: lock while typing",   // NOTA_DEL_DIA_BLOQUEO_A_MITAD_DE
    "Place with a fake GPS: 505 km to the E",   // LUGAR_CON_GPS_DE_MENTIRA_505_KM
    "Verification code (RFC 6238)",   // CODIGO_DE_VERIFICACION_RFC_6238
    "Generator: password, symbols, phrase, easy to remember and to the manager",   // GENERADOR_CONTRASENA_SIMBOLOS
    "Dice and coin: no cheating",   // DADOS_Y_MONEDA_SIN_TRAMPAS
    "1 s timer: notice and beeps",   // TEMPORIZADOR_DE_1_S_AVISO_Y
    "Speaker: releases the internal RAM when silent",   // ALTAVOZ_SUELTA_LA_RAM_INTERNA_AL
    "Sun: Madrid on December 5",   // SOL_MADRID_EL_5_DE_DICIEMBRE
    "Battery (without disturbing the TRNG)",   // BATERIA_SIN_ESTORBAR_AL_TRNG
    "microSD space",   // ESPACIO_DE_LA_MICROSD
    "Create 4 notes with the editor",   // CREAR_4_NOTAS_CON_EL_EDITOR
    "Order: árbol, nube, Ñandú, Zapato",   // ORDEN_ARBOL_NUBE_NANDU_ZAPATO
    "Search \"nandu\" (without ñ or accent)",   // BUSCAR_NANDU_SIN_N_NI_TILDE
    "Search for a word in the text",   // BUSCAR_UNA_PALABRA_DEL_TEXTO
    "Edit and \"Discard\"",   // EDITAR_Y_DESCARTAR
    "Edit and \"Save\"",   // EDITAR_Y_GUARDAR
    "Delete a note (with confirmation)",   // BORRAR_UNA_NOTA_CON_CONFIRMACION
    "New password for google.com",   // CONTRASENA_NUEVA_PARA_GOOGLE_COM
    "It shows hidden and the eye reveals it",   // SALE_OCULTA_Y_EL_OJO_LA_ENSENA
    "Another user: \"2 users\"",   // OTRO_USUARIO_2_USUARIOS
    "It does not allow repeating the same username",   // NO_DEJA_REPETIR_EL_MISMO_USUARIO
    "\"Mine\" and \"Google\" groups: lists, move and delete",   // GRUPOS_MIAS_Y_GOOGLE_LISTAS
    "\"Suggest password\" in the editor",   // SUGERIR_CONTRASENA_EN_EL_EDITOR
    "Type over USB from the password (fake computer)",   // ESCRIBIR_POR_USB_DESDE_LA
    "Change the password on the website: pending, confirm and discard",   // CAMBIAR_LA_CONTRASENA_EN_LA_WEB
    "Old passwords: the last 5, with the eye, and delete them",   // CONTRASENAS_ANTIGUAS_LAS_5
    "Power cut at the end of saving",   // CORTE_DE_LUZ_AL_FINAL_DE_GUARDAR
    "Power cut halfway through saving",   // CORTE_DE_LUZ_A_MITAD_DE_GUARDAR
    "Auto-lock while typing",   // BLOQUEO_AUTOMATICO_A_MITAD_DE
    "Damaged database: red warning",   // BASE_DE_DATOS_DANADA_AVISO_ROJO
    "Memory stress (takes a few seconds)",   // ESTRES_DE_MEMORIA_TARDA_UNOS
    "Only keyboard and mouse: what the computer sees",   // SOLO_UN_TECLADO_LO_QUE_VE_EL
    "Nobody can restart it or put it in download mode over USB",   // NADIE_PUEDE_REINICIARLO_NI
    "It types what it should (Spanish and English)",   // ESCRIBE_LO_QUE_DEBE_ESPANOL_E
    "It never presses Enter; Tab only between username and password",   // NUNCA_PULSA_INTRO_EL_TAB_SOLO
    "Impossible letters and doubtful signs",   // LETRAS_IMPOSIBLES_Y_SIGNOS
    "The computer's Caps Lock: turned off and back on",   // BLOQ_MAYUS_DEL_ORDENADOR_SE
    "Cancel, unplug the cable and computer not responding",   // CANCELAR_QUITAR_EL_CABLE_Y
    "The countdown: any key cancels",   // LA_CUENTA_ATRAS_CUALQUIER_TECLA
    "Locked or without a computer: it does not type",   // BLOQUEADA_O_SIN_ORDENADOR_NO
    "What is typed: in PSRAM and erased",   // LO_QUE_SE_ESCRIBE_EN_LA_PSRAM_Y
    "Layout, speed and rhythm in the NVS",   // DISTRIBUCION_Y_VELOCIDAD_EN_LA
    "Natural rhythm: random pauses between keys",   // RITMO_NATURAL_PAUSAS_AL_AZAR
    "\"%s\" gave an error: %s",   // DIO_ERROR
    "\"%s\" = %.10g (it should be %.10g)",   // DEBERIA_SER
    "%u exact operations",   // OPERACIONES_EXACTAS
    "\"%s\" gave no error",   // NO_DIO_ERROR
    "\"%s\" explains \"%s\" (expected \"%s\")",   // EXPLICA_ESPERABA
    "%u errors explained (division by zero, parentheses…)",   // ERRORES_EXPLICADOS_DIVISION_POR
    "%.10g is written \"%s\" (it should be \"%s\")",   // SE_ESCRIBE_DEBERIA_SER
    "with a decimal point: 2.5 · 0.3333333333 · 1e20",   // CON_COMA_DECIMAL_2_5_0
    "leap years wrong (2024 yes, 2026 no, 1900 no, 2000 yes, 2100 no)",   // ANOS_BISIESTOS_MAL_2024_SI_2026
    "days of each month wrong",   // DIAS_DE_CADA_MES_MAL
    "%d-%02d-%02d does not come out as %s",   // NO_SALE
    "December 5, 2026: %s",   // N_5_DE_DICIEMBRE_DE_2026
    "Easter %d: %d/%d (it should be %d/%d)",   // PASCUA_DE_DEBERIA_SER
    "8 years right (2026: April 5)",   // N_8_ANOS_BIEN_2026_5_DE_ABRIL
    "2026 has %d national holidays (there should be 10)",   // N_2026_TIENE_FIESTAS_NACIONALES
    "Good Friday 2026 (April 3) does not show up",   // EL_VIERNES_SANTO_DE_2026_3_DE
    "a day that is not a holiday shows up as one",   // SALE_FESTIVO_UN_DIA_QUE_NO_LO_ES
    "December 6 or 8 is missing",   // FALTAN_EL_6_O_EL_8_DE_DICIEMBRE
    "10 in 2026, with Good Friday on April 3",   // N_10_EN_2026_CON_EL_VIERNES_SANTO
    "31-12-2026 + 1 day = %d-%d-%d",   // N_31_12_2026_1_DIA
    "28-02-2024 + 1 day is not the 29th",   // N_28_02_2024_1_DIA_NO_ES_EL_29
    "01-03-2026 - 1 day is not February 28",   // N_01_03_2026_1_DIA_NO_ES_EL_28_DE
    "the saved date (YYYYMMDD) does not come back the same",   // LA_FECHA_GUARDADA_AAAAMMDD_NO
    "it accepts dates that do not exist (February 30)",   // ACEPTA_FECHAS_QUE_NO_EXISTEN_30
    "month and year changes, leap years and impossible dates",   // CAMBIOS_DE_MES_Y_DE_ANO
    "Madrid-Barcelona",   // MADRID_BARCELONA
    "Madrid-Seville",   // MADRID_SEVILLA
    "Madrid-Bilbao",   // MADRID_BILBAO
    "100 m to the north",   // N_100_M_AL_NORTE
    "%s: %.3f km (it should be %.3f)",   // KM_DEBERIA_SER
    "%s: bearing %.2f° (it should be %.2f°)",   // RUMBO_DEBERIA_SER
    "%s: direction %s (it should be %s)",   // DIRECCION_DEBERIA_SER
    "Madrid-Barcelona 505.1 km to the E (75.75°)",   // MADRID_BARCELONA_505_1_KM_HACIA
    "it does not read \"40,4168\"",   // NO_LEE_40_4168
    "it does not read \"3,7038 O\"",   // NO_LEE_3_7038_O
    "it does not read \"-3.7038\"",   // NO_LEE_3_7038
    "it does not read \"40.4 N\"",   // NO_LEE_40_4_N
    "it does not read \"33,9° S\"",   // NO_LEE_33_9_S
    "it accepts an impossible coordinate (95° or \"40 E\" as latitude)",   // ACEPTA_UNA_COORDENADA_IMPOSIBLE
    "coordinates written \"%s\"",   // COORDENADAS_ESCRITAS
    "%.1f m is written \"%s\" (it should be \"%s\")",   // M_SE_ESCRIBE_DEBERIA_SER
    "40.41680° N  3.70380° W · 12.3 km",   // N_40_41680_N_3_70380_O_12_3_KM
    "could not generate (TRNG?)",   // NO_SE_PUDO_GENERAR_TRNG
    "one of %u characters came out",   // SALIO_UNA_DE_CARACTERES
    "it lacks a character set",   // LE_FALTA_UN_JUEGO_DE_CARACTERES
    "it has a character that is not from the sets",   // LLEVA_UN_CARACTER_QUE_NO_ES_DE
    "two identical ones came out!",   // SALIERON_DOS_IGUALES
    "could not generate without look-alikes",   // NO_SE_PUDO_GENERAR_SIN_PARECIDOS
    "\"no look-alikes\" leaves 0, O, o, 1, l or I",   // SIN_PARECIDOS_DEJA_0_O_O_1_L_O_I
    "it does not respect the lengths of 8 and 64",   // NO_RESPETA_LOS_LARGOS_DE_8_Y_64
    "it accepts an impossible length or sets",   // ACEPTA_UN_LARGO_O_UNOS_JUEGOS
    "bits of 20 characters: %.1f",   // BITS_DE_20_CARACTERES
    "200 different, with all the sets; 20 characters = %.0f bits",   // N_200_DISTINTAS_CON_TODOS_LOS
    "with \"- _\" an invalid one came out (length %u, or it lacks a type)",   // CON_SALIO_UNA_QUE_NO_VALE_LARGO
    "could not generate without symbols",   // NO_SE_PUDO_GENERAR_SIN_SIMBOLOS
    "\"None\" or \"no ABC\" leaves something else",   // NINGUNO_O_SIN_ABC_DEJA_OTRA_COSA
    "could not generate with \"My own\"",   // NO_SE_PUDO_GENERAR_CON_LOS_MIOS
    "with \"My own\" = !? another symbol came out",   // CON_LOS_MIOS_SALIO_OTRO_SIMBOLO
    "\"My own\" is not cleaned properly: \"%s\" (it should be \"-_!\")",   // LOS_MIOS_NO_SE_LIMPIA_BIEN
    "\"My own\" without any valid symbol does not warn",   // LOS_MIOS_SIN_NINGUN_SIMBOLO
    "bits of 16 characters with - and _: %.1f",   // BITS_DE_16_CARACTERES_CON_Y
    "a length of 3 is not fixed to 8",   // UN_LARGO_DE_3_NO_SE_ARREGLA_A_8
    "could not generate the phrase",   // NO_SE_PUDO_GENERAR_LA_FRASE
    "the 4-word phrase does not have 3 dots",   // LA_FRASE_DE_4_PALABRAS_NO_TIENE
    "\"- _\", no symbols and \"My own\" (!?): only what was chosen; 16 with - and _ = %.0f bits",   // SIN_SIMBOLOS_Y_LOS_MIOS_SOLO_LO
    "the list only has %u words",   // LA_LISTA_SOLO_TIENE_PALABRAS
    "\"%s\" does not have 3 to 9 letters",   // NO_TIENE_DE_3_A_9_LETRAS
    "\"%s\" has something that is not a-z",   // LLEVA_ALGO_QUE_NO_ES_A_Z
    "list out of order or repeated at \"%s\"",   // LISTA_DESORDENADA_O_REPETIDA_EN
    "\"%s\" is not in the list",   // NO_ESTA_EN_LA_LISTA
    "%d words came out (there should be 6)",   // SALIERON_PALABRAS_DEBERIAN_SER_6
    "could not generate with capitals and number",   // NO_SE_PUDO_GENERAR_CON
    "with capitals and number \"%s\" came out",   // CON_MAYUSCULAS_Y_NUMERO_SALIO
    "it says it fits in a space that is too small",   // DICE_QUE_CABE_EN_UN_SITIO
    "%u words; 6 words = %.0f bits",   // PALABRAS_6_PALABRAS_BITS
    "the list has %u words (it must be 2048: 11 bits each)",   // LA_LISTA_TIENE_PALABRAS_DEBEN
    "only %.1f bits (it must be 60 or more)",   // SOLO_BITS_DEBEN_SER_60_O_MAS
    "bits miscalculated: %.2f",   // BITS_MAL_CALCULADOS
    "it does not come out like Caballo.Puerta.Nube.Lento.Mar.27",   // NO_SALE_COMO_CABALLO_PUERTA_NUBE
    "it has something that is not a letter, digit or dot",   // LLEVA_ALGO_QUE_NO_ES_LETRA_CIFRA
    "with the \"easy\" mode it does not come out the same",   // CON_EL_MODO_FACIL_NO_SALE_IGUAL
    "the \"easy\" mode gives other bits",   // EL_MODO_FACIL_DA_OTROS_BITS
    "an unknown mode is not fixed",   // UN_MODO_DESCONOCIDO_NO_SE
    "it does not accept Caballo.Puerta.Nube.Lento.Mar.27",   // NO_DA_POR_BUENA_CABALLO_PUERTA
    "does not accept \"Horse.Door.Cloud.Slow.Sea.27\" (words from the English list)",   // NO_DA_POR_BUENA_HORSE_DOOR
    "the phrases do not use the word list of the chosen language",   // LAS_FRASES_NO_USAN_LA_LISTA_DEL
    "it accepts \"%s\"",   // DA_POR_BUENA
    "2048 words; 5 capitalized, dots and 2 digits = %.1f bits; only letters, digits and dots",   // N_2048_PALABRAS_5_CON_MAYUSCULA
    "the TRNG does not respond or goes out of range",   // EL_TRNG_NO_RESPONDE_O_SE_SALE
    "uneven distribution in [0, %lu) twice in a row: chi² = %.1f (limit %.1f)",   // REPARTO_DESIGUAL_EN_0_DOS_VECES
    "HOTP (RFC 4226) counter %u: %06lu",   // HOTP_RFC_4226_CONTADOR
    "could not calculate (HMAC)",   // NO_SE_PUDO_CALCULAR_HMAC
    "TOTP (RFC 6238) at t = %llu: %08lu %08lu %08lu",   // TOTP_RFC_6238_EN_T
    "HOTP 10 of 10 and TOTP 18 of 18 (SHA-1, SHA-256 and SHA-512)",   // HOTP_10_DE_10_Y_TOTP_18_DE_18
    "base32 \"%s\" does not give \"%s\"",   // BASE32_NO_DA
    "it accepts an invalid base32 (1, 0 or something after the =)",   // ACEPTA_UN_BASE32_QUE_NO_VALE_1_0
    "it checks the secrets wrongly (at least 80 bits)",   // COMPRUEBA_MAL_LOS_SECRETOS_AL
    "RFC 4648, with lowercase and spaces; secrets of 80 bits or more",   // RFC_4648_CON_MINUSCULAS_Y
    "stopped, it keeps counting: %lu ms",   // PARADO_SIGUE_CONTANDO_MS
    "laps or time wrong (%lu ms)",   // VUELTAS_O_TIEMPO_MAL_MS
    "resetting does not set it to zero",   // REINICIAR_NO_LO_DEJA_A_CERO
    "65.4 s is written \"%s\"",   // N_65_4_S_SE_ESCRIBE
    "1 h 2 min 3 s is written \"%s\"",   // N_1_H_2_MIN_3_S_SE_ESCRIBE
    "run, pause, laps and \"01:05.4\"",   // MARCHA_PAUSA_VUELTAS_Y_01_05_4
    "countdown wrong",   // CUENTA_ATRAS_MAL
    "paused, it keeps going down",   // EN_PAUSA_SIGUE_BAJANDO
    "it rings too early",   // SUENA_ANTES_DE_TIEMPO
    "it does not ring when it reaches zero",   // NO_SUENA_AL_LLEGAR_A_CERO
    "it alerts twice",   // AVISA_DOS_VECES
    "resetting does not go back to 5 s",   // REINICIAR_NO_VUELVE_A_5_S
    "it fails when millis() wraps around",   // FALLA_AL_DAR_LA_VUELTA_MILLIS
    "countdown, pause and a single alert on reaching zero",   // CUENTA_ATRAS_PAUSA_Y_UN_SOLO
    "Madrid Jun 21",   // MADRID_21_JUN
    "Madrid Dec 21",   // MADRID_21_DIC
    "Madrid Dec 5",   // MADRID_5_DIC
    "Ecuador Mar 20",   // ECUADOR_20_MAR
    "Sydney Jan 15",   // SIDNEY_15_ENE
    "%s: the sun does not rise",   // NO_SALE_EL_SOL
    "%s: sunrise %.1f and sunset %.1f min UTC (they should be %.1f and %.1f)",   // SALIDA_Y_PUESTA_MIN_UTC_DEBERIAN
    "Tromsø in December: the polar night is missing",   // TROMS_EN_DICIEMBRE_FALTA_LA
    "Tromsø in June: the midnight sun is missing",   // TROMS_EN_JUNIO_FALTA_EL_SOL_DE
    "Madrid Jun 21: 6:45 and 21:49 (summer time); polar night and midnight sun",   // MADRID_21_JUN_6_45_Y_21_49_HORA
    "battery percentage wrong (4.2 V = 100 %%, 3.8 V = 40 %%, 3.27 V = 0 %%)",   // PORCENTAJE_DE_BATERIA_MAL_4_2_V
    "the percentage goes down when the voltage goes up",   // EL_PORCENTAJE_BAJA_AL_SUBIR_LA
    "%llu bytes are written \"%s\" (it should be \"%s\")",   // BYTES_SE_ESCRIBEN_DEBERIA_SER
    "battery: 3.8 V = 40 %%; card: \"29.7 GB\"",   // BATERIA_3_7_V_30_TARJETA_29_7_GB
    "a 6-sided die gave %lu",   // UN_DADO_DE_6_DIO
    "loaded die twice in a row: chi² = %.1f (limit 20.5)",   // DADO_CARGADO_DOS_VECES_SEGUIDAS
    "a %lu-sided die gave %lu",   // UN_DADO_DE_DIO
    "the coin does not respond (TRNG)",   // LA_MONEDA_NO_RESPONDE_TRNG
    "rigged coin twice in a row: %d heads out of 4000",   // MONEDA_TRUCADA_DOS_VECES
    "6000 dice (chi² %.1f) and %d heads out of 4000",   // N_6000_DADOS_CHI_Y_CARAS_DE_4000
    "out of memory",   // SIN_MEMORIA
    "could not create %s",   // NO_SE_PUDO_CREAR
    "could not write %u bytes",   // NO_SE_PUDO_ESCRIBIR_BYTES
    "%u bytes take %ld (should be %llu)",   // BYTES_OCUPAN_DEBERIAN
    "%u bytes do not come back the same (%llu)",   // BYTES_NO_VUELVEN_IGUALES
    "%u sizes (from 0 to just over 3 blocks): encrypted in %u B blocks and back, byte by byte",   // TAMANOS_DE_0_A_3_BLOQUES_Y_PICO
    "could not write",   // NO_SE_PUDO_ESCRIBIR
    "unencrypted audio is visible on the card",   // SE_VE_AUDIO_SIN_CIFRAR_EN_LA
    "two files with the same audio come out identical (repeated nonce?)",   // DOS_ARCHIVOS_CON_EL_MISMO_AUDIO
    "not a single piece of the audio in plain text; the same audio twice comes out different (new salt and nonce)",   // NI_UN_TROZO_DEL_AUDIO_EN_CLARO
    "could not read",   // NO_SE_PUDO_LEER
    "a bit flipped in a block",   // UN_BIT_CAMBIADO_EN_UN_BLOQUE
    "the header changed (type)",   // LA_CABECERA_CAMBIADA_TIPO
    "the salt changed",   // LA_SAL_CAMBIADA
    "two blocks swapped",   // DOS_BLOQUES_CAMBIADOS_DE_SITIO
    "without the last block (truncated)",   // SIN_EL_ULTIMO_BLOQUE_CORTADO
    "without the last two blocks",   // SIN_LOS_DOS_ULTIMOS_BLOQUES
    "an extra repeated block",   // UN_BLOQUE_REPETIDO_DE_MAS
    "another DEK (another vault)",   // OTRA_DEK_OTRA_BOVEDA
    "cut in the middle of a block",   // CORTADO_A_MITAD_DE_UN_BLOQUE
    "could not write the copy",   // NO_SE_PUDO_ESCRIBIR_LA_COPIA
    "accepted: %s",   // SE_ACEPTO
    "9 tamperings rejected (flipped bit, header, salt, swapped blocks, truncated, extra, another DEK)",   // N_9_MANIPULACIONES_RECHAZADAS_BIT
    "could not write (a)",   // NO_SE_PUDO_ESCRIBIR_A
    "half-written: result %d, %llu bytes",   // A_MEDIAS_RESULTADO_BYTES
    "half-written: after closing it, it cannot be read in full (%llu, mark %u)",   // A_MEDIAS_TRAS_CERRARLO_NO_SE_LEE
    "recovering twice changes the file (%d)",   // RECUPERAR_DOS_VECES_CAMBIA_EL
    "could not write (c)",   // NO_SE_PUDO_ESCRIBIR_C
    "between blocks: %d, %llu",   // ENTRE_BLOQUES
    "could not write (d)",   // NO_SE_PUDO_ESCRIBIR_D
    "complete: %d, %llu",   // COMPLETO
    "could not write (e)",   // NO_SE_PUDO_ESCRIBIR_E
    "could not damage (e)",   // NO_SE_PUDO_DANAR_E
    "damaged block: %d, %llu",   // BLOQUE_DANADO
    "could not write (f)",   // NO_SE_PUDO_ESCRIBIR_F
    "half a header: %d",   // MEDIA_CABECERA
    "no file: %d",   // SIN_ARCHIVO
    "could not write (h)",   // NO_SE_PUDO_ESCRIBIR_H
    "from another vault: %d, %llu",   // DE_OTRA_BOVEDA
    "half-written, between blocks, complete, damaged block, no header, no file, from another vault: what decrypts is kept, plus a new final block",   // A_MEDIAS_ENTRE_BLOQUES_COMPLETO
    "could not overwrite (%u %%)",   // NO_SE_PUDO_SOBRESCRIBIR
    "after overwriting, not everything is zero (or the size changed)",   // TRAS_SOBRESCRIBIR_NO_TODO_ES
    "if the card fails once while overwriting a long one, it does not repeat that piece (not everything ends up zero)",   // SOBRE_FALLA_NO_REPITE
    "with the card always failing while overwriting, it does not say so or does not delete the file",   // SOBRE_FALLA_SIEMPRE
    "could not write (2)",   // NO_SE_PUDO_ESCRIBIR_2
    "secure deletion does not remove it",   // EL_BORRADO_SEGURO_NO_LO_QUITA
    "deleting what is no longer there should succeed",   // BORRAR_LO_QUE_YA_NO_ESTA_DEBERIA
    "touches something outside /carpeta_segura",   // TOCA_ALGO_FUERA_DE_CARPETA
    "%ld bytes overwritten with zeros (checked) and deleted; nothing outside /carpeta_segura is touched",   // BYTES_SOBRESCRITOS_CON_CEROS
    "1 s of audio: byte %u is %02X (should be %02X)",   // N_1_S_DE_AUDIO_EL_BYTE_ES_DEBERIA
    "2 h: wrong sizes (%u, %u)",   // N_2_H_TAMANOS_MAL
    "RIFF/WAVE PCM 16-bit mono 16 kHz, byte by byte; 2 h = %u bytes",   // RIFF_WAVE_PCM_16_BITS_MONO_16
    "does not open (%u bytes)",   // NO_SE_ABRE_BYTES
    "the .wav does not come out right (%d chunks, %llu bytes, error %d)",   // EL_WAV_NO_SALE_BIEN_TROZOS_BYTES
    "could not alter",   // NO_SE_PUDO_ALTERAR
    "with an altered block it does not stop in time (%d chunks)",   // CON_UN_BLOQUE_ALTERADO_NO_SE
    "opens one that does not exist",   // ABRE_UNA_QUE_NO_EXISTE
    "header and 3 blocks decrypted one at a time, byte by byte; with an altered block it stops there",   // CABECERA_Y_3_BLOQUES_DESCIFRADOS
    "the limit is not 2 hours (or the copy to play at once is not 2 minutes)",   // EL_LIMITE_NO_ES_DE_2_HORAS
    "with %llu bytes free: %u s (should be %u)",   // CON_BYTES_LIBRES_S_DEBERIAN
    "the tags take more than calculated",   // LAS_ETIQUETAS_OCUPAN_MAS_DE_LO
    "1:59 gives \"%s\"",   // N_1_59_SALE
    "2:00 gives \"%s\"",   // N_2_00_SALE
    "2:00:00 gives \"%s\"",   // N_2_00_00_SALE
    "5:00 gives \"%s\"",   // N_5_00_SALE
    "wrong durations",   // DURACIONES_MAL
    "2 h at most (%u bytes); with little space, only what fits, leaving %u MB free; less than %u s: it does not start",   // N_2_H_COMO_MUCHO_BYTES_CON_POCO
    "the DC offset is not removed (%u left)",   // LA_CONTINUA_NO_SE_QUITA_QUEDA
    "a single channel: peak %u",   // UN_SOLO_CANAL_PICO
    "clipped: %d (should be 32767)",   // SATURADO_DEBERIA_32767
    "when clipping it wraps around (sample %d = %d)",   // AL_SATURAR_DA_LA_VUELTA_MUESTRA
    "volume %u does not go up",   // EL_VOLUMEN_NO_SUBE
    "volume 0 is not silence",   // VOLUMEN_0_NO_ES_SILENCIO
    "maximum volume wrong",   // VOLUMEN_MAXIMO_MAL
    "in the same buffer, wrong",   // EN_EL_MISMO_BUFER_MAL
    "microphone sensitivities wrong",   // SENSIBILIDADES_DEL_MICROFONO_MAL
    "no DC offset, one channel or both, without going past 16 bits; volume from 0 (silence) to %u",   // SIN_CONTINUA_UN_CANAL_O_LOS_DOS
    "a %.0f Hz tone (10000) comes out at %d (it should be between %d and %d)",   // UN_TONO_DE_HZ_10000_SALE_CON
    "10 Hz → %d, 50 Hz → %d, 100 Hz → %d, 150 Hz → %d, 1 kHz → %d (of 10000): removes the low end, keeps the voice",   // N_10_HZ_50_HZ_100_HZ_150_HZ_1_KHZ
    "a %.0f Hz tone with its notch comes out at %d (without it, %d): not removed",   // UN_TONO_DE_HZ_CON_SU_MUESCA_SALE
    "the %.0f Hz notch lowers a %.0f Hz tone by %.1f dB (should be less than 1)",   // LA_MUESCA_DE_HZ_BAJA_UN_TONO_DE
    "with two notches (1000 and 3000 Hz) one does not remove its tone",   // CON_DOS_MUESCAS_1000_Y_3000_HZ
    "without a notch (0, 100 or 8000 Hz) the %.0f Hz tone changes",   // SIN_MUESCA_0_100_U_8000_HZ_EL
    "200, 1000, 2500 and 6000 Hz: their tone (10000) stays at %d or less; an octave away it loses %.2f dB at most; two at once, OK",   // N_200_1000_2500_Y_6000_HZ_SU_TONO
    "does not calculate the spectrum",   // NO_CALCULA_EL_ESPECTRO
    "with only noise it sees a tone",   // CON_SOLO_RUIDO_VE_UN_TONO
    "does not find a steady 1234.5 Hz tone",   // NO_HALLA_UN_TONO_FIJO_DE_1234_5
    " (finds %.1f Hz, %.1f dB)",   // HALLA_HZ_DB
    "its notch does not remove it",   // SU_MUESCA_NO_LO_QUITA
    " (stands out %.1f dB; before %.1f)",   // SOBRESALE_DB_ANTES
    "with two tones (700 and 4321 Hz) it does not find them correctly",   // CON_DOS_TONOS_700_Y_4321_HZ_NO
    " (finds %u: %.0f and %.0f Hz)",   // HALLA_Y_HZ
    "a tone that does not last (only 1 s) counts as hum",   // UN_TONO_QUE_NO_SIGUE_SOLO_1_S
    "noise only: nothing; 1234.5 Hz: found at %.1f Hz (stands out %.0f dB, and with its notch %.1f); two tones, OK; one that changes, no",   // SOLO_RUIDO_NADA_1234_5_HZ_LO
    "with no data it should give 0",   // SIN_DATOS_DEBERIA_DAR_0
    "quiet voice with knocks: level %u (should be ~1020-1300)",   // VOZ_FLOJA_CON_GOLPES_NIVEL
    "level %u: gain %u (should be %u)",   // NIVEL_GANANCIA_DEBERIA
    "the gain is not applied correctly",   // LA_GANANCIA_NO_SE_APLICA_BIEN
    "quiet voice → level %u, gain ×%u (at most ×8, never lowers it); isolated knocks do not count",   // VOZ_FLOJA_NIVEL_GANANCIA_COMO
    "accepts an empty copy",   // ACEPTA_UNA_COPIA_VACIA
    "the copy accepts one longer than 2 min",   // ACEPTA_UNA_DE_MAS_DE_2_MIN
    "does not get ready",   // NO_SE_PREPARA
    "wrong blocks",   // BLOQUES_MAL
    "nothing is there at the start",   // AL_EMPEZAR_NO_ESTA_NADA
    "does not decrypt first what is about to play",   // NO_DESCIFRA_PRIMERO_LO_QUE_VA_A
    "is not taken as complete",   // NO_SE_DA_POR_ENTERA
    "complete: cannot be played in one go",   // ENTERA_NO_SE_PUEDE_OIR_DE_UN
    "the end, wrong",   // EL_FINAL_MAL
    "does not respect the maximum",   // NO_RESPETA_EL_MAXIMO
    "goes past a block not yet decrypted",   // PASA_POR_ENCIMA_DE_UN_BLOQUE_SIN
    "gives sound from a block not yet decrypted",   // DA_SONIDO_DE_UN_BLOQUE_SIN
    "at the end it does not go back for what is missing",   // AL_FINAL_NO_VUELVE_A_POR_LO_QUE
    "with an exact multiple of the block, the empty last block does not count",   // CON_UN_MULTIPLO_DEL_BLOQUE_EL
    "first the block being played and the following ones, then the earlier ones; only what is already decrypted is heard",   // PRIMERO_EL_BLOQUE_QUE_SUENA_Y
    "no memory for the copy",   // SIN_MEMORIA_PARA_LA_COPIA
    "does not finish filling (%d, %u blocks)",   // NO_TERMINA_DE_LLENARSE_BLOQUES
    "what was decrypted in the copy is not the recorded audio",   // LO_DESCIFRADO_EN_LA_COPIA_NO_ES
    "with an altered block it does not stop there (%d, %d steps)",   // CON_UN_BLOQUE_ALTERADO_NO_SE_2
    "fills a copy of a different size",   // LLENA_UNA_COPIA_DE_OTRO_TAMANO
    "6 blocks in the order 3-4-5-0-1-2 (what is playing first), every byte right; with an altered block it stops there and it is not heard",   // N_6_BLOQUES_EN_ORDEN_3_4_5_0_1_2
    "block %lu could not be written even on the 2nd try: the card keeps failing (not a one-off)",   // EL_BLOQUE_NO_SE_PUDO_ESCRIBIR_NI
    "could not close the file (sync)",   // NO_SE_PUDO_CERRAR_EL_ARCHIVO
    "could not read in chunks",   // NO_SE_PUDO_LEER_POR_TROZOS
    "%lu bytes read are not the ones written",   // BYTES_LEIDOS_NO_SON_LOS_ESCRITOS
    "at the end of the file it reads too much or too little",   // AL_FINAL_DEL_ARCHIVO_LEE_DE_MAS
    "writing in the middle or truncating does not work",   // ESCRIBIR_EN_MEDIO_O_RECORTAR_NO
    "reads at %lu KB/s (200 are needed to play without stutter)",   // LEE_A_KB_S_HACEN_FALTA_200_PARA
    "writes at %lu KB/s (40 are needed to record)",   // ESCRIBE_A_KB_S_HACEN_FALTA_40
    "256 KB in 8 KB blocks: reads at %lu KB/s and writes at %lu KB/s; every byte in place%s",   // N_256_KB_POR_BLOQUES_DE_8_KB_LEE_A
    " (a one-off card failure: OK on the 2nd try)",   // UN_FALLO_PUNTUAL_DE_LA_TARJETA_A
    "256 KB in 8 KB blocks, out of order: every byte in place; end, writing in the middle and truncating%s",   // N_256_KB_POR_BLOQUES_DE_8_KB_EN
    " (a one-off failure: OK on the 2nd try)",   // UN_FALLO_PUNTUAL_A_LA_2_BIEN
    "with a partial failure, %s (repeated %lu, %lu bytes, %lu wrong)",   // CON_UN_FALLO_A_MEDIAS_REPETIDAS
    "the file is not exact",   // EL_ARCHIVO_NO_QUEDA_EXACTO
    "with two failures in a row it does not report the error",   // CON_DOS_FALLOS_SEGUIDOS_NO_AVISA
    "after two failures in a row, what was there before is lost (%ld bytes left)",   // TRAS_DOS_FALLOS_SEGUIDOS_SE
    "simulated failures: a partial one is repeated (exact file); two in a row report the error without losing what was there before",   // FALLOS_SIMULADOS_UNO_A_MEDIAS_SE
    "accepts a capacity that is not a power of 2",   // ACEPTA_UNA_CAPACIDAD_QUE_NO_ES
    "fuller than its capacity",   // MAS_LLENO_QUE_SU_CAPACIDAD
    "comes out of order on round %d",   // SALE_DESORDENADO_EN_LA_VUELTA
    "full: accepts too much",   // LLENO_ACEPTA_DE_MAS
    "empty: gives too much",   // VACIO_DA_DE_MAS
    "%u bytes in order, with the counters wrapping around; full and empty",   // BYTES_EN_ORDEN_CON_LA_VUELTA_DE
    "with time: \"%s\"",   // CON_HORA
    "without time: \"%s\"",   // SIN_HORA
    "the recordings index does not come back the same",   // EL_INDICE_DE_GRABACIONES_NO
    "an older recording (without level) is not read correctly",   // UNA_GRABACION_DE_ANTES_SIN_NIVEL
    "\"Recording Dec 7 18:05\", or \"Recording 3\" without time; the encrypted index (name, date, duration, state, level) there and back",   // GRABACION_7_DIC_18_05_O
    "could not delete %s",   // NO_SE_PUDO_BORRAR_2
    "test folder deleted",   // CARPETA_DE_PRUEBA_BORRADA
    "network name: \"%s\"",   // NOMBRE_DE_LA_RED
    "Wi-Fi key badly formed",   // CLAVE_DEL_WI_FI_MAL_FORMADA
    "web password badly formed",   // CONTRASENA_WEB_MAL_FORMADA
    "does not accept \"%s\"",   // NO_ACEPTA
    "0/1/8 are not accepted in place of o/l/b",   // N_0_1_8_NO_VALEN_POR_O_L_B
    "accepts \"%s\"",   // ACEPTA
    "network, Wi-Fi key (5 words, 61 bits) and web password (80 bits) well formed",   // RED_WI_FI_WPA2_100_BITS_Y
    "code: \"%s\"",   // CODIGO_2
    "code (all ones): \"%s\"",   // CODIGO_TODO_UNOS
    "the random generator does not respond",   // EL_GENERADOR_ALEATORIO_NO
    "round trip wrong",   // IDA_Y_VUELTA_MAL
    "accepts padding bits",   // ACEPTA_BITS_DE_RELLENO
    "accepts a mistyped code",   // ACEPTA_UN_CODIGO_MAL_ESCRITO
    "128 bits in 26 letters, round trip (50 at random)",   // N_128_BITS_EN_26_LETRAS_IDA_Y
    "Wi-Fi QR: \"%s\"",   // QR_DEL_WI_FI
    "Wi-Fi QR: does not escape ; , : \" \\",   // QR_DEL_WI_FI_NO_ESCAPA
    "the longest Wi-Fi key does not fit in the QR",   // LA_CLAVE_MAS_LARGA_NO_CABE_QR
    "does not warn when it does not fit",   // NO_AVISA_SI_NO_CABE
    "page QR (https): \"%s\"",   // QR_DE_LA_PAGINA_HTTPS
    "page QR (http): \"%s\"",   // QR_DE_LA_PAGINA_HTTP
    "the address to type by hand is not the right one",   // LA_DIRECCION_PARA_ESCRIBIR_A
    "Wi-Fi %u and page %u characters with http (one more with https; the code, after #: does not travel in the request)",   // WI_FI_Y_PAGINA_CARACTERES_CON
    "\"%s\" does not come back",   // NO_VUELVE
    "500 random bytes do not come back the same",   // N_500_BYTES_AL_AZAR_NO_VUELVEN
    "the 7 vectors of RFC 4648 and 500 random bytes",   // LOS_7_VECTORES_DE_LA_RFC_4648_Y
    "does not read a good header",   // NO_LEE_UNA_CABECERA_BUENA
    "does not allow spaces",   // NO_ADMITE_ESPACIOS
    "128 bits in hexadecimal; no cookies (no CSRF)",   // N_128_BITS_EN_HEXADECIMAL_NADA_DE
    "without opening it does not give \"none\"",   // SIN_ABRIR_NO_DA_NINGUNA
    "accepts another code",   // ACEPTA_OTRO_CODIGO
    "expires before 5 min",   // CADUCA_ANTES_DE_5_MIN
    "using it does not renew the 5 min",   // USARLA_NO_RENUEVA_LOS_5_MIN
    "expires early (renewed)",   // CADUCA_ANTES_RENOVADA
    "does not expire after 5 min",   // NO_CADUCA_A_LOS_5_MIN
    "after expiring it is still open",   // TRAS_CADUCAR_SIGUE_ABIERTA
    "the code is not erased when it expires",   // EL_CODIGO_NO_SE_BORRA_AL_CADUCAR
    "\"Log out\" does not close it",   // SALIR_NO_LA_CIERRA
    "5 min without use (each request renews them), also when millis() wraps around",   // N_5_MIN_SIN_USO_CADA_PETICION_LOS
    "turns off before 10 min",   // SE_APAGA_ANTES_DE_10_MIN
    "does not turn off after 10 min without use",   // NO_SE_APAGA_A_LOS_10_MIN_SIN_USO
    "turns off before 30 min",   // SE_APAGA_ANTES_DE_30_MIN
    "goes past 30 min",   // PASA_DE_30_MIN
    "time left (at the start)",   // TIEMPO_QUE_QUEDA_AL_EMPEZAR
    "time left (at the end)",   // TIEMPO_QUE_QUEDA_AL_FINAL
    "10 min without use and 30 min at most (also when millis() wraps around)",   // N_10_MIN_SIN_USO_Y_30_MIN_COMO
    "in 4 lines: %d line breaks",   // EN_4_LINEAS_SALTOS
    "SHA-256 in 32 AB:CD pairs, as the browser shows it (4 lines on the screen)",   // SHA_256_EN_32_PARES_AB_CD_COMO
    "create: %d",   // CREAR
    "list: %d",   // LISTA
    "list wrong (order or colors)",   // LISTA_MAL_ORDEN_O_COLORES
    "the list carries the whole text",   // LA_LISTA_LLEVA_EL_TEXTO_ENTERO
    "view: %d",   // VER
    "accepts an empty note",   // ACEPTA_UNA_NOTA_VACIA
    "accepts 4001 letters (%d)",   // ACEPTA_4001_LETRAS
    "broken JSON: %d",   // JSON_ROTO
    "changes one that does not exist",   // CAMBIA_UNA_QUE_NO_EXISTE
    "view of a nonexistent one",   // VER_INEXISTENTE
    "change: %d",   // CAMBIAR
    "the change does not stick (or color 9 is accepted)",   // EL_CAMBIO_NO_QUEDA_O_EL_COLOR_9
    "delete: %d",   // BORRAR_2
    "nonexistent path: %d",   // RUTA_INEXISTENTE
    "create, list (in order and without the text), view, change, delete and 6 errors",   // CREAR_LISTA_EN_ORDEN_Y_SIN_EL
    "allows repeating the username (%d)",   // DEJA_REPETIR_EL_USUARIO
    "accepts it without a website",   // ACEPTA_SIN_WEB
    "accepts it without username or password",   // ACEPTA_SIN_USUARIO_NI_CONTRASENA
    "the list carries passwords!",   // LA_LISTA_LLEVA_CONTRASENAS
    "does not group by website",   // NO_AGRUPA_POR_WEB
    "the change does not stick",   // EL_CAMBIO_NO_QUEDA
    "when changed from the web, the old one does not go to \"Old passwords\"",   // AL_CAMBIARLA_DESDE_LA_WEB_LA
    "create, no repeated username, list grouped WITHOUT passwords, view, change (the old one, to the history) and delete",   // CREAR_SIN_REPETIR_USUARIO_LISTA
    "add file",   // ANADIR_ARCHIVO
    "%s does not ask to save (%d)",   // NO_PIDE_GUARDAR
    "undoing %s does not leave it the same",   // DESHACER_NO_LO_DEJA_IGUAL
    "add file 2",   // ANADIR_ARCHIVO_2
    "undo a new file",   // DESHACER_UN_ARCHIVO_NUEVO
    "the 9 possible changes leave the database identical again (SHA-256)",   // LOS_9_CAMBIOS_POSIBLES_VUELVEN_A
    "header (the BOM mark?)",   // CABECERA_LA_MARCA_BOM
    "quotes, commas or line breaks inside a field",   // COMILLAS_COMAS_O_SALTOS_DE_LINEA
    "blank line or empty field at the end",   // LINEA_EN_BLANCO_O_CAMPO_VACIO_AL
    "last row without a line break",   // ULTIMA_FILA_SIN_SALTO
    "reads too much",   // LEE_DE_MAS
    "does not notice an unclosed quote",   // NO_VE_UNAS_COMILLAS_SIN_CERRAR
    "\"a,b,\" at the end: %u fields",   // A_B_AL_FINAL_CAMPOS
    "BOM, \\r\\n, quotes with commas, \"\" and line breaks, empty rows and a truncated file",   // BOM_R_N_COMILLAS_CON_COMAS_Y
    "import: %d",   // IMPORTAR
    "summary: %d rows, %d new, %d repeated, %d different, %d empty, %d long",   // RESUMEN_FILAS_NUEVAS_REPETIDAS
    "adds too many or warnings are missing",   // ANADE_DE_MAS_O_FALTAN_AVISOS
    "the fields of a row are not right",   // LOS_CAMPOS_DE_UNA_FILA_NO_QUEDAN
    "the name is not saved",   // EL_NOMBRE_NO_SE_GUARDA
    "it overwrote a password that was already there!",   // HA_PISADO_UNA_CONTRASENA_QUE_YA
    "imports twice",   // IMPORTA_DOS_VECES
    "accepts a CSV that is not from Google",   // ACEPTA_UN_CSV_QUE_NO_ES_DE
    "accepts a truncated CSV",   // ACEPTA_UN_CSV_CORTADO
    "a bad CSV changes the vault",   // UN_CSV_MALO_CAMBIA_LA_BOVEDA
    "the Firefox header is not accepted",   // LA_CABECERA_DE_FIREFOX_NO_VALE
    "2 new, 1 repeated, 2 with another password (untouched), 1 empty and 1 too long",   // N_2_NUEVAS_1_REPETIDA_2_CON_OTRA
    "a new password from the web is not \"mine\"",   // UNA_CONTRASENA_NUEVA_DESDE_LA
    "import: %d new and %d repeated (they should be 2 and 1)",   // IMPORTAR_NUEVAS_Y_REPETIDAS
    "what was imported does not go to \"Google\", or what was already in \"Mine\" is repeated",   // LO_IMPORTADO_NO_VA_A_GOOGLE_O_LO
    "importing again: %d new, %d repeated and %d changed (they should be 1, 2 and 1)",   // IMPORTAR_OTRA_VEZ_NUEVAS
    "when importing again, it repeats or overwrites passwords",   // AL_IMPORTAR_OTRA_VEZ_REPITE_O
    "the web list does not separate the two groups",   // LA_LISTA_DE_LA_WEB_NO_SEPARA_LOS
    "when edited, a Google one changes group",   // AL_EDITARLA_UNA_DE_GOOGLE_CAMBIA
    "\"Move to My passwords\" does not work",   // PASAR_A_MIS_CONTRASENAS_NO
    "\"Delete all Google ones\" touches mine or leaves some from Google",   // BORRAR_TODAS_LAS_DE_GOOGLE_TOCA
    "undoing the deletion does not leave everything the same",   // DESHACER_EL_BORRADO_NO_LO_DEJA
    "imports to \"Google\" with no repeats (not even \"Mine\" ones); reimporting adds only new ones; editing keeps the group; \"Move to My passwords\"; delete and undo",   // IMPORTA_A_GOOGLE_SIN_REPETIR
    "the default options do not reach the browser correctly (%d)",   // LAS_OPCIONES_DE_POR_DEFECTO_NO
    "does not generate (%d): %s",   // NO_GENERA
    "with 16, abc, 123, \"- _\" and no look-alikes, one comes out that is not valid (%u characters)",   // CON_16_ABC_123_Y_SIN_PARECIDOS
    "the browser's options are not remembered in the vault",   // LAS_OPCIONES_DEL_NAVEGADOR_NO_SE
    "the same one comes out twice in a row",   // DOS_VECES_SEGUIDAS_SALE_LA_MISMA
    "with \"My own\" = \"a!?b 1\" it does not give only ! and ? (%d)",   // CON_LOS_MIOS_A_B_1_NO_SALEN_SOLO
    "My own",   // LOS_MIOS
    "\"My own\" without valid symbols does not warn (%d)",   // LOS_MIOS_SIN_SIGNOS_VALIDOS_NO
    "accepts broken data (%d)",   // ACEPTA_DATOS_ROTOS
    "a length of 500 (or without letters or numbers) is not corrected",   // UN_LARGO_DE_500_O_SIN_LETRAS_NI
    "generating saved something in the passwords!",   // GENERAR_HA_GUARDADO_ALGO_EN_LAS
    "16 with abc, 123 and - _ (no look-alikes), always different; \"My own\" = !?; the options are remembered",   // N_16_CON_ABC_123_Y_SIN_PARECIDOS
    "does not read a good upload (%s)",   // NO_LEE_UNA_SUBIDA_BUENA
    "accepts a bad upload",   // ACEPTA_UNA_SUBIDA_MALA
    "64 KB limit wrong",   // LIMITE_DE_64_KB_MAL
    "does not add it to the index",   // NO_ANADE_AL_INDICE
    "accepts an odd id",   // ACEPTA_UN_ID_RARO
    "list wrong (order, size, or it shows the card id)",   // LISTA_MAL_ORDEN_TAMANO_O_ENSENA
    "delete: does not say which file to remove from the card",   // BORRAR_NO_DICE_QUE_ARCHIVO
    "Content-Disposition: %s",   // CONTENT_DISPOSITION
    "name, .txt/.md/.csv, 64 KB, UTF-8 without zeros; index in order and without the card id",   // NOMBRE_TXT_MD_CSV_64_KB_UTF_8
    "list wrong (%d, %u): does the one being recorded show up?",   // LISTA_MAL_SALE_LA_QUE_SE_ESTA
    "order, duration, \"recovered\" wrong, or it shows the card id",   // ORDEN_DURACION_RECUPERADA_MAL_O
    "Content-Disposition of the .wav: %s",   // CONTENT_DISPOSITION_DEL_WAV
    "the newest first, with its duration; without the ones being recorded or the card id",   // LA_MAS_NUEVA_PRIMERO_CON_SU
    "add",   // ANADIR
    "a new vault does not start on http",   // UNA_BOVEDA_NUEVA_NO_EMPIEZA_EN
    "round trip wrong (%d)",   // IDA_Y_VUELTA_MAL_2
    "going back to http is not saved correctly",   // VOLVER_A_HTTP_NO_SE_GUARDA_BIEN
    "accepts an odd or repeated file id, or a certificate that is not base64",   // ACEPTA_UN_ID_DE_ARCHIVO_RARO_O
    "does not read version 3",   // NO_LEE_LA_VERSION_3
    "opens a newer version",   // ABRE_UNA_VERSION_MAS_NUEVA
    "version 3 does not start on http",   // LA_VERSION_3_NO_EMPIEZA_EN_HTTP
    "version %d: files, certificate and http/https round trip; reads 3; does not open %d",   // VERSION_ARCHIVOS_CERTIFICADO_Y
    "does not read the web password (with capitals, spaces and hyphens)",   // NO_LEE_LA_CONTRASENA_WEB_CON
    "accepts a password without the format (or leaves something written)",   // DA_POR_BUENA_UNA_CONTRASENA_SIN
    "does not read the QR code",   // NO_LEE_EL_CODIGO_DEL_QR
    "accepts a truncated QR code",   // ACEPTA_UN_CODIGO_QR_CORTADO
    "does not reject \"%s\"",   // NO_RECHAZA
    "login response wrong: %.80s",   // RESPUESTA_AL_ENTRAR_MAL
    "(nothing)",   // NADA
    "2 of 10",   // N_2_DE_10
    "response to a failure wrong",   // RESPUESTA_A_UN_FALLO_MAL
    "the 4.2 s wait does not come out as 5 s",   // LA_ESPERA_DE_4_2_S_NO_SALE_COMO
    "the 15 min wait does not come out in minutes",   // LA_ESPERA_DE_15_MIN_NO_SALE_EN
    "password and QR code read; 6 odd bodies rejected; responses 200, 401 and 429",   // CONTRASENA_Y_CODIGO_QR_LEIDOS_6
    "the page, its code or its style is missing",   // FALTA_LA_PAGINA_SU_CODIGO_O_SU
    "serves something that is not from the page",   // SIRVE_ALGO_QUE_NO_ES_DE_LA
    "tag %s not closed",   // ETIQUETA_SIN_CERRAR
    "a %s without autocomplete=\"off\" (position %u)",   // UN_SIN_AUTOCOMPLETE_OFF_POSICION
    "%s is missing",   // FALTA
    "the page contains \"%s\"",   // LA_PAGINA_LLEVA
    "the code uses \"%s\"",   // EL_CODIGO_USA
    "the requests do not go with no-store and without credentials",   // LAS_PETICIONES_NO_VAN_CON_NO
    "%d fields with autocomplete off; 3 hidden passwords; no forms, inline code or storage (%u + %u + %u bytes)",   // CAMPOS_CON_AUTOCOMPLETADO
    "only %d fields: has the page changed?",   // SOLO_CAMPOS_HA_CAMBIADO_LA
    "no connection (socket, errno %d)",   // SIN_CONEXION_SOCKET_ERRNO
    "does not connect over http (errno %d)",   // NO_CONECTA_POR_HTTP_ERRNO
    "no memory for the connection",   // SIN_MEMORIA_PARA_LA_CONEXION
    "does not connect over HTTPS (mbedTLS -0x%04X, verification 0x%X)",   // NO_CONECTA_POR_HTTPS_MBEDTLS_0X
    "headers too long",   // CABECERAS_DEMASIADO_LARGAS
    "the T-Deck closed the connection",   // EL_T_DECK_CERRO_LA_CONEXION
    "read error (%d)",   // ERROR_AL_LEER
    "response without Content-Length",   // RESPUESTA_SIN_CONTENT_LENGTH
    "odd Content-Length",   // CONTENT_LENGTH_RARO
    "no memory for the response",   // SIN_MEMORIA_PARA_LA_RESPUESTA_2
    "no response in 60 s",   // SIN_RESPUESTA_EN_60_S
    "no browser",   // SIN_NAVEGADOR
    "no response: %s",   // SIN_RESPUESTA
    "there is no memory for the test browser",   // NO_HAY_MEMORIA_PARA_EL_NAVEGADOR
    "the certificate does not come out in PEM",   // NO_SALE_EL_CERTIFICADO_EN_PEM
    "could not launch the test browser (internal RAM)",   // NO_SE_PUDO_LANZAR_EL_NAVEGADOR
    "there is no memory",   // NO_HAY_MEMORIA
    "could not create the certificate",   // NO_SE_PUDO_CREAR_EL_CERTIFICADO
    "could not create the second one",   // NO_SE_PUDO_CREAR_EL_SEGUNDO
    "two identical certificates!",   // DOS_CERTIFICADOS_IGUALES
    "accepts a key that is not its certificate's",   // ACEPTA_UNA_CLAVE_QUE_NO_ES_LA_DE
    "does not come out in PEM",   // NO_SALE_EN_PEM
    "not valid for %s (mbedTLS -0x%04X, 0x%X)",   // NO_SE_VALIDA_PARA_MBEDTLS_0X_0X
    "it is also valid for another address!",   // SE_VALIDA_TAMBIEN_PARA_OTRA
    "does not come back the same from the database (base64)",   // NO_VUELVE_IGUAL_DE_LA_BASE_DE
    "P-256 for %s (%u bytes; created in %u ms); two different ones; it validates itself and is not valid for another address",   // P_256_PARA_BYTES_CREADO_EN_MS
    "the Wi-Fi or the generator were already on",   // EL_WI_FI_O_EL_GENERADOR_YA
    "the Wi-Fi is busy (weather or time): try again in a moment",   // EL_WI_FI_ESTA_OCUPADO_TIEMPO_U
    "could not seed the generator with the TRNG",   // NO_SE_PUDO_SEMBRAR_EL_GENERADOR
    "with the radio on it gives no bytes (or gives the same ones twice)",   // CON_LA_RADIO_ENCENDIDA_NO_DA
    "with the radio on and without the generator it keeps giving bytes!",   // CON_LA_RADIO_ENCENDIDA_Y_SIN_EL
    "when the radio turns off, the TRNG does not come back",   // AL_APAGAR_LA_RADIO_EL_TRNG_NO
    "the generator is still armed",   // EL_GENERADOR_SIGUE_ARMADO
    "seeded with the TRNG before the radio; with the radio on it gives new bytes; disarmed, it refuses; afterwards the TRNG comes back",   // SEMBRADO_CON_EL_TRNG_ANTES_DE_LA
    "mbedTLS memory has not gone back to internal RAM",   // LA_MEMORIA_DE_MBEDTLS_NO_HA
    "after turning off, an mbedTLS HMAC fails (mbedTLS -0x%04X)",   // TRAS_APAGAR_UN_HMAC_DE_MBEDTLS
    "half turned on (generator %d, radio %d, server %d)",   // ENCENDIDO_A_MEDIAS_GENERADOR
    "the certificate was not saved in the (test) vault",   // EL_CERTIFICADO_NO_SE_GUARDO_EN
    "mbedTLS memory does not go where it should (large ones to PSRAM: %d)",   // LA_MEMORIA_DE_MBEDTLS_NO_VA
    "; large mbedTLS buffers in PSRAM",   // BUFERES_GRANDES_DE_MBEDTLS_EN_LA
    "the page: %s",   // LA_PAGINA
    "the page does not arrive complete",   // LA_PAGINA_NO_LLEGA_ENTERA
    "%s is missing: %s",   // FALTA_2
    "the security policy (CSP) is missing",   // FALTA_LA_POLITICA_DE_SEGURIDAD
    "/nada does not give 404: %s",   // NADA_NO_DA_404
    "over HTTPS with the certificate validated; %u bytes; no-store, CSP, nosniff, no Referer, no frames",   // POR_HTTPS_CON_EL_CERTIFICADO
    "without a code: %s",   // SIN_CODIGO
    "with a made-up code: %s",   // CON_UN_CODIGO_INVENTADO
    "saving without logging in: %s",   // GUARDAR_SIN_ENTRAR
    "without logging in, neither reading nor saving: 401",   // SIN_ENTRAR_NI_LEER_NI_GUARDAR
    "wrong password: %s",   // CONTRASENA_MAL
    "does not make you wait after the failure: %s",   // NO_HACE_ESPERAR_TRAS_EL_FALLO
    "the wait counted as another attempt",   // LA_ESPERA_CONTO_COMO_OTRO
    "your NVS counter has changed!",   // HA_CAMBIADO_TU_CONTADOR_DE_LA
    "401 with \"failed attempts: 1\"; the next attempt, 429 (wait %u ms); your counter does not change",   // N_401_CON_FALLOS_1_EL_SIGUIENTE
    "there is no QR code",   // NO_HAY_CODIGO_QR
    "with the QR: %s",   // CON_EL_QR
    "logged in, /api/estado: %s",   // DENTRO_API_ESTADO
    "the QR code works twice! (%d)",   // EL_CODIGO_QR_VALE_DOS_VECES
    "the screen does not show a new code",   // LA_PANTALLA_NO_ENSENA_UN_CODIGO
    "logs in with the code; used again, 401; a new one appears on the screen",   // ENTRA_CON_EL_CODIGO_USADO_OTRA
    "with the web password: %s",   // CON_LA_CONTRASENA_WEB
    "the previous session is still valid: %s",   // LA_SESION_DE_ANTES_SIGUE
    "logged in: %s",   // DENTRO
    "logging in correctly does not reset the failed attempts to 0",   // ENTRAR_BIEN_NO_PONE_LOS_FALLOS_A
    "logs in (PBKDF2 in the background task); one session at a time: the previous one is no longer valid",   // ENTRA_PBKDF2_EN_LA_TAREA_DE
    "create: %s",   // CREAR_2
    "the list: %s",   // LA_LISTA
    "view: %s",   // VER_2
    "change: %s",   // CAMBIAR_2
    "the changed note is not on the T-Deck",   // EN_EL_T_DECK_NO_ESTA_LA_NOTA
    "the note is unencrypted on the card (or cannot be read)!",   // LA_NOTA_ESTA_SIN_CIFRAR_EN_LA
    "delete: %s",   // BORRAR_3
    "the note that stays: %s",   // LA_NOTA_QUE_SE_QUEDA
    "create, list (without the text), view, change and delete; saved encrypted on the card",   // CREAR_LISTA_SIN_EL_TEXTO_VER
    "a repeated one does not give 409: %s",   // REPETIDA_NO_DA_409
    "the list (does it carry the password?): %s",   // LA_LISTA_LLEVA_LA_CONTRASENA
    "the password is unencrypted on the card (or cannot be read)!",   // LA_CONTRASENA_ESTA_SIN_CIFRAR_EN
    "create, repeated (409), list WITHOUT passwords and view; encrypted on the card",   // CREAR_REPETIDA_409_LISTA_SIN
    "accepts an .exe: %s",   // ACEPTA_UN_EXE
    "upload: %s",   // SUBIR
    "it is not in the index",   // NO_ESTA_EN_EL_INDICE
    "it is not on the card",   // NO_ESTA_EN_LA_TARJETA
    "the file (or its name) is unencrypted on the card!",   // EL_ARCHIVO_O_SU_NOMBRE_ESTA_SIN
    "download: %s",   // BAJAR
    "deleted, but it is still on the card or in the index",   // BORRADO_PERO_SIGUE_EN_LA_TARJETA
    "no .exe; upload \"prueba ñ.txt\", encrypted with a random name; download it unchanged; delete it from the card",   // UN_EXE_NO_SUBIR_PRUEBA_N_TXT
    "import: %s",   // IMPORTAR_2
    "the two imported passwords are not there",   // NO_ESTAN_LAS_DOS_CONTRASENAS
    "unencrypted on the card!",   // SIN_CIFRAR_EN_LA_TARJETA
    "importing it again duplicates: %s",   // IMPORTARLO_OTRA_VEZ_DUPLICA
    "2 new (one with commas in quotes); again, 0 new and 2 repeated; encrypted on the card",   // N_2_NUEVAS_UNA_CON_COMAS_ENTRE
    "no memory for the test (%u B in PSRAM)",   // SIN_MEMORIA_PARA_LA_PRUEBA_B_EN
    "does not give 413: %s",   // NO_DA_413
    "afterwards: %s",   // DESPUES
    "more than 16 KB: 413 without saving it; afterwards it keeps working",   // MAS_DE_16_KB_413_SIN_GUARDARLO
    "the test vault does not open",   // LA_BOVEDA_DE_PRUEBA_NO_SE_ABRE
    "after the restart: %u notes, %u passwords, %u files, certificate %s",   // TRAS_EL_REINICIO_NOTAS
    "yes",   // SI
    "no",   // NO_MINUSCULA
    "1 note, 3 passwords and the certificate are still there, read from the card",   // N_1_NOTA_3_CONTRASENAS_Y_EL
    "log out: %s",   // SALIR
    "after logging out it is still logged in: %s",   // TRAS_SALIR_SIGUE_DENTRO
    "logging in again: %s",   // VOLVER_A_ENTRAR
    "the session does not expire: %s",   // LA_SESION_NO_CADUCA
    "logging out closes the session; after 5 min without use, it expires",   // SALIR_CIERRA_LA_SESION_5_MIN_SIN
    "failure %u does not give 403: %s",   // EL_FALLO_NO_DA_403
    "Transfer does not stop",   // TRANSFERIR_NO_SE_PARA
    "does not warn that the limit was exceeded",   // NO_AVISA_DE_QUE_SE_PASO_EL
    "in the test it locked your T-Deck!",   // EN_LA_PRUEBA_HA_BLOQUEADO_TU_T
    "stopped, but the radio or the generator are still on",   // PARADO_PERO_LA_RADIO_O_EL
    "failure %u of %u: 403 and it stops (for real, the T-Deck would go back to its login; not in the test); mbedTLS goes back to how it was at boot",   // FALLO_DE_403_Y_SE_PARA_DE_VERDAD
    "the saved certificate was not used: another fingerprint",   // EL_CERTIFICADO_GUARDADO_NO_SE
    "the web password is the same as last time!",   // LA_CONTRASENA_WEB_ES_LA_MISMA
    "logged in again: %s",   // DENTRO_OTRA_VEZ
    "same fingerprint (the vault's certificate); new web password; the data is still there",   // MISMA_HUELLA_CERTIFICADO_DE_LA
    "the web session is still open",   // LA_SESION_WEB_SIGUE_ABIERTA
    "after locking, the browser keeps reading notes!",   // TRAS_BLOQUEAR_EL_NAVEGADOR_SIGUE
    "Transfer does not turn off when locking",   // TRANSFERIR_NO_SE_APAGA_AL
    "when locking, the session closes at once and Transfer turns off (in %u ms)",   // AL_BLOQUEAR_LA_SESION_SE_CIERRA
    "the task that turns it on and off had only %u bytes of stack left",   // A_LA_TAREA_QUE_ENCIENDE_Y_APAGA
    "the one serving the browser (with TLS) had only %u bytes left",   // A_LA_QUE_ATIENDE_AL_NAVEGADOR
    "%u bytes of stack to spare when turning on and off, and %u when serving with TLS",   // SOBRAN_BYTES_DE_PILA_AL_ENCENDER
    "Transfer is still on",   // TRANSFERIR_SIGUE_ENCENDIDO
    "the test vault does not start on http",   // LA_BOVEDA_DE_PRUEBA_NO_EMPIEZA
    "https is not kept after the simulated restart",   // HTTPS_NO_SIGUE_PUESTO_TRAS_EL
    "http is not kept after the simulated restart",   // HTTP_NO_SIGUE_PUESTO_TRAS_EL
    "starts on http; https and http are saved encrypted in the vault and are kept after a simulated restart",   // EMPIEZA_EN_HTTP_HTTPS_Y_HTTP_SE
    "with http, mbedTLS memory should not change",   // CON_HTTP_LA_MEMORIA_DE_MBEDTLS
    "; mbedTLS untouched",   // MBEDTLS_SIN_TOCAR
    "no-store is missing",   // FALTA_NO_STORE
    "without logging in: %s",   // SIN_ENTRAR
    "over http (port 80): %u bytes, no-store and CSP; without logging in, 401",   // POR_HTTP_PUERTO_80_BYTES_NO
    "logs in with the QR and with the web password; sees the test data (1 note and 3 passwords)",   // ENTRA_CON_EL_QR_Y_CON_LA
    "the T-Deck's list: %u files, the first one \"%.60s\"",   // LA_LISTA_DEL_T_DECK_ARCHIVOS_EL
    "the reader does not open it",   // EL_LECTOR_NO_LO_ABRE
    "the reader does not show the whole text or changes it",   // EL_LECTOR_NO_ENSENA_EL_TEXTO
    "a chunk splits a letter in two (broken UTF-8)",   // UN_TROZO_PARTE_UNA_LETRA_EN_DOS
    "odd chunks: %u, the largest of %u bytes",   // TROZOS_RAROS_EL_MAYOR_DE_BYTES
    "when the reader closes, the text is still on the screen",   // AL_CERRAR_EL_LECTOR_EL_TEXTO
    "%u bytes in %u chunks (the largest, %u bytes; no letter split); in the list with its name; nothing is left after closing",   // BYTES_EN_TROZOS_EL_MAYOR_BYTES
    "the test browser does not finish",   // EL_NAVEGADOR_DE_PRUEBA_NO
    "the radio is still on!",   // LA_RADIO_SIGUE_ENCENDIDA
    "the generator is still armed!",   // EL_GENERADOR_SIGUE_ARMADO_2
    "the Wi-Fi is still reserved",   // EL_WI_FI_SIGUE_RESERVADO
    "the server is not off",   // EL_SERVIDOR_NO_ESTA_APAGADO
    "free internal RAM: %u before, only %u at the lowest with Transfer on",   // RAM_INTERNA_LIBRE_ANTES_SOLO
    "the one serving the browser had only %u bytes of stack left",   // A_LA_QUE_ATIENDE_AL_NAVEGADOR_2
    "radio, generator and server off; mbedTLS as before. Free internal RAM: %u before, %u at the lowest while on, %u now",   // RADIO_GENERADOR_Y_SERVIDOR
    "Transfer is not on for the test",   // TRANSFERIR_NO_ESTA_ENCENDIDO
    "the test browser was left waiting for a response earlier",   // EL_NAVEGADOR_DE_PRUEBA_SE_QUEDO
    "Memory",   // MEMORIA_3
    "Encryption tests",   // PRUEBAS_DE_CIFRADO
    "PBKDF2 speed",   // VELOCIDAD_DE_PBKDF2
    "Test vault",   // BOVEDA_DE_PRUEBA
    "Notes and Passwords",   // NOTAS_Y_CONTRASENAS
    "Utilities: calculations",   // UTILIDADES_CALCULOS
    "Utilities: screens and device",   // UTILIDADES_PANTALLAS_Y_APARATO
    "Screen letters and symbols",   // LETRAS_Y_SIMBOLOS_DE_LA_PANTALLA
    "Screen and microSD (shared bus)",   // PANTALLA_Y_MICROSD_BUS
    "Wi-Fi, time and weather: calculations",   // WI_FI_HORA_Y_TIEMPO_CALCULOS
    "Wi-Fi, time and weather on the T-Deck",   // WI_FI_HORA_Y_TIEMPO_EN_EL_T_DECK
    "Transfer: calculations and page",   // TRANSFERIR_CALCULOS_Y_PAGINA
    "Transfer on the T-Deck (own Wi-Fi and HTTPS)",   // TRANSFERIR_EN_EL_T_DECK_WI_FI
    "On-screen keyboard",   // TECLADO_EN_PANTALLA
    "Recorder: encryption and calculations",   // GRABADORA_CIFRADO_Y_CALCULOS
    "Recorder on the T-Deck (fake audio)",   // GRABADORA_EN_EL_T_DECK_AUDIO
    "USB keyboard (with a pretend computer)",   // TECLADO_USB_CON_UN_ORDENADOR_DE
    "Test everything",   // PROBARLO_TODO
    "Runs ALL the Diagnostics tests in a row: memory, encryption, PBKDF2, test vault, Notes and Passwords, Utilities (some beeps sound), the Recorder (with fake audio; a short tone plays at the end), Wi-Fi, time and weather (if a saved network is nearby, it connects for a moment), Transfer (it turns on its own Wi-Fi for a moment, with https and with http), the on-screen keyboard (you see it open for an instant), the USB keyboard (with a pretend computer: it types nothing on the computer), the letters of all the screens and the bus shared by the screen and the microSD. With fake data, in test folders that are deleted at the end: your data is not touched. It takes about five minutes; at the end it should say \"ALL GOOD\". The result is also saved on the microSD, in /boveda_diagnostico/ (without any of your data).",   // HACE_SEGUIDAS_TODAS_LAS_PRUEBAS
    "Checks that the screen uses PSRAM and that internal RAM is left free for hardware encryption. Then it fills it on purpose for an instant, to see that encryption warns (the cause of the v0.4.2 failure) and that it works again once it is released. It takes a second.",   // COMPRUEBA_QUE_LA_PANTALLA_USA_LA
    "Checks that AES-256-GCM, SHA-256, HMAC, PBKDF2 and HKDF give exactly the published results (NIST and RFC) and that the random generator (TRNG) works. It takes a few seconds.",   // COMPRUEBA_QUE_AES_256_GCM_SHA
    "Measures how many PBKDF2 iterations per second this T-Deck does and what N is needed for unlocking the vault to take about 2.5 s. It takes about 5 s.",   // MIDE_CUANTAS_ITERACIONES_DE
    "Creates a vault with FAKE data in /carpeta_segura/prueba_diag/, opens it, damages it on purpose, simulates power cuts and destroys it. At the end it deletes it: it touches nothing else on the card.",   // CREA_UNA_BOVEDA_CON_DATOS_FALSOS
    "Uses the real screens on a SEPARATE test vault (another folder, another key): notes, order, search, editing, passwords, eye, restart, power cuts, locking, damaged file and memory. Your notes and passwords are set aside and come back intact. It takes less than a minute.",   // USA_LAS_PANTALLAS_DE_VERDAD
    "Utilities",   // UTILIDADES
    "First the calculations with known results (calculator, holidays, distances, sun, verification codes from RFC 6238, generator). Then the real screens on the SEPARATE test vault: calculator (shortcuts and encrypted history), note of the day, place with a pretend GPS, code account, dice, timer (some beeps sound), speaker, battery and microSD. Your data is set aside and comes back intact. At the end, that all the letters and symbols of all the screens have a drawing (no rectangles) and that, after using the microSD, the screen is drawn completely (no leftovers from the previous one). It takes about 20 seconds.",   // PRIMERO_LOS_CALCULOS_CON
    "Wi-Fi, time and weather",   // WI_FI_HORA_Y_TIEMPO
    "First the calculations with known results (weather icons, rounded coordinates, Open-Meteo response, internet time packets, time zones and clock changes, choosing a network, security settings). Then, on the device: that the Wi-Fi is off, that the random generator is not used while it is on, the Open-Meteo certificate without a network, the settings in the NVS and scanning for networks twice (it turns itself off and saves nothing in the NVS). If a saved network is nearby, it connects for a moment to ask for the time and the weather with FAKE coordinates (Madrid): it does not change your clock or your weather. The name or password of a network is never shown. It takes less than a minute.",   // PRIMERO_LOS_CALCULOS_CON_2
    "Transfer over the web",   // TRANSFERIR_POR_LA_WEB
    "First the calculations (random names and keys, QR codes, 5-min session, 10 and 30 min times, reading the Google CSV and the API) and that the page saves nothing in the browser. Then, on the device: it creates a certificate, checks the random generator with the radio on and turns Transfer on FOR REAL, with its own Wi-Fi and https, on a SEPARATE test vault. A \"browser\" inside the T-Deck itself logs in with the wrong password, with the QR code and with the right password; it creates notes and passwords, uploads, downloads and deletes a file, imports a fake CSV, and checks that nothing is left unencrypted on the card, that the session expires and that locking closes it. Then it switches to http (the default), logs in again, uploads a long text and reads it with the T-Deck's \"Saved files\". At the end it turns it off and checks that nothing is left on and that its tasks had memory to spare. Your data is set aside and comes back intact; the failures use a test counter: yours does not change. It takes one or two minutes.",   // PRIMERO_LOS_CALCULOS_NOMBRES_Y
    "In some TEST fields that are not shown: that the keyboard takes the bottom half with its 4 layers, that each key types what it shows (also ñ, Ñ, accents, ¿ ¡ € °), that Backspace deletes the whole letter, that < and > move the cursor, ABC, abc, 1#, ñá and Caps Lock, that Enter, \xEF\x80\x8C" ", the X, Alt+C, Back, swiping down and tapping outside close it without losing what was typed, that in passwords the bubble does not appear and that all the letters on the keys have a drawing. Then it goes through ALL the fields of the program: each one has its icon, and when the keyboard opens the field moves up and can be seen; when it closes, everything goes back to its place. What your fields contain is not touched. It takes a couple of seconds.",   // EN_UNOS_CAMPOS_DE_PRUEBA_QUE_NO
    "Voice recorder",   // GRABADORA_DE_VOZ
    "First the chunked encryption with FAKE audio in a test folder: that it decrypts the same, that nothing can be read in plain text, that no nonce is repeated, that it detects changed, removed or reordered chunks, that after a power cut what was recorded is recovered, secure deletion, the .wav, the filters (low end and hum), that if the card fails once it retries without losing anything, and the calculations. Then the real screens on the SEPARATE test vault, always with fake audio: recording with the red warning, playing (with the PSRAM copy: that it starts right away, pause, skips; and without it, in chunks), that the copy is zeroed when leaving, locking and deleting, the microphone key, low space and the 2-hour limit, that it keeps recording when locked (with the public key) and cutting the power while recording, a long recording read from the microSD without dropouts, quick recording from the password screen (limit, playing it right after, discarding and moving it to the list), the screen light turning off while recording, renaming, deleting and self-destruct. While playing, the screen is redrawn completely nonstop and not a single chunk of sound must be lost. At the end, the microphone registers (that the chip accepts them and, if they can be read, that the gain is right), each microphone pair separately (half a second each), that Low and High really change the level, the hum (2 seconds of silence: if a fixed tone is heard, it is removed from the following recordings), the real microphone for 3 seconds with the screen and the microSD working at the same time (nothing is saved: only the lost chunks are counted) and a short tone through the speaker, to see that there are no dropouts and that they use little internal RAM and release it when they stop. Your recordings are set aside and come back intact. It takes one or two minutes.",   // PRIMERO_EL_CIFRADO_POR_TROZOS
    "USB keyboard",   // TECLADO_USB
    "First, what the T-Deck tells the computer it is: only a keyboard (303A:4004), with no serial port, no USB drive and nothing else, with a fixed serial number (not the MAC), and that the chip's USB wires go to the keyboard and not to the factory USB (so no computer can restart it or put it in download mode). Then, typing with a PRETEND COMPUTER inside the T-Deck itself (it never types anything on your computer): that each letter presses the right key in Spanish and in English (US), that it never presses Enter, that Tab only goes between the username and the password, that what does not exist in the layout is not typed, that the computer's Caps Lock is turned off and back on, cancelling, unplugging the cable, the countdown (it appears on top for a moment), with the vault locked, the buttons greyed out without a computer, that what is typed goes to PSRAM and is erased, the natural rhythm and the settings. It takes a few seconds.",   // PRIMERO_LO_QUE_EL_T_DECK_LE_DICE
    "\"Test everything\" log",   // REGISTRO_DE_PROBARLO_TODO
    "Tests: %u (memory, encryption, PBKDF2, test vault, Notes and Passwords, Utilities, Recorder, Wi-Fi, Transfer, on-screen keyboard, USB keyboard, screen letters and screen/microSD bus)\n",   // PRUEBAS_MEMORIA_CIFRADO_PBKDF2
    "[OK]      ",   // BIEN_2
    "[FAIL]    ",   // MAL
    "[SKIPPED] ",   // OMITIDA
    "          detail: ",   // DETALLE
    "          memory: ",   // MEMORIA_4
    "          (technical errors logged during the test: %lu; the test passed)\n",   // ERRORES_TECNICOS_APUNTADOS
    "\n== Result: %s\n",   // RESULTADO
    "Duration: %lu s\n",   // DURACION_S
    "Memory at the end: ",   // MEMORIA_AL_TERMINAR
    "\nInternal RAM: the lowest free since boot: %s B%s\n",   // RAM_INTERNA_LO_MINIMO_QUE_HA_2
    "LVGL: %s B in PSRAM (%lu blocks) · %s B in internal RAM (%lu blocks)\n",   // LVGL_B_EN_PSRAM_BLOQUES_B_EN_RAM_2
    "During \"Test everything\": %lu technical errors logged (many are caused by the tests on purpose) and %lu failed memory allocations\n",   // DURANTE_PROBARLO_TODO_ERRORES
    "%u %% · %d failed",   // MAL_2
    "%u %% (%u of %u)",   // DE
    "\xEF\x80\xA1" "  Repeat",   // REPETIR
    "\xEF\x80\x8C" "  ALL GOOD: %d of %u",   // TODO_BIEN_DE
    "ALL GOOD: %d of %u",   // TODO_BIEN_DE_2
    "\xEF\x81\xB1" "  FAILURES: %d of %u passed.",   // HAY_FALLOS_DE_BIEN
    " Failed: ",   // FALLO
    " and %d more",   // Y_MAS
    " (%d not run)",   // SIN_HACER
    ". Below, with a red \xEF\x80\x8D" ".",   // ABAJO_CON_UNA_ROJA
    "FAILURES: %d of %u passed (%d failed, %d skipped)",   // HAY_FALLOS_DE_BIEN_MAL_OMITIDAS
    "Log saved on the microSD:",   // REGISTRO_GUARDADO_EN_LA_MICROSD
    "Could not save the log on the microSD (E-REG-05)",   // NO_SE_PUDO_GUARDAR_EL_REGISTRO
    "is the card inserted?",   // ESTA_LA_TARJETA_PUESTA
    "Starting…",   // EMPEZANDO
    "Testing: %s…  %s",   // PROBANDO
    "The vault is locking: the tests stop.",   // LA_BOVEDA_SE_ESTA_BLOQUEANDO_LAS
    "skipped (an earlier step failed)",   // OMITIDA_FALLO_UN_PASO_ANTERIOR
    "Testing: %s…",   // PROBANDO_2
    "Waiting for the Wi-Fi to finish (weather or time)…",   // ESPERANDO_A_QUE_EL_WI_FI_TERMINE
    "Interrupted: you left the screen.",   // INTERRUMPIDA_SALISTE_DE_LA
    "\n== Interrupted: the screen was left halfway (%d passed, %d failed, %d skipped)\n",   // INTERRUMPIDA_SE_SALIO_DE_LA
    "\xEF\x81\x8B" "  Start",   // EMPEZAR
    "0 % (0 of 0)",   // N_0_0_DE_0
    "Press Start.",   // PULSA_EMPEZAR
    "\n== Interrupted: the screens were rebuilt (lock or text size)\n",   // INTERRUMPIDA_SE_REHICIERON_LAS
    "Transfer is turning off.",   // TRANSFERIR_SE_ESTA_APAGANDO
    "The T-Deck's random generator is not responding: try again. (E-TRNG-07)",   // EL_GENERADOR_ALEATORIO_DEL_T
    "Too many failed attempts: Transfer has stopped and the T-Deck has gone back to its unlock screen.",   // DEMASIADOS_FALLOS_TRANSFERIR_SE
    "Too many failed attempts to log in from the browser.",   // DEMASIADOS_FALLOS_AL_ENTRAR
    "Too many failed attempts to log in from the browser (Transfer).",   // DEMASIADOS_FALLOS_AL_ENTRAR_2
    "Could not save the attempt counter in the NVS (Transfer) (E-NVS-01)",   // NO_SE_PUDO_GUARDAR_EL_CONTADOR
    "The T-Deck could not save the attempt counter: nothing is checked.",   // EL_T_DECK_NO_PUDO_GUARDAR_EL
    "Could not read that file from the microSD (damaged?). (E-WEB-16)",   // NO_SE_PUDO_LEER_ESE_ARCHIVO_DE
    "That recording no longer exists (or is still being recorded).",   // ESA_GRABACION_YA_NO_EXISTE_O_AUN
    "Could not read that recording from the microSD (damaged?). (E-WEB-17)",   // NO_SE_PUDO_LEER_ESA_GRABACION_DE
    "Could not save to the microSD: nothing has changed. Check the card. (E-BD-12)",   // NO_SE_PUDO_GUARDAR_EN_LA_MICROSD
    "The T-Deck is busy saving: try again.",   // EL_T_DECK_ESTA_OCUPADO_GUARDANDO
    "That file cannot be uploaded.",   // ESE_ARCHIVO_NO_SE_PUEDE_SUBIR
    "There are already 200 files in the vault: delete some first.",   // YA_HAY_200_ARCHIVOS_EN_LA_BOVEDA
    "Could not save a file uploaded through Transfer (E-WEB-15)",   // NO_SE_PUDO_GUARDAR_UN_ARCHIVO
    "Could not save the file to the microSD. (E-WEB-18)",   // NO_SE_PUDO_GUARDAR_EL_ARCHIVO_EN
    "The T-Deck has no memory to add it. (E-WEB-19)",   // NO_HAY_MEMORIA_EN_EL_T_DECK_PARA
    "The session has expired (5 min without use): log in again.",   // LA_SESION_HA_CADUCADO_5_MIN_SIN
    "Log in first (web password or the T-Deck's QR code).",   // ENTRA_PRIMERO_CONTRASENA_WEB_O
    "Could not create the HTTPS certificate. (E-WEB-20)",   // NO_SE_PUDO_CREAR_EL_CERTIFICADO_2
    "The random generator (TRNG) or PBKDF2 is not responding. (E-TRNG-11)",   // EL_GENERADOR_ALEATORIO_TRNG_O
    "Could not turn on. (E-WEB-21)",   // NO_SE_PUDO_ENCENDER
    "Could not start the server (out of memory?). (E-WEB-22)",   // NO_SE_PUDO_LANZAR_EL_SERVIDOR
    "The vault is saving: try again.",   // LA_BOVEDA_ESTA_GUARDANDO_VUELVE
    "E-WEB-06 Transfer: data (PSRAM)",   // TRANSFERIR_DATOS_PSRAM
    "Out of memory. (E-WEB-23)",   // NO_HAY_MEMORIA_2
    "The Wi-Fi is still busy (weather or time): try again in a moment.",   // EL_WI_FI_SIGUE_OCUPADO_EL_TIEMPO
    "The server turned itself off.",   // EL_SERVIDOR_SE_APAGO_SOLO
    "It turned itself off: 10 min without use.",   // SE_APAGO_SOLO_10_MIN_SIN_USARLO
    "It turned itself off: it had been on for 30 min (the maximum).",   // SE_APAGO_SOLO_LLEVA_ENCENDIDO_30
    "Transfer",   // TRANSFERIR
    "Moves notes, passwords and text files between the T-Deck and your phone or computer.",   // PASA_NOTAS_CONTRASENAS_Y
    "\xEF\x87\xAB" "  Over the web (Wi-Fi)",   // POR_LA_WEB_WI_FI
    "The T-Deck creates its own Wi-Fi network and a page just for you (http or https: chosen in Settings → Transfer). With the T-Deck unlocked and in your hand; if you leave the screen, it turns off.",   // EL_T_DECK_CREA_SU_PROPIA_RED_WI
    "\xEF\x85\x9B" "  Saved files",   // ARCHIVOS_GUARDADOS
    "The text files you uploaded from your phone: their list, and read them here.",   // LOS_ARCHIVOS_DE_TEXTO_QUE
    "\xEF\x8A\x87" "  Over the USB cable, the T-Deck is only a keyboard: in each saved password it can type the username and the password on the computer (Settings → USB keyboard).",   // POR_EL_CABLE_USB_EL_T_DECK_ES
    "Stopped.",   // DETENIDO
    "Stopped when leaving the screen.",   // DETENIDO_AL_SALIR_DE_LA_PANTALLA
    "Mode: https (changed in Settings → Transfer). The page is encrypted with this T-Deck's certificate.",   // MODO_HTTPS_SE_CAMBIA_EN
    "Mode: http (changed in Settings → Transfer). What travels is only protected by the Wi-Fi key: make sure nobody sees this screen or takes a photo of it.",   // MODO_HTTP_SE_CAMBIA_EN
    "If the phone does not open the page: turn off mobile data for a moment (the phone thinks this network has no internet) and scan the code again. The browser will say the certificate is not trusted: that is normal (this T-Deck created it). Check that the fingerprint is the one above and accept. The session closes after 5 min without use; Transfer turns off after 10 min without use and after 30 min at most.",   // SI_EL_MOVIL_NO_ABRE_LA_PAGINA
    "If the phone does not open the page: turn off mobile data for a moment (the phone thinks this network has no internet) and scan the code again. Next to the address, the browser will show \"Not secure\": with http that is normal. The session closes after 5 min without use; Transfer turns off after 10 min without use and after 30 min at most.",   // SI_EL_MOVIL_NO_ABRE_LA_PAGINA_2
    "Off. %s",   // APAGADO
    "Preparing the certificate and the keys (a few seconds; longer the first time)…",   // PREPARANDO_EL_CERTIFICADO_Y_LAS
    "Preparing the keys (a few seconds)…",   // PREPARANDO_LAS_CLAVES_UNOS
    "Saving the certificate in the vault (encrypted)…",   // GUARDANDO_EL_CERTIFICADO_EN_LA
    "Turning on its own Wi-Fi and the page (%s)…",   // ENCENDIENDO_EL_WI_FI_PROPIO_Y_LA
    "Turning off…",   // APAGANDO
    "browser logged in",   // NAVEGADOR_DENTRO
    "phone connected",   // MOVIL_CONECTADO
    "waiting for the phone",   // ESPERANDO_AL_MOVIL
    " · failed attempts: %u of %u",   // FALLOS_DE_2
    "On · %s · turns off in %s%s",   // ENCENDIDO_SE_APAGA_EN
    "\xEF\x81\x8B" "  Turn on",   // ENCENDER
    "\xEF\x81\x8D" "  Stop",   // DETENER
    "Step 1: join its Wi-Fi",   // PASO_1_UNETE_A_SU_WI_FI
    "Scan the code with the phone's camera, or type the network and key below.",   // LEE_EL_CODIGO_CON_LA_CAMARA_DEL
    "Step 2  \xEF\x81\x94",   // PASO_2
    "USB: Wi-Fi key",   // USB_CLAVE_DEL_WI_FI
    "USB: address",   // USB_DIRECCION
    "USB: web password",   // USB_CONTRASENA_WEB
    "Type the Wi-Fi key",   // ESCRIBIR_LA_CLAVE_DEL_WI_FI
    "Type the address",   // ESCRIBIR_LA_DIRECCION
    "Type the web password",   // ESCRIBIR_LA_CONTRASENA_WEB
    "Yes, let in",   // SI_DEJAR_ENTRAR
    "No",   // NO_DEJAR_ENTRAR
    "Let the browser in?\nNumber: %04u\nOnly if the browser shows the same number.",   // DEJAR_ENTRAR_AL_NAVEGADOR_N
    "Scan this code or type the address below in the browser. Press «Ask the T-Deck for permission» and say «Yes» here if you see the same number.",   // APROBANDO_LEE_ESTE_CODIGO
    "You log in by approving on this T-Deck (no web password).",   // SE_ENTRA_APROBANDO_EN_ESTE_TDECK
    "On this T-Deck you log in by approving: press «Ask the T-Deck for permission».",   // EN_ESTE_TDECK_SE_ENTRA_APROBANDO
    "On this T-Deck you log in with the web password.",   // EN_ESTE_TDECK_SE_ENTRA_CON_CONTRASENA
    "Open the Transfer screen on the T-Deck so you can approve it.",   // ABRE_TRANSFERIR_EN_EL_TDECK_PARA
    "A request is already waiting for the T-Deck's answer.",   // YA_HAY_UNA_PETICION_ESPERANDO
    "The T-Deck said no.",   // EN_EL_TDECK_HAN_DICHO_QUE_NO
    "The request expired or was already used: ask for permission again.",   // LA_PETICION_CADUCO_O_YA_SE_USO
    "Log in: with password (press to approve on the T-Deck)",   // ENTRAR_CON_CONTRASENA_PULSA_PARA_APROBAR
    "Log in: approving on the T-Deck (press for password)",   // ENTRAR_APROBANDO_PULSA_PARA_CONTRASENA
    "With password: the web password appears on the T-Deck's screen (or log in with its QR code).",   // CON_CONTRASENA_EXPLICACION
    "Approving: the browser shows a number and the T-Deck the same one; you get in if you say «Yes» on the T-Deck. It expires in 1 min and works once; after 3 «No» in a row, wait 5 min.",   // APROBANDO_EXPLICACION
    "Saved. Next time you will log in by approving on the T-Deck.",   // GUARDADO_LA_PROXIMA_VEZ_APROBANDO
    "Saved. Next time you will log in with a password.",   // GUARDADO_LA_PROXIMA_VEZ_CON_CONTRASENA
    "Network: %s\nKey: %s",   // GRANDE_RED_Y_CLAVE
    "Address: %s",   // GRANDE_DIRECCION
    "Step 2: open the page",   // PASO_2_ABRE_LA_PAGINA
    "This code has already been used. Open the address below and type the web password.",   // ESTE_CODIGO_YA_SE_USO_ESCRIBE_LA
    "Scan this code: it opens the page already logged in (it works only once). Or type the address below in the browser.",   // LEE_ESTE_CODIGO_ABRE_LA_PAGINA
    "\xEF\x81\x93" "  Step 1",   // PASO_1
    "Web password (if you do not use the code):\n%s",   // CONTRASENA_WEB_SI_NO_USAS_EL
    "Certificate fingerprint (SHA-256; compare it with the browser's):\n%s%s",   // HUELLA_DEL_CERTIFICADO_SHA_256
    "\nCould not save it in the vault: next time it will have another one. (E-WEB-24)",   // NO_SE_PUDO_GUARDAR_EN_LA_BOVEDA
    "\xEF\x81\xB9" "  Page: https (press for http)",   // PAGINA_HTTPS_PULSA_PARA_HTTP
    "\xEF\x81\xB9" "  Page: http (press for https)",   // PAGINA_HTTP_PULSA_PARA_HTTPS
    "https: the page is encrypted with the certificate below. The browser warns that it is not trusted (this T-Deck created it): compare the fingerprint and accept.",   // HTTPS_LA_PAGINA_VA_CIFRADA_CON
    "http (the default): no certificate and no browser warning. What travels (passwords included) is only protected by the Transfer Wi-Fi key: it is new every time and only appears on the T-Deck's screen, but anyone who sees it could read everything while nearby.",   // HTTP_LO_DE_SIEMPRE_SIN
    "Saved: next time, https.",   // GUARDADO_LA_PROXIMA_VEZ_HTTPS
    "Saved: next time, http.",   // GUARDADO_LA_PROXIMA_VEZ_HTTP
    "Could not save to the microSD: it stays as it was. (E-WEB-25)",   // NO_SE_PUDO_GUARDAR_EN_LA_MICROSD_2
    "Stop Transfer first.",   // DETEN_TRANSFERIR_PRIMERO
    "Wait for the previous task to finish.",   // ESPERA_A_QUE_TERMINE_LO_DE_ANTES
    "Could not save: it stays as it was. (E-WEB-26)",   // NO_SE_PUDO_GUARDAR_SE_QUEDA_COMO
    "Saving in the vault (encrypted)…",   // GUARDANDO_EN_LA_BOVEDA_CIFRADO
    "There is no certificate yet: it is created the first time you use Transfer with https.",   // AUN_NO_HAY_CERTIFICADO_SE_CREA
    "Fingerprint (SHA-256):\n%s",   // HUELLA_SHA_256
    "The saved certificate cannot be read: another one will be created when using https. (E-WEB-27)",   // EL_CERTIFICADO_GUARDADO_NO_SE_2
    "\xEF\x80\xA1" "  Create a new certificate",   // CREAR_UN_CERTIFICADO_NUEVO
    "New certificate saved (encrypted). Next time, the browser will warn again: compare the new fingerprint and accept.",   // CERTIFICADO_NUEVO_GUARDADO
    "Could not save to the microSD: the previous one stays. (E-WEB-28)",   // NO_SE_PUDO_GUARDAR_EN_LA_MICROSD_3
    "\xEF\x81\xB1" "  Sure? Press again",   // SEGURO_PULSA_OTRA_VEZ
    "The T-Deck is busy: try again in a moment.",   // EL_T_DECK_ESTA_OCUPADO_VUELVE_A
    "Creating the certificate (a few seconds)…",   // CREANDO_EL_CERTIFICADO_UNOS
    "Could not create the certificate: the previous one stays. (E-WEB-29)",   // NO_SE_PUDO_CREAR_EL_CERTIFICADO_3
    "Could not save: the previous one stays. (E-WEB-30)",   // NO_SE_PUDO_GUARDAR_SE_QUEDA_EL
    "Certificate (for https)",   // CERTIFICADO_PARA_HTTPS
    "This T-Deck creates it the first time https is used and it is saved encrypted in the vault: the browser always sees the same fingerprint.",   // LO_CREA_ESTE_T_DECK_LA_PRIMERA
    "Create a new one only if you think someone has copied the vault and its password. Afterwards, the browser will warn again the first time you log in.",   // CREA_UNO_NUEVO_SOLO_SI_CREES_QUE
    "no date",   // SIN_FECHA
    "No files yet. Upload them from your phone: Transfer → Over the web (Wi-Fi) → Files tab (.txt, .md and .csv, up to 64 KB).",   // AUN_NO_HAY_ARCHIVOS_SUBELOS
    "1 file, encrypted on the microSD. Press it to read it.",   // N_1_ARCHIVO_CIFRADO_EN_LA_MICROSD
    "%u files, encrypted on the microSD. Press one to read it.",   // ARCHIVOS_CIFRADOS_EN_LA_MICROSD
    "Could not read it from the microSD (damaged?). (E-WEB-31)",   // NO_SE_PUDO_LEER_DE_LA_MICROSD
    "E-WEB-07 Read a file (PSRAM)",   // LEER_UN_ARCHIVO_PSRAM
    "There is no memory to open it. (E-WEB-32)",   // NO_HAY_MEMORIA_PARA_ABRIRLO
    "(empty)",   // VACIO
    "Saved files",   // ARCHIVOS_GUARDADOS_2
    "Read a file",   // LEER_UN_ARCHIVO
    "The T-Deck has locked.",   // EL_T_DECK_SE_HA_BLOQUEADO
    "the test vault is not ready",   // LA_BOVEDA_DE_PRUEBA_NO_ESTA
    "Transfer was already on (is the Transfer screen open?)",   // TRANSFERIR_YA_ESTABA_ENCENDIDO
    "does not start: %s",   // NO_EMPIEZA
    "test: it did not turn on in time",   // PRUEBA_NO_ENCENDIO_A_TIEMPO
    "it did not turn on: %s",   // NO_SE_ENCENDIO_2
    "more than 90 s",   // MAS_DE_90_S
    "https on in %u ms (certificate %s)",   // HTTPS_ENCENDIDO_EN_MS
    "new, saved in the test vault",   // NUEVO_GUARDADO_EN_LA_BOVEDA_DE
    "from the test vault",   // DE_LA_BOVEDA_DE_PRUEBA
    "http on in %u ms (no certificate)",   // HTTP_ENCENDIDO_EN_MS_SIN
    "does not allow changing it: %s",   // NO_DEJA_CAMBIARLO
    "it was not saved in the vault",   // NO_SE_GUARDO_EN_LA_BOVEDA
    "test finished",   // PRUEBA_TERMINADA
    "it did not turn off in 30 s",   // NO_SE_APAGO_EN_30_S
    "off in %u ms",   // APAGADO_EN_MS
    "It must be at least 12 characters long.",   // TIENE_QUE_TENER_AL_MENOS_12
    "It is too long (64 characters at most).",   // ES_DEMASIADO_LARGA_64_CARACTERES
    "The two do not match: type them again.",   // LAS_DOS_NO_COINCIDEN_VUELVE_A
    "Deleting the vault",   // BORRANDO_LA_BOVEDA
    "Could not save the attempt counter in the NVS (unlocking) (E-NVS-02)",   // NO_SE_PUDO_GUARDAR_EL_CONTADOR_2
    "Could not save the attempt counter (NVS): nothing is checked. (E-NVS-03)",   // NO_SE_PUDO_GUARDAR_EL_CONTADOR_3
    "%s%sWait %s before trying again.",   // ESPERA_PARA_VOLVER_A_INTENTARLO
    "microSD missing",   // FALTA_LA_MICROSD
    "The vault lives on the microSD and I cannot find it.",   // LA_BOVEDA_VIVE_EN_LA_MICROSD_Y
    "Insert the card (with the T-Deck on is fine) and press Retry.",   // PON_LA_TARJETA_CON_EL_T_DECK
    "\xEF\x80\xA1" "  Retry",   // REINTENTAR
    "Start from scratch",   // EMPEZAR_DE_CERO
    "Deleting /carpeta_segura (nothing else on the card)…",   // BORRANDO_CARPETA_SEGURA_NADA_MAS
    "\xEF\x8B\xAD" "  Start from scratch",   // EMPEZAR_DE_CERO_2
    "The vault cannot be opened",   // NO_SE_PUEDE_ABRIR_LA_BOVEDA
    "Vault from a newer version",   // VN_TITULO
    "The vault on this microSD was opened by a newer version of Bóveda, and this version cannot read it. It is not damaged and nothing has been deleted. (E-BOV-13)",   // VN_TEXTO
    "To use it, install that version again (or a newer one). If you came back to this one on purpose, put on the microSD the copy of /carpeta_segura you made before installing the new one and press \"Retry\".",   // VN_QUE_HACER
    "In /carpeta_segura the key header (claves.bvk and its copy) is missing or damaged. Without it, what is in that folder cannot be decrypted. (E-BOV-01)",   // EN_CARPETA_SEGURA_FALTA_LA
    "If you have a copy of the folder on the computer, copy it to the microSD and press Retry.\nIf not, \"Start from scratch\" deletes /carpeta_segura (nothing else on the card) and creates a new vault.",   // SI_TIENES_UNA_COPIA_DE_LA
    "New vault",   // BOVEDA_NUEVA
    "There is no vault on this microSD. Let's create it in 4 steps:",   // NO_HAY_NINGUNA_BOVEDA_EN_ESTA
    "1. Master password\n2. Security questions\n3. Duress code (optional)\n4. Recovery code: have paper and pen at hand.",   // N_1_CONTRASENA_MAESTRA_2_PREGUNTAS
    "1/4 Password",   // N_1_4_CONTRASENA
    "At least 12 characters. The safest and easiest to remember: 4 or 5 random words separated by spaces. If you forget it, you can only unlock with the recovery code.",   // MINIMO_12_CARACTERES_LO_MAS
    "Master password",   // CONTRASENA_MAESTRA
    "Repeat it",   // REPITELA
    "\xEF\x81\x94" "  Next",   // SIGUIENTE
    "Capitals: don't matter",   // MAYUSCULAS_DAN_IGUAL
    "Capitals: matter",   // MAYUSCULAS_CUENTAN
    "Question 1 is required (with its answer).",   // LA_PREGUNTA_1_ES_OBLIGATORIA_CON
    "Question %u: %s is missing.",   // PREGUNTA_FALTA
    "the answer",   // LA_RESPUESTA
    "the question",   // LA_PREGUNTA
    "Question %u is too long.",   // LA_PREGUNTA_ES_DEMASIADO_LARGA
    "Answer %u is too long.",   // LA_RESPUESTA_ES_DEMASIADO_LARGA
    "2/4 Questions",   // N_2_4_PREGUNTAS
    "New questions",   // PREGUNTAS_NUEVAS
    "They do not open the vault: they are used to check that it is you if you fail many times or if the microSD moves to another T-Deck. The 1st is required; the 2nd and 3rd, optional. Accents count. Example: \"My first pet's name?\"",   // NO_ABREN_LA_BOVEDA_SIRVEN_PARA
    "Set your security questions again (they can be the same as before). The 1st is required; the 2nd and 3rd, optional.",   // VUELVE_A_PONER_TUS_PREGUNTAS_DE
    "Question 1 (required)",   // PREGUNTA_1_OBLIGATORIA
    "Question 2 (optional)",   // PREGUNTA_2_OPCIONAL
    "Question 3 (optional)",   // PREGUNTA_3_OPCIONAL
    "Question",   // PREGUNTA
    "Answer",   // RESPUESTA
    "In the answers, do \"Rex\" and \"rex\" count the same? Tap the button to change it.",   // EN_LAS_RESPUESTAS_LEON_Y_LEON
    "Duress code: %s",   // CODIGO_DE_COACCION_2
    "The duress code cannot be your password.",   // EL_CODIGO_DE_COACCION_NO_PUEDE
    "Creating the vault",   // CREANDO_LA_BOVEDA
    "Measuring the speed of this T-Deck…",   // MIDIENDO_LA_VELOCIDAD_DE_ESTE_T
    "Saving",   // GUARDANDO
    "Saving the questions and the duress code…",   // GUARDANDO_LAS_PREGUNTAS_Y_EL
    "3/4 Duress",   // N_3_4_COACCION
    "Duress",   // COACCION
    "\xEF\x81\x94" "  Create the vault",   // CREAR_LA_BOVEDA
    "\xEF\x83\x87" "  Save",   // GUARDAR
    "Optional. It is a fake password for when someone forces you to open the vault: if you type it instead of the real one, everything is deleted without warning and an empty vault is shown.\nLeave it blank if you do not want it. At least 12 characters and not similar to your password: a typo could delete everything.",   // OPCIONAL_ES_UNA_CONTRASENA_FALSA
    "Duress code (optional)",   // CODIGO_DE_COACCION_OPCIONAL
    "Repeat it",   // REPITELO
    "4/4 Recovery code",   // N_4_4_CODIGO_DE_RECUPERACION
    "Write it down NOW on paper, letter by letter. It is shown only this time. It lets you unlock if you forget the password. Do not keep it on your phone or computer.",   // APUNTALO_AHORA_EN_PAPEL_LETRA_A
    "Only letters A-Z and numbers 2 to 7 (there is no 0, 1, 8 or 9).",   // SOLO_LETRAS_A_Z_Y_NUMEROS_DEL_2
    "\xEF\x80\x8C" "  I have written it down",   // YA_LO_HE_APUNTADO
    "It does not match. Check the paper (with Back you see the code again).",   // NO_COINCIDE_REVISA_EL_PAPEL_CON
    "Saving the vault",   // GUARDANDO_LA_BOVEDA
    "Saving to the microSD…",   // GUARDANDO_EN_LA_MICROSD
    "Check the code",   // COMPRUEBA_EL_CODIGO
    "Type it by copying it from your paper (capitals, spaces or hyphens do not matter). This way we know it is written down correctly.",   // ESCRIBELO_COPIANDOLO_DE_TU_PAPEL
    "Recovery code",   // CODIGO_DE_RECUPERACION
    "\xEF\x80\x8C" "  Check",   // COMPROBAR
    "Type the password.",   // ESCRIBE_LA_CONTRASENA
    "Too long.",   // DEMASIADO_LARGA
    "Checking…",   // COMPROBANDO
    "Failed attempts in a row: %u of %u.",   // FALLOS_SEGUIDOS_DE
    "\xEF\x80\x8C" "  Unlock",   // ENTRAR
    "I forgot the password",   // HE_OLVIDADO_LA_CONTRASENA
    "The code has 25 letters and numbers (A-Z and 2-7), in 5 groups of 5.",   // EL_CODIGO_TIENE_25_LETRAS_Y
    "Recover",   // RECUPERAR
    "The code of 25 letters and numbers that you wrote down on paper. If it fails, it counts as an attempt.",   // EL_CODIGO_DE_25_LETRAS_Y_NUMEROS
    "The duress code cannot be the password.",   // EL_CODIGO_DE_COACCION_NO_PUEDE_2
    "Saving the new password…",   // GUARDANDO_LA_CONTRASENA_NUEVA
    "New password",   // CONTRASENA_NUEVA
    "Correct code. Set a new password (at least 12 characters).",   // CODIGO_CORRECTO_PON_UNA
    "Duress code: when the password changes it has to be set again. Leave it blank to have none.",   // CODIGO_DE_COACCION_AL_CAMBIAR_LA
    "Type the answer.",   // ESCRIBE_LA_RESPUESTA
    "Could not save the attempt counter in the NVS (question) (E-NVS-04)",   // NO_SE_PUDO_GUARDAR_EL_CONTADOR_4
    "The header has no security questions: the vault is being deleted…",   // LA_CABECERA_NO_TIENE_PREGUNTAS
    "You have %u attempts left.",   // TE_QUEDAN_INTENTOS
    "You only have 1 attempt.",   // SOLO_TIENES_1_INTENTO
    "Too many attempts",   // DEMASIADOS_INTENTOS
    "Attempt limit exceeded. If you get this answer wrong, the vault is deleted.",   // LIMITE_DE_INTENTOS_SUPERADO_SI
    "\xEF\x80\x8C" "  Answer",   // RESPONDER
    "(this vault has no security questions)",   // ESTA_BOVEDA_NO_TIENE_PREGUNTAS
    "It cannot be linked to this T-Deck: use the T-Deck where it was created.",   // NO_SE_PUEDE_VINCULAR_A_ESTE_T
    "Another T-Deck",   // OTRO_T_DECK
    "This vault belongs to another T-Deck. Answer your security question; when you unlock, it will be linked to this one.",   // ESTA_BOVEDA_ES_DE_OTRO_T_DECK
    "Security warning",   // AVISO_DE_SEGURIDAD
    "The key header does not add up: someone has changed it outside this T-Deck, or it is damaged. (E-BOV-02)",   // LA_CABECERA_DE_CLAVES_NO_CUADRA
    "Your password (or your code) is correct and your data is fine. But the security questions and the duress code might not be yours: set them again.",   // TU_CONTRASENA_O_TU_CODIGO_ES
    "\xEF\x81\x94" "  Continue",   // CONTINUAR
    "Deleting the vault…",   // BORRANDO_LA_BOVEDA_2
    "Could not create the vault (random generator failure). (E-BOV-03)",   // NO_SE_PUDO_CREAR_LA_BOVEDA_FALLO
    "Try again",   // VOLVER_A_INTENTAR
    "There is already a vault on this microSD (did you change it?): it has not been touched. (E-BOV-04)",   // YA_HAY_UNA_BOVEDA_EN_ESTA
    "Continue",   // CONTINUAR_2
    "Could not save to the microSD. (E-BOV-05)",   // NO_SE_PUDO_GUARDAR_EN_LA_MICROSD_4
    "Wrong password",   // CONTRASENA_INCORRECTA
    "Wrong code",   // CODIGO_INCORRECTO
    "Correct answer: you can try again.",   // RESPUESTA_CORRECTA_PUEDES_VOLVER
    "Wrong answer: deleting the vault (only /carpeta_segura)…",   // RESPUESTA_INCORRECTA_BORRANDO_LA
    "Wrong answer. You have %u attempts left.",   // RESPUESTA_INCORRECTA_TE_QUEDAN
    "Correct answer. When you unlock, the vault will be linked to this T-Deck.",   // RESPUESTA_CORRECTA_AL_ENTRAR_LA
    "Wrong answer",   // RESPUESTA_INCORRECTA
    "That code opens the vault: it is your password. Choose a different one or leave it blank.",   // ESE_CODIGO_ABRE_LA_BOVEDA_ES_TU
    "Could not finish the deletion (is the microSD missing?). (E-BOV-06)",   // NO_SE_PUDO_TERMINAR_EL_BORRADO
    "Retry",   // REINTENTAR_2
    "The previous vault has been deleted.",   // LA_BOVEDA_ANTERIOR_SE_HA_BORRADO
    "Could not delete /carpeta_segura (is the microSD missing?). (E-BOV-07)",   // NO_SE_PUDO_BORRAR_CARPETA_SEGURA
    "Back",   // VOLVER
    "/carpeta_segura has been deleted.",   // CARPETA_SEGURA_SE_HA_BORRADO
    "The security question was failed and the deletion did not finish (was it turned off?). Finishing it now…",   // SE_FALLO_LA_PREGUNTA_DE
    "Calculating the keys: step %u of %u\n(about %u s; each step takes ~2.5 s on purpose, to slow down anyone trying passwords).",   // CALCULANDO_LAS_CLAVES_PASO_DE
    "Locked after %u min without use.",   // BLOQUEADA_TRAS_MIN_SIN_USARLA
    "It has ~ ^ ` ´ or ¨, which may come out differently depending on the computer (especially on Android). Check that they came out right.",   // LLEVA_UN_SIGNO_QUE_CON_EL
    "\xEF\x8A\x87" "  Computer connected",   // ORDENADOR_CONECTADO
    "\xEF\x8A\x87" "  No computer connected",   // SIN_ORDENADOR_CONECTADO
    "Put the cursor in the computer's field. Any key cancels.",   // PON_EL_CURSOR_EN_EL_CAMPO_DEL
    "Turning off the computer's Caps Lock…",   // QUITANDO_EL_BLOQ_MAYUS_DEL
    "Turning the computer's Caps Lock back on…",   // VOLVIENDO_A_PONER_EL_BLOQ_MAYUS
    "Typing… Do not touch the T-Deck: any key cancels.",   // ESCRIBIENDO_NO_TOQUES_EL_T_DECK
    " Part of it may have been typed: delete it on the computer.",   // PUEDE_QUE_SE_HAYA_ESCRITO_UNA
    " Nothing has been typed.",   // NO_SE_HA_ESCRITO_NADA
    "Typed. The T-Deck never presses Enter: press it yourself on the computer if needed.",   // ESCRITO_EL_T_DECK_NUNCA_PULSA
    "Cancelled.%s",   // CANCELADO_2
    "The USB cable was unplugged (or the computer went to sleep).%s",   // SE_QUITO_EL_CABLE_USB_O_EL
    "The computer did not turn off its Caps Lock: turn it off yourself and try again. Nothing has been typed.",   // EL_ORDENADOR_NO_QUITO_SU_BLOQ
    "The computer stopped taking the keys.%s",   // EL_ORDENADOR_DEJO_DE_RECOGER_LAS
    "The vault is locked: nothing can be typed.",   // LA_BOVEDA_ESTA_BLOQUEADA_NO_SE
    "No computer is connected. Connect the USB cable (with Bóveda already running) and wait until the USB icon at the top is shown in color.",   // NO_HAY_NINGUN_ORDENADOR
    "There is nothing to type.",   // NO_HAY_NADA_QUE_ESCRIBIR
    "There is no username: use \"Type password\".",   // NO_HAY_USUARIO_USA_ESCRIBIR
    "There is no password: use \"Type username\".",   // NO_HAY_CONTRASENA_USA_ESCRIBIR
    "It is too long to type (more than 300 letters).",   // ES_DEMASIADO_LARGO_PARA
    "There is no memory to prepare what is going to be typed. (E-USB-01)",   // NO_HAY_MEMORIA_PARA_PREPARAR_LO
    "E-USB-02 usb: copy of the .txt (PSRAM)",   // ESCRIBIR_UN_TXT_PSRAM
    "1 character can't be made with the %s keyboard: %s, on line %u.",   // TXT_NO_SALE_1_CARACTER
    "%u characters can't be made with the %s keyboard. The first one: %s, on line %u.",   // TXT_NO_SALEN_N_CARACTERES
    "«Type the rest» skips it.",   // TXT_ESCRIBIR_EL_RESTO_1
    "«Type the rest» skips them.",   // TXT_ESCRIBIR_EL_RESTO_N
    "Type the rest",   // ESCRIBIR_EL_RESTO
    "It has 1 tab: it will be typed with the Tab key.",   // TXT_LLEVA_1_TABULADOR
    "It has %u tabs: they will be typed with the Tab key.",   // TXT_LLEVA_N_TABULADORES
    "The keyboard is chosen in Settings → USB keyboard.",   // TXT_CAMBIAR_TECLADO
    "non-breaking space",   // CAR_ESPACIO_DURO
    "soft hyphen",   // CAR_GUION_INVISIBLE
    "zero-width space",   // CAR_ESPACIO_INVISIBLE
    "invisible start-of-file mark (BOM)",   // CAR_BOM
    "an invisible character",   // CAR_INVISIBLE
    "a control character",   // CAR_CONTROL
    "a byte that is not valid UTF-8",   // CAR_BYTE_MALO
    "an emoji or a symbol",   // CAR_EMOJI
    "a character the screen can't show",   // CAR_SIN_LETRA
    "en dash",   // CAR_SEMIRRAYA
    "em dash",   // CAR_RAYA
    "minus sign",   // CAR_MENOS
    "left single curly quote",   // CAR_COMILLA_SIMPLE_ABRE
    "right single curly quote (curly apostrophe)",   // CAR_COMILLA_SIMPLE_CIERRA
    "left double curly quote",   // CAR_COMILLA_DOBLE_ABRE
    "right double curly quote",   // CAR_COMILLA_DOBLE_CIERRA
    "low double quote",   // CAR_COMILLA_BAJA
    "left angle quote",   // CAR_COMILLA_LATINA_ABRE
    "right angle quote",   // CAR_COMILLA_LATINA_CIERRA
    "ellipsis (a single character)",   // CAR_PUNTOS_SUSPENSIVOS
    "bullet",   // CAR_VINETA
    "euro",   // CAR_EURO
    "pound",   // CAR_LIBRA
    "yen",   // CAR_YEN
    "cent",   // CAR_CENTAVO
    "degree sign",   // CAR_GRADOS
    "masculine ordinal",   // CAR_ORDINAL_MASC
    "feminine ordinal",   // CAR_ORDINAL_FEM
    "degrees Celsius",   // CAR_CELSIUS
    "degrees Fahrenheit",   // CAR_FAHRENHEIT
    "copyright",   // CAR_COPYRIGHT
    "registered trademark",   // CAR_REGISTRADA
    "trademark (TM)",   // CAR_MARCA
    "plus-minus",   // CAR_MAS_MENOS
    "multiplication sign",   // CAR_POR
    "division sign",   // CAR_ENTRE
    "superscript two",   // CAR_AL_CUADRADO
    "superscript three",   // CAR_AL_CUBO
    "one half",   // CAR_UN_MEDIO
    "one quarter",   // CAR_UN_CUARTO
    "three quarters",   // CAR_TRES_CUARTOS
    "micro sign",   // CAR_MICRO
    "section sign",   // CAR_SECCION
    "pilcrow (paragraph sign)",   // CAR_PARRAFO
    "per mille",   // CAR_POR_MIL
    "less than or equal",   // CAR_MENOR_IGUAL
    "greater than or equal",   // CAR_MAYOR_IGUAL
    "not equal",   // CAR_DISTINTO
    "almost equal",   // CAR_APROX
    "infinity",   // CAR_INFINITO
    "square root",   // CAR_RAIZ
    "Greek letter pi",   // CAR_PI
    "left arrow",   // CAR_FLECHA_IZQ
    "right arrow",   // CAR_FLECHA_DER
    "up arrow",   // CAR_FLECHA_ARRIBA
    "down arrow",   // CAR_FLECHA_ABAJO
    "check mark",   // CAR_VISTO
    "cross mark",   // CAR_ASPA
    "star",   // CAR_ESTRELLA
    "heart",   // CAR_CORAZON
    "the long warning can't be gone through entirely or the buttons are not in view",   // TXT_AVISO_LARGO_MAL
    "the warning does not show U+%04X right (the character with its code, or its name if the screen does not have it)",   // TXT_NOMBRE_CARACTER_MAL
    "changing the language changes the USB keyboard",   // USB_EL_IDIOMA_CAMBIA_EL_TECLADO
    "File typed (1 line break). Save it on the computer.",   // ESCRITO_EL_ARCHIVO_1_LINEA
    "1 character that this keyboard can't make was skipped.",   // TXT_SE_SALTO_1_CARACTER
    "%u characters that this keyboard can't make were skipped.",   // TXT_SE_SALTARON_N_CARACTERES
    "Type with look-alikes",   // ESCRIBIR_CON_PARECIDOS
    "«Type with look-alikes» replaces it with «%s».",   // TXT_PARECIDOS_ESE
    "«Type with look-alikes» replaces 1 of them with a similar one that can be made: %s with «%s».",   // TXT_PARECIDOS_1_DE_N
    "«Type with look-alikes» replaces %u of them with similar ones that can be made (for example, %s with «%s»).",   // TXT_PARECIDOS_N
    "1 character was replaced with a look-alike.",   // TXT_SE_CAMBIO_1_PARECIDO
    "%u characters were replaced with look-alikes.",   // TXT_SE_CAMBIARON_N_PARECIDOS
    "the warning does not close with «Back» or with the Backspace key (focus on %s)",   // TXT_ATRAS_O_RETROCESO_NO_SALE
    "with look-alikes it typed %u keys (should be %u) or does not say how many it replaced",   // TXT_PARECIDOS_MAL
    "Put the cursor in an empty text editor (Notepad, Mousepad), never in a terminal or in VS Code.\nIt will take %s. Any key stops it.",   // AVISO_EDITOR_TXT_TARDARA
    "Typing the file: %u %%\n%s left. Any key stops it.",   // ESCRIBIENDO_EL_ARCHIVO_PCT
    "File typed (%u line breaks). Save it on the computer.",   // ESCRITO_EL_ARCHIVO_N_LINEAS
    "about %u min",   // TIEMPO_UNOS_MIN
    "about %u s",   // TIEMPO_UNOS_S
    "\xEF\x8A\x87" "  Type over USB",   // ESCRIBIR_POR_USB_ARCHIVO
    "Typing a .txt: one Enter per line, 5 s countdown, in chunks, and stopping",   // ESCRIBIR_UN_TXT_INTRO_EN_CADA
    "the 5 s countdown does not show on top of everything",   // TXT_NO_SALE_LA_CUENTA_ATRAS_5
    "typed %u keys (should be %u) and %u line-break Enters, or an unmarked Enter",   // TXT_TECLAS_E_INTRO_MAL
    "when finished, the copy of the .txt is still in the PSRAM",   // TXT_LA_COPIA_SIGUE_EN_LA_PSRAM
    "a key does not stop typing the .txt halfway",   // TXT_UNA_TECLA_NO_LO_PARA
    "locking does not stop typing the .txt",   // TXT_BLOQUEAR_NO_LO_PARA
    "with more than 5 minutes it does not ask first (or the focus is not on Cancel)",   // TXT_MAS_DE_5_MIN_NO_PREGUNTA
    "A .txt uploaded through the web is typed over USB from the reader (Spanish and English keyboard)",   // UN_TXT_SUBIDO_POR_LA_WEB_SE_ESCRIBE
    "the reader does not open the uploaded file or has no «Type over USB» button",   // TXTW_EL_BOTON_NO_ESTA
    "the file does not arrive unchanged: %u bytes uploaded and %u when opened",   // TXTW_NO_LLEGA_IGUAL
    "with the Spanish keyboard not everything can be made: %u characters that can't be made, %u tabs and %u doubtful signs (they should be 0)",   // TXTW_ESPANOL_NO_SALE_TODO
    "with the %s keyboard it does not start typing: %s",   // TXTW_NO_EMPIEZA
    "with the %s keyboard: %u keys and %u Enter, instead of %u and %u",   // TXTW_TECLAS_MAL
    "with the English (US) keyboard: it does not warn about the character %s on line %u or does not offer «Type the rest»: %s",   // TXTW_EN_INGLES_NO_AVISA
    "the USB keyboard could not be changed for the test or left as it was (Settings → USB keyboard)",   // TXTW_NO_SE_PUDO_DEJAR_EL_TECLADO
    "prueba_es.txt (%u bytes, %u line breaks) arrives unchanged; with the Spanish keyboard, complete (%u keys); with the English (US) one, it warns about %u characters (the first, %s) and types the rest",   // TXTW_TODO_BIEN
    "a .txt with a Tab: it does not warn first or does not type it with the Tab key (%u Tab; %u keys of %u)",   // TXT_EL_TAB_NO_AVISA_O_NO_SALE
    "a character that can't be made: the warning does not say which, where or singular/plural, or «Type the rest» does not skip it (%u keys of %u)",   // TXT_EL_CARACTER_QUE_NO_SALE_MAL
    "3 lines and %u lines (%u keys, in chunks) with one Enter per line and no other; a key and locking stop it; %u min: asks first; a Tab: warns and types it with the Tab key; a character that can't be made: shows it (or says its name), says where, and is skipped or replaced with a look-alike; the long warning can be gone through entirely with the buttons in view; «Back» and the Backspace key close it",   // TXT_TODO_BIEN_RESUMEN
    "Logging in by approving on the T-Deck: number, expiry, single use and lockout",   // ENTRAR_APROBANDO_EN_EL_TDECK
    "it does not create the request or the number is not the expected one (1120)",   // APR_NO_CREA_LA_PETICION
    "it accepts two requests at once",   // APR_DOS_PETICIONES_A_LA_VEZ
    "the request can be seen with another code",   // APR_OTRO_CODIGO_VE_LA_PETICION
    "the request does not wait for the T-Deck's answer",   // APR_NO_ESPERA_LA_RESPUESTA
    "the «Yes» does not arrive or works more than once",   // APR_EL_SI_VALE_MAS_DE_UNA_VEZ
    "the request does not expire in time",   // APR_NO_CADUCA
    "a «Yes» does not reset the «No» in a row",   // APR_UN_SI_NO_PONE_A_CERO
    "the «No» does not reach the browser",   // APR_EL_NO_NO_LLEGA
    "after %u «No» in a row it is not locked for 5 min",   // APR_NO_SE_BLOQUEA
    "the lockout does not end after 5 min",   // APR_EL_BLOQUEO_NO_SE_ACABA
    "when Transferir is turned off, something of the request remains",   // APR_OLVIDAR_DEJA_ALGO
    "it does not read the request code",   // APR_NO_LEE_EL_CODIGO
    "4-digit number; expires after %u s; the «Yes» works only once; %u «No» in a row = %u min without requests; a «Yes» resets them",   // APR_TODO_BIEN
    "Transferir's «Type over USB» buttons (pretend computer)",   // BOTONES_ESCRIBIR_POR_USB_DE_TRANSFERIR
    "«%s»: %u keys arrived (should be %u), or an Enter or a Tab",   // BOTON_USB_DE_TRANSFERIR_MAL
    "Wi-Fi key, address and web password: %u keys, with no Enter or Tab",   // BOTONES_USB_DE_TRANSFERIR_BIEN
    "Logging in by approving on the T-Deck, with the test browser",   // ENTRAR_APROBANDO_EN_EL_TDECK_DE_VERDAD
    "the page does not learn that login is by approving: %s",   // APR_MODO_MAL
    "when approving, it logs in with the web password (or counts as a failure): %s",   // APR_ENTRA_CON_LA_CONTRASENA
    "asking for permission: %s",   // APR_PEDIR_MAL
    "the T-Deck does not show «Let in?» with the number %s (or the focus is not on «No»)",   // APR_EL_PANEL_NO_ENSENA_EL_NUMERO
    "while the T-Deck does not answer, it does not say to wait: %s",   // APR_NO_ESPERA
    "the «No» does not reach the browser (or the panel is still shown): %s",   // APR_EL_NO_NO_LLEGA_2
    "the «Yes» does not open the session: %s",   // APR_EL_SI_NO_ABRE_LA_SESION
    "the number (%s) shows on the T-Deck; «No» does not let in; «Yes» opens the session only once; when approving, the password does not work",   // APR_TDECK_TODO_BIEN
    "It cannot be typed: it has letters that are not on the English (US) keyboard, like ñ or accents. If the computer has the Spanish keyboard, choose \"Spanish\" in Settings → USB keyboard.",   // NO_SE_PUEDE_ESCRIBIR_LLEVA
    "It cannot be typed: it has some character that is not on the Spanish keyboard.",   // NO_SE_PUEDE_ESCRIBIR_LLEVA_ALGUN
    "Type",   // ESCRIBIR
    "\xEF\x80\x8C" "  Type anyway",   // ESCRIBIR_IGUAL
    "\xEF\x80\x8D" "  Cancel",   // CANCELAR
    "Layout: %s",   // DISTRIBUCION
    "English (US)",   // INGLES_EE_UU
    "Spanish (Spain)",   // ESPANOL_ESPANA
    "Speed: %s",   // VELOCIDAD
    "Natural rhythm: %s",   // RITMO_NATURAL
    "slow",   // LENTA
    "normal",   // NORMAL
    "Could not save the setting. (E-NVS-06)",   // NO_SE_PUDO_GUARDAR_EL_AJUSTE
    "English (US): only letters without accents or ñ, digits and the signs of that keyboard. The computer also has to have the keyboard in English (US).",   // INGLES_EE_UU_SOLO_LETRAS_SIN
    "Spanish (Spain): the computer also has to have the keyboard in Spanish.",   // ESPANOL_ESPANA_EL_ORDENADOR
    "Slow: about 8 letters per second, in case the computer drops some.",   // LENTA_UNAS_8_LETRAS_POR_SEGUNDO
    "Normal: about 20 letters per second.",   // NORMAL_UNAS_20_LETRAS_POR
    "Natural rhythm: the time between one key and the next changes a little at random, like when a person types. It takes a bit longer: a few tenths of a second for a 20-letter password.",   // RITMO_NATURAL_EL_TIEMPO_ENTRE
    "No natural rhythm: the same pause between all keys (the fastest).",   // SIN_RITMO_NATURAL_LA_MISMA
    "Test text",   // TEXTO_DE_PRUEBA
    "Over the USB cable, the T-Deck is only a keyboard: in each saved password it can type the username and the password on the computer. It never presses Enter.",   // POR_EL_CABLE_USB_EL_T_DECK_ES_2
    "\xEF\x84\x9C" "  Type a test text",   // ESCRIBIR_UN_TEXTO_DE_PRUEBA
    "The computer must have the same keyboard layout that you choose here: if letters or signs come out swapped, they do not match. On Android: Settings → System → Languages → Physical keyboard, and choose the same one. On Windows and on the Raspberry Pi: the keyboard layout in their settings.",   // EL_ORDENADOR_TIENE_QUE_TENER_LA
    "With Spanish, five signs may come out differently depending on the computer: ~ ^ ` ´ ¨. If what you are going to type has any of them, the T-Deck warns first. \"Easy to remember\" passwords have none.",   // CON_EL_ESPANOL_CINCO_SIGNOS
    "The computer's Caps Lock is turned off before typing and turned back on afterwards. \"Slow\" helps if the computer drops letters.",   // EL_BLOQ_MAYUS_DEL_ORDENADOR_SE
    "Connect the USB cable only when Bóveda is already running, and only to your own computers: before it starts (and while M5Launcher is running), the chip's factory USB lets a computer restart it or put it in download mode.",   // CONECTA_EL_CABLE_USB_SOLO_CUANDO
    "%s: %u keys pressed, %u were expected",   // TECLAS_PULSADAS_SE_ESPERABAN
    "%s: key %u is %02X+%02X and should be %02X+%02X",   // LA_TECLA_ES_Y_DEBIA_SER
    "the USB did not turn on at boot",   // EL_USB_NO_SE_ENCENDIO_AL
    "it presents itself as %04X:%04X (it should be 303A:4004)",   // SE_PRESENTA_COMO_DEBE_SER_303A
    "device class %02X (it should be 00: the interface states it)",   // CLASE_DEL_DISPOSITIVO_DEBE_SER
    "inside there are %u keyboards, %u mice and %u other things (it should be 1, 1 and 0)",   // TECLADO_Y_RATON_DENTRO_MAL
    "%u interfaces, %u keyboard (it should be 1 and 1: nothing but the keyboard and the mouse)",   // INTERFACES_DE_TECLADO_DEBE_SER_1
    "it has a descriptor of several functions together (IAD): it should not",   // LLEVA_UN_DESCRIPTOR_DE_VARIAS
    "the serial number is the T-Deck's MAC: it should not be",   // EL_NUMERO_DE_SERIE_ES_LA_MAC_DEL
    "serial number \"%s\" (it should be \"0001\", fixed)",   // NUMERO_DE_SERIE_DEBE_SER_0001
    "303A:4004, version %X.%02X, 1 interface (keyboard and mouse), no serial port or USB drive; fixed serial number (not the MAC). Computer: %s",   // N_303A_4004_VERSION_1_INTERFAZ
    "none now",   // NINGUNO_AHORA
    "connected",   // CONECTADO
    "compiled with serial port, USB drive or DFU over USB",   // COMPILADO_CON_PUERTO_SERIE
    "the chip's USB wires are still on the factory USB (the one that allows restarting and download mode)",   // LOS_CABLES_USB_DEL_CHIP_SIGUEN
    "the \"boot in download mode\" flag is set",   // ESTA_PUESTO_EL_AVISO_DE_ARRANCAR
    "compiled without serial port, USB drive or DFU; the USB wires go to the keyboard, not to the factory USB. Last restart: %s",   // COMPILADO_SIN_PUERTO_SERIE
    "A COMPUTER REQUESTED IT OVER USB (before Bóveda started)",   // LO_PIDIO_UN_ORDENADOR_POR_USB
    "not requested by a computer over USB",   // NO_LO_PIDIO_UN_ORDENADOR_POR_USB
    "there is no memory (PSRAM)",   // NO_HAY_MEMORIA_PSRAM
    "could not prepare (Spanish)",   // NO_SE_PUDO_PREPARAR_ESPANOL
    "did not finish typing (Spanish)",   // NO_TERMINO_DE_ESCRIBIR_ESPANOL
    "Spanish",   // ESPANOL
    "a key was left pressed or it pressed Enter",   // SE_QUEDO_UNA_TECLA_PULSADA_O
    "could not prepare (English)",   // NO_SE_PUDO_PREPARAR_INGLES
    "did not finish typing (English)",   // NO_TERMINO_DE_ESCRIBIR_INGLES
    "English",   // INGLES
    "did not finish typing (English, normal)",   // NO_TERMINO_DE_ESCRIBIR_INGLES_2
    "\"Slow\" is not slower than \"Normal\"",   // LENTA_NO_ES_MAS_LENTA_QUE_NORMAL
    "\"Ab1ñ@á\" in Spanish and \"A@z;\" in English: each key with its modifiers, all released at the end; \"Slow\" takes longer",   // AB1N_A_EN_ESPANOL_Y_A_Z_EN
    "could not prepare",   // NO_SE_PUDO_PREPARAR
    "did not finish typing",   // NO_TERMINO_DE_ESCRIBIR
    "%u Tab (at key %u): there should be 1, after \"usuario\"",   // TAB_EN_LA_TECLA_DEBE_HABER_1
    "pressed Enter",   // PULSO_INTRO
    "a line break or a Tab inside the text is not rejected",   // UN_SALTO_DE_LINEA_O_UN_TAB
    "starts typing a text with a line break",   // EMPIEZA_A_ESCRIBIR_UN_TEXTO_CON
    "the real USB keyboard accepts an Enter",   // EL_TECLADO_USB_DE_VERDAD_ACEPTA
    "a single Tab, between username and password; a text with a line break or Tab is not typed; the real keyboard rejects Enter",   // UN_SOLO_TAB_ENTRE_USUARIO_Y
    "the ñ in English is not rejected",   // LA_N_EN_INGLES_NO_SE_RECHAZA
    "starts typing an ñ in English",   // EMPIEZA_A_ESCRIBIR_UNA_N_EN
    "the \"~\" in Spanish is not flagged as doubtful",   // LA_EN_ESPANOL_NO_SALE_COMO
    "an \"Easy to remember\" one does not come out the same in English",   // UNA_FACIL_DE_RECORDAR_NO_SALE
    "the Spanish test text cannot be typed completely",   // EL_TEXTO_DE_PRUEBA_EN_ESPANOL_NO
    "the English test text cannot be typed completely",   // EL_TEXTO_DE_PRUEBA_EN_INGLES_NO
    "the ñ in English is not typed; the \"~\" in Spanish warns first; \"Easy to remember\" and the test texts are typed completely",   // LA_N_EN_INGLES_NO_SE_ESCRIBE_LA
    "with Caps Lock",   // CON_BLOQ_MAYUS
    "the computer's Caps Lock was not left as it was",   // EL_BLOQ_MAYUS_DEL_ORDENADOR_NO
    "with a Caps Lock that does not turn off, it does not warn",   // CON_UN_BLOQ_MAYUS_QUE_NO_SE
    "with a Caps Lock that does not turn off, it typed something",   // CON_UN_BLOQ_MAYUS_QUE_NO_SE_2
    "Caps Lock → \"Ab\" → Caps Lock, and it stays as it was; if the computer does not turn it off, nothing is typed",   // BLOQ_MAYUS_AB_BLOQ_MAYUS_Y_QUEDA
    "cancel does not stop it",   // CANCELAR_NO_PARA
    "when cancelling: %u keys, %s",   // AL_CANCELAR_TECLAS
    "the plan is still in RAM",   // EL_PLAN_SIGUE_EN_LA_RAM
    "a key pressed",   // UNA_TECLA_PULSADA
    "unplugging the cable does not stop it (or the plan is still in RAM)",   // AL_QUITAR_EL_CABLE_NO_PARA_O_EL
    "if the computer does not take the keys, it does not stop",   // SI_EL_ORDENADOR_NO_RECOGE_LAS
    "cancel stops after 3 keys and releases everything; unplugging the cable stops it (after %lu reports); if the computer does not take them, it stops; the plan always leaves RAM",   // CANCELAR_PARA_TRAS_3_TECLAS_Y
    "the countdown (3) does not appear on top, with the keyboard for it",   // NO_SALE_LA_CUENTA_ATRAS_3_ENCIMA
    "it cancels by itself, without touching anything",   // SE_CANCELA_SOLA_SIN_TOCAR_NADA
    "a key does not cancel it (or it typed something)",   // UNA_TECLA_NO_LA_CANCELA_O
    "when cancelling, the keyboard does not go back to the previous screen",   // AL_CANCELAR_EL_TECLADO_NO_VUELVE
    "Back does not cancel it",   // ATRAS_NO_LA_CANCELA
    "does not finish typing: %s",   // NO_TERMINA_DE_ESCRIBIR
    "typed %u keys (it should be 11, without Enter)",   // ESCRIBIO_TECLAS_DEBIAN_SER_11
    "with \"~\" it does not warn first (or the focus is not on \"Cancel\")",   // CON_NO_AVISA_ANTES_O_EL_FOCO_NO
    "the warning's \"Cancel\" does not cancel",   // CANCELAR_DEL_AVISO_NO_CANCELA
    "3 s countdown on top of everything; a key and Back cancel it without typing anything; complete, it types the 11 keys and reports; with \"~\", first the warning",   // CUENTA_ATRAS_DE_3_S_ENCIMA_DE
    "with the vault locked it starts typing",   // CON_LA_BOVEDA_BLOQUEADA_EMPIEZA
    "locking in the middle of the countdown does not stop it",   // BLOQUEAR_EN_MITAD_DE_LA_CUENTA
    "without a computer it starts typing",   // SIN_ORDENADOR_EMPIEZA_A_ESCRIBIR
    "the buttons are not grey without a computer and in color with one",   // LOS_BOTONES_NO_SE_PINTAN_EN_GRIS
    "locked it does not start and locking stops it; without a computer it does not start; buttons grey without a computer and in color with one",   // BLOQUEADA_NO_EMPIEZA_Y_BLOQUEAR
    "the plan is not in PSRAM",   // EL_PLAN_NO_ESTA_EN_LA_PSRAM
    "does not start",   // NO_EMPIEZA_2
    "the keys already typed are not erased from RAM",   // LAS_TECLAS_YA_ESCRITAS_NO_SE
    "when finished, the plan is still in RAM",   // AL_ACABAR_EL_PLAN_SIGUE_EN_LA
    "free internal RAM dropped %ld bytes",   // LA_RAM_INTERNA_LIBRE_BAJO_BYTES
    "the plan goes in PSRAM, each key is erased when typed and at the end it leaves entirely; internal RAM: %+ld B",   // EL_PLAN_VA_EN_LA_PSRAM_CADA
    "the layout, the speed or the rhythm are not saved in the NVS",   // LA_DISTRIBUCION_O_LA_VELOCIDAD
    "they could not be left as they were",   // NO_SE_PUDIERON_DEJAR_COMO
    "saved in the NVS (key \"usb\") and left as they were: %s, %s, natural rhythm: %s; changing the language does not touch them",   // SE_GUARDAN_EN_LA_NVS_CLAVE_USB_Y
    "without natural rhythm, the pauses are not all equal (%u and %u ms)",   // SIN_RITMO_NATURAL_LAS_PAUSAS_NO
    "with natural rhythm, a pause is out of range: %u ms (it must be from %u to %u)",   // CON_RITMO_NATURAL_UNA_PAUSA_SE
    "with natural rhythm, the pauses hardly change (%u different)",   // CON_RITMO_NATURAL_LAS_PAUSAS_CASI
    "with natural rhythm, the average pause is %u ms (it must be from %u to %u)",   // CON_RITMO_NATURAL_LA_MEDIA
    "pauses from %u to %u ms (average: %u; without natural rhythm, always %u), %u different",   // PAUSAS_DE_A_MS_MEDIA_SIN_RITMO
    "%s%srecording… (if the power was cut, it will be closed with what was recorded)",   // GRABANDO_SI_SE_CORTO_LA_LUZ_SE
    " · recovered after a power cut",   // RECUPERADA_TRAS_UN_CORTE
    "Could not save to the microSD: nothing has been recorded. (E-AUD-06)",   // NO_SE_PUDO_GUARDAR_EN_LA_MICROSD_5
    "One moment: something else is finishing.",   // UN_MOMENTO_ESTA_TERMINANDO_OTRA
    "Saving… Try again in a moment.",   // GUARDANDO_VUELVE_A_INTENTARLO_EN
    "There are already 200 recordings: delete one to record another.",   // YA_HAY_200_GRABACIONES_BORRA
    "The free space of the microSD cannot be read. (E-AUD-07)",   // NO_SE_PUEDE_LEER_EL_ESPACIO
    "There is very little space left on the microSD: it cannot record. Delete something first.",   // QUEDA_MUY_POCO_ESPACIO_EN_LA
    "There is no memory (PSRAM) to record. (E-AUD-08)",   // NO_HAY_MEMORIA_PSRAM_PARA_GRABAR
    "The random generator is not responding: it cannot encrypt. (E-TRNG-12)",   // EL_GENERADOR_ALEATORIO_NO_2
    "Could not create the recordings folder on the microSD. (E-AUD-09)",   // NO_SE_PUDO_CREAR_LA_CARPETA_DE
    "It cannot record: %s.",   // NO_SE_PUEDE_GRABAR
    "There is no memory to record. (E-AUD-10)",   // NO_HAY_MEMORIA_PARA_GRABAR
    "Little space on the microSD: only %s fit. It will stop by itself then.",   // POCO_ESPACIO_EN_LA_MICROSD_SOLO
    " Note: the microSD was slow and some sound was lost.",   // OJO_LA_MICROSD_IBA_LENTA_Y_SE
    " Note: %lu small pieces of sound were lost.",   // OJO_SE_PERDIERON_TROCITOS_DE
    " No dropouts.",   // SIN_CORTES
    "Recording saved (%s).%s%s",   // GRABACION_GUARDADA
    " The sound hit the maximum (it will sound distorted): try \"Microphone: Low\".",   // EL_SONIDO_LLEGO_AL_TOPE_SONARA
    "The recording is on the microSD, but it could not be added to the list: it will fix itself in a moment or when you come back. (E-AUD-11)",   // LA_GRABACION_ESTA_EN_LA_MICROSD
    "The microSD failed while saving the sound: what was recorded up to that moment will be kept. (E-AUD-12)",   // LA_MICROSD_FALLO_AL_GUARDAR_EL
    "It cannot be played: %s.",   // NO_SE_PUEDE_ESCUCHAR
    "There is no memory (PSRAM) to play. (E-AUD-13)",   // NO_HAY_MEMORIA_PSRAM_PARA
    "One moment: the background task is busy.",   // UN_MOMENTO_LA_TAREA_DE_FONDO
    "This recording is damaged from here on (it does not decrypt): it has stopped. (E-AUD-14)",   // ESTA_GRABACION_ESTA_DANADA_A
    "This recording is damaged (a piece does not decrypt): it has stopped. (E-AUD-15)",   // ESTA_GRABACION_ESTA_DANADA_UN
    "While playing it cut out %lu times (%lu without sound in time).",   // AL_SONAR_SE_CORTO_VECES_SIN
    "It played completely, without dropouts.",   // HA_SONADO_ENTERA_SIN_CORTES
    "Recording deleted (overwritten with zeros and deleted).",   // GRABACION_BORRADA_SOBRESCRITA
    "Recording deleted from the microSD; the list will be fixed when you come back.",   // GRABACION_BORRADA_DE_LA_MICROSD
    "Deleted from the microSD, but the card failed while overwriting it with zeros first. It is encrypted: it cannot be played without your password. (E-AUD-18)",   // BORRADA_SIN_SOBRESCRIBIR_ENTERA
    "Deleting in a moment…",   // BORRANDO_EN_UN_MOMENTO
    "Deleting securely (overwriting with zeros)…",   // BORRANDO_DE_FORMA_SEGURA
    "Deleting securely… %u %%",   // BORRANDO_DE_FORMA_SEGURA_2
    "Could not delete it from the microSD (was it removed?). The recording is still in the list. (E-AUD-16)",   // NO_SE_PUDO_BORRAR_DE_LA_MICROSD
    "Delete \"%s\"? It is overwritten with zeros and deleted. It cannot be undone.",   // BORRAR_SE_SOBRESCRIBE_CON_CEROS
    "\xEF\x8B\xAD" "  Delete",   // BORRAR_4
    "Cancel",   // CANCELAR_2
    "Name saved.",   // NOMBRE_GUARDADO
    "Could not save the name to the microSD. (E-AUD-17)",   // NO_SE_PUDO_GUARDAR_EL_NOMBRE_EN
    "Type a name.",   // ESCRIBE_UN_NOMBRE
    "Saving something else: try again in a moment.",   // GUARDANDO_OTRA_COSA_VUELVE_A
    "Stop and save",   // PARAR_Y_GUARDAR
    "Saving…",   // GUARDANDO_2
    "Record",   // GRABAR
    "Microphone key: starts and stops. Up to 2 hours.",   // TECLA_DEL_MICROFONO_EMPIEZA_Y_2
    "Microphone key: starts and stops. There is very little space left on the microSD.",   // TECLA_DEL_MICROFONO_EMPIEZA_Y_3
    "Microphone key: starts and stops. Up to 2 hours per recording.",   // TECLA_DEL_MICROFONO_EMPIEZA_Y_4
    "Microphone key: starts and stops. Up to %s (what fits on the microSD).",   // TECLA_DEL_MICROFONO_EMPIEZA_Y_5
    "Encrypted while recording. Leaving or the microphone key stop it and save it. If it locks, it keeps recording.",   // CIFRADO_MIENTRAS_GRABA_BLOQUEAR
    "RECORDING  %s / %s",   // GRABANDO_TIEMPO
    "No recordings yet.",   // AUN_NO_HAY_GRABACIONES
    "Recorder",   // GRABADORA
    "RECORDING  0:00",   // GRABANDO_0_00
    "Microphone:",   // MICROFONO_2
    "Recordings",   // GRABACIONES
    "(no longer there)",   // YA_NO_ESTA
    "\xEF\x81\x8C" "  Pause",   // PAUSA
    "\xEF\x81\x8B" "  Play",   // ESCUCHAR
    "Volume %u",   // VOLUMEN
    "Save or discard changes? You have changed the name of the recording.",   // GUARDAR_O_DESCARTAR_CAMBIOS_HAS
    "Discard",   // DESCARTAR
    "Stay here",   // SEGUIR_AQUI
    "Play",   // ESCUCHAR_2
    "Volume",   // VOLUMEN_2
    "Name:",   // NOMBRE
    "Recording name",   // NOMBRE_DE_LA_GRABACION
    "\xEF\x83\x87" "  Save name",   // GUARDAR_NOMBRE
    "\xEF\x8B\xAD" "  Delete (secure deletion)",   // BORRAR_BORRADO_SEGURO
    "2 hours reached (the maximum): it has stopped and saved.",   // YA_VAN_2_HORAS_LO_MAXIMO_SE_HA
    "Nothing more fits on the microSD: it has stopped and saved.",   // NO_CABE_MAS_EN_LA_MICROSD_SE_HA
    "Battery very low: it has stopped and saved what was recorded.",   // BATERIA_MUY_BAJA_SE_HA_PARADO_Y
    "No sound is coming from the microphone (through either of its two pairs).",   // NO_LLEGA_SONIDO_DEL_MICROFONO
    "the Recorder is still busy (saving, recovering or deleting) after 30 s",   // LA_GRABADORA_SIGUE_OCUPADA
    "the test vault is not ready",   // LA_BOVEDA_DE_PRUEBA_NO_ESTA_2
    "test vault in %s",   // BOVEDA_DE_PRUEBA_EN
    "the test was cut short (did the vault lock?): nothing has been touched",   // LA_PRUEBA_SE_CORTO_SE_BLOQUEO_LA
    "when finished, the Recorder stays busy",   // AL_TERMINAR_LA_GRABADORA_SE
    "does not start recording: %s",   // NO_EMPIEZA_A_GRABAR
    "does not get to record (step %d)",   // NO_LLEGA_A_GRABAR_PASO
    "does not finish saving (step %d)",   // NO_TERMINA_DE_GUARDAR_PASO
    "it is not in the list",   // NO_ESTA_EN_LA_LISTA_2
    "it is still \"recording\" in the list",   // SIGUE_GRABANDO_EN_LA_LISTA
    "the recording is not in the list",   // LA_GRABACION_NO_ESTA_EN_LA_LISTA
    "the .wav does not open (does it not decrypt, or is the end missing?)",   // EL_WAV_NO_SE_ABRE_NO_DESCIFRA_O
    "the list says %lu bytes and the file %lu",   // LA_LISTA_DICE_BYTES_Y_EL_ARCHIVO
    "a block does not decrypt (from byte %lu of the .wav)",   // UN_BLOQUE_NO_DESCIFRA_A_PARTIR
    "the .wav has %lu bytes and should have %lu",   // EL_WAV_TIENE_BYTES_Y_DEBERIA
    "the .wav header is not the expected one",   // LA_CABECERA_DEL_WAV_NO_ES_LA
    "sample %lu is not the one that was recorded",   // LA_MUESTRA_NO_ES_LA_QUE_SE_GRABO
    "RECORDING",   // GRABANDO
    "while recording it is not marked as \"recording\" in the list",   // MIENTRAS_GRABA_NO_ESTA_APUNTADA
    "while recording the \"RECORDING\" warning is not shown",   // MIENTRAS_GRABA_NO_SE_VE_EL_AVISO
    "while recording the button does not say \"Stop and save\"",   // MIENTRAS_GRABA_EL_BOTON_NO_DICE
    "after stopping the \"RECORDING\" warning is still there",   // AL_PARAR_SIGUE_EL_AVISO_GRABANDO
    "there are %u new recordings instead of 1",   // HAY_GRABACIONES_NUEVAS_EN_VEZ_DE
    "it does not end up as saved in the list",   // NO_QUEDA_COMO_GUARDADA_EN_LA
    "it has %lu bytes of audio (expected ~1.5–3 s)",   // TIENE_BYTES_DE_AUDIO_ESPERABA_1
    "%lu bytes of audio were lost",   // SE_PERDIERON_BYTES_DE_AUDIO
    "the file is %ld bytes and should be %lu",   // EL_ARCHIVO_MIDE_BYTES_Y_DEBERIA
    "the file cannot be read",   // NO_SE_PUEDE_LEER_EL_ARCHIVO
    "the file header is not that of an encrypted recording",   // LA_CABECERA_DEL_ARCHIVO_NO_ES_LA
    "the sound can be read unencrypted on the microSD!",   // EL_SONIDO_SE_LEE_SIN_CIFRAR_EN
    "%s encrypted in %lu blocks; red warning visible; decrypts the same, nothing in plain text",   // CIFRADOS_EN_BLOQUES_AVISO_ROJO
    "the recording from the previous test is missing",   // FALTA_LA_GRABACION_DE_LA_PRUEBA
    "does not start playing: %s",   // NO_EMPIEZA_A_SONAR
    "it does not use the PSRAM copy (no memory?)",   // NO_USA_LA_COPIA_DE_LA_PSRAM_NO
    "Pause",   // PAUSA_2
    "while playing, the button does not say \"Pause\"",   // MIENTRAS_SUENA_EL_BOTON_NO_DICE
    "it takes more than 0.5 s to start playing",   // TARDA_MAS_DE_0_5_S_EN_EMPEZAR_A
    "opening the recording does not prepare its key (so it would be slow to start playing)",   // GP_LLAVE_NO_SE_PREPARA
    "it takes %lu ms to start playing (with the key prepared it should not take more than 150 ms)",   // GP_TARDA_EN_EMPEZAR
    "\"Pause\" does not stop",   // PAUSA_NO_PARA
    "with the pause the copy is released (it must stay until it finishes or you leave)",   // CON_LA_PAUSA_SE_SUELTA_LA_COPIA
    "the pause does not remember where it was (byte %lu; it was at %lu)",   // LA_PAUSA_NO_RECUERDA_POR_DONDE
    "does not finish playing",   // NO_TERMINA_DE_SONAR
    "does not reach the end: %s",   // NO_LLEGA_AL_FINAL
    "while playing it cut out %lu times (%lu without sound in time)",   // AL_SONAR_SE_CORTO_VECES_SIN_2
    "when finished it does not go back to the start",   // AL_TERMINAR_NO_VUELVE_AL
    "when finished the PSRAM copy is not released",   // AL_TERMINAR_NO_SE_SUELTA_LA
    "after playing, %ld B of internal RAM are missing",   // TRAS_ESCUCHAR_FALTAN_B_DE_RAM
    "starts in %lu ms; complete without dropouts from the PSRAM copy (redrawing the screen); pauses and resumes at byte %lu; copy released at the end",   // EMPIEZA_EN_MS_ENTERA_SIN_CORTES
    "the recording from the first test is missing",   // FALTA_LA_GRABACION_DE_LA_PRIMERA
    "uses the copy although it was asked without it",   // USA_LA_COPIA_AUNQUE_SE_PIDIO_SIN
    "without a copy (like recordings longer than 2 min): decrypting from the microSD in chunks, complete and without dropouts, redrawing the screen",   // SIN_COPIA_COMO_LAS_GRABACIONES
    "could not write the test recording to the microSD",   // NO_SE_PUDO_ESCRIBIR_LA_GRABACION
    "Long test",   // PRUEBA_LARGA
    "does not start playing with the copy: %s",   // NO_EMPIEZA_A_SONAR_CON_LA_COPIA
    "the jump back stops the sound",   // EL_SALTO_ATRAS_PARA_EL_SONIDO
    "−10 s does not go back to the start (byte %lu)",   // N_10_S_NO_VUELVE_AL_PRINCIPIO_BYTE
    "what was decrypted in PSRAM is not what was recorded",   // LO_DESCIFRADO_EN_LA_PSRAM_NO_ES
    "the copy does not become complete while playing",   // LA_COPIA_NO_LLEGA_A_ESTAR_ENTERA
    "8 s: starts in %lu ms, fully decrypted in %lu ms while playing (every sample right); −10 s at once; no dropouts",   // N_8_S_EMPIEZA_EN_MS_DESCIFRADA
    "does not play with the copy: %s",   // NO_SUENA_CON_LA_COPIA
    "when leaving, the copy is not released",   // AL_SALIR_LA_COPIA_NO_SE_SUELTA
    "when leaving, the copy is not zeroed (%lu of %lu bytes)",   // AL_SALIR_LA_COPIA_NO_QUEDA_A
    "during the pause the copy does not stay",   // EN_LA_PAUSA_NO_SE_QUEDA_LA_COPIA
    "when locking, the copy is not released",   // AL_BLOQUEAR_LA_COPIA_NO_SE
    "when locking, the copy is not zeroed (%lu of %lu bytes)",   // AL_BLOQUEAR_LA_COPIA_NO_QUEDA_A
    "the second one does not play with the copy",   // LA_SEGUNDA_NO_SUENA_CON_LA_COPIA
    "the deletion does not finish",   // EL_BORRADO_NO_TERMINA
    "when deleting it, the copy is not zeroed (%lu of %lu bytes)",   // AL_BORRARLA_LA_COPIA_NO_QUEDA_A
    "the deleted recording is still in the list",   // LA_GRABACION_BORRADA_SIGUE_EN_LA
    "%ld B of PSRAM are missing after releasing the copies",   // FALTAN_B_DE_PSRAM_TRAS_SOLTAR
    "zeroed (checked byte by byte: %lu bytes) and released when leaving, when locking and when deleting the one playing",   // A_CERO_COMPROBADO_BYTE_A_BYTE
    ".wav of %lu bytes (16 kHz, mono): header right and every sample the same, decrypted in chunks",   // WAV_DE_BYTES_16_KHZ_MONO
    "outside the Recorder, the microphone key starts recording",   // FUERA_DE_LA_GRABADORA_LA_TECLA
    "the key does not start recording: %s",   // LA_TECLA_NO_EMPIEZA_A_GRABAR
    "the key does not stop the recording",   // LA_TECLA_NO_PARA_LA_GRABACION
    "the new recording does not appear in the list",   // NO_APARECE_LA_GRABACION_NUEVA_EN
    "the recording was not saved correctly",   // LA_GRABACION_NO_SE_GUARDO_BIEN
    "starts and stops with the key (%s); outside its screen it does nothing",   // EMPIEZA_Y_PARA_CON_LA_TECLA
    "with the microSD almost full it starts recording",   // CON_LA_MICROSD_CASI_LLENA_SE
    "very little space",   // MUY_POCO_ESPACIO
    "with the microSD almost full it does not warn (it says \"%s\")",   // CON_LA_MICROSD_CASI_LLENA_NO
    "with the microSD almost full it adds a recording",   // CON_LA_MICROSD_CASI_LLENA_APUNTA
    "with 1 GB free it does not start: %s",   // CON_1_GB_LIBRE_NO_EMPIEZA
    "does not finish saving",   // NO_TERMINA_DE_GUARDAR
    "with 1 GB free the limit is %lu bytes, not 2 h",   // CON_1_GB_LIBRE_EL_LIMITE_ES
    "with 1 GB free it warns of little space",   // CON_1_GB_LIBRE_AVISA_DE_POCO
    "with 40 s free it does not start: %s",   // CON_40_S_LIBRES_NO_EMPIEZA
    "only 0:40 fit",   // SOLO_CABEN_0_40
    "with 40 s free the limit is %lu bytes",   // CON_40_S_LIBRES_EL_LIMITE_ES
    "with 40 s free it does not warn (\"%s\")",   // CON_40_S_LIBRES_NO_AVISA
    "does not stop by itself when reaching the limit",   // NO_SE_PARA_SOLA_AL_LLEGAR_AL
    "when reaching the limit it is not saved",   // AL_LLEGAR_AL_LIMITE_NO_SE_GUARDA
    "when reaching the limit it saves %lu bytes instead of 40000",   // AL_LLEGAR_AL_LIMITE_GUARDA_BYTES
    "almost full: warns and does not record; with 40 s: warns and stops there; the limit cuts exactly and saves",   // CASI_LLENA_AVISA_Y_NO_GRABA_CON
    "does not get to record",   // NO_LLEGA_A_GRABAR
    "locking gets stuck waiting for the Recorder",   // EL_BLOQUEO_SE_QUEDA_ESPERANDO_A
    "when locking, what was recorded is not saved",   // AL_BLOQUEAR_NO_SE_GUARDA_LO
    "after rereading the database it is not marked as saved",   // TRAS_RELEER_LA_BASE_DE_DATOS_NO
    "with the public key; when locking it keeps recording without the vault and, on sign-in, it is complete in the list (%s)",   // AL_BLOQUEAR_SIGUE_GRABANDO
    "does not write to the microSD",   // NO_ESCRIBE_EN_LA_MICROSD
    "the writer does not stop",   // EL_ESCRITOR_NO_PARA
    "could not prepare the cut on the card",   // NO_SE_PUDO_PREPARAR_EL_CORTE_EN
    "after the cut it is not marked as \"recording\" in the list",   // TRAS_EL_CORTE_NO_ESTA_COMO
    "the cut recording was deleted instead of recovered",   // LA_GRABACION_CORTADA_SE_BORRO_EN
    "the cut recording is not recovered",   // LA_GRABACION_CORTADA_NO_SE
    "it is not marked as \"recovered\"",   // NO_QUEDA_MARCADA_COMO_RECUPERADA
    "recovers %lu bytes and there were %lu complete",   // RECUPERA_BYTES_Y_HABIA_ENTEROS
    "what was recovered was not saved in the list",   // LO_RECUPERADO_NO_SE_GUARDO_EN_LA
    "closed with what was recorded (%s, %lu complete blocks); the half chunk, left out",   // SE_CERRO_CON_LO_GRABADO_BLOQUES
    "does not notice that the name has changed",   // NO_NOTA_QUE_EL_NOMBRE_HA
    "leaves without asking \"Save or discard?\"",   // SALE_SIN_PREGUNTAR_GUARDAR_O
    "\"Discard\" does not leave the previous name",   // DESCARTAR_NO_DEJA_EL_NOMBRE_DE
    "the second time it leaves without asking",   // LA_SEGUNDA_VEZ_SALE_SIN
    "the name does not finish saving",   // EL_NOMBRE_NO_TERMINA_DE
    "\"Save\" does not change the name",   // GUARDAR_NO_CAMBIA_EL_NOMBRE
    "the new name did not reach the card",   // EL_NOMBRE_NUEVO_NO_LLEGO_A_LA
    "\"Delete\" does not ask first",   // BORRAR_NO_PREGUNTA_ANTES
    "the file is still on the microSD",   // EL_ARCHIVO_SIGUE_EN_LA_MICROSD
    "it is still in the list",   // SIGUE_EN_LA_LISTA
    "after rereading the database it shows up again",   // TRAS_RELEER_LA_BASE_DE_DATOS
    "name with ñ and accents saved; asks when leaving; deleted (with zeros) from the index and from the card",   // NOMBRE_CON_N_Y_TILDES_GUARDADO
    "there is no test recording left",   // NO_QUEDA_NINGUNA_GRABACION_DE
    "the recording is not inside the vault folder",   // LA_GRABACION_NO_ESTA_DENTRO_DE
    "the recording cannot be read",   // NO_SE_PUEDE_LEER_LA_GRABACION
    "could not prepare the test copy",   // NO_SE_PUDO_PREPARAR_LA_COPIA_DE
    "when the vault folder is deleted the recording remains",   // AL_BORRAR_LA_CARPETA_DE_LA
    "when the vault folder is set aside, the recording does not go with it",   // AL_APARTAR_LA_CARPETA_DE_LA
    "when what was set aside is deleted the recording remains",   // AL_BORRAR_LO_APARTADO_QUEDA_LA
    "could not delete the test folder",   // NO_SE_PUDO_BORRAR_LA_CARPETA_DE
    "they are inside the vault folder: self-destruct and duress take them away",   // ESTAN_DENTRO_DE_LA_CARPETA_DE_LA
    "the microphone (ES7210) does not respond over I2C",   // EL_MICROFONO_ES7210_NO_RESPONDE_2
    "there is no PSRAM for the test",   // NO_HAY_PSRAM_PARA_LA_PRUEBA
    "with pair %s the microphone does not start: %s",   // CON_LA_PAREJA_EL_MICROFONO_NO
    "the chip did not confirm %u of %u writes (id %s, with clock %s, with STOP %s)",   // EL_CHIP_NO_CONFIRMO_DE
    "not readable (id %s, with clock %s, with STOP %s): written completely; %u writes with ACK; gain %s, 0x12 %02X",   // NO_SE_LEE_ID_CON_RELOJ_CON_STOP
    "pair %s: gain read %s, written %s (id %s, with clock %s, with STOP %s)",   // PAREJA_GANANCIA_LEIDA_ESCRITA_ID
    "readable %s (id %s/%s/%s); gain %s right in %u pairs; 0x12 %s; %u writes with ACK",   // SE_LEE_ID_GANANCIA_BIEN_EN
    "with clock",   // CON_RELOJ
    "with STOP",   // CON_STOP
    "does not stick",   // NO_SE_QUEDA
    "the microphone does not start or no sound arrives: %s",   // EL_MICROFONO_NO_EMPIEZA_O_NO
    "with High only %d dB more arrives than with Low (Low %d/%d, High %d/%d dBFS; gains %d and %d dB): the gain does not change",   // CON_ALTA_LLEGA_SOLO_DB_MAS_QUE
    "Low %d/%d dBFS, High %d/%d dBFS: High arrives %d dB louder (gains %d and %d dB)",   // BAJA_DBFS_ALTA_DBFS_ALTA_LLEGA
    "could not record the silence (%u samples): %s",   // NO_SE_PUDO_GRABAR_EL_SILENCIO
    "could not save in the NVS",   // NO_SE_PUDO_GUARDAR_EN_LA_NVS
    "no fixed tones (the strongest: %d Hz, +%d dB; %d are needed): no filter needed",   // SIN_TONOS_FIJOS_EL_QUE_MAS_HZ_DB
    "no fixed tones: no filter needed",   // SIN_TONOS_FIJOS_NO_HACE_FALTA
    "%s%s%s: could not record with the filter: %s",   // NO_SE_PUDO_GRABAR_CON_EL_FILTRO
    "fixed tone %s%s%s: the filter does not remove it (not saved)",   // TONO_FIJO_EL_FILTRO_NO_LO_QUITA
    "2 fixed tones: %s, %s with the filter; saved: the Recorder removes them",   // N_2_TONOS_FIJOS_CON_EL_FILTRO
    "1 fixed tone: %s with the filter; saved: the Recorder removes it",   // N_1_TONO_FIJO_CON_EL_FILTRO
    "less than 0.25 s of sound arrived",   // LLEGO_MENOS_DE_0_25_S_DE_SONIDO
    "pair %s does not start or does not arrive in time: %s",   // LA_PAREJA_NO_EMPIEZA_O_NO_LLEGA
    "%s: silent",   // MUDOS
    "%s: %d/%d dB, %lu jumps",   // DB_SALTOS
    "nothing arrives through any pair (%s; %s)",   // NO_LLEGA_NADA_POR_NINGUNA_PAREJA
    "%s; %s; %s. Using %s",   // SE_USA_LA
    "the microphone does not start or does not stop: %s",   // EL_MICROFONO_NO_EMPIEZA_O_NO_2
    "the second time the microphone fails: %s",   // LA_SEGUNDA_VEZ_EL_MICROFONO
    "could not write to the microSD at the same time (the test load)",   // NO_SE_PUDO_ESCRIBIR_EN_LA
    "with the screen and the microSD working, %lu chunks of sound were lost",   // CON_LA_PANTALLA_Y_LA_MICROSD
    "%lu chunks of sound were lost",   // SE_PERDIERON_TROZOS_DE_SONIDO
    "%lu bytes per second arrive instead of 32000 (16 kHz)",   // LLEGAN_BYTES_POR_SEGUNDO_EN_VEZ
    "while recording it uses %ld B of internal RAM (what was agreed: about 5 KB)",   // MIENTRAS_GRABA_USA_B_DE_RAM
    "after recording the first time, %ld B of internal RAM are missing",   // TRAS_GRABAR_LA_PRIMERA_VEZ
    "each time it records it keeps %ld B of internal RAM",   // CADA_VEZ_QUE_GRABA_SE_QUEDA_B_DE
    "%lu B/s, 0 dropouts under load; internal RAM %ld B only while recording; free stack %lu B; peak %d dBFS, clipping %lu/1000; mics %s",   // B_S_0_CORTES_CON_CARGA_RAM
    "the speaker does not play or does not finish: %s",   // EL_ALTAVOZ_NO_SUENA_O_NO_TERMINA
    "from the copy, the speaker fails: %s",   // DESDE_LA_COPIA_EL_ALTAVOZ_FALLA
    "while playing it uses %ld B of internal RAM (what was agreed: about 5 KB)",   // MIENTRAS_SUENA_USA_B_DE_RAM
    "after playing the first time, %ld B of internal RAM are missing",   // TRAS_SONAR_LA_PRIMERA_VEZ_FALTAN
    "each time it plays it keeps %ld B of internal RAM",   // CADA_VEZ_QUE_SUENA_SE_QUEDA_B_DE
    "0.5 s of sound take %lu ms (ring) and %lu ms (copy) to play",   // N_0_5_S_DE_SONIDO_TARDAN_MS_ANILLO
    "through the ring, the sound cut out %lu times (redrawing)",   // POR_EL_ANILLO_EL_SONIDO_SE_CORTO
    "from the copy, the sound cut out %lu times (redrawing)",   // DESDE_LA_COPIA_EL_SONIDO_SE
    "0.5 s complete in %lu ms (ring) and %lu ms (copy), no dropouts while redrawing; %ld B of internal RAM only while playing",   // N_0_5_S_ENTEROS_EN_MS_ANILLO_Y_MS
    "Deleted.",   // BORRADA
    "Saved (encrypted on the microSD).",   // GUARDADO_CIFRADO_EN_LA_MICROSD
    "Saving the previous change… One moment.",   // GUARDANDO_LO_ANTERIOR_UN_MOMENTO
    "There is no memory to save or the vault is busy: nothing has changed. (E-BD-04)",   // NO_HAY_MEMORIA_PARA_GUARDAR_O_LA
    "The vault is not open",   // LA_BOVEDA_NO_ESTA_ABIERTA
    "The chosen place no longer exists",   // EL_LUGAR_ELEGIDO_YA_NO_EXISTE
    "No GPS position",   // SIN_POSICION_DEL_GPS
    "The Wi-Fi is already working: wait a few seconds.",   // EL_WI_FI_YA_ESTA_TRABAJANDO
    "No memory for the Wi-Fi. (E-RED-15)",   // SIN_MEMORIA_PARA_EL_WI_FI
    "Could not turn on the Wi-Fi (memory?). (E-RED-16)",   // NO_SE_PUDO_ENCENDER_EL_WI_FI_2
    "%u networks found (the Wi-Fi is already off).",   // REDES_ENCONTRADAS_EL_WI_FI_YA
    "Could not connect. (E-RED-17)",   // NO_SE_PUDO_CONECTAR
    "No saved networks",   // SIN_REDES_GUARDADAS
    "No saved network nearby",   // SIN_RED_GUARDADA_CERCA
    "No connection",   // SIN_CONEXION
    "Connected to \"%s\" (signal %s).",   // CONECTADO_A_SENAL
    "Time set from the internet.",   // HORA_PUESTA_POR_INTERNET
    "Internet time: OK.",   // HORA_DE_INTERNET_BIEN
    "Internet time: %s.",   // HORA_DE_INTERNET
    "Weather: %s °C, %s.",   // TIEMPO_C
    "No weather response",   // SIN_RESPUESTA_DEL_TIEMPO
    "Wi-Fi off.",   // WI_FI_APAGADO
    "Wi-Fi busy",   // WI_FI_OCUPADO
    "No data",   // SIN_DATOS
    "No saved Wi-Fi networks",   // SIN_REDES_WI_FI_GUARDADAS
    "Turn on the Wi-Fi for a moment to set the time from the internet?",   // ENCENDER_EL_WI_FI_UN_MOMENTO
    "Turn on the Wi-Fi for a moment to update the weather and the time?",   // ENCENDER_EL_WI_FI_UN_MOMENTO_2
    "Turn on the Wi-Fi for a moment to update the weather?",   // ENCENDER_EL_WI_FI_UN_MOMENTO_3
    "\xEF\x87\xAB" "  Yes, connect",   // SI_CONECTAR
    "\xEF\x80\x8D" "  Not now",   // AHORA_NO
    "Updating…",   // ACTUALIZANDO
    "Waiting for the internet time…",   // ESPERANDO_LA_HORA_DE_INTERNET
    "Set the time in Settings",   // PON_LA_HORA_EN_CONFIGURACION
    "Waiting for the GPS time…",   // ESPERANDO_LA_HORA_DEL_GPS
    "Connect: asking first",   // CONECTARSE_PREGUNTANDO_ANTES
    "Connect: by itself (without asking)",   // CONECTARSE_SOLO_SIN_PREGUNTAR
    "Saved networks (%u of %u)",   // REDES_GUARDADAS_DE
    "Open (no password)",   // ABIERTA_SIN_CONTRASENA
    "With password",   // CON_CONTRASENA
    "None yet: scan for nearby networks or add one by hand.",   // NINGUNA_TODAVIA_BUSCA_LAS_REDES
    "Testing: the Wi-Fi turns on for a few seconds…",   // PROBANDO_EL_WI_FI_SE_ENCIENDE
    "The Wi-Fi is off. It only turns on for a moment for the weather, the internet time or scanning for networks, and turns off when done. It only connects to the networks on this list (saved encrypted in the vault, with their password).",   // EL_WI_FI_ESTA_APAGADO_SE
    "Scan for nearby networks",   // BUSCAR_REDES_CERCANAS
    "To add one",   // PARA_ANADIR_UNA
    "Add a network by hand",   // ANADIR_UNA_RED_A_MANO
    "If it does not appear when scanning (hidden network)",   // SI_NO_APARECE_AL_BUSCAR_RED
    "Tap to change it",   // TOCA_PARA_CAMBIARLO
    "Test the connection",   // PROBAR_LA_CONEXION
    "Connects to the saved network with the strongest signal, asks for the time and the weather, and turns off",   // SE_CONECTA_A_LA_RED_GUARDADA_CON
    "Signal %s · %s%s",   // SENAL
    "open",   // ABIERTA
    "with password",   // CON_CONTRASENA_2
    " · already saved",   // YA_GUARDADA
    "Scanning for networks… (the Wi-Fi turns on for a few seconds)",   // BUSCANDO_REDES_EL_WI_FI_SE
    "Nearby networks",   // REDES_CERCANAS
    "\xEF\x80\xA1" "  Scan again",   // BUSCAR_OTRA_VEZ
    "Tap a network to save it (it will ask for its password).",   // TOCA_UNA_RED_PARA_GUARDARLA_TE
    "Saved network",   // RED_GUARDADA
    "New network",   // RED_NUEVA
    "There is already a saved network with that name.",   // YA_HAY_UNA_RED_GUARDADA_CON_ESE
    "There are already 20 saved networks: delete one first.",   // YA_HAY_20_REDES_GUARDADAS_BORRA
    "No memory: it has not been saved. (E-BD-05)",   // SIN_MEMORIA_NO_SE_HA_GUARDADO
    "Delete this network? The T-Deck will no longer connect to it.",   // BORRAR_ESTA_RED_EL_T_DECK_YA_NO
    "Save or discard changes?",   // GUARDAR_O_DESCARTAR_CAMBIOS
    "\xEF\x80\x8D" "  Discard",   // DESCARTAR_2
    "\xEF\x8C\x84" "  Keep editing",   // SEGUIR_EDITANDO
    "Network name (SSID)",   // NOMBRE_DE_LA_RED_SSID
    "Exact name (capitals included)",   // NOMBRE_EXACTO_MAYUSCULAS
    "Wi-Fi password",   // CONTRASENA_DEL_WI_FI
    "Empty if the network is open",   // VACIA_SI_LA_RED_ES_ABIERTA
    "It is saved encrypted in the vault (never in the NVS). No ñ or accents: Wi-Fi does not accept them.",   // SE_GUARDA_CIFRADA_EN_LA_BOVEDA
    "From the internet (NTP), with a saved network. Valid for verification codes.",   // POR_INTERNET_NTP_CON_UNA_RED
    "You set it. It is lost when turning off and is not valid for verification codes.",   // LA_PONES_TU_SE_PIERDE_AL_APAGAR
    "The GPS gives it when it sees the satellites. Valid for verification codes.",   // LA_DA_EL_GPS_AL_VER_LOS
    "%02d:%02d:%02d · %s\nSet by %s",   // PUESTA_POR
    "No time yet. %s",   // SIN_HORA_TODAVIA
    "Source: %s",   // ORIGEN
    "Other",   // OTRA
    "Could not save the setting (NVS). (E-NVS-07)",   // NO_SE_PUDO_GUARDAR_EL_AJUSTE_NVS
    "Asking for the time from the internet: the Wi-Fi turns on for a few seconds…",   // PIDIENDO_LA_HORA_POR_INTERNET_EL
    "Time and time zone",   // HORA_Y_ZONA_HORARIA
    "Time zone",   // ZONA_HORARIA
    "Set the time from the internet now",   // PONER_LA_HORA_POR_INTERNET_AHORA
    "With a saved network nearby",   // CON_UNA_RED_GUARDADA_CERCANA
    "Set the time by hand",   // PONER_LA_HORA_A_MANO
    "Day, month, year, hour and minutes",   // DIA_MES_ANO_HORA_Y_MINUTOS
    "Tap \"Source\" to change it. Only the chosen source sets the clock. The T-Deck has no clock battery: when it is turned off, the time is lost.",   // TOCA_ORIGEN_PARA_CAMBIARLO_SOLO
    "Could not save the zone (NVS). (E-NVS-08)",   // NO_SE_PUDO_GUARDAR_LA_ZONA_NVS
    "Time zone changed.",   // ZONA_HORARIA_CAMBIADA
    "The summer and winter time change happens by itself.",   // EL_CAMBIO_DE_HORA_DE_VERANO_E
    "That date or time does not exist.",   // ESA_FECHA_U_HORA_NO_EXISTE
    "The time source is no longer \"Manual\".",   // EL_ORIGEN_DE_LA_HORA_YA_NO_ES
    "Time set by hand.",   // HORA_PUESTA_A_MANO_2
    "Time by hand",   // HORA_A_MANO
    "Day",   // DIA
    "Month",   // MES
    "Year",   // ANO
    "Hour",   // HORA
    "Minutes",   // MINUTOS
    "\xEF\x80\x8C" "  Set this time",   // PONER_ESTA_HORA
    "Time of the chosen zone. It is lost when turning off and is not valid for verification codes.",   // HORA_DE_LA_ZONA_ELEGIDA_SE
    "%s °C · %s\nUpdated at %s (%lu min ago)",   // C_ACTUALIZADO_A_LAS_HACE_MIN
    "%s °C · %s\nUpdated %lu min ago",   // C_ACTUALIZADO_HACE_MIN
    "No data yet (%s).",   // SIN_DATOS_TODAVIA
    "not updated",   // SIN_ACTUALIZAR
    "GPS position (rounded to ~10 km)",   // POSICION_DEL_GPS_REDONDEADA_A_10
    "%s (saved place)",   // LUGAR_GUARDADO
    "%s: choose a saved place or wait for the GPS to see the satellites.",   // ELIGE_UN_LUGAR_GUARDADO_O_ESPERA
    "Updating: the Wi-Fi turns on for a few seconds…",   // ACTUALIZANDO_EL_WI_FI_SE
    "Weather",   // TIEMPO
    "Where",   // DONDE
    "Update now",   // ACTUALIZAR_AHORA
    "Data from Open-Meteo (no account or key), over HTTPS checking its certificate. Only the coordinates rounded to 1 decimal (about 10 km) are sent. When the main menu is shown it updates by itself if the data is more than 30 min old and a saved network is nearby.",   // DATOS_DE_OPEN_METEO_SIN_CUENTA
    "GPS position",   // POSICION_DEL_GPS
    "Wherever you are (rounded to ~10 km)",   // DONDE_ESTES_REDONDEADA_A_10_KM
    "(no name)",   // SIN_NOMBRE
    "You can save places in Utilities → GPS and places.",   // PUEDES_GUARDAR_LUGARES_EN
    "Weather for where",   // TIEMPO_DE_DONDE
    "Failed attempts before the final question: %u",   // FALLOS_ANTES_DE_LA_PREGUNTA
    "Answers that can be failed in it: %u",   // RESPUESTAS_QUE_SE_PUEDEN_FALLAR
    "Maximum wait between attempts: %u min",   // ESPERA_MAXIMA_ENTRE_INTENTOS_MIN
    "Auto-lock: %u min without use",   // BLOQUEO_AUTOMATICO_MIN_SIN
    "Could not save the setting (NVS): it has not changed. (E-NVS-09)",   // NO_SE_PUDO_GUARDAR_EL_AJUSTE_NVS_2
    "Security",   // SEGURIDAD
    "Tap an option to change it (it is saved at once).",   // TOCA_UNA_OPCION_PARA_CAMBIARLA
    "Then, a security question; if it is failed, the vault is deleted",   // DESPUES_UNA_PREGUNTA_DE
    "In that final question",   // EN_ESA_PREGUNTA_FINAL
    "After each failure you have to wait longer (1 s, 2 s, 5 s…), up to this maximum",   // TRAS_CADA_FALLO_HAY_QUE_ESPERAR
    "Without touching anything, it closes and asks for the password again",   // SIN_TOCAR_NADA_SE_CIERRA_Y
    "Changes that ask for your password",   // CAMBIOS_QUE_PIDEN_TU_CONTRASENA
    "Change the master password",   // CAMBIAR_LA_CONTRASENA_MAESTRA
    "And the duress code (or remove it)",   // Y_EL_CODIGO_DE_COACCION_O
    "Security questions",   // PREGUNTAS_DE_SEGURIDAD
    "From 1 to 3, with their answers",   // DE_1_A_3_CON_SUS_RESPUESTAS
    "Set it, change it or remove it",   // PONERLO_CAMBIARLO_O_QUITARLO
    "New recovery code",   // CODIGO_DE_RECUPERACION_NUEVO
    "The paper one; the previous one stops working",   // EL_DE_PAPEL_EL_ANTERIOR_DEJA_DE
    "Before these changes the current password is asked for again: it counts as an attempt (if it is failed many times, the vault locks and the security question appears).",   // ANTES_DE_ESTOS_CAMBIOS_SE_VUELVE
    "change the password",   // CAMBIAR_LA_CONTRASENA_2
    "change the questions",   // CAMBIAR_LAS_PREGUNTAS
    "change the duress code",   // CAMBIAR_EL_CODIGO_DE_COACCION
    "create a new recovery code",   // CREAR_UN_CODIGO_DE_RECUPERACION
    "continue",   // SEGUIR
    "Type your current password.",   // ESCRIBE_TU_CONTRASENA_ACTUAL
    "No memory. (E-BOV-08)",   // SIN_MEMORIA_2
    "Could not save the attempt counter in the NVS (Settings) (E-NVS-05)",   // NO_SE_PUDO_GUARDAR_EL_CONTADOR_5
    "Too many failed attempts: answer the security question.",   // DEMASIADOS_FALLOS_CONTESTA_LA
    "Wrong password (failed attempts: %u of %u).",   // CONTRASENA_INCORRECTA_FALLOS_DE
    "To %s, type your current master password.",   // PARA_ESCRIBE_TU_CONTRASENA
    "Your password",   // TU_CONTRASENA
    "Current password",   // CONTRASENA_ACTUAL
    "It counts as an attempt, just like when unlocking. It takes a few seconds on purpose.",   // CUENTA_COMO_UN_INTENTO_IGUAL_QUE
    "Go back to Security and start again (the current password has to be typed first).",   // VUELVE_A_SEGURIDAD_Y_EMPIEZA
    "Password changed. Next time, unlock with the new one.",   // CONTRASENA_CAMBIADA_LA_PROXIMA
    "Security questions saved.",   // PREGUNTAS_DE_SEGURIDAD_GUARDADAS
    "Duress code saved.",   // CODIGO_DE_COACCION_GUARDADO
    "New recovery code saved: the previous one no longer works.",   // CODIGO_DE_RECUPERACION_NUEVO_2
    "That duress code opens the vault: it is your password. Choose a different one.",   // ESE_CODIGO_DE_COACCION_ABRE_LA
    "Could not save the key header (Settings, Security) (E-BOV-09)",   // NO_SE_PUDO_GUARDAR_LA_CABECERA
    "Could not save to the microSD. Check the card and try again. (E-BOV-10)",   // NO_SE_PUDO_GUARDAR_EN_LA_MICROSD_6
    "it must be at least 12 characters long.",   // TIENE_QUE_TENER_AL_MENOS_12_2
    "it is too long (64 characters at most).",   // ES_DEMASIADO_LARGA_64_CARACTERES_2
    "the two do not match: type them again.",   // LAS_DOS_NO_COINCIDEN_VUELVE_A_2
    "New password: %s",   // CONTRASENA_NUEVA_2
    "Saving the new password… (a few seconds)",   // GUARDANDO_LA_CONTRASENA_NUEVA_2
    "At least 12 characters; the easiest to remember: 4 or 5 random words. Your data is not touched.",   // MINIMO_12_CARACTERES_LO_MAS_2
    "Duress code: when the password changes it has to be set again (it can be the same one). Leave it blank to have none.",   // CODIGO_DE_COACCION_AL_CAMBIAR_LA_2
    "Saving the questions… (a few seconds per question)",   // GUARDANDO_LAS_PREGUNTAS_UNOS
    "They do not open the vault: they are used to check that it is you if you fail many times or if the microSD moves to another T-Deck. Type the answers again (they are not saved, only their fingerprint). The 1st is required. Accents count.",   // NO_ABREN_LA_BOVEDA_SIRVEN_PARA_2
    "Removing…",   // QUITANDO
    "Saving… (a few seconds)",   // GUARDANDO_UNOS_SEGUNDOS
    "If someone forces you to open the vault, type this code instead of your password: everything is deleted without warning and an empty vault appears. At least 12 characters and different from the password. For security, this screen does not say whether you already have one.",   // SI_ALGUIEN_TE_OBLIGA_A_ABRIR_LA
    "\xEF\x8B\xAD" "  Remove the code",   // QUITAR_EL_CODIGO
    "Go back to Security and start again.",   // VUELVE_A_SEGURIDAD_Y_EMPIEZA_2
    "The Wi-Fi is on for a few seconds: go back and try again shortly.",   // EL_WI_FI_ESTA_ENCENDIDO_UNOS
    "Could not generate the code (random generator). Try again. (E-BOV-11)",   // NO_SE_PUDO_GENERAR_EL_CODIGO
    "Write it down NOW on paper. Until you check it and save it, the previous one still works.",   // APUNTALO_AHORA_EN_PAPEL_HASTA
    "Your NEW recovery code. It is the only way to unlock if you forget the password. It will not be shown again.",   // TU_CODIGO_DE_RECUPERACION_NUEVO
    "It does not match. Go back to see it again.",   // NO_COINCIDE_VUELVE_ATRAS_PARA
    "Saving the new code… (a few seconds)",   // GUARDANDO_EL_CODIGO_NUEVO_UNOS
    "Check the code",   // COMPROBAR_EL_CODIGO
    "Type the code you just wrote down (without hyphens is fine; capitals or lowercase, it does not matter). Back = see it again.",   // ESCRIBE_EL_CODIGO_QUE_ACABAS_DE
    "\xEF\x83\x87" "  Check and save",   // COMPROBAR_Y_GUARDAR
    "Wait %s before trying again.",   // ESPERA_PARA_VOLVER_A_INTENTARLO_2
    "Home",   // INICIO
    "Notes",   // NOTAS
    "Passwords",   // CONTRASENAS
    "Settings",   // CONFIGURACION
    "Typing ñ",   // ESCRIBIR_CON_N
    "Information",   // INFORMACION
    "Boot",   // ARRANQUE
    "Diagnostics",   // DIAGNOSTICO
    "Key codes",   // CODIGOS_DE_TECLAS
    "Last restart",   // ULTIMO_REINICIO
    "Accessibility",   // ACCESIBILIDAD
    "Damaged header",   // CABECERA_DANADA
    "Setup: password",   // ASISTENTE_CONTRASENA
    "Setup: questions",   // ASISTENTE_PREGUNTAS
    "Setup: duress",   // ASISTENTE_COACCION
    "Wait",   // ESPERA
    "Password (unlock)",   // CONTRASENA_AL_ENTRAR
    "Question (limit)",   // PREGUNTA_LIMITE
    "Link",   // VINCULAR
    "Header warning",   // AVISO_DE_LA_CABECERA
    "Note",   // NOTA
    "Web (users)",   // WEB_USUARIOS
    "Password (edit)",   // CONTRASENA_EDITAR
    "Notes and Passwords tests",   // PRUEBAS_DE_NOTAS_Y_CONTRASENAS
    "Memory tests",   // PRUEBAS_DE_MEMORIA
    "Calculator",   // CALCULADORA
    "Calendar",   // CALENDARIO
    "Note for the day",   // NOTA_DEL_DIA
    "GPS and places",   // GPS_Y_LUGARES
    "Place",   // LUGAR
    "Generator",   // GENERADOR
    "Verification codes",   // CODIGOS_DE_VERIFICACION
    "Account (codes)",   // CUENTA_CODIGOS
    "Stopwatch and timer",   // CRONOMETRO_Y_TEMPORIZADOR
    "Sun",   // SOL
    "Device status",   // ESTADO_DEL_EQUIPO
    "Flashlight",   // LINTERNA
    "Utilities tests",   // PRUEBAS_DE_LAS_UTILIDADES
    "Wi-Fi",   // WI_FI
    "Wi-Fi network",   // RED_WI_FI
    "Security: your password",   // SEGURIDAD_TU_CONTRASENA
    "Security: new password",   // SEGURIDAD_CONTRASENA_NUEVA
    "Security: questions",   // SEGURIDAD_PREGUNTAS
    "Security: duress",   // SEGURIDAD_COACCION
    "Security: new code",   // SEGURIDAD_CODIGO_NUEVO
    "Security: check the code",   // SEGURIDAD_COMPROBAR_EL_CODIGO
    "Wi-Fi, time and weather tests",   // PRUEBAS_DEL_WI_FI_LA_HORA_Y_EL
    "Transfer settings",   // AJUSTES_DE_TRANSFERIR
    "Transfer tests",   // PRUEBAS_DE_TRANSFERIR
    "On-screen keyboard tests",   // PRUEBAS_DEL_TECLADO_EN_PANTALLA
    "Play a recording",   // ESCUCHAR_UNA_GRABACION
    "Recorder tests",   // PRUEBAS_DE_LA_GRABADORA
    "USB keyboard tests",   // PRUEBAS_DEL_TECLADO_USB
    "Old passwords",   // CONTRASENAS_ANTIGUAS
    "\xEF\x81\x93" " Back",   // ATRAS_2
    "encryption",   // CIFRADO
    "settings",   // PASO_AJUSTES
    "microSD",   // PASO_MICROSD
    "GPS",   // GPS
    "interface",   // PASO_INTERFAZ
    "LVGL",   // LVGL
    "keyboard and trackball",   // TECLADO_Y_BOLA
    "screens",   // PASO_PANTALLAS
    "first frame",   // PRIMERA_IMAGEN
    "Type: %s",   // TIPO
    "\nAddress: 0x%08lX  (core %lu)\nStack:",   // DIRECCION_0X_NUCLEO_PILA
    "No program detail (hang or voltage)",   // SIN_DETALLE_DEL_PROGRAMA_BLOQUEO
    "\nStarting (step %lu: %s), %lu s after power-on",   // ARRANCANDO_PASO_A_LOS_S
    "\nScreen: %s, %lu s after power-on",   // PANTALLA_A_LOS_S_ENCENDIDO
    "\nFirmware %02x%02x%02x%02x · crashes in a row: %lu",   // FIRMWARE_FALLOS_SEGUIDOS
    "v%s · Phase %d",   // V_FASE
    "Last restart:",   // ULTIMO_REINICIO_2
    "Continues in %lu s · press a key to continue",   // SIGUE_EN_S_PULSA_UNA_TECLA_PARA
    "\xEF\x84\xA4" "  Looking for the GPS…",   // BUSCANDO_EL_GPS
    "\xEF\x84\xA4" "  GPS not detected",   // GPS_NO_DETECTADO
    "\xEF\x84\xA4" "  GPS without signal (%u sat.)",   // GPS_SIN_SENAL_SAT
    "\xEF\x84\xA4" "  GPS: %u satellites",   // GPS_SATELITES
    "\xEF\x9F\x82" "  No SD",   // SIN_SD
    "Trackball: mouse (pointer)",   // BOLA_RATON_FLECHITA
    "Trackball: navigation / scroll",   // BOLA_NAVEGACION_SCROLL
    "Vault locked.",   // BOVEDA_BLOQUEADA
    "Transfer (http or https)",   // TRANSFERIR_HTTP_O_HTTPS
    "Lock now",   // BLOQUEAR_AHORA
    "Security: failed attempts limit, auto-lock, password, questions, duress code and new recovery code.",   // SEGURIDAD_LIMITE_DE_FALLOS
    "#66BB6A Yes#",   // N_66BB6A_SI
    "Sticky keys: %s",   // TECLAS_PERSISTENTES
    "Long press = accent: %s",   // PULSACION_LARGA_TILDE
    "Press time: #26C6DA %s#",   // TIEMPO_DE_PULSACION_26C6DA
    "On-screen keyboard: %s",   // TECLADO_EN_PANTALLA_2
    "Big Back button: %s",   // BOTON_ATRAS_GRANDE
    "Eye on passwords: %s",   // OJO_EN_CONTRASENAS
    "Text size: #26C6DA %s#",   // TAMANO_DE_LETRA_26C6DA
    "Large",   // GRANDE
    "Normal",   // NORMAL_2
    "Slow",   // LENTA_2
    "Fast",   // RAPIDA
    "Trackball speed: #26C6DA %s#",   // VELOCIDAD_DE_LA_BOLA_26C6DA
    "Ignore repeats: %s",   // IGNORAR_REPETICIONES
    "Ignore repeats: #26C6DA %s#",   // IGNORAR_REPETICIONES_26C6DA
    "To type with your thumbs without pressing several keys at once. Tap an option to change it.",   // PARA_ESCRIBIR_CON_LOS_PULGARES
    "Warning: the keyboard is not in raw mode; sticky keys and long press do not work (use $ + letter or the \"ñá\" layer of the on-screen keyboard).",   // AVISO_EL_TECLADO_NO_ESTA_EN_MODO
    "Sticky keys: tap Shift, Alt or Sym and release it; it applies to the next key. Double tap = locked (Shift locked = Caps Lock). Another tap removes it. The top right shows which one is active (tap it to remove it).\nLong press: hold n, a, e, i, o, u, ? or ! for ñ, á, é, í, ó, ú, ¿, ¡.\nOn-screen keyboard: tap the keyboard icon to the right of a field. The \"ñá\" key leads to the accents, the ñ, ¿ ¡ € ° and Caps Lock. It closes with the X, Alt+C, by swiping down on it or by tapping outside; what you typed stays.\nIgnore repeats: the same key pressed again before that time does not count (careful with double letters: ll, ss, ee).\nScroll at the edges: with the trackball arrow, leave it next to the top or bottom edge of a list, a note or a long message and it scrolls by itself (slowly, then faster); it stops when you move it away.",   // TECLAS_PERSISTENTES_TOCA_MAYUS
    "Memory (internal RAM and PSRAM)",   // MEMORIA_RAM_INTERNA_Y_PSRAM
    "Encryption tests (NIST, RFC)",   // PRUEBAS_DE_CIFRADO_NIST_RFC
    "Test vault on the SD",   // BOVEDA_DE_PRUEBA_EN_LA_SD
    "Key codes (raw mode)",   // CODIGOS_DE_TECLAS_MODO_RAW
    "Typing ñ and accents",   // ESCRIBIR_CON_N_Y_TILDES
    "Last restart and crash",   // ULTIMO_REINICIO_Y_FALLO
    "Device information",   // INFORMACION_DEL_EQUIPO
    "dead key $: letter missing",   // TECLA_MUERTA_FALTA_LA_LETRA
    "active for the next key",   // ACTIVA_PARA_LA_SIGUIENTE_TECLA
    "LOCKED (double tap)",   // FIJADA_DOBLE_TOQUE
    "ignored (repeated too fast)",   // IGNORADA_REPETIDA_MUY_RAPIDO
    "keyboard light",   // LUZ_DEL_TECLADO
    "microphone (Recorder)",   // MICROFONO_GRABADORA
    "Exit",   // SALIR_2
    "previous focus",   // FOCO_ANTERIOR
    "next focus",   // FOCO_SIGUIENTE
    "space",   // ESPACIO_2
    "Shift+",   // MAYUS
    "Raw mode: ON \xEF\x80\x8C" "  (Alt+n = ñ)",   // MODO_RAW_ACTIVO_ALT_N_N
    "Raw mode: NO  (dead key: $ then n = ñ)",   // MODO_RAW_NO_TECLA_MUERTA_Y_LUEGO
    "Raw mode: detecting… press a letter",   // MODO_RAW_DETECTANDO_PULSA_UNA
    "Keyboard not detected",   // TECLADO_NO_DETECTADO
    "I2C %u bytes: %02X %02X %02X %02X %02X   %s Sym# %s Alt# %s Shift#",   // I2C_BYTES_SYM_ALT_MAYUS
    "Press keys: the code of each one shows up here.\nOn this screen the keys do nothing.",   // PULSA_TECLAS_AQUI_SALE_EL_CODIGO
    "Exit: Alt+C, swipe → or hold the trackball",   // SALIR_ALT_C_DESLIZAR_O_MANTENER
    "This boot: %s",   // ESTE_ARRANQUE_2
    "No crash saved.",   // NO_HAY_NINGUN_FALLO_GUARDADO
    "Last saved crash:",   // ULTIMO_FALLO_GUARDADO
    "\xEF\x8B\xAD" "  Delete log",   // BORRAR_REGISTRO
    "Keyboard: not detected",   // TECLADO_NO_DETECTADO_2
    "Keyboard: press a letter to detect the mode",   // TECLADO_PULSA_UNA_LETRA_PARA
    "Keyboard: raw mode \xEF\x80\x8C",   // TECLADO_MODO_RAW
    "Alt+n = ñ · Alt+vowel = accent · Alt+y = ü · Alt+C = Exit%s%s%s%s%s",   // ALT_N_N_ALT_VOCAL_TILDE_ALT_Y_U
    "\nHold n a e i o u ? ! (",   // MANTEN_N_A_E_I_O_U
    "\nShift, Alt, Sym: tap and release (2 taps = lock)",   // MAYUS_ALT_SYM_TOCA_Y_SUELTA_2
    "\nBackspace with the field empty = Back",   // RETROCESO_CON_EL_CAMPO_VACIO_2
    "Keyboard: $ pressed, type the letter…",   // TECLADO_PULSADO_ESCRIBE_LA_LETRA
    "Keyboard: dead key mode ($)",   // TECLADO_MODO_TECLA_MUERTA
    "$ n = ñ · $ vowel = accent · $ y = ü · $ ? = ¿ · $ ! = ¡ · $ $ = $\nAlt+C = Exit · Backspace with the field empty = Back",   // N_N_VOCAL_TILDE_Y_U_ALT_C_SALIR
    "Enter \xEF\x80\x8C" "  password of %u characters",   // INTRO_CONTRASENA_DE_CARACTERES
    "Enter \xEF\x80\x8C" "  %s",   // INTRO_3
    "Type: ¿Qué tal? Año, ñandú…",   // ESCRIBE_QUE_TAL_ANO_NANDU
    "Test password (the eye shows it):",   // CONTRASENA_DE_PRUEBA_EL_OJO_LA
    "Password",   // CONTRASENA
    "Bóveda v%s (Phase %d) · %02x%02x%02x%02x",   // BOVEDA_V_FASE
    "not detected",   // NO_DETECTADO
    "detecting (press a key)",   // DETECTANDO_PULSA_UNA_TECLA
    "raw mode (Alt+n = ñ)",   // MODO_RAW_ALT_N_N
    "dead key ($ + n = ñ)",   // TECLA_MUERTA_N_N
    "Keyboard: %s",   // TECLADO_2
    "Touch GT911: %s",   // TACTIL_GT911
    "Trackball: %s",   // BOLA
    "mouse",   // RATON
    "navigation",   // NAVEGACION
    "no position",   // SIN_POSICION
    "with position",   // CON_POSICION
    "GPS: %s, %lu baud, %u sat.",   // GPS_BAUDIOS_SAT
    "SD: %lu MB used of %lu MB",   // SD_MB_USADOS_DE_MB
    "SD: no card",   // SD_NO_HAY_TARJETA
    "Free PSRAM: %lu KB of %lu KB",   // PSRAM_LIBRE_KB_DE_KB
    "Free internal RAM: %lu KB",   // RAM_INTERNA_LIBRE_KB
    "LoRa: %s   Bluetooth: off",   // LORA_BLUETOOTH_APAGADO
    "asleep",   // DORMIDO
    "off (CS high)",   // APAGADO_CS_EN_ALTO
    "Shift",   // MAYUS_2
    "CAPS LOCK",   // BLOQ_MAYUS_2
    "ALT LOCK",   // ALT_FIJO
    "SYM LOCK",   // SYM_FIJO
    "the \"%s\" indicator does not show up",   // NO_SALE_EL_AVISO
    "tapping \"%s\" does not lock it (\"%s\")",   // TOCAR_NO_LO_DEJA_FIJO
    "tapping \"%s\" does not remove it",   // TOCAR_NO_LO_QUITA
    "Shift → CAPS LOCK, Alt → ALT LOCK, Sym → SYM LOCK; another tap removes them",   // MAYUS_BLOQ_MAYUS_ALT_ALT_FIJO
    "Boveda v%s (Phase %d) - fingerprint %02x%02x%02x%02x",   // BOVEDA_V_FASE_HUELLA
    "Starting...",   // ARRANCANDO
    "THE PREVIOUS BOOT FAILED:",   // EL_ARRANQUE_ANTERIOR_FALLO
    "Failed %lu times in a row. Press the trackball or wait %d s.",   // FALLA_VECES_SEGUIDAS_PULSA_LA
    "Starting: %s...",   // ARRANCANDO_2
    "Could not save to the microSD: nothing has changed. Check the card and try again. (E-BD-13)",   // NO_SE_PUDO_GUARDAR_EN_LA_MICROSD_7
    "Deleted.",   // BORRADO
    "Basic and scientific, with history",   // NORMAL_Y_CIENTIFICA_CON
    "Spanish holidays and notes per day (encrypted)",   // FESTIVOS_DE_ESPANA_Y_NOTAS_POR
    "Position, altitude, speed and saved places",   // POSICION_ALTITUD_VELOCIDAD_Y
    "Random passwords and phrases (TRNG)",   // CONTRASENAS_Y_FRASES_AL_AZAR
    "Two-step (TOTP), with the GPS time",   // DOS_PASOS_TOTP_CON_LA_HORA_DEL
    "With on-screen alert and sound",   // CON_AVISO_EN_PANTALLA_Y_SONIDO
    "From the GPS or a saved place",   // SEGUN_EL_GPS_O_UN_LUGAR_GUARDADO
    "Status and flashlight",   // ESTADO_Y_LINTERNA
    "Battery, microSD and flashlight",   // BATERIA_MICROSD_Y_LINTERNA
    "Truly random (TRNG)",   // AL_AZAR_DE_VERDAD_TRNG
    "Record and listen; encrypted on the microSD",   // GRABA_Y_ESCUCHA_CIFRADA_EN_LA
    "(empty: the results show up here and are saved encrypted)",   // VACIO_LOS_RESULTADOS_SALEN_AQUI
    "Could not save the history to the microSD. It will be tried again on the next operation. (E-BD-15)",   // NO_SE_PUDO_GUARDAR_EL_HISTORIAL
    "Not enough memory to save the history. It will be tried again on the next operation. (E-BD-16)",   // NO_HAY_MEMORIA_PARA_GUARDAR_EL
    "This operation does not go to the history: the vault is not ready.",   // ESTA_OPERACION_NO_VA_AL
    "Not enough memory for the history. (E-BD-17)",   // NO_HAY_MEMORIA_PARA_EL_HISTORIAL
    "Degrees",   // GRADOS
    "Radians",   // RADIANES
    "Scientific \xEF\x81\xB7",   // CIENTIFICA
    "Scientific \xEF\x81\xB8",   // CIENTIFICA_2
    "S +   R −   M ×   D ÷   P %   E power\nC clears all · Enter = · Backspace deletes\nDigits, ( ) and . with Sym (one tap, or two to lock it)\nN sin · O cos · T tan (with Shift first: arc)\nL log (Shift: ln) · X exp · V √ · Q x² · F n!\nI π · Shift+E: e · A Ans · G degrees/radians",   // S_R_M_D_P_POTENCIA_C_BORRA_TODO
    "History deleted.",   // HISTORIAL_BORRADO
    "The history is already empty.",   // EL_HISTORIAL_YA_ESTA_VACIO
    "Delete the whole calculator history? It cannot be undone.",   // BORRAR_TODO_EL_HISTORIAL_DE_LA
    "Digits with Sym; S + R − M × D ÷",   // CIFRAS_CON_SYM_S_R_M_D
    "Keyboard shortcuts",   // ATAJOS_DEL_TECLADO
    "History (encrypted in the vault)",   // HISTORIAL_CIFRADO_EN_LA_BOVEDA
    "\xEF\x8B\xAD" "  Delete history",   // BORRAR_HISTORIAL
    "\nNational holiday: %s",   // FIESTA_NACIONAL
    "\nNote: %s%s",   // NOTA_2
    "\xEF\x8C\x84" "  See or change the note",   // VER_O_CAMBIAR_LA_NOTA
    "\xEF\x8C\x84" "  Write a note",   // ESCRIBIR_UNA_NOTA
    "Today",   // HOY
    "In red: Sundays and national holidays. Amber line: day with a note (encrypted).",   // EN_ROJO_DOMINGOS_Y_FIESTAS
    "National holiday: ",   // FIESTA_NACIONAL_2
    "Not enough memory: nothing has changed. (E-BD-18)",   // NO_HAY_MEMORIA_NO_HA_CAMBIADO
    "Delete this day's note?",   // BORRAR_LA_NOTA_DE_ESTE_DIA
    "Write this day's note",   // ESCRIBE_LA_NOTA_DE_ESTE_DIA
    "%s to the %s (%d°)",   // HACIA_EL
    "No places yet. \"Save here\" saves where you are (encrypted).",   // AUN_NO_HAY_LUGARES_GUARDAR_AQUI
    "looking for the module…",   // BUSCANDO_EL_MODULO
    "module not found",   // NO_SE_ENCUENTRA_EL_MODULO
    "no position (better outdoors)",   // SIN_POSICION_MEJOR_AL_AIRE_LIBRE
    "GPS: %s · %u satellites%s%s",   // GPS_SATELITES_2
    " · precision ",   // PRECISION
    " · heading %d° (%s)",   // RUMBO
    "Altitude %s · speed %s km/h%s",   // ALTITUD_VELOCIDAD_KM_H
    "No position yet: it takes 1 to 5 minutes outdoors.",   // SIN_POSICION_TODAVIA_TARDA_DE_1
    "\xEF\x83\x87" "  Save here",   // GUARDAR_AQUI
    "\xEF\x81\xA7" "  New place",   // LUGAR_NUEVO
    "Saved places (encrypted)",   // LUGARES_GUARDADOS_CIFRADOS
    "New place",   // LUGAR_NUEVO_2
    "Coordinates in degrees: \"40.4168\" and \"-3.7038\" (or \"3.7038 W\").",   // COORDENADAS_EN_GRADOS_40_4168_Y
    "With your GPS position. Give it a name and press Save.",   // CON_TU_POSICION_DEL_GPS_PONLE_UN
    "The GPS has no position yet.",   // EL_GPS_AUN_NO_TIENE_POSICION
    "Your GPS position is set.",   // PUESTA_TU_POSICION_DEL_GPS
    "The place name is missing.",   // FALTA_EL_NOMBRE_DEL_LUGAR
    "The coordinates are not valid: latitude from -90 to 90 and longitude from -180 to 180.",   // LAS_COORDENADAS_NO_VALEN_LATITUD
    "There are already 300 places: delete one first.",   // YA_HAY_300_LUGARES_BORRA_ALGUNO
    "Delete this place?",   // BORRAR_ESTE_LUGAR
    "Name (e.g. Home)",   // NOMBRE_P_EJ_CASA
    "Latitude (40.4168)",   // LATITUD_40_4168
    "Longitude (-3.7038)",   // LONGITUD_3_7038
    "\xEF\x84\xA4" "  Use my position",   // USAR_MI_POSICION
    "From the T-Deck's true random generator (TRNG).",   // DEL_GENERADOR_ALEATORIO_DE
    "Length: %d characters",   // LARGO_CARACTERES
    "Words: %d",   // PALABRAS
    "Separator: %s",   // SEPARADOR
    "The Wi-Fi is on for a few seconds (weather or time): try again shortly.",   // EL_WI_FI_ESTA_ENCENDIDO_UNOS_2
    "Could not generate: the random generator (TRNG) does not respond. (E-TRNG-09)",   // NO_SE_PUDO_GENERAR_EL_GENERADOR_2
    "About %d bits of randomness: %s. Tap the eye to see it.",   // UNOS_BITS_DE_AZAR_TOCA_EL_OJO
    "First press Generate.",   // PRIMERO_PULSA_GENERAR
    "Symbols:",   // SIMBOLOS
    "None",   // NINGUNO
    "All",   // TODOS
    "Your symbols, e.g. -_.!",   // TUS_SIMBOLOS_P_EJ
    "\"All\": ! # $ % & * + - = ? @ _ . :",   // TODOS_2
    "No look-alikes (0 O 1 l I)",   // SIN_PARECIDOS_0_O_1_L_I
    "5 English words with the first letter in capitals, separated by dots and with a 2-digit number at the end, like Horse.Door.Cloud.Slow.Sea.27. About 61 bits of randomness. Only letters, digits and dots: it comes out the same with a Spanish or US English keyboard (also when typing it over USB).",   // N_5_PALABRAS_EN_ESPANOL_SIN_TILDES
    "-1 word",   // N_1_PALABRA
    "+1 word",   // N_1_PALABRA_2
    "Capitals",   // MAYUSCULAS_2
    "With number",   // CON_NUMERO
    "Words without accents or ñ: they can be typed on any keyboard.",   // PALABRAS_SIN_TILDES_NI_N_SE
    "Phrase",   // FRASE
    "Easy to remember",   // FACIL_DE_RECORDAR
    "\xEF\x80\xA1" "  Generate",   // GENERAR
    "Press Generate",   // PULSA_GENERAR
    "\xEF\x83\x87" "  Save as a new password",   // GUARDAR_COMO_CONTRASENA_NUEVA
    "\xEF\x80\xA1" "  Another",   // OTRA_2
    "\xEF\x80\x8C" "  Use this one",   // USAR_ESTA
    "invalid key",   // CLAVE_NO_VALIDA
    "With the GPS time. Each code is valid for a few seconds (the ones in brackets).",   // CON_LA_HORA_DEL_GPS_CADA_CODIGO
    "No reliable time, no codes: the GPS time is needed (go outdoors). Never with the time set by hand: with the wrong time, the codes do not work.",   // SIN_HORA_FIABLE_NO_HAY_CODIGOS
    "No accounts yet. Press \"New account\" and type the key the website gives you.",   // AUN_NO_HAY_CUENTAS_PULSA_CUENTA
    "\xEF\x81\xA7" "  New account",   // CUENTA_NUEVA
    "%u digits",   // CIFRAS
    "Every %u s",   // CADA_S
    "Account",   // CUENTA
    "New account",   // CUENTA_NUEVA_2
    "The website gives the key when you turn on two-step verification (letters A-Z and digits 2-7). Almost always: 6 digits, every 30 s and SHA-1.",   // LA_CLAVE_LA_DA_LA_WEB_AL_ACTIVAR
    "The account name is missing.",   // FALTA_EL_NOMBRE_DE_LA_CUENTA
    "The key is not valid: only letters A-Z and digits 2-7, and at least 16.",   // LA_CLAVE_NO_VALE_SOLO_LETRAS_A_Z
    "There are already 100 accounts: delete one first.",   // YA_HAY_100_CUENTAS_BORRA_ALGUNA
    "Delete this account? Without its key, its codes will no longer show up.",   // BORRAR_ESTA_CUENTA_SIN_SU_CLAVE
    "Name (e.g. Email)",   // NOMBRE_P_EJ_CORREO
    "Key (letters and digits)",   // CLAVE_LETRAS_Y_CIFRAS
    "\xEF\x81\x8C" "  Pause",   // PAUSAR
    "\xEF\x81\x8B" "  Start",   // INICIAR
    "%sLap %u: %s (+%s)",   // VUELTA
    "Time is up!",   // SE_ACABO_EL_TIEMPO
    "\xEF\x81\x8D" "  Stop",   // PARAR
    "\xEF\x81\xB9" "  Lap",   // VUELTA_2
    "\xEF\x80\xA1" "  Reset",   // A_CERO
    "\xEF\x80\xA1" "  Restart",   // REINICIAR
    "The alert shows up even if you are on another screen or the vault is locked, with three beeps that repeat for about 40 s. The times can only be changed with the timer paused.",   // EL_AVISO_SALE_AUNQUE_ESTES_EN
    " (no time yet)",   // AUN_SIN_HORA
    "At: %s",   // EN_2
    "At: your GPS position",   // EN_TU_POSICION_DEL_GPS
    "At: the last GPS position",   // EN_LA_ULTIMA_POSICION_DEL_GPS
    "No position: wait for the GPS or choose a saved place.",   // SIN_POSICION_ESPERA_AL_GPS_O
    "Polar night: the sun does not rise today.\nSolar noon: %s",   // NOCHE_POLAR_HOY_EL_SOL_NO_SALE
    "Midnight sun: it does not set today.\nSolar noon: %s",   // SOL_DE_MEDIANOCHE_HOY_NO_SE_PONE
    "Sunrise: %s\nSunset: %s\nNoon: %s\nDaylight: %d h %02d min",   // SALIDA_PUESTA_MEDIODIA_LUZ_DEL
    "\xEF\x81\x93" " Day",   // DIA_2
    "Day \xEF\x81\x94",   // DIA_3
    "\xEF\x84\xA4" "  Another place (GPS or places)",   // OTRO_SITIO_GPS_O_LUGARES
    "Local time (the time zone in Settings), with 1 or 2 minutes of error (NOAA method).",   // HORA_DE_AQUI_ESPANA_CON_1_O_2
    "Battery: %s V · %d %%%s",   // BATERIA_V
    "Battery: cannot be read",   // BATERIA_NO_SE_PUEDE_LEER
    "microSD: %s free of %s (%s used)",   // MICROSD_LIBRES_DE_USADOS
    "microSD: cannot be read (is it inserted?)",   // MICROSD_NO_SE_PUEDE_LEER_ESTA
    "Free memory: internal RAM %lu KB · PSRAM %lu KB",   // MEMORIA_LIBRE_RAM_INTERNA_KB
    "Bóveda v%s (Phase %d) · fingerprint %02x%02x%02x%02x · on for %lu h %02lu min",   // BOVEDA_V_FASE_HUELLA_ENCENDIDO
    "\xEF\x80\xA1" "  Refresh",   // ACTUALIZAR
    "Tap the screen or press Enter to exit",   // TOCA_LA_PANTALLA_O_PULSA_INTRO
    "1 die",   // N_1_DADO
    "%d dice",   // DADOS
    "Sides: %lu",   // CARAS
    "The random generator (TRNG) does not respond. (E-TRNG-10)",   // EL_GENERADOR_ALEATORIO_TRNG_NO
    "Sum: %lu",   // SUMA
    "%dd%lu: %s (sum %lu)",   // D_SUMA
    "HEADS",   // CARA
    "TAILS",   // CRUZ
    "Coin",   // MONEDA
    "Coin: heads",   // MONEDA_CARA
    "Coin: tails",   // MONEDA_CRUZ
    "\xEF\x81\xB4" "  Roll dice",   // TIRAR_DADOS
    "-1 die",   // N_1_DADO_2
    "+1 die",   // N_1_DADO_3
    "Last rolls",   // ULTIMAS_TIRADAS
    "From the true random generator (TRNG): all sides come up equally often.",   // DEL_GENERADOR_ALEATORIO_DE_2
    "the history does not finish saving to the card",   // EL_HISTORIAL_NO_TERMINA_DE
    "2+3×4 gives \"%s\" instead of \"= 14\"",   // N_2_3_4_DA_EN_VEZ_DE_14
    "1/0 does not warn about division by zero (\"%s\")",   // N_1_0_NO_AVISA_DE_LA_DIVISION_POR
    "sin(30°) gives \"%s\" instead of \"%s\"",   // SIN_30_DA_EN_VEZ_DE
    "the history has %u lines (there should be 2: 14 and %s)",   // EL_HISTORIAL_TIENE_LINEAS
    "repeating \"=\" repeats the line in the history",   // REPETIR_REPITE_LA_LINEA_EN_EL
    "\"Ans\" puts \"%s\" instead of \"%s\"",   // ANS_PONE_EN_VEZ_DE
    "2+3×4 = 14, 1/0 warns, sin(30°) = 0.5; history with 2 lines (no repeats) and Ans",   // N_2_3_4_14_1_0_AVISA_SIN_30_0_5
    "the keys \"%s\" type \"%s\" instead of \"%s\"",   // LAS_TECLAS_ESCRIBEN_EN_VEZ_DE
    "\"%s\" and Enter give \"%s\" instead of \"%s\"",   // E_INTRO_DAN_EN_VEZ_DE
    "\"C\" does not clear everything",   // C_NO_LO_BORRA_TODO
    "Backspace does not delete the last digit (\"%s\")",   // RETROCESO_NO_BORRA_LA_ULTIMA
    "\"G\" does not switch to radians",   // G_NO_CAMBIA_A_RADIANES
    "\"G\" does not switch back to degrees",   // G_NO_VUELVE_A_GRADOS
    "the \"é\" types \"%s\" (it should be \"2^\")",   // LA_E_ESCRIBE_DEBERIA_SER_2
    "the \"sin\" and \"e\" buttons type \"%s\" (it should be \"sin(e\")",   // LOS_BOTONES_SIN_Y_E_ESCRIBEN
    "basic, scientific, Shift, Ans, degrees, Backspace and the \"é\" from a long press; the buttons stay the same",   // BASICAS_CIENTIFICAS_MAYUS_ANS
    "could not read the test file",   // NO_SE_PUDO_LEER_EL_ARCHIVO_DE_LA
    "the history can be read unencrypted on the card!",   // EL_HISTORIAL_SE_LEE_SIN_CIFRAR
    "after rereading the card, the history is not the same (%u lines)",   // TRAS_RELEER_LA_TARJETA_EL
    "the screen does not show the reread history (newest on top)",   // LA_PANTALLA_NO_ENSENA_EL
    "after rereading, \"Ans\" is not the last result (42)",   // TRAS_RELEER_ANS_NO_ES_EL_ULTIMO
    "\"Delete history\" does not ask for confirmation",   // BORRAR_HISTORIAL_NO_PIDE
    "\"Cancel\" deletes the history or does not close the question",   // CANCELAR_BORRA_EL_HISTORIAL_O_NO
    "Back with the question open deletes the history or exits",   // ATRAS_CON_LA_PREGUNTA_ABIERTA
    "\"Delete\" does not empty the history",   // BORRAR_NO_VACIA_EL_HISTORIAL
    "after deleting and rereading the card, the history comes back",   // TRAS_BORRAR_Y_RELEER_LA_TARJETA
    "encrypted (no readable \"12345+1\" on the card), stays after rereading and gives the Ans; \"Delete history\" asks; \"Cancel\" and Back do not delete",   // CIFRADO_SIN_12345_1_LEGIBLE_EN
    "December 2026",   // DICIEMBRE_DE_2026
    "the title is \"%s\"",   // EL_TITULO_ES
    "day 1 is not on Tuesday",   // EL_DIA_1_NO_CAE_EN_MARTES
    "%d days show up (there should be 31)",   // SALEN_DIAS_DEBERIAN_SER_31
    "the December holidays are wrong (6, 8 and 25)",   // LOS_FESTIVOS_DE_DICIEMBRE_NO
    "the box for day 6 says \"%s\"",   // LA_CASILLA_DEL_DIA_6_DICE
    "the 8th does not say \"Immaculate Conception\"",   // EL_8_NO_DICE_INMACULADA
    "Good Friday 2027 (March 26) does not show up",   // EL_VIERNES_SANTO_DE_2027_26_DE
    "December 2026 starts on Tuesday; 6, 8 and 25 in red; Good Friday 2027 OK",   // DICIEMBRE_DE_2026_EMPIEZA_EN
    "the day editor does not open",   // NO_SE_ABRE_EL_EDITOR_DEL_DIA
    "Back with changes does not ask",   // ATRAS_CON_CAMBIOS_NO_PREGUNTA
    "it does not start saving: %s",   // NO_EMPIEZA_A_GUARDAR
    "the note is not in the database",   // LA_NOTA_NO_ESTA_EN_LA_BASE_DE
    "after saving it still says there are changes",   // TRAS_GUARDAR_SIGUE_DICIENDO_QUE
    "after rereading the card, the note is not there",   // TRAS_RELEER_LA_TARJETA_LA_NOTA
    "day 8 is not marked with a note",   // EL_DIA_8_NO_SALE_MARCADO_CON
    "Delete does not ask for confirmation",   // BORRAR_NO_PIDE_CONFIRMACION
    "the note is not deleted",   // LA_NOTA_NO_SE_BORRA
    "saved encrypted, stays after rereading the card, line on day 8, asks on exit and is deleted",   // GUARDADA_CIFRADA_SIGUE_TRAS
    "it lets the vault lock without saving what was typed",   // DEJA_BLOQUEAR_SIN_GUARDAR_LO
    "after saving, it still does not let it lock",   // TRAS_GUARDAR_SIGUE_SIN_DEJAR
    "what was typed was not saved",   // LO_ESCRITO_NO_SE_GUARDO
    "what was typed is saved by itself before locking",   // LO_ESCRITO_SE_GUARDA_SOLO_ANTES
    "the coordinates show up as \"%s\"",   // LAS_COORDENADAS_SALEN_COMO
    "the altitude does not show up (657 m)",   // NO_SALE_LA_ALTITUD_657_M
    "\"Save here\" does not set the position (%s, %s)",   // GUARDAR_AQUI_NO_PONE_LA_POSICION
    "the place is wrong in the database after rereading it",   // EL_LUGAR_NO_ESTA_BIEN_EN_LA_BASE
    "the list has %u places",   // LA_LISTA_TIENE_LUGARES
    "the E ",   // EL_E
    "it says \"%s\" (it should be: 505 km to the E)",   // DICE_DEBERIA_505_KM_HACIA_EL_E
    "the place is not deleted",   // EL_LUGAR_NO_SE_BORRA
    "Madrid → Barcelona: \"%s\"; encrypted, reread and deleted",   // MADRID_BARCELONA_CIFRADO_RELEIDO
    "the account editor does not open",   // NO_SE_ABRE_EL_EDITOR_DE_CUENTAS
    "the key is not in a hidden field",   // LA_CLAVE_NO_VA_EN_UN_CAMPO
    "it accepts an invalid key (\"ABC1\")",   // ACEPTA_UNA_CLAVE_QUE_NO_VALE
    "it does not save: %s",   // NO_GUARDA
    "the account is not saved correctly (the key, in capitals and without spaces)",   // LA_CUENTA_NO_ESTA_BIEN_GUARDADA
    "the code at t = 59 s is not 287 082",   // EL_CODIGO_EN_T_59_S_NO_ES_287
    "No reliable time",   // SIN_HORA_FIABLE
    "without reliable time, \"--- ---\" and the warning should show up",   // SIN_HORA_FIABLE_DEBERIA_SALIR_Y
    "the key can be seen in clear text on the screen!",   // LA_CLAVE_SE_VE_EN_CLARO_EN_LA
    "the account is not deleted",   // LA_CUENTA_NO_SE_BORRA
    "RFC 6238: 287 082; key hidden and encrypted; no reliable time, no codes",   // RFC_6238_287_082_CLAVE_OCULTA_Y
    "it does not generate (TRNG?)",   // NO_GENERA_TRNG
    "the password does not have 24 characters of the 4 types",   // LA_CONTRASENA_NO_TIENE_24
    "with \"No look-alikes\" a 0, O, o, 1, l or I shows up",   // CON_SIN_PARECIDOS_SALE_UN_0_O_O
    "the generated password is not hidden",   // LA_CONTRASENA_GENERADA_NO_SALE
    "\"Save as a new password\" does not put it in the editor",   // GUARDAR_COMO_CONTRASENA_NUEVA_NO
    "the \"- _\" button is not checked (or \"All\" is still checked)",   // EL_BOTON_NO_QUEDA_MARCADO_O
    "with \"- _\" another symbol shows up (or none)",   // CON_SALE_OTRO_SIMBOLO_O_NINGUNO
    "\"My own\" #%%&* is cut when opening the panel (\"%s\")",   // LOS_MIOS_SE_CORTA_AL_ABRIR_EL
    "with \"My own\" the field to type them does not show up",   // CON_LOS_MIOS_NO_SALE_EL_CAMPO
    "\"a!?b 1\" in \"My own\" does not end up as \"!?\" (\"%s\")",   // A_B_1_EN_LOS_MIOS_NO_SE_QUEDA_EN
    "with \"My own\" = !? another symbol shows up (or none)",   // CON_LOS_MIOS_SALE_OTRO_SIMBOLO_O
    "\"My own\" without valid symbols does not warn",   // LOS_MIOS_SIN_SIGNOS_VALIDOS_NO_2
    "it does not generate the phrase",   // NO_GENERA_LA_FRASE
    "the phrase does not have 6 words (%d hyphens)",   // LA_FRASE_NO_TIENE_6_PALABRAS
    "the \"Easy to remember\" button does not choose it (or its options do not show)",   // EL_BOTON_FACIL_DE_RECORDAR_NO_LA
    "\"Easy to remember\" does not come out like Horse.Door.Cloud.Slow.Sea.27",   // FACIL_DE_RECORDAR_NO_SALE_COMO
    "24 characters of 4 types, hidden, goes to the manager; \"- _\" and \"My own\"; 6-word phrase; easy to remember",   // N_24_CARACTERES_DE_4_TIPOS_OCULTA
    "3 six-sided dice give %lu",   // N_3_DADOS_DE_6_DAN
    "one die gives %lu",   // UN_DADO_DA
    "side %d comes up %lu times out of 600",   // LA_CARA_SALE_VECES_DE_600
    "the coin does not respond",   // LA_MONEDA_NO_RESPONDE
    "the coin comes up heads %lu out of 400 times",   // LA_MONEDA_SALE_CARA_DE_400_VECES
    "600 rolls: %lu %lu %lu %lu %lu %lu; coin: %lu heads out of 400",   // N_600_TIRADAS_MONEDA_CARAS_DE_400
    "the 1 s timer does not alert",   // EL_TEMPORIZADOR_DE_1_S_NO_AVISA
    "it alerts at %lu ms (it should be at 1000)",   // AVISA_A_LOS_MS_DEBERIA_A_LOS
    "the alert does not show up on the screen",   // NO_SALE_EL_AVISO_EN_LA_PANTALLA
    "the speaker does not respond (I2S)",   // EL_ALTAVOZ_NO_RESPONDE_I2S
    "\"Stop\" does not remove the alert or the sound",   // PARAR_NO_QUITA_EL_AVISO_O_EL
    "it alerts at %lu ms with beeps; \"Stop\" removes it",   // AVISA_A_LOS_MS_CON_PITIDOS_PARAR
    "the speaker does not respond or is not released",   // EL_ALTAVOZ_NO_RESPONDE_O_NO_SE
    "the second beep fails",   // EL_SEGUNDO_PITIDO_FALLA
    "after the first beep, %ld B of internal RAM are missing",   // TRAS_EL_PRIMER_PITIDO_FALTAN_B
    "each beep keeps %ld B of internal RAM",   // CADA_PITIDO_SE_QUEDA_B_DE_RAM
    "while it sounds it uses %ld B of internal RAM and releases them when silent (free: %u B)",   // MIENTRAS_SUENA_USA_B_DE_RAM_2
    "Sunrise: 8:22",   // SALIDA_8_22
    "Sunset: 17:48",   // PUESTA_17_48
    "Sunrise: ",   // SALIDA
    "in Madrid on 2026-12-05 it shows \"%s\" (it should be: sunrise 8:22, sunset 17:48)",   // EN_MADRID_EL_5_12_2026_SALE
    "Madrid, 2026-12-05: %s",   // MADRID_5_12_2026
    "the reading makes no sense (%lu mV)",   // LA_LECTURA_NO_TIENE_SENTIDO_MV
    "the battery reads %lu mV (outside 2.5-4.7 V)",   // LA_BATERIA_MARCA_MV_FUERA_DE_2_5
    "after reading the battery, the TRNG does not work",   // TRAS_LEER_LA_BATERIA_EL_TRNG_NO
    "%s V (%d %%); the TRNG is still fine afterwards",   // V_EL_TRNG_SIGUE_BIEN_DESPUES
    "the microSD space cannot be read",   // NO_SE_PUEDE_LEER_EL_ESPACIO_DE
    "the numbers make no sense (%llu of %llu bytes)",   // LOS_NUMEROS_NO_TIENEN_SENTIDO_DE
    "%s in total, %s free",   // EN_TOTAL_LIBRES
    "Amber",   // AMBAR
    "Turquoise",   // TURQUESA
    "Green",   // VERDE
    "Red",   // ROJO
    "Violet",   // VIOLETA
    "Blue",   // AZUL
    "Pink",   // ROSA
    "Grey",   // GRIS
    "Last change: ",   // ULTIMO_CAMBIO
    "Not enough memory to save: nothing has changed. (E-BD-02)",   // NO_HAY_MEMORIA_PARA_GUARDAR_NO
    "Opening the vault…",   // ABRIENDO_LA_BOVEDA
    "Cannot read the database on the microSD (or its copies). To avoid losing anything, saving is not possible. Turn it off and check the card on a computer. (E-BD-06)",   // NO_SE_PUEDE_LEER_LA_BASE_DE
    "No notes yet: create one with \"New note\".",   // AUN_NO_HAY_NOTAS_CREA_UNA_CON
    "There are no passwords from the Google CSV. They are imported from Transfer → Web → Import.",   // NO_HAY_CONTRASENAS_DEL_CSV_DE
    "No passwords of your own yet: add one with \"New password\".",   // AUN_NO_HAY_CONTRASENAS_TUYAS
    "Found: %u. Enter = go to the list.",   // ENCONTRADAS_INTRO_IR_A_LA_LISTA
    "1 note. Type to search; Enter = go to the list.",   // N_1_NOTA_ESCRIBE_PARA_BUSCAR_INTRO
    "%u notes. Type to search; Enter = go to the list.",   // NOTAS_ESCRIBE_PARA_BUSCAR_INTRO
    "1 site",   // N_1_WEB
    "%u sites",   // WEBS
    "1 password",   // N_1_CONTRASENA
    "%u passwords",   // CONTRASENAS_2
    "%s, %s%s. Type to search; Enter = go to the list.",   // ESCRIBE_PARA_BUSCAR_INTRO_IR_A
    " from the Google CSV",   // DEL_CSV_DE_GOOGLE
    "\xEF\x81\xB8" "  See %u more",   // VER_MAS
    "Mine",   // MIAS
    "\xEF\x8B\xAD" "  Delete all Google ones",   // BORRAR_TODAS_LAS_DE_GOOGLE
    "\xEF\x81\xA7" "  New password",   // NUEVA_CONTRASENA
    "(no username)",   // SIN_USUARIO
    "%u users",   // USUARIOS
    "New note",   // NOTA_NUEVA
    "\xEF\x80\xA1" "  Password change pending: finish it",   // CAMBIO_DE_CONTRASENA_PENDIENTE
    "\xEF\x80\xA1" "  Change the password on the website",   // CAMBIAR_LA_CONTRASENA_EN_LA_WEB_2
    "\xEF\x80\x8B" "  Old passwords · %u",   // CONTRASENAS_ANTIGUAS_2
    "Password · Google",   // CONTRASENA_GOOGLE
    "Not enough memory to save: nothing has been deleted. (E-BD-03)",   // NO_HAY_MEMORIA_PARA_GUARDAR_NO_2
    "Deleting…",   // BORRANDO
    "Delete the password imported from the Google CSV? The \"Mine\" ones are not touched. It cannot be undone.",   // BORRAR_LA_CONTRASENA_IMPORTADA
    "Delete the %u passwords imported from the Google CSV? The \"Mine\" ones are not touched. It cannot be undone.",   // BORRAR_LAS_CONTRASENAS
    "\xEF\x8B\xAD" "  Delete all",   // BORRAR_TODAS
    "Search…",   // BUSCAR
    "1 user on %s",   // N_1_USUARIO_EN
    "%u users on %s",   // USUARIOS_EN
    "There are no users left on this website.",   // YA_NO_QUEDA_NINGUN_USUARIO_EN
    "\xEF\x81\xA7" "  Add user",   // ANADIR_USUARIO
    "Delete this note? It cannot be recovered.",   // BORRAR_ESTA_NOTA_NO_SE_PODRA
    "Throw away this new note?",   // TIRAR_ESTA_NOTA_NUEVA
    "Title",   // TITULO
    "Type here…",   // ESCRIBE_AQUI
    "Delete this password? It cannot be recovered.",   // BORRAR_ESTA_CONTRASENA_NO_SE
    "Throw away this new password?",   // TIRAR_ESTA_CONTRASENA_NUEVA
    "Type username",   // ESCRIBIR_USUARIO
    "Type password",   // ESCRIBIR_CONTRASENA
    "Username + Tab + password",   // USUARIO_TAB_CONTRASENA
    "Password set: press Save to save it.",   // CONTRASENA_PUESTA_PULSA_GUARDAR
    "Suggest password",   // SUGERIR_CONTRASENA
    "This password is no longer there.",   // ESTA_CONTRASENA_YA_NO_ESTA
    "Website or link (e.g. google.com)",   // WEB_O_ENLACE_P_EJ_GOOGLE_COM
    "Username or email",   // USUARIO_O_CORREO
    "\xEF\x84\x9C" "  Type username",   // ESCRIBIR_USUARIO_2
    "\xEF\x84\x9C" "  Type password",   // ESCRIBIR_CONTRASENA_2
    "\xEF\x84\x9C" "  Username + Tab + password",   // USUARIO_TAB_CONTRASENA_2
    "\xEF\x80\xA1" "  Suggest password",   // SUGERIR_CONTRASENA_2
    "Move to \"My passwords\"",   // PASAR_A_MIS_CONTRASENAS
    "Name (optional)",   // NOMBRE_OPCIONAL
    "Note (optional)",   // NOTA_OPCIONAL
    "There is already a new password pending. If you have already typed it on the website, do not make another one: use \"Type new\" or \"Confirm change\". Make another one?",   // YA_HAY_UNA_CONTRASENA_NUEVA
    "\xEF\x80\xA1" "  Make another",   // HACER_OTRA
    "Typed twice (new, Tab and new). Press Enter yourself on the computer: the T-Deck never presses it. When the website says it has changed, \"Confirm change\".",   // ESCRITA_DOS_VECES_NUEVA_TAB_Y
    "Typed once. Press Enter yourself on the computer: the T-Deck never presses it. When the website says it has changed, \"Confirm change\".",   // ESCRITA_UNA_VEZ_PULSA_TU_INTRO
    "Type old",   // ESCRIBIR_ANTIGUA
    "First, \"Generate new\".",   // PRIMERO_GENERAR_NUEVA
    "Type new (twice)",   // ESCRIBIR_NUEVA_DOS_VECES
    "Type new (once)",   // ESCRIBIR_NUEVA_UNA_VEZ
    "Has the website already accepted the new password? When you confirm, the new one becomes this account's password and the old one is kept in \"Old passwords\".",   // LA_WEB_YA_HA_ACEPTADO_LA
    "\xEF\x80\x8C" "  Yes, confirm",   // SI_CONFIRMAR
    "Discard the new password? If you have already changed it on the website, do not discard it: the website will only accept the new one.",   // DESCARTAR_LA_CONTRASENA_NUEVA_SI
    "\xEF\x8B\xAD" "  Discard the new one",   // DESCARTAR_LA_NUEVA
    "There is a new password pending from before: continue with \"Type new\" and \"Confirm change\", or discard it.",   // HAY_UNA_CONTRASENA_NUEVA
    "On the computer, open the website's page to change the password. Before each step, put the cursor in its field.",   // EN_EL_ORDENADOR_ABRE_EN_LA_WEB
    "\xEF\x84\x9C" "  1. Type old",   // N_1_ESCRIBIR_ANTIGUA
    "\xEF\x80\xA1" "  2. Generate new",   // N_2_GENERAR_NUEVA
    "Another type (if the website asks for something else)",   // OTRO_TIPO_SI_LA_WEB_PIDE_OTRA
    "New, pending: until \"Confirm change\", this account's password is still the old one.",   // NUEVA_PENDIENTE_HASTA_CONFIRMAR
    "\"Type new\" types it twice (new, Tab and new), for the new field and the confirm field. If the website has only one field, \"Only once\".",   // ESCRIBIR_NUEVA_LA_ESCRIBE_DOS
    "\xEF\x84\x9C" "  3. Type new",   // N_3_ESCRIBIR_NUEVA
    "\xEF\x84\x9C" "  Only once",   // SOLO_UNA_VEZ
    "When the website says the password has changed:",   // CUANDO_LA_WEB_DIGA_QUE_LA
    "\xEF\x80\x8C" "  4. Confirm change",   // N_4_CONFIRMAR_CAMBIO
    "Used until ",   // USADA_HASTA_EL
    "No date (the time was not reliable)",   // SIN_FECHA_LA_HORA_NO_ERA_FIABLE
    "Delete the old password of this account? It cannot be recovered.",   // BORRAR_LA_CONTRASENA_ANTIGUA_DE
    "Delete the %u old passwords of this account? They cannot be recovered.",   // BORRAR_LAS_CONTRASENAS_ANTIGUAS
    "The last 5 passwords of this account, from the most recent to the oldest. Tap the eye to see one.",   // LAS_5_ULTIMAS_CONTRASENAS_DE
    "This account has no old passwords.",   // ESTA_CUENTA_NO_TIENE_CONTRASENAS
    "\xEF\x8B\xAD" "  Delete the old passwords",   // BORRAR_LAS_CONTRASENAS_ANTIGUAS_2
    "Old passwords deleted.",   // CONTRASENAS_ANTIGUAS_BORRADAS
    "New password saved (encrypted) as pending. Now, \"Type new\".",   // NUEVA_CONTRASENA_GUARDADA
    "Change confirmed: the new one is now this account's password, and the old one is in \"Old passwords\".",   // CAMBIO_CONFIRMADO_LA_NUEVA_YA_ES
    "New one discarded: the password is still the previous one.",   // NUEVA_DESCARTADA_LA_CONTRASENA
    "Could not read the notes and passwords database (nor its .tmp nor its copies): red warning, nothing is saved over it (E-BD-08)",   // NO_SE_PUDO_LEER_LA_BASE_DE_DATOS
    "The database was decrypted, but its content is not valid (E-BD-19)",   // LA_BASE_DE_DATOS_SE_DESCIFRO
    "Finished saving a change that was left half done (power cut).",   // SE_TERMINO_DE_GUARDAR_UN_CAMBIO
    "The file was damaged: the most recent backup has been recovered. (E-BD-09)",   // EL_ARCHIVO_ESTABA_DANADO_SE_HA
    "Could not save the database (Utilities; nothing has changed) (E-BD-10)",   // NO_SE_PUDO_GUARDAR_LA_BASE_DE
    "Could not save the notes and passwords database (nothing has changed) (E-BD-11)",   // NO_SE_PUDO_GUARDAR_LA_BASE_DE_2
    "Could not save to the microSD: nothing has been deleted. Check the card. (E-BD-14)",   // NO_SE_PUDO_GUARDAR_EN_LA_MICROSD_8
    "Note saved.",   // NOTA_GUARDADA
    "Note deleted.",   // NOTA_BORRADA
    "Moved to \"My passwords\".",   // PASADA_A_MIS_CONTRASENAS
    "Password saved.",   // CONTRASENA_GUARDADA
    "Deleted 1 password from the Google CSV.",   // BORRADA_1_CONTRASENA_DEL_CSV_DE
    "Deleted %u passwords from the Google CSV.",   // BORRADAS_CONTRASENAS_DEL_CSV_DE
    "Password deleted.",   // CONTRASENA_BORRADA
    "Saved.",   // GUARDADO
    "\xEF\x81\xA7" "  New note",   // NUEVA_NOTA
    "the background task does not finish (more than 30 s)",   // LA_TAREA_DE_FONDO_NO_TERMINA_MAS
    "the test was cut short: nothing is touched",   // LA_PRUEBA_SE_CORTO_NO_SE_TOCA
    "the vault is not open",   // LA_BOVEDA_NO_ESTA_ABIERTA_2
    "your vault is still opening or saving: wait a moment and repeat",   // TU_BOVEDA_AUN_SE_ESTA_ABRIENDO_O
    "not enough memory to take the fingerprint of your data",   // NO_HAY_MEMORIA_PARA_TOMAR_LA
    "the random generator (TRNG) does not respond",   // EL_GENERADOR_ALEATORIO_TRNG_NO_2
    "cannot write to the microSD",   // NO_SE_PUEDE_ESCRIBIR_EN_LA
    "your notes and passwords, set aside; the test goes in %s/",   // TUS_NOTAS_Y_CONTRASENAS
    "the editor does not open a new note",   // EL_EDITOR_NO_ABRE_UNA_NOTA_NUEVA
    "\"%s\" was not saved: %s",   // NO_SE_GUARDO
    "\"%s\" is not there after saving it: %s",   // NO_ESTA_TRAS_GUARDARLA
    "Zapato, árbol, Ñandú and nube: saved (encrypted) in the test folder",   // ZAPATO_ARBOL_NANDU_Y_NUBE
    "in the list",   // EN_LA_LISTA
    "shows (and it should be árbol, nube, Ñandú, Zapato)",   // SALE_Y_DEBIA_SER_ARBOL_NUBE
    "\"nandu\" finds: %s",   // NANDU_ENCUENTRA
    "nothing",   // NADA_2
    "\"blanca\" (inside the text of \"nube\") finds: %s",   // BLANCA_DENTRO_DEL_TEXTO_DE_NUBE
    "the note \"nube\" does not open",   // NO_SE_ABRE_LA_NOTA_NUBE
    "it did not notice that the note had changed",   // NO_SE_DIO_CUENTA_DE_QUE_LA_NOTA
    "Back did not ask \"Save or discard changes?\" with its buttons",   // ATRAS_NO_PREGUNTO_GUARDAR_O
    "after \"Discard\", the note changed or the question stayed open",   // TRAS_DESCARTAR_LA_NOTA_CAMBIO_O
    "it asked \"Save or discard changes?\" and, after discarding, the note is the same",   // PREGUNTO_GUARDAR_O_DESCARTAR
    "Back did not ask \"Save or discard changes?\"",   // ATRAS_NO_PREGUNTO_GUARDAR_O_2
    "after \"Save\" the text did not change (%s)",   // TRAS_GUARDAR_EL_TEXTO_NO_CAMBIO
    "saved from the question: \"%s\"",   // GUARDADA_DESDE_LA_PREGUNTA
    "the note \"Zapato\" does not open",   // NO_SE_ABRE_LA_NOTA_ZAPATO
    "Delete this note?",   // BORRAR_ESTA_NOTA
    "it did not ask for confirmation before deleting",   // NO_PIDIO_CONFIRMACION_ANTES_DE
    "\"Zapato\" is still there after deleting it",   // ZAPATO_SIGUE_AHI_TRAS_BORRARLA
    "it asked for confirmation and \"Zapato\" is gone (3 left)",   // PIDIO_CONFIRMACION_Y_ZAPATO_YA
    "it was not saved: %s",   // NO_SE_GUARDO_2
    "it is not there after saving it",   // NO_ESTA_TRAS_GUARDARLA_2
    "google.com · ana@correo.es: saved",   // GOOGLE_COM_ANA_CORREO_ES
    "the google.com password does not open",   // NO_SE_ABRE_LA_CONTRASENA_DE
    "the password is NOT hidden when opening it",   // LA_CONTRASENA_NO_SALE_OCULTA_AL
    "it is hidden (the eye is turned off in Accessibility: not tested)",   // SALE_OCULTA_EL_OJO_ESTA
    "the eye does not show it",   // EL_OJO_NO_LA_ENSENA
    "pressing the eye again does not hide it",   // AL_PULSAR_OTRA_VEZ_EL_OJO_NO_SE
    "it is hidden (only dots), the eye shows it and hides it again",   // SALE_OCULTA_SOLO_PUNTOS_EL_OJO
    "the editor does not open",   // NO_SE_ABRE_EL_EDITOR
    "\"Suggest password\" does not open its panel",   // SUGERIR_CONTRASENA_NO_ABRE_SU
    "when opening the panel, \"My own\" (#%%&*) is cut: \"%s\"",   // AL_ABRIR_EL_PANEL_LOS_MIOS_SE
    "the suggested one does not have 18 characters with - or _ (it has %u)",   // LA_SUGERIDA_NO_TIENE_18
    "when it opens, the focus is not on \"Use this one\"",   // AL_ABRIRSE_EL_FOCO_NO_ESTA_EN
    "Back does not close the panel, or it touches the password",   // ATRAS_NO_CIERRA_EL_PANEL_O_TOCA
    "when closing it, the suggestion stays in the panel",   // AL_CERRARLO_LO_SUGERIDO_SE_QUEDA
    "\"Use this one\" does not put it (hidden) in the password field",   // USAR_ESTA_NO_LA_PONE_OCULTA_EN
    "after saving and reading from the card, it is not there (or it is not \"Mine\", or it is another password)",   // TRAS_GUARDAR_Y_LEER_DE_LA
    "the options (18 characters, - _, \"My own\" #%%&*) were not saved with it",   // LAS_OPCIONES_18_CARACTERES_LOS
    "18 characters with - or _; \"My own\" intact; Back touches nothing; \"Use this one\" puts it hidden; saved as \"Mine\"",   // N_18_CARACTERES_CON_O_LOS_MIOS
    "the second user was not saved: %s",   // EL_SEGUNDO_USUARIO_NO_SE_GUARDO
    "(google.com does not show up)",   // NO_SALE_GOOGLE_COM
    "2 users",   // N_2_USUARIOS
    "the list shows \"google.com: %s\"%s",   // LA_LISTA_ENSENA_GOOGLE_COM
    " (it should be \"2 users\")",   // DEBIA_SER_2_USUARIOS
    "it let the same user be saved again",   // DEJO_GUARDAR_EL_MISMO_USUARIO
    "There is already a password for that username",   // YA_HAY_UNA_CONTRASENA_DE_ESE_2
    "it did not warn: \"%s\"",   // NO_AVISO
    "\"ANA@correo.es\" on google.com: warns \"There is already a password for that username…\"",   // ANA_CORREO_ES_EN_GOOGLE_COM
    "Delete all",   // BORRAR_TODAS_2
    "google.com: 2 users",   // GOOGLE_COM_2_USUARIOS
    "New password",   // NUEVA_CONTRASENA_2
    "the \"Google\" list shows \"%s\"",   // LA_LISTA_DE_GOOGLE_ENSENA
    "the \"Mine\" list shows \"%s\"",   // LA_LISTA_DE_MIAS_ENSENA
    "the big button does not change (\"New password\" / \"Delete all\")",   // EL_BOTON_GRANDE_NO_CAMBIA_NUEVA
    "a \"Google\" one does not open",   // NO_SE_ABRE_UNA_DE_GOOGLE
    "a \"Google\" one is not saved",   // NO_SE_GUARDA_UNA_DE_GOOGLE
    "it does not open after moving it",   // NO_SE_ABRE_TRAS_PASARLA
    "\"Move to My passwords\" does not show up (only) on the \"Google\" ones",   // PASAR_A_MIS_CONTRASENAS_NO_SALE
    "when edited on the T-Deck, a \"Google\" one changes group",   // AL_EDITARLA_EN_EL_T_DECK_UNA_DE
    "\"Move to My passwords\" does not move it",   // PASAR_A_MIS_CONTRASENAS_NO_LA
    "Delete the 2 passwords",   // BORRAR_LAS_2_CONTRASENAS
    "it does not ask before deleting (\"%s\")",   // NO_PREGUNTA_ANTES_DE_BORRAR
    "\"Delete all Google ones\" touches mine or leaves some",   // BORRAR_TODAS_LAS_DE_GOOGLE_TOCA_2
    "after reopening the vault, the deletion is not saved",   // TRAS_VOLVER_A_ABRIR_LA_BOVEDA_EL
    "each group with its list; editing keeps the group; \"Move to My passwords\"; \"Delete all Google ones\" asks, keeps my %u and is saved",   // CADA_GRUPO_CON_SU_LISTA_EDITAR
    "the editor does not open a new password",   // EL_EDITOR_NO_ABRE_UNA_CONTRASENA
    "on a new password (not saved yet) the type-over-USB buttons show up",   // EN_UNA_CONTRASENA_NUEVA_AUN_SIN
    "not enough memory (PSRAM) for the fake computer",   // NO_HAY_MEMORIA_PSRAM_PARA_EL
    "on a saved password the type-over-USB buttons do not show up",   // EN_UNA_CONTRASENA_GUARDADA_NO
    "\"Username + Tab + password\": %u keys (there should be %u), %u Tab (at key %d)%s. %s",   // USUARIO_TAB_CONTRASENA_TECLAS
    ", and it pressed Enter!",   // Y_PULSO_INTRO
    "with unsaved changes, it does not ask \"Save or discard changes?\" before typing",   // CON_CAMBIOS_SIN_GUARDAR_NO
    "after \"Discard\", the username does not go back to the saved one",   // TRAS_DESCARTAR_EL_USUARIO_NO
    "after \"Discard\", \"Type username\" types %u keys (there should be %u)",   // TRAS_DESCARTAR_ESCRIBIR_USUARIO
    "with unsaved changes, it does not ask before typing",   // CON_CAMBIOS_SIN_GUARDAR_NO_2
    "\"Save\" (in the question) does not save before typing",   // GUARDAR_EN_LA_PREGUNTA_NO_GUARDA
    "after \"Save\", \"Type password\" types %u keys (there should be %u)",   // TRAS_GUARDAR_ESCRIBIR_CONTRASENA
    "only on saved ones; \"Username + Tab + password\" = %u keys, one Tab and no Enter; with unsaved changes, first the question, then it types what is saved",   // SOLO_EN_LAS_GUARDADAS_USUARIO
    "the google.com password is not there",   // NO_ESTA_LA_CONTRASENA_DE_GOOGLE
    "with no change in progress, steps 3 and 4 already show up",   // SIN_CAMBIO_EN_MARCHA_YA_SALEN
    "\"Type old\" types %u keys (there should be %u)",   // ESCRIBIR_ANTIGUA_ESCRIBE_TECLAS
    "after reopening the vault, the password is not there",   // TRAS_VOLVER_A_ABRIR_LA_BOVEDA_LA
    "the pending new one is not \"Easy to remember\" (or it was not saved to the card)",   // LA_NUEVA_PENDIENTE_NO_ES_FACIL
    "when generating the new one, the old one changed: it must stay until \"Confirm change\"",   // AL_GENERAR_LA_NUEVA_LA_ANTIGUA
    "the new one is not hidden in its field, with steps 3 and 4",   // LA_NUEVA_NO_SALE_OCULTA_EN_SU
    "you can type or delete in the new one's field",   // SE_PUEDE_ESCRIBIR_O_BORRAR_EN_EL
    "There is already a new password pending",   // YA_HAY_UNA_CONTRASENA_NUEVA_2
    "with a new one pending, \"Generate new\" does not ask first",   // CON_UNA_NUEVA_PENDIENTE_GENERAR
    "\"Cancel\" changed the new one",   // CANCELAR_HA_CAMBIADO_LA_NUEVA
    "\"Type new\": %u keys (there should be %u: new, Tab and new), %u Tab (at key %d)",   // ESCRIBIR_NUEVA_TECLAS_DEBIAN_SER
    "\"Only once\": %u keys (there should be %u)",   // SOLO_UNA_VEZ_TECLAS_DEBIAN_SER
    "Has the website already accepted",   // LA_WEB_YA_HA_ACEPTADO
    "\"Confirm change\" does not ask first",   // CONFIRMAR_CAMBIO_NO_PREGUNTA
    "after confirming, the password is no longer there",   // TRAS_CONFIRMAR_LA_CONTRASENA_YA
    "after confirming, the password is not the new one (or the new one is still pending)",   // TRAS_CONFIRMAR_LA_CONTRASENA_NO
    "after confirming, the old one is not the first in \"Old passwords\"",   // TRAS_CONFIRMAR_LA_ANTIGUA_NO
    "after confirming, the new one is still on the screen as pending",   // TRAS_CONFIRMAR_LA_NUEVA_SIGUE_EN
    "\"Another type\" does not open the generator panel (or its \"Easy to remember\" is wrong)",   // OTRO_TIPO_NO_ABRE_EL_PANEL_DEL
    "\"Use this one\" does not close the panel",   // USAR_ESTA_NO_CIERRA_EL_PANEL
    "\"Use this one\" (in \"Another type\") does not leave it as the pending new one",   // USAR_ESTA_EN_OTRO_TIPO_NO_LA
    "Discard the new password?",   // DESCARTAR_LA_CONTRASENA_NUEVA
    "\"Discard the new one\" does not ask first",   // DESCARTAR_LA_NUEVA_NO_PREGUNTA
    "after discarding, the password is no longer there",   // TRAS_DESCARTAR_LA_CONTRASENA_YA
    "\"Discard the new one\" touched something other than the new one",   // DESCARTAR_LA_NUEVA_HA_TOCADO
    "types the old one; new easy-to-remember one, pending and encrypted; new + Tab + new; on confirming, the old one goes to the history; \"Another type\" and \"Discard\"",   // ESCRIBE_LA_ANTIGUA_NUEVA_FACIL
    "change %d was not saved: %s",   // NO_SE_GUARDO_EL_CAMBIO
    "the google.com password is no longer there",   // LA_CONTRASENA_DE_GOOGLE_COM_YA
    "after 6 changes, the last 5 old ones are not kept, from the most recent to the oldest (there are %u)",   // TRAS_6_CAMBIOS_NO_QUEDAN_LAS_5
    "No date",   // SIN_FECHA_2
    "Delete the 5 old passwords",   // BORRAR_LAS_5_CONTRASENAS
    "the editor does not show \"Old passwords · 5\"",   // EL_EDITOR_NO_ENSENA_CONTRASENAS
    "the old ones are not hidden (only dots) in their fields",   // LAS_ANTIGUAS_NO_SALEN_OCULTAS
    "the old ones do not have their number and date (\"1. Used until…\" or \"No date\")",   // LAS_ANTIGUAS_NO_LLEVAN_SU_NUMERO
    "you can type in an old one's field",   // SE_PUEDE_ESCRIBIR_EN_EL_CAMPO_DE
    "the eye does not show (and hide again) an old one",   // EL_OJO_NO_ENSENA_Y_VUELVE_A
    "\"Delete the old passwords\" does not ask first",   // BORRAR_LAS_CONTRASENAS_ANTIGUAS_3
    "after deleting them (and reopening the vault) they are still there, or the password changed",   // TRAS_BORRARLAS_Y_VOLVER_A_ABRIR
    "the screen does not end up empty, or the old ones stay in their fields on exit",   // LA_PANTALLA_NO_SE_QUEDA_VACIA_O
    "after 6 changes, the last 5 (most recent first), hidden, read-only and with their date; the eye shows them; \"Delete\" asks and it is saved",   // TRAS_6_CAMBIOS_LAS_5_ULTIMAS_LA
    "it could not be reopened",   // NO_SE_PUDO_VOLVER_A_ABRIR
    "on reopening it, something has changed",   // AL_VOLVER_A_ABRIRLA_ALGO_HA
    "closed and opened again: %u notes and %u passwords, the same",   // CERRADA_Y_ABIERTA_OTRA_VEZ_NOTAS
    "half done",   // A_MEDIAS
    "on opening, the save that was left half done was not finished",   // AL_ABRIR_NO_SE_TERMINO_EL
    "on opening, the save was finished (\"Corte de luz\" is there) and it warns about the power cut",   // AL_ABRIR_SE_TERMINO_EL_GUARDADO
    "could not prepare the half-written .tmp",   // NO_SE_PUDO_PREPARAR_EL_TMP_A
    "the previous version was not kept whole (or the broken .tmp is still there)",   // NO_QUEDO_LA_VERSION_ANTERIOR
    "the previous version remains, whole; the broken .tmp is discarded",   // QUEDA_LA_VERSION_ANTERIOR_ENTERA
    "it would have locked without saving what was typed",   // SE_HABRIA_BLOQUEADO_SIN_GUARDAR
    "after saving it still did not allow locking",   // DESPUES_DE_GUARDAR_AUN_NO_DEJABA
    "what was typed is not there after reopening",   // LO_ESCRITO_NO_ESTA_TRAS_VOLVER_A
    "what was typed was saved before locking (checked after reopening)",   // LO_ESCRITO_SE_GUARDO_ANTES_DE
    "there was no file and copies to damage",   // NO_HABIA_ARCHIVO_Y_COPIAS_QUE
    "Cannot read the database",   // NO_SE_PUEDE_LEER_LA_BASE_DE_2
    "with the file and its copies damaged, it opened as if nothing happened",   // CON_EL_ARCHIVO_Y_SUS_COPIAS
    "the red warning \"Cannot read the database…\" does not show up",   // NO_SALE_EL_AVISO_ROJO_NO_SE
    "with the database damaged it was still possible to create or save",   // CON_LA_BASE_DE_DATOS_DANADA_AUN
    "the damaged files were overwritten!",   // SE_ESCRIBIO_ENCIMA_DE_LOS
    "red warning, \"New note\" disabled and the %d damaged files, untouched",   // AVISO_ROJO_NUEVA_NOTA
    "could not start saving: %s",   // NO_SE_PUDO_EMPEZAR_A_GUARDAR
    "could not save to the microSD",   // NO_SE_PUDO_GUARDAR_EN_LA_MICROSD_9
    "the memory is damaged (broken control marks)!",   // LA_MEMORIA_ESTA_DANADA_MARCAS_DE
    "LVGL used the internal RAM (%u blocks now, max %u bytes): everything should go to the PSRAM",   // LVGL_HA_USADO_LA_RAM_INTERNA
    "free memory keeps dropping: %ld B of internal RAM and %ld of PSRAM in %d rounds (%s after each one: %u %u %u %u)",   // LA_MEMORIA_LIBRE_VA_BAJANDO_B_DE
    "internal",   // INTERNA
    "%d rounds of 120 notes and 120 passwords. Free: internal RAM %u → %u, PSRAM %u → %u; intact",   // RONDAS_DE_120_NOTAS_Y_120
    "test folder deleted (your data had not been set aside)",   // CARPETA_DE_PRUEBA_BORRADA_TUS
    "your notes and passwords in RAM are not the same as at the start!",   // TUS_NOTAS_Y_CONTRASENAS_EN_LA
    "your database on the card (or its copies) has changed!",   // TU_BASE_DE_DATOS_DE_LA_TARJETA_O
    "your notes and passwords, the same as before (also your files on the card)",   // TUS_NOTAS_Y_CONTRASENAS_IGUALES
    "The vault is not open.",   // LA_BOVEDA_NO_ESTA_ABIERTA_3
    "Opening the vault… One moment.",   // ABRIENDO_LA_BOVEDA_UN_MOMENTO
    "This data is from a newer version of Bóveda: this one cannot read it and saves nothing over it. Install that version again (or a newer one). (E-BD-20)",   // BD_NUEVA_AVISO
    "Cannot read the database: nothing is saved over it (see Notes). (E-BD-07)",   // NO_SE_PUEDE_LEER_LA_BASE_DE_3
    "Saving… One moment.",   // GUARDANDO_UN_MOMENTO
    "Language · Idioma",   // IDIOMA_LANGUAGE
    "Choose your language · Elige el idioma",   // ELIGE_EL_IDIOMA_CHOOSE
    "You can change it later in Settings → Language.\nSe puede cambiar después en Configuración → Idioma.",   // SE_PUEDE_CAMBIAR_DESPUES_IDIOMA
    "Computer keyboard",   // TECLADO_DEL_ORDENADOR
    "Which keyboard does your computer use?",   // QUE_TECLADO_TIENE_TU_ORDENADOR
    "Spanish (Spain)",   // TECLADO_ESPANOL_ESPANA
    "English (US)",   // TECLADO_INGLES_EE_UU
    "The T-Deck can type your usernames and passwords over the USB cable, like a keyboard: it has to use the same layout as the computer. You can change it in Settings → USB keyboard.",   // EL_T_DECK_PUEDE_ESCRIBIR_POR_USB
    "The language of the screens, the messages, the Diagnostics reports and the Transfer website. It changes right away.",   // EL_IDIOMA_DE_LAS_PANTALLAS
    "The computer keyboard (for typing over USB) is chosen separately, in Settings → USB keyboard.",   // EL_TECLADO_DEL_ORDENADOR_APARTE
    "The language could not be saved: it is used until the T-Deck is switched off. (E-NVS-10)",   // NO_SE_PUDO_GUARDAR_EL_IDIOMA
    "Language (first boot)",   // PANT_IDIOMA_INICIAL
    "Computer keyboard (first boot)",   // PANT_TECLADO_INICIAL
    "Language: Spanish and English",   // IDIOMA_DOS_IDIOMAS
    "Checks that every text in Bóveda is in Spanish and in English, with the same slots for numbers and names, that each error code (E-…) is the same in both and is not repeated, that dates and numbers follow the language and that technical errors carry their code in both. It does not change your language or touch your data. It takes a second.",   // COMPRUEBA_QUE_CADA_TEXTO_ESTA_EN
    "All texts, in both languages",   // TODOS_LOS_TEXTOS_EN_LOS_DOS
    "The same slots (numbers, names) in both",   // LOS_MISMOS_HUECOS_D_S_EN_LOS
    "The same error codes in both",   // LOS_MISMOS_CODIGOS_DE_ERROR
    "Dates and numbers, in each language",   // FECHAS_Y_NUMEROS_EN_CADA
    "Technical errors, with their code in both",   // ERRORES_TECNICOS_EN_LOS_DOS
    "text %u is missing a language",   // EL_TEXTO_N_FALTA_EN_UN_IDIOMA
    "%u texts, in Spanish and in English",   // TEXTOS_EN_ESPANOL_Y_EN_INGLES
    "text %u does not have the same slots: \"%s\" and \"%s\"",   // EL_TEXTO_N_NO_TIENE_LOS_MISMOS
    "in each text, the same slots in the same order in both languages",   // LOS_MISMOS_HUECOS_EN_LOS_DOS
    "the error code of text %u is not the same in both languages",   // EL_CODIGO_DEL_TEXTO_N_NO_ES_EL
    "code %s is in two texts",   // EL_CODIGO_ESTA_EN_DOS_TEXTOS
    "%u error codes: each one in a single text and the same in both languages",   // CODIGOS_DE_ERROR_CADA_UNO_EN_UN
    "dates or numbers do not follow the language",   // LAS_FECHAS_O_LOS_NUMEROS_NO
    "\"5 de diciembre de 2026\" and \"December 5, 2026\"; 13,5 and 20 000 · 13.5 and 20,000",   // FECHAS_Y_NUMEROS_SEGUN_EL_IDIOMA
    "a technical error does not carry the same code in both languages",   // UN_ERROR_TECNICO_NO_LLEVA_EL_MISMO
    "a microSD error shows %s in Spanish and in English, with its text translated",   // UN_ERROR_TECNICO_LLEVA_EL_MISMO
    "Language tests",   // PRUEBAS_DEL_IDIOMA
    "Type over USB",   // ESCRIBIR_POR_USB
    "You typed this password over USB and it is not saved. Save it as a new password?",   // LA_ESCRIBISTE_POR_USB_Y_NO_ESTA
    "Stay here",   // SEGUIR_EN_EL_GENERADOR
    "Generator: type over USB and ask when leaving",   // GENERADOR_ESCRIBIR_POR_USB_Y
    "\"Type over USB\" sent %u and %u keys instead of %u (or it pressed Enter or Tab, or the password changed)",   // ESCRIBIR_POR_USB_TECLAS_EN_VEZ_DE
    "after typing it over USB, it does not ask to save it when leaving",   // AL_SALIR_NO_PREGUNTA_SI_GUARDARLA
    "\"Stay here\" does not close the question or forgets that it was typed",   // SEGUIR_AQUI_NO_CIERRA_LA_PREGUNTA
    "\"Save\" in the question does not open the new password with the generated one",   // GUARDAR_EN_LA_PREGUNTA_NO_ABRE_LA
    "after saving it, it still asks when leaving",   // TRAS_GUARDARLA_SIGUE_PREGUNTANDO
    "types the same password twice (%u keys each time, without Enter or Tab); when leaving it asks to save it; \"Stay here\" and \"Save\" work",   // ESCRIBE_LA_MISMA_DOS_VECES_SIN
    "Keyboard and mouse: letters and signs (Spanish and English)",   // TR_P_LETRAS
    "Keyboard and mouse: Enter, Backspace, Tab, Esc, Delete, arrows and F1–F12",   // TR_P_ESPECIALES
    "Keyboard and mouse: Ctrl, Alt, Shift and Windows, for the next key",   // TR_P_MODIFICADORES
    "Keyboard and mouse: moving the mouse with acceleration",   // TR_P_MOVER
    "Keyboard and mouse: click, drag, right click and Ctrl+click",   // TR_P_CLIC
    "Keyboard and mouse: \"Scroll\" moves the page",   // TR_P_DESPLAZAR
    "Keyboard and mouse: release everything, no computer and if it stops answering",   // TR_P_SOLTAR
    "there is no memory for the fake computer",   // TR_SIN_MEMORIA_PRUEBA
    "%s: %u keys pressed, it should be %u",   // TR_TECLAS_N_DEBIAN_SER
    "%s: key %u is %02X:%02X and it should be %02X:%02X",   // TR_TECLA_ES_DEBIA_SER
    "%s: something was left pressed on the computer",   // TR_QUEDO_ALGO_PULSADO
    "U+%04X does not exist in this layout and something was sent anyway",   // TR_NO_SALE_Y_ENVIO
    "%s: it was not sent",   // TR_NO_SE_ENVIO
    "13 characters with both layouts: the same keys as \"Type over USB\"; what does not exist (ñ € in English) is not sent",   // TR_LETRAS_BIEN
    "special key %d: code %02X, it should be %02X",   // TR_CODIGO_MAL
    "%u special keys with their code, Enter too; nothing is left pressed",   // TR_ESPECIALES_BIEN
    "tapping Ctrl does not set it",   // TR_CTRL_NO_SE_PUSO
    "tapping Ctrl twice does not clear it (or sends something)",   // TR_CTRL_NO_SE_QUITO
    "Ctrl is still set after a key",   // TR_CTRL_NO_SE_GASTO
    "tapping Windows once already sends something",   // TR_WIN_ENVIO_ANTES
    "Windows twice does not send the Windows key alone (or does not release it)",   // TR_WIN_SOLA_MAL
    "Ctrl+C, Ctrl+Alt+Delete, Shift+á = Á; they last one key, another tap clears them and Windows twice = Windows alone",   // TR_MODIFICADORES_BIEN
    "with %d pulses (speed %d) it does not move right",   // TR_PIXELES_MAL
    "no acceleration with %d pulses (speed %d)",   // TR_SIN_ACELERACION
    "speed %d is not faster than the previous one",   // TR_VELOCIDAD_MAL
    "while moving, a report arrived that is not only a move",   // TR_INFORME_RATON_RARO
    "it moved %d, %d and it should be %d, -%d (in %u reports)",   // TR_SUMA_MAL
    "with acceleration: 1 pulse = %d px, 5 pulses = %d px (normal); split into pieces of 127 at most",   // TR_MOVER_BIEN
    "pressing the ball does not send the left button",   // TR_CLIC_MAL
    "turning the ball while pressed does not drag",   // TR_ARRASTRAR_MAL
    "releasing the ball does not release the button",   // TR_CLIC_NO_SE_SOLTO
    "with \"Right click\" the right button is not sent",   // TR_CLIC_DERECHO_MAL
    "\"Right click\" is still on after one click",   // TR_CLIC_DERECHO_SIGUE
    "Ctrl+click does not hold Ctrl during the click or does not release it",   // TR_CTRL_CLIC_MAL
    "left click, drag with the ball pressed, \"Right click\" for one click and Ctrl+click",   // TR_CLIC_BIEN
    "with \"Scroll\" the pointer moved",   // TR_DESPLAZAR_MOVIO
    "with \"Scroll\", wheel %d and sideways %d (they should be 1 and 1)",   // TR_DESPLAZAR_MAL
    "without \"Scroll\" the ball still moves the page",   // TR_DESPLAZAR_NO_SE_QUITO
    "the ball moves the page up, down and sideways (one step every %d pulses) without moving the pointer",   // TR_DESPLAZAR_BIEN
    "before releasing everything nothing was pressed",   // TR_NADA_PULSADO_ANTES
    "\"release everything\" leaves something pressed",   // TR_NO_SOLTO_TODO
    "with no computer something was sent (or it does not say so)",   // TR_SIN_ORDENADOR_ENVIO
    "when the computer stops answering it does not say so",   // TR_FALLO_NO_DICHO
    "everything is released (keys, buttons, Ctrl, \"Right click\"); with no computer it sends nothing; if it stops answering, it says so",   // TR_SOLTAR_BIEN
    "Keyboard and mouse",   // TECLADO_Y_RATON
    "Keyboard and mouse tests",   // PRUEBAS_DE_TECLADO_Y_RATON
    "The T-Deck as the computer's keyboard and mouse (USB cable)",   // EL_T_DECK_COMO_TECLADO_Y_RATON
    "Keyboard and mouse: the logic",   // TECLADO_Y_RATON_LOGICA
    "Keyboard and mouse: the screen and the device",   // TECLADO_Y_RATON_EN_EL_T_DECK
    "First the logic (keys, Ctrl, Alt, Shift, Windows, mouse, click, Scroll and release everything) and then the screen and the device, always with a fake computer: it never types on yours.",   // PRIMERO_LA_LOGICA_TR
    "Connected: what you type and the ball go to the computer.",   // TR_CONECTADO_VA_AL_ORDENADOR
    "Connect the USB cable to a computer of yours.",   // TR_CONECTA_EL_CABLE
    "\"%s\" does not exist on the computer's %s keyboard: it was not sent.",   // TR_NO_EXISTE_EN_EL_TECLADO
    "English (US)",   // TR_DIST_INGLES
    "Spanish",   // TR_DIST_ESPANOL
    "The computer is not taking the keys: everything was released. (E-USB-03)",   // TR_EL_ORDENADOR_NO_RESPONDE
    "There is no memory for the keyboard and mouse mode. (E-USB-04)",   // TR_SIN_MEMORIA
    "Exit",   // TR_SALIR
    "Ctrl",   // TR_CTRL
    "Alt",   // TR_ALT
    "Shift",   // TR_MAYUS
    "R-click",   // TR_CLIC_DERECHO
    "Scroll",   // TR_DESPLAZAR
    "Esc",   // TR_ESC
    "Tab",   // TR_TAB
    "Del",   // TR_SUPR
    "More keys: Windows, Home, End, F1–F12 \xEF\x81\x94",   // TR_MAS_TECLAS
    "Windows",   // TR_WIN
    "Home",   // TR_INICIO
    "End",   // TR_FIN
    "Pg Up",   // TR_REPAG
    "Pg Dn",   // TR_AVPAG
    "\xEF\x81\x93" " Back to the keys",   // TR_VOLVER_A_LAS_TECLAS
    "The ball moves the mouse; pressing it is a click, and if you turn it while pressed, you drag. \"R-click\": the next click is a right click. \"Scroll\": the ball moves the page. Ctrl, Alt, Shift and Windows last for the next key (another tap clears them); Windows twice opens the Start menu. Accents and ñ, as always. Exit: \"Exit\" or Alt+C. It may not work in the BIOS or before the system starts.",   // TR_AYUDA
    "Keyboard and mouse: the T-Deck keys go to the computer; Alt+C exits",   // TR_P_TECLAS_AL_ORDENADOR
    "Keyboard and mouse: the ball moves, clicks and drags",   // TR_P_LA_BOLA
    "Keyboard and mouse: the on-screen buttons",   // TR_P_BOTONES
    "Keyboard and mouse: exiting, locking and unplugging release everything",   // TR_P_SALIR
    "Keyboard and mouse: what the computer sees and the memory",   // TR_P_MEMORIA
    "the keyboard and mouse mode (or the free sending) did not turn on",   // TR_NO_SE_ENCENDIO_EL_MODO
    "a key went to the T-Deck screen instead of the computer",   // TR_TECLA_FUE_A_LA_PANTALLA
    "the computer received %u keys instead of %u (or without Enter and Backspace at the end, or something was left pressed)",   // TR_TECLAS_RECIBIDAS_MAL
    "Backspace did Back on the T-Deck",   // TR_RETROCESO_FUE_ATRAS
    "swiping would be Back (it must not exit)",   // TR_DESLIZAR_FUE_ATRAS
    "Alt+C does not exit (or it went to the computer)",   // TR_ALT_C_NO_SALE
    "\"hola\", ñ, Enter and Backspace reach the computer; Backspace and swiping do not exit; Alt+C exits",   // TR_TECLAS_BIEN
    "turning the ball does not move the mouse (or moves it the wrong way)",   // TR_BOLA_NO_MUEVE
    "with the ball pressed it does not drag",   // TR_BOLA_NO_ARRASTRA
    "releasing the ball does not release the button",   // TR_BOLA_NO_SUELTA
    "the pressed ball asked something of the T-Deck (menu or click)",   // TR_BOLA_FUE_AL_MENU
    "the ball moves the mouse, pressed it clicks and drags, and it never goes to the T-Deck menu",   // TR_BOLA_BIEN
    "the Ctrl button is not highlighted when tapped",   // TR_CTRL_NO_SE_MARCA
    "on-screen Ctrl + c does not give Ctrl+C (or Ctrl stays highlighted)",   // TR_CTRL_C_PANTALLA_MAL
    "on-screen \"R-click\" does not do a right click (or stays highlighted)",   // TR_CLIC_DERECHO_PANTALLA_MAL
    "on-screen \"Scroll\" does not move the page",   // TR_DESPLAZAR_PANTALLA_MAL
    "the on-screen ñ does not send what it should with this keyboard",   // TR_ENE_PANTALLA_MAL
    "\"More keys\" does not show the second page",   // TR_PAGINA_2_MAL
    "F5 on the second page does not send F5",   // TR_F5_MAL
    "Ctrl+C, \"R-click\", \"Scroll\", the ñ and F5 on the second page work",   // TR_BOTONES_BIEN
    "case %d (1 exit, 2 lock, 3 unplug): something was left pressed or on",   // TR_NO_SOLTO_AL_SALIR
    "with the screen closed, the free sending still sends keys or the mouse",   // TR_LIBRE_FUERA_MAL
    "exiting, locking and unplugging release everything; outside the screen nothing is sent (neither Enter nor the mouse)",   // TR_SALIR_BIEN
    "the mouse was not registered when the USB started (no PSRAM)",   // TR_SIN_RATON
    "opening and closing the mode 3 times uses %ld B of internal RAM",   // TR_RAM_INTERNA_CRECE
    "the computer sees 1 keyboard and 1 mouse; opening and closing uses no internal RAM (state of %u B in PSRAM)",   // TR_MEMORIA_BIEN
    "The vault is closed. Without the password you can stay in Utilities: press \"Back to Utilities\".",   // SB_LOGIN_CERRADA
    "Back to Utilities",   // SB_VOLVER_A_UTILIDADES
    "Lock completely",   // SB_BLOQUEAR_DEL_TODO_BOTON
    "Completely locked: Utilities no longer opens without the password.",   // SB_BLOQUEADA_DEL_TODO
    "The vault is closed. To see what is saved, type the password (tap the padlock at the top).",   // SB_CERRADA_LO_GUARDADO
    "Vault closed: these calculations are not saved and are erased when you leave the calculator.",   // SB_CALC_SOLO_MEMORIA
    "The previous password is hidden. To see it, type it over USB or save it, type the vault password. \"Generate\" makes another one.",   // SB_GEN_OCULTA
    "You typed the previous password over USB and it is not saved. Save it? (asks for the vault password)",   // SB_GEN_OCULTA_ESCRITA
    "Here is the previous password (hidden: tap the eye to see it).",   // SB_GEN_RECUPERADA
    "See the previous one (asks for the password)",   // SB_GEN_VER_LA_DE_ANTES
    "Utilities without lock: yes",   // SB_OPCION_SI
    "Utilities without lock: no",   // SB_OPCION_NO
    "If it closes while you are in Utilities, you stay there without the password (calendar, Generator, Keyboard and mouse…). What is saved asks for it. Everything stays encrypted.",   // SB_OPCION_EXPLICACION
    "On. Careful: whoever picks up the T-Deck in Utilities can use \"Keyboard and mouse\" on your computer, generate and type passwords over USB and see where it is (GPS). Locking by hand still locks everything.",   // SB_ENCENDIDA_AVISO
    "Off: when it closes, the whole vault locks, as always.",   // SB_APAGADA
    "Utilities without lock",   // SB_PRUEBAS_TITULO
    "First the rules (what opens without the password, when it closes in the background, where it goes and comes back, the option in the vault). Then, on the T-Deck, as if the vault were closed (without closing it): calculator, Generator, the password screen and Keyboard and mouse. Fake data; a fake computer.",   // SB_PRUEBAS_EXPLICACION
    "Utilities without lock: rules",   // SB_SECCION_REGLAS
    "Utilities without lock: on the T-Deck",   // SB_SECCION_EQUIPO
    "Without the password, only the utilities that do not use saved data",   // SB_P_LIBRES
    "Only the automatic lock in Utilities, with the option, closes in the background",   // SB_P_CUANDO
    "Where it goes when it closes and where it comes back after the password",   // SB_P_DESTINOS
    "The option is saved encrypted in the vault (and without it, off)",   // SB_P_OPCION
    "Calculator history in memory: the same limit",   // SB_P_CALC_MEMORIA
    "screen %d should open without the password",   // SB_P_DEBERIA_LIBRE
    "screen %d would open without the password and must not",   // SB_P_NO_DEBERIA_LIBRE
    "%d screens open without the password (there must be 11)",   // SB_P_CUANTAS_LIBRES
    "%d Utilities screens without the password; Notes, Passwords, Settings, Transfer, Places, two-step keys and recordings ask for it",   // SB_P_LIBRES_BIEN
    "the automatic lock in Utilities with the option on does not close in the background",   // SB_P_NO_CIERRA_DETRAS
    "locking by hand would close in the background (it must lock everything)",   // SB_P_A_MANO_DETRAS
    "with the option off it would close in the background",   // SB_P_APAGADA_DETRAS
    "outside Utilities (screen %d) it would close in the background",   // SB_P_FUERA_DETRAS
    "only the automatic one, with the option and in Utilities; by hand or outside Utilities, everything locks",   // SB_P_CUANDO_BIEN
    "closing on screen %d it goes to %d",   // SB_P_DESTINO_MAL
    "after the password asked on screen %d it goes back to %d",   // SB_P_VOLVER_MAL
    "a day's note goes back to the calendar, a place to the GPS, keys and recordings to the list; after the password, to what was wanted",   // SB_P_DESTINOS_BIEN
    "there is no memory for the test",   // SB_P_SIN_MEMORIA
    "saved as %d, it does not read back the same",   // SB_P_OPCION_NO_VUELVE
    "the JSON has \"ul\" when it is off or lacks it when it is on",   // SB_P_OPCION_JSON_MAL
    "a vault from before (without the option) does not come out off",   // SB_P_OPCION_VIEJA_MAL
    "when the database is emptied, the option does not go back to off",   // SB_P_OPCION_VACIAR_MAL
    "on and off read back the same; vaults from before have it off",   // SB_P_OPCION_BIEN
    "after 105 calculations there are %u (or the oldest do not leave)",   // SB_P_CALC_LIMITE_MAL
    "it accepts an empty calculation",   // SB_P_CALC_VACIA_MAL
    "at most %u calculations; the oldest leave",   // SB_P_CALC_BIEN
    "Calculator with the vault closed: only in memory",   // SB_P_E_CALC
    "Generator: the previous one, hidden until the password is typed",   // SB_P_E_GEN_OCULTA
    "Generator with the vault closed: generate and type over USB",   // SB_P_E_GEN_USB
    "Password screen: \"Back to Utilities\" and \"Lock completely\"",   // SB_P_E_LOGIN
    "Keyboard and mouse: when it closes it releases everything and goes on",   // SB_P_E_TR
    "simulating the closed vault, Utilities still see the saved data",   // SB_P_VE_LA_BOVEDA
    "the calculation did not go to the memory history (there are %u) or tried to be saved",   // SB_P_CALC_NO_A_MEMORIA
    "when leaving the calculator, the memory history is not erased",   // SB_P_CALC_NO_SE_BORRA
    "the calculation made with the vault closed reached the saved history",   // SB_P_CALC_A_LA_BOVEDA
    "the calculation goes to the memory history, never to the vault, and is erased on leaving",   // SB_P_CALC_BIEN_EQUIPO
    "with the vault closed, the previous password is not hidden (or \"See the previous one\" is missing)",   // SB_P_GEN_NO_OCULTA
    "when the vault opens, the previous password does not come back the same to its field",   // SB_P_GEN_NO_VUELVE
    "hidden while it is closed; when it opens the same one comes back (and if it was typed over USB, that is remembered)",   // SB_P_GEN_OCULTA_BIEN
    "%u keys arrived instead of %u (or an Enter or a Tab)",   // SB_P_GEN_USB_MAL
    "it generates and types it whole, without Enter; on leaving it asks whether to save it",   // SB_P_GEN_USB_BIEN
    "without being closed in the background, \"Back to Utilities\" or \"Lock completely\" show",   // SB_P_LOGIN_SIN_CERRAR
    "closed in the background, \"Back to Utilities\" and \"Lock completely\" do not show",   // SB_P_LOGIN_CERRADA_MAL
    "the two buttons only show with the vault closed in the background",   // SB_P_LOGIN_BIEN
    "when it closes something stays pressed on the computer",   // SB_P_TR_NO_SUELTA
    "after closing it no longer sends keys to the computer",   // SB_P_TR_NO_SIGUE
    "it releases Ctrl and the button, and keys keep going to the computer",   // SB_P_TR_BIEN
    "Quick recording",   // RAPIDA_TITULO
    "Saved and encrypted (%s). You can play it here now; when you sign in with your password, it will be in the Recorder.",   // RAPIDA_GUARDADA
    "Saved and encrypted. When you sign in with your password, it will be in the Recorder list.",   // RAPIDA_GUARDADA_AL_ENTRAR
    "The limit without password was reached (10 recordings or 2 hours in total): it has stopped and saved.",   // RAPIDA_LIMITE_PARADA
    "Cannot record without the password: the recording key on the microSD is not the one this T-Deck noted down. Sign in with your password. (E-BOV-12)",   // RAPIDA_CLAVE_NO_COINCIDE
    "Sign in with your password to record more.",   // RAPIDA_ENTRA_PARA_GRABAR_MAS
    "Without password: up to 10 recordings or 2 hours in total. Left: %s. They are saved encrypted; playing them later asks for the password.",   // RAPIDA_INFO
    "Encrypted while recording. After 30 s the screen light goes off: press any key to see it.",   // RAPIDA_INFO_GRABANDO
    "The Recorder recording continues (the vault is locked). When you stop, it is saved; when you sign in, it will be in its list.",   // RAPIDA_INFO_SUELTA
    "Stop the recording first.",   // RAPIDA_PARA_PRIMERO
    "Discard",   // RAPIDA_DESCARTAR
    "Discard the recording you just made? It is deleted securely. The earlier ones are not touched.",   // RAPIDA_DESCARTAR_PREGUNTA
    "Discarded: securely deleted.",   // RAPIDA_DESCARTADA
    "Could not delete it from the microSD (was it removed?). It is still encrypted on the card: when you enter with your password it will go to the Recorder and you can delete it there. (E-AUD-19)",   // RAPIDA_NO_SE_PUDO_DESCARTAR
    "It can no longer be played here: sign in with your password to play it in the Recorder.",   // RAPIDA_YA_NO_SE_PUEDE_OIR
    "Quick recording",   // RAPIDA_NOMBRE_SIN_HORA
    "Careful! What you type goes to the COMPUTER, not to the Vault: never type your password here. It closes by itself after 5 min unused.",   // TR_AVISO_DESDE_LOGIN
    "it does not record with the vault public key (mode 2)",   // NO_VA_CON_LA_CLAVE_PUBLICA
    "locking stops the recording (it should continue)",   // AL_BLOQUEAR_SE_PARA_LA_GRABACION
    "with the vault closed it does not keep writing to the microSD",   // CON_LA_BOVEDA_CERRADA_NO_SIGUE
    "Play one longer than 2 min reading the microSD (screen redrawing): not a single dropout",   // ESCUCHAR_MAS_DE_2_MIN_LEYENDO
    "it does not start playing from the microSD: %s",   // NO_EMPIEZA_LEYENDO_LA_MICROSD
    "it takes more than 3 s to start playing",   // TARDA_MAS_DE_3_S_EN_EMPEZAR
    "2 min 5 s read from the microSD in large chunks: starts in %lu ms and plays to the end without dropouts",   // LARGA_DE_LA_MICROSD_BIEN
    "Quick recording: no index, play it only with its key, \"Discard\" and move to the list",   // GRABACION_RAPIDA_PRUEBA
    "after stopping it cannot be played right after",   // RAPIDA_P_NO_QUEDA_PARA_OIR
    "the quick recording shows in the index before signing in",   // RAPIDA_P_VA_AL_INDICE
    "the name and date cannot be read with the DEK",   // RAPIDA_P_NOMBRE
    "it does not play completely right after: %s",   // RAPIDA_P_NO_SE_OYE
    "after forgetting it, it opens without the DEK",   // RAPIDA_P_SE_ABRE_SIN_CLAVE
    "\"Discard\" does not delete it",   // RAPIDA_P_DESCARTAR_NO_BORRA
    "\"Discard\" says: \"%s\"",   // RAPIDA_P_DESCARTAR_AVISO
    "\"Discard\" also deletes the earlier one",   // RAPIDA_P_DESCARTAR_BORRA_OTRA
    "on sign-in it does not move to the Recorder list",   // RAPIDA_P_NO_PASA
    "in the list, the name, date or length do not match",   // RAPIDA_P_NOMBRE_O_DURACION
    "it also stays in the quick recordings folder",   // RAPIDA_P_SE_QUEDA
    "records with no index, plays completely only with its key, then no longer; \"Discard\" deletes only that one; on sign-in it moves to the list (%s)",   // RAPIDA_P_BIEN
    "The light while recording: the first key, touch or movement only turns it on",   // LUZ_AL_GRABAR_PRUEBA
    "with the light on a key or touch is swallowed",   // LUZ_P_CON_LUZ
    "with the light off, a key does not turn it on",   // LUZ_P_TECLA
    "the next key is lost too",   // LUZ_P_SEGUNDA
    "the touch or button (%d) is not swallowed until released",   // LUZ_P_TOQUE
    "moving the ball does not turn on the light",   // LUZ_P_MOVER
    "when off, the first key, touch, click or movement only turns it on; what follows works normally",   // LUZ_P_BIEN
    "From the password screen: warning, closes after 5 min unused",   // TR_P_DESDE_LOGIN
    "it shows without signing in when it was not opened from the password screen (or the other way round)",   // TR_P_LOGIN_PUBLICA
    "the warning that typing goes to the computer does not show",   // TR_P_LOGIN_AVISO
    "the 5-minute unused count does not match",   // TR_P_LOGIN_CADUCA
    "a key does not count as use",   // TR_P_LOGIN_USO
    "it shows without signing in only if opened from there, with the warning; it closes after 5 min unused and each key counts as use",   // TR_P_LOGIN_BIEN
    "plugged in",   // BAT_CON_CABLE
    "%d%%",   // BAT_PCT
    "%s%s%s V",   // BAT_ICONO_V
    "%s%s%s\n%s V",   // BAT_ICONO_PCT_V
    "Battery calibration (discharge)",   // BAT_CAL_TITULO
    "Factor: %u (×10000) · ADC factory calibration: %u\nOne line per minute: minute;mV (raw: ×2, without the factor)\n",   // BAT_CAL_CABECERA
    "# Cancelled\n",   // BAT_CAL_CANCELADA_LINEA
    "# Stopped: the cable was plugged in\n",   // BAT_CAL_CABLE_LINEA
    "# Stopped: more than 48 hours\n",   // BAT_CAL_DEMASIADO_LINEA
    "# Curve saved (%u minutes). Raw mV from 100%% to 0%%:",   // BAT_CAL_RESULTADO_LINEA
    "# Not valid for calibrating (%u minutes): too short, too many gaps or not dropping as expected\n",   // BAT_CAL_NO_VALE_LINEA
    "Battery",   // BAT_TITULO
    "There is no memory to measure the battery.",   // BAT_SIN_MEMORIA
    "Plugged in: the battery cannot be measured while plugged in. The blue light on the side shows if it is charging.",   // BAT_ESTADO_CABLE
    "Measuring the battery…",   // BAT_ESTADO_MIDIENDO
    "%d%% · %s V",   // BAT_ESTADO_PCT_V
    "this battery's own (discharge of %u h %u min)",   // BAT_CURVA_PROPIA
    "the usual one for a lithium battery",   // BAT_CURVA_LITIO_TXT
    "none (default values)",   // BAT_ADC_NINGUNA
    "reference voltage",   // BAT_ADC_VREF
    "two points",   // BAT_ADC_DOS_PUNTOS
    "two points and curve",   // BAT_ADC_CURVA
    "adjusted with «Battery full now»",   // BAT_AJUSTADO
    "not adjusted",   // BAT_SIN_AJUSTAR
    "Reading: %s V (uncorrected) · correction ×%s (%s)\nCurve: %s\nADC factory calibration: %s",   // BAT_DETALLE
    "Top right shows:",   // BAT_MOSTRAR_TXT
    "Percentage",   // BAT_VER_PCT_BOTON
    "Voltage",   // BAT_VER_V_BOTON
    "Both",   // BAT_VER_AMBOS_BOTON
    "To fine-tune the voltage: charge the T-Deck until the blue light on the side goes off, unplug it, wait a minute without touching anything and press «Battery full now».",   // BAT_LLENA_EXPLICA
    "Battery full now",   // BAT_LLENA_BOTON
    "Remove adjustment",   // BAT_QUITAR_AJUSTE_BOTON
    "Adjusted: the correction is ×%s. From now on it reads 4.20 V with a full battery.",   // BAT_LLENA_HECHO
    "Unplug the cable first: the battery cannot be measured while plugged in.",   // BAT_LLENA_QUITA_CABLE
    "Wait a little longer: it needs to measure for 30 seconds without the cable, Wi-Fi, recording or sound.",   // BAT_LLENA_ESPERA_TXT
    "The reading is not that of a full battery (it is too far from 4.20 V). Nothing has changed.",   // BAT_LLENA_RARA_TXT
    "Adjustment removed: back to the usual correction.",   // BAT_AJUSTE_QUITADO
    "Calibrate with a discharge (best overnight): fully charge the T-Deck, unplug it and press the button. It writes the voltage to the microSD every minute until it switches itself off; do not use it meanwhile. When you switch it on again, it works out your battery's curve.",   // BAT_CAL_EXPLICA
    "Calibrate with a discharge",   // BAT_CAL_EMPEZAR_BOTON
    "Cancel calibration (%lu min)",   // BAT_CAL_CANCELAR_BOTON
    "Calibrating. Leave it like this until it switches itself off. It is written to %s",   // BAT_CAL_EMPEZADA
    "Calibration cancelled.",   // BAT_CAL_CANCELADA
    "Unplug the cable first: the calibration measures how the battery discharges.",   // BAT_CAL_QUITA_CABLE
    "Back to the usual curve",   // BAT_QUITAR_CURVA_BOTON
    "Back to the usual lithium battery curve.",   // BAT_CURVA_QUITADA
    "The battery setting could not be saved (E-BAT-01)",   // BAT_E_GUARDAR
    "Could not start: the microSD cannot be written to (E-BAT-02)",   // BAT_E_CAL_ARCHIVO
    "Recording is not possible while Transfer is on. Press «Stop» in Transfer and press the microphone key twice again.",   // ATAJO_CON_TRANSFERIR
    "Scroll at the edges: %s",   // DESPLAZAR_EN_LOS_BORDES
    "Battery: average, correction and filter",   // BAT_P_NOMBRE_MEDIDA
    "Battery: cable, load and text",   // BAT_P_NOMBRE_CABLE
    "Battery: curve from a discharge",   // BAT_P_NOMBRE_CURVA
    "the average without odd readings gives %lu mV (should be 3900)",   // BAT_P_MEDIA
    "4000 mV corrected give %lu (should be 4200)",   // BAT_P_CORREGIR
    "«Battery full now» does not work out the adjustment correctly (or accepts an absurd one)",   // BAT_P_LLENA
    "the first measurement is wrong (%d %%, %u mV)",   // BAT_P_PRIMERA
    "without the cable, the percentage rises with an odd reading (%d %% after %d %%)",   // BAT_P_SUBE
    "an odd reading makes the percentage jump (%d %% → %d %%)",   // BAT_P_SALTO
    "the battery goes down and the percentage does not (%d %% → %d %%)",   // BAT_P_NO_BAJA
    "average and filter fine; %d %% → %d %% going down",   // BAT_P_MEDIDA_BIEN
    "with the cable the bolt with «on cable» does not show (it shows «%s»)",   // BAT_P_CABLE
    "between the two thresholds it stops seeing the cable",   // BAT_P_CABLE_BAILA
    "after unplugging it shows a number before settling",   // BAT_P_SIN_CABLE
    "after unplugging the number does not come back",   // BAT_P_VUELVE
    "under load (Wi-Fi, recording) the percentage changes suddenly (%d %% → %d %%)",   // BAT_P_CARGA
    "the indicator text is not the chosen one («%s»)",   // BAT_P_TEXTO
    "cable, load and texts fine (%d %%)",   // BAT_P_CABLE_BIEN
    "it does not get the curve from a good discharge",   // BAT_P_CURVA_NO
    "the curve rises at point %d",   // BAT_P_CURVA_SUBE
    "the curve starts at %u mV and ends at %u mV (should be about 4040 and 3310)",   // BAT_P_CURVA_EXTREMOS
    "halfway through the discharge it shows %d %% (should be about 50 %%)",   // BAT_P_CURVA_MITAD
    "it accepts a discharge that is too short",   // BAT_P_CURVA_CORTA
    "it accepts a discharge that does not go down",   // BAT_P_CURVA_PLANA
    "it accepts a discharge with half of the minutes without a reading",   // BAT_P_CURVA_HUECOS
    "it does not read the «minute;mV» lines of the file correctly",   // BAT_P_LINEAS
    "curve of %u minutes fine: always goes down and halfway shows half",   // BAT_P_CURVA_BIEN
    "the background task is busy: try again",   // BAT_P_TAREA_OCUPADA
    "the battery was read while the TRNG held the lock",   // BAT_P_A_LA_VEZ_TRNG
    "Shortcut: two presses of the microphone key record and stop",   // ATAJO_P_NOMBRE
    "a single press (or two far apart) does something outside the Recorder",   // ATAJO_P_UNA
    "while typing over USB, the two presses do not cancel the typing (or they record)",   // ATAJO_P_USB
    "two presses do not start recording (%s)",   // ATAJO_P_NO_GRABA
    "two more presses do not stop the recording",   // ATAJO_P_NO_PARA
    "one does not record, two record and two more stop; while typing over USB, they only cancel",   // ATAJO_P_BIEN
    "Scrolling at the edges with the trackball arrow",   // BORDE_P_NOMBRE
    "at the very top, with the arrow at the top edge, it scrolls",   // BORDE_P_ARRIBA
    "it starts scrolling before 0.4 s",   // BORDE_P_ESPERA
    "it does not start slowly and then go faster (%d px and then %d px in half a second)",   // BORDE_P_ACELERA
    "it keeps scrolling after moving the arrow away",   // BORDE_P_APARTAR
    "it does not reach the end or keeps going at the end",   // BORDE_P_FINAL
    "switched off in Accessibility, it scrolls anyway",   // BORDE_P_APAGADO
    "with the pointer 25 px from the top edge of the list, it does not go up (the top strip is 30 px)",   // BORDE_P_ARRIBA_ANCHA
    "with the pointer over the top bar (%d px from the top) the list scrolls (it should not: «Back» is there)",   // BORDE_P_BARRA
    "with a list inside another, the inner one does not move (or the outer one moves too)",   // BORDE_P_DENTRO
    "waits 0.4 s, starts slowly (%d px) and speeds up (%d px); stops when moved away and at the end; inner one first",   // BORDE_P_BIEN
    "Copy from before the format change",   // ANTES_TITULO
    "There is no previous copy: this version did not need to convert your data (it has the same format as the previous version). It will be made automatically the next time a new version changes the format, and then «Prepare to go back to the previous version» and «Delete the copy from before» will appear here.",   // ANTES_NO_HAY_COPIA
    "This version converted your data to a new format and first saved a copy of how it was (from %s). It lets you go back to that version.",   // ANTES_HAY_COPIA
    "the version you used before, from V1 to V7; if you do not know, V7: v0.7.16",   // ANTES_VERSION_SIN_APUNTAR
    "Prepare to go back to the previous version",   // ANTES_VOLVER_BOTON
    "Puts the copy back; then you install the other version from Launcher",   // ANTES_VOLVER_SUB
    "Delete the copy from before",   // ANTES_BORRAR_BOTON
    "With secure deletion; you will no longer be able to go back to the previous version",   // ANTES_BORRAR_SUB
    "Go back to how your data was before the conversion? EVERYTHING you have changed since then is lost (notes, passwords, new recordings in the list…). Then you will have to install %s from Launcher.",   // ANTES_VOLVER_PREGUNTA
    "\xEF\x81\xB9" "  Yes, prepare",   // ANTES_VOLVER_SI
    "Done: your data is as it was before the conversion. Now switch the T-Deck off and install %s from Launcher. If you log in again with this version, it will convert them again (and make another copy).",   // ANTES_VUELTA_LISTA
    "\xEF\x80\x8C" "  OK (it locks)",   // ANTES_ACEPTAR_BLOQUEAR
    "Ready to go back to the previous version.",   // ANTES_LISTA_BLOQUEO
    "Delete the copy from before the format change? It is overwritten and deleted: you will no longer be able to go back to the previous version. It cannot be undone.",   // ANTES_BORRAR_PREGUNTA
    "Copy from before deleted.",   // ANTES_BORRADA
    "The copy from before could not be fully deleted: try again. (E-BOV-14)",   // ANTES_E_BORRAR
    "E-BOV-15 copy from before: it could not be put back",   // ANTES_E_VOLVER
    "Changing the master password or the recovery code deletes the copy from before the format change (it holds the current ones): you will no longer be able to go back to the previous version. Continue?",   // ANTES_AVISO_CAMBIO
    "Wait for the Recorder to finish (recording or playing).",   // ANTES_GRABADORA_OCUPADA
    "Stop Transfer first.",   // ANTES_TRANSFERIR_ENCENDIDO
    "\xEF\x81\x94" "  Yes, continue",   // ANTES_SEGUIR
    "The copy from before the format change could not be made: your data stays in the old format and it will try again when you log in. (E-BOV-16)",   // ANTES_E_COPIAR_AVISO
    "The backup is already downloading: wait for it to finish.",   // COPIA_YA_SE_ESTA_DESCARGANDO
    "That download link is no longer valid: ask for the backup again.",   // COPIA_ENLACE_YA_NO_VALE
    "E-WEB-33 backup: the vault folder could not be read",   // COPIA_E_LEER
    "Downloading the backup: %s of %s.\nNothing is saved in the meantime. «Stop» cuts it off.",   // COPIA_DESCARGANDO
    "Let the browser download the backup (%s)?\nNumber: %04u\nIt is encrypted, but whoever has it can try passwords without limit on a computer.",   // COPIA_DEJAR_DESCARGAR
    "full",   // COPIA_TIPO_COMPLETA
    "without recordings",   // COPIA_TIPO_SIN_GRABACIONES
    "Yes, let it download",   // COPIA_SI_DEJAR
    "Backup sent in full.",   // COPIA_ENVIADA
    "The backup download was cut off: the one on the computer is incomplete. (E-WEB-34)",   // COPIA_CORTADA
    "Download backup (for real, through the web)",   // COPIA_P_NOMBRE
    "A made-up download link is accepted: %s",   // COPIA_P_ENLACE_INVENTADO
    "The backup can be requested without the session: %s",   // COPIA_P_SIN_SESION
    "After «Yes» the download link doesn't arrive: %s",   // COPIA_P_SIN_ENLACE
    "The backup doesn't download: %s",   // COPIA_P_NO_LLEGA
    "What was downloaded isn't a complete .tar (%u bytes)",   // COPIA_P_NO_ES_UN_TAR
    "The MANIFIESTO is missing or doesn't match what arrived in the .tar (%s)",   // COPIA_P_MANIFIESTO_MAL
    "The download link works more than once (or the download is still «in progress»): %s",   // COPIA_P_ENLACE_DOS_VECES
    "The «without recordings» backup has recordings",   // COPIA_P_LLEVA_GRABACIONES
    "Backup fine: the T-Deck asks, the link works once and the .tar arrives complete (%u bytes, %u files and the MANIFIESTO)",   // COPIA_P_BIEN
    "Copy before the format change (fake vault in an old format)",   // ANTES_P_NOMBRE
    "There is no memory for the test",   // ANTES_P_SIN_MEMORIA
    "It doesn't see that the fake vault is in an old format",   // ANTES_P_NO_VE_EL_FORMATO_VIEJO
    "It doesn't make the copy (or its formato.txt doesn't say which version it is)",   // ANTES_P_NO_COPIA
    "The copy isn't the same as the files from before",   // ANTES_P_COPIA_DISTINTA
    "«Go back to the previous version» doesn't leave everything as it was",   // ANTES_P_NO_RESTAURA
    "The copy isn't destroyed or isn't fully deleted",   // ANTES_P_NO_BORRA
    "It is copied exactly, goes back to how it was and is deleted (also by destroying the key header)",   // ANTES_P_BIEN
    "If there is a copy from before the format change, it is deleted when you save the new password (it holds the old one): you will no longer be able to go back to the previous version.",   // ANTES_AVISO_RECUPERAR
    "connected, asking for an address (signal %d dBm)",   // AP_ESPERANDO_DIRECCION
    "E-WEB-35 Wi-Fi: a device has connected, but its request for an address does not reach the T-Deck",   // AP_NO_PIDE_DIRECCION
    "E-WEB-36 Wi-Fi: a device has connected and asked for an address, but does not accept the one from the T-Deck",   // AP_NO_LLEGA_LA_DIRECCION
    "The T-Deck gives an address to whoever connects (DHCP)",   // AP_P_NOMBRE
    "the T-Deck does not answer a fake address request (%d)",   // AP_P_NO_CONTESTA
    "it answers in %u ms, by broadcast and also directly to the device",   // AP_P_BIEN
    "Direct DHCP reply (headers and checksums)",   // WEB_P_DHCP_NOMBRE
    "the direct DHCP reply is built wrong (step %d)",   // WEB_P_DHCP_MAL
    "it goes to the device that asked, with correct checksums; anything that is not a DHCP reply is not sent",   // WEB_P_DHCP_BIEN
    "",
};

const char *texto_idioma(IdTexto id, Idioma idioma)
{
    unsigned i = (unsigned)id < (unsigned)TX_N ? (unsigned)id : (unsigned)TX_N;
    return idioma == IDIOMA_EN ? TEXTOS_EN[i] : TEXTOS_ES[i];
}

const char *texto_de(IdTexto id)
{
    return texto_idioma(id, idioma_actual());
}
