// textos.h — GENERADO por traducciones/generar_textos.py desde traducciones/textos.txt (lo ejecuta compilar.sh):
// no lo edites. Para cambiar o añadir un texto: traducciones/textos.txt, siempre en los dos idiomas.
#pragma once
#include <stdint.h>

enum Idioma : uint8_t { IDIOMA_ES = 0, IDIOMA_EN = 1 };
#define IDIOMA_N 2

enum IdTexto : uint16_t {
    TX_MES_ENERO,   // enero
    TX_MES_FEBRERO,   // febrero
    TX_MES_MARZO,   // marzo
    TX_MES_ABRIL,   // abril
    TX_MES_MAYO,   // mayo
    TX_MES_JUNIO,   // junio
    TX_MES_JULIO,   // julio
    TX_MES_AGOSTO,   // agosto
    TX_MES_SEPTIEMBRE,   // septiembre
    TX_MES_OCTUBRE,   // octubre
    TX_MES_NOVIEMBRE,   // noviembre
    TX_MES_DICIEMBRE,   // diciembre
    TX_MES_CORTO_ENE,   // ene
    TX_MES_CORTO_FEB,   // feb
    TX_MES_CORTO_MAR,   // mar
    TX_MES_CORTO_ABR,   // abr
    TX_MES_CORTO_MAY,   // may
    TX_MES_CORTO_JUN,   // jun
    TX_MES_CORTO_JUL,   // jul
    TX_MES_CORTO_AGO,   // ago
    TX_MES_CORTO_SEP,   // sep
    TX_MES_CORTO_OCT,   // oct
    TX_MES_CORTO_NOV,   // nov
    TX_MES_CORTO_DIC,   // dic
    TX_DIA_DOMINGO,   // domingo
    TX_DIA_LUNES,   // lunes
    TX_DIA_MARTES,   // martes
    TX_DIA_MIERCOLES,   // miércoles
    TX_DIA_JUEVES,   // jueves
    TX_DIA_VIERNES,   // viernes
    TX_DIA_SABADO,   // sábado
    TX_DIA_LETRA_LUNES,   // L
    TX_DIA_LETRA_MARTES,   // M
    TX_DIA_LETRA_MIERCOLES,   // X
    TX_DIA_LETRA_JUEVES,   // J
    TX_DIA_LETRA_VIERNES,   // V
    TX_DIA_LETRA_SABADO,   // S
    TX_DIA_LETRA_DOMINGO,   // D
    TX_REGISTRO_ABRIR_EL_ARCHIVO,   // E-REG-01 registro: abrir el archivo
    TX_REGISTRO_ESCRIBIR_EL_ARCHIVO,   // E-REG-02 registro: escribir el archivo
    TX_REGISTRO_CREAR_LA_CARPETA,   // E-REG-03 registro: crear la carpeta
    TX_REGISTRO_LEER_LA_CARPETA,   // E-REG-04 registro: leer la carpeta
    TX_RAM_INTERNA_LIBRE,   // RAM interna libre 
    TX_B_BLOQUE_MAYOR,   //  B (bloque mayor 
    TX_PARA_DMA,   // ; para DMA 
    TX_PSRAM_LIBRE,   // ) · PSRAM libre 
    TX_ERRORES_ANTERIORES_YA_NO_SE,   // %s(%lu errores anteriores ya no se recuerdan: solo se guardan los 1...
    TX_ERROR,   // %serror %lu: %s 
    TX_OK,   // [OK]
    TX_INTRO,   // [Intro]
    TX_BORRAR,   // [borrar]
    TX_TECLADO,   // [teclado]
    TX_SIMBOLO,   // [símbolo]
    TX_BOVEDA_FIRMWARE_PARA_LILYGO_T,   // Bóveda — firmware para LilyGO T-Deck Plus · %s 
    TX_REGISTRO,   // registro
    TX_FIRMWARE_V_HUELLA,   // Firmware v%s (Fase %d) · huella %02x%02x%02x%02x 
    TX_ENCENDIDO_HACE_H_MIN_S,   // Encendido hace %lu h %02lu min %02lu s
    TX_HORA_LOCAL,   //  · hora local %s
    TX_HORA_AUN_DESCONOCIDA_SIN_GPS,   //  · hora: aún desconocida (sin GPS)
    TX_ESTE_ARRANQUE,   //  Este arranque: %s 
    TX_MEMORIA,   // Memoria: %s 
    TX_RAM_INTERNA_LO_MINIMO_QUE_HA,   // RAM interna: lo mínimo que ha quedado libre desde el arranque: %s B%s 
    TX_SIN_CONTAR_LA_PRUEBA_SIN_RAM,   //  (sin contar la prueba «Sin RAM interna…», que la llena a propósito)
    TX_LVGL_PANTALLAS_B_EN_PSRAM,   // LVGL (pantallas): %s B en PSRAM (%lu bloques; máximo %s B) · %s B e...
    TX_ERRORES_TECNICOS_APUNTADOS_DESDE,   // Errores técnicos apuntados desde el arranque: %lu · reservas de mem...
    TX_REINICIO_POR_UN_FALLO,   // reinicio por un fallo
    TX_EL_ARRANQUE_ANTERIOR_ACABO_EN_UN,   //  EL ARRANQUE ANTERIOR ACABÓ EN UN FALLO: %s 
    TX_PRUEBA_DE_DIAGNOSTICO_EN_MARCHA,   // Prueba de Diagnóstico en marcha: %s 
    TX_NINGUNA,   // ninguna
    TX_MEMORIA_LIBRE_COMO_MUCHO_1_S,   // Memoria libre como mucho 1 s antes del fallo: RAM interna %s B (blo...
    TX_PARA_QUIEN_REVISE_EL_FALLO,   // Para quien revise el fallo: pruebas/decodificar_fallo.sh %02x%02x%0...
    TX_FALLO_GRAVE_SIN_REINICIO,   // fallo grave (sin reinicio)
    TX_QUE_PASO,   //  QUÉ PASÓ: %s 
    TX_NO_SE_APUNTO_NINGUN_ERROR,   //   (no se apuntó ningún error técnico) 
    TX_EL_AES_O_EL_SHA_POR_HARDWARE_NO,   // el AES o el SHA por hardware no pudo trabajar (p. ej. sin RAM inter...
    TX_GCM_AUTH_FAILED_LA_ETIQUETA_NO,   // GCM_AUTH_FAILED: la etiqueta no cuadra (otra clave o datos alterados)
    TX_MD_ALLOC_FAILED_SIN_RAM_INTERNA,   // MD_ALLOC_FAILED: sin RAM interna
    TX_CIPHER_ALLOC_FAILED_SIN_RAM,   // CIPHER_ALLOC_FAILED: sin RAM interna
    TX_ENOENT_NO_EXISTE,   // ENOENT: no existe
    TX_EIO_ERROR_DE_LECTURA_O_ESCRITURA,   // EIO: error de lectura o escritura de la tarjeta
    TX_ENOMEM_SIN_MEMORIA,   // ENOMEM: sin memoria
    TX_EACCES_ACCESO_DENEGADO,   // EACCES: acceso denegado
    TX_EBUSY_OCUPADO,   // EBUSY: ocupado
    TX_EEXIST_YA_EXISTE,   // EEXIST: ya existe
    TX_ENOTDIR_NO_ES_UNA_CARPETA,   // ENOTDIR: no es una carpeta
    TX_EISDIR_ES_UNA_CARPETA,   // EISDIR: es una carpeta
    TX_EINVAL_DATO_NO_VALIDO,   // EINVAL: dato no válido
    TX_ENFILE_DEMASIADOS_ARCHIVOS,   // ENFILE: demasiados archivos abiertos
    TX_EMFILE_DEMASIADOS_ARCHIVOS,   // EMFILE: demasiados archivos abiertos
    TX_ENOSPC_TARJETA_LLENA,   // ENOSPC: tarjeta llena
    TX_EROFS_TARJETA_DE_SOLO_LECTURA,   // EROFS: tarjeta de solo lectura
    TX_ENAMETOOLONG_NOMBRE_DEMASIADO,   // ENAMETOOLONG: nombre demasiado largo
    TX_ENOTEMPTY_LA_CARPETA_NO_ESTA,   // ENOTEMPTY: la carpeta no está vacía
    TX_RAM_INTERNA_PARA_DMA,   // RAM interna para DMA
    TX_RAM_INTERNA,   // RAM interna
    TX_MEMORIA_NORMAL_MALLOC,   // memoria normal (malloc)
    TX_MEMORIA_2,   // memoria
    TX_CODIGO_DE_MBEDTLS,   // código de mbedTLS
    TX_CODIGO_DE_MBEDTLS_2,   // %s: %ld (código de mbedTLS)
    TX_OTRO,   // otro
    TX_NO_HUBO_BYTES_DE_CAPS_0X,   // %s: no hubo %ld bytes de %s (caps 0x%08lX)
    TX_CODIGO,   // %s (código %ld)
    TX_RESERVA_DE_MEMORIA,   // E-MEM-01 reserva de memoria
    TX_SHA256_MBEDTLS_MD,   // E-CIF-01 sha256 (mbedtls_md)
    TX_HMAC_SHA256_MBEDTLS_MD_HMAC,   // E-CIF-02 hmac_sha256 (mbedtls_md_hmac)
    TX_HMAC_ALG_MBEDTLS_MD_HMAC,   // E-CIF-03 hmac_alg (mbedtls_md_hmac)
    TX_PBKDF2_MBEDTLS_MD_SETUP,   // E-CIF-04 pbkdf2: mbedtls_md_setup
    TX_PBKDF2_MBEDTLS_PKCS5_PBKDF2_HMAC,   // E-CIF-05 pbkdf2: mbedtls_pkcs5_pbkdf2_hmac
    TX_HKDF_MBEDTLS_MD_SETUP,   // E-CIF-06 hkdf: mbedtls_md_setup
    TX_HKDF_HMAC_STARTS,   // E-CIF-07 hkdf: hmac_starts
    TX_HKDF_HMAC_UPDATE,   // E-CIF-08 hkdf: hmac_update
    TX_HKDF_HMAC_FINISH,   // E-CIF-09 hkdf: hmac_finish
    TX_HKDF_MBEDTLS_HKDF,   // E-CIF-10 hkdf: mbedtls_hkdf
    TX_GCM_CIFRAR_MBEDTLS_GCM_SETKEY,   // E-CIF-11 gcm_cifrar: mbedtls_gcm_setkey
    TX_GCM_CIFRAR_MBEDTLS_GCM_CRYPT_AND,   // E-CIF-12 gcm_cifrar: mbedtls_gcm_crypt_and_tag
    TX_GCM_DESCIFRAR_MBEDTLS_GCM_SETKEY,   // E-CIF-13 gcm_descifrar: mbedtls_gcm_setkey
    TX_GCM_DESCIFRAR_MBEDTLS_GCM_AUTH,   // E-CIF-14 gcm_descifrar: mbedtls_gcm_auth_decrypt
    TX_X25519_MBEDTLS_ECP_GROUP_LOAD,   // E-CIF-15 x25519: mbedtls_ecp_group_load
    TX_X25519_MBEDTLS_MPI,   // E-CIF-16 x25519: mbedtls_mpi (leer o escribir)
    TX_X25519_MBEDTLS_ECP_MUL,   // E-CIF-17 x25519: mbedtls_ecp_mul
    TX_X25519_SECRETO_CERO,   // E-CIF-18 x25519: el secreto sale todo ceros (clave pública no válida)
    TX_TRNG_LLENAR_SIN_INICIAR,   // E-TRNG-01 trng_llenar: sin iniciar
    TX_TRNG_LLENAR_CON_EL_WI_FI,   // E-TRNG-02 trng_llenar: con el Wi-Fi encendido no se usa
    TX_TRNG_LLENAR_CTR_DRBG,   // E-TRNG-03 trng_llenar: CTR_DRBG
    TX_TRNG_LLENAR_SALIDA_ATASCADA_SE,   // E-TRNG-04 trng_llenar: salida atascada (se descarta)
    TX_CRIPTO_DRBG_ARMAR_EL_WI_FI_YA,   // E-TRNG-05 cripto_drbg_armar: el Wi-Fi ya estaba encendido
    TX_CRIPTO_DRBG_ARMAR_SEMILLA,   // E-TRNG-06 cripto_drbg_armar: semilla
    TX_SD_ABRIR_PARA_LEER,   // E-SD-01 sd: abrir para leer
    TX_SD_LEER,   // E-SD-02 sd: leer
    TX_SD_ABRIR_PARA_ESCRIBIR,   // E-SD-03 sd: abrir para escribir
    TX_SD_ESCRIBIR,   // E-SD-04 sd: escribir
    TX_SD_VACIAR_AL_ESCRIBIR_FFLUSH,   // E-SD-05 sd: vaciar al escribir (fflush)
    TX_SD_SINCRONIZAR_FSYNC,   // E-SD-06 sd: sincronizar (fsync)
    TX_SD_CERRAR,   // E-SD-07 sd: cerrar
    TX_SD_CREAR_CARPETA_YA_HAY_UN,   // E-SD-08 sd: crear carpeta: ya hay un archivo con ese nombre
    TX_SD_CREAR_CARPETA,   // E-SD-09 sd: crear carpeta
    TX_SD_EL_TMP_RELEIDO_NO_ES_IGUAL_A,   // E-SD-10 sd: el .tmp releído no es igual a lo escrito
    TX_SD_NO_SE_PUDO_RELEER_EL_TMP,   // E-SD-11 sd: no se pudo releer el .tmp recién escrito
    TX_SD_EL_TMP_RELEIDO_NO_PASA_LA,   // E-SD-12 sd: el .tmp releído no pasa la comprobación (no descifra)
    TX_SD_GUARDAR_A_LA_2_VEZ_BIEN_EL,   // E-SD-13 sd: guardar: a la 2.ª vez, bien (el fallo de antes fue punt...
    TX_SD_PASAR_LA_VERSION_ANTERIOR_A,   // E-SD-14 sd: pasar la versión anterior a backup/ (rename)
    TX_SD_QUITAR_LA_VERSION_ANTERIOR,   // E-SD-15 sd: quitar la versión anterior
    TX_SD_RENOMBRAR_EL_TMP_ULTIMO_PASO,   // E-SD-16 sd: renombrar el .tmp (último paso)
    TX_SD_NO_PASA_LA_COMPROBACION_1_EL,   // E-SD-17 sd: no pasa la comprobación (1 = el archivo, 2 = su .tmp, 3...
    TX_SD_ABRIR_PARA_BORRAR,   // E-SD-18 sd: abrir para borrar
    TX_SD_ESCRIBIR_CEROS,   // E-SD-19 sd: escribir ceros
    TX_SD_ABRIR_POR_TROZOS,   // E-SD-20 sd: abrir por trozos
    TX_SD_ESCRIBIR_POR_TROZOS,   // E-SD-21 sd: escribir por trozos
    TX_SD_ESCRIBIR_POR_TROZOS_AL_ABRIR,   // E-SD-22 sd: escribir por trozos: al abrir otra vez falta lo de antes
    TX_SD_ESCRIBIR_POR_TROZOS_2_VEZ,   // E-SD-23 sd: escribir por trozos (2.ª vez)
    TX_SD_ESCRIBIR_POR_TROZOS_A_LA_2,   // E-SD-24 sd: escribir por trozos: a la 2.ª vez, bien (el fallo de an...
    TX_SD_SINCRONIZAR_POR_TROZOS,   // E-SD-25 sd: sincronizar por trozos
    TX_SD_SINCRONIZAR_POR_TROZOS_2_VEZ,   // E-SD-26 sd: sincronizar por trozos (2.ª vez)
    TX_SD_SINCRONIZAR_POR_TROZOS_A_LA_2,   // E-SD-27 sd: sincronizar por trozos: a la 2.ª vez, bien (el fallo de...
    TX_SD_IR_A_UNA_POSICION,   // E-SD-28 sd: ir a una posición
    TX_SD_IR_A_UNA_POSICION_PARA_LEER,   // E-SD-29 sd: ir a una posición para leer
    TX_SD_LEER_POR_TROZOS,   // E-SD-30 sd: leer por trozos
    TX_SD_RECORTAR,   // E-SD-31 sd: recortar
    TX_SD_CERRAR_POR_TROZOS,   // E-SD-32 sd: cerrar por trozos
    TX_SD_MOVER_UN_ARCHIVO,   // E-SD-33 sd: mover un archivo
    TX_EL_PROGRAMA_FALLO_Y_SE_VOLVIO_A,   // El programa falló (y se volvió a arrancar)
    TX_LO_REINICIO_UN_ORDENADOR_POR_USB,   // Lo reinició un ordenador por USB (por el USB de fábrica del chip)
    TX_ENCENDIDO_NORMAL,   // Encendido normal
    TX_ARRANQUE_DESDE_LAUNCHER_NORMAL,   // Arranque desde Launcher (normal)
    TX_EL_PROGRAMA_FALLO_Y_SE_REINICIO,   // El programa falló y se reinició
    TX_BLOQUEO_EL_VIGILANTE_DE,   // Bloqueo: el vigilante de interrupciones reinició
    TX_BLOQUEO_UNA_TAREA_DEJO_DE,   // Bloqueo: una tarea dejó de responder
    TX_BLOQUEO_UN_VIGILANTE_REINICIO_EL,   // Bloqueo: un vigilante reinició el chip
    TX_CAIDA_DE_TENSION_BATERIA_BAJA,   // Caída de tensión (¿batería baja?)
    TX_REINICIO_POR_EL_PIN_DE_RESET,   // Reinicio por el pin de reset
    TX_SALIDA_DEL_MODO_DE_BAJO_CONSUMO,   // Salida del modo de bajo consumo
    TX_REINICIO_POR_SDIO,   // Reinicio por SDIO
    TX_MOTIVO_DESCONOCIDO,   // Motivo desconocido
    TX_PUNTO_DE_DEPURACION,   // punto de depuración
    TX_BLOQUEO_CON_INTERRUPCIONES,   // bloqueo con interrupciones paradas
    TX_UNA_TAREA_DEJO_DE_RESPONDER,   // una tarea dejó de responder
    TX_ERROR_INTERNO_ABORT,   // error interno (abort)
    TX_ACCESO_A_MEMORIA_NO_VALIDO,   // acceso a memoria no válido
    TX_DESCONOCIDO,   // desconocido
    TX_NO_SE_PUDO_BUSCAR_REDES,   // No se pudo buscar redes. (E-RED-05)
    TX_NINGUNA_RED_GUARDADA_ESTA_CERCA,   // Ninguna red guardada está cerca.
    TX_NO_HAY_REDES_GUARDADAS,   // No hay redes guardadas (Configuración → Wi-Fi).
    TX_LA_RED_NO_ACEPTA_LA_CONEXION,   // La red no acepta la conexión (¿contraseña equivocada?). (E-RED-06)
    TX_LA_RED_NO_RESPONDE_CONTRASENA,   // La red no responde (¿contraseña equivocada o señal débil?). (E-RED-07)
    TX_COORDENADAS_IMPOSIBLES_PARA_EL,   // Coordenadas imposibles para el tiempo. (E-RED-08)
    TX_TIEMPO_RESPUESTA_PSRAM,   // E-RED-01 tiempo: respuesta (PSRAM)
    TX_SIN_MEMORIA_PARA_LA_RESPUESTA,   // Sin memoria para la respuesta del tiempo. (E-RED-09)
    TX_TIEMPO_CONECTAR_POR_HTTPS_CON,   // E-RED-02 tiempo: conectar por HTTPS con Open-Meteo
    TX_NO_SE_PUDO_ABRIR_LA_CONEXION,   // No se pudo abrir la conexión segura con Open-Meteo. (E-RED-10)
    TX_OPEN_METEO_RESPONDIO_ALGO_QUE_NO,   // Open-Meteo respondió algo que no se entiende. (E-RED-11)
    TX_OPEN_METEO_NO_DIO_EL_TIEMPO,   // Open-Meteo no dio el tiempo (error del servidor). (E-RED-12)
    TX_LA_RESPUESTA_DEL_TIEMPO_LLEGO,   // La respuesta del tiempo llegó cortada. (E-RED-13)
    TX_NO_SE_PUDO_ENCENDER_EL_WI_FI,   // No se pudo encender el Wi-Fi. (E-RED-14)
    TX_CANCELADO,   // Cancelado.
    TX_WI_FI_PETICION_Y_RESULTADO_PSRAM,   // E-RED-03 Wi-Fi: peticion y resultado (PSRAM)
    TX_WI_FI_PILA_DE_SU_TAREA_RAM,   // E-RED-04 Wi-Fi: pila de su tarea (RAM interna)
    TX_NO_HAY_RAM_INTERNA_PARA_LA_TAREA,   // no hay RAM interna para la tarea del audio
    TX_NO_HAY_PSRAM_PARA_EL_AUDIO,   // no hay PSRAM para el audio
    TX_NO_HAY_PSRAM_PARA_EL_MICROFONO,   // no hay PSRAM para el micrófono
    TX_EL_MICROFONO_ES7210_NO_ACEPTA_LA,   // el micrófono (ES7210) no acepta la configuración
    TX_NO_SE_PUDO_PREPARAR_EL_I2S_DEL,   // no se pudo preparar el I2S del micrófono (E-AUD-01)
    TX_NO_SE_PUDIERON_PONER_LOS_PINES,   // no se pudieron poner los pines del micrófono (E-AUD-02)
    TX_EL_AUDIO_YA_ESTA_EN_MARCHA,   // el audio ya está en marcha
    TX_EL_MICROFONO_ES7210_NO_RESPONDE,   // el micrófono (ES7210) no responde (E-AUD-03)
    TX_NO_SE_PUDO_PREPARAR_EL_ALTAVOZ,   // no se pudo preparar el altavoz (E-AUD-04)
    TX_NO_SE_PUDIERON_PONER_LOS_PINES_2,   // no se pudieron poner los pines del altavoz (E-AUD-05)
    TX_SYM,   // Sym
    TX_ALT,   // Alt
    TX_MICROFONO,   // Micrófono
    TX_MAYUS_IZQ,   // Mayús izq.
    TX_MAYUS_DER,   // Mayús der.
    TX_INTRO_2,   // Intro
    TX_RETROCESO,   // Retroceso
    TX_ESPACIO,   // Espacio
    TX_GRABACION,   // Grabación %s %u:%02u
    TX_GRABACION_2,   // Grabación %u
    TX_BAJA,   // Baja
    TX_MEDIA,   // Media
    TX_ALTA,   // Alta
    TX_LOS_4,   // los 4
    TX_SIN_TITULO,   // (sin título)
    TX_RUMBO_N,   // N
    TX_RUMBO_NE,   // NE
    TX_RUMBO_E,   // E
    TX_RUMBO_SE,   // SE
    TX_RUMBO_S,   // S
    TX_RUMBO_SO,   // SO
    TX_RUMBO_O,   // O
    TX_RUMBO_NO,   // NO
    TX_FALTA_UN_NUMERO,   // falta un número
    TX_LA_TANGENTE_DE_90_NO_EXISTE,   // la tangente de 90° no existe
    TX_RAIZ_DE_UN_NUMERO_NEGATIVO,   // raíz de un número negativo
    TX_EL_ARCOSENO_Y_EL_ARCOCOSENO_VAN,   // el arcoseno y el arcocoseno van de -1 a 1
    TX_EL_LOGARITMO_SOLO_EXISTE_PARA,   // el logaritmo solo existe para números mayores que 0
    TX_FUNCION_DESCONOCIDA,   // función desconocida
    TX_DEMASIADOS_PARENTESIS,   // demasiados paréntesis
    TX_FALTA_CERRAR_UN_PARENTESIS,   // falta cerrar un paréntesis
    TX_NOMBRE_DESCONOCIDO,   // nombre desconocido
    TX_TRAS_UNA_FUNCION_VA_UN,   // tras una función va un paréntesis: sin(30)
    TX_LA_EXPRESION_ESTA_INCOMPLETA,   // la expresión está incompleta
    TX_HAY_UN_SIGNO_QUE_NO_SE_ENTIENDE,   // hay un signo que no se entiende
    TX_EL_FACTORIAL_ES_PARA_ENTEROS_DE,   // el factorial es para enteros de 0 a 170
    TX_DIVISION_POR_CERO,   // división por cero
    TX_POTENCIA_DE_UN_NEGATIVO_CON,   // potencia de un negativo con exponente no entero
    TX_ESCRIBE_UNA_OPERACION,   // escribe una operación
    TX_SOBRA_UN_PARENTESIS,   // sobra un paréntesis
    TX_FALTA_UN_SIGNO_ENTRE_DOS_NUMEROS,   // falta un signo entre dos números o partes
    TX_EL_RESULTADO_ES_DEMASIADO_GRANDE,   // el resultado es demasiado grande
    TX_ANO_NUEVO,   // Año Nuevo
    TX_EPIFANIA_DEL_SENOR,   // Epifanía del Señor
    TX_FIESTA_DEL_TRABAJO,   // Fiesta del Trabajo
    TX_ASUNCION_DE_LA_VIRGEN,   // Asunción de la Virgen
    TX_FIESTA_NACIONAL_DE_ESPANA,   // Fiesta Nacional de España
    TX_TODOS_LOS_SANTOS,   // Todos los Santos
    TX_DIA_DE_LA_CONSTITUCION,   // Día de la Constitución
    TX_INMACULADA_CONCEPCION,   // Inmaculada Concepción
    TX_NAVIDAD,   // Navidad
    TX_VIERNES_SANTO,   // Viernes Santo
    TX_DEBIL,   // débil
    TX_ACEPTABLE,   // aceptable
    TX_FUERTE,   // fuerte
    TX_MUY_FUERTE,   // muy fuerte
    TX_ESCRIBE_EN_LOS_MIOS_LOS_SIMBOLOS,   // Escribe en «Los míos» los símbolos que quieres (p. ej. -_.!). Letra...
    TX_DESPEJADO,   // Despejado
    TX_CASI_DESPEJADO,   // Casi despejado
    TX_ALGUNAS_NUBES,   // Algunas nubes
    TX_NUBLADO,   // Nublado
    TX_NIEBLA,   // Niebla
    TX_LLOVIZNA,   // Llovizna
    TX_LLUVIA,   // Lluvia
    TX_NIEVE,   // Nieve
    TX_CHUBASCOS,   // Chubascos
    TX_CHUBASCOS_DE_NIEVE,   // Chubascos de nieve
    TX_TORMENTA,   // Tormenta
    TX_TIEMPO_VARIABLE,   // Tiempo variable
    TX_BIEN,   // bien
    TX_RESPUESTA_CORTADA,   // respuesta cortada
    TX_RESPUESTA_CORTADA_NTP,   // respuesta cortada (E-RED-18)
    TX_NO_ES_UNA_RESPUESTA_DE_SERVIDOR,   // no es una respuesta de servidor (E-RED-19)
    TX_NO_RESPONDE_A_NUESTRA_PREGUNTA,   // no responde a nuestra pregunta (descartada) (E-RED-20)
    TX_EL_SERVIDOR_PIDE_QUE_NO_LE,   // el servidor pide que no le pregunten (E-RED-21)
    TX_EL_SERVIDOR_NO_SABE_LA_HORA,   // el servidor no sabe la hora (E-RED-22)
    TX_DA_UNA_FECHA_IMPOSIBLE,   // da una fecha imposible (E-RED-23)
    TX_NO_CONTESTA,   // no contesta (E-RED-24)
    TX_NO_SE_ENCUENTRA_EL_SERVIDOR_DNS,   // no se encuentra el servidor (DNS) (E-RED-25)
    TX_FALTA_EL_NOMBRE_DE_LA_RED,   // Falta el nombre de la red.
    TX_EL_NOMBRE_DE_LA_RED_ES_DEMASIADO,   // El nombre de la red es demasiado largo (32 letras sin tilde como mu...
    TX_LA_CONTRASENA_DEL_WI_FI_TIENE_AL,   // La contraseña del Wi-Fi tiene al menos 8 caracteres (o déjala vacía...
    TX_LA_CONTRASENA_DEL_WI_FI_TIENE,   // La contraseña del Wi-Fi tiene como mucho 63 caracteres.
    TX_LA_CONTRASENA_DEL_WI_FI_NO_PUEDE,   // La contraseña del Wi-Fi no puede llevar ñ ni tildes.
    TX_EXCELENTE,   // excelente
    TX_BUENA,   // buena
    TX_REGULAR,   // regular
    TX_EL_GPS,   // el GPS
    TX_A_MANO,   // a mano
    TX_NADIE_TODAVIA,   // nadie todavía
    TX_PENINSULA_BALEARES_CEUTA_Y,   // Península, Baleares, Ceuta y Melilla
    TX_CANARIAS_Y_PORTUGAL_REINO_UNIDO,   // Canarias (y Portugal, Reino Unido)
    TX_EUROPA_DEL_ESTE_GRECIA_FINLANDIA,   // Europa del este (Grecia, Finlandia)
    TX_UTC_SIN_CAMBIO_DE_HORA,   // UTC (sin cambio de hora)
    TX_MEXICO_CENTRO,   // México (centro)
    TX_COLOMBIA_PERU_Y_ECUADOR,   // Colombia, Perú y Ecuador
    TX_VENEZUELA_Y_BOLIVIA,   // Venezuela y Bolivia
    TX_ARGENTINA_Y_URUGUAY,   // Argentina y Uruguay
    TX_NUEVA_YORK_EE_UU_ESTE,   // Nueva York (EE. UU., este)
    TX_LOS_ANGELES_EE_UU_OESTE,   // Los Ángeles (EE. UU., oeste)
    TX_TRANSFERIR_CREAR_EL_CERTIFICADO,   // E-WEB-01 Transferir: crear el certificado
    TX_TRANSFERIR_LEER_EL_CERTIFICADO,   // E-WEB-02 Transferir: leer el certificado
    TX_ERROR_TRANSFERIR_SE_ESTA,   // {"error":"Transferir se está apagando."}
    TX_ERROR_ES_DEMASIADO_GRANDE,   // {"error":"Es demasiado grande."}
    TX_ERROR_EL_T_DECK_ESTA_OCUPADO,   // {"error":"El T-Deck está ocupado: vuelve a intentarlo."}
    TX_TRANSFERIR_CUERPO_DE_LA_PETICION,   // E-WEB-03 Transferir: cuerpo de la petición
    TX_ERROR_NO_HAY_MEMORIA_EN_EL_T,   // {"error":"No hay memoria en el T-Deck. (E-WEB-08)"}
    TX_ERROR_EL_T_DECK_NO_CONTESTA,   // {"error":"El T-Deck no contesta. (E-WEB-09)"}
    TX_ERROR_DIRECCION_DEMASIADO_LARGA,   // {"error":"Dirección demasiado larga."}
    TX_ERROR_NO_EXISTE,   // {"error":"No existe."}
    TX_NO_SE_PUDO_PREPARAR_EL_GENERADOR,   // No se pudo preparar el generador aleatorio. (E-TRNG-13)
    TX_NO_SE_PUDO_CREAR_LA_RED_WI_FI,   // No se pudo crear la red Wi-Fi. (E-WEB-10)
    TX_NO_SE_PUDO_ENCENDER_EL_SERVIDOR,   // No se pudo encender el servidor HTTPS. (E-WEB-11)
    TX_NO_SE_PUDO_ENCENDER_EL_SERVIDOR_2,   // No se pudo encender el servidor web. (E-WEB-12)
    TX_TRANSFERIR_CONFIGURACION_PSRAM,   // E-WEB-04 Transferir: configuración (PSRAM)
    TX_TRANSFERIR_PILA_DE_SU_TAREA_RAM,   // E-WEB-05 Transferir: pila de su tarea (RAM interna)
    TX_ESA_NOTA_YA_NO_EXISTE,   // Esa nota ya no existe.
    TX_LOS_DATOS_LLEGARON_MAL_VUELVE_A,   // Los datos llegaron mal: vuelve a intentarlo. (E-WEB-13)
    TX_NO_HAY_MEMORIA_PARA_GUARDAR,   // No hay memoria para guardar. (E-BD-01)
    TX_LA_NOTA_ESTA_VACIA_ESCRIBE_ALGO,   // La nota está vacía: escribe algo (o bórrala).
    TX_EL_TITULO_ES_DEMASIADO_LARGO_80,   // El título es demasiado largo (80 letras como mucho).
    TX_EL_TEXTO_ES_DEMASIADO_LARGO_4000,   // El texto es demasiado largo (4000 letras como mucho).
    TX_NO_CABEN_MAS_NOTAS,   // No caben más notas.
    TX_ESA_CONTRASENA_YA_NO_EXISTE,   // Esa contraseña ya no existe.
    TX_ESCRIBE_LA_WEB_O_UN_NOMBRE_P_EJ,   // Escribe la web (o un nombre, p. ej. «Banco»).
    TX_ESCRIBE_EL_USUARIO_O_LA,   // Escribe el usuario o la contraseña.
    TX_LA_WEB_ES_DEMASIADO_LARGA_200,   // La web es demasiado larga (200 letras como mucho).
    TX_EL_NOMBRE_ES_DEMASIADO_LARGO_60,   // El nombre es demasiado largo (60 letras como mucho).
    TX_EL_USUARIO_ES_DEMASIADO_LARGO,   // El usuario es demasiado largo (120 letras como mucho).
    TX_LA_CONTRASENA_ES_DEMASIADO_LARGA,   // La contraseña es demasiado larga (120 letras como mucho).
    TX_LA_NOTA_ES_DEMASIADO_LARGA_500,   // La nota es demasiado larga (500 letras como mucho).
    TX_YA_HAY_UNA_CONTRASENA_DE_ESE,   // Ya hay una contraseña de ese usuario en esa web: búscala en «Mías» ...
    TX_NO_CABEN_MAS_CONTRASENAS,   // No caben más contraseñas.
    TX_NO_SE_PUDO_GENERAR_EL_GENERADOR,   // No se pudo generar: el generador aleatorio no responde. Vuelve a in...
    TX_ESE_ARCHIVO_YA_NO_EXISTE,   // Ese archivo ya no existe.
    TX_EL_ARCHIVO_ESTA_VACIO,   // El archivo está vacío.
    TX_EL_ARCHIVO_ES_DEMASIADO_GRANDE,   // El archivo es demasiado grande (512 KB como mucho).
    TX_NO_HAY_MEMORIA_PARA_IMPORTARLO,   // No hay memoria para importarlo: no se ha cambiado nada. (E-WEB-14)
    TX_EL_ARCHIVO_ESTA_CORTADO_UNAS,   // El archivo está cortado (unas comillas sin cerrar): no se ha import...
    TX_NO_PARECE_EL_ARCHIVO_DE,   // No parece el archivo de contraseñas de Google: falta la primera lín...
    TX_NO_EXISTE,   // No existe.
    TX_FALTA_EL_NOMBRE_DEL_ARCHIVO,   // Falta el nombre del archivo.
    TX_EL_NOMBRE_DEL_ARCHIVO_NO_VALE_80,   // El nombre del archivo no vale (80 letras como mucho).
    TX_EL_NOMBRE_DEL_ARCHIVO_NO_VALE_80_2,   // El nombre del archivo no vale (80 letras como mucho, sin / ni \).
    TX_SOLO_SE_PUEDEN_SUBIR_ARCHIVOS_DE,   // Solo se pueden subir archivos de texto: .txt, .md o .csv.
    TX_EL_ARCHIVO_PASA_DE_64_KB,   // El archivo pasa de 64 KB.
    TX_NO_ES_UN_ARCHIVO_DE_TEXTO_EN_UTF,   // No es un archivo de texto en UTF-8 (guárdalo como UTF-8 y vuelve a ...
    TX_FALLOS_DE,   // %s (fallos: %u de %u).
    TX_EL_CODIGO_QR_NO_VALE_YA_SE_USO_O,   // El código QR no vale (ya se usó o es de otra vez): escanea el nuevo...
    TX_CONTRASENA_WEB_INCORRECTA,   // Contraseña web incorrecta
    TX_ESPERA_S_PARA_VOLVER_A,   // Espera %u s para volver a intentarlo.
    TX_ESPERA_MIN_PARA_VOLVER_A,   // Espera %u min para volver a intentarlo.
    TX_TEXTO_PRUEBA_USB_ES,   // Prueba de la Bóveda: ñ Ñ á é í ó ú ü ç ¿? ¡! @ # € | \ [ ] { } < > ...
    TX_TEXTO_PRUEBA_USB_US,   // Prueba de la Boveda: abc ABC 0123456789 !@#$%^&*()-_=+[]{};:'",.<>/...
    TX_LVGL_B_EN_PSRAM_BLOQUES_B_EN_RAM,   // LVGL: %s B en PSRAM (%u bloques) · %s B en RAM interna (%u bloques)
    TX_LIBRE_B_BLOQUE_PARA_DMA_B_LO,   // libre %s B · bloque para DMA %s B · lo menos desde el arranque %s B%s
    TX_SIN_CONTAR_LA_PRUEBA_QUE_LA,   //  (sin contar la prueba que la llena)
    TX_HACEN_FALTA_48_KB_16_KB_Y_16_KB,   //  (hacen falta 48 KB, 16 KB y 16 KB)
    TX_NO_SE_PUDO_LLENAR_LA_RAM_INTERNA,   // no se pudo llenar la RAM interna (quedó un bloque de %u B): repítela
    TX_EL_AES_CIFRO_SIN_RAM_INTERNA,   // ¡el AES cifró sin RAM interna para el DMA!: la causa del fallo de l...
    TX_EL_AES_FALLO_PERO_SIN_APUNTAR,   // el AES falló, pero sin apuntar ninguna reserva de memoria fallida
    TX_AL_SOLTAR_LA_RAM_INTERNA_EL_AES,   // al soltar la RAM interna, el AES no volvió a funcionar
    TX_NO_SE_DEVOLVIO_TODA_LA_RAM,   // no se devolvió toda la RAM interna (faltan %u B)
    TX_SIN_RAM_INTERNA_FALLA_Y_AVISA_B,   // sin RAM interna: falla y avisa (%ld B de DMA sin sitio; mbedTLS -0x...
    TX_SIN_RAM_INTERNA_FALLA_Y_AVISA_B_2,   // sin RAM interna: falla y avisa (%ld B de DMA sin sitio); al soltarl...
    TX_LA_PANTALLA_LVGL_USA_LA_PSRAM_NO,   // La pantalla (LVGL) usa la PSRAM, no la RAM interna
    TX_QUEDA_RAM_INTERNA_LIBRE_PARA_EL,   // Queda RAM interna libre para el cifrado
    TX_SIN_RAM_INTERNA_EL_AES_FALLA_Y,   // Sin RAM interna el AES falla y avisa; con RAM, vuelve
    TX_LA_TAREA_DE_FONDO_SIGUE_OCUPADA,   // la tarea de fondo sigue ocupada tras 10 s
    TX_NO_HAY_MICROSD_HACE_FALTA_PARA,   // no hay microSD: hace falta para probarlo
    TX_LA_PANTALLA_VA_EN_MODO_SPI_SE,   // la pantalla va en modo SPI %u (se esperaba el 3, reloj en reposo en...
    TX_SIN_MEMORIA_PARA_LEER_UN_SECTOR,   // sin memoria para leer un sector (512 B en la PSRAM)
    TX_NO_SE_PUDO_LEER_LA_MICROSD,   // no se pudo leer la microSD (sector 0)
    TX_TRAS_LEER_LA_MICROSD_EL_RELOJ,   // tras leer la microSD el reloj está en alto (se esperaba en bajo: mo...
    TX_EL_RELOJ_YA_SUBE_SIN_PREPARAR_EL,   // el reloj ya sube sin preparar el bus: la causa no es la que creíamo...
    TX_CON_EL_BUS_PREPARADO_EL_RELOJ,   // con el bus preparado el reloj sigue en bajo: la pantalla perdería e...
    TX_TRAS_LA_MICROSD_RELOJ_EN_BAJO,   // Tras la microSD, reloj en bajo; sin preparar seguiría en bajo al el...
    TX_NO_SE_DIBUJO_NADA_TRAS_USAR_LA,   // no se dibujó nada tras usar la microSD
    TX_TRAS_LA_MICROSD_EL_BUS_SE,   // tras la microSD el bus se preparó %lu veces (debía ser 1)
    TX_EL_BUS_SE_PREPARO_TARDE_TRAS,   // el bus se preparó tarde: tras %lu envíos a la pantalla
    TX_LA_SEGUNDA_VEZ_NO_SE_DIBUJO_NADA,   // la segunda vez no se dibujó nada
    TX_SIN_USAR_LA_MICROSD_SE_VOLVIO_A,   // sin usar la microSD se volvió a preparar el bus (no hacía falta)
    TX_TRAS_LA_MICROSD_BUS_PREPARADO,   // Tras la microSD, bus preparado antes del primero de %lu envíos; sin...
    TX_BUS_EL_RELOJ_QUEDA_LISTO_PARA_LA,   // Bus: el reloj queda listo para la pantalla tras la microSD
    TX_BUS_EL_PRIMER_DIBUJO_TRAS_LA,   // Bus: el primer dibujo tras la microSD lo prepara antes
    TX_LETRA_DE_12,   // letra de 12
    TX_LETRA_DE_14,   // letra de 14
    TX_LETRA_DE_18,   // letra de 18
    TX_LETRA_DE_22,   // letra de 22
    TX_ICONOS_DE_26,   // iconos de 26
    TX_ICONOS_DE_40,   // iconos de 40
    TX_RELOJ_DE_56,   // reloj de 56
    TX_UNA_FUENTE_DE_LVGL_SOLO_ASCII,   // una fuente de LVGL (solo ASCII)
    TX_EL_ICONO_U,   // el icono U+%04X
    TX_NO_ESTA_EN_LA_SALDRIA_UN,   // %s %s no está en la %s: saldría un rectángulo
    TX_LA_PRUEBA_NO_SABE_VER_UNA_LETRA,   // la prueba no sabe ver una letra que falta (la alfa griega sale como...
    TX_LA_PRUEBA_NO_VE_NI_LA_A,   // la prueba no ve ni la «A»
    TX_LA_LETRA,   // la letra
    TX_EL_SIMBOLO,   // el símbolo
    TX_ASCII_Y_SIMBOLOS_DE_LOS_TEXTOS_N,   // ASCII y %u símbolos de los textos (− × ÷ √ π ² ° € ñ…) en las 4 let...
    TX_LO_QUE_ESCRIBE_EL_TECLADO,   // lo que escribe el teclado,
    TX_EL_TECLADO_SOLO_COMPONE_LETRAS,   // el teclado solo compone %u letras (deberían ser ñ, tildes, ü, ¿ y ¡)
    TX_LETRAS_COMPUESTAS_N_N_A_E_I_O_U,   // %u letras compuestas (ñ Ñ á é í ó ú ü ¿ ¡…) y todo el ASCII, en las...
    TX_EN,   // %s en «%s» (%s)
    TX_UNA_LETRA_QUE_NO_ES_DE_LOS,   // una letra que no es de los textos del programa (¿de un dato tuyo? n...
    TX_CAPA_DE_ENCIMA_AVISOS_TECLADO_EN,   // capa de encima (avisos, teclado en pantalla, Mayús…)
    TX_SOLO_HAY_PANTALLAS_CREADAS,   // solo hay %u pantallas creadas (faltan)
    TX_LETRAS_SIN_DIBUJO_LA_PRIMERA,   // %lu letras sin dibujo; la primera: %s
    TX_PANTALLAS_OBJETOS_Y_LETRAS_TODAS,   // %u pantallas: %lu objetos y %lu letras, todas con su dibujo
    TX_LETRAS_LOS_TEXTOS_DEL_PROGRAMA,   // Letras: los textos del programa
    TX_LETRAS_LO_QUE_ESCRIBE_EL_TECLADO,   // Letras: lo que escribe el teclado
    TX_LETRAS_TODAS_LAS_PANTALLAS_UNA_A,   // Letras: todas las pantallas, una a una
    TX_EL_WI_FI_LLEVA_MAS_DE_1_MIN,   // el Wi-Fi lleva más de 1 min trabajando
    TX_SIN_USARLO_SIGUE_ENCENDIDO_MODO,   // sin usarlo sigue encendido (modo %d, radio %d, aviso %d)
    TX_RADIO_APAGADA,   // radio apagada
    TX_EL_WI_FI_ESTA_TRABAJANDO_REPITE,   // el Wi-Fi está trabajando: repite la prueba en unos segundos
    TX_CON_EL_WI_FI_ENCENDIDO_LA,   // con el Wi-Fi encendido, la pantalla obtuvo números aleatorios (no d...
    TX_CON_EL_WI_FI_APAGADO_EL,   // con el Wi-Fi apagado, el generador no vuelve a funcionar
    TX_SE_NIEGA_CON_EL_WI_FI_Y_VUELVE,   // se niega con el Wi-Fi y vuelve al apagarlo (el aviso de error es a ...
    TX_NO_SE_LEEN_LOS_CERTIFICADOS_RAIZ,   // no se leen los certificados raíz (mbedTLS -0x%04X)
    TX_NO_SE_LEE_LA_CADENA_DE_PRUEBA,   // no se lee la cadena de prueba (mbedTLS -0x%04X)
    TX_LA_CADENA_BUENA_NO_SE_VALIDA,   // la cadena buena no se valida (mbedTLS -0x%04X, motivos 0x%lX)
    TX_CON_OTRO_NOMBRE_NO_FALLA_COMO,   // con otro nombre no falla como debe (mbedTLS -0x%04X, motivos 0x%lX)
    TX_SIN_LOS_INTERMEDIOS_NO_FALLA,   // sin los intermedios no falla como debe (mbedTLS -0x%04X, motivos 0x...
    TX_SIN_MEMORIA_B_PSRAM,   // sin memoria (%u B, PSRAM)
    TX_CON_LA_FIRMA_CAMBIADA_NO_FALLA,   // con la firma cambiada no falla como debe (mbedTLS -0x%04X, motivos ...
    TX_N_4_DE_4_BUENA_OTRO_NOMBRE_SIN,   // 4 de 4: buena, otro nombre, sin intermedios y firma cambiada
    TX_NO_SE_GUARDA_LA_CONFIGURACION_DE,   // no se guarda la configuración de seguridad
    TX_LA_CONFIGURACION_DE_SEGURIDAD_NO,   // la configuración de seguridad no se lee igual de la NVS
    TX_LA_CONFIGURACION_DE_SEGURIDAD_NO_2,   // la configuración de seguridad no se aplica
    TX_ACEPTA_UN_LIMITE_DE_0_FALLOS,   // acepta un límite de 0 fallos
    TX_NO_SE_DEJA_COMO_ESTABA_LA,   // no se deja como estaba la configuración de seguridad
    TX_NO_SE_GUARDAN_LA_ZONA_O_EL,   // no se guardan la zona o el origen de la hora
    TX_LA_ZONA_O_EL_ORIGEN_NO_SE_LEEN,   // la zona o el origen no se leen igual de la NVS
    TX_ACEPTA_UN_ORIGEN_DE_LA_HORA_QUE,   // acepta un origen de la hora que no existe
    TX_NO_SE_DEJAN_COMO_ESTABAN_LA_ZONA,   // no se dejan como estaban la zona o el origen de la hora
    TX_SEGURIDAD_ZONA_Y_ORIGEN_GUARDAR,   // seguridad, zona y origen: guardar, leer, rechazar lo imposible y de...
    TX_SIN_MEMORIA_PSRAM,   // sin memoria (PSRAM)
    TX_NO_SE_LEE_EL_ESTADO_DE_LA_NVS,   // no se lee el estado de la NVS
    TX_NO_SE_PUDO_EMPEZAR_MEMORIA_O,   // no se pudo empezar (memoria o tarea)
    TX_EL_GENERADOR_ALEATORIO_NO_ESPERO,   // el generador aleatorio no esperó a que se apagara el Wi-Fi
    TX_NO_TERMINA_MAS_DE_1_MIN,   // no termina (más de 1 min)
    TX_NO_SE_ENCENDIO,   // no se encendió
    TX_AL_TERMINAR_SIGUE_ENCENDIDO,   // al terminar sigue encendido
    TX_EL_WI_FI_NO_AVISO_AL_GENERADOR,   // el Wi-Fi no avisó al generador aleatorio de que se encendía
    TX_LA_NVS_CAMBIO_ENTRADAS_USADAS,   // la NVS cambió (%u claves antes, %u después, sin contar la calibraci...
    TX_LA_RAM_INTERNA_NO_VUELVE_B_MENOS,   // la RAM interna no vuelve: %ld B menos tras la 2.ª vez
    TX_REDES_CERCA_ENCENDIDO_EL,   // %u redes cerca; encendido %s; el generador esperó %s; RAM interna %...
    TX_LA_BOVEDA_NO_ESTA_LISTA_LA_PARTE,   // la bóveda no está lista: la parte con Internet se salta
    TX_NO_TIENES_REDES_WI_FI_GUARDADAS,   // no tienes redes Wi-Fi guardadas: la parte con Internet se salta
    TX_CON_TUS_REDES_GUARDADAS_NO_SE,   // con tus redes guardadas (no se enseñan)
    TX_NO_TIENES_REDES_GUARDADAS,   // no tienes redes guardadas
    TX_SIN_REDES_GUARDADAS_NO_SE_PRUEBA,   // sin redes guardadas: no se prueba con Internet (añade la de casa en...
    TX_NO_SE_PUDO_EMPEZAR_WI_FI_OCUPADO,   // no se pudo empezar (Wi-Fi ocupado, NVS o memoria)
    TX_NO_TERMINA_MAS_DE_90_S,   // no termina (más de 90 s)
    TX_LA_NVS_CAMBIO_AL_CONECTARSE,   // la NVS cambió al conectarse (%u claves antes, %u después, sin conta...
    TX_NINGUNA_DE_TUS_REDES_GUARDADAS,   // ninguna de tus redes guardadas está cerca: se salta (repítela en casa)
    TX_NO_SE_PUDO_CONECTAR_A_UNA_RED,   // no se pudo conectar a una red guardada: %s
    TX_CONECTADO_PERO_SIN_HORA_POR,   // conectado, pero sin hora por Internet: %s
    TX_CONECTADO_PERO_SIN_TIEMPO_HTTP,   // conectado, pero sin tiempo: %s (HTTP %d, mbedTLS -0x%04X)
    TX_RESPUESTA_RARA,   // respuesta rara
    TX_EL_RELOJ_PUESTO_POR_Y_LA_HORA_DE,   // el reloj (puesto por %s) y la hora de Internet se llevan %ld s
    TX_EL_RELOJ_DIFIERE,   // el reloj difiere %s
    TX_SENAL_NTP_DE_TIEMPO_C_CODIGO_RAM,   // señal %s; NTP de %s (%s); tiempo %s °C, código %d; RAM interna mín....
    TX_EL_WI_FI_SEGUIA_TRABAJANDO_SE_LE,   // el Wi-Fi seguía trabajando: se le pidió que pare
    TX_EL_WI_FI_SIGUE_ENCENDIDO,   // el Wi-Fi sigue encendido
    TX_NADA_DE_LA_PRUEBA_EN_LA_MEMORIA,   // nada de la prueba en la memoria y el Wi-Fi apagado
    TX_EL_WI_FI_ESTA_APAGADO_SI_NO_SE,   // El Wi-Fi está apagado si no se usa
    TX_CON_EL_WI_FI_ENCENDIDO_LA_2,   // Con el Wi-Fi encendido, la pantalla no usa el generador aleatorio
    TX_HTTPS_SIN_RED_EL_CERTIFICADO_DE,   // HTTPS sin red: el certificado de Open-Meteo se comprueba bien
    TX_AJUSTES_DE_SEGURIDAD_Y_DE_LA,   // Ajustes de seguridad y de la hora: se guardan en la NVS y se dejan ...
    TX_BUSCAR_REDES_2_VECES_SE_APAGA,   // Buscar redes 2 veces: se apaga solo, la RAM vuelve, la NVS no cambi...
    TX_PREPARAR_LA_PRUEBA_CON_INTERNET,   // Preparar la prueba con Internet (tus redes guardadas, sin enseñarlas)
    TX_CON_UNA_RED_GUARDADA_CERCA_HORA,   // Con una red guardada cerca: hora por Internet y tiempo de verdad (c...
    TX_LIMPIEZA_NADA_DE_LA_PRUEBA_EN_LA,   // Limpieza: nada de la prueba en la memoria y el Wi-Fi apagado
    TX_RELOJ_SIN_HORA_FIABLE_NO_SE,   // reloj sin hora fiable: no se compara
    TX_DE_5_ALTERACIONES_RECHAZADAS,   // %d de 5 alteraciones rechazadas
    TX_EL_TRNG_NO_RESPONDE,   // el TRNG no responde
    TX_UNOS_DE_20_000,   // %s unos de 20 000
    TX_DE_12_INTERVALOS,   // %d de 12 intervalos
    TX_LA_MAS_LARGA_BITS,   // la más larga: %lu bits
    TX_SHA_256_ABC_FIPS_180_2,   // SHA-256 «abc» (FIPS 180-2)
    TX_SHA_256_DE_448_BITS_FIPS_180_2,   // SHA-256 de 448 bits (FIPS 180-2)
    TX_HMAC_SHA256_RFC_4231_CASO_1,   // HMAC-SHA256 (RFC 4231, caso 1)
    TX_HMAC_SHA256_RFC_4231_CASO_2,   // HMAC-SHA256 (RFC 4231, caso 2)
    TX_AES_256_GCM_NIST_CAVP_SIN_DATOS,   // AES-256-GCM NIST CAVP: sin datos
    TX_AES_256_GCM_NIST_CAVP_16_BYTES,   // AES-256-GCM NIST CAVP: 16 bytes
    TX_AES_256_GCM_NIST_CAVP_SOLO_AAD,   // AES-256-GCM NIST CAVP: solo AAD
    TX_AES_256_GCM_NIST_CAVP_16_BYTES_2,   // AES-256-GCM NIST CAVP: 16 bytes + AAD
    TX_AES_256_GCM_NIST_GCM_CASO_13,   // AES-256-GCM NIST (GCM, caso 13)
    TX_AES_256_GCM_NIST_GCM_CASO_14,   // AES-256-GCM NIST (GCM, caso 14)
    TX_AES_256_GCM_NIST_GCM_CASO_15,   // AES-256-GCM NIST (GCM, caso 15)
    TX_AES_256_GCM_NIST_GCM_CASO_16_AAD,   // AES-256-GCM NIST (GCM, caso 16, AAD)
    TX_AES_256_GCM_RECHAZA_DATOS,   // AES-256-GCM rechaza datos alterados
    TX_AES_256_GCM_CON_200_KB_EN_LA,   // AES-256-GCM con 200 KB en la PSRAM
    TX_PBKDF2_SHA256_RFC_7914_11_C_1,   // PBKDF2-SHA256 (RFC 7914 §11, c = 1)
    TX_PBKDF2_SHA256_RFC_7914_11_C_80,   // PBKDF2-SHA256 (RFC 7914 §11, c = 80 000)
    TX_HKDF_SHA256_RFC_5869_CASO_1,   // HKDF-SHA256 (RFC 5869, caso 1)
    TX_HKDF_SHA256_RFC_5869_CASO_2,   // HKDF-SHA256 (RFC 5869, caso 2)
    TX_HKDF_SHA256_RFC_5869_CASO_3,   // HKDF-SHA256 (RFC 5869, caso 3)
    TX_X25519_RFC_7748_5_2_CASO_1,   // X25519 (RFC 7748 §5.2, caso 1)
    TX_X25519_RFC_7748_5_2_CASO_2,   // X25519 (RFC 7748 §5.2, caso 2)
    TX_X25519_RFC_7748_6_1_ALICIA_Y_BEATRIZ,   // X25519 (RFC 7748 §6.1: dos claves y su secreto)
    TX_X25519_RFC_7748_5_2_UNA_VUELTA,   // X25519 (RFC 7748 §5.2, 1 vuelta)
    TX_X25519_RECHAZA_PUNTO_DE_ORDEN_PEQUENO,   // X25519: rechaza una clave pública de orden pequeño
    TX_CODIGO_DE_RECUPERACION_BASE32,   // Código de recuperación (base32)
    TX_TRNG_MONOBIT_FIPS_140_2,   // TRNG: monobit (FIPS 140-2)
    TX_TRNG_POKER_FIPS_140_2,   // TRNG: póker (FIPS 140-2)
    TX_TRNG_RACHAS_FIPS_140_2,   // TRNG: rachas (FIPS 140-2)
    TX_TRNG_RACHA_LARGA_FIPS_140_2,   // TRNG: racha larga (FIPS 140-2)
    TX_TRNG_MUESTRAS_SIEMPRE_DISTINTAS,   // TRNG: muestras siempre distintas
    TX_POR_SEGUNDO_N,   // %s por segundo; N = %s
    TX_TARDO_BIEN_ENTRE_2_Y_3_S,   // tardó %s (bien entre 2 y 3 s)
    TX_MEDIR_LA_VELOCIDAD_DE_PBKDF2,   // Medir la velocidad de PBKDF2
    TX_COMPROBAR_EL_TIEMPO_CON_ESE_N,   // Comprobar el tiempo con ese N
    TX_NO_SE_PUEDE_ESCRIBIR_EN_LA_SD,   // no se puede escribir en la SD (¿hay tarjeta?)
    TX_PRINCIPAL_Y_COPIA_N_REDUCIDO,   // principal y copia; N = %s (reducido)
    TX_SE_RECONOCE_Y_NO_DA_LA_CLAVE,   // se reconoce y no da la clave
    TX_LA_VIEJA_YA_NO_ABRE_LA_DEK_NO,   // la vieja ya no abre; la DEK no cambia
    TX_PRINCIPAL_DANADA_SE_USA_LA_COPIA,   // principal dañada: se usa la copia y se repara
    TX_N_5_GUARDADOS_ULTIMA_5_COPIAS_4_3,   // 5 guardados: última = 5; copias = 4, 3 y 2
    TX_SE_RECHAZA_Y_SE_RECUPERA_LA,   // se rechaza y se recupera la copia 1
    TX_NADA_SE_PIERDE_NI_SE_CORROMPE,   // nada se pierde ni se corrompe
    TX_SOBRESCRITA_CON_EL_TRNG_Y,   // sobrescrita con el TRNG y borrada
    TX_LA_TARJETA_QUEDA_COMO_ESTABA,   // la tarjeta queda como estaba
    TX_NO_SE_PUDO_BORRAR,   // no se pudo borrar
    TX_PREPARAR_LA_CARPETA_DE_PRUEBA,   // Preparar la carpeta de prueba
    TX_CREAR_LA_CABECERA_DE_CLAVES,   // Crear la cabecera de claves
    TX_ABRIR_CON_LA_CONTRASENA,   // Abrir con la contraseña
    TX_RECHAZAR_UNA_CONTRASENA,   // Rechazar una contraseña incorrecta
    TX_CODIGO_DE_COACCION,   // Código de coacción
    TX_ABRIR_CON_EL_CODIGO_DE,   // Abrir con el código de recuperación
    TX_PREGUNTA_DE_SEGURIDAD,   // Pregunta de seguridad
    TX_CAMBIAR_LA_CONTRASENA,   // Cambiar la contraseña
    TX_CABECERA_DANADA_USAR_LA_COPIA,   // Cabecera dañada: usar la copia
    TX_DATOS_CIFRADOS_Y_3_COPIAS_DE,   // Datos cifrados y 3 copias de seguridad
    TX_DATOS_ALTERADOS_RECHAZO,   // Datos alterados: rechazo
    TX_CORTE_DE_LUZ_SIMULADO_AL_GUARDAR,   // Corte de luz simulado al guardar
    TX_DESTRUCCION_DE_LA_CABECERA,   // Destrucción de la cabecera
    TX_BORRAR_LA_CARPETA_DE_PRUEBA,   // Borrar la carpeta de prueba
    TX_PRUEBA,   // Prueba
    TX_CONTRASENA_DE_PRUEBA,   // Contraseña de prueba
    TX_NOTA_DE_PRUEBA,   // Nota de prueba
    TX_BLOQ_MAYUS,   // Bloq Mayús
    TX_MINUSCULAS,   // minúsculas
    TX_MAYUSCULAS,   // mayúsculas
    TX_NO_HAY_TECLADO_EN_PANTALLA,   // no hay teclado en pantalla
    TX_NO_OCUPA_LA_MITAD_DE_ABAJO,   // no ocupa la mitad de abajo: (%d,%d)-(%d,%d)
    TX_FALTA_EN_LA_CAPA,   // falta «%s» en la capa %s
    TX_FALTA_UNA_TECLA_DE_ACCION_EN_LA,   // falta una tecla de acción en la capa %s
    TX_FALTA_LA_TECLA_NA_PARA_IR_A_LAS,   // falta la tecla «ñá» para ir a las tildes
    TX_FALTA_LA_TECLA,   // falta la tecla {LV_SYMBOL_NEW_LINE}
    TX_LA_MITAD_DE_ABAJO_320_X_4_CAPAS,   // la mitad de abajo (320 x %d); 4 capas, %u teclas, todas las que ped...
    TX_NO_SE_PUDO_PREPARAR_LA_PRUEBA,   // no se pudo preparar la prueba
    TX_LA_TECLA_CAPA_ESCRIBE,   // la tecla «%s» (capa %s) escribe «%s»
    TX_TRAS_EL_TECLADO_CAMBIO_DE_CAPA,   // tras «%s», el teclado cambió de capa
    TX_ESCRIBIR_CERRO_EL_TECLADO,   // escribir cerró el teclado
    TX_TECLAS_CADA_UNA_ESCRIBE_LO_QUE,   // %u teclas, cada una escribe lo que enseña (ñ Ñ á é í ó ú ü ¿ ¡ € °,...
    TX_NO_SE_ENCONTRO_UNA_TECLA,   // no se encontró una tecla
    TX_SE_ESCRIBIO_EN_VEZ_DE_ANA,   // se escribió «%s» en vez de «añÁ€¿»
    TX_RETROCESO_DEJO_DEBIA_QUEDAR,   // Retroceso dejó «%s» (debía quedar «%s»)
    TX_RETROCESO_CON_EL_CAMPO_VACIO,   // Retroceso con el campo vacío hizo algo
    TX_CON_SE_ESCRIBIO_EN_VEZ_DE_ANB,   // con < se escribió «%s» en vez de «añb»
    TX_CON_Y_RETROCESO_QUEDO_EN_VEZ_DE,   // con > y Retroceso quedó «%s» en vez de «añ»
    TX_ANA_Y_5_VECES_RETROCESO_CADA_VEZ,   // «añÁ€¿» y 5 veces Retroceso: cada vez una letra entera (de 1, 2 o 3...
    TX_NO_EMPIEZA_EN_MINUSCULAS,   // no empieza en minúsculas
    TX_ABC_NO_LLEVA_A_LAS_MAYUSCULAS,   // ABC no lleva a las mayúsculas
    TX_N_1_NO_LLEVA_A_LOS_NUMEROS,   // 1# no lleva a los números
    TX_ABC_NO_VUELVE_A_LAS_MINUSCULAS,   // abc no vuelve a las minúsculas
    TX_NA_NO_LLEVA_A_LAS_TILDES,   // ñá no lleva a las tildes
    TX_BLOQ_MAYUS_NO_FIJA_LAS,   // Bloq Mayús no fija las mayúsculas
    TX_CON_BLOQ_MAYUS_ABC_NO_VUELVE_A,   // con Bloq Mayús, abc no vuelve a las mayúsculas
    TX_ABC_EN_MAYUSCULAS_NO_QUITA_EL,   // abc en mayúsculas no quita el Bloq Mayús
    TX_EL_BLOQ_MAYUS_DEL_TECLADO_FISICO,   // el Bloq Mayús del teclado físico no pone las mayúsculas
    TX_AL_QUITARLO_NO_VUELVEN_LAS,   // al quitarlo, no vuelven las minúsculas
    TX_LA_N_DE_LAS_MAYUSCULAS_ESCRIBE,   // la Ñ de las mayúsculas escribe «%s»
    TX_ABC_1_ABC_Y_NA_CAMBIAN_DE_CAPA,   // ABC, 1#, abc y ñá cambian de capa; Bloq Mayús (el de la pantalla y ...
    TX_INTRO_EN_UNA_LINEA_NO_ACEPTA,   // Intro en una línea no acepta (como Intro)
    TX_EN_UNA_LINEA_NO_ACEPTA,   // {LV_SYMBOL_OK} en una línea no acepta
    TX_NO_PASA_AL_OTRO_CAMPO,   // no pasa al otro campo
    TX_EN_UNA_NOTA_NO_HACE_UN_SALTO_DE,   // en una nota, {LV_SYMBOL_NEW_LINE} no hace un salto de línea
    TX_EN_UNA_NOTA_NO_CIERRA_O_PIERDE,   // {LV_SYMBOL_OK} en una nota no cierra o pierde lo escrito
    TX_LA_X_NO_CIERRA_O_PIERDE_LO,   // la X no cierra o pierde lo escrito
    TX_ATRAS,   // Atrás
    TX_DESLIZAR_HACIA_ABAJO,   // deslizar hacia abajo
    TX_LA_PULSACION_LARGA_DE_LA_BOLA,   // la pulsación larga de la bola
    TX_NO_LO_CIERRA_BIEN,   // %s no lo cierra bien
    TX_CERRADO_SE_COME_ALT_C_NO_SALDRIA,   // cerrado, se come Alt+C (no saldría de la pantalla)
    TX_TOCAR_EL_TECLADO_O_EL_CAMPO_LO,   // tocar el teclado o el campo lo cierra
    TX_TOCAR_EL_ICONO_LO_CIERRA_EL,   // tocar el icono lo cierra (él decide: abre o cierra)
    TX_TOCAR_FUERA_NO_LO_CIERRA,   // tocar fuera no lo cierra
    TX_NO_SE_PUDO_DESPLAZAR_LA_PANTALLA,   // no se pudo desplazar la pantalla de prueba más allá de su final
    TX_CON_LA_PANTALLA_DESPLAZADA_MAS,   // con la pantalla desplazada más allá de su final, al cerrar no vuelv...
    TX_Y_ACEPTAN_EN_UNA_NOTA_SALTO_Y,   // {LV_SYMBOL_NEW_LINE} y {LV_SYMBOL_OK} aceptan (en una nota, {LV_SYM...
    TX_EN_UNA_CONTRASENA_TECLAS_LLEVAN,   // en una contraseña, %u teclas llevan burbuja
    TX_EN_LA_CONTRASENA_NO_ESCRIBE,   // en la contraseña no escribe
    TX_EN_UN_CAMPO_NORMAL_NO_HAY,   // en un campo normal no hay burbuja
    TX_N_1_LLEVA_BURBUJA,   // 1# lleva burbuja
    TX_AL_VOLVER_A_LA_CONTRASENA_VUELVE,   // al volver a la contraseña vuelve la burbuja
    TX_EN_LAS_CONTRASENAS_NINGUNA_TECLA,   // en las contraseñas, ninguna tecla se amplía (4 capas); en un campo ...
    TX_NO_HAY_TECLADO,   // no hay teclado
    TX_ACTUA_AL_TOCAR_NO_AL_SOLTAR,   // «%s» actúa al tocar, no al soltar (deslizar escribiría)
    TX_AL_MANTENERLA,   // «%s» %s al mantenerla
    TX_SE_REPITE,   // se repite
    TX_NO_SE_REPITE,   // no se repite
    TX_TECLAS_TODAS_AL_SOLTAR_EL_DEDO,   // %u teclas: todas al soltar el dedo; mantener solo repite {LV_SYMBOL...
    TX_CAPA_NO_CABE_EN_SU_TECLA_X_EN_X,   // «%s» (capa %s) no cabe en su tecla: %d x %d en %d x %d
    TX_CAPA_SIN_DIBUJO_EN_SU_LETRA,   // «%s» (capa %s): sin dibujo en su letra
    TX_LETRAS_Y_SIMBOLOS_DE_LAS_4_CAPAS,   // %u letras y símbolos de las 4 capas (también en la burbuja), todos ...
    TX_UN_CAMPO_NO_ESTA_HECHO_CON_CREAR,   // «%s»: un campo no está hecho con crear_campo
    TX_UN_CAMPO_DE_SOLO_LECTURA_CON_EL,   // «%s»: un campo de solo lectura con el icono del teclado
    TX_UN_CAMPO_SIN_EL_ICONO_DEL,   // «%s»: un campo sin el icono del teclado
    TX_EL_TECLADO_NO_SE_ABRE_EN_UN,   // «%s»: el teclado no se abre en un campo
    TX_UN_CAMPO_SIN_COLUMNA_CON_SCROLL,   // «%s»: un campo sin columna con scroll (no puede subir)
    TX_EL_CAMPO_QUEDA_EN_Y_DEBE_VERSE,   // «%s»: el campo queda en y %d-%d (debe verse entre %d y %d)
    TX_UNA_CONTRASENA_CON_BURBUJA,   // «%s»: una contraseña con burbuja
    TX_AL_CERRARLO_LA_PANTALLA_NO,   // «%s»: al cerrarlo, la pantalla no vuelve a como estaba
    TX_SOLO_SE_ENCONTRARON_CAMPOS,   // solo se encontraron %u campos
    TX_CAMPOS_EN_PANTALLAS_EN_EL,   // %u campos en %u pantallas: %s; en %u, el teclado se abre, el campo ...
    TX_TODOS_CON_SU_ICONO,   // todos con su icono
    TX_SIN_ICONO_APAGADO_EN,   // sin icono (apagado en Accesibilidad)
    TX_EL_TECLADO_LA_MITAD_DE_ABAJO_Y,   // El teclado: la mitad de abajo y las 4 capas
    TX_CADA_TECLA_ESCRIBE_LO_QUE_ENSENA,   // Cada tecla escribe lo que enseña (ñ y tildes)
    TX_RETROCESO_BORRA_LA_LETRA_ENTERA,   // Retroceso borra la letra entera; < > mueven el cursor
    TX_CAPAS_ABC_ABC_1_NA_Y_BLOQ_MAYUS,   // Capas: ABC, abc, 1#, ñá y Bloq Mayús
    TX_INTRO_Y_CERRAR_LO_ESCRITO_SE,   // Intro, {LV_SYMBOL_OK} y cerrar (lo escrito se queda)
    TX_CONTRASENAS_SIN_BURBUJA,   // Contraseñas: sin burbuja
    TX_CONTRASENA_A_LA_VISTA_ENTERA,   // Contraseña a la vista: entera, en varias líneas
    TX_EL_CAMPO_NO_ESTA_MARCADO_COMO,   // el campo no está marcado como contraseña (deslizar sobre él sería A...
    TX_A_LA_VISTA_NO_SE_VE_ENTERA_EN,   // a la vista no se ve entera en varias líneas
    TX_A_LA_VISTA_INTRO_NO_ACEPTA_O,   // a la vista, Intro, {LV_SYMBOL_NEW_LINE} o {LV_SYMBOL_OK} no aceptan...
    TX_AL_OCULTARLA_NO_VUELVE_A_UNA,   // al ocultarla no vuelve a una línea con puntos
    TX_A_LA_VISTA_LA_CONTRASENA_SE_VE,   // a la vista, la contraseña se ve entera en varias líneas; Intro, {LV...
    TX_LAS_TECLAS_ACTUAN_AL_SOLTAR_EL,   // Las teclas actúan al soltar el dedo
    TX_LETRAS_DE_LAS_TECLAS_CON_DIBUJO,   // Letras de las teclas: con dibujo y caben
    TX_AVISOS_MAYUS_ALT_Y_SYM_TOCARLOS,   // Avisos Mayús, Alt y Sym: tocarlos los deja fijos
    TX_TODOS_LOS_CAMPOS_ICONO_ABRIR,   // Todos los campos: icono, abrir, subir y cerrar
    TX_EL_CODIGO_DA_EL_ICONO_DEBERIA,   // el código %d da el icono %d (debería ser %d)
    TX_UN_CODIGO_DESCONOCIDO_NO_DA_SOL,   // un código desconocido no da Sol/Nubes
    TX_LOS_NOMBRES_DEL_TIEMPO_NO_SON,   // los nombres del tiempo no son los esperados
    TX_CODIGOS_WMO_CON_SU_ICONO_SOL_SOL,   // %d códigos WMO con su icono (Sol, Sol/Nubes, Lluvia; la nieve, Lluvia)
    TX_NO_DA_DIRECCION,   // (%g, %g) no da dirección
    TX_DA,   // (%g, %g) da «%s»
    TX_ACEPTA_COORDENADAS_IMPOSIBLES,   // acepta coordenadas imposibles
    TX_NO_AVISA_SI_LA_DIRECCION_NO_CABE,   // no avisa si la dirección no cabe
    TX_CASOS_SOLO_1_DECIMAL_10_KM_SALE,   // %u casos: solo 1 decimal (~10 km) sale del T-Deck
    TX_NO_RECONOCE_LA_RESPUESTA_HTTP,   // no reconoce la respuesta HTTP 200 de Open-Meteo
    TX_DE_LA_RESPUESTA_DE_OPEN_METEO,   // de la respuesta de Open-Meteo sale %.1f °C y código %d (debía: 8,5 ...
    TX_UNA_TEMPERATURA_SIN_DECIMALES_NO,   // una temperatura sin decimales no se lee
    TX_ACEPTA_UNA_RESPUESTA_MALA,   // acepta una respuesta mala: %s
    TX_NO_RECONOCE_UN_404,   // no reconoce un 404
    TX_DA_POR_BUENA_UNA_RESPUESTA,   // da por buena una respuesta cortada
    TX_DA_POR_BUENA_UNA_RESPUESTA_QUE,   // da por buena una respuesta que no es HTTP
    TX_MADRID_8_5_C_CASI_DESPEJADO_7,   // Madrid: 8,5 °C, casi despejado; 7 respuestas malas rechazadas
    TX_LA_PETICION_NO_ES_DE_CLIENTE_V4,   // la petición no es de cliente v4 con la galleta
    TX_LA_PETICION_LLEVA_ALGO_MAS_QUE,   // la petición lleva algo más que la galleta (byte %d)
    TX_RESPUESTA_BUENA_Y_MS_DEBIA,   // respuesta buena: %s y %lld ms (debía: 1796000000500)
    TX_DESPUES_DE_2036_ERA_1_NO_DA_LA,   // después de 2036 (era 1) no da la fecha buena
    TX_UN_PAQUETE_MALO_DA_DEBIA,   // un paquete malo da «%s» (debía: «%s»)
    TX_UN_PAQUETE_MALO_CAMBIA_LA_HORA,   // un paquete malo cambia la hora
    TX_PETICION_V4_CON_GALLETA_HORA,   // petición v4 con galleta; hora exacta (también tras 2036); 6 respues...
    TX_ELIGE_LA_RED_VISTA_DEBIA_SER,   // elige la red %d (vista %d); debía ser «MiCasa» con -50 dBm
    TX_SE_CONECTA_A_UNA_RED_NO,   // se conecta a una red no autorizada
    TX_SIN_REDES_AUTORIZADAS_ELIGE,   // sin redes autorizadas elige alguna
    TX_SIN_REDES_CERCA_ELIGE_ALGUNA,   // sin redes cerca elige alguna
    TX_ELIGE_UNA_RED_OCULTA_SIN_NOMBRE,   // elige una red oculta (sin nombre)
    TX_LOS_NOMBRES_DE_LA_SENAL_NO_SON,   // los nombres de la señal no son los esperados
    TX_SOLO_AUTORIZADAS_LA_DE_MAS_SENAL,   // solo autorizadas, la de más señal; nunca ocultas ni parecidas
    TX_RED_DA_ESPERADO,   // red «%s»: da «%s» (esperado «%s»)
    TX_CASOS_NOMBRE_DE_1_A_32_BYTES,   // %u casos: nombre de 1 a 32 bytes; contraseña vacía, de 8 a 63 o 64 ...
    TX_CON_EL_ORIGEN_PONER_LA_HORA,   // con el origen «%s», %s %s poner la hora
    TX_NO_PUEDE,   // no puede
    TX_LA_HORA_MANUAL_CUENTA_COMO,   // la hora manual cuenta como fiable (o la del GPS/NTP no)
    TX_EL_GPS_NO_PISA_LA_HORA_MANUAL_NI,   // el GPS no pisa la hora manual ni la de NTP (ni al revés); la manual...
    TX_HAY_ZONAS_Y_COMPROBADAS,   // hay %u zonas y %u comprobadas
    TX_LA_PRIMERA_ZONA_NO_ES_LA_DE,   // la primera zona no es la de Madrid (por defecto)
    TX_ENCUENTRA_UNA_ZONA_QUE_NO_ESTA,   // encuentra una zona que no está
    TX_A_LAS_UTC_DA_DEBIA,   // %s: a las %lld UTC da %s (debía: %s)
    TX_ZONAS_INVIERNO_VERANO_Y_LOS_DOS,   // %u zonas, invierno, verano y los dos cambios de hora de 2026
    TX_DA_DEBIA,   // %s, %d-%d-%d %02d:%02d da %lld (debía: %lld)
    TX_ACEPTA_UNA_FECHA_U_HORA,   // acepta una fecha u hora imposible
    TX_LOS_ANOS_BISIESTOS_NO_CUADRAN,   // los años bisiestos no cuadran
    TX_HORA_PUESTA_A_MANO_UTC_EXACTA,   // hora puesta a mano -> UTC exacta (invierno, verano y Canarias); fec...
    TX_LOS_AJUSTES_POR_DEFECTO_NO_VALEN,   // los ajustes por defecto no valen
    TX_LOS_DE_POR_DEFECTO_NO_SON_10,   // los de por defecto no son 10 fallos, 1 intento, 15 min y 5 min
    TX_EL_LIMITE_DE_FALLOS_NO_VALE,   // el límite de %u fallos no vale
    TX_INTENTOS_EN_LA_PREGUNTA_NO_VALE,   // %u intentos en la pregunta no vale
    TX_UN_RETRASO_MAXIMO_DE_S_NO_VALE,   // un retraso máximo de %u s no vale
    TX_UN_BLOQUEO_DE_S_NO_VALE,   // un bloqueo de %u s no vale
    TX_LOS_VALORES_POR_DEFECTO_NO_ESTAN,   // los valores por defecto no están entre los que se pueden elegir
    TX_ACEPTA_AJUSTES_IMPOSIBLES_0,   // acepta ajustes imposibles (0 fallos, 10 s)
    TX_CON_1_MIN_DE_MAXIMO_LOS_RETRASOS,   // con 1 min de máximo, los retrasos no cuadran
    TX_OPCIONES_VALIDAS_LAS_DE_POR,   // %u opciones válidas; las de por defecto, entre ellas
    TX_NO_SE_PUDO_PREPARAR_LA_CABECERA,   // no se pudo preparar la cabecera de prueba (¿TRNG?)
    TX_NO_SE_PUDO_PONER_LA_CONTRASENA,   // no se pudo poner la contraseña de prueba
    TX_LA_CONTRASENA_BUENA_NO_SE,   // la contraseña buena no se reconoce
    TX_UNA_CONTRASENA_EQUIVOCADA_O,   // una contraseña equivocada (o vacía) se da por buena
    TX_VALE_CON_OTRA_DEK_DISTINTA_DE_LA,   // vale con otra DEK distinta de la de la sesión
    TX_NO_SE_PUDO_PONER_EL_CODIGO_DE,   // no se pudo poner el código de coacción
    TX_EL_CODIGO_DE_COACCION_VALE_PARA,   // el código de coacción vale para cambiar la seguridad
    TX_TRAS_PONER_LA_COACCION_LA,   // tras poner la coacción, la contraseña ya no vale
    TX_ACEPTA_UN_CODIGO_DE_COACCION,   // acepta un código de coacción igual que la contraseña
    TX_EL_CODIGO_DE_RECUPERACION_DE,   // el código de recuperación de prueba no abre
    TX_NO_SE_PUDO_PONER_EL_CODIGO_DE_2,   // no se pudo poner el código de recuperación nuevo
    TX_EL_CODIGO_DE_RECUPERACION_NUEVO,   // el código de recuperación nuevo no abre la bóveda
    TX_EL_CODIGO_DE_RECUPERACION_VIEJO,   // el código de recuperación VIEJO sigue abriendo
    TX_CAMBIAR_EL_CODIGO_ESTROPEA_LA,   // cambiar el código estropea la contraseña
    TX_NO_SE_PUDO_CAMBIAR_LA_CONTRASENA,   // no se pudo cambiar la contraseña
    TX_LA_CONTRASENA_VIEJA_SIGUE,   // la contraseña VIEJA sigue valiendo
    TX_LA_CONTRASENA_NUEVA_NO_ABRE_LA,   // la contraseña nueva no abre la misma DEK
    TX_TRAS_CAMBIAR_LA_CONTRASENA_EL,   // tras cambiar la contraseña, el código de coacción viejo sigue activo
    TX_CAMBIAR_LA_CONTRASENA_ESTROPEA,   // cambiar la contraseña estropea el código de recuperación
    TX_COMPROBAR_LA_ACTUAL_LA_DE,   // comprobar la actual (la de coacción no vale), código nuevo (el viej...
    TX_SIN_MEMORIA_PARA_LA_CABECERA_DE,   // sin memoria para la cabecera de prueba (%u B en la PSRAM)
    TX_TIEMPO_ICONO_SEGUN_EL_CODIGO_WMO,   // Tiempo: icono según el código WMO
    TX_TIEMPO_COORDENADAS_REDONDEADAS_A,   // Tiempo: coordenadas redondeadas a ~10 km
    TX_TIEMPO_LEER_LA_RESPUESTA_DE_OPEN,   // Tiempo: leer la respuesta de Open-Meteo
    TX_HORA_POR_INTERNET_NTP_PAQUETES,   // Hora por Internet (NTP): paquetes
    TX_WI_FI_ELEGIR_SOLO_REDES,   // Wi-Fi: elegir solo redes autorizadas
    TX_WI_FI_NOMBRE_Y_CONTRASENA,   // Wi-Fi: nombre y contraseña válidos
    TX_HORA_SOLO_MANDA_EL_ORIGEN,   // Hora: solo manda el origen elegido
    TX_ZONAS_HORARIAS_Y_CAMBIOS_DE_HORA,   // Zonas horarias (y cambios de hora)
    TX_HORA_PUESTA_A_MANO,   // Hora puesta a mano
    TX_SEGURIDAD_OPCIONES_DE,   // Seguridad: opciones de Configuración
    TX_SEGURIDAD_CONTRASENA_COACCION_Y,   // Seguridad: contraseña, coacción y código nuevos (prueba)
    TX_PUEDE,   // puede
    TX_CIFRADO_POR_BLOQUES_DE_IDA_Y,   // Cifrado por bloques de ida y vuelta (audio falso)
    TX_NADA_DE_AUDIO_EN_CLARO_EN_LA,   // Nada de audio en claro en la tarjeta; nonces nuevos
    TX_BLOQUES_ALTERADOS_MOVIDOS,   // Bloques alterados, movidos, cortados o de más: se rechazan
    TX_CORTE_DE_LUZ_GRABANDO_SE_GUARDA,   // Corte de luz grabando: se guarda lo grabado
    TX_CON_CLAVE_PUBLICA_IDA_Y_VUELTA,   // Con clave pública: cifrado por bloques de ida y vuelta
    TX_CON_CLAVE_PUBLICA_NADA_EN_CLARO,   // Con clave pública: nada de audio en claro y nada repetido
    TX_CON_CLAVE_PUBLICA_MANIPULACIONES,   // Con clave pública: bloques alterados, movidos o cortados
    TX_CON_CLAVE_PUBLICA_CORTE_DE_LUZ,   // Con clave pública: corte de luz grabando
    TX_CON_CLAVE_PUBLICA_QUIEN_LA_ABRE,   // Con clave pública: solo la abre la privada de su bóveda
    TX_GRABACIONES_RAPIDAS_NOMBRE_LIMITE,   // Grabaciones rápidas: nombre y fecha cifrados, lista y límite
    TX_RAPIDAS_LA_CUENTA_NO_CUADRA,   // la cuenta de grabaciones rápidas no cuadra (%u)
    TX_RAPIDAS_LA_LISTA_NO_CUADRA,   // la lista de grabaciones rápidas no cuadra
    TX_RAPIDAS_EL_NOMBRE_NO_SE_LEE_BIEN,   // el nombre o la fecha no se leen bien, se leen con otra DEK o se ven...
    TX_RAPIDAS_EL_LIMITE_NO_CUADRA,   // el límite (10 grabaciones o 2 horas) no cuadra
    TX_RAPIDAS_BIEN,   // 3 grabaciones: cuenta, lista, nombre y fecha cifrados; límite de 10...
    TX_CON_CLAVE_PUBLICA_LA_CABECERA_NO,   // la cabecera no es la de clave pública, o dos archivos llevan la mis...
    TX_CON_CLAVE_PUBLICA_NO_SE_ABRE_CON,   // no se abre con la privada de su bóveda
    TX_CON_CLAVE_PUBLICA_SE_ABRE_SIN_SU,   // se abre sin la privada de su bóveda (con otra, con la DEK sola o si...
    TX_CON_CLAVE_PUBLICA_EFIMERA_NUEVA_EN,   // efímera nueva en cada archivo; ni otra privada, ni la DEK sola, ni ...
    TX_MEMO_TITULO,   // Con clave pública: suena enseguida con la clave preparada al abrirla
    TX_MEMO_NO_ABRE_SIN_CALCULAR,   // con la clave preparada no se abre sin calcularla otra vez (tardaría...
    TX_MEMO_ABRE_OTRO,   // la clave preparada de una grabación abre otra (o abre estando a cero)
    TX_MEMO_BIEN,   // abre esa grabación sin calcular nada (también la copia para escucha...
    TX_BORRADO_SEGURO_CEROS_DE_UNA,   // Borrado seguro (ceros) de una grabación
    TX_CABECERA_WAV_PARA_LA_WEB,   // Cabecera .wav para la web
    TX_EL_WAV_DE_LA_WEB_DESCIFRADO_POR,   // El .wav de la web, descifrado por trozos
    TX_LIMITE_DE_2_HORAS_Y_ESPACIO_DE,   // Límite de 2 horas y espacio de la microSD
    TX_MEZCLA_DEL_MICROFONO_Y_VOLUMEN,   // Mezcla del micrófono y volumen
    TX_FILTRO_DE_GRAVES_DE_80_HZ_QUITA,   // Filtro de graves de 80 Hz: quita el zumbido, deja la voz
    TX_FILTRO_DE_MUESCA_QUITA_UN_TONO,   // Filtro de muesca: quita un tono fijo y deja lo demás
    TX_ZUMBIDO_HALLA_UN_TONO_FIJO_EN_EL,   // Zumbido: halla un tono fijo en el ruido (audio falso)
    TX_NIVEL_DE_LA_VOZ_SUBIR_AL,   // Nivel de la voz: subir al escuchar las grabaciones flojas
    TX_COPIA_PARA_ESCUCHAR_PRIMERO_LO,   // Copia para escuchar: primero lo que va a sonar
    TX_COPIA_PARA_ESCUCHAR_DESCIFRAR_EN,   // Copia para escuchar: descifrar en la PSRAM, bloque a bloque
    TX_LA_MICROSD_POR_TROZOS_EXACTA_Y,   // La microSD por trozos: exacta y rápida
    TX_LA_MICROSD_FALLA_UNA_VEZ_SE,   // La microSD falla una vez: se repite sin perder nada
    TX_ANILLO_ENTRE_TAREAS_MICROFONO,   // Anillo entre tareas (micrófono → cifrado)
    TX_NOMBRES_E_INDICE_CIFRADO_DE_LAS,   // Nombres e índice cifrado de las grabaciones
    TX_CALCULADORA_OPERACIONES_Y,   // Calculadora: operaciones y prioridad
    TX_CALCULADORA_CIENTIFICA,   // Calculadora científica
    TX_CALCULADORA_ERRORES_EXPLICADOS,   // Calculadora: errores explicados
    TX_CALCULADORA_RESULTADO_CON_COMA,   // Calculadora: resultado con coma
    TX_CALENDARIO_BISIESTOS_Y_DIAS_DE,   // Calendario: bisiestos y días de la semana
    TX_CALENDARIO_PASCUA,   // Calendario: Pascua
    TX_CALENDARIO_LAS_10_FIESTAS,   // Calendario: las 10 fiestas nacionales
    TX_CALENDARIO_SUMAR_DIAS_Y_FECHAS,   // Calendario: sumar días y fechas guardadas
    TX_GPS_DISTANCIAS_Y_DIRECCIONES,   // GPS: distancias y direcciones
    TX_GPS_COORDENADAS_ESCRITAS_A_MANO,   // GPS: coordenadas escritas a mano
    TX_GENERADOR_CONTRASENAS,   // Generador: contraseñas
    TX_GENERADOR_FRASES_DE_PALABRAS,   // Generador: frases de palabras
    TX_GENERADOR_FACIL_DE_RECORDAR_5,   // Generador: fácil de recordar (5 palabras, puntos y 2 cifras)
    TX_GENERADOR_SIMBOLOS_A_ELEGIR,   // Generador: símbolos a elegir (- _, todos, los míos)
    TX_GENERADOR_DADOS_Y_MONEDA_SIN,   // Generador, dados y moneda: sin sesgo
    TX_CODIGOS_TOTP_RFC_6238_Y_4226,   // Códigos TOTP (RFC 6238 y 4226)
    TX_CODIGOS_TOTP_SECRETOS_EN_BASE32,   // Códigos TOTP: secretos en base32
    TX_CRONOMETRO,   // Cronómetro
    TX_TEMPORIZADOR,   // Temporizador
    TX_SALIDA_Y_PUESTA_DE_SOL,   // Salida y puesta de sol
    TX_ESTADO_DEL_EQUIPO_BATERIA_Y,   // Estado del equipo: batería y tamaños
    TX_DADOS_Y_MONEDA,   // Dados y moneda
    TX_RED_CLAVE_DEL_WI_FI_Y_CONTRASENA,   // Red, clave del Wi-Fi y contraseña web al azar
    TX_CODIGO_DEL_QR_DE_UN_SOLO_USO,   // Código del QR de un solo uso
    TX_LO_QUE_LLEVAN_LOS_DOS_CODIGOS_QR,   // Lo que llevan los dos códigos QR
    TX_BASE64_CERTIFICADO_GUARDADO_EN,   // Base64 (certificado guardado en la bóveda)
    TX_IDENTIFICACION_DEL_NAVEGADOR,   // Identificación del navegador (Bearer)
    TX_SESION_WEB_5_MIN_SIN_USO,   // Sesión web: 5 min sin uso
    TX_PUNTO_DE_ACCESO_10_MIN_SIN_USO_Y,   // Punto de acceso: 10 min sin uso y 30 como mucho
    TX_HUELLA_DEL_CERTIFICADO,   // Huella del certificado
    TX_WEB_NOTAS,   // Web: notas
    TX_WEB_CONTRASENAS_SIN_REPETIR,   // Web: contraseñas (sin repetir usuario)
    TX_WEB_DESHACER_SI_NO_SE_PUEDE,   // Web: deshacer si no se puede guardar
    TX_CSV_COMILLAS_COMAS_Y_SALTOS_DE,   // CSV: comillas, comas y saltos de línea
    TX_CSV_DE_GOOGLE_IMPORTAR_SIN,   // CSV de Google: importar sin duplicados
    TX_CONTRASENAS_GRUPOS_MIAS_Y_GOOGLE,   // Contraseñas: grupos «Mías» y «Google (CSV)»
    TX_CONTRASENAS_SUGERIR_LA_CREA_EL_T,   // Contraseñas: «Sugerir» (la crea el T-Deck)
    TX_ARCHIVOS_DE_TEXTO_SUBIR_LISTA_Y,   // Archivos de texto: subir, lista y borrar
    TX_BASE_DE_DATOS_VERSION_6,   // Base de datos versión 6
    TX_LISTA_DE_GRABACIONES_PARA_LA_WEB,   // Lista de grabaciones para la web
    TX_ENTRAR_CONTRASENA_WEB_O_CODIGO,   // Entrar: contraseña web o código QR
    TX_LA_PAGINA_NO_GUARDA_NADA_EN_EL,   // La página no guarda nada en el navegador
    TX_CERTIFICADO_P_256_PARA_192_168_4,   // Certificado: P-256 para 192.168.4.1
    TX_GENERADOR_ALEATORIO_CON_LA_RADIO,   // Generador aleatorio con la radio encendida
    TX_APARTAR_TUS_DATOS_Y_PREPARAR_LA,   // Apartar tus datos y preparar la prueba
    TX_ENCENDER_TRANSFERIR_WI_FI_PROPIO,   // Encender Transferir (Wi-Fi propio y HTTPS)
    TX_LA_PAGINA_POR_HTTPS_Y_SIN_CACHE,   // La página, por HTTPS y sin caché
    TX_SIN_ENTRAR_NADA_401,   // Sin entrar: nada (401)
    TX_CONTRASENA_WEB_MAL_CUENTA_Y_HACE,   // Contraseña web mal: cuenta y hace esperar
    TX_CODIGO_QR_ENTRA_UNA_SOLA_VEZ,   // Código QR: entra una sola vez
    TX_CONTRASENA_WEB_BIEN,   // Contraseña web bien
    TX_NOTAS_DESDE_EL_NAVEGADOR,   // Notas desde el navegador
    TX_CONTRASENAS_DESDE_EL_NAVEGADOR,   // Contraseñas desde el navegador
    TX_ARCHIVOS_SUBIR_BAJAR_Y_BORRAR,   // Archivos: subir, bajar y borrar
    TX_IMPORTAR_UN_CSV_DE_GOOGLE_FALSO,   // Importar un CSV de Google (falso)
    TX_DEMASIADO_GRANDE_413,   // Demasiado grande: 413
    TX_REINICIO_SIMULADO_TODO_SIGUE_AHI,   // Reinicio simulado: todo sigue ahí
    TX_SALIR_Y_SESION_CADUCADA,   // Salir y sesión caducada
    TX_LIMITE_DE_FALLOS_SE_PARA,   // Límite de fallos: se para
    TX_OTRA_VEZ_MISMA_HUELLA_CONTRASENA,   // Otra vez: misma huella, contraseña nueva
    TX_BLOQUEAR_EL_T_DECK_CIERRA_LA,   // Bloquear el T-Deck cierra la sesión web
    TX_PILA_DE_LAS_TAREAS_DE_TRANSFERIR,   // Pila de las tareas de Transferir (https)
    TX_CONFIGURACION_HTTP_O_HTTPS,   // Configuración: http o https, guardado cifrado
    TX_ENCENDER_POR_HTTP_LO_DE_POR,   // Encender por http (lo de por defecto)
    TX_LA_PAGINA_POR_HTTP,   // La página por http
    TX_ENTRAR_POR_HTTP_CODIGO_QR_Y,   // Entrar por http (código QR y contraseña)
    TX_ARCHIVOS_GUARDADOS_LISTA_Y,   // Archivos guardados: lista y lector del T-Deck
    TX_APAGAR_NO_QUEDA_NADA_ENCENDIDO,   // Apagar: no queda nada encendido
    TX_DEVOLVER_TUS_DATOS_Y_BORRAR_LA,   // Devolver tus datos y borrar la prueba
    TX_GRABAR_1_5_S_DE_AUDIO_FALSO,   // Grabar 1,5 s de audio falso: cifrado y aviso
    TX_ESCUCHAR_ENTERA_SIN_CORTES_PAUSA,   // Escuchar entera sin cortes, pausa y seguir
    TX_ESCUCHAR_SIN_COPIA_POR_TROZOS_DE,   // Escuchar sin copia (por trozos de la microSD)
    TX_ESCUCHAR_8_S_EMPIEZA_ENSEGUIDA,   // Escuchar 8 s: empieza enseguida, salto y sin cortes
    TX_LA_COPIA_DESCIFRADA_A_CERO_AL,   // La copia descifrada, a cero al salir, bloquear y borrar
    TX_EL_WAV_DE_LA_WEB_CABECERA_Y_CADA,   // El .wav de la web: cabecera y cada muestra
    TX_TECLA_DEL_MICROFONO_EMPIEZA_Y,   // Tecla del micrófono: empieza y para
    TX_POCO_ESPACIO_EN_LA_MICROSD_Y,   // Poco espacio en la microSD y límite
    TX_BLOQUEAR_MIENTRAS_GRABA_SE,   // Bloquear mientras graba: sigue grabando y se cierra al entrar
    TX_CORTE_DE_LUZ_MIENTRAS_GRABA_SE,   // Corte de luz mientras graba: se recupera
    TX_RENOMBRAR_Y_BORRAR_BORRADO,   // Renombrar y borrar (borrado seguro)
    TX_AUTODESTRUCCION_Y_COACCION_LAS,   // Autodestrucción y coacción las borran
    TX_MICROFONO_REGISTROS_DEL_ES7210,   // Micrófono: registros del ES7210 (escribir, leer, ganancia y pareja)
    TX_MICROFONOS_CADA_PAREJA_POR,   // Micrófonos: cada pareja por separado (sin guardar el sonido)
    TX_MICROFONO_BAJA_Y_ALTA_CAMBIAN_EL,   // Micrófono: Baja y Alta cambian el nivel (ruido de la sala)
    TX_MICROFONO_ZUMBIDO_2_S_EN,   // Micrófono: zumbido (2 s en silencio; si hay un tono fijo, filtro)
    TX_MICROFONO_DE_VERDAD_16_KHZ_SIN,   // Micrófono de verdad: 16 kHz, sin cortes, RAM interna
    TX_ALTAVOZ_DE_VERDAD_SIN_CORTES_RAM,   // Altavoz de verdad: sin cortes, RAM interna
    TX_CALCULADORA_2_3_4_1_0_SIN_30,   // Calculadora: 2+3×4, 1/0, sin(30°), historial
    TX_CALCULADORA_ATAJOS_DEL_TECLADO,   // Calculadora: atajos del teclado
    TX_CALCULADORA_HISTORIAL_CIFRADO,   // Calculadora: historial cifrado, releer y borrar
    TX_CALENDARIO_DICIEMBRE_DE_2026_Y,   // Calendario: diciembre de 2026 y festivos
    TX_NOTA_DEL_DIA_GUARDAR_RELEER_Y,   // Nota del día: guardar, releer y borrar
    TX_NOTA_DEL_DIA_BLOQUEO_A_MITAD_DE,   // Nota del día: bloqueo a mitad de escribir
    TX_LUGAR_CON_GPS_DE_MENTIRA_505_KM,   // Lugar con GPS de mentira: 505 km al E
    TX_CODIGO_DE_VERIFICACION_RFC_6238,   // Código de verificación (RFC 6238)
    TX_GENERADOR_CONTRASENA_SIMBOLOS,   // Generador: contraseña, símbolos, frase, fácil de recordar y al gestor
    TX_DADOS_Y_MONEDA_SIN_TRAMPAS,   // Dados y moneda: sin trampas
    TX_TEMPORIZADOR_DE_1_S_AVISO_Y,   // Temporizador de 1 s: aviso y pitidos
    TX_ALTAVOZ_SUELTA_LA_RAM_INTERNA_AL,   // Altavoz: suelta la RAM interna al callar
    TX_SOL_MADRID_EL_5_DE_DICIEMBRE,   // Sol: Madrid el 5 de diciembre
    TX_BATERIA_SIN_ESTORBAR_AL_TRNG,   // Batería (sin estorbar al TRNG)
    TX_ESPACIO_DE_LA_MICROSD,   // Espacio de la microSD
    TX_CREAR_4_NOTAS_CON_EL_EDITOR,   // Crear 4 notas con el editor
    TX_ORDEN_ARBOL_NUBE_NANDU_ZAPATO,   // Orden: árbol, nube, Ñandú, Zapato
    TX_BUSCAR_NANDU_SIN_N_NI_TILDE,   // Buscar «nandu» (sin ñ ni tilde)
    TX_BUSCAR_UNA_PALABRA_DEL_TEXTO,   // Buscar una palabra del texto
    TX_EDITAR_Y_DESCARTAR,   // Editar y «Descartar»
    TX_EDITAR_Y_GUARDAR,   // Editar y «Guardar»
    TX_BORRAR_UNA_NOTA_CON_CONFIRMACION,   // Borrar una nota (con confirmación)
    TX_CONTRASENA_NUEVA_PARA_GOOGLE_COM,   // Contraseña nueva para google.com
    TX_SALE_OCULTA_Y_EL_OJO_LA_ENSENA,   // Sale oculta y el ojo la enseña
    TX_OTRO_USUARIO_2_USUARIOS,   // Otro usuario: «2 usuarios»
    TX_NO_DEJA_REPETIR_EL_MISMO_USUARIO,   // No deja repetir el mismo usuario
    TX_GRUPOS_MIAS_Y_GOOGLE_LISTAS,   // Grupos «Mías» y «Google»: listas, pasar y borrar
    TX_SUGERIR_CONTRASENA_EN_EL_EDITOR,   // «Sugerir contraseña» en el editor
    TX_ESCRIBIR_POR_USB_DESDE_LA,   // Escribir por USB desde la contraseña (ordenador de mentira)
    TX_CAMBIAR_LA_CONTRASENA_EN_LA_WEB,   // Cambiar la contraseña en la web: pendiente, confirmar y descartar
    TX_CONTRASENAS_ANTIGUAS_LAS_5,   // Contraseñas antiguas: las 5 últimas, con el ojo, y borrarlas
    TX_CORTE_DE_LUZ_AL_FINAL_DE_GUARDAR,   // Corte de luz al final de guardar
    TX_CORTE_DE_LUZ_A_MITAD_DE_GUARDAR,   // Corte de luz a mitad de guardar
    TX_BLOQUEO_AUTOMATICO_A_MITAD_DE,   // Bloqueo automático a mitad de escribir
    TX_BASE_DE_DATOS_DANADA_AVISO_ROJO,   // Base de datos dañada: aviso rojo
    TX_ESTRES_DE_MEMORIA_TARDA_UNOS,   // Estrés de memoria (tarda unos segundos)
    TX_SOLO_UN_TECLADO_LO_QUE_VE_EL,   // Solo teclado y ratón: lo que ve el ordenador
    TX_NADIE_PUEDE_REINICIARLO_NI,   // Nadie puede reiniciarlo ni ponerlo en modo descarga por USB
    TX_ESCRIBE_LO_QUE_DEBE_ESPANOL_E,   // Escribe lo que debe (español e inglés)
    TX_NUNCA_PULSA_INTRO_EL_TAB_SOLO,   // Nunca pulsa Intro; el Tab, solo entre usuario y contraseña
    TX_LETRAS_IMPOSIBLES_Y_SIGNOS,   // Letras imposibles y signos dudosos
    TX_BLOQ_MAYUS_DEL_ORDENADOR_SE,   // Bloq Mayús del ordenador: se quita y se vuelve a poner
    TX_CANCELAR_QUITAR_EL_CABLE_Y,   // Cancelar, quitar el cable y ordenador que no responde
    TX_LA_CUENTA_ATRAS_CUALQUIER_TECLA,   // La cuenta atrás: cualquier tecla cancela
    TX_BLOQUEADA_O_SIN_ORDENADOR_NO,   // Bloqueada o sin ordenador: no escribe
    TX_LO_QUE_SE_ESCRIBE_EN_LA_PSRAM_Y,   // Lo que se escribe: en la PSRAM y borrado
    TX_DISTRIBUCION_Y_VELOCIDAD_EN_LA,   // Distribución, velocidad y ritmo en la NVS
    TX_RITMO_NATURAL_PAUSAS_AL_AZAR,   // Ritmo natural: pausas al azar entre teclas
    TX_DIO_ERROR,   // «%s» dio error: %s
    TX_DEBERIA_SER,   // «%s» = %.10g (debería ser %.10g)
    TX_OPERACIONES_EXACTAS,   // %u operaciones exactas
    TX_NO_DIO_ERROR,   // «%s» no dio error
    TX_EXPLICA_ESPERABA,   // «%s» explica «%s» (esperaba «%s»)
    TX_ERRORES_EXPLICADOS_DIVISION_POR,   // %u errores explicados (división por cero, paréntesis…)
    TX_SE_ESCRIBE_DEBERIA_SER,   // %.10g se escribe «%s» (debería ser «%s»)
    TX_CON_COMA_DECIMAL_2_5_0,   // con coma decimal: 2,5 · 0,3333333333 · 1e20
    TX_ANOS_BISIESTOS_MAL_2024_SI_2026,   // años bisiestos mal (2024 sí, 2026 no, 1900 no, 2000 sí, 2100 no)
    TX_DIAS_DE_CADA_MES_MAL,   // días de cada mes mal
    TX_NO_SALE,   // %d-%02d-%02d no sale %s
    TX_N_5_DE_DICIEMBRE_DE_2026,   // 5 de diciembre de 2026: %s
    TX_PASCUA_DE_DEBERIA_SER,   // Pascua de %d: %d/%d (debería ser %d/%d)
    TX_N_8_ANOS_BIEN_2026_5_DE_ABRIL,   // 8 años bien (2026: 5 de abril)
    TX_N_2026_TIENE_FIESTAS_NACIONALES,   // 2026 tiene %d fiestas nacionales (deberían ser 10)
    TX_EL_VIERNES_SANTO_DE_2026_3_DE,   // el Viernes Santo de 2026 (3 de abril) no sale
    TX_SALE_FESTIVO_UN_DIA_QUE_NO_LO_ES,   // sale festivo un día que no lo es
    TX_FALTAN_EL_6_O_EL_8_DE_DICIEMBRE,   // faltan el 6 o el 8 de diciembre
    TX_N_10_EN_2026_CON_EL_VIERNES_SANTO,   // 10 en 2026, con el Viernes Santo el 3 de abril
    TX_N_31_12_2026_1_DIA,   // 31-12-2026 + 1 día = %d-%d-%d
    TX_N_28_02_2024_1_DIA_NO_ES_EL_29,   // 28-02-2024 + 1 día no es el 29
    TX_N_01_03_2026_1_DIA_NO_ES_EL_28_DE,   // 01-03-2026 - 1 día no es el 28 de febrero
    TX_LA_FECHA_GUARDADA_AAAAMMDD_NO,   // la fecha guardada (AAAAMMDD) no vuelve igual
    TX_ACEPTA_FECHAS_QUE_NO_EXISTEN_30,   // acepta fechas que no existen (30 de febrero)
    TX_CAMBIOS_DE_MES_Y_DE_ANO,   // cambios de mes y de año, bisiestos y fechas imposibles
    TX_MADRID_BARCELONA,   // Madrid-Barcelona
    TX_MADRID_SEVILLA,   // Madrid-Sevilla
    TX_MADRID_BILBAO,   // Madrid-Bilbao
    TX_N_100_M_AL_NORTE,   // 100 m al norte
    TX_KM_DEBERIA_SER,   // %s: %.3f km (debería ser %.3f)
    TX_RUMBO_DEBERIA_SER,   // %s: rumbo %.2f° (debería ser %.2f°)
    TX_DIRECCION_DEBERIA_SER,   // %s: dirección %s (debería ser %s)
    TX_MADRID_BARCELONA_505_1_KM_HACIA,   // Madrid-Barcelona 505,1 km hacia el E (75,75°)
    TX_NO_LEE_40_4168,   // no lee «40,4168»
    TX_NO_LEE_3_7038_O,   // no lee «3,7038 O»
    TX_NO_LEE_3_7038,   // no lee «-3.7038»
    TX_NO_LEE_40_4_N,   // no lee «40.4 N»
    TX_NO_LEE_33_9_S,   // no lee «33,9° S»
    TX_ACEPTA_UNA_COORDENADA_IMPOSIBLE,   // acepta una coordenada imposible (95° o «40 E» como latitud)
    TX_COORDENADAS_ESCRITAS,   // coordenadas escritas «%s»
    TX_M_SE_ESCRIBE_DEBERIA_SER,   // %.1f m se escribe «%s» (debería ser «%s»)
    TX_N_40_41680_N_3_70380_O_12_3_KM,   // 40,41680° N  3,70380° O · 12,3 km
    TX_NO_SE_PUDO_GENERAR_TRNG,   // no se pudo generar (¿TRNG?)
    TX_SALIO_UNA_DE_CARACTERES,   // salió una de %u caracteres
    TX_LE_FALTA_UN_JUEGO_DE_CARACTERES,   // le falta un juego de caracteres
    TX_LLEVA_UN_CARACTER_QUE_NO_ES_DE,   // lleva un carácter que no es de los juegos
    TX_SALIERON_DOS_IGUALES,   // ¡salieron dos iguales!
    TX_NO_SE_PUDO_GENERAR_SIN_PARECIDOS,   // no se pudo generar sin parecidos
    TX_SIN_PARECIDOS_DEJA_0_O_O_1_L_O_I,   // «sin parecidos» deja 0, O, o, 1, l o I
    TX_NO_RESPETA_LOS_LARGOS_DE_8_Y_64,   // no respeta los largos de 8 y 64
    TX_ACEPTA_UN_LARGO_O_UNOS_JUEGOS,   // acepta un largo o unos juegos imposibles
    TX_BITS_DE_20_CARACTERES,   // bits de 20 caracteres: %.1f
    TX_N_200_DISTINTAS_CON_TODOS_LOS,   // 200 distintas, con todos los juegos; 20 caracteres = %.0f bits
    TX_CON_SALIO_UNA_QUE_NO_VALE_LARGO,   // con «- _» salió una que no vale (largo %u, o le falta un tipo)
    TX_NO_SE_PUDO_GENERAR_SIN_SIMBOLOS,   // no se pudo generar sin símbolos
    TX_NINGUNO_O_SIN_ABC_DEJA_OTRA_COSA,   // «Ninguno» o «sin ABC» deja otra cosa
    TX_NO_SE_PUDO_GENERAR_CON_LOS_MIOS,   // no se pudo generar con «Los míos»
    TX_CON_LOS_MIOS_SALIO_OTRO_SIMBOLO,   // con «Los míos» = !? salió otro símbolo
    TX_LOS_MIOS_NO_SE_LIMPIA_BIEN,   // «Los míos» no se limpia bien: «%s» (debería ser «-_!»)
    TX_LOS_MIOS_SIN_NINGUN_SIMBOLO,   // «Los míos» sin ningún símbolo válido no avisa
    TX_BITS_DE_16_CARACTERES_CON_Y,   // bits de 16 caracteres con - y _: %.1f
    TX_UN_LARGO_DE_3_NO_SE_ARREGLA_A_8,   // un largo de 3 no se arregla a 8
    TX_NO_SE_PUDO_GENERAR_LA_FRASE,   // no se pudo generar la frase
    TX_LA_FRASE_DE_4_PALABRAS_NO_TIENE,   // la frase de 4 palabras no tiene 3 puntos
    TX_SIN_SIMBOLOS_Y_LOS_MIOS_SOLO_LO,   // «- _», sin símbolos y «Los míos» (!?): solo lo elegido; 16 con - y ...
    TX_LA_LISTA_SOLO_TIENE_PALABRAS,   // la lista solo tiene %u palabras
    TX_NO_TIENE_DE_3_A_9_LETRAS,   // «%s» no tiene de 3 a 9 letras
    TX_LLEVA_ALGO_QUE_NO_ES_A_Z,   // «%s» lleva algo que no es a-z
    TX_LISTA_DESORDENADA_O_REPETIDA_EN,   // lista desordenada o repetida en «%s»
    TX_NO_ESTA_EN_LA_LISTA,   // «%s» no está en la lista
    TX_SALIERON_PALABRAS_DEBERIAN_SER_6,   // salieron %d palabras (deberían ser 6)
    TX_NO_SE_PUDO_GENERAR_CON,   // no se pudo generar con mayúsculas y número
    TX_CON_MAYUSCULAS_Y_NUMERO_SALIO,   // con mayúsculas y número salió «%s»
    TX_DICE_QUE_CABE_EN_UN_SITIO,   // dice que cabe en un sitio demasiado pequeño
    TX_PALABRAS_6_PALABRAS_BITS,   // %u palabras; 6 palabras = %.0f bits
    TX_LA_LISTA_TIENE_PALABRAS_DEBEN,   // la lista tiene %u palabras (deben ser 2048: 11 bits cada una)
    TX_SOLO_BITS_DEBEN_SER_60_O_MAS,   // solo %.1f bits (deben ser 60 o más)
    TX_BITS_MAL_CALCULADOS,   // bits mal calculados: %.2f
    TX_NO_SALE_COMO_CABALLO_PUERTA_NUBE,   // no sale como Caballo.Puerta.Nube.Lento.Mar.27
    TX_LLEVA_ALGO_QUE_NO_ES_LETRA_CIFRA,   // lleva algo que no es letra, cifra o punto
    TX_CON_EL_MODO_FACIL_NO_SALE_IGUAL,   // con el modo «fácil» no sale igual
    TX_EL_MODO_FACIL_DA_OTROS_BITS,   // el modo «fácil» da otros bits
    TX_UN_MODO_DESCONOCIDO_NO_SE,   // un modo desconocido no se arregla
    TX_NO_DA_POR_BUENA_CABALLO_PUERTA,   // no da por buena Caballo.Puerta.Nube.Lento.Mar.27
    TX_NO_DA_POR_BUENA_HORSE_DOOR,   // no da por buena «Horse.Door.Cloud.Slow.Sea.27» (palabras de la list...
    TX_LAS_FRASES_NO_USAN_LA_LISTA_DEL,   // las frases no usan la lista de palabras del idioma elegido
    TX_DA_POR_BUENA,   // da por buena «%s»
    TX_N_2048_PALABRAS_5_CON_MAYUSCULA,   // 2048 palabras; 5 con mayúscula, puntos y 2 cifras = %.1f bits; solo...
    TX_EL_TRNG_NO_RESPONDE_O_SE_SALE,   // el TRNG no responde o se sale del rango
    TX_REPARTO_DESIGUAL_EN_0_DOS_VECES,   // reparto desigual en [0, %lu) dos veces seguidas: chi² = %.1f (límit...
    TX_HOTP_RFC_4226_CONTADOR,   // HOTP (RFC 4226) contador %u: %06lu
    TX_NO_SE_PUDO_CALCULAR_HMAC,   // no se pudo calcular (HMAC)
    TX_TOTP_RFC_6238_EN_T,   // TOTP (RFC 6238) en t = %llu: %08lu %08lu %08lu
    TX_HOTP_10_DE_10_Y_TOTP_18_DE_18,   // HOTP 10 de 10 y TOTP 18 de 18 (SHA-1, SHA-256 y SHA-512)
    TX_BASE32_NO_DA,   // base32 «%s» no da «%s»
    TX_ACEPTA_UN_BASE32_QUE_NO_VALE_1_0,   // acepta un base32 que no vale (1, 0 o algo tras el =)
    TX_COMPRUEBA_MAL_LOS_SECRETOS_AL,   // comprueba mal los secretos (al menos 80 bits)
    TX_RFC_4648_CON_MINUSCULAS_Y,   // RFC 4648, con minúsculas y espacios; secretos de 80 bits o más
    TX_PARADO_SIGUE_CONTANDO_MS,   // parado sigue contando: %lu ms
    TX_VUELTAS_O_TIEMPO_MAL_MS,   // vueltas o tiempo mal (%lu ms)
    TX_REINICIAR_NO_LO_DEJA_A_CERO,   // reiniciar no lo deja a cero
    TX_N_65_4_S_SE_ESCRIBE,   // 65,4 s se escribe «%s»
    TX_N_1_H_2_MIN_3_S_SE_ESCRIBE,   // 1 h 2 min 3 s se escribe «%s»
    TX_MARCHA_PAUSA_VUELTAS_Y_01_05_4,   // marcha, pausa, vueltas y «01:05,4»
    TX_CUENTA_ATRAS_MAL,   // cuenta atrás mal
    TX_EN_PAUSA_SIGUE_BAJANDO,   // en pausa sigue bajando
    TX_SUENA_ANTES_DE_TIEMPO,   // suena antes de tiempo
    TX_NO_SUENA_AL_LLEGAR_A_CERO,   // no suena al llegar a cero
    TX_AVISA_DOS_VECES,   // avisa dos veces
    TX_REINICIAR_NO_VUELVE_A_5_S,   // reiniciar no vuelve a 5 s
    TX_FALLA_AL_DAR_LA_VUELTA_MILLIS,   // falla al dar la vuelta millis()
    TX_CUENTA_ATRAS_PAUSA_Y_UN_SOLO,   // cuenta atrás, pausa y un solo aviso al llegar a cero
    TX_MADRID_21_JUN,   // Madrid 21-jun
    TX_MADRID_21_DIC,   // Madrid 21-dic
    TX_MADRID_5_DIC,   // Madrid 5-dic
    TX_ECUADOR_20_MAR,   // Ecuador 20-mar
    TX_SIDNEY_15_ENE,   // Sídney 15-ene
    TX_NO_SALE_EL_SOL,   // %s: no sale el sol
    TX_SALIDA_Y_PUESTA_MIN_UTC_DEBERIAN,   // %s: salida %.1f y puesta %.1f min UTC (deberían ser %.1f y %.1f)
    TX_TROMS_EN_DICIEMBRE_FALTA_LA,   // Tromsø en diciembre: falta la noche polar
    TX_TROMS_EN_JUNIO_FALTA_EL_SOL_DE,   // Tromsø en junio: falta el sol de medianoche
    TX_MADRID_21_JUN_6_45_Y_21_49_HORA,   // Madrid 21-jun: 6:45 y 21:49 (hora de verano); noche polar y sol de ...
    TX_PORCENTAJE_DE_BATERIA_MAL_4_2_V,   // porcentaje de batería mal (4,2 V = 100 %%, 3,8 V = 40 %%, 3,27 V = ...
    TX_EL_PORCENTAJE_BAJA_AL_SUBIR_LA,   // el porcentaje baja al subir la tensión
    TX_BYTES_SE_ESCRIBEN_DEBERIA_SER,   // %llu bytes se escriben «%s» (debería ser «%s»)
    TX_BATERIA_3_7_V_30_TARJETA_29_7_GB,   // batería: 3,8 V = 40 %%; tarjeta: «29,7 GB»
    TX_UN_DADO_DE_6_DIO,   // un dado de 6 dio %lu
    TX_DADO_CARGADO_DOS_VECES_SEGUIDAS,   // dado cargado dos veces seguidas: chi² = %.1f (límite 20,5)
    TX_UN_DADO_DE_DIO,   // un dado de %lu dio %lu
    TX_LA_MONEDA_NO_RESPONDE_TRNG,   // la moneda no responde (TRNG)
    TX_MONEDA_TRUCADA_DOS_VECES,   // moneda trucada dos veces seguidas: %d caras de 4000
    TX_N_6000_DADOS_CHI_Y_CARAS_DE_4000,   // 6000 dados (chi² %.1f) y %d caras de 4000
    TX_SIN_MEMORIA,   // sin memoria
    TX_NO_SE_PUDO_CREAR,   // no se pudo crear %s
    TX_NO_SE_PUDO_ESCRIBIR_BYTES,   // no se pudo escribir %u bytes
    TX_BYTES_OCUPAN_DEBERIAN,   // %u bytes ocupan %ld (deberían %llu)
    TX_BYTES_NO_VUELVEN_IGUALES,   // %u bytes no vuelven iguales (%llu)
    TX_TAMANOS_DE_0_A_3_BLOQUES_Y_PICO,   // %u tamaños (de 0 a 3 bloques y pico): cifrado por bloques de %u B y...
    TX_NO_SE_PUDO_ESCRIBIR,   // no se pudo escribir
    TX_SE_VE_AUDIO_SIN_CIFRAR_EN_LA,   // se ve audio sin cifrar en la tarjeta
    TX_DOS_ARCHIVOS_CON_EL_MISMO_AUDIO,   // dos archivos con el mismo audio salen iguales (¿nonce repetido?)
    TX_NI_UN_TROZO_DEL_AUDIO_EN_CLARO,   // ni un trozo del audio en claro; el mismo audio dos veces sale disti...
    TX_NO_SE_PUDO_LEER,   // no se pudo leer
    TX_UN_BIT_CAMBIADO_EN_UN_BLOQUE,   // un bit cambiado en un bloque
    TX_LA_CABECERA_CAMBIADA_TIPO,   // la cabecera cambiada (tipo)
    TX_LA_SAL_CAMBIADA,   // la sal cambiada
    TX_DOS_BLOQUES_CAMBIADOS_DE_SITIO,   // dos bloques cambiados de sitio
    TX_SIN_EL_ULTIMO_BLOQUE_CORTADO,   // sin el último bloque (cortado)
    TX_SIN_LOS_DOS_ULTIMOS_BLOQUES,   // sin los dos últimos bloques
    TX_UN_BLOQUE_REPETIDO_DE_MAS,   // un bloque repetido de más
    TX_OTRA_DEK_OTRA_BOVEDA,   // otra DEK (otra bóveda)
    TX_CORTADO_A_MITAD_DE_UN_BLOQUE,   // cortado a mitad de un bloque
    TX_NO_SE_PUDO_ESCRIBIR_LA_COPIA,   // no se pudo escribir la copia
    TX_SE_ACEPTO,   // se aceptó: %s
    TX_N_9_MANIPULACIONES_RECHAZADAS_BIT,   // 9 manipulaciones rechazadas (bit cambiado, cabecera, sal, bloques d...
    TX_NO_SE_PUDO_ESCRIBIR_A,   // no se pudo escribir (a)
    TX_A_MEDIAS_RESULTADO_BYTES,   // a medias: resultado %d, %llu bytes
    TX_A_MEDIAS_TRAS_CERRARLO_NO_SE_LEE,   // a medias: tras cerrarlo no se lee entero (%llu, marca %u)
    TX_RECUPERAR_DOS_VECES_CAMBIA_EL,   // recuperar dos veces cambia el archivo (%d)
    TX_NO_SE_PUDO_ESCRIBIR_C,   // no se pudo escribir (c)
    TX_ENTRE_BLOQUES,   // entre bloques: %d, %llu
    TX_NO_SE_PUDO_ESCRIBIR_D,   // no se pudo escribir (d)
    TX_COMPLETO,   // completo: %d, %llu
    TX_NO_SE_PUDO_ESCRIBIR_E,   // no se pudo escribir (e)
    TX_NO_SE_PUDO_DANAR_E,   // no se pudo dañar (e)
    TX_BLOQUE_DANADO,   // bloque dañado: %d, %llu
    TX_NO_SE_PUDO_ESCRIBIR_F,   // no se pudo escribir (f)
    TX_MEDIA_CABECERA,   // media cabecera: %d
    TX_SIN_ARCHIVO,   // sin archivo: %d
    TX_NO_SE_PUDO_ESCRIBIR_H,   // no se pudo escribir (h)
    TX_DE_OTRA_BOVEDA,   // de otra bóveda: %d, %llu
    TX_A_MEDIAS_ENTRE_BLOQUES_COMPLETO,   // a medias, entre bloques, completo, bloque dañado, sin cabecera, sin...
    TX_NO_SE_PUDO_SOBRESCRIBIR,   // no se pudo sobrescribir (%u %%)
    TX_TRAS_SOBRESCRIBIR_NO_TODO_ES,   // tras sobrescribir no todo es cero (o cambió de tamaño)
    TX_SOBRE_FALLA_NO_REPITE,   // si la tarjeta falla una vez al sobrescribir uno largo, no repite es...
    TX_SOBRE_FALLA_SIEMPRE,   // con la tarjeta fallando siempre al sobrescribir, no lo dice o no bo...
    TX_NO_SE_PUDO_ESCRIBIR_2,   // no se pudo escribir (2)
    TX_EL_BORRADO_SEGURO_NO_LO_QUITA,   // el borrado seguro no lo quita
    TX_BORRAR_LO_QUE_YA_NO_ESTA_DEBERIA,   // borrar lo que ya no está debería valer
    TX_TOCA_ALGO_FUERA_DE_CARPETA,   // toca algo fuera de /carpeta_segura
    TX_BYTES_SOBRESCRITOS_CON_CEROS,   // %ld bytes sobrescritos con ceros (comprobado) y borrado; fuera de /...
    TX_N_1_S_DE_AUDIO_EL_BYTE_ES_DEBERIA,   // 1 s de audio: el byte %u es %02X (debería %02X)
    TX_N_2_H_TAMANOS_MAL,   // 2 h: tamaños mal (%u, %u)
    TX_RIFF_WAVE_PCM_16_BITS_MONO_16,   // RIFF/WAVE PCM 16 bits mono 16 kHz, byte a byte; 2 h = %u bytes
    TX_NO_SE_ABRE_BYTES,   // no se abre (%u bytes)
    TX_EL_WAV_NO_SALE_BIEN_TROZOS_BYTES,   // el .wav no sale bien (%d trozos, %llu bytes, error %d)
    TX_NO_SE_PUDO_ALTERAR,   // no se pudo alterar
    TX_CON_UN_BLOQUE_ALTERADO_NO_SE,   // con un bloque alterado no se para a tiempo (%d trozos)
    TX_ABRE_UNA_QUE_NO_EXISTE,   // abre una que no existe
    TX_CABECERA_Y_3_BLOQUES_DESCIFRADOS,   // cabecera y 3 bloques descifrados de uno en uno, byte a byte; con un...
    TX_EL_LIMITE_NO_ES_DE_2_HORAS,   // el límite no es de 2 horas (o la copia para oír enseguida no es de ...
    TX_CON_BYTES_LIBRES_S_DEBERIAN,   // con %llu bytes libres: %u s (deberían %u)
    TX_LAS_ETIQUETAS_OCUPAN_MAS_DE_LO,   // las etiquetas ocupan más de lo calculado
    TX_N_1_59_SALE,   // 1:59 sale «%s»
    TX_N_2_00_SALE,   // 2:00 sale «%s»
    TX_N_2_00_00_SALE,   // 2:00:00 sale «%s»
    TX_N_5_00_SALE,   // 5:00 sale «%s»
    TX_DURACIONES_MAL,   // duraciones mal
    TX_N_2_H_COMO_MUCHO_BYTES_CON_POCO,   // 2 h como mucho (%u bytes); con poco espacio, solo lo que quepa deja...
    TX_LA_CONTINUA_NO_SE_QUITA_QUEDA,   // la continua no se quita (queda %u)
    TX_UN_SOLO_CANAL_PICO,   // un solo canal: pico %u
    TX_SATURADO_DEBERIA_32767,   // saturado: %d (debería 32767)
    TX_AL_SATURAR_DA_LA_VUELTA_MUESTRA,   // al saturar da la vuelta (muestra %d = %d)
    TX_EL_VOLUMEN_NO_SUBE,   // el volumen %u no sube
    TX_VOLUMEN_0_NO_ES_SILENCIO,   // volumen 0 no es silencio
    TX_VOLUMEN_MAXIMO_MAL,   // volumen máximo mal
    TX_EN_EL_MISMO_BUFER_MAL,   // en el mismo búfer, mal
    TX_SENSIBILIDADES_DEL_MICROFONO_MAL,   // sensibilidades del micrófono mal
    TX_SIN_CONTINUA_UN_CANAL_O_LOS_DOS,   // sin continua, un canal o los dos, sin salirse de 16 bits; volumen d...
    TX_UN_TONO_DE_HZ_10000_SALE_CON,   // un tono de %.0f Hz (10000) sale con %d (debería estar entre %d y %d)
    TX_N_10_HZ_50_HZ_100_HZ_150_HZ_1_KHZ,   // 10 Hz → %d, 50 Hz → %d, 100 Hz → %d, 150 Hz → %d, 1 kHz → %d (de 10...
    TX_UN_TONO_DE_HZ_CON_SU_MUESCA_SALE,   // un tono de %.0f Hz con su muesca sale con %d (sin ella, %d): no se ...
    TX_LA_MUESCA_DE_HZ_BAJA_UN_TONO_DE,   // la muesca de %.0f Hz baja un tono de %.0f Hz %.1f dB (debería menos...
    TX_CON_DOS_MUESCAS_1000_Y_3000_HZ,   // con dos muescas (1000 y 3000 Hz) alguna no quita su tono
    TX_SIN_MUESCA_0_100_U_8000_HZ_EL,   // sin muesca (0, 100 u 8000 Hz) el tono de %.0f Hz cambia
    TX_N_200_1000_2500_Y_6000_HZ_SU_TONO,   // 200, 1000, 2500 y 6000 Hz: su tono (10000) queda en %d o menos; a u...
    TX_NO_CALCULA_EL_ESPECTRO,   // no calcula el espectro
    TX_CON_SOLO_RUIDO_VE_UN_TONO,   // con solo ruido ve un tono
    TX_NO_HALLA_UN_TONO_FIJO_DE_1234_5,   // no halla un tono fijo de 1234,5 Hz
    TX_HALLA_HZ_DB,   //  (halla %.1f Hz, %.1f dB)
    TX_SU_MUESCA_NO_LO_QUITA,   // su muesca no lo quita
    TX_SOBRESALE_DB_ANTES,   //  (sobresale %.1f dB; antes %.1f)
    TX_CON_DOS_TONOS_700_Y_4321_HZ_NO,   // con dos tonos (700 y 4321 Hz) no los halla bien
    TX_HALLA_Y_HZ,   //  (halla %u: %.0f y %.0f Hz)
    TX_UN_TONO_QUE_NO_SIGUE_SOLO_1_S,   // un tono que no sigue (solo 1 s) cuenta como zumbido
    TX_SOLO_RUIDO_NADA_1234_5_HZ_LO,   // solo ruido: nada; 1234,5 Hz: lo halla en %.1f Hz (sobresale %.0f dB...
    TX_SIN_DATOS_DEBERIA_DAR_0,   // sin datos debería dar 0
    TX_VOZ_FLOJA_CON_GOLPES_NIVEL,   // voz floja con golpes: nivel %u (debería ~1020-1300)
    TX_NIVEL_GANANCIA_DEBERIA,   // nivel %u: ganancia %u (debería %u)
    TX_LA_GANANCIA_NO_SE_APLICA_BIEN,   // la ganancia no se aplica bien
    TX_VOZ_FLOJA_NIVEL_GANANCIA_COMO,   // voz floja → nivel %u, ganancia ×%u (como mucho ×8, nunca baja); los...
    TX_ACEPTA_UNA_COPIA_VACIA,   // acepta una copia vacía
    TX_ACEPTA_UNA_DE_MAS_DE_2_MIN,   // la copia acepta una de más de 2 min
    TX_NO_SE_PREPARA,   // no se prepara
    TX_BLOQUES_MAL,   // bloques mal
    TX_AL_EMPEZAR_NO_ESTA_NADA,   // al empezar no está nada
    TX_NO_DESCIFRA_PRIMERO_LO_QUE_VA_A,   // no descifra primero lo que va a sonar
    TX_NO_SE_DA_POR_ENTERA,   // no se da por entera
    TX_ENTERA_NO_SE_PUEDE_OIR_DE_UN,   // entera: no se puede oír de un tirón
    TX_EL_FINAL_MAL,   // el final, mal
    TX_NO_RESPETA_EL_MAXIMO,   // no respeta el máximo
    TX_PASA_POR_ENCIMA_DE_UN_BLOQUE_SIN,   // pasa por encima de un bloque sin descifrar
    TX_DA_SONIDO_DE_UN_BLOQUE_SIN,   // da sonido de un bloque sin descifrar
    TX_AL_FINAL_NO_VUELVE_A_POR_LO_QUE,   // al final no vuelve a por lo que falta
    TX_CON_UN_MULTIPLO_DEL_BLOQUE_EL,   // con un múltiplo del bloque, el último vacío no cuenta
    TX_PRIMERO_EL_BLOQUE_QUE_SUENA_Y,   // primero el bloque que suena y los siguientes, luego los de antes; s...
    TX_SIN_MEMORIA_PARA_LA_COPIA,   // sin memoria para la copia
    TX_NO_TERMINA_DE_LLENARSE_BLOQUES,   // no termina de llenarse (%d, %u bloques)
    TX_LO_DESCIFRADO_EN_LA_COPIA_NO_ES,   // lo descifrado en la copia no es el audio que se grabó
    TX_CON_UN_BLOQUE_ALTERADO_NO_SE_2,   // con un bloque alterado no se para ahí (%d, %d pasos)
    TX_LLENA_UNA_COPIA_DE_OTRO_TAMANO,   // llena una copia de otro tamaño
    TX_N_6_BLOQUES_EN_ORDEN_3_4_5_0_1_2,   // 6 bloques en orden 3-4-5-0-1-2 (primero lo que suena), cada byte bi...
    TX_EL_BLOQUE_NO_SE_PUDO_ESCRIBIR_NI,   // el bloque %lu no se pudo escribir ni a la 2.ª vez: la tarjeta falla...
    TX_NO_SE_PUDO_CERRAR_EL_ARCHIVO,   // no se pudo cerrar el archivo (sincronizar)
    TX_NO_SE_PUDO_LEER_POR_TROZOS,   // no se pudo leer por trozos
    TX_BYTES_LEIDOS_NO_SON_LOS_ESCRITOS,   // %lu bytes leídos no son los escritos
    TX_AL_FINAL_DEL_ARCHIVO_LEE_DE_MAS,   // al final del archivo lee de más o de menos
    TX_ESCRIBIR_EN_MEDIO_O_RECORTAR_NO,   // escribir en medio o recortar no sale bien
    TX_LEE_A_KB_S_HACEN_FALTA_200_PARA,   // lee a %lu KB/s (hacen falta 200 para escuchar sin tirones)
    TX_ESCRIBE_A_KB_S_HACEN_FALTA_40,   // escribe a %lu KB/s (hacen falta 40 para grabar)
    TX_N_256_KB_POR_BLOQUES_DE_8_KB_LEE_A,   // 256 KB por bloques de 8 KB: lee a %lu KB/s y escribe a %lu KB/s; ca...
    TX_UN_FALLO_PUNTUAL_DE_LA_TARJETA_A,   //  (un fallo puntual de la tarjeta: a la 2.ª, bien)
    TX_N_256_KB_POR_BLOQUES_DE_8_KB_EN,   // 256 KB por bloques de 8 KB, en desorden: cada byte en su sitio; fin...
    TX_UN_FALLO_PUNTUAL_A_LA_2_BIEN,   //  (un fallo puntual: a la 2.ª, bien)
    TX_CON_UN_FALLO_A_MEDIAS_REPETIDAS,   // con un fallo a medias %s (repetidas %lu, %lu bytes, %lu mal)
    TX_EL_ARCHIVO_NO_QUEDA_EXACTO,   // el archivo no queda exacto
    TX_CON_DOS_FALLOS_SEGUIDOS_NO_AVISA,   // con dos fallos seguidos no avisa del error
    TX_TRAS_DOS_FALLOS_SEGUIDOS_SE,   // tras dos fallos seguidos se pierde lo de antes (quedan %ld bytes)
    TX_FALLOS_SIMULADOS_UNO_A_MEDIAS_SE,   // fallos simulados: uno a medias se repite (archivo exacto); dos segu...
    TX_ACEPTA_UNA_CAPACIDAD_QUE_NO_ES,   // acepta una capacidad que no es potencia de 2
    TX_MAS_LLENO_QUE_SU_CAPACIDAD,   // más lleno que su capacidad
    TX_SALE_DESORDENADO_EN_LA_VUELTA,   // sale desordenado en la vuelta %d
    TX_LLENO_ACEPTA_DE_MAS,   // lleno: acepta de más
    TX_VACIO_DA_DE_MAS,   // vacío: da de más
    TX_BYTES_EN_ORDEN_CON_LA_VUELTA_DE,   // %u bytes en orden, con la vuelta de los contadores; lleno y vacío
    TX_CON_HORA,   // con hora: «%s»
    TX_SIN_HORA,   // sin hora: «%s»
    TX_EL_INDICE_DE_GRABACIONES_NO,   // el índice de grabaciones no vuelve igual
    TX_UNA_GRABACION_DE_ANTES_SIN_NIVEL,   // una grabación de antes (sin nivel) no se lee bien
    TX_GRABACION_7_DIC_18_05_O,   // «Grabación 7 dic 18:05» o «Grabación 3» sin hora; el índice cifrado...
    TX_NO_SE_PUDO_BORRAR_2,   // no se pudo borrar %s
    TX_CARPETA_DE_PRUEBA_BORRADA,   // carpeta de prueba borrada
    TX_NOMBRE_DE_LA_RED,   // nombre de la red: «%s»
    TX_CLAVE_DEL_WI_FI_MAL_FORMADA,   // clave del Wi-Fi mal formada
    TX_CONTRASENA_WEB_MAL_FORMADA,   // contraseña web mal formada
    TX_NO_ACEPTA,   // no acepta «%s»
    TX_N_0_1_8_NO_VALEN_POR_O_L_B,   // 0/1/8 no valen por o/l/b
    TX_ACEPTA,   // acepta «%s»
    TX_RED_WI_FI_WPA2_100_BITS_Y,   // red, clave del Wi-Fi (5 palabras, 61 bits) y contraseña web (80 bit...
    TX_CODIGO_2,   // código: «%s»
    TX_CODIGO_TODO_UNOS,   // código (todo unos): «%s»
    TX_EL_GENERADOR_ALEATORIO_NO,   // el generador aleatorio no responde
    TX_IDA_Y_VUELTA_MAL,   // ida y vuelta mal
    TX_ACEPTA_BITS_DE_RELLENO,   // acepta bits de relleno
    TX_ACEPTA_UN_CODIGO_MAL_ESCRITO,   // acepta un código mal escrito
    TX_N_128_BITS_EN_26_LETRAS_IDA_Y,   // 128 bits en 26 letras, ida y vuelta (50 al azar)
    TX_QR_DEL_WI_FI,   // QR del Wi-Fi: «%s»
    TX_QR_DEL_WI_FI_NO_ESCAPA,   // QR del Wi-Fi: no escapa ; , : " \·
    TX_LA_CLAVE_MAS_LARGA_NO_CABE_QR,   // la clave del Wi-Fi más larga no cabe en el QR
    TX_NO_AVISA_SI_NO_CABE,   // no avisa si no cabe
    TX_QR_DE_LA_PAGINA_HTTPS,   // QR de la página (https): «%s»
    TX_QR_DE_LA_PAGINA_HTTP,   // QR de la página (http): «%s»
    TX_LA_DIRECCION_PARA_ESCRIBIR_A,   // la dirección para escribir a mano no es la buena
    TX_WI_FI_Y_PAGINA_CARACTERES_CON,   // Wi-Fi %u y página %u caracteres con http (uno más con https; el cód...
    TX_NO_VUELVE,   // «%s» no vuelve
    TX_N_500_BYTES_AL_AZAR_NO_VUELVEN,   // 500 bytes al azar no vuelven igual
    TX_LOS_7_VECTORES_DE_LA_RFC_4648_Y,   // los 7 vectores de la RFC 4648 y 500 bytes al azar
    TX_NO_LEE_UNA_CABECERA_BUENA,   // no lee una cabecera buena
    TX_NO_ADMITE_ESPACIOS,   // no admite espacios
    TX_N_128_BITS_EN_HEXADECIMAL_NADA_DE,   // 128 bits en hexadecimal; nada de cookies (sin CSRF)
    TX_SIN_ABRIR_NO_DA_NINGUNA,   // sin abrir no da «ninguna»
    TX_ACEPTA_OTRO_CODIGO,   // acepta otro código
    TX_CADUCA_ANTES_DE_5_MIN,   // caduca antes de 5 min
    TX_USARLA_NO_RENUEVA_LOS_5_MIN,   // usarla no renueva los 5 min
    TX_CADUCA_ANTES_RENOVADA,   // caduca antes (renovada)
    TX_NO_CADUCA_A_LOS_5_MIN,   // no caduca a los 5 min
    TX_TRAS_CADUCAR_SIGUE_ABIERTA,   // tras caducar sigue abierta
    TX_EL_CODIGO_NO_SE_BORRA_AL_CADUCAR,   // el código no se borra al caducar
    TX_SALIR_NO_LA_CIERRA,   // «Salir» no la cierra
    TX_N_5_MIN_SIN_USO_CADA_PETICION_LOS,   // 5 min sin uso (cada petición los renueva) y también cuando millis()...
    TX_SE_APAGA_ANTES_DE_10_MIN,   // se apaga antes de 10 min
    TX_NO_SE_APAGA_A_LOS_10_MIN_SIN_USO,   // no se apaga a los 10 min sin uso
    TX_SE_APAGA_ANTES_DE_30_MIN,   // se apaga antes de 30 min
    TX_PASA_DE_30_MIN,   // pasa de 30 min
    TX_TIEMPO_QUE_QUEDA_AL_EMPEZAR,   // tiempo que queda (al empezar)
    TX_TIEMPO_QUE_QUEDA_AL_FINAL,   // tiempo que queda (al final)
    TX_N_10_MIN_SIN_USO_Y_30_MIN_COMO,   // 10 min sin uso y 30 min como mucho (también cuando millis() da la v...
    TX_EN_4_LINEAS_SALTOS,   // en 4 líneas: %d saltos
    TX_SHA_256_EN_32_PARES_AB_CD_COMO,   // SHA-256 en 32 pares AB:CD como la enseña el navegador (4 líneas en ...
    TX_CREAR,   // crear: %d
    TX_LISTA,   // lista: %d
    TX_LISTA_MAL_ORDEN_O_COLORES,   // lista mal (orden o colores)
    TX_LA_LISTA_LLEVA_EL_TEXTO_ENTERO,   // la lista lleva el texto entero
    TX_VER,   // ver: %d
    TX_ACEPTA_UNA_NOTA_VACIA,   // acepta una nota vacía
    TX_ACEPTA_4001_LETRAS,   // acepta 4001 letras (%d)
    TX_JSON_ROTO,   // JSON roto: %d
    TX_CAMBIA_UNA_QUE_NO_EXISTE,   // cambia una que no existe
    TX_VER_INEXISTENTE,   // ver inexistente
    TX_CAMBIAR,   // cambiar: %d
    TX_EL_CAMBIO_NO_QUEDA_O_EL_COLOR_9,   // el cambio no queda (o el color 9 se acepta)
    TX_BORRAR_2,   // borrar: %d
    TX_RUTA_INEXISTENTE,   // ruta inexistente: %d
    TX_CREAR_LISTA_EN_ORDEN_Y_SIN_EL,   // crear, lista (en orden y sin el texto), ver, cambiar, borrar y 6 er...
    TX_DEJA_REPETIR_EL_USUARIO,   // deja repetir el usuario (%d)
    TX_ACEPTA_SIN_WEB,   // acepta sin web
    TX_ACEPTA_SIN_USUARIO_NI_CONTRASENA,   // acepta sin usuario ni contraseña
    TX_LA_LISTA_LLEVA_CONTRASENAS,   // ¡la lista lleva contraseñas!
    TX_NO_AGRUPA_POR_WEB,   // no agrupa por web
    TX_EL_CAMBIO_NO_QUEDA,   // el cambio no queda
    TX_AL_CAMBIARLA_DESDE_LA_WEB_LA,   // al cambiarla desde la web, la antigua no va a «Contraseñas antiguas»
    TX_CREAR_SIN_REPETIR_USUARIO_LISTA,   // crear, sin repetir usuario, lista agrupada SIN contraseñas, ver, ca...
    TX_ANADIR_ARCHIVO,   // añadir archivo
    TX_NO_PIDE_GUARDAR,   // %s no pide guardar (%d)
    TX_DESHACER_NO_LO_DEJA_IGUAL,   // deshacer %s no lo deja igual
    TX_ANADIR_ARCHIVO_2,   // añadir archivo 2
    TX_DESHACER_UN_ARCHIVO_NUEVO,   // deshacer un archivo nuevo
    TX_LOS_9_CAMBIOS_POSIBLES_VUELVEN_A,   // los 9 cambios posibles vuelven a dejar la base de datos idéntica (S...
    TX_CABECERA_LA_MARCA_BOM,   // cabecera (¿la marca BOM?)
    TX_COMILLAS_COMAS_O_SALTOS_DE_LINEA,   // comillas, comas o saltos de línea dentro de un campo
    TX_LINEA_EN_BLANCO_O_CAMPO_VACIO_AL,   // línea en blanco o campo vacío al final
    TX_ULTIMA_FILA_SIN_SALTO,   // última fila sin salto
    TX_LEE_DE_MAS,   // lee de más
    TX_NO_VE_UNAS_COMILLAS_SIN_CERRAR,   // no ve unas comillas sin cerrar
    TX_A_B_AL_FINAL_CAMPOS,   // «a,b,» al final: %u campos
    TX_BOM_R_N_COMILLAS_CON_COMAS_Y,   // BOM, \r\n, comillas con comas, "" y saltos de línea, filas vacías y...
    TX_IMPORTAR,   // importar: %d
    TX_RESUMEN_FILAS_NUEVAS_REPETIDAS,   // resumen: %d filas, %d nuevas, %d repetidas, %d distintas, %d vacías...
    TX_ANADE_DE_MAS_O_FALTAN_AVISOS,   // añade de más o faltan avisos
    TX_LOS_CAMPOS_DE_UNA_FILA_NO_QUEDAN,   // los campos de una fila no quedan bien
    TX_EL_NOMBRE_NO_SE_GUARDA,   // el nombre no se guarda
    TX_HA_PISADO_UNA_CONTRASENA_QUE_YA,   // ¡ha pisado una contraseña que ya estaba!
    TX_IMPORTA_DOS_VECES,   // importa dos veces
    TX_ACEPTA_UN_CSV_QUE_NO_ES_DE,   // acepta un CSV que no es de Google
    TX_ACEPTA_UN_CSV_CORTADO,   // acepta un CSV cortado
    TX_UN_CSV_MALO_CAMBIA_LA_BOVEDA,   // un CSV malo cambia la bóveda
    TX_LA_CABECERA_DE_FIREFOX_NO_VALE,   // la cabecera de Firefox no vale
    TX_N_2_NUEVAS_1_REPETIDA_2_CON_OTRA,   // 2 nuevas, 1 repetida, 2 con otra contraseña (sin tocar), 1 vacía y ...
    TX_UNA_CONTRASENA_NUEVA_DESDE_LA,   // una contraseña nueva desde la web no es «mía»
    TX_IMPORTAR_NUEVAS_Y_REPETIDAS,   // importar: %d nuevas y %d repetidas (deben ser 2 y 1)
    TX_LO_IMPORTADO_NO_VA_A_GOOGLE_O_LO,   // lo importado no va a «Google», o lo que ya estaba en «Mías» se repite
    TX_IMPORTAR_OTRA_VEZ_NUEVAS,   // importar otra vez: %d nuevas, %d repetidas y %d cambiadas (deben se...
    TX_AL_IMPORTAR_OTRA_VEZ_REPITE_O,   // al importar otra vez, repite o pisa contraseñas
    TX_LA_LISTA_DE_LA_WEB_NO_SEPARA_LOS,   // la lista de la web no separa los dos grupos
    TX_AL_EDITARLA_UNA_DE_GOOGLE_CAMBIA,   // al editarla, una de Google cambia de grupo
    TX_PASAR_A_MIS_CONTRASENAS_NO,   // «Pasar a Mis contraseñas» no funciona
    TX_BORRAR_TODAS_LAS_DE_GOOGLE_TOCA,   // «Borrar todas las de Google» toca las mías o deja alguna de Google
    TX_DESHACER_EL_BORRADO_NO_LO_DEJA,   // deshacer el borrado no lo deja todo igual
    TX_IMPORTA_A_GOOGLE_SIN_REPETIR,   // importa a «Google» sin repetir (ni lo de «Mías»); al reimportar, so...
    TX_LAS_OPCIONES_DE_POR_DEFECTO_NO,   // las opciones de por defecto no llegan bien al navegador (%d)
    TX_NO_GENERA,   // no genera (%d): %s
    TX_CON_16_ABC_123_Y_SIN_PARECIDOS,   // con 16, abc, 123, «- _» y sin parecidos sale una que no vale (%u ca...
    TX_LAS_OPCIONES_DEL_NAVEGADOR_NO_SE,   // las opciones del navegador no se recuerdan en la bóveda
    TX_DOS_VECES_SEGUIDAS_SALE_LA_MISMA,   // dos veces seguidas sale la misma
    TX_CON_LOS_MIOS_A_B_1_NO_SALEN_SOLO,   // con «Los míos» = «a!?b 1» no salen solo ! y ? (%d)
    TX_LOS_MIOS,   // Los míos
    TX_LOS_MIOS_SIN_SIGNOS_VALIDOS_NO,   // «Los míos» sin signos válidos no avisa (%d)
    TX_ACEPTA_DATOS_ROTOS,   // acepta datos rotos (%d)
    TX_UN_LARGO_DE_500_O_SIN_LETRAS_NI,   // un largo de 500 (o sin letras ni números) no se arregla
    TX_GENERAR_HA_GUARDADO_ALGO_EN_LAS,   // ¡generar ha guardado algo en las contraseñas!
    TX_N_16_CON_ABC_123_Y_SIN_PARECIDOS,   // 16 con abc, 123 y - _ (sin parecidos), siempre distinta; «Los míos»...
    TX_NO_LEE_UNA_SUBIDA_BUENA,   // no lee una subida buena (%s)
    TX_ACEPTA_UNA_SUBIDA_MALA,   // acepta una subida mala
    TX_LIMITE_DE_64_KB_MAL,   // límite de 64 KB mal
    TX_NO_ANADE_AL_INDICE,   // no añade al índice
    TX_ACEPTA_UN_ID_RARO,   // acepta un id raro
    TX_LISTA_MAL_ORDEN_TAMANO_O_ENSENA,   // lista mal (orden, tamaño, o enseña el id de la tarjeta)
    TX_BORRAR_NO_DICE_QUE_ARCHIVO,   // borrar: no dice qué archivo quitar de la tarjeta
    TX_CONTENT_DISPOSITION,   // Content-Disposition: %s
    TX_NOMBRE_TXT_MD_CSV_64_KB_UTF_8,   // nombre, .txt/.md/.csv, 64 KB, UTF-8 sin ceros; índice en orden y si...
    TX_LISTA_MAL_SALE_LA_QUE_SE_ESTA,   // lista mal (%d, %u): ¿sale la que se está grabando?
    TX_ORDEN_DURACION_RECUPERADA_MAL_O,   // orden, duración, «recuperada» mal, o enseña el id de la tarjeta
    TX_CONTENT_DISPOSITION_DEL_WAV,   // Content-Disposition del .wav: %s
    TX_LA_MAS_NUEVA_PRIMERO_CON_SU,   // la más nueva primero, con su duración; sin las que se están graband...
    TX_ANADIR,   // añadir
    TX_UNA_BOVEDA_NUEVA_NO_EMPIEZA_EN,   // una bóveda nueva no empieza en http
    TX_IDA_Y_VUELTA_MAL_2,   // ida y vuelta mal (%d)
    TX_VOLVER_A_HTTP_NO_SE_GUARDA_BIEN,   // volver a http no se guarda bien
    TX_ACEPTA_UN_ID_DE_ARCHIVO_RARO_O,   // acepta un id de archivo raro o repetido, o un certificado que no es...
    TX_NO_LEE_LA_VERSION_3,   // no lee la versión 3
    TX_ABRE_UNA_VERSION_MAS_NUEVA,   // abre una versión más nueva
    TX_LA_VERSION_3_NO_EMPIEZA_EN_HTTP,   // la versión 3 no empieza en http
    TX_VERSION_ARCHIVOS_CERTIFICADO_Y,   // versión %d: archivos, certificado y http/https de ida y vuelta; lee...
    TX_NO_LEE_LA_CONTRASENA_WEB_CON,   // no lee la contraseña web (con mayúsculas, espacios y guiones)
    TX_DA_POR_BUENA_UNA_CONTRASENA_SIN,   // da por buena una contraseña sin el formato (o deja algo escrito)
    TX_NO_LEE_EL_CODIGO_DEL_QR,   // no lee el código del QR
    TX_ACEPTA_UN_CODIGO_QR_CORTADO,   // acepta un código QR cortado
    TX_NO_RECHAZA,   // no rechaza «%s»
    TX_RESPUESTA_AL_ENTRAR_MAL,   // respuesta al entrar mal: %.80s
    TX_NADA,   // (nada)
    TX_N_2_DE_10,   // 2 de 10
    TX_RESPUESTA_A_UN_FALLO_MAL,   // respuesta a un fallo mal
    TX_LA_ESPERA_DE_4_2_S_NO_SALE_COMO,   // la espera de 4,2 s no sale como 5 s
    TX_LA_ESPERA_DE_15_MIN_NO_SALE_EN,   // la espera de 15 min no sale en minutos
    TX_CONTRASENA_Y_CODIGO_QR_LEIDOS_6,   // contraseña y código QR leídos; 6 cuerpos raros rechazados; respuest...
    TX_FALTA_LA_PAGINA_SU_CODIGO_O_SU,   // falta la página, su código o su estilo
    TX_SIRVE_ALGO_QUE_NO_ES_DE_LA,   // sirve algo que no es de la página
    TX_ETIQUETA_SIN_CERRAR,   // etiqueta %s sin cerrar
    TX_UN_SIN_AUTOCOMPLETE_OFF_POSICION,   // un %s sin autocomplete="off" (posición %u)
    TX_FALTA,   // falta %s
    TX_LA_PAGINA_LLEVA,   // la página lleva «%s»
    TX_EL_CODIGO_USA,   // el código usa «%s»
    TX_LAS_PETICIONES_NO_VAN_CON_NO,   // las peticiones no van con no-store y sin credenciales
    TX_CAMPOS_CON_AUTOCOMPLETADO,   // %d campos con autocompletado desactivado; 3 contraseñas ocultas; si...
    TX_SOLO_CAMPOS_HA_CAMBIADO_LA,   // solo %d campos: ¿ha cambiado la página?
    TX_SIN_CONEXION_SOCKET_ERRNO,   // sin conexión (socket, errno %d)
    TX_NO_CONECTA_POR_HTTP_ERRNO,   // no conecta por http (errno %d)
    TX_SIN_MEMORIA_PARA_LA_CONEXION,   // sin memoria para la conexión
    TX_NO_CONECTA_POR_HTTPS_MBEDTLS_0X,   // no conecta por HTTPS (mbedTLS -0x%04X, verificación 0x%X)
    TX_CABECERAS_DEMASIADO_LARGAS,   // cabeceras demasiado largas
    TX_EL_T_DECK_CERRO_LA_CONEXION,   // el T-Deck cerró la conexión
    TX_ERROR_AL_LEER,   // error al leer (%d)
    TX_RESPUESTA_SIN_CONTENT_LENGTH,   // respuesta sin Content-Length
    TX_CONTENT_LENGTH_RARO,   // Content-Length raro
    TX_SIN_MEMORIA_PARA_LA_RESPUESTA_2,   // sin memoria para la respuesta
    TX_SIN_RESPUESTA_EN_60_S,   // sin respuesta en 60 s
    TX_SIN_NAVEGADOR,   // sin navegador
    TX_SIN_RESPUESTA,   // sin respuesta: %s
    TX_NO_HAY_MEMORIA_PARA_EL_NAVEGADOR,   // no hay memoria para el navegador de prueba
    TX_NO_SALE_EL_CERTIFICADO_EN_PEM,   // no sale el certificado en PEM
    TX_NO_SE_PUDO_LANZAR_EL_NAVEGADOR,   // no se pudo lanzar el navegador de prueba (RAM interna)
    TX_NO_HAY_MEMORIA,   // no hay memoria
    TX_NO_SE_PUDO_CREAR_EL_CERTIFICADO,   // no se pudo crear el certificado
    TX_NO_SE_PUDO_CREAR_EL_SEGUNDO,   // no se pudo crear el segundo
    TX_DOS_CERTIFICADOS_IGUALES,   // ¡dos certificados iguales!
    TX_ACEPTA_UNA_CLAVE_QUE_NO_ES_LA_DE,   // acepta una clave que no es la de su certificado
    TX_NO_SALE_EN_PEM,   // no sale en PEM
    TX_NO_SE_VALIDA_PARA_MBEDTLS_0X_0X,   // no se valida para %s (mbedTLS -0x%04X, 0x%X)
    TX_SE_VALIDA_TAMBIEN_PARA_OTRA,   // ¡se valida también para otra dirección!
    TX_NO_VUELVE_IGUAL_DE_LA_BASE_DE,   // no vuelve igual de la base de datos (base64)
    TX_P_256_PARA_BYTES_CREADO_EN_MS,   // P-256 para %s (%u bytes; creado en %u ms); dos distintos; se valida...
    TX_EL_WI_FI_O_EL_GENERADOR_YA,   // el Wi-Fi o el generador ya estaban encendidos
    TX_EL_WI_FI_ESTA_OCUPADO_TIEMPO_U,   // el Wi-Fi está ocupado (tiempo u hora): repite en un momento
    TX_NO_SE_PUDO_SEMBRAR_EL_GENERADOR,   // no se pudo sembrar el generador con el TRNG
    TX_CON_LA_RADIO_ENCENDIDA_NO_DA,   // con la radio encendida no da bytes (o da dos veces lo mismo)
    TX_CON_LA_RADIO_ENCENDIDA_Y_SIN_EL,   // ¡con la radio encendida y sin el generador sigue dando bytes!
    TX_AL_APAGAR_LA_RADIO_EL_TRNG_NO,   // al apagar la radio, el TRNG no vuelve
    TX_EL_GENERADOR_SIGUE_ARMADO,   // el generador sigue armado
    TX_SEMBRADO_CON_EL_TRNG_ANTES_DE_LA,   // sembrado con el TRNG antes de la radio; con ella encendida da bytes...
    TX_LA_MEMORIA_DE_MBEDTLS_NO_HA,   // la memoria de mbedTLS no ha vuelto a la RAM interna
    TX_TRAS_APAGAR_UN_HMAC_DE_MBEDTLS,   // tras apagar, un HMAC de mbedTLS falla (mbedTLS -0x%04X)
    TX_ENCENDIDO_A_MEDIAS_GENERADOR,   // encendido a medias (generador %d, radio %d, servidor %d)
    TX_EL_CERTIFICADO_NO_SE_GUARDO_EN,   // el certificado no se guardó en la bóveda (de prueba)
    TX_LA_MEMORIA_DE_MBEDTLS_NO_VA,   // la memoria de mbedTLS no va donde debe (grandes a la PSRAM: %d)
    TX_BUFERES_GRANDES_DE_MBEDTLS_EN_LA,   // ; búferes grandes de mbedTLS en la PSRAM
    TX_LA_PAGINA,   // la página: %s
    TX_LA_PAGINA_NO_LLEGA_ENTERA,   // la página no llega entera
    TX_FALTA_2,   // falta %s: %s
    TX_FALTA_LA_POLITICA_DE_SEGURIDAD,   // falta la política de seguridad (CSP)
    TX_NADA_NO_DA_404,   // /nada no da 404: %s
    TX_POR_HTTPS_CON_EL_CERTIFICADO,   // por HTTPS con el certificado validado; %u bytes; no-store, CSP, nos...
    TX_SIN_CODIGO,   // sin código: %s
    TX_CON_UN_CODIGO_INVENTADO,   // con un código inventado: %s
    TX_GUARDAR_SIN_ENTRAR,   // guardar sin entrar: %s
    TX_SIN_ENTRAR_NI_LEER_NI_GUARDAR,   // sin entrar, ni leer ni guardar: 401
    TX_CONTRASENA_MAL,   // contraseña mal: %s
    TX_NO_HACE_ESPERAR_TRAS_EL_FALLO,   // no hace esperar tras el fallo: %s
    TX_LA_ESPERA_CONTO_COMO_OTRO,   // la espera contó como otro intento
    TX_HA_CAMBIADO_TU_CONTADOR_DE_LA,   // ¡ha cambiado tu contador de la NVS!
    TX_N_401_CON_FALLOS_1_EL_SIGUIENTE,   // 401 con «fallos: 1»; el siguiente intento, 429 (espera %u ms); tu c...
    TX_NO_HAY_CODIGO_QR,   // no hay código QR
    TX_CON_EL_QR,   // con el QR: %s
    TX_DENTRO_API_ESTADO,   // dentro, /api/estado: %s
    TX_EL_CODIGO_QR_VALE_DOS_VECES,   // ¡el código QR vale dos veces! (%d)
    TX_LA_PANTALLA_NO_ENSENA_UN_CODIGO,   // la pantalla no enseña un código nuevo
    TX_ENTRA_CON_EL_CODIGO_USADO_OTRA,   // entra con el código; usado otra vez, 401; en la pantalla sale uno n...
    TX_CON_LA_CONTRASENA_WEB,   // con la contraseña web: %s
    TX_LA_SESION_DE_ANTES_SIGUE,   // la sesión de antes sigue valiendo: %s
    TX_DENTRO,   // dentro: %s
    TX_ENTRAR_BIEN_NO_PONE_LOS_FALLOS_A,   // entrar bien no pone los fallos a 0
    TX_ENTRA_PBKDF2_EN_LA_TAREA_DE,   // entra (PBKDF2 en la tarea de fondo); una sesión a la vez: la de ant...
    TX_CREAR_2,   // crear: %s
    TX_LA_LISTA,   // la lista: %s
    TX_VER_2,   // ver: %s
    TX_CAMBIAR_2,   // cambiar: %s
    TX_EN_EL_T_DECK_NO_ESTA_LA_NOTA,   // en el T-Deck no está la nota cambiada
    TX_LA_NOTA_ESTA_SIN_CIFRAR_EN_LA,   // ¡la nota está sin cifrar en la tarjeta (o no se puede leer)!
    TX_BORRAR_3,   // borrar: %s
    TX_LA_NOTA_QUE_SE_QUEDA,   // la nota que se queda: %s
    TX_CREAR_LISTA_SIN_EL_TEXTO_VER,   // crear, lista (sin el texto), ver, cambiar y borrar; guardado cifrad...
    TX_REPETIDA_NO_DA_409,   // repetida no da 409: %s
    TX_LA_LISTA_LLEVA_LA_CONTRASENA,   // la lista (¿lleva la contraseña?): %s
    TX_LA_CONTRASENA_ESTA_SIN_CIFRAR_EN,   // ¡la contraseña está sin cifrar en la tarjeta (o no se puede leer)!
    TX_CREAR_REPETIDA_409_LISTA_SIN,   // crear, repetida (409), lista SIN contraseñas y ver; cifrada en la t...
    TX_ACEPTA_UN_EXE,   // acepta un .exe: %s
    TX_SUBIR,   // subir: %s
    TX_NO_ESTA_EN_EL_INDICE,   // no está en el índice
    TX_NO_ESTA_EN_LA_TARJETA,   // no está en la tarjeta
    TX_EL_ARCHIVO_O_SU_NOMBRE_ESTA_SIN,   // ¡el archivo (o su nombre) está sin cifrar en la tarjeta!
    TX_BAJAR,   // bajar: %s
    TX_BORRADO_PERO_SIGUE_EN_LA_TARJETA,   // borrado, pero sigue en la tarjeta o en el índice
    TX_UN_EXE_NO_SUBIR_PRUEBA_N_TXT,   // un .exe no; subir «prueba ñ.txt», cifrado con un nombre al azar; ba...
    TX_IMPORTAR_2,   // importar: %s
    TX_NO_ESTAN_LAS_DOS_CONTRASENAS,   // no están las dos contraseñas importadas
    TX_SIN_CIFRAR_EN_LA_TARJETA,   // ¡sin cifrar en la tarjeta!
    TX_IMPORTARLO_OTRA_VEZ_DUPLICA,   // importarlo otra vez duplica: %s
    TX_N_2_NUEVAS_UNA_CON_COMAS_ENTRE,   // 2 nuevas (una con comas entre comillas); otra vez, 0 nuevas y 2 rep...
    TX_SIN_MEMORIA_PARA_LA_PRUEBA_B_EN,   // sin memoria para la prueba (%u B en la PSRAM)
    TX_NO_DA_413,   // no da 413: %s
    TX_DESPUES,   // después: %s
    TX_MAS_DE_16_KB_413_SIN_GUARDARLO,   // más de 16 KB: 413 sin guardarlo; después sigue funcionando
    TX_LA_BOVEDA_DE_PRUEBA_NO_SE_ABRE,   // la bóveda de prueba no se abre
    TX_TRAS_EL_REINICIO_NOTAS,   // tras el reinicio: %u notas, %u contraseñas, %u archivos, certificad...
    TX_SI,   // sí
    TX_NO_MINUSCULA,   // no
    TX_N_1_NOTA_3_CONTRASENAS_Y_EL,   // 1 nota, 3 contraseñas y el certificado siguen ahí, leídos de la tar...
    TX_SALIR,   // salir: %s
    TX_TRAS_SALIR_SIGUE_DENTRO,   // tras salir sigue dentro: %s
    TX_VOLVER_A_ENTRAR,   // volver a entrar: %s
    TX_LA_SESION_NO_CADUCA,   // la sesión no caduca: %s
    TX_SALIR_CIERRA_LA_SESION_5_MIN_SIN,   // salir cierra la sesión; 5 min sin usarla, caduca
    TX_EL_FALLO_NO_DA_403,   // el fallo %u no da 403: %s
    TX_TRANSFERIR_NO_SE_PARA,   // Transferir no se para
    TX_NO_AVISA_DE_QUE_SE_PASO_EL,   // no avisa de que se pasó el límite
    TX_EN_LA_PRUEBA_HA_BLOQUEADO_TU_T,   // ¡en la prueba ha bloqueado tu T-Deck!
    TX_PARADO_PERO_LA_RADIO_O_EL,   // parado, pero la radio o el generador siguen
    TX_FALLO_DE_403_Y_SE_PARA_DE_VERDAD,   // fallo %u de %u: 403 y se para (de verdad, el T-Deck volvería a su e...
    TX_EL_CERTIFICADO_GUARDADO_NO_SE,   // el certificado guardado no se usó: otra huella
    TX_LA_CONTRASENA_WEB_ES_LA_MISMA,   // ¡la contraseña web es la misma que la vez anterior!
    TX_DENTRO_OTRA_VEZ,   // dentro otra vez: %s
    TX_MISMA_HUELLA_CERTIFICADO_DE_LA,   // misma huella (certificado de la bóveda); contraseña web nueva; los ...
    TX_LA_SESION_WEB_SIGUE_ABIERTA,   // la sesión web sigue abierta
    TX_TRAS_BLOQUEAR_EL_NAVEGADOR_SIGUE,   // ¡tras bloquear, el navegador sigue leyendo notas!
    TX_TRANSFERIR_NO_SE_APAGA_AL,   // Transferir no se apaga al bloquear
    TX_AL_BLOQUEAR_LA_SESION_SE_CIERRA,   // al bloquear, la sesión se cierra al momento y Transferir se apaga (...
    TX_A_LA_TAREA_QUE_ENCIENDE_Y_APAGA,   // a la tarea que enciende y apaga solo le sobraron %u bytes de pila
    TX_A_LA_QUE_ATIENDE_AL_NAVEGADOR,   // a la que atiende al navegador (con TLS) solo le sobraron %u bytes
    TX_SOBRAN_BYTES_DE_PILA_AL_ENCENDER,   // sobran %u bytes de pila al encender y apagar, y %u al atender con TLS
    TX_TRANSFERIR_SIGUE_ENCENDIDO,   // Transferir sigue encendido
    TX_LA_BOVEDA_DE_PRUEBA_NO_EMPIEZA,   // la bóveda de prueba no empieza en http
    TX_HTTPS_NO_SIGUE_PUESTO_TRAS_EL,   // https no sigue puesto tras el reinicio simulado
    TX_HTTP_NO_SIGUE_PUESTO_TRAS_EL,   // http no sigue puesto tras el reinicio simulado
    TX_EMPIEZA_EN_HTTP_HTTPS_Y_HTTP_SE,   // empieza en http; https y http se guardan cifrados en la bóveda y si...
    TX_CON_HTTP_LA_MEMORIA_DE_MBEDTLS,   // con http, la memoria de mbedTLS no debería cambiar
    TX_MBEDTLS_SIN_TOCAR,   // ; mbedTLS sin tocar
    TX_FALTA_NO_STORE,   // falta no-store
    TX_SIN_ENTRAR,   // sin entrar: %s
    TX_POR_HTTP_PUERTO_80_BYTES_NO,   // por http (puerto 80): %u bytes, no-store y CSP; sin entrar, 401
    TX_ENTRA_CON_EL_QR_Y_CON_LA,   // entra con el QR y con la contraseña web; ve los datos de prueba (1 ...
    TX_LA_LISTA_DEL_T_DECK_ARCHIVOS_EL,   // la lista del T-Deck: %u archivos, el primero «%.60s»
    TX_EL_LECTOR_NO_LO_ABRE,   // el lector no lo abre
    TX_EL_LECTOR_NO_ENSENA_EL_TEXTO,   // el lector no enseña el texto entero o lo cambia
    TX_UN_TROZO_PARTE_UNA_LETRA_EN_DOS,   // un trozo parte una letra en dos (UTF-8 roto)
    TX_TROZOS_RAROS_EL_MAYOR_DE_BYTES,   // trozos raros: %u, el mayor de %u bytes
    TX_AL_CERRAR_EL_LECTOR_EL_TEXTO,   // al cerrar el lector, el texto sigue en la pantalla
    TX_BYTES_EN_TROZOS_EL_MAYOR_BYTES,   // %u bytes en %u trozos (el mayor, %u bytes; ninguna letra partida); ...
    TX_EL_NAVEGADOR_DE_PRUEBA_NO,   // el navegador de prueba no termina
    TX_LA_RADIO_SIGUE_ENCENDIDA,   // ¡la radio sigue encendida!
    TX_EL_GENERADOR_SIGUE_ARMADO_2,   // ¡el generador sigue armado!
    TX_EL_WI_FI_SIGUE_RESERVADO,   // el Wi-Fi sigue reservado
    TX_EL_SERVIDOR_NO_ESTA_APAGADO,   // el servidor no está apagado
    TX_RAM_INTERNA_LIBRE_ANTES_SOLO,   // RAM interna libre: %u antes, solo %u como mínimo con Transferir enc...
    TX_A_LA_QUE_ATIENDE_AL_NAVEGADOR_2,   // a la que atiende al navegador solo le sobraron %u bytes de pila
    TX_RADIO_GENERADOR_Y_SERVIDOR,   // radio, generador y servidor apagados; mbedTLS como antes. RAM inter...
    TX_TRANSFERIR_NO_ESTA_ENCENDIDO,   // Transferir no está encendido para la prueba
    TX_EL_NAVEGADOR_DE_PRUEBA_SE_QUEDO,   // el navegador de prueba se quedó esperando una respuesta antes
    TX_MEMORIA_3,   // Memoria
    TX_PRUEBAS_DE_CIFRADO,   // Pruebas de cifrado
    TX_VELOCIDAD_DE_PBKDF2,   // Velocidad de PBKDF2
    TX_BOVEDA_DE_PRUEBA,   // Bóveda de prueba
    TX_NOTAS_Y_CONTRASENAS,   // Notas y Contraseñas
    TX_UTILIDADES_CALCULOS,   // Utilidades: cálculos
    TX_UTILIDADES_PANTALLAS_Y_APARATO,   // Utilidades: pantallas y aparato
    TX_LETRAS_Y_SIMBOLOS_DE_LA_PANTALLA,   // Letras y símbolos de la pantalla
    TX_PANTALLA_Y_MICROSD_BUS,   // Pantalla y microSD (bus compartido)
    TX_WI_FI_HORA_Y_TIEMPO_CALCULOS,   // Wi-Fi, hora y tiempo: cálculos
    TX_WI_FI_HORA_Y_TIEMPO_EN_EL_T_DECK,   // Wi-Fi, hora y tiempo en el T-Deck
    TX_TRANSFERIR_CALCULOS_Y_PAGINA,   // Transferir: cálculos y página
    TX_TRANSFERIR_EN_EL_T_DECK_WI_FI,   // Transferir en el T-Deck (Wi-Fi propio y HTTPS)
    TX_TECLADO_EN_PANTALLA,   // Teclado en pantalla
    TX_GRABADORA_CIFRADO_Y_CALCULOS,   // Grabadora: cifrado y cálculos
    TX_GRABADORA_EN_EL_T_DECK_AUDIO,   // Grabadora en el T-Deck (audio falso)
    TX_TECLADO_USB_CON_UN_ORDENADOR_DE,   // Teclado USB (con un ordenador de mentira)
    TX_PROBARLO_TODO,   // Probarlo todo
    TX_HACE_SEGUIDAS_TODAS_LAS_PRUEBAS,   // Hace seguidas TODAS las pruebas de Diagnóstico: memoria, cifrado, P...
    TX_COMPRUEBA_QUE_LA_PANTALLA_USA_LA,   // Comprueba que la pantalla usa la PSRAM y que queda RAM interna libr...
    TX_COMPRUEBA_QUE_AES_256_GCM_SHA,   // Comprueba que AES-256-GCM, SHA-256, HMAC, PBKDF2 y HKDF dan exactam...
    TX_MIDE_CUANTAS_ITERACIONES_DE,   // Mide cuántas iteraciones de PBKDF2 por segundo hace este T-Deck y q...
    TX_CREA_UNA_BOVEDA_CON_DATOS_FALSOS,   // Crea una bóveda con datos FALSOS en /carpeta_segura/prueba_diag/, l...
    TX_USA_LAS_PANTALLAS_DE_VERDAD,   // Usa las pantallas de verdad sobre una bóveda de prueba APARTE (otra...
    TX_UTILIDADES,   // Utilidades
    TX_PRIMERO_LOS_CALCULOS_CON,   // Primero los cálculos con resultados conocidos (calculadora, festivo...
    TX_WI_FI_HORA_Y_TIEMPO,   // Wi-Fi, hora y tiempo
    TX_PRIMERO_LOS_CALCULOS_CON_2,   // Primero los cálculos con resultados conocidos (iconos del tiempo, c...
    TX_TRANSFERIR_POR_LA_WEB,   // Transferir por la web
    TX_PRIMERO_LOS_CALCULOS_NOMBRES_Y,   // Primero los cálculos (nombres y claves al azar, códigos QR, sesión ...
    TX_EN_UNOS_CAMPOS_DE_PRUEBA_QUE_NO,   // En unos campos de PRUEBA que no se ven: que el teclado ocupa la mit...
    TX_GRABADORA_DE_VOZ,   // Grabadora de voz
    TX_PRIMERO_EL_CIFRADO_POR_TROZOS,   // Primero el cifrado por trozos con audio FALSO en una carpeta de pru...
    TX_TECLADO_USB,   // Teclado USB
    TX_PRIMERO_LO_QUE_EL_T_DECK_LE_DICE,   // Primero, lo que el T-Deck le dice al ordenador que es: solo un tecl...
    TX_REGISTRO_DE_PROBARLO_TODO,   // registro de «Probarlo todo»
    TX_PRUEBAS_MEMORIA_CIFRADO_PBKDF2,   // Pruebas: %u (memoria, cifrado, PBKDF2, bóveda de prueba, Notas y Co...
    TX_BIEN_2,   // [BIEN]    
    TX_MAL,   // [MAL]     
    TX_OMITIDA,   // [OMITIDA] 
    TX_DETALLE,   //           detalle: 
    TX_MEMORIA_4,   //           memoria: 
    TX_ERRORES_TECNICOS_APUNTADOS,   //           (errores técnicos apuntados durante la prueba: %lu; la pr...
    TX_RESULTADO,   //  == Resultado: %s 
    TX_DURACION_S,   // Duración: %lu s 
    TX_MEMORIA_AL_TERMINAR,   // Memoria al terminar: 
    TX_RAM_INTERNA_LO_MINIMO_QUE_HA_2,   //  RAM interna: lo mínimo que ha quedado libre desde el arranque: %s ...
    TX_LVGL_B_EN_PSRAM_BLOQUES_B_EN_RAM_2,   // LVGL: %s B en PSRAM (%lu bloques) · %s B en RAM interna (%lu bloques) 
    TX_DURANTE_PROBARLO_TODO_ERRORES,   // Durante «Probarlo todo»: %lu errores técnicos apuntados (muchos los...
    TX_MAL_2,   // %u %% · %d mal
    TX_DE,   // %u %% (%u de %u)
    TX_REPETIR,   // {LV_SYMBOL_REFRESH}  Repetir
    TX_TODO_BIEN_DE,   // {LV_SYMBOL_OK}  TODO BIEN: %d de %u
    TX_TODO_BIEN_DE_2,   // TODO BIEN: %d de %u
    TX_HAY_FALLOS_DE_BIEN,   // {LV_SYMBOL_WARNING}  HAY FALLOS: %d de %u bien.
    TX_FALLO,   //  Falló: 
    TX_Y_MAS,   //  y %d más
    TX_SIN_HACER,   //  (%d sin hacer)
    TX_ABAJO_CON_UNA_ROJA,   // . Abajo, con una {LV_SYMBOL_CLOSE} roja.
    TX_HAY_FALLOS_DE_BIEN_MAL_OMITIDAS,   // HAY FALLOS: %d de %u bien (%d mal, %d omitidas)
    TX_REGISTRO_GUARDADO_EN_LA_MICROSD,   // Registro guardado en la microSD:
    TX_NO_SE_PUDO_GUARDAR_EL_REGISTRO,   // No se pudo guardar el registro en la microSD (E-REG-05)
    TX_ESTA_LA_TARJETA_PUESTA,   // ¿está la tarjeta puesta?
    TX_EMPEZANDO,   // Empezando…
    TX_PROBANDO,   // Probando: %s…  %s
    TX_LA_BOVEDA_SE_ESTA_BLOQUEANDO_LAS,   // La bóveda se está bloqueando: las pruebas se paran.
    TX_OMITIDA_FALLO_UN_PASO_ANTERIOR,   // omitida (falló un paso anterior)
    TX_PROBANDO_2,   // Probando: %s…
    TX_ESPERANDO_A_QUE_EL_WI_FI_TERMINE,   // Esperando a que el Wi-Fi termine (tiempo u hora)…
    TX_INTERRUMPIDA_SALISTE_DE_LA,   // Interrumpida: saliste de la pantalla.
    TX_INTERRUMPIDA_SE_SALIO_DE_LA,   //  == Interrumpida: se salió de la pantalla a mitad (%d bien, %d mal,...
    TX_EMPEZAR,   // {LV_SYMBOL_PLAY}  Empezar
    TX_N_0_0_DE_0,   // 0 % (0 de 0)
    TX_PULSA_EMPEZAR,   // Pulsa Empezar.
    TX_INTERRUMPIDA_SE_REHICIERON_LAS,   //  == Interrumpida: se rehicieron las pantallas (bloqueo o tamaño de ...
    TX_TRANSFERIR_SE_ESTA_APAGANDO,   // Transferir se está apagando.
    TX_EL_GENERADOR_ALEATORIO_DEL_T,   // El generador aleatorio del T-Deck no responde: vuelve a intentarlo....
    TX_DEMASIADOS_FALLOS_TRANSFERIR_SE,   // Demasiados fallos: Transferir se ha parado y el T-Deck ha vuelto a ...
    TX_DEMASIADOS_FALLOS_AL_ENTRAR,   // Demasiados fallos al entrar desde el navegador.
    TX_DEMASIADOS_FALLOS_AL_ENTRAR_2,   // Demasiados fallos al entrar desde el navegador (Transferir).
    TX_NO_SE_PUDO_GUARDAR_EL_CONTADOR,   // No se pudo guardar el contador de intentos en la NVS (Transferir) (...
    TX_EL_T_DECK_NO_PUDO_GUARDAR_EL,   // El T-Deck no pudo guardar el contador de intentos: no se comprueba ...
    TX_NO_SE_PUDO_LEER_ESE_ARCHIVO_DE,   // No se pudo leer ese archivo de la microSD (¿dañado?). (E-WEB-16)
    TX_ESA_GRABACION_YA_NO_EXISTE_O_AUN,   // Esa grabación ya no existe (o aún se está grabando).
    TX_NO_SE_PUDO_LEER_ESA_GRABACION_DE,   // No se pudo leer esa grabación de la microSD (¿dañada?). (E-WEB-17)
    TX_NO_SE_PUDO_GUARDAR_EN_LA_MICROSD,   // No se pudo guardar en la microSD: no ha cambiado nada. Revisa la ta...
    TX_EL_T_DECK_ESTA_OCUPADO_GUARDANDO,   // El T-Deck está ocupado guardando: vuelve a intentarlo.
    TX_ESE_ARCHIVO_NO_SE_PUEDE_SUBIR,   // Ese archivo no se puede subir.
    TX_YA_HAY_200_ARCHIVOS_EN_LA_BOVEDA,   // Ya hay 200 archivos en la bóveda: borra alguno antes.
    TX_NO_SE_PUDO_GUARDAR_UN_ARCHIVO,   // No se pudo guardar un archivo subido por Transferir (E-WEB-15)
    TX_NO_SE_PUDO_GUARDAR_EL_ARCHIVO_EN,   // No se pudo guardar el archivo en la microSD. (E-WEB-18)
    TX_NO_HAY_MEMORIA_EN_EL_T_DECK_PARA,   // No hay memoria en el T-Deck para añadirlo. (E-WEB-19)
    TX_LA_SESION_HA_CADUCADO_5_MIN_SIN,   // La sesión ha caducado (5 min sin usarla): vuelve a entrar.
    TX_ENTRA_PRIMERO_CONTRASENA_WEB_O,   // Entra primero (contraseña web o código QR del T-Deck).
    TX_NO_SE_PUDO_CREAR_EL_CERTIFICADO_2,   // No se pudo crear el certificado del HTTPS. (E-WEB-20)
    TX_EL_GENERADOR_ALEATORIO_TRNG_O,   // El generador aleatorio (TRNG) o PBKDF2 no responden. (E-TRNG-11)
    TX_NO_SE_PUDO_ENCENDER,   // No se pudo encender. (E-WEB-21)
    TX_NO_SE_PUDO_LANZAR_EL_SERVIDOR,   // No se pudo lanzar el servidor (¿falta memoria?). (E-WEB-22)
    TX_LA_BOVEDA_ESTA_GUARDANDO_VUELVE,   // La bóveda está guardando: vuelve a intentarlo.
    TX_TRANSFERIR_DATOS_PSRAM,   // E-WEB-06 Transferir: datos (PSRAM)
    TX_NO_HAY_MEMORIA_2,   // No hay memoria. (E-WEB-23)
    TX_EL_WI_FI_SIGUE_OCUPADO_EL_TIEMPO,   // El Wi-Fi sigue ocupado (el tiempo o la hora): vuelve a intentarlo e...
    TX_EL_SERVIDOR_SE_APAGO_SOLO,   // El servidor se apagó solo.
    TX_SE_APAGO_SOLO_10_MIN_SIN_USARLO,   // Se apagó solo: 10 min sin usarlo.
    TX_SE_APAGO_SOLO_LLEVA_ENCENDIDO_30,   // Se apagó solo: lleva encendido 30 min (el máximo).
    TX_TRANSFERIR,   // Transferir
    TX_PASA_NOTAS_CONTRASENAS_Y,   // Pasa notas, contraseñas y archivos de texto entre el T-Deck y tu mó...
    TX_POR_LA_WEB_WI_FI,   // {LV_SYMBOL_WIFI}  Por la web (Wi-Fi)
    TX_EL_T_DECK_CREA_SU_PROPIA_RED_WI,   // El T-Deck crea su propia red Wi-Fi y una página solo para ti (http ...
    TX_ARCHIVOS_GUARDADOS,   // {LV_SYMBOL_FILE}  Archivos guardados
    TX_LOS_ARCHIVOS_DE_TEXTO_QUE,   // Los archivos de texto que subiste desde el móvil: su lista y leerlo...
    TX_POR_EL_CABLE_USB_EL_T_DECK_ES,   // {LV_SYMBOL_USB}  Por el cable USB, el T-Deck es solo un teclado: en...
    TX_DETENIDO,   // Detenido.
    TX_DETENIDO_AL_SALIR_DE_LA_PANTALLA,   // Detenido al salir de la pantalla.
    TX_MODO_HTTPS_SE_CAMBIA_EN,   // Modo: https (se cambia en Configuración → Transferir). La página va...
    TX_MODO_HTTP_SE_CAMBIA_EN,   // Modo: http (se cambia en Configuración → Transferir). Lo que viaja ...
    TX_SI_EL_MOVIL_NO_ABRE_LA_PAGINA,   // Si el móvil no abre la página: quita un momento los datos móviles (...
    TX_SI_EL_MOVIL_NO_ABRE_LA_PAGINA_2,   // Si el móvil no abre la página: quita un momento los datos móviles (...
    TX_APAGADO,   // Apagado. %s
    TX_PREPARANDO_EL_CERTIFICADO_Y_LAS,   // Preparando el certificado y las claves (unos segundos; la primera v...
    TX_PREPARANDO_LAS_CLAVES_UNOS,   // Preparando las claves (unos segundos)…
    TX_GUARDANDO_EL_CERTIFICADO_EN_LA,   // Guardando el certificado en la bóveda (cifrado)…
    TX_ENCENDIENDO_EL_WI_FI_PROPIO_Y_LA,   // Encendiendo el Wi-Fi propio y la página (%s)…
    TX_APAGANDO,   // Apagando…
    TX_NAVEGADOR_DENTRO,   // navegador dentro
    TX_MOVIL_CONECTADO,   // móvil conectado
    TX_ESPERANDO_AL_MOVIL,   // esperando al móvil
    TX_FALLOS_DE_2,   //  · fallos: %u de %u
    TX_ENCENDIDO_SE_APAGA_EN,   // Encendido · %s · se apaga en %s%s
    TX_ENCENDER,   // {LV_SYMBOL_PLAY}  Encender
    TX_DETENER,   // {LV_SYMBOL_STOP}  Detener
    TX_PASO_1_UNETE_A_SU_WI_FI,   // Paso 1: únete a su Wi-Fi
    TX_LEE_EL_CODIGO_CON_LA_CAMARA_DEL,   // Lee el código con la cámara del móvil, o escribe la red y la clave ...
    TX_PASO_2,   // Paso 2  {LV_SYMBOL_RIGHT}
    TX_USB_CLAVE_DEL_WI_FI,   // USB: clave del Wi-Fi
    TX_USB_DIRECCION,   // USB: dirección
    TX_USB_CONTRASENA_WEB,   // USB: contraseña de la web
    TX_ESCRIBIR_LA_CLAVE_DEL_WI_FI,   // Escribir la clave del Wi-Fi
    TX_ESCRIBIR_LA_DIRECCION,   // Escribir la dirección
    TX_ESCRIBIR_LA_CONTRASENA_WEB,   // Escribir la contraseña web
    TX_SI_DEJAR_ENTRAR,   // Sí, dejar entrar
    TX_NO_DEJAR_ENTRAR,   // No
    TX_DEJAR_ENTRAR_AL_NAVEGADOR_N,   // ¿Dejar entrar al navegador? Número: %04u Solo si el navegador enseñ...
    TX_APROBANDO_LEE_ESTE_CODIGO,   // Lee este código o escribe en el navegador la dirección de abajo. Pu...
    TX_SE_ENTRA_APROBANDO_EN_ESTE_TDECK,   // Se entra aprobando en este T-Deck (sin contraseña web).
    TX_EN_ESTE_TDECK_SE_ENTRA_APROBANDO,   // En este T-Deck se entra aprobando: pulsa «Pedir permiso al T-Deck».
    TX_EN_ESTE_TDECK_SE_ENTRA_CON_CONTRASENA,   // En este T-Deck se entra con la contraseña web.
    TX_ABRE_TRANSFERIR_EN_EL_TDECK_PARA,   // Abre la pantalla de Transferir en el T-Deck para poder aprobarlo.
    TX_YA_HAY_UNA_PETICION_ESPERANDO,   // Ya hay una petición esperando la respuesta del T-Deck.
    TX_EN_EL_TDECK_HAN_DICHO_QUE_NO,   // En el T-Deck han dicho que no.
    TX_LA_PETICION_CADUCO_O_YA_SE_USO,   // La petición caducó o ya se usó: pide permiso otra vez.
    TX_ENTRAR_CON_CONTRASENA_PULSA_PARA_APROBAR,   // Entrar: con contraseña (pulsa para aprobar en el T-Deck)
    TX_ENTRAR_APROBANDO_PULSA_PARA_CONTRASENA,   // Entrar: aprobando en el T-Deck (pulsa para contraseña)
    TX_CON_CONTRASENA_EXPLICACION,   // Con contraseña: la contraseña web sale en la pantalla del T-Deck (o...
    TX_APROBANDO_EXPLICACION,   // Aprobando: el navegador enseña un número y el T-Deck el mismo; entr...
    TX_GUARDADO_LA_PROXIMA_VEZ_APROBANDO,   // Guardado. La próxima vez se entrará aprobando en el T-Deck.
    TX_GUARDADO_LA_PROXIMA_VEZ_CON_CONTRASENA,   // Guardado. La próxima vez se entrará con contraseña.
    TX_GRANDE_RED_Y_CLAVE,   // Red: %s Clave: %s
    TX_GRANDE_DIRECCION,   // Dirección: %s
    TX_PASO_2_ABRE_LA_PAGINA,   // Paso 2: abre la página
    TX_ESTE_CODIGO_YA_SE_USO_ESCRIBE_LA,   // Este código ya se usó. Abre la dirección de abajo y escribe la cont...
    TX_LEE_ESTE_CODIGO_ABRE_LA_PAGINA,   // Lee este código: abre la página ya identificada (sirve una sola vez...
    TX_PASO_1,   // {LV_SYMBOL_LEFT}  Paso 1
    TX_CONTRASENA_WEB_SI_NO_USAS_EL,   // Contraseña web (si no usas el código): %s
    TX_HUELLA_DEL_CERTIFICADO_SHA_256,   // Huella del certificado (SHA-256; compárala con la del navegador): %s%s
    TX_NO_SE_PUDO_GUARDAR_EN_LA_BOVEDA,   //  No se pudo guardar en la bóveda: la próxima vez tendrá otra. (E-WE...
    TX_PAGINA_HTTPS_PULSA_PARA_HTTP,   // {LV_SYMBOL_LOOP}  Página: https (pulsa para http)
    TX_PAGINA_HTTP_PULSA_PARA_HTTPS,   // {LV_SYMBOL_LOOP}  Página: http (pulsa para https)
    TX_HTTPS_LA_PAGINA_VA_CIFRADA_CON,   // https: la página va cifrada con el certificado de abajo. El navegad...
    TX_HTTP_LO_DE_SIEMPRE_SIN,   // http (lo de siempre): sin certificado ni aviso del navegador. Lo qu...
    TX_GUARDADO_LA_PROXIMA_VEZ_HTTPS,   // Guardado: la próxima vez, https.
    TX_GUARDADO_LA_PROXIMA_VEZ_HTTP,   // Guardado: la próxima vez, http.
    TX_NO_SE_PUDO_GUARDAR_EN_LA_MICROSD_2,   // No se pudo guardar en la microSD: se queda como estaba. (E-WEB-25)
    TX_DETEN_TRANSFERIR_PRIMERO,   // Detén Transferir primero.
    TX_ESPERA_A_QUE_TERMINE_LO_DE_ANTES,   // Espera a que termine lo de antes.
    TX_NO_SE_PUDO_GUARDAR_SE_QUEDA_COMO,   // No se pudo guardar: se queda como estaba. (E-WEB-26)
    TX_GUARDANDO_EN_LA_BOVEDA_CIFRADO,   // Guardando en la bóveda (cifrado)…
    TX_AUN_NO_HAY_CERTIFICADO_SE_CREA,   // Aún no hay certificado: se crea la primera vez que uses Transferir ...
    TX_HUELLA_SHA_256,   // Huella (SHA-256): %s
    TX_EL_CERTIFICADO_GUARDADO_NO_SE_2,   // El certificado guardado no se puede leer: se creará otro al usar ht...
    TX_CREAR_UN_CERTIFICADO_NUEVO,   // {LV_SYMBOL_REFRESH}  Crear un certificado nuevo
    TX_CERTIFICADO_NUEVO_GUARDADO,   // Certificado nuevo guardado (cifrado). La próxima vez, el navegador ...
    TX_NO_SE_PUDO_GUARDAR_EN_LA_MICROSD_3,   // No se pudo guardar en la microSD: se queda el de antes. (E-WEB-28)
    TX_SEGURO_PULSA_OTRA_VEZ,   // {LV_SYMBOL_WARNING}  ¿Seguro? Pulsa otra vez
    TX_EL_T_DECK_ESTA_OCUPADO_VUELVE_A,   // El T-Deck está ocupado: vuelve a intentarlo en un momento.
    TX_CREANDO_EL_CERTIFICADO_UNOS,   // Creando el certificado (unos segundos)…
    TX_NO_SE_PUDO_CREAR_EL_CERTIFICADO_3,   // No se pudo crear el certificado: se queda el de antes. (E-WEB-29)
    TX_NO_SE_PUDO_GUARDAR_SE_QUEDA_EL,   // No se pudo guardar: se queda el de antes. (E-WEB-30)
    TX_CERTIFICADO_PARA_HTTPS,   // Certificado (para https)
    TX_LO_CREA_ESTE_T_DECK_LA_PRIMERA,   // Lo crea este T-Deck la primera vez que se usa https y se guarda cif...
    TX_CREA_UNO_NUEVO_SOLO_SI_CREES_QUE,   // Crea uno nuevo solo si crees que alguien ha copiado la bóveda y su ...
    TX_SIN_FECHA,   // sin fecha
    TX_AUN_NO_HAY_ARCHIVOS_SUBELOS,   // Aún no hay archivos. Súbelos desde el móvil: Transferir → Por la we...
    TX_N_1_ARCHIVO_CIFRADO_EN_LA_MICROSD,   // 1 archivo, cifrado en la microSD. Pulsa para leerlo.
    TX_ARCHIVOS_CIFRADOS_EN_LA_MICROSD,   // %u archivos, cifrados en la microSD. Pulsa uno para leerlo.
    TX_NO_SE_PUDO_LEER_DE_LA_MICROSD,   // No se pudo leer de la microSD (¿dañado?). (E-WEB-31)
    TX_LEER_UN_ARCHIVO_PSRAM,   // E-WEB-07 Leer un archivo (PSRAM)
    TX_NO_HAY_MEMORIA_PARA_ABRIRLO,   // No hay memoria para abrirlo. (E-WEB-32)
    TX_VACIO,   // (vacío)
    TX_ARCHIVOS_GUARDADOS_2,   // Archivos guardados
    TX_LEER_UN_ARCHIVO,   // Leer un archivo
    TX_EL_T_DECK_SE_HA_BLOQUEADO,   // El T-Deck se ha bloqueado.
    TX_LA_BOVEDA_DE_PRUEBA_NO_ESTA,   // la bóveda de prueba no está preparada
    TX_TRANSFERIR_YA_ESTABA_ENCENDIDO,   // Transferir ya estaba encendido (¿la pantalla de Transferir abierta?)
    TX_NO_EMPIEZA,   // no empieza: %s
    TX_PRUEBA_NO_ENCENDIO_A_TIEMPO,   // prueba: no encendió a tiempo
    TX_NO_SE_ENCENDIO_2,   // no se encendió: %s
    TX_MAS_DE_90_S,   // más de 90 s
    TX_HTTPS_ENCENDIDO_EN_MS,   // https encendido en %u ms (certificado %s)
    TX_NUEVO_GUARDADO_EN_LA_BOVEDA_DE,   // nuevo, guardado en la bóveda de prueba
    TX_DE_LA_BOVEDA_DE_PRUEBA,   // de la bóveda de prueba
    TX_HTTP_ENCENDIDO_EN_MS_SIN,   // http encendido en %u ms (sin certificado)
    TX_NO_DEJA_CAMBIARLO,   // no deja cambiarlo: %s
    TX_NO_SE_GUARDO_EN_LA_BOVEDA,   // no se guardó en la bóveda
    TX_PRUEBA_TERMINADA,   // prueba terminada
    TX_NO_SE_APAGO_EN_30_S,   // no se apagó en 30 s
    TX_APAGADO_EN_MS,   // apagado en %u ms
    TX_TIENE_QUE_TENER_AL_MENOS_12,   // Tiene que tener al menos 12 caracteres.
    TX_ES_DEMASIADO_LARGA_64_CARACTERES,   // Es demasiado larga (64 caracteres como mucho).
    TX_LAS_DOS_NO_COINCIDEN_VUELVE_A,   // Las dos no coinciden: vuelve a escribirlas.
    TX_BORRANDO_LA_BOVEDA,   // Borrando la bóveda
    TX_NO_SE_PUDO_GUARDAR_EL_CONTADOR_2,   // No se pudo guardar el contador de intentos en la NVS (al entrar) (E...
    TX_NO_SE_PUDO_GUARDAR_EL_CONTADOR_3,   // No se pudo guardar el contador de intentos (NVS): no se comprueba n...
    TX_ESPERA_PARA_VOLVER_A_INTENTARLO,   // %s%sEspera %s para volver a intentarlo.
    TX_FALTA_LA_MICROSD,   // Falta la microSD
    TX_LA_BOVEDA_VIVE_EN_LA_MICROSD_Y,   // La bóveda vive en la microSD y no la encuentro.
    TX_PON_LA_TARJETA_CON_EL_T_DECK,   // Pon la tarjeta (con el T-Deck encendido vale) y pulsa Reintentar.
    TX_REINTENTAR,   // {LV_SYMBOL_REFRESH}  Reintentar
    TX_EMPEZAR_DE_CERO,   // Empezar de cero
    TX_BORRANDO_CARPETA_SEGURA_NADA_MAS,   // Borrando /carpeta_segura (nada más de la tarjeta)…
    TX_EMPEZAR_DE_CERO_2,   // {LV_SYMBOL_TRASH}  Empezar de cero
    TX_NO_SE_PUEDE_ABRIR_LA_BOVEDA,   // No se puede abrir la bóveda
    TX_VN_TITULO,   // Bóveda de una versión más nueva
    TX_VN_TEXTO,   // La bóveda de esta microSD la abrió una versión más nueva de Bóveda ...
    TX_VN_QUE_HACER,   // Para usarla, vuelve a instalar esa versión (o una más nueva). Si vo...
    TX_EN_CARPETA_SEGURA_FALTA_LA,   // En /carpeta_segura falta la cabecera de claves (claves.bvk y su cop...
    TX_SI_TIENES_UNA_COPIA_DE_LA,   // Si tienes una copia de la carpeta en el ordenador, cópiala a la mic...
    TX_BOVEDA_NUEVA,   // Bóveda nueva
    TX_NO_HAY_NINGUNA_BOVEDA_EN_ESTA,   // No hay ninguna bóveda en esta microSD. Vamos a crearla en 4 pasos:
    TX_N_1_CONTRASENA_MAESTRA_2_PREGUNTAS,   // 1. Contraseña maestra 2. Preguntas de seguridad 3. Código de coacci...
    TX_N_1_4_CONTRASENA,   // 1/4 Contraseña
    TX_MINIMO_12_CARACTERES_LO_MAS,   // Mínimo 12 caracteres. Lo más seguro y fácil de recordar: 4 o 5 pala...
    TX_CONTRASENA_MAESTRA,   // Contraseña maestra
    TX_REPITELA,   // Repítela
    TX_SIGUIENTE,   // {LV_SYMBOL_RIGHT}  Siguiente
    TX_MAYUSCULAS_DAN_IGUAL,   // Mayúsculas: dan igual
    TX_MAYUSCULAS_CUENTAN,   // Mayúsculas: cuentan
    TX_LA_PREGUNTA_1_ES_OBLIGATORIA_CON,   // La pregunta 1 es obligatoria (con su respuesta).
    TX_PREGUNTA_FALTA,   // Pregunta %u: falta %s.
    TX_LA_RESPUESTA,   // la respuesta
    TX_LA_PREGUNTA,   // la pregunta
    TX_LA_PREGUNTA_ES_DEMASIADO_LARGA,   // La pregunta %u es demasiado larga.
    TX_LA_RESPUESTA_ES_DEMASIADO_LARGA,   // La respuesta %u es demasiado larga.
    TX_N_2_4_PREGUNTAS,   // 2/4 Preguntas
    TX_PREGUNTAS_NUEVAS,   // Preguntas nuevas
    TX_NO_ABREN_LA_BOVEDA_SIRVEN_PARA,   // No abren la bóveda: sirven para comprobar que eres tú si fallas muc...
    TX_VUELVE_A_PONER_TUS_PREGUNTAS_DE,   // Vuelve a poner tus preguntas de seguridad (pueden ser las mismas de...
    TX_PREGUNTA_1_OBLIGATORIA,   // Pregunta 1 (obligatoria)
    TX_PREGUNTA_2_OPCIONAL,   // Pregunta 2 (opcional)
    TX_PREGUNTA_3_OPCIONAL,   // Pregunta 3 (opcional)
    TX_PREGUNTA,   // Pregunta
    TX_RESPUESTA,   // Respuesta
    TX_EN_LAS_RESPUESTAS_LEON_Y_LEON,   // En las respuestas, ¿«León» y «león» valen igual? Toca el botón para...
    TX_CODIGO_DE_COACCION_2,   // Código de coacción: %s
    TX_EL_CODIGO_DE_COACCION_NO_PUEDE,   // El código de coacción no puede ser tu contraseña.
    TX_CREANDO_LA_BOVEDA,   // Creando la bóveda
    TX_MIDIENDO_LA_VELOCIDAD_DE_ESTE_T,   // Midiendo la velocidad de este T-Deck…
    TX_GUARDANDO,   // Guardando
    TX_GUARDANDO_LAS_PREGUNTAS_Y_EL,   // Guardando las preguntas y el código de coacción…
    TX_N_3_4_COACCION,   // 3/4 Coacción
    TX_COACCION,   // Coacción
    TX_CREAR_LA_BOVEDA,   // {LV_SYMBOL_RIGHT}  Crear la bóveda
    TX_GUARDAR,   // {LV_SYMBOL_SAVE}  Guardar
    TX_OPCIONAL_ES_UNA_CONTRASENA_FALSA,   // Opcional. Es una contraseña falsa para cuando alguien te obligue a ...
    TX_CODIGO_DE_COACCION_OPCIONAL,   // Código de coacción (opcional)
    TX_REPITELO,   // Repítelo
    TX_N_4_4_CODIGO_DE_RECUPERACION,   // 4/4 Código de recuperación
    TX_APUNTALO_AHORA_EN_PAPEL_LETRA_A,   // Apúntalo AHORA en papel, letra a letra. Solo se enseña esta vez. Si...
    TX_SOLO_LETRAS_A_Z_Y_NUMEROS_DEL_2,   // Solo letras A-Z y números del 2 al 7 (no hay 0, 1, 8 ni 9).
    TX_YA_LO_HE_APUNTADO,   // {LV_SYMBOL_OK}  Ya lo he apuntado
    TX_NO_COINCIDE_REVISA_EL_PAPEL_CON,   // No coincide. Revisa el papel (con Atrás vuelves a ver el código).
    TX_GUARDANDO_LA_BOVEDA,   // Guardando la bóveda
    TX_GUARDANDO_EN_LA_MICROSD,   // Guardando en la microSD…
    TX_COMPRUEBA_EL_CODIGO,   // Comprueba el código
    TX_ESCRIBELO_COPIANDOLO_DE_TU_PAPEL,   // Escríbelo copiándolo de tu papel (da igual mayúsculas, espacios o g...
    TX_CODIGO_DE_RECUPERACION,   // Código de recuperación
    TX_COMPROBAR,   // {LV_SYMBOL_OK}  Comprobar
    TX_ESCRIBE_LA_CONTRASENA,   // Escribe la contraseña.
    TX_DEMASIADO_LARGA,   // Demasiado larga.
    TX_COMPROBANDO,   // Comprobando…
    TX_FALLOS_SEGUIDOS_DE,   // Fallos seguidos: %u de %u.
    TX_ENTRAR,   // {LV_SYMBOL_OK}  Entrar
    TX_HE_OLVIDADO_LA_CONTRASENA,   // He olvidado la contraseña
    TX_EL_CODIGO_TIENE_25_LETRAS_Y,   // El código tiene 25 letras y números (A-Z y 2-7), en 5 grupos de 5.
    TX_RECUPERAR,   // Recuperar
    TX_EL_CODIGO_DE_25_LETRAS_Y_NUMEROS,   // El código de 25 letras y números que apuntaste en papel. Si falla, ...
    TX_EL_CODIGO_DE_COACCION_NO_PUEDE_2,   // El código de coacción no puede ser la contraseña.
    TX_GUARDANDO_LA_CONTRASENA_NUEVA,   // Guardando la contraseña nueva…
    TX_CONTRASENA_NUEVA,   // Contraseña nueva
    TX_CODIGO_CORRECTO_PON_UNA,   // Código correcto. Pon una contraseña nueva (mínimo 12 caracteres).
    TX_CODIGO_DE_COACCION_AL_CAMBIAR_LA,   // Código de coacción: al cambiar la contraseña hay que volver a poner...
    TX_ESCRIBE_LA_RESPUESTA,   // Escribe la respuesta.
    TX_NO_SE_PUDO_GUARDAR_EL_CONTADOR_4,   // No se pudo guardar el contador de intentos en la NVS (pregunta) (E-...
    TX_LA_CABECERA_NO_TIENE_PREGUNTAS,   // La cabecera no tiene preguntas de seguridad: se borra la bóveda…
    TX_TE_QUEDAN_INTENTOS,   // Te quedan %u intentos.
    TX_SOLO_TIENES_1_INTENTO,   // Solo tienes 1 intento.
    TX_DEMASIADOS_INTENTOS,   // Demasiados intentos
    TX_LIMITE_DE_INTENTOS_SUPERADO_SI,   // Límite de intentos superado. Si fallas esta respuesta, la bóveda se...
    TX_RESPONDER,   // {LV_SYMBOL_OK}  Responder
    TX_ESTA_BOVEDA_NO_TIENE_PREGUNTAS,   // (esta bóveda no tiene preguntas de seguridad)
    TX_NO_SE_PUEDE_VINCULAR_A_ESTE_T,   // No se puede vincular a este T-Deck: usa el T-Deck donde se creó.
    TX_OTRO_T_DECK,   // Otro T-Deck
    TX_ESTA_BOVEDA_ES_DE_OTRO_T_DECK,   // Esta bóveda es de otro T-Deck. Responde a tu pregunta de seguridad;...
    TX_AVISO_DE_SEGURIDAD,   // Aviso de seguridad
    TX_LA_CABECERA_DE_CLAVES_NO_CUADRA,   // La cabecera de claves no cuadra: alguien la ha cambiado fuera de es...
    TX_TU_CONTRASENA_O_TU_CODIGO_ES,   // Tu contraseña (o tu código) es correcta y tus datos están bien. Per...
    TX_CONTINUAR,   // {LV_SYMBOL_RIGHT}  Continuar
    TX_BORRANDO_LA_BOVEDA_2,   // Borrando la bóveda…
    TX_NO_SE_PUDO_CREAR_LA_BOVEDA_FALLO,   // No se pudo crear la bóveda (fallo del generador aleatorio). (E-BOV-03)
    TX_VOLVER_A_INTENTAR,   // Volver a intentar
    TX_YA_HAY_UNA_BOVEDA_EN_ESTA,   // Ya hay una bóveda en esta microSD (¿la has cambiado?): no se ha toc...
    TX_CONTINUAR_2,   // Continuar
    TX_NO_SE_PUDO_GUARDAR_EN_LA_MICROSD_4,   // No se pudo guardar en la microSD. (E-BOV-05)
    TX_CONTRASENA_INCORRECTA,   // Contraseña incorrecta
    TX_CODIGO_INCORRECTO,   // Código incorrecto
    TX_RESPUESTA_CORRECTA_PUEDES_VOLVER,   // Respuesta correcta: puedes volver a intentarlo.
    TX_RESPUESTA_INCORRECTA_BORRANDO_LA,   // Respuesta incorrecta: borrando la bóveda (solo /carpeta_segura)…
    TX_RESPUESTA_INCORRECTA_TE_QUEDAN,   // Respuesta incorrecta. Te quedan %u intentos.
    TX_RESPUESTA_CORRECTA_AL_ENTRAR_LA,   // Respuesta correcta. Al entrar, la bóveda quedará vinculada a este T...
    TX_RESPUESTA_INCORRECTA,   // Respuesta incorrecta
    TX_ESE_CODIGO_ABRE_LA_BOVEDA_ES_TU,   // Ese código abre la bóveda: es tu contraseña. Pon otro distinto o dé...
    TX_NO_SE_PUDO_TERMINAR_EL_BORRADO,   // No se pudo terminar el borrado (¿falta la microSD?). (E-BOV-06)
    TX_REINTENTAR_2,   // Reintentar
    TX_LA_BOVEDA_ANTERIOR_SE_HA_BORRADO,   // La bóveda anterior se ha borrado.
    TX_NO_SE_PUDO_BORRAR_CARPETA_SEGURA,   // No se pudo borrar /carpeta_segura (¿falta la microSD?). (E-BOV-07)
    TX_VOLVER,   // Volver
    TX_CARPETA_SEGURA_SE_HA_BORRADO,   // /carpeta_segura se ha borrado.
    TX_SE_FALLO_LA_PREGUNTA_DE,   // Se falló la pregunta de seguridad y el borrado no terminó (¿se apag...
    TX_CALCULANDO_LAS_CLAVES_PASO_DE,   // Calculando las claves: paso %u de %u (unos %u s; cada paso tarda ~2...
    TX_BLOQUEADA_TRAS_MIN_SIN_USARLA,   // Bloqueada tras %u min sin usarla.
    TX_LLEVA_UN_SIGNO_QUE_CON_EL,   // Lleva ~ ^ ` ´ o ¨, que según el ordenador pueden salir distintos (s...
    TX_ORDENADOR_CONECTADO,   // {LV_SYMBOL_USB}  Ordenador conectado
    TX_SIN_ORDENADOR_CONECTADO,   // {LV_SYMBOL_USB}  Sin ordenador conectado
    TX_PON_EL_CURSOR_EN_EL_CAMPO_DEL,   // Pon el cursor en el campo del ordenador. Cualquier tecla cancela.
    TX_QUITANDO_EL_BLOQ_MAYUS_DEL,   // Quitando el Bloq Mayús del ordenador…
    TX_VOLVIENDO_A_PONER_EL_BLOQ_MAYUS,   // Volviendo a poner el Bloq Mayús del ordenador…
    TX_ESCRIBIENDO_NO_TOQUES_EL_T_DECK,   // Escribiendo… No toques el T-Deck: cualquier tecla cancela.
    TX_PUEDE_QUE_SE_HAYA_ESCRITO_UNA,   //  Puede que se haya escrito una parte: bórrala en el ordenador.
    TX_NO_SE_HA_ESCRITO_NADA,   //  No se ha escrito nada.
    TX_ESCRITO_EL_T_DECK_NUNCA_PULSA,   // Escrito. El T-Deck nunca pulsa Intro: púlsalo tú en el ordenador si...
    TX_CANCELADO_2,   // Cancelado.%s
    TX_SE_QUITO_EL_CABLE_USB_O_EL,   // Se quitó el cable USB (o el ordenador se durmió).%s
    TX_EL_ORDENADOR_NO_QUITO_SU_BLOQ,   // El ordenador no quitó su Bloq Mayús: quítalo tú y vuelve a probar. ...
    TX_EL_ORDENADOR_DEJO_DE_RECOGER_LAS,   // El ordenador dejó de recoger las teclas.%s
    TX_LA_BOVEDA_ESTA_BLOQUEADA_NO_SE,   // La bóveda está bloqueada: no se puede escribir nada.
    TX_NO_HAY_NINGUN_ORDENADOR,   // No hay ningún ordenador conectado. Conecta el cable USB (con la Bóv...
    TX_NO_HAY_NADA_QUE_ESCRIBIR,   // No hay nada que escribir.
    TX_NO_HAY_USUARIO_USA_ESCRIBIR,   // No hay usuario: usa «Escribir contraseña».
    TX_NO_HAY_CONTRASENA_USA_ESCRIBIR,   // No hay contraseña: usa «Escribir usuario».
    TX_ES_DEMASIADO_LARGO_PARA,   // Es demasiado largo para escribirlo (más de 300 letras).
    TX_NO_HAY_MEMORIA_PARA_PREPARAR_LO,   // No hay memoria para preparar lo que se va a escribir. (E-USB-01)
    TX_ESCRIBIR_UN_TXT_PSRAM,   // E-USB-02 usb: copia del .txt (PSRAM)
    TX_TXT_NO_SALE_1_CARACTER,   // No sale 1 carácter con el teclado %s: %s, en la línea %u.
    TX_TXT_NO_SALEN_N_CARACTERES,   // No salen %u caracteres con el teclado %s. El primero: %s, en la lín...
    TX_TXT_ESCRIBIR_EL_RESTO_1,   // «Escribir el resto» se lo salta.
    TX_TXT_ESCRIBIR_EL_RESTO_N,   // «Escribir el resto» se los salta.
    TX_ESCRIBIR_EL_RESTO,   // Escribir el resto
    TX_TXT_LLEVA_1_TABULADOR,   // Lleva 1 tabulador: saldrá con la tecla Tab.
    TX_TXT_LLEVA_N_TABULADORES,   // Lleva %u tabuladores: saldrán con la tecla Tab.
    TX_TXT_CAMBIAR_TECLADO,   // El teclado se elige en Configuración → Teclado USB.
    TX_CAR_ESPACIO_DURO,   // espacio que no se parte
    TX_CAR_GUION_INVISIBLE,   // guion invisible
    TX_CAR_ESPACIO_INVISIBLE,   // espacio invisible
    TX_CAR_BOM,   // marca invisible de principio de archivo (BOM)
    TX_CAR_INVISIBLE,   // un carácter invisible
    TX_CAR_CONTROL,   // un carácter de control
    TX_CAR_BYTE_MALO,   // un byte que no es UTF-8 válido
    TX_CAR_EMOJI,   // un emoji o un símbolo
    TX_CAR_SIN_LETRA,   // un carácter que la pantalla no puede enseñar
    TX_CAR_SEMIRRAYA,   // semirraya (guion medio)
    TX_CAR_RAYA,   // raya (guion largo)
    TX_CAR_MENOS,   // signo menos
    TX_CAR_COMILLA_SIMPLE_ABRE,   // comilla simple curva de apertura
    TX_CAR_COMILLA_SIMPLE_CIERRA,   // comilla simple curva de cierre (apóstrofo curvo)
    TX_CAR_COMILLA_DOBLE_ABRE,   // comillas dobles curvas de apertura
    TX_CAR_COMILLA_DOBLE_CIERRA,   // comillas dobles curvas de cierre
    TX_CAR_COMILLA_BAJA,   // comillas bajas
    TX_CAR_COMILLA_LATINA_ABRE,   // comillas latinas de apertura
    TX_CAR_COMILLA_LATINA_CIERRA,   // comillas latinas de cierre
    TX_CAR_PUNTOS_SUSPENSIVOS,   // puntos suspensivos (un solo carácter)
    TX_CAR_VINETA,   // viñeta (punto de lista)
    TX_CAR_EURO,   // euro
    TX_CAR_LIBRA,   // libra
    TX_CAR_YEN,   // yen
    TX_CAR_CENTAVO,   // centavo
    TX_CAR_GRADOS,   // signo de grados
    TX_CAR_ORDINAL_MASC,   // ordinal masculino
    TX_CAR_ORDINAL_FEM,   // ordinal femenino
    TX_CAR_CELSIUS,   // grados Celsius
    TX_CAR_FAHRENHEIT,   // grados Fahrenheit
    TX_CAR_COPYRIGHT,   // copyright
    TX_CAR_REGISTRADA,   // marca registrada
    TX_CAR_MARCA,   // marca comercial (TM)
    TX_CAR_MAS_MENOS,   // más o menos
    TX_CAR_POR,   // signo de multiplicar
    TX_CAR_ENTRE,   // signo de dividir
    TX_CAR_AL_CUADRADO,   // elevado a dos
    TX_CAR_AL_CUBO,   // elevado a tres
    TX_CAR_UN_MEDIO,   // un medio
    TX_CAR_UN_CUARTO,   // un cuarto
    TX_CAR_TRES_CUARTOS,   // tres cuartos
    TX_CAR_MICRO,   // micro
    TX_CAR_SECCION,   // signo de sección
    TX_CAR_PARRAFO,   // signo de párrafo
    TX_CAR_POR_MIL,   // por mil
    TX_CAR_MENOR_IGUAL,   // menor o igual
    TX_CAR_MAYOR_IGUAL,   // mayor o igual
    TX_CAR_DISTINTO,   // distinto de
    TX_CAR_APROX,   // aproximadamente igual
    TX_CAR_INFINITO,   // infinito
    TX_CAR_RAIZ,   // raíz cuadrada
    TX_CAR_PI,   // letra griega pi
    TX_CAR_FLECHA_IZQ,   // flecha a la izquierda
    TX_CAR_FLECHA_DER,   // flecha a la derecha
    TX_CAR_FLECHA_ARRIBA,   // flecha hacia arriba
    TX_CAR_FLECHA_ABAJO,   // flecha hacia abajo
    TX_CAR_VISTO,   // marca de visto
    TX_CAR_ASPA,   // aspa
    TX_CAR_ESTRELLA,   // estrella
    TX_CAR_CORAZON,   // corazón
    TX_TXT_AVISO_LARGO_MAL,   // el aviso largo no se recorre entero o los botones no quedan a la vista
    TX_TXT_NOMBRE_CARACTER_MAL,   // el aviso no enseña bien U+%04X (el carácter con su código, o su nom...
    TX_USB_EL_IDIOMA_CAMBIA_EL_TECLADO,   // cambiar el idioma cambia el teclado USB
    TX_ESCRITO_EL_ARCHIVO_1_LINEA,   // Escrito el archivo (1 salto de línea). Guárdalo en el ordenador.
    TX_TXT_SE_SALTO_1_CARACTER,   // Se saltó 1 carácter que no sale con este teclado.
    TX_TXT_SE_SALTARON_N_CARACTERES,   // Se saltaron %u caracteres que no salen con este teclado.
    TX_ESCRIBIR_CON_PARECIDOS,   // Escribir con parecidos
    TX_TXT_PARECIDOS_ESE,   // «Escribir con parecidos» lo cambia por «%s».
    TX_TXT_PARECIDOS_1_DE_N,   // «Escribir con parecidos» cambia 1 de ellos por uno parecido que sí ...
    TX_TXT_PARECIDOS_N,   // «Escribir con parecidos» cambia %u de ellos por otros parecidos que...
    TX_TXT_SE_CAMBIO_1_PARECIDO,   // Se cambió 1 carácter por uno parecido.
    TX_TXT_SE_CAMBIARON_N_PARECIDOS,   // Se cambiaron %u caracteres por otros parecidos.
    TX_TXT_ATRAS_O_RETROCESO_NO_SALE,   // el aviso no se cierra con «Atrás» o con la tecla de retroceso (foco...
    TX_TXT_PARECIDOS_MAL,   // con parecidos escribió %u teclas (debían ser %u) o no dice cuántos ...
    TX_AVISO_EDITOR_TXT_TARDARA,   // Pon el cursor en un editor de texto vacío (Bloc de notas, Mousepad)...
    TX_ESCRIBIENDO_EL_ARCHIVO_PCT,   // Escribiendo el archivo: %u %% Quedan %s. Cualquier tecla lo para.
    TX_ESCRITO_EL_ARCHIVO_N_LINEAS,   // Escrito el archivo (%u saltos de línea). Guárdalo en el ordenador.
    TX_TIEMPO_UNOS_MIN,   // unos %u min
    TX_TIEMPO_UNOS_S,   // unos %u s
    TX_ESCRIBIR_POR_USB_ARCHIVO,   // {LV_SYMBOL_USB}  Escribir por USB
    TX_ESCRIBIR_UN_TXT_INTRO_EN_CADA,   // Escribir un .txt: un Intro por línea, cuenta atrás de 5 s, por troz...
    TX_TXT_NO_SALE_LA_CUENTA_ATRAS_5,   // no sale la cuenta atrás de 5 s encima de todo
    TX_TXT_TECLAS_E_INTRO_MAL,   // escribió %u teclas (debían ser %u) y %u Intro de salto de línea, o ...
    TX_TXT_LA_COPIA_SIGUE_EN_LA_PSRAM,   // al acabar, la copia del .txt sigue en la PSRAM
    TX_TXT_UNA_TECLA_NO_LO_PARA,   // una tecla no para la escritura del .txt a medias
    TX_TXT_BLOQUEAR_NO_LO_PARA,   // bloquear no para la escritura del .txt
    TX_TXT_MAS_DE_5_MIN_NO_PREGUNTA,   // con más de 5 minutos no pregunta antes (o el foco no está en Cancelar)
    TX_UN_TXT_SUBIDO_POR_LA_WEB_SE_ESCRIBE,   // Un .txt subido por la web se escribe por USB desde el lector (tecla...
    TX_TXTW_EL_BOTON_NO_ESTA,   // el lector no abre el archivo subido o no tiene el botón «Escribir p...
    TX_TXTW_NO_LLEGA_IGUAL,   // el archivo no llega igual: %u bytes subidos y %u al abrirlo
    TX_TXTW_ESPANOL_NO_SALE_TODO,   // con el teclado español no sale todo: %u caracteres que no salen, %u...
    TX_TXTW_NO_EMPIEZA,   // con el teclado %s no empieza a escribir: %s
    TX_TXTW_TECLAS_MAL,   // con el teclado %s: %u teclas y %u Intro, en vez de %u y %u
    TX_TXTW_EN_INGLES_NO_AVISA,   // con el teclado inglés (EE. UU.): no avisa del carácter %s de la lín...
    TX_TXTW_NO_SE_PUDO_DEJAR_EL_TECLADO,   // no se pudo cambiar el teclado USB para la prueba o dejarlo como est...
    TX_TXTW_TODO_BIEN,   // prueba_es.txt (%u bytes, %u saltos de línea) llega igual; con el te...
    TX_TXT_EL_TAB_NO_AVISA_O_NO_SALE,   // un .txt con un Tab: no avisa antes o no lo escribe con la tecla Tab...
    TX_TXT_EL_CARACTER_QUE_NO_SALE_MAL,   // un carácter que no sale: el aviso no dice cuál, dónde o en singular...
    TX_TXT_TODO_BIEN_RESUMEN,   // 3 líneas y %u líneas (%u teclas, por trozos) con un Intro por línea...
    TX_ENTRAR_APROBANDO_EN_EL_TDECK,   // Entrar aprobando en el T-Deck: número, caduca, un solo uso y bloqueo
    TX_APR_NO_CREA_LA_PETICION,   // no crea la petición o el número no es el esperado (1120)
    TX_APR_DOS_PETICIONES_A_LA_VEZ,   // acepta dos peticiones a la vez
    TX_APR_OTRO_CODIGO_VE_LA_PETICION,   // con otro código se ve la petición
    TX_APR_NO_ESPERA_LA_RESPUESTA,   // la petición no espera la respuesta del T-Deck
    TX_APR_EL_SI_VALE_MAS_DE_UNA_VEZ,   // el «Sí» no llega o vale más de una vez
    TX_APR_NO_CADUCA,   // la petición no caduca a tiempo
    TX_APR_UN_SI_NO_PONE_A_CERO,   // un «Sí» no pone a cero los «No» seguidos
    TX_APR_EL_NO_NO_LLEGA,   // el «No» no llega al navegador
    TX_APR_NO_SE_BLOQUEA,   // tras %u «No» seguidos no se bloquea 5 min
    TX_APR_EL_BLOQUEO_NO_SE_ACABA,   // el bloqueo no se acaba a los 5 min
    TX_APR_OLVIDAR_DEJA_ALGO,   // al apagar Transferir queda algo de la petición
    TX_APR_NO_LEE_EL_CODIGO,   // no lee el código de la petición
    TX_APR_TODO_BIEN,   // número de 4 cifras; caduca a los %u s; el «Sí» vale una sola vez; %...
    TX_BOTONES_ESCRIBIR_POR_USB_DE_TRANSFERIR,   // Botones «Escribir por USB» de Transferir (ordenador de mentira)
    TX_BOTON_USB_DE_TRANSFERIR_MAL,   // «%s»: le llegaron %u teclas (debían ser %u), o un Intro o un Tab
    TX_BOTONES_USB_DE_TRANSFERIR_BIEN,   // clave del Wi-Fi, dirección y contraseña web: %u teclas, sin Intro n...
    TX_ENTRAR_APROBANDO_EN_EL_TDECK_DE_VERDAD,   // Entrar aprobando en el T-Deck, con el navegador de prueba
    TX_APR_MODO_MAL,   // la página no se entera de que se entra aprobando: %s
    TX_APR_ENTRA_CON_LA_CONTRASENA,   // aprobando, entra con la contraseña web (o cuenta como fallo): %s
    TX_APR_PEDIR_MAL,   // pedir permiso: %s
    TX_APR_EL_PANEL_NO_ENSENA_EL_NUMERO,   // el T-Deck no enseña «¿Dejar entrar?» con el número %s (o el foco no...
    TX_APR_NO_ESPERA,   // mientras el T-Deck no responde, no dice que espere: %s
    TX_APR_EL_NO_NO_LLEGA_2,   // el «No» no llega al navegador (o el panel sigue a la vista): %s
    TX_APR_EL_SI_NO_ABRE_LA_SESION,   // el «Sí» no abre la sesión: %s
    TX_APR_TDECK_TODO_BIEN,   // el número (%s) sale en el T-Deck; «No» no deja entrar; «Sí» abre la...
    TX_NO_SE_PUEDE_ESCRIBIR_LLEVA,   // No se puede escribir: lleva letras que no están en el teclado inglé...
    TX_NO_SE_PUEDE_ESCRIBIR_LLEVA_ALGUN,   // No se puede escribir: lleva algún carácter que no está en el teclad...
    TX_ESCRIBIR,   // Escribir
    TX_ESCRIBIR_IGUAL,   // {LV_SYMBOL_OK}  Escribir igual
    TX_CANCELAR,   // {LV_SYMBOL_CLOSE}  Cancelar
    TX_DISTRIBUCION,   // Distribución: %s
    TX_INGLES_EE_UU,   // inglés (EE. UU.)
    TX_ESPANOL_ESPANA,   // español (España)
    TX_VELOCIDAD,   // Velocidad: %s
    TX_RITMO_NATURAL,   // Ritmo natural: %s
    TX_LENTA,   // lenta
    TX_NORMAL,   // normal
    TX_NO_SE_PUDO_GUARDAR_EL_AJUSTE,   // No se pudo guardar el ajuste. (E-NVS-06)
    TX_INGLES_EE_UU_SOLO_LETRAS_SIN,   // Inglés (EE. UU.): solo letras sin tildes ni ñ, cifras y los signos ...
    TX_ESPANOL_ESPANA_EL_ORDENADOR,   // Español (España): el ordenador también tiene que tener el teclado e...
    TX_LENTA_UNAS_8_LETRAS_POR_SEGUNDO,   // Lenta: unas 8 letras por segundo, por si el ordenador se come alguna.
    TX_NORMAL_UNAS_20_LETRAS_POR,   // Normal: unas 20 letras por segundo.
    TX_RITMO_NATURAL_EL_TIEMPO_ENTRE,   // Ritmo natural: el tiempo entre una tecla y la siguiente cambia un p...
    TX_SIN_RITMO_NATURAL_LA_MISMA,   // Sin ritmo natural: la misma pausa entre todas las teclas (lo más rá...
    TX_TEXTO_DE_PRUEBA,   // Texto de prueba
    TX_POR_EL_CABLE_USB_EL_T_DECK_ES_2,   // Por el cable USB, el T-Deck es solo un teclado: en cada contraseña ...
    TX_ESCRIBIR_UN_TEXTO_DE_PRUEBA,   // {LV_SYMBOL_KEYBOARD}  Escribir un texto de prueba
    TX_EL_ORDENADOR_TIENE_QUE_TENER_LA,   // El ordenador tiene que tener la misma distribución de teclado que e...
    TX_CON_EL_ESPANOL_CINCO_SIGNOS,   // Con el español, cinco signos pueden salir distintos según el ordena...
    TX_EL_BLOQ_MAYUS_DEL_ORDENADOR_SE,   // El Bloq Mayús del ordenador se quita antes de escribir y se vuelve ...
    TX_CONECTA_EL_CABLE_USB_SOLO_CUANDO,   // Conecta el cable USB solo cuando la Bóveda ya esté en marcha, y sol...
    TX_TECLAS_PULSADAS_SE_ESPERABAN,   // %s: %u teclas pulsadas, se esperaban %u
    TX_LA_TECLA_ES_Y_DEBIA_SER,   // %s: la tecla %u es %02X+%02X y debía ser %02X+%02X
    TX_EL_USB_NO_SE_ENCENDIO_AL,   // el USB no se encendió al arrancar
    TX_SE_PRESENTA_COMO_DEBE_SER_303A,   // se presenta como %04X:%04X (debe ser 303A:4004)
    TX_CLASE_DEL_DISPOSITIVO_DEBE_SER,   // clase del dispositivo %02X (debe ser 00: la dice la interfaz)
    TX_TECLADO_Y_RATON_DENTRO_MAL,   // dentro hay %u teclados, %u ratones y %u cosas más (debe ser 1, 1 y 0)
    TX_INTERFACES_DE_TECLADO_DEBE_SER_1,   // %u interfaces, %u de teclado (debe ser 1 y 1: nada más que el tecla...
    TX_LLEVA_UN_DESCRIPTOR_DE_VARIAS,   // lleva un descriptor de varias funciones juntas (IAD): no debe
    TX_EL_NUMERO_DE_SERIE_ES_LA_MAC_DEL,   // el número de serie es la MAC del T-Deck: no debe
    TX_NUMERO_DE_SERIE_DEBE_SER_0001,   // número de serie «%s» (debe ser «0001», fijo)
    TX_N_303A_4004_VERSION_1_INTERFAZ,   // 303A:4004, versión %X.%02X, 1 interfaz (teclado y ratón), sin puert...
    TX_NINGUNO_AHORA,   // ninguno ahora
    TX_CONECTADO,   // conectado
    TX_COMPILADO_CON_PUERTO_SERIE,   // compilado con puerto serie, pendrive o DFU por USB
    TX_LOS_CABLES_USB_DEL_CHIP_SIGUEN,   // los cables USB del chip siguen en el USB de fábrica (el que deja re...
    TX_ESTA_PUESTO_EL_AVISO_DE_ARRANCAR,   // está puesto el aviso de «arrancar en modo descarga»
    TX_COMPILADO_SIN_PUERTO_SERIE,   // compilado sin puerto serie, pendrive ni DFU; los cables USB van al ...
    TX_LO_PIDIO_UN_ORDENADOR_POR_USB,   // LO PIDIÓ UN ORDENADOR POR USB (antes de que arrancara la Bóveda)
    TX_NO_LO_PIDIO_UN_ORDENADOR_POR_USB,   // no lo pidió un ordenador por USB
    TX_NO_HAY_MEMORIA_PSRAM,   // no hay memoria (PSRAM)
    TX_NO_SE_PUDO_PREPARAR_ESPANOL,   // no se pudo preparar (español)
    TX_NO_TERMINO_DE_ESCRIBIR_ESPANOL,   // no terminó de escribir (español)
    TX_ESPANOL,   // español
    TX_SE_QUEDO_UNA_TECLA_PULSADA_O,   // se quedó una tecla pulsada o pulsó Intro
    TX_NO_SE_PUDO_PREPARAR_INGLES,   // no se pudo preparar (inglés)
    TX_NO_TERMINO_DE_ESCRIBIR_INGLES,   // no terminó de escribir (inglés)
    TX_INGLES,   // inglés
    TX_NO_TERMINO_DE_ESCRIBIR_INGLES_2,   // no terminó de escribir (inglés, normal)
    TX_LENTA_NO_ES_MAS_LENTA_QUE_NORMAL,   // «Lenta» no es más lenta que «Normal»
    TX_AB1N_A_EN_ESPANOL_Y_A_Z_EN,   // «Ab1ñ@á» en español y «A@z;» en inglés: cada tecla con sus modifica...
    TX_NO_SE_PUDO_PREPARAR,   // no se pudo preparar
    TX_NO_TERMINO_DE_ESCRIBIR,   // no terminó de escribir
    TX_TAB_EN_LA_TECLA_DEBE_HABER_1,   // %u Tab (en la tecla %u): debe haber 1, tras «usuario»
    TX_PULSO_INTRO,   // pulsó Intro
    TX_UN_SALTO_DE_LINEA_O_UN_TAB,   // un salto de línea o un Tab dentro del texto no se rechaza
    TX_EMPIEZA_A_ESCRIBIR_UN_TEXTO_CON,   // empieza a escribir un texto con salto de línea
    TX_EL_TECLADO_USB_DE_VERDAD_ACEPTA,   // el teclado USB de verdad acepta un Intro
    TX_UN_SOLO_TAB_ENTRE_USUARIO_Y,   // un solo Tab, entre usuario y contraseña; un texto con salto de líne...
    TX_LA_N_EN_INGLES_NO_SE_RECHAZA,   // la ñ en inglés no se rechaza
    TX_EMPIEZA_A_ESCRIBIR_UNA_N_EN,   // empieza a escribir una ñ en inglés
    TX_LA_EN_ESPANOL_NO_SALE_COMO,   // la «~» en español no sale como dudosa
    TX_UNA_FACIL_DE_RECORDAR_NO_SALE,   // una «Fácil de recordar» no sale igual en inglés
    TX_EL_TEXTO_DE_PRUEBA_EN_ESPANOL_NO,   // el texto de prueba en español no se puede escribir entero
    TX_EL_TEXTO_DE_PRUEBA_EN_INGLES_NO,   // el texto de prueba en inglés no se puede escribir entero
    TX_LA_N_EN_INGLES_NO_SE_ESCRIBE_LA,   // la ñ en inglés no se escribe; la «~» en español avisa antes; «Fácil...
    TX_CON_BLOQ_MAYUS,   // con Bloq Mayús
    TX_EL_BLOQ_MAYUS_DEL_ORDENADOR_NO,   // el Bloq Mayús del ordenador no quedó como estaba
    TX_CON_UN_BLOQ_MAYUS_QUE_NO_SE,   // con un Bloq Mayús que no se quita, no avisa
    TX_CON_UN_BLOQ_MAYUS_QUE_NO_SE_2,   // con un Bloq Mayús que no se quita, escribió algo
    TX_BLOQ_MAYUS_AB_BLOQ_MAYUS_Y_QUEDA,   // Bloq Mayús → «Ab» → Bloq Mayús, y queda como estaba; si el ordenado...
    TX_CANCELAR_NO_PARA,   // cancelar no para
    TX_AL_CANCELAR_TECLAS,   // al cancelar: %u teclas, %s
    TX_EL_PLAN_SIGUE_EN_LA_RAM,   // el plan sigue en la RAM
    TX_UNA_TECLA_PULSADA,   // una tecla pulsada
    TX_AL_QUITAR_EL_CABLE_NO_PARA_O_EL,   // al quitar el cable no para (o el plan sigue en la RAM)
    TX_SI_EL_ORDENADOR_NO_RECOGE_LAS,   // si el ordenador no recoge las teclas, no para
    TX_CANCELAR_PARA_TRAS_3_TECLAS_Y,   // cancelar para tras 3 teclas y suelta todo; quitar el cable para (a ...
    TX_NO_SALE_LA_CUENTA_ATRAS_3_ENCIMA,   // no sale la cuenta atrás (3) encima, con el teclado para ella
    TX_SE_CANCELA_SOLA_SIN_TOCAR_NADA,   // se cancela sola, sin tocar nada
    TX_UNA_TECLA_NO_LA_CANCELA_O,   // una tecla no la cancela (o escribió algo)
    TX_AL_CANCELAR_EL_TECLADO_NO_VUELVE,   // al cancelar, el teclado no vuelve a la pantalla de antes
    TX_ATRAS_NO_LA_CANCELA,   // Atrás no la cancela
    TX_NO_TERMINA_DE_ESCRIBIR,   // no termina de escribir: %s
    TX_ESCRIBIO_TECLAS_DEBIAN_SER_11,   // escribió %u teclas (debían ser 11, sin Intro)
    TX_CON_NO_AVISA_ANTES_O_EL_FOCO_NO,   // con «~» no avisa antes (o el foco no está en «Cancelar»)
    TX_CANCELAR_DEL_AVISO_NO_CANCELA,   // «Cancelar» del aviso no cancela
    TX_CUENTA_ATRAS_DE_3_S_ENCIMA_DE,   // cuenta atrás de 3 s encima de todo; una tecla y Atrás la cancelan s...
    TX_CON_LA_BOVEDA_BLOQUEADA_EMPIEZA,   // con la bóveda bloqueada empieza a escribir
    TX_BLOQUEAR_EN_MITAD_DE_LA_CUENTA,   // bloquear en mitad de la cuenta atrás no la para
    TX_SIN_ORDENADOR_EMPIEZA_A_ESCRIBIR,   // sin ordenador empieza a escribir
    TX_LOS_BOTONES_NO_SE_PINTAN_EN_GRIS,   // los botones no se pintan en gris sin ordenador y en color con él
    TX_BLOQUEADA_NO_EMPIEZA_Y_BLOQUEAR,   // bloqueada no empieza y bloquear la para; sin ordenador no empieza; ...
    TX_EL_PLAN_NO_ESTA_EN_LA_PSRAM,   // el plan no está en la PSRAM
    TX_NO_EMPIEZA_2,   // no empieza
    TX_LAS_TECLAS_YA_ESCRITAS_NO_SE,   // las teclas ya escritas no se borran de la RAM
    TX_AL_ACABAR_EL_PLAN_SIGUE_EN_LA,   // al acabar, el plan sigue en la RAM
    TX_LA_RAM_INTERNA_LIBRE_BAJO_BYTES,   // la RAM interna libre bajó %ld bytes
    TX_EL_PLAN_VA_EN_LA_PSRAM_CADA,   // el plan va en la PSRAM, cada tecla se borra al escribirla y al acab...
    TX_LA_DISTRIBUCION_O_LA_VELOCIDAD,   // la distribución, la velocidad o el ritmo no se guardan en la NVS
    TX_NO_SE_PUDIERON_DEJAR_COMO,   // no se pudieron dejar como estaban
    TX_SE_GUARDAN_EN_LA_NVS_CLAVE_USB_Y,   // se guardan en la NVS (clave «usb») y quedan como estaban: %s, %s, r...
    TX_SIN_RITMO_NATURAL_LAS_PAUSAS_NO,   // sin ritmo natural, las pausas no son todas iguales (%u y %u ms)
    TX_CON_RITMO_NATURAL_UNA_PAUSA_SE,   // con ritmo natural, una pausa se sale de lo previsto: %u ms (debe ir...
    TX_CON_RITMO_NATURAL_LAS_PAUSAS_CASI,   // con ritmo natural, las pausas casi no cambian (%u distintas)
    TX_CON_RITMO_NATURAL_LA_MEDIA,   // con ritmo natural, la media de las pausas es %u ms (debe ir de %u a...
    TX_PAUSAS_DE_A_MS_MEDIA_SIN_RITMO,   // pausas de %u a %u ms (media: %u; sin ritmo natural, siempre %u), %u...
    TX_GRABANDO_SI_SE_CORTO_LA_LUZ_SE,   // %s%sgrabando… (si se cortó la luz, se cerrará con lo grabado)
    TX_RECUPERADA_TRAS_UN_CORTE,   //  · recuperada tras un corte
    TX_NO_SE_PUDO_GUARDAR_EN_LA_MICROSD_5,   // No se pudo guardar en la microSD: no se ha grabado nada. (E-AUD-06)
    TX_UN_MOMENTO_ESTA_TERMINANDO_OTRA,   // Un momento: está terminando otra cosa.
    TX_GUARDANDO_VUELVE_A_INTENTARLO_EN,   // Guardando… Vuelve a intentarlo en un momento.
    TX_YA_HAY_200_GRABACIONES_BORRA,   // Ya hay 200 grabaciones: borra alguna para grabar otra.
    TX_NO_SE_PUEDE_LEER_EL_ESPACIO,   // No se puede leer el espacio libre de la microSD. (E-AUD-07)
    TX_QUEDA_MUY_POCO_ESPACIO_EN_LA,   // Queda muy poco espacio en la microSD: no se puede grabar. Borra alg...
    TX_NO_HAY_MEMORIA_PSRAM_PARA_GRABAR,   // No hay memoria (PSRAM) para grabar. (E-AUD-08)
    TX_EL_GENERADOR_ALEATORIO_NO_2,   // El generador aleatorio no responde: no se puede cifrar. (E-TRNG-12)
    TX_NO_SE_PUDO_CREAR_LA_CARPETA_DE,   // No se pudo crear la carpeta de las grabaciones en la microSD. (E-AU...
    TX_NO_SE_PUEDE_GRABAR,   // No se puede grabar: %s.
    TX_NO_HAY_MEMORIA_PARA_GRABAR,   // No hay memoria para grabar. (E-AUD-10)
    TX_POCO_ESPACIO_EN_LA_MICROSD_SOLO,   // Poco espacio en la microSD: solo caben %s. Se parará sola entonces.
    TX_OJO_LA_MICROSD_IBA_LENTA_Y_SE,   //  Ojo: la microSD iba lenta y se perdió sonido.
    TX_OJO_SE_PERDIERON_TROCITOS_DE,   //  Ojo: se perdieron %lu trocitos de sonido.
    TX_SIN_CORTES,   //  Sin cortes.
    TX_GRABACION_GUARDADA,   // Grabación guardada (%s).%s%s
    TX_EL_SONIDO_LLEGO_AL_TOPE_SONARA,   //  El sonido llegó al tope (sonará rasgado): prueba «Micrófono: Baja».
    TX_LA_GRABACION_ESTA_EN_LA_MICROSD,   // La grabación está en la microSD, pero no se pudo apuntar en la list...
    TX_LA_MICROSD_FALLO_AL_GUARDAR_EL,   // La microSD falló al guardar el sonido: se conservará lo grabado has...
    TX_NO_SE_PUEDE_ESCUCHAR,   // No se puede escuchar: %s.
    TX_NO_HAY_MEMORIA_PSRAM_PARA,   // No hay memoria (PSRAM) para escuchar. (E-AUD-13)
    TX_UN_MOMENTO_LA_TAREA_DE_FONDO,   // Un momento: la tarea de fondo está ocupada.
    TX_ESTA_GRABACION_ESTA_DANADA_A,   // Esta grabación está dañada a partir de aquí (no descifra): se ha pa...
    TX_ESTA_GRABACION_ESTA_DANADA_UN,   // Esta grabación está dañada (un trozo no descifra): se ha parado. (E...
    TX_AL_SONAR_SE_CORTO_VECES_SIN,   // Al sonar se cortó %lu veces (%lu sin sonido a tiempo).
    TX_HA_SONADO_ENTERA_SIN_CORTES,   // Ha sonado entera, sin cortes.
    TX_GRABACION_BORRADA_SOBRESCRITA,   // Grabación borrada (sobrescrita con ceros y borrada).
    TX_GRABACION_BORRADA_DE_LA_MICROSD,   // Grabación borrada de la microSD; la lista se arreglará al volver a ...
    TX_BORRADA_SIN_SOBRESCRIBIR_ENTERA,   // Borrada de la microSD, pero la tarjeta falló al sobrescribirla con ...
    TX_BORRANDO_EN_UN_MOMENTO,   // Borrando en un momento…
    TX_BORRANDO_DE_FORMA_SEGURA,   // Borrando de forma segura (sobrescribiendo con ceros)…
    TX_BORRANDO_DE_FORMA_SEGURA_2,   // Borrando de forma segura… %u %%
    TX_NO_SE_PUDO_BORRAR_DE_LA_MICROSD,   // No se pudo borrar de la microSD (¿se ha quitado?). La grabación sig...
    TX_BORRAR_SE_SOBRESCRIBE_CON_CEROS,   // ¿Borrar «%s»? Se sobrescribe con ceros y se borra. No se puede desh...
    TX_BORRAR_4,   // {LV_SYMBOL_TRASH}  Borrar
    TX_CANCELAR_2,   // Cancelar
    TX_NOMBRE_GUARDADO,   // Nombre guardado.
    TX_NO_SE_PUDO_GUARDAR_EL_NOMBRE_EN,   // No se pudo guardar el nombre en la microSD. (E-AUD-17)
    TX_ESCRIBE_UN_NOMBRE,   // Escribe un nombre.
    TX_GUARDANDO_OTRA_COSA_VUELVE_A,   // Guardando otra cosa: vuelve a intentarlo en un momento.
    TX_PARAR_Y_GUARDAR,   // Parar y guardar
    TX_GUARDANDO_2,   // Guardando…
    TX_GRABAR,   // Grabar
    TX_TECLA_DEL_MICROFONO_EMPIEZA_Y_2,   // Tecla del micrófono: empieza y para. Hasta 2 horas.
    TX_TECLA_DEL_MICROFONO_EMPIEZA_Y_3,   // Tecla del micrófono: empieza y para. Queda muy poco espacio en la m...
    TX_TECLA_DEL_MICROFONO_EMPIEZA_Y_4,   // Tecla del micrófono: empieza y para. Hasta 2 horas por grabación.
    TX_TECLA_DEL_MICROFONO_EMPIEZA_Y_5,   // Tecla del micrófono: empieza y para. Hasta %s (lo que cabe en la mi...
    TX_CIFRADO_MIENTRAS_GRABA_BLOQUEAR,   // Cifrado mientras graba. Salir o la tecla del micrófono lo paran y l...
    TX_GRABANDO_TIEMPO,   // GRABANDO  %s / %s
    TX_AUN_NO_HAY_GRABACIONES,   // Aún no hay grabaciones.
    TX_GRABADORA,   // Grabadora
    TX_GRABANDO_0_00,   // GRABANDO  0:00
    TX_MICROFONO_2,   // Micrófono:
    TX_GRABACIONES,   // Grabaciones
    TX_YA_NO_ESTA,   // (ya no está)
    TX_PAUSA,   // {LV_SYMBOL_PAUSE}  Pausa
    TX_ESCUCHAR,   // {LV_SYMBOL_PLAY}  Escuchar
    TX_VOLUMEN,   // Volumen %u
    TX_GUARDAR_O_DESCARTAR_CAMBIOS_HAS,   // ¿Guardar o descartar cambios? Has cambiado el nombre de la grabación.
    TX_DESCARTAR,   // Descartar
    TX_SEGUIR_AQUI,   // Seguir aquí
    TX_ESCUCHAR_2,   // Escuchar
    TX_VOLUMEN_2,   // Volumen
    TX_NOMBRE,   // Nombre:
    TX_NOMBRE_DE_LA_GRABACION,   // Nombre de la grabación
    TX_GUARDAR_NOMBRE,   // {LV_SYMBOL_SAVE}  Guardar nombre
    TX_BORRAR_BORRADO_SEGURO,   // {LV_SYMBOL_TRASH}  Borrar (borrado seguro)
    TX_YA_VAN_2_HORAS_LO_MAXIMO_SE_HA,   // Ya van 2 horas (lo máximo): se ha parado y guardado.
    TX_NO_CABE_MAS_EN_LA_MICROSD_SE_HA,   // No cabe más en la microSD: se ha parado y guardado.
    TX_BATERIA_MUY_BAJA_SE_HA_PARADO_Y,   // Batería muy baja: se ha parado y guardado lo grabado.
    TX_NO_LLEGA_SONIDO_DEL_MICROFONO,   // No llega sonido del micrófono (por ninguna de sus dos parejas).
    TX_LA_GRABADORA_SIGUE_OCUPADA,   // la Grabadora sigue ocupada (guardando, recuperando o borrando) tras...
    TX_LA_BOVEDA_DE_PRUEBA_NO_ESTA_2,   // la bóveda de prueba no está lista
    TX_BOVEDA_DE_PRUEBA_EN,   // bóveda de prueba en %s
    TX_LA_PRUEBA_SE_CORTO_SE_BLOQUEO_LA,   // la prueba se cortó (¿se bloqueó la bóveda?): no se ha tocado nada
    TX_AL_TERMINAR_LA_GRABADORA_SE,   // al terminar, la Grabadora se queda ocupada
    TX_NO_EMPIEZA_A_GRABAR,   // no empieza a grabar: %s
    TX_NO_LLEGA_A_GRABAR_PASO,   // no llega a grabar (paso %d)
    TX_NO_TERMINA_DE_GUARDAR_PASO,   // no termina de guardar (paso %d)
    TX_NO_ESTA_EN_LA_LISTA_2,   // no está en la lista
    TX_SIGUE_GRABANDO_EN_LA_LISTA,   // sigue «grabando» en la lista
    TX_LA_GRABACION_NO_ESTA_EN_LA_LISTA,   // la grabación no está en la lista
    TX_EL_WAV_NO_SE_ABRE_NO_DESCIFRA_O,   // el .wav no se abre (¿no descifra o le falta el final?)
    TX_LA_LISTA_DICE_BYTES_Y_EL_ARCHIVO,   // la lista dice %lu bytes y el archivo %lu
    TX_UN_BLOQUE_NO_DESCIFRA_A_PARTIR,   // un bloque no descifra (a partir del byte %lu del .wav)
    TX_EL_WAV_TIENE_BYTES_Y_DEBERIA,   // el .wav tiene %lu bytes y debería tener %lu
    TX_LA_CABECERA_DEL_WAV_NO_ES_LA,   // la cabecera del .wav no es la esperada
    TX_LA_MUESTRA_NO_ES_LA_QUE_SE_GRABO,   // la muestra %lu no es la que se grabó
    TX_GRABANDO,   // GRABANDO
    TX_MIENTRAS_GRABA_NO_ESTA_APUNTADA,   // mientras graba no está apuntada como «grabando» en la lista
    TX_MIENTRAS_GRABA_NO_SE_VE_EL_AVISO,   // mientras graba no se ve el aviso «GRABANDO»
    TX_MIENTRAS_GRABA_EL_BOTON_NO_DICE,   // mientras graba el botón no dice «Parar y guardar»
    TX_AL_PARAR_SIGUE_EL_AVISO_GRABANDO,   // al parar sigue el aviso «GRABANDO»
    TX_HAY_GRABACIONES_NUEVAS_EN_VEZ_DE,   // hay %u grabaciones nuevas en vez de 1
    TX_NO_QUEDA_COMO_GUARDADA_EN_LA,   // no queda como guardada en la lista
    TX_TIENE_BYTES_DE_AUDIO_ESPERABA_1,   // tiene %lu bytes de audio (esperaba ~1,5–3 s)
    TX_SE_PERDIERON_BYTES_DE_AUDIO,   // se perdieron %lu bytes de audio
    TX_EL_ARCHIVO_MIDE_BYTES_Y_DEBERIA,   // el archivo mide %ld bytes y debería medir %lu
    TX_NO_SE_PUEDE_LEER_EL_ARCHIVO,   // no se puede leer el archivo
    TX_LA_CABECERA_DEL_ARCHIVO_NO_ES_LA,   // la cabecera del archivo no es la de una grabación cifrada
    TX_EL_SONIDO_SE_LEE_SIN_CIFRAR_EN,   // ¡el sonido se lee sin cifrar en la microSD!
    TX_CIFRADOS_EN_BLOQUES_AVISO_ROJO,   // %s cifrados en %lu bloques; aviso rojo visible; descifra igual, sin...
    TX_FALTA_LA_GRABACION_DE_LA_PRUEBA,   // falta la grabación de la prueba anterior
    TX_NO_EMPIEZA_A_SONAR,   // no empieza a sonar: %s
    TX_NO_USA_LA_COPIA_DE_LA_PSRAM_NO,   // no usa la copia de la PSRAM (¿no hay memoria?)
    TX_PAUSA_2,   // Pausa
    TX_MIENTRAS_SUENA_EL_BOTON_NO_DICE,   // mientras suena, el botón no dice «Pausa»
    TX_TARDA_MAS_DE_0_5_S_EN_EMPEZAR_A,   // tarda más de 0,5 s en empezar a sonar
    TX_GP_LLAVE_NO_SE_PREPARA,   // al abrir la grabación no se prepara su clave (así tardaría en empez...
    TX_GP_TARDA_EN_EMPEZAR,   // tarda %lu ms en empezar a sonar (con la clave preparada no debería ...
    TX_PAUSA_NO_PARA,   // «Pausa» no para
    TX_CON_LA_PAUSA_SE_SUELTA_LA_COPIA,   // con la pausa se suelta la copia (debe quedarse hasta terminar o salir)
    TX_LA_PAUSA_NO_RECUERDA_POR_DONDE,   // la pausa no recuerda por dónde iba (byte %lu; iba por el %lu)
    TX_NO_TERMINA_DE_SONAR,   // no termina de sonar
    TX_NO_LLEGA_AL_FINAL,   // no llega al final: %s
    TX_AL_SONAR_SE_CORTO_VECES_SIN_2,   // al sonar se cortó %lu veces (%lu sin sonido a tiempo)
    TX_AL_TERMINAR_NO_VUELVE_AL,   // al terminar no vuelve al principio
    TX_AL_TERMINAR_NO_SE_SUELTA_LA,   // al terminar no se suelta la copia de la PSRAM
    TX_TRAS_ESCUCHAR_FALTAN_B_DE_RAM,   // tras escuchar faltan %ld B de RAM interna
    TX_EMPIEZA_EN_MS_ENTERA_SIN_CORTES,   // empieza en %lu ms; entera sin cortes desde la copia de la PSRAM (re...
    TX_FALTA_LA_GRABACION_DE_LA_PRIMERA,   // falta la grabación de la primera prueba
    TX_USA_LA_COPIA_AUNQUE_SE_PIDIO_SIN,   // usa la copia aunque se pidió sin ella
    TX_SIN_COPIA_COMO_LAS_GRABACIONES,   // sin copia (como las grabaciones de más de 2 min): descifrando de la...
    TX_NO_SE_PUDO_ESCRIBIR_LA_GRABACION,   // no se pudo escribir la grabación de prueba en la microSD
    TX_PRUEBA_LARGA,   // Prueba larga
    TX_NO_EMPIEZA_A_SONAR_CON_LA_COPIA,   // no empieza a sonar con la copia: %s
    TX_EL_SALTO_ATRAS_PARA_EL_SONIDO,   // el salto atrás para el sonido
    TX_N_10_S_NO_VUELVE_AL_PRINCIPIO_BYTE,   // −10 s no vuelve al principio (byte %lu)
    TX_LO_DESCIFRADO_EN_LA_PSRAM_NO_ES,   // lo descifrado en la PSRAM no es lo que se grabó
    TX_LA_COPIA_NO_LLEGA_A_ESTAR_ENTERA,   // la copia no llega a estar entera mientras suena
    TX_N_8_S_EMPIEZA_EN_MS_DESCIFRADA,   // 8 s: empieza en %lu ms, descifrada entera en %lu ms mientras suena ...
    TX_NO_SUENA_CON_LA_COPIA,   // no suena con la copia: %s
    TX_AL_SALIR_LA_COPIA_NO_SE_SUELTA,   // al salir, la copia no se suelta
    TX_AL_SALIR_LA_COPIA_NO_QUEDA_A,   // al salir, la copia no queda a cero (%lu de %lu bytes)
    TX_EN_LA_PAUSA_NO_SE_QUEDA_LA_COPIA,   // en la pausa no se queda la copia
    TX_AL_BLOQUEAR_LA_COPIA_NO_SE,   // al bloquear, la copia no se suelta
    TX_AL_BLOQUEAR_LA_COPIA_NO_QUEDA_A,   // al bloquear, la copia no queda a cero (%lu de %lu bytes)
    TX_LA_SEGUNDA_NO_SUENA_CON_LA_COPIA,   // la segunda no suena con la copia
    TX_EL_BORRADO_NO_TERMINA,   // el borrado no termina
    TX_AL_BORRARLA_LA_COPIA_NO_QUEDA_A,   // al borrarla, la copia no queda a cero (%lu de %lu bytes)
    TX_LA_GRABACION_BORRADA_SIGUE_EN_LA,   // la grabación borrada sigue en la lista
    TX_FALTAN_B_DE_PSRAM_TRAS_SOLTAR,   // faltan %ld B de PSRAM tras soltar las copias
    TX_A_CERO_COMPROBADO_BYTE_A_BYTE,   // a cero (comprobado byte a byte: %lu bytes) y soltada al salir, al b...
    TX_WAV_DE_BYTES_16_KHZ_MONO,   // .wav de %lu bytes (16 kHz, mono): cabecera bien y cada muestra igua...
    TX_FUERA_DE_LA_GRABADORA_LA_TECLA,   // fuera de la Grabadora, la tecla del micrófono se pone a grabar
    TX_LA_TECLA_NO_EMPIEZA_A_GRABAR,   // la tecla no empieza a grabar: %s
    TX_LA_TECLA_NO_PARA_LA_GRABACION,   // la tecla no para la grabación
    TX_NO_APARECE_LA_GRABACION_NUEVA_EN,   // no aparece la grabación nueva en la lista
    TX_LA_GRABACION_NO_SE_GUARDO_BIEN,   // la grabación no se guardó bien
    TX_EMPIEZA_Y_PARA_CON_LA_TECLA,   // empieza y para con la tecla (%s); fuera de su pantalla no hace nada
    TX_CON_LA_MICROSD_CASI_LLENA_SE,   // con la microSD casi llena se pone a grabar
    TX_MUY_POCO_ESPACIO,   // muy poco espacio
    TX_CON_LA_MICROSD_CASI_LLENA_NO,   // con la microSD casi llena no avisa (dice «%s»)
    TX_CON_LA_MICROSD_CASI_LLENA_APUNTA,   // con la microSD casi llena apunta una grabación
    TX_CON_1_GB_LIBRE_NO_EMPIEZA,   // con 1 GB libre no empieza: %s
    TX_NO_TERMINA_DE_GUARDAR,   // no termina de guardar
    TX_CON_1_GB_LIBRE_EL_LIMITE_ES,   // con 1 GB libre el límite es %lu bytes, no 2 h
    TX_CON_1_GB_LIBRE_AVISA_DE_POCO,   // con 1 GB libre avisa de poco espacio
    TX_CON_40_S_LIBRES_NO_EMPIEZA,   // con 40 s libres no empieza: %s
    TX_SOLO_CABEN_0_40,   // solo caben 0:40
    TX_CON_40_S_LIBRES_EL_LIMITE_ES,   // con 40 s libres el límite es %lu bytes
    TX_CON_40_S_LIBRES_NO_AVISA,   // con 40 s libres no avisa («%s»)
    TX_NO_SE_PARA_SOLA_AL_LLEGAR_AL,   // no se para sola al llegar al límite
    TX_AL_LLEGAR_AL_LIMITE_NO_SE_GUARDA,   // al llegar al límite no se guarda
    TX_AL_LLEGAR_AL_LIMITE_GUARDA_BYTES,   // al llegar al límite guarda %lu bytes en vez de 40000
    TX_CASI_LLENA_AVISA_Y_NO_GRABA_CON,   // casi llena: avisa y no graba; con 40 s: avisa y para ahí; el límite...
    TX_NO_LLEGA_A_GRABAR,   // no llega a grabar
    TX_EL_BLOQUEO_SE_QUEDA_ESPERANDO_A,   // el bloqueo se queda esperando a la Grabadora
    TX_AL_BLOQUEAR_NO_SE_GUARDA_LO,   // al bloquear no se guarda lo grabado
    TX_TRAS_RELEER_LA_BASE_DE_DATOS_NO,   // tras releer la base de datos no está como guardada
    TX_AL_BLOQUEAR_SIGUE_GRABANDO,   // con la clave pública; al bloquear sigue grabando sin la bóveda y, a...
    TX_NO_ESCRIBE_EN_LA_MICROSD,   // no escribe en la microSD
    TX_EL_ESCRITOR_NO_PARA,   // el escritor no para
    TX_NO_SE_PUDO_PREPARAR_EL_CORTE_EN,   // no se pudo preparar el corte en la tarjeta
    TX_TRAS_EL_CORTE_NO_ESTA_COMO,   // tras el corte no está como «grabando» en la lista
    TX_LA_GRABACION_CORTADA_SE_BORRO_EN,   // la grabación cortada se borró en vez de recuperarse
    TX_LA_GRABACION_CORTADA_NO_SE,   // la grabación cortada no se recupera
    TX_NO_QUEDA_MARCADA_COMO_RECUPERADA,   // no queda marcada como «recuperada»
    TX_RECUPERA_BYTES_Y_HABIA_ENTEROS,   // recupera %lu bytes y había %lu enteros
    TX_LO_RECUPERADO_NO_SE_GUARDO_EN_LA,   // lo recuperado no se guardó en la lista
    TX_SE_CERRO_CON_LO_GRABADO_BLOQUES,   // se cerró con lo grabado (%s, %lu bloques enteros); el trozo a media...
    TX_NO_NOTA_QUE_EL_NOMBRE_HA,   // no nota que el nombre ha cambiado
    TX_SALE_SIN_PREGUNTAR_GUARDAR_O,   // sale sin preguntar «¿Guardar o descartar?»
    TX_DESCARTAR_NO_DEJA_EL_NOMBRE_DE,   // «Descartar» no deja el nombre de antes
    TX_LA_SEGUNDA_VEZ_SALE_SIN,   // la segunda vez sale sin preguntar
    TX_EL_NOMBRE_NO_TERMINA_DE,   // el nombre no termina de guardarse
    TX_GUARDAR_NO_CAMBIA_EL_NOMBRE,   // «Guardar» no cambia el nombre
    TX_EL_NOMBRE_NUEVO_NO_LLEGO_A_LA,   // el nombre nuevo no llegó a la tarjeta
    TX_BORRAR_NO_PREGUNTA_ANTES,   // «Borrar» no pregunta antes
    TX_EL_ARCHIVO_SIGUE_EN_LA_MICROSD,   // el archivo sigue en la microSD
    TX_SIGUE_EN_LA_LISTA,   // sigue en la lista
    TX_TRAS_RELEER_LA_BASE_DE_DATOS,   // tras releer la base de datos vuelve a salir
    TX_NOMBRE_CON_N_Y_TILDES_GUARDADO,   // nombre con ñ y tildes guardado; pregunta al salir; borrada (con cer...
    TX_NO_QUEDA_NINGUNA_GRABACION_DE,   // no queda ninguna grabación de prueba
    TX_LA_GRABACION_NO_ESTA_DENTRO_DE,   // la grabación no está dentro de la carpeta de la bóveda
    TX_NO_SE_PUEDE_LEER_LA_GRABACION,   // no se puede leer la grabación
    TX_NO_SE_PUDO_PREPARAR_LA_COPIA_DE,   // no se pudo preparar la copia de prueba
    TX_AL_BORRAR_LA_CARPETA_DE_LA,   // al borrar la carpeta de la bóveda queda la grabación
    TX_AL_APARTAR_LA_CARPETA_DE_LA,   // al apartar la carpeta de la bóveda, la grabación no se va con ella
    TX_AL_BORRAR_LO_APARTADO_QUEDA_LA,   // al borrar lo apartado queda la grabación
    TX_NO_SE_PUDO_BORRAR_LA_CARPETA_DE,   // no se pudo borrar la carpeta de prueba
    TX_ESTAN_DENTRO_DE_LA_CARPETA_DE_LA,   // están dentro de la carpeta de la bóveda: la autodestrucción y la co...
    TX_EL_MICROFONO_ES7210_NO_RESPONDE_2,   // el micrófono (ES7210) no responde por I2C
    TX_NO_HAY_PSRAM_PARA_LA_PRUEBA,   // no hay PSRAM para la prueba
    TX_CON_LA_PAREJA_EL_MICROFONO_NO,   // con la pareja %s el micrófono no empieza: %s
    TX_EL_CHIP_NO_CONFIRMO_DE,   // el chip no confirmó %u de %u escrituras (id %s, con reloj %s, con S...
    TX_NO_SE_LEE_ID_CON_RELOJ_CON_STOP,   // no se lee (id %s, con reloj %s, con STOP %s): se escribe entero; %u...
    TX_PAREJA_GANANCIA_LEIDA_ESCRITA_ID,   // pareja %s: ganancia leída %s, escrita %s (id %s, con reloj %s, con ...
    TX_SE_LEE_ID_GANANCIA_BIEN_EN,   // se lee %s (id %s/%s/%s); ganancia %s bien en %u parejas; 0x12 %s; %...
    TX_CON_RELOJ,   // con reloj
    TX_CON_STOP,   // con STOP
    TX_NO_SE_QUEDA,   // no se queda
    TX_EL_MICROFONO_NO_EMPIEZA_O_NO,   // el micrófono no empieza o no llega sonido: %s
    TX_CON_ALTA_LLEGA_SOLO_DB_MAS_QUE,   // con Alta llega solo %d dB más que con Baja (Baja %d/%d, Alta %d/%d ...
    TX_BAJA_DBFS_ALTA_DBFS_ALTA_LLEGA,   // Baja %d/%d dBFS, Alta %d/%d dBFS: Alta llega %d dB más fuerte (gana...
    TX_NO_SE_PUDO_GRABAR_EL_SILENCIO,   // no se pudo grabar el silencio (%u muestras): %s
    TX_NO_SE_PUDO_GUARDAR_EN_LA_NVS,   // no se pudo guardar en la NVS
    TX_SIN_TONOS_FIJOS_EL_QUE_MAS_HZ_DB,   // sin tonos fijos (el que más: %d Hz, +%d dB; hacen falta %d): no hac...
    TX_SIN_TONOS_FIJOS_NO_HACE_FALTA,   // sin tonos fijos: no hace falta filtro
    TX_NO_SE_PUDO_GRABAR_CON_EL_FILTRO,   // %s%s%s: no se pudo grabar con el filtro: %s
    TX_TONO_FIJO_EL_FILTRO_NO_LO_QUITA,   // tono fijo %s%s%s: el filtro no lo quita (no se guarda)
    TX_N_2_TONOS_FIJOS_CON_EL_FILTRO,   // 2 tonos fijos: %s, %s con el filtro; guardado: la Grabadora los quita
    TX_N_1_TONO_FIJO_CON_EL_FILTRO,   // 1 tono fijo: %s con el filtro; guardado: la Grabadora lo quita
    TX_LLEGO_MENOS_DE_0_25_S_DE_SONIDO,   // llegó menos de 0,25 s de sonido
    TX_LA_PAREJA_NO_EMPIEZA_O_NO_LLEGA,   // la pareja %s no empieza o no llega a tiempo: %s
    TX_MUDOS,   // %s: mudos
    TX_DB_SALTOS,   // %s: %d/%d dB, %lu saltos
    TX_NO_LLEGA_NADA_POR_NINGUNA_PAREJA,   // no llega nada por ninguna pareja (%s; %s)
    TX_SE_USA_LA,   // %s; %s; %s. Se usa la %s
    TX_EL_MICROFONO_NO_EMPIEZA_O_NO_2,   // el micrófono no empieza o no para: %s
    TX_LA_SEGUNDA_VEZ_EL_MICROFONO,   // la segunda vez el micrófono falla: %s
    TX_NO_SE_PUDO_ESCRIBIR_EN_LA,   // no se pudo escribir en la microSD a la vez (la carga de la prueba)
    TX_CON_LA_PANTALLA_Y_LA_MICROSD,   // con la pantalla y la microSD trabajando se perdieron %lu trozos de ...
    TX_SE_PERDIERON_TROZOS_DE_SONIDO,   // se perdieron %lu trozos de sonido
    TX_LLEGAN_BYTES_POR_SEGUNDO_EN_VEZ,   // llegan %lu bytes por segundo en vez de 32000 (16 kHz)
    TX_MIENTRAS_GRABA_USA_B_DE_RAM,   // mientras graba usa %ld B de RAM interna (lo acordado: unos 5 KB)
    TX_TRAS_GRABAR_LA_PRIMERA_VEZ,   // tras grabar la primera vez faltan %ld B de RAM interna
    TX_CADA_VEZ_QUE_GRABA_SE_QUEDA_B_DE,   // cada vez que graba se queda %ld B de RAM interna
    TX_B_S_0_CORTES_CON_CARGA_RAM,   // %lu B/s, 0 cortes con carga; RAM interna %ld B solo al grabar; pila...
    TX_EL_ALTAVOZ_NO_SUENA_O_NO_TERMINA,   // el altavoz no suena o no termina: %s
    TX_DESDE_LA_COPIA_EL_ALTAVOZ_FALLA,   // desde la copia, el altavoz falla: %s
    TX_MIENTRAS_SUENA_USA_B_DE_RAM,   // mientras suena usa %ld B de RAM interna (lo acordado: unos 5 KB)
    TX_TRAS_SONAR_LA_PRIMERA_VEZ_FALTAN,   // tras sonar la primera vez faltan %ld B de RAM interna
    TX_CADA_VEZ_QUE_SUENA_SE_QUEDA_B_DE,   // cada vez que suena se queda %ld B de RAM interna
    TX_N_0_5_S_DE_SONIDO_TARDAN_MS_ANILLO,   // 0,5 s de sonido tardan %lu ms (anillo) y %lu ms (copia) en sonar
    TX_POR_EL_ANILLO_EL_SONIDO_SE_CORTO,   // por el anillo, el sonido se cortó %lu veces (redibujando)
    TX_DESDE_LA_COPIA_EL_SONIDO_SE,   // desde la copia, el sonido se cortó %lu veces (redibujando)
    TX_N_0_5_S_ENTEROS_EN_MS_ANILLO_Y_MS,   // 0,5 s enteros en %lu ms (anillo) y %lu ms (copia), sin cortes redib...
    TX_BORRADA,   // Borrada.
    TX_GUARDADO_CIFRADO_EN_LA_MICROSD,   // Guardado (cifrado en la microSD).
    TX_GUARDANDO_LO_ANTERIOR_UN_MOMENTO,   // Guardando lo anterior… Un momento.
    TX_NO_HAY_MEMORIA_PARA_GUARDAR_O_LA,   // No hay memoria para guardar o la bóveda está ocupada: no ha cambiad...
    TX_LA_BOVEDA_NO_ESTA_ABIERTA,   // La bóveda no está abierta
    TX_EL_LUGAR_ELEGIDO_YA_NO_EXISTE,   // El lugar elegido ya no existe
    TX_SIN_POSICION_DEL_GPS,   // Sin posición del GPS
    TX_EL_WI_FI_YA_ESTA_TRABAJANDO,   // El Wi-Fi ya está trabajando: espera unos segundos.
    TX_SIN_MEMORIA_PARA_EL_WI_FI,   // Sin memoria para el Wi-Fi. (E-RED-15)
    TX_NO_SE_PUDO_ENCENDER_EL_WI_FI_2,   // No se pudo encender el Wi-Fi (¿memoria?). (E-RED-16)
    TX_REDES_ENCONTRADAS_EL_WI_FI_YA,   // %u redes encontradas (el Wi-Fi ya está apagado).
    TX_NO_SE_PUDO_CONECTAR,   // No se pudo conectar. (E-RED-17)
    TX_SIN_REDES_GUARDADAS,   // Sin redes guardadas
    TX_SIN_RED_GUARDADA_CERCA,   // Sin red guardada cerca
    TX_SIN_CONEXION,   // Sin conexión
    TX_CONECTADO_A_SENAL,   // Conectado a «%s» (señal %s).
    TX_HORA_PUESTA_POR_INTERNET,   // Hora puesta por Internet.
    TX_HORA_DE_INTERNET_BIEN,   // Hora de Internet: bien.
    TX_HORA_DE_INTERNET,   // Hora de Internet: %s.
    TX_TIEMPO_C,   // Tiempo: %s °C, %s.
    TX_SIN_RESPUESTA_DEL_TIEMPO,   // Sin respuesta del tiempo
    TX_WI_FI_APAGADO,   // Wi-Fi apagado.
    TX_WI_FI_OCUPADO,   // Wi-Fi ocupado
    TX_SIN_DATOS,   // Sin datos
    TX_SIN_REDES_WI_FI_GUARDADAS,   // Sin redes Wi-Fi guardadas
    TX_ENCENDER_EL_WI_FI_UN_MOMENTO,   // ¿Encender el Wi-Fi un momento para poner la hora por Internet?
    TX_ENCENDER_EL_WI_FI_UN_MOMENTO_2,   // ¿Encender el Wi-Fi un momento para actualizar el tiempo y la hora?
    TX_ENCENDER_EL_WI_FI_UN_MOMENTO_3,   // ¿Encender el Wi-Fi un momento para actualizar el tiempo?
    TX_SI_CONECTAR,   // {LV_SYMBOL_WIFI}  Sí, conectar
    TX_AHORA_NO,   // {LV_SYMBOL_CLOSE}  Ahora no
    TX_ACTUALIZANDO,   // Actualizando…
    TX_ESPERANDO_LA_HORA_DE_INTERNET,   // Esperando la hora de Internet…
    TX_PON_LA_HORA_EN_CONFIGURACION,   // Pon la hora en Configuración
    TX_ESPERANDO_LA_HORA_DEL_GPS,   // Esperando la hora del GPS…
    TX_CONECTARSE_PREGUNTANDO_ANTES,   // Conectarse: preguntando antes
    TX_CONECTARSE_SOLO_SIN_PREGUNTAR,   // Conectarse: solo (sin preguntar)
    TX_REDES_GUARDADAS_DE,   // Redes guardadas (%u de %u)
    TX_ABIERTA_SIN_CONTRASENA,   // Abierta (sin contraseña)
    TX_CON_CONTRASENA,   // Con contraseña
    TX_NINGUNA_TODAVIA_BUSCA_LAS_REDES,   // Ninguna todavía: busca las redes cercanas o añade una a mano.
    TX_PROBANDO_EL_WI_FI_SE_ENCIENDE,   // Probando: el Wi-Fi se enciende unos segundos…
    TX_EL_WI_FI_ESTA_APAGADO_SE,   // El Wi-Fi está apagado. Se enciende solo un momento para el tiempo, ...
    TX_BUSCAR_REDES_CERCANAS,   // Buscar redes cercanas
    TX_PARA_ANADIR_UNA,   // Para añadir una
    TX_ANADIR_UNA_RED_A_MANO,   // Añadir una red a mano
    TX_SI_NO_APARECE_AL_BUSCAR_RED,   // Si no aparece al buscar (red oculta)
    TX_TOCA_PARA_CAMBIARLO,   // Toca para cambiarlo
    TX_PROBAR_LA_CONEXION,   // Probar la conexión
    TX_SE_CONECTA_A_LA_RED_GUARDADA_CON,   // Se conecta a la red guardada con más señal, pide la hora y el tiemp...
    TX_SENAL,   // Señal %s · %s%s
    TX_ABIERTA,   // abierta
    TX_CON_CONTRASENA_2,   // con contraseña
    TX_YA_GUARDADA,   //  · ya guardada
    TX_BUSCANDO_REDES_EL_WI_FI_SE,   // Buscando redes… (el Wi-Fi se enciende unos segundos)
    TX_REDES_CERCANAS,   // Redes cercanas
    TX_BUSCAR_OTRA_VEZ,   // {LV_SYMBOL_REFRESH}  Buscar otra vez
    TX_TOCA_UNA_RED_PARA_GUARDARLA_TE,   // Toca una red para guardarla (te pedirá su contraseña).
    TX_RED_GUARDADA,   // Red guardada
    TX_RED_NUEVA,   // Red nueva
    TX_YA_HAY_UNA_RED_GUARDADA_CON_ESE,   // Ya hay una red guardada con ese nombre.
    TX_YA_HAY_20_REDES_GUARDADAS_BORRA,   // Ya hay 20 redes guardadas: borra alguna antes.
    TX_SIN_MEMORIA_NO_SE_HA_GUARDADO,   // Sin memoria: no se ha guardado. (E-BD-05)
    TX_BORRAR_ESTA_RED_EL_T_DECK_YA_NO,   // ¿Borrar esta red? El T-Deck ya no se conectará a ella.
    TX_GUARDAR_O_DESCARTAR_CAMBIOS,   // ¿Guardar o descartar cambios?
    TX_DESCARTAR_2,   // {LV_SYMBOL_CLOSE}  Descartar
    TX_SEGUIR_EDITANDO,   // {LV_SYMBOL_EDIT}  Seguir editando
    TX_NOMBRE_DE_LA_RED_SSID,   // Nombre de la red (SSID)
    TX_NOMBRE_EXACTO_MAYUSCULAS,   // Nombre exacto (mayúsculas incluidas)
    TX_CONTRASENA_DEL_WI_FI,   // Contraseña del Wi-Fi
    TX_VACIA_SI_LA_RED_ES_ABIERTA,   // Vacía si la red es abierta
    TX_SE_GUARDA_CIFRADA_EN_LA_BOVEDA,   // Se guarda cifrada en la bóveda (nunca en la NVS). Sin ñ ni tildes: ...
    TX_POR_INTERNET_NTP_CON_UNA_RED,   // Por Internet (NTP), con una red guardada. Vale para los códigos de ...
    TX_LA_PONES_TU_SE_PIERDE_AL_APAGAR,   // La pones tú. Se pierde al apagar y no vale para los códigos de veri...
    TX_LA_DA_EL_GPS_AL_VER_LOS,   // La da el GPS al ver los satélites. Vale para los códigos de verific...
    TX_PUESTA_POR,   // %02d:%02d:%02d · %s Puesta por %s
    TX_SIN_HORA_TODAVIA,   // Sin hora todavía. %s
    TX_ORIGEN,   // Origen: %s
    TX_OTRA,   // Otra
    TX_NO_SE_PUDO_GUARDAR_EL_AJUSTE_NVS,   // No se pudo guardar el ajuste (NVS). (E-NVS-07)
    TX_PIDIENDO_LA_HORA_POR_INTERNET_EL,   // Pidiendo la hora por Internet: el Wi-Fi se enciende unos segundos…
    TX_HORA_Y_ZONA_HORARIA,   // Hora y zona horaria
    TX_ZONA_HORARIA,   // Zona horaria
    TX_PONER_LA_HORA_POR_INTERNET_AHORA,   // Poner la hora por Internet ahora
    TX_CON_UNA_RED_GUARDADA_CERCANA,   // Con una red guardada cercana
    TX_PONER_LA_HORA_A_MANO,   // Poner la hora a mano
    TX_DIA_MES_ANO_HORA_Y_MINUTOS,   // Día, mes, año, hora y minutos
    TX_TOCA_ORIGEN_PARA_CAMBIARLO_SOLO,   // Toca «Origen» para cambiarlo. Solo el origen elegido pone el reloj ...
    TX_NO_SE_PUDO_GUARDAR_LA_ZONA_NVS,   // No se pudo guardar la zona (NVS). (E-NVS-08)
    TX_ZONA_HORARIA_CAMBIADA,   // Zona horaria cambiada.
    TX_EL_CAMBIO_DE_HORA_DE_VERANO_E,   // El cambio de hora de verano e invierno se hace solo.
    TX_ESA_FECHA_U_HORA_NO_EXISTE,   // Esa fecha u hora no existe.
    TX_EL_ORIGEN_DE_LA_HORA_YA_NO_ES,   // El origen de la hora ya no es «Manual».
    TX_HORA_PUESTA_A_MANO_2,   // Hora puesta a mano.
    TX_HORA_A_MANO,   // Hora a mano
    TX_DIA,   // Día
    TX_MES,   // Mes
    TX_ANO,   // Año
    TX_HORA,   // Hora
    TX_MINUTOS,   // Minutos
    TX_PONER_ESTA_HORA,   // {LV_SYMBOL_OK}  Poner esta hora
    TX_HORA_DE_LA_ZONA_ELEGIDA_SE,   // Hora de la zona elegida. Se pierde al apagar y no vale para los cód...
    TX_C_ACTUALIZADO_A_LAS_HACE_MIN,   // %s °C · %s Actualizado a las %s (hace %lu min)
    TX_C_ACTUALIZADO_HACE_MIN,   // %s °C · %s Actualizado hace %lu min
    TX_SIN_DATOS_TODAVIA,   // Sin datos todavía (%s).
    TX_SIN_ACTUALIZAR,   // sin actualizar
    TX_POSICION_DEL_GPS_REDONDEADA_A_10,   // Posición del GPS (redondeada a ~10 km)
    TX_LUGAR_GUARDADO,   // %s (lugar guardado)
    TX_ELIGE_UN_LUGAR_GUARDADO_O_ESPERA,   // %s: elige un lugar guardado o espera a que el GPS vea los satélites.
    TX_ACTUALIZANDO_EL_WI_FI_SE,   // Actualizando: el Wi-Fi se enciende unos segundos…
    TX_TIEMPO,   // Tiempo
    TX_DONDE,   // Dónde
    TX_ACTUALIZAR_AHORA,   // Actualizar ahora
    TX_DATOS_DE_OPEN_METEO_SIN_CUENTA,   // Datos de Open-Meteo (sin cuenta ni clave), por HTTPS comprobando su...
    TX_POSICION_DEL_GPS,   // Posición del GPS
    TX_DONDE_ESTES_REDONDEADA_A_10_KM,   // Donde estés (redondeada a ~10 km)
    TX_SIN_NOMBRE,   // (sin nombre)
    TX_PUEDES_GUARDAR_LUGARES_EN,   // Puedes guardar lugares en Utilidades → GPS y lugares.
    TX_TIEMPO_DE_DONDE,   // Tiempo de dónde
    TX_FALLOS_ANTES_DE_LA_PREGUNTA,   // Fallos antes de la pregunta final: %u
    TX_RESPUESTAS_QUE_SE_PUEDEN_FALLAR,   // Respuestas que se pueden fallar en ella: %u
    TX_ESPERA_MAXIMA_ENTRE_INTENTOS_MIN,   // Espera máxima entre intentos: %u min
    TX_BLOQUEO_AUTOMATICO_MIN_SIN,   // Bloqueo automático: %u min sin usarla
    TX_NO_SE_PUDO_GUARDAR_EL_AJUSTE_NVS_2,   // No se pudo guardar el ajuste (NVS): no ha cambiado. (E-NVS-09)
    TX_SEGURIDAD,   // Seguridad
    TX_TOCA_UNA_OPCION_PARA_CAMBIARLA,   // Toca una opción para cambiarla (se guarda al momento).
    TX_DESPUES_UNA_PREGUNTA_DE,   // Después, una pregunta de seguridad; si se falla, la bóveda se borra
    TX_EN_ESA_PREGUNTA_FINAL,   // En esa pregunta final
    TX_TRAS_CADA_FALLO_HAY_QUE_ESPERAR,   // Tras cada fallo hay que esperar más (1 s, 2 s, 5 s…), hasta este má...
    TX_SIN_TOCAR_NADA_SE_CIERRA_Y,   // Sin tocar nada, se cierra y vuelve a pedir la contraseña
    TX_CAMBIOS_QUE_PIDEN_TU_CONTRASENA,   // Cambios que piden tu contraseña
    TX_CAMBIAR_LA_CONTRASENA_MAESTRA,   // Cambiar la contraseña maestra
    TX_Y_EL_CODIGO_DE_COACCION_O,   // Y el código de coacción (o quitarlo)
    TX_PREGUNTAS_DE_SEGURIDAD,   // Preguntas de seguridad
    TX_DE_1_A_3_CON_SUS_RESPUESTAS,   // De 1 a 3, con sus respuestas
    TX_PONERLO_CAMBIARLO_O_QUITARLO,   // Ponerlo, cambiarlo o quitarlo
    TX_CODIGO_DE_RECUPERACION_NUEVO,   // Código de recuperación nuevo
    TX_EL_DE_PAPEL_EL_ANTERIOR_DEJA_DE,   // El de papel; el anterior deja de valer
    TX_ANTES_DE_ESTOS_CAMBIOS_SE_VUELVE,   // Antes de estos cambios se vuelve a pedir la contraseña actual: cuen...
    TX_CAMBIAR_LA_CONTRASENA_2,   // cambiar la contraseña
    TX_CAMBIAR_LAS_PREGUNTAS,   // cambiar las preguntas
    TX_CAMBIAR_EL_CODIGO_DE_COACCION,   // cambiar el código de coacción
    TX_CREAR_UN_CODIGO_DE_RECUPERACION,   // crear un código de recuperación nuevo
    TX_SEGUIR,   // seguir
    TX_ESCRIBE_TU_CONTRASENA_ACTUAL,   // Escribe tu contraseña actual.
    TX_SIN_MEMORIA_2,   // Sin memoria. (E-BOV-08)
    TX_NO_SE_PUDO_GUARDAR_EL_CONTADOR_5,   // No se pudo guardar el contador de intentos en la NVS (Configuración...
    TX_DEMASIADOS_FALLOS_CONTESTA_LA,   // Demasiados fallos: contesta la pregunta de seguridad.
    TX_CONTRASENA_INCORRECTA_FALLOS_DE,   // Contraseña incorrecta (fallos: %u de %u).
    TX_PARA_ESCRIBE_TU_CONTRASENA,   // Para %s, escribe tu contraseña maestra actual.
    TX_TU_CONTRASENA,   // Tu contraseña
    TX_CONTRASENA_ACTUAL,   // Contraseña actual
    TX_CUENTA_COMO_UN_INTENTO_IGUAL_QUE,   // Cuenta como un intento, igual que al entrar. Tarda unos segundos a ...
    TX_VUELVE_A_SEGURIDAD_Y_EMPIEZA,   // Vuelve a Seguridad y empieza otra vez (hay que escribir antes la co...
    TX_CONTRASENA_CAMBIADA_LA_PROXIMA,   // Contraseña cambiada. La próxima vez, entra con la nueva.
    TX_PREGUNTAS_DE_SEGURIDAD_GUARDADAS,   // Preguntas de seguridad guardadas.
    TX_CODIGO_DE_COACCION_GUARDADO,   // Código de coacción guardado.
    TX_CODIGO_DE_RECUPERACION_NUEVO_2,   // Código de recuperación nuevo guardado: el anterior ya no vale.
    TX_ESE_CODIGO_DE_COACCION_ABRE_LA,   // Ese código de coacción abre la bóveda: es tu contraseña. Pon otro d...
    TX_NO_SE_PUDO_GUARDAR_LA_CABECERA,   // No se pudo guardar la cabecera de claves (Configuración, Seguridad)...
    TX_NO_SE_PUDO_GUARDAR_EN_LA_MICROSD_6,   // No se pudo guardar en la microSD. Revisa la tarjeta y vuelve a inte...
    TX_TIENE_QUE_TENER_AL_MENOS_12_2,   // tiene que tener al menos 12 caracteres.
    TX_ES_DEMASIADO_LARGA_64_CARACTERES_2,   // es demasiado larga (64 caracteres como mucho).
    TX_LAS_DOS_NO_COINCIDEN_VUELVE_A_2,   // las dos no coinciden: vuelve a escribirlas.
    TX_CONTRASENA_NUEVA_2,   // Contraseña nueva: %s
    TX_GUARDANDO_LA_CONTRASENA_NUEVA_2,   // Guardando la contraseña nueva… (unos segundos)
    TX_MINIMO_12_CARACTERES_LO_MAS_2,   // Mínimo 12 caracteres; lo más fácil de recordar: 4 o 5 palabras al a...
    TX_CODIGO_DE_COACCION_AL_CAMBIAR_LA_2,   // Código de coacción: al cambiar la contraseña hay que volver a poner...
    TX_GUARDANDO_LAS_PREGUNTAS_UNOS,   // Guardando las preguntas… (unos segundos por pregunta)
    TX_NO_ABREN_LA_BOVEDA_SIRVEN_PARA_2,   // No abren la bóveda: sirven para comprobar que eres tú si fallas muc...
    TX_QUITANDO,   // Quitando…
    TX_GUARDANDO_UNOS_SEGUNDOS,   // Guardando… (unos segundos)
    TX_SI_ALGUIEN_TE_OBLIGA_A_ABRIR_LA,   // Si alguien te obliga a abrir la bóveda, escribe este código en luga...
    TX_QUITAR_EL_CODIGO,   // {LV_SYMBOL_TRASH}  Quitar el código
    TX_VUELVE_A_SEGURIDAD_Y_EMPIEZA_2,   // Vuelve a Seguridad y empieza otra vez.
    TX_EL_WI_FI_ESTA_ENCENDIDO_UNOS,   // El Wi-Fi está encendido unos segundos: vuelve atrás e inténtalo ens...
    TX_NO_SE_PUDO_GENERAR_EL_CODIGO,   // No se pudo generar el código (generador aleatorio). Inténtalo otra ...
    TX_APUNTALO_AHORA_EN_PAPEL_HASTA,   // Apúntalo AHORA en papel. Hasta que lo compruebes y lo guardes, sigu...
    TX_TU_CODIGO_DE_RECUPERACION_NUEVO,   // Tu código de recuperación NUEVO. Es la única forma de entrar si olv...
    TX_NO_COINCIDE_VUELVE_ATRAS_PARA,   // No coincide. Vuelve atrás para verlo otra vez.
    TX_GUARDANDO_EL_CODIGO_NUEVO_UNOS,   // Guardando el código nuevo… (unos segundos)
    TX_COMPROBAR_EL_CODIGO,   // Comprobar el código
    TX_ESCRIBE_EL_CODIGO_QUE_ACABAS_DE,   // Escribe el código que acabas de apuntar (sin guiones vale; mayúscul...
    TX_COMPROBAR_Y_GUARDAR,   // {LV_SYMBOL_SAVE}  Comprobar y guardar
    TX_ESPERA_PARA_VOLVER_A_INTENTARLO_2,   // Espera %s para volver a intentarlo.
    TX_INICIO,   // Inicio
    TX_NOTAS,   // Notas
    TX_CONTRASENAS,   // Contraseñas
    TX_CONFIGURACION,   // Configuración
    TX_ESCRIBIR_CON_N,   // Escribir con ñ
    TX_INFORMACION,   // Información
    TX_ARRANQUE,   // Arranque
    TX_DIAGNOSTICO,   // Diagnóstico
    TX_CODIGOS_DE_TECLAS,   // Códigos de teclas
    TX_ULTIMO_REINICIO,   // Último reinicio
    TX_ACCESIBILIDAD,   // Accesibilidad
    TX_CABECERA_DANADA,   // Cabecera dañada
    TX_ASISTENTE_CONTRASENA,   // Asistente: contraseña
    TX_ASISTENTE_PREGUNTAS,   // Asistente: preguntas
    TX_ASISTENTE_COACCION,   // Asistente: coacción
    TX_ESPERA,   // Espera
    TX_CONTRASENA_AL_ENTRAR,   // Contraseña (al entrar)
    TX_PREGUNTA_LIMITE,   // Pregunta (límite)
    TX_VINCULAR,   // Vincular
    TX_AVISO_DE_LA_CABECERA,   // Aviso de la cabecera
    TX_NOTA,   // Nota
    TX_WEB_USUARIOS,   // Web (usuarios)
    TX_CONTRASENA_EDITAR,   // Contraseña (editar)
    TX_PRUEBAS_DE_NOTAS_Y_CONTRASENAS,   // Pruebas de Notas y Contraseñas
    TX_PRUEBAS_DE_MEMORIA,   // Pruebas de memoria
    TX_CALCULADORA,   // Calculadora
    TX_CALENDARIO,   // Calendario
    TX_NOTA_DEL_DIA,   // Nota del día
    TX_GPS_Y_LUGARES,   // GPS y lugares
    TX_LUGAR,   // Lugar
    TX_GENERADOR,   // Generador
    TX_CODIGOS_DE_VERIFICACION,   // Códigos de verificación
    TX_CUENTA_CODIGOS,   // Cuenta (códigos)
    TX_CRONOMETRO_Y_TEMPORIZADOR,   // Cronómetro y temporizador
    TX_SOL,   // Sol
    TX_ESTADO_DEL_EQUIPO,   // Estado del equipo
    TX_LINTERNA,   // Linterna
    TX_PRUEBAS_DE_LAS_UTILIDADES,   // Pruebas de las Utilidades
    TX_WI_FI,   // Wi-Fi
    TX_RED_WI_FI,   // Red Wi-Fi
    TX_SEGURIDAD_TU_CONTRASENA,   // Seguridad: tu contraseña
    TX_SEGURIDAD_CONTRASENA_NUEVA,   // Seguridad: contraseña nueva
    TX_SEGURIDAD_PREGUNTAS,   // Seguridad: preguntas
    TX_SEGURIDAD_COACCION,   // Seguridad: coacción
    TX_SEGURIDAD_CODIGO_NUEVO,   // Seguridad: código nuevo
    TX_SEGURIDAD_COMPROBAR_EL_CODIGO,   // Seguridad: comprobar el código
    TX_PRUEBAS_DEL_WI_FI_LA_HORA_Y_EL,   // Pruebas del Wi-Fi, la hora y el tiempo
    TX_AJUSTES_DE_TRANSFERIR,   // Ajustes de Transferir
    TX_PRUEBAS_DE_TRANSFERIR,   // Pruebas de Transferir
    TX_PRUEBAS_DEL_TECLADO_EN_PANTALLA,   // Pruebas del teclado en pantalla
    TX_ESCUCHAR_UNA_GRABACION,   // Escuchar una grabación
    TX_PRUEBAS_DE_LA_GRABADORA,   // Pruebas de la Grabadora
    TX_PRUEBAS_DEL_TECLADO_USB,   // Pruebas del teclado USB
    TX_CONTRASENAS_ANTIGUAS,   // Contraseñas antiguas
    TX_ATRAS_2,   // {LV_SYMBOL_LEFT} Atrás
    TX_CIFRADO,   // cifrado
    TX_PASO_AJUSTES,   // ajustes
    TX_PASO_MICROSD,   // microSD
    TX_GPS,   // GPS
    TX_PASO_INTERFAZ,   // interfaz
    TX_LVGL,   // LVGL
    TX_TECLADO_Y_BOLA,   // teclado y bola
    TX_PASO_PANTALLAS,   // pantallas
    TX_PRIMERA_IMAGEN,   // primera imagen
    TX_TIPO,   // Tipo: %s
    TX_DIRECCION_0X_NUCLEO_PILA,   //  Dirección: 0x%08lX  (núcleo %lu) Pila:
    TX_SIN_DETALLE_DEL_PROGRAMA_BLOQUEO,   // Sin detalle del programa (bloqueo o tensión)
    TX_ARRANCANDO_PASO_A_LOS_S,   //  Arrancando (paso %lu: %s), a los %lu s encendido
    TX_PANTALLA_A_LOS_S_ENCENDIDO,   //  Pantalla: %s, a los %lu s encendido
    TX_FIRMWARE_FALLOS_SEGUIDOS,   //  Firmware %02x%02x%02x%02x · fallos seguidos: %lu
    TX_V_FASE,   // v%s · Fase %d
    TX_ULTIMO_REINICIO_2,   // Último reinicio:
    TX_SIGUE_EN_S_PULSA_UNA_TECLA_PARA,   // Sigue en %lu s · pulsa una tecla para continuar
    TX_BUSCANDO_EL_GPS,   // {LV_SYMBOL_GPS}  Buscando el GPS…
    TX_GPS_NO_DETECTADO,   // {LV_SYMBOL_GPS}  GPS no detectado
    TX_GPS_SIN_SENAL_SAT,   // {LV_SYMBOL_GPS}  GPS sin señal (%u sat.)
    TX_GPS_SATELITES,   // {LV_SYMBOL_GPS}  GPS: %u satélites
    TX_SIN_SD,   // {LV_SYMBOL_SD_CARD}  Sin SD
    TX_BOLA_RATON_FLECHITA,   // Bola: ratón (flechita)
    TX_BOLA_NAVEGACION_SCROLL,   // Bola: navegación / scroll
    TX_BOVEDA_BLOQUEADA,   // Bóveda bloqueada.
    TX_TRANSFERIR_HTTP_O_HTTPS,   // Transferir (http o https)
    TX_BLOQUEAR_AHORA,   // Bloquear ahora
    TX_SEGURIDAD_LIMITE_DE_FALLOS,   // Seguridad: límite de fallos, bloqueo automático, contraseña, pregun...
    TX_N_66BB6A_SI,   // #66BB6A Sí#
    TX_TECLAS_PERSISTENTES,   // Teclas persistentes: %s
    TX_PULSACION_LARGA_TILDE,   // Pulsación larga = tilde: %s
    TX_TIEMPO_DE_PULSACION_26C6DA,   // Tiempo de pulsación: #26C6DA %s#
    TX_TECLADO_EN_PANTALLA_2,   // Teclado en pantalla: %s
    TX_BOTON_ATRAS_GRANDE,   // Botón Atrás grande: %s
    TX_OJO_EN_CONTRASENAS,   // Ojo en contraseñas: %s
    TX_TAMANO_DE_LETRA_26C6DA,   // Tamaño de letra: #26C6DA %s#
    TX_GRANDE,   // Grande
    TX_NORMAL_2,   // Normal
    TX_LENTA_2,   // Lenta
    TX_RAPIDA,   // Rápida
    TX_VELOCIDAD_DE_LA_BOLA_26C6DA,   // Velocidad de la bola: #26C6DA %s#
    TX_IGNORAR_REPETICIONES,   // Ignorar repeticiones: %s
    TX_IGNORAR_REPETICIONES_26C6DA,   // Ignorar repeticiones: #26C6DA %s#
    TX_PARA_ESCRIBIR_CON_LOS_PULGARES,   // Para escribir con los pulgares sin pulsar varias teclas a la vez. T...
    TX_AVISO_EL_TECLADO_NO_ESTA_EN_MODO,   // Aviso: el teclado no está en modo raw; las teclas persistentes y la...
    TX_TECLAS_PERSISTENTES_TOCA_MAYUS,   // Teclas persistentes: toca Mayús, Alt o Sym y suéltala; vale para la...
    TX_MEMORIA_RAM_INTERNA_Y_PSRAM,   // Memoria (RAM interna y PSRAM)
    TX_PRUEBAS_DE_CIFRADO_NIST_RFC,   // Pruebas de cifrado (NIST, RFC)
    TX_BOVEDA_DE_PRUEBA_EN_LA_SD,   // Bóveda de prueba en la SD
    TX_CODIGOS_DE_TECLAS_MODO_RAW,   // Códigos de teclas (modo raw)
    TX_ESCRIBIR_CON_N_Y_TILDES,   // Escribir con ñ y tildes
    TX_ULTIMO_REINICIO_Y_FALLO,   // Último reinicio y fallo
    TX_INFORMACION_DEL_EQUIPO,   // Información del equipo
    TX_TECLA_MUERTA_FALTA_LA_LETRA,   // tecla muerta $: falta la letra
    TX_ACTIVA_PARA_LA_SIGUIENTE_TECLA,   // activa para la siguiente tecla
    TX_FIJADA_DOBLE_TOQUE,   // FIJADA (doble toque)
    TX_IGNORADA_REPETIDA_MUY_RAPIDO,   // ignorada (repetida muy rápido)
    TX_LUZ_DEL_TECLADO,   // luz del teclado
    TX_MICROFONO_GRABADORA,   // micrófono (Grabadora)
    TX_SALIR_2,   // Salir
    TX_FOCO_ANTERIOR,   // foco anterior
    TX_FOCO_SIGUIENTE,   // foco siguiente
    TX_ESPACIO_2,   // espacio
    TX_MAYUS,   // Mayús+
    TX_MODO_RAW_ACTIVO_ALT_N_N,   // Modo raw: ACTIVO {LV_SYMBOL_OK}  (Alt+n = ñ)
    TX_MODO_RAW_NO_TECLA_MUERTA_Y_LUEGO,   // Modo raw: NO  (tecla muerta: $ y luego n = ñ)
    TX_MODO_RAW_DETECTANDO_PULSA_UNA,   // Modo raw: detectando… pulsa una letra
    TX_TECLADO_NO_DETECTADO,   // Teclado no detectado
    TX_I2C_BYTES_SYM_ALT_MAYUS,   // I2C %u bytes: %02X %02X %02X %02X %02X   %s Sym# %s Alt# %s Mayús#
    TX_PULSA_TECLAS_AQUI_SALE_EL_CODIGO,   // Pulsa teclas: aquí sale el código de cada una. En esta pantalla las...
    TX_SALIR_ALT_C_DESLIZAR_O_MANTENER,   // Salir: Alt+C, deslizar → o mantener la bola
    TX_ESTE_ARRANQUE_2,   // Este arranque: %s
    TX_NO_HAY_NINGUN_FALLO_GUARDADO,   // No hay ningún fallo guardado.
    TX_ULTIMO_FALLO_GUARDADO,   // Último fallo guardado:
    TX_BORRAR_REGISTRO,   // {LV_SYMBOL_TRASH}  Borrar registro
    TX_TECLADO_NO_DETECTADO_2,   // Teclado: no detectado
    TX_TECLADO_PULSA_UNA_LETRA_PARA,   // Teclado: pulsa una letra para detectar el modo
    TX_TECLADO_MODO_RAW,   // Teclado: modo raw {LV_SYMBOL_OK}
    TX_ALT_N_N_ALT_VOCAL_TILDE_ALT_Y_U,   // Alt+n = ñ · Alt+vocal = tilde · Alt+y = ü · Alt+C = Salir%s%s%s%s%s
    TX_MANTEN_N_A_E_I_O_U,   //  Mantén n a e i o u ? ! (
    TX_MAYUS_ALT_SYM_TOCA_Y_SUELTA_2,   //  Mayús, Alt, Sym: toca y suelta (2 toques = fija)
    TX_RETROCESO_CON_EL_CAMPO_VACIO_2,   //  Retroceso con el campo vacío = Atrás
    TX_TECLADO_PULSADO_ESCRIBE_LA_LETRA,   // Teclado: $ pulsado, escribe la letra…
    TX_TECLADO_MODO_TECLA_MUERTA,   // Teclado: modo tecla muerta ($)
    TX_N_N_VOCAL_TILDE_Y_U_ALT_C_SALIR,   // $ n = ñ · $ vocal = tilde · $ y = ü · $ ? = ¿ · $ ! = ¡ · $ $ = $ A...
    TX_INTRO_CONTRASENA_DE_CARACTERES,   // Intro {LV_SYMBOL_OK}  contraseña de %u caracteres
    TX_INTRO_3,   // Intro {LV_SYMBOL_OK}  %s
    TX_ESCRIBE_QUE_TAL_ANO_NANDU,   // Escribe: ¿Qué tal? Año, ñandú…
    TX_CONTRASENA_DE_PRUEBA_EL_OJO_LA,   // Contraseña de prueba (el ojo la enseña):
    TX_CONTRASENA,   // Contraseña
    TX_BOVEDA_V_FASE,   // Bóveda v%s (Fase %d) · %02x%02x%02x%02x
    TX_NO_DETECTADO,   // no detectado
    TX_DETECTANDO_PULSA_UNA_TECLA,   // detectando (pulsa una tecla)
    TX_MODO_RAW_ALT_N_N,   // modo raw (Alt+n = ñ)
    TX_TECLA_MUERTA_N_N,   // tecla muerta ($ + n = ñ)
    TX_TECLADO_2,   // Teclado: %s
    TX_TACTIL_GT911,   // Táctil GT911: %s
    TX_BOLA,   // Bola: %s
    TX_RATON,   // ratón
    TX_NAVEGACION,   // navegación
    TX_SIN_POSICION,   // sin posición
    TX_CON_POSICION,   // con posición
    TX_GPS_BAUDIOS_SAT,   // GPS: %s, %lu baudios, %u sat.
    TX_SD_MB_USADOS_DE_MB,   // SD: %lu MB usados de %lu MB
    TX_SD_NO_HAY_TARJETA,   // SD: no hay tarjeta
    TX_PSRAM_LIBRE_KB_DE_KB,   // PSRAM libre: %lu KB de %lu KB
    TX_RAM_INTERNA_LIBRE_KB,   // RAM interna libre: %lu KB
    TX_LORA_BLUETOOTH_APAGADO,   // LoRa: %s   Bluetooth: apagado
    TX_DORMIDO,   // dormido
    TX_APAGADO_CS_EN_ALTO,   // apagado (CS en alto)
    TX_MAYUS_2,   // Mayús
    TX_BLOQ_MAYUS_2,   // BLOQ MAYÚS
    TX_ALT_FIJO,   // ALT FIJO
    TX_SYM_FIJO,   // SYM FIJO
    TX_NO_SALE_EL_AVISO,   // no sale el aviso «%s»
    TX_TOCAR_NO_LO_DEJA_FIJO,   // tocar «%s» no lo deja fijo («%s»)
    TX_TOCAR_NO_LO_QUITA,   // tocar «%s» no lo quita
    TX_MAYUS_BLOQ_MAYUS_ALT_ALT_FIJO,   // Mayús → BLOQ MAYÚS, Alt → ALT FIJO, Sym → SYM FIJO; otro toque los ...
    TX_BOVEDA_V_FASE_HUELLA,   // Boveda v%s (Fase %d) - huella %02x%02x%02x%02x
    TX_ARRANCANDO,   // Arrancando...
    TX_EL_ARRANQUE_ANTERIOR_FALLO,   // EL ARRANQUE ANTERIOR FALLO:
    TX_FALLA_VECES_SEGUIDAS_PULSA_LA,   // Falla %lu veces seguidas. Pulsa la bola o espera %d s.
    TX_ARRANCANDO_2,   // Arrancando: %s...
    TX_NO_SE_PUDO_GUARDAR_EN_LA_MICROSD_7,   // No se pudo guardar en la microSD: no ha cambiado nada. Revisa la ta...
    TX_BORRADO,   // Borrado.
    TX_NORMAL_Y_CIENTIFICA_CON,   // Normal y científica, con historial
    TX_FESTIVOS_DE_ESPANA_Y_NOTAS_POR,   // Festivos de España y notas por día (cifradas)
    TX_POSICION_ALTITUD_VELOCIDAD_Y,   // Posición, altitud, velocidad y lugares guardados
    TX_CONTRASENAS_Y_FRASES_AL_AZAR,   // Contraseñas y frases al azar (TRNG)
    TX_DOS_PASOS_TOTP_CON_LA_HORA_DEL,   // Dos pasos (TOTP), con la hora del GPS
    TX_CON_AVISO_EN_PANTALLA_Y_SONIDO,   // Con aviso en pantalla y sonido
    TX_SEGUN_EL_GPS_O_UN_LUGAR_GUARDADO,   // Según el GPS o un lugar guardado
    TX_ESTADO_Y_LINTERNA,   // Estado y linterna
    TX_BATERIA_MICROSD_Y_LINTERNA,   // Batería, microSD y linterna
    TX_AL_AZAR_DE_VERDAD_TRNG,   // Al azar de verdad (TRNG)
    TX_GRABA_Y_ESCUCHA_CIFRADA_EN_LA,   // Graba y escucha; cifrada en la microSD
    TX_VACIO_LOS_RESULTADOS_SALEN_AQUI,   // (vacío: los resultados salen aquí y se guardan cifrados)
    TX_NO_SE_PUDO_GUARDAR_EL_HISTORIAL,   // No se pudo guardar el historial en la microSD. Se volverá a intenta...
    TX_NO_HAY_MEMORIA_PARA_GUARDAR_EL,   // No hay memoria para guardar el historial. Se volverá a intentar en ...
    TX_ESTA_OPERACION_NO_VA_AL,   // Esta operación no va al historial: la bóveda no está lista.
    TX_NO_HAY_MEMORIA_PARA_EL_HISTORIAL,   // No hay memoria para el historial. (E-BD-17)
    TX_GRADOS,   // Grados
    TX_RADIANES,   // Radianes
    TX_CIENTIFICA,   // Científica {LV_SYMBOL_UP}
    TX_CIENTIFICA_2,   // Científica {LV_SYMBOL_DOWN}
    TX_S_R_M_D_P_POTENCIA_C_BORRA_TODO,   // S +   R −   M ×   D ÷   P %   E potencia C borra todo · Intro = · R...
    TX_HISTORIAL_BORRADO,   // Historial borrado.
    TX_EL_HISTORIAL_YA_ESTA_VACIO,   // El historial ya está vacío.
    TX_BORRAR_TODO_EL_HISTORIAL_DE_LA,   // ¿Borrar todo el historial de la calculadora? No se puede deshacer.
    TX_CIFRAS_CON_SYM_S_R_M_D,   // Cifras con Sym; S + R − M × D ÷
    TX_ATAJOS_DEL_TECLADO,   // Atajos del teclado
    TX_HISTORIAL_CIFRADO_EN_LA_BOVEDA,   // Historial (cifrado en la bóveda)
    TX_BORRAR_HISTORIAL,   // {LV_SYMBOL_TRASH}  Borrar historial
    TX_FIESTA_NACIONAL,   //  Fiesta nacional: %s
    TX_NOTA_2,   //  Nota: %s%s
    TX_VER_O_CAMBIAR_LA_NOTA,   // {LV_SYMBOL_EDIT}  Ver o cambiar la nota
    TX_ESCRIBIR_UNA_NOTA,   // {LV_SYMBOL_EDIT}  Escribir una nota
    TX_HOY,   // Hoy
    TX_EN_ROJO_DOMINGOS_Y_FIESTAS,   // En rojo: domingos y fiestas nacionales. Raya ámbar: día con nota (c...
    TX_FIESTA_NACIONAL_2,   // Fiesta nacional: 
    TX_NO_HAY_MEMORIA_NO_HA_CAMBIADO,   // No hay memoria: no ha cambiado nada. (E-BD-18)
    TX_BORRAR_LA_NOTA_DE_ESTE_DIA,   // ¿Borrar la nota de este día?
    TX_ESCRIBE_LA_NOTA_DE_ESTE_DIA,   // Escribe la nota de este día
    TX_HACIA_EL,   // %s hacia el %s (%d°)
    TX_AUN_NO_HAY_LUGARES_GUARDAR_AQUI,   // Aún no hay lugares. «Guardar aquí» guarda donde estás (cifrado).
    TX_BUSCANDO_EL_MODULO,   // buscando el módulo…
    TX_NO_SE_ENCUENTRA_EL_MODULO,   // no se encuentra el módulo
    TX_SIN_POSICION_MEJOR_AL_AIRE_LIBRE,   // sin posición (mejor al aire libre)
    TX_GPS_SATELITES_2,   // GPS %s · %u satélites%s%s
    TX_PRECISION,   //  · precisión 
    TX_RUMBO,   //  · rumbo %d° (%s)
    TX_ALTITUD_VELOCIDAD_KM_H,   // Altitud %s · velocidad %s km/h%s
    TX_SIN_POSICION_TODAVIA_TARDA_DE_1,   // Sin posición todavía: tarda de 1 a 5 minutos al aire libre.
    TX_GUARDAR_AQUI,   // {LV_SYMBOL_SAVE}  Guardar aquí
    TX_LUGAR_NUEVO,   // {LV_SYMBOL_PLUS}  Lugar nuevo
    TX_LUGARES_GUARDADOS_CIFRADOS,   // Lugares guardados (cifrados)
    TX_LUGAR_NUEVO_2,   // Lugar nuevo
    TX_COORDENADAS_EN_GRADOS_40_4168_Y,   // Coordenadas en grados: «40,4168» y «-3,7038» (o «3,7038 O»).
    TX_CON_TU_POSICION_DEL_GPS_PONLE_UN,   // Con tu posición del GPS. Ponle un nombre y pulsa Guardar.
    TX_EL_GPS_AUN_NO_TIENE_POSICION,   // El GPS aún no tiene posición.
    TX_PUESTA_TU_POSICION_DEL_GPS,   // Puesta tu posición del GPS.
    TX_FALTA_EL_NOMBRE_DEL_LUGAR,   // Falta el nombre del lugar.
    TX_LAS_COORDENADAS_NO_VALEN_LATITUD,   // Las coordenadas no valen: latitud de -90 a 90 y longitud de -180 a ...
    TX_YA_HAY_300_LUGARES_BORRA_ALGUNO,   // Ya hay 300 lugares: borra alguno antes.
    TX_BORRAR_ESTE_LUGAR,   // ¿Borrar este lugar?
    TX_NOMBRE_P_EJ_CASA,   // Nombre (p. ej. Casa)
    TX_LATITUD_40_4168,   // Latitud (40,4168)
    TX_LONGITUD_3_7038,   // Longitud (-3,7038)
    TX_USAR_MI_POSICION,   // {LV_SYMBOL_GPS}  Usar mi posición
    TX_DEL_GENERADOR_ALEATORIO_DE,   // Del generador aleatorio de verdad (TRNG) del T-Deck.
    TX_LARGO_CARACTERES,   // Largo: %d caracteres
    TX_PALABRAS,   // Palabras: %d
    TX_SEPARADOR,   // Separador: %s
    TX_EL_WI_FI_ESTA_ENCENDIDO_UNOS_2,   // El Wi-Fi está encendido unos segundos (tiempo u hora): vuelve a int...
    TX_NO_SE_PUDO_GENERAR_EL_GENERADOR_2,   // No se pudo generar: el generador aleatorio (TRNG) no responde. (E-T...
    TX_UNOS_BITS_DE_AZAR_TOCA_EL_OJO,   // Unos %d bits de azar: %s. Toca el ojo para verla.
    TX_PRIMERO_PULSA_GENERAR,   // Primero pulsa Generar.
    TX_SIMBOLOS,   // Símbolos:
    TX_NINGUNO,   // Ninguno
    TX_TODOS,   // Todos
    TX_TUS_SIMBOLOS_P_EJ,   // Tus símbolos, p. ej. -_.!
    TX_TODOS_2,   // «Todos»: ! # $ % & * + - = ? @ _ . :
    TX_SIN_PARECIDOS_0_O_1_L_I,   // Sin parecidos (0 O 1 l I)
    TX_N_5_PALABRAS_EN_ESPANOL_SIN_TILDES,   // 5 palabras en español sin tildes ni ñ, con la primera letra en mayú...
    TX_N_1_PALABRA,   // -1 palabra
    TX_N_1_PALABRA_2,   // +1 palabra
    TX_MAYUSCULAS_2,   // Mayúsculas
    TX_CON_NUMERO,   // Con número
    TX_PALABRAS_SIN_TILDES_NI_N_SE,   // Palabras sin tildes ni ñ: se escriben en cualquier teclado.
    TX_FRASE,   // Frase
    TX_FACIL_DE_RECORDAR,   // Fácil de recordar
    TX_GENERAR,   // {LV_SYMBOL_REFRESH}  Generar
    TX_PULSA_GENERAR,   // Pulsa Generar
    TX_GUARDAR_COMO_CONTRASENA_NUEVA,   // {LV_SYMBOL_SAVE}  Guardar como contraseña nueva
    TX_OTRA_2,   // {LV_SYMBOL_REFRESH}  Otra
    TX_USAR_ESTA,   // {LV_SYMBOL_OK}  Usar esta
    TX_CLAVE_NO_VALIDA,   // clave no válida
    TX_CON_LA_HORA_DEL_GPS_CADA_CODIGO,   // Con la hora del GPS. Cada código vale unos segundos (los que salen ...
    TX_SIN_HORA_FIABLE_NO_HAY_CODIGOS,   // Sin hora fiable no hay códigos: hace falta la hora del GPS (sal al ...
    TX_AUN_NO_HAY_CUENTAS_PULSA_CUENTA,   // Aún no hay cuentas. Pulsa «Cuenta nueva» y escribe la clave que da ...
    TX_CUENTA_NUEVA,   // {LV_SYMBOL_PLUS}  Cuenta nueva
    TX_CIFRAS,   // %u cifras
    TX_CADA_S,   // Cada %u s
    TX_CUENTA,   // Cuenta
    TX_CUENTA_NUEVA_2,   // Cuenta nueva
    TX_LA_CLAVE_LA_DA_LA_WEB_AL_ACTIVAR,   // La clave la da la web al activar la verificación en dos pasos (letr...
    TX_FALTA_EL_NOMBRE_DE_LA_CUENTA,   // Falta el nombre de la cuenta.
    TX_LA_CLAVE_NO_VALE_SOLO_LETRAS_A_Z,   // La clave no vale: solo letras A-Z y cifras 2-7, y al menos 16.
    TX_YA_HAY_100_CUENTAS_BORRA_ALGUNA,   // Ya hay 100 cuentas: borra alguna antes.
    TX_BORRAR_ESTA_CUENTA_SIN_SU_CLAVE,   // ¿Borrar esta cuenta? Sin su clave ya no saldrán sus códigos.
    TX_NOMBRE_P_EJ_CORREO,   // Nombre (p. ej. Correo)
    TX_CLAVE_LETRAS_Y_CIFRAS,   // Clave (letras y cifras)
    TX_PAUSAR,   // {LV_SYMBOL_PAUSE}  Pausar
    TX_INICIAR,   // {LV_SYMBOL_PLAY}  Iniciar
    TX_VUELTA,   // %sVuelta %u: %s (+%s)
    TX_SE_ACABO_EL_TIEMPO,   // ¡Se acabó el tiempo!
    TX_PARAR,   // {LV_SYMBOL_STOP}  Parar
    TX_VUELTA_2,   // {LV_SYMBOL_LOOP}  Vuelta
    TX_A_CERO,   // {LV_SYMBOL_REFRESH}  A cero
    TX_REINICIAR,   // {LV_SYMBOL_REFRESH}  Reiniciar
    TX_EL_AVISO_SALE_AUNQUE_ESTES_EN,   // El aviso sale aunque estés en otra pantalla o con la bóveda bloquea...
    TX_AUN_SIN_HORA,   //  (aún sin hora)
    TX_EN_2,   // En: %s
    TX_EN_TU_POSICION_DEL_GPS,   // En: tu posición del GPS
    TX_EN_LA_ULTIMA_POSICION_DEL_GPS,   // En: la última posición del GPS
    TX_SIN_POSICION_ESPERA_AL_GPS_O,   // Sin posición: espera al GPS o elige un lugar guardado.
    TX_NOCHE_POLAR_HOY_EL_SOL_NO_SALE,   // Noche polar: hoy el sol no sale. Mediodía solar: %s
    TX_SOL_DE_MEDIANOCHE_HOY_NO_SE_PONE,   // Sol de medianoche: hoy no se pone. Mediodía solar: %s
    TX_SALIDA_PUESTA_MEDIODIA_LUZ_DEL,   // Salida: %s Puesta: %s Mediodía: %s Luz del día: %d h %02d min
    TX_DIA_2,   // {LV_SYMBOL_LEFT} Día
    TX_DIA_3,   // Día {LV_SYMBOL_RIGHT}
    TX_OTRO_SITIO_GPS_O_LUGARES,   // {LV_SYMBOL_GPS}  Otro sitio (GPS o lugares)
    TX_HORA_DE_AQUI_ESPANA_CON_1_O_2,   // Hora de aquí (España), con 1 o 2 minutos de error (método de la NOAA).
    TX_BATERIA_V,   // Batería: %s V · %d %%%s
    TX_BATERIA_NO_SE_PUEDE_LEER,   // Batería: no se puede leer
    TX_MICROSD_LIBRES_DE_USADOS,   // microSD: %s libres de %s (usados %s)
    TX_MICROSD_NO_SE_PUEDE_LEER_ESTA,   // microSD: no se puede leer (¿está puesta?)
    TX_MEMORIA_LIBRE_RAM_INTERNA_KB,   // Memoria libre: RAM interna %lu KB · PSRAM %lu KB
    TX_BOVEDA_V_FASE_HUELLA_ENCENDIDO,   // Bóveda v%s (Fase %d) · huella %02x%02x%02x%02x · encendido hace %lu...
    TX_ACTUALIZAR,   // {LV_SYMBOL_REFRESH}  Actualizar
    TX_TOCA_LA_PANTALLA_O_PULSA_INTRO,   // Toca la pantalla o pulsa Intro para salir
    TX_N_1_DADO,   // 1 dado
    TX_DADOS,   // %d dados
    TX_CARAS,   // Caras: %lu
    TX_EL_GENERADOR_ALEATORIO_TRNG_NO,   // El generador aleatorio (TRNG) no responde. (E-TRNG-10)
    TX_SUMA,   // Suma: %lu
    TX_D_SUMA,   // %dd%lu: %s (suma %lu)
    TX_CARA,   // CARA
    TX_CRUZ,   // CRUZ
    TX_MONEDA,   // Moneda
    TX_MONEDA_CARA,   // Moneda: cara
    TX_MONEDA_CRUZ,   // Moneda: cruz
    TX_TIRAR_DADOS,   // {LV_SYMBOL_SHUFFLE}  Tirar dados
    TX_N_1_DADO_2,   // -1 dado
    TX_N_1_DADO_3,   // +1 dado
    TX_ULTIMAS_TIRADAS,   // Últimas tiradas
    TX_DEL_GENERADOR_ALEATORIO_DE_2,   // Del generador aleatorio de verdad (TRNG): todas las caras salen igu...
    TX_EL_HISTORIAL_NO_TERMINA_DE,   // el historial no termina de guardarse en la tarjeta
    TX_N_2_3_4_DA_EN_VEZ_DE_14,   // 2+3×4 da «%s» en vez de «= 14»
    TX_N_1_0_NO_AVISA_DE_LA_DIVISION_POR,   // 1/0 no avisa de la división por cero («%s»)
    TX_SIN_30_DA_EN_VEZ_DE,   // sin(30°) da «%s» en vez de «%s»
    TX_EL_HISTORIAL_TIENE_LINEAS,   // el historial tiene %u líneas (deberían ser 2: 14 y %s)
    TX_REPETIR_REPITE_LA_LINEA_EN_EL,   // repetir «=» repite la línea en el historial
    TX_ANS_PONE_EN_VEZ_DE,   // «Ans» pone «%s» en vez de «%s»
    TX_N_2_3_4_14_1_0_AVISA_SIN_30_0_5,   // 2+3×4 = 14, 1/0 avisa, sin(30°) = 0,5; historial con 2 líneas (sin ...
    TX_LAS_TECLAS_ESCRIBEN_EN_VEZ_DE,   // las teclas «%s» escriben «%s» en vez de «%s»
    TX_E_INTRO_DAN_EN_VEZ_DE,   // «%s» e Intro dan «%s» en vez de «%s»
    TX_C_NO_LO_BORRA_TODO,   // «C» no lo borra todo
    TX_RETROCESO_NO_BORRA_LA_ULTIMA,   // Retroceso no borra la última cifra («%s»)
    TX_G_NO_CAMBIA_A_RADIANES,   // «G» no cambia a radianes
    TX_G_NO_VUELVE_A_GRADOS,   // «G» no vuelve a grados
    TX_LA_E_ESCRIBE_DEBERIA_SER_2,   // la «é» escribe «%s» (debería ser «2^»)
    TX_LOS_BOTONES_SIN_Y_E_ESCRIBEN,   // los botones «sin» y «e» escriben «%s» (debería ser «sin(e»)
    TX_BASICAS_CIENTIFICAS_MAYUS_ANS,   // básicas, científicas, Mayús, Ans, grados, Retroceso y la «é» de una...
    TX_NO_SE_PUDO_LEER_EL_ARCHIVO_DE_LA,   // no se pudo leer el archivo de la prueba
    TX_EL_HISTORIAL_SE_LEE_SIN_CIFRAR,   // ¡el historial se lee sin cifrar en la tarjeta!
    TX_TRAS_RELEER_LA_TARJETA_EL,   // tras releer la tarjeta, el historial no está igual (%u líneas)
    TX_LA_PANTALLA_NO_ENSENA_EL,   // la pantalla no enseña el historial releído (la más nueva arriba)
    TX_TRAS_RELEER_ANS_NO_ES_EL_ULTIMO,   // tras releer, «Ans» no es el último resultado (42)
    TX_BORRAR_HISTORIAL_NO_PIDE,   // «Borrar historial» no pide confirmación
    TX_CANCELAR_BORRA_EL_HISTORIAL_O_NO,   // «Cancelar» borra el historial o no cierra la pregunta
    TX_ATRAS_CON_LA_PREGUNTA_ABIERTA,   // Atrás con la pregunta abierta borra el historial o sale
    TX_BORRAR_NO_VACIA_EL_HISTORIAL,   // «Borrar» no vacía el historial
    TX_TRAS_BORRAR_Y_RELEER_LA_TARJETA,   // tras borrar y releer la tarjeta, vuelve el historial
    TX_CIFRADO_SIN_12345_1_LEGIBLE_EN,   // cifrado (sin «12345+1» legible en la tarjeta), sigue tras releerla ...
    TX_DICIEMBRE_DE_2026,   // Diciembre de 2026
    TX_EL_TITULO_ES,   // el título es «%s»
    TX_EL_DIA_1_NO_CAE_EN_MARTES,   // el día 1 no cae en martes
    TX_SALEN_DIAS_DEBERIAN_SER_31,   // salen %d días (deberían ser 31)
    TX_LOS_FESTIVOS_DE_DICIEMBRE_NO,   // los festivos de diciembre no salen bien (6, 8 y 25)
    TX_LA_CASILLA_DEL_DIA_6_DICE,   // la casilla del día 6 dice «%s»
    TX_EL_8_NO_DICE_INMACULADA,   // el 8 no dice «Inmaculada Concepción»
    TX_EL_VIERNES_SANTO_DE_2027_26_DE,   // el Viernes Santo de 2027 (26 de marzo) no sale
    TX_DICIEMBRE_DE_2026_EMPIEZA_EN,   // diciembre de 2026 empieza en martes; 6, 8 y 25 en rojo; Viernes San...
    TX_NO_SE_ABRE_EL_EDITOR_DEL_DIA,   // no se abre el editor del día
    TX_ATRAS_CON_CAMBIOS_NO_PREGUNTA,   // Atrás con cambios no pregunta
    TX_NO_EMPIEZA_A_GUARDAR,   // no empieza a guardar: %s
    TX_LA_NOTA_NO_ESTA_EN_LA_BASE_DE,   // la nota no está en la base de datos
    TX_TRAS_GUARDAR_SIGUE_DICIENDO_QUE,   // tras guardar sigue diciendo que hay cambios
    TX_TRAS_RELEER_LA_TARJETA_LA_NOTA,   // tras releer la tarjeta, la nota no está
    TX_EL_DIA_8_NO_SALE_MARCADO_CON,   // el día 8 no sale marcado con nota
    TX_BORRAR_NO_PIDE_CONFIRMACION,   // Borrar no pide confirmación
    TX_LA_NOTA_NO_SE_BORRA,   // la nota no se borra
    TX_GUARDADA_CIFRADA_SIGUE_TRAS,   // guardada cifrada, sigue tras releer la tarjeta, raya en el día 8, p...
    TX_DEJA_BLOQUEAR_SIN_GUARDAR_LO,   // deja bloquear sin guardar lo escrito
    TX_TRAS_GUARDAR_SIGUE_SIN_DEJAR,   // tras guardar, sigue sin dejar bloquear
    TX_LO_ESCRITO_NO_SE_GUARDO,   // lo escrito no se guardó
    TX_LO_ESCRITO_SE_GUARDA_SOLO_ANTES,   // lo escrito se guarda solo antes de bloquear
    TX_LAS_COORDENADAS_SALEN_COMO,   // las coordenadas salen como «%s»
    TX_NO_SALE_LA_ALTITUD_657_M,   // no sale la altitud (657 m)
    TX_GUARDAR_AQUI_NO_PONE_LA_POSICION,   // «Guardar aquí» no pone la posición (%s, %s)
    TX_EL_LUGAR_NO_ESTA_BIEN_EN_LA_BASE,   // el lugar no está bien en la base de datos tras releerla
    TX_LA_LISTA_TIENE_LUGARES,   // la lista tiene %u lugares
    TX_EL_E,   // el E 
    TX_DICE_DEBERIA_505_KM_HACIA_EL_E,   // dice «%s» (debería: 505 km hacia el E)
    TX_EL_LUGAR_NO_SE_BORRA,   // el lugar no se borra
    TX_MADRID_BARCELONA_CIFRADO_RELEIDO,   // Madrid → Barcelona: «%s»; cifrado, releído y borrado
    TX_NO_SE_ABRE_EL_EDITOR_DE_CUENTAS,   // no se abre el editor de cuentas
    TX_LA_CLAVE_NO_VA_EN_UN_CAMPO,   // la clave no va en un campo oculto
    TX_ACEPTA_UNA_CLAVE_QUE_NO_VALE,   // acepta una clave que no vale («ABC1»)
    TX_NO_GUARDA,   // no guarda: %s
    TX_LA_CUENTA_NO_ESTA_BIEN_GUARDADA,   // la cuenta no está bien guardada (la clave, en mayúsculas y sin espa...
    TX_EL_CODIGO_EN_T_59_S_NO_ES_287,   // el código en t = 59 s no es 287 082
    TX_SIN_HORA_FIABLE,   // Sin hora fiable
    TX_SIN_HORA_FIABLE_DEBERIA_SALIR_Y,   // sin hora fiable debería salir «--- ---» y el aviso
    TX_LA_CLAVE_SE_VE_EN_CLARO_EN_LA,   // ¡la clave se ve en claro en la pantalla!
    TX_LA_CUENTA_NO_SE_BORRA,   // la cuenta no se borra
    TX_RFC_6238_287_082_CLAVE_OCULTA_Y,   // RFC 6238: 287 082; clave oculta y cifrada; sin hora fiable no hay c...
    TX_NO_GENERA_TRNG,   // no genera (¿TRNG?)
    TX_LA_CONTRASENA_NO_TIENE_24,   // la contraseña no tiene 24 caracteres de los 4 tipos
    TX_CON_SIN_PARECIDOS_SALE_UN_0_O_O,   // con «Sin parecidos» sale un 0, O, o, 1, l o I
    TX_LA_CONTRASENA_GENERADA_NO_SALE,   // la contraseña generada no sale oculta
    TX_GUARDAR_COMO_CONTRASENA_NUEVA_NO,   // «Guardar como contraseña nueva» no la pone en el editor
    TX_EL_BOTON_NO_QUEDA_MARCADO_O,   // el botón «- _» no queda marcado (o «Todos» sigue marcado)
    TX_CON_SALE_OTRO_SIMBOLO_O_NINGUNO,   // con «- _» sale otro símbolo (o ninguno)
    TX_LOS_MIOS_SE_CORTA_AL_ABRIR_EL,   // «Los míos» #%%&* se corta al abrir el panel («%s»)
    TX_CON_LOS_MIOS_NO_SALE_EL_CAMPO,   // con «Los míos» no sale el campo para escribirlos
    TX_A_B_1_EN_LOS_MIOS_NO_SE_QUEDA_EN,   // «a!?b 1» en «Los míos» no se queda en «!?» («%s»)
    TX_CON_LOS_MIOS_SALE_OTRO_SIMBOLO_O,   // con «Los míos» = !? sale otro símbolo (o ninguno)
    TX_LOS_MIOS_SIN_SIGNOS_VALIDOS_NO_2,   // «Los míos» sin signos válidos no avisa
    TX_NO_GENERA_LA_FRASE,   // no genera la frase
    TX_LA_FRASE_NO_TIENE_6_PALABRAS,   // la frase no tiene 6 palabras (%d guiones)
    TX_EL_BOTON_FACIL_DE_RECORDAR_NO_LA,   // el botón «Fácil de recordar» no la elige (o no se ven sus opciones)
    TX_FACIL_DE_RECORDAR_NO_SALE_COMO,   // «Fácil de recordar» no sale como Caballo.Puerta.Nube.Lento.Mar.27
    TX_N_24_CARACTERES_DE_4_TIPOS_OCULTA,   // 24 caracteres de 4 tipos, oculta, pasa al gestor; «- _» y «Los míos...
    TX_N_3_DADOS_DE_6_DAN,   // 3 dados de 6 dan %lu
    TX_UN_DADO_DA,   // un dado da %lu
    TX_LA_CARA_SALE_VECES_DE_600,   // la cara %d sale %lu veces de 600
    TX_LA_MONEDA_NO_RESPONDE,   // la moneda no responde
    TX_LA_MONEDA_SALE_CARA_DE_400_VECES,   // la moneda sale cara %lu de 400 veces
    TX_N_600_TIRADAS_MONEDA_CARAS_DE_400,   // 600 tiradas: %lu %lu %lu %lu %lu %lu; moneda: %lu caras de 400
    TX_EL_TEMPORIZADOR_DE_1_S_NO_AVISA,   // el temporizador de 1 s no avisa
    TX_AVISA_A_LOS_MS_DEBERIA_A_LOS,   // avisa a los %lu ms (debería, a los 1000)
    TX_NO_SALE_EL_AVISO_EN_LA_PANTALLA,   // no sale el aviso en la pantalla
    TX_EL_ALTAVOZ_NO_RESPONDE_I2S,   // el altavoz no responde (I2S)
    TX_PARAR_NO_QUITA_EL_AVISO_O_EL,   // «Parar» no quita el aviso o el sonido
    TX_AVISA_A_LOS_MS_CON_PITIDOS_PARAR,   // avisa a los %lu ms con pitidos; «Parar» lo quita
    TX_EL_ALTAVOZ_NO_RESPONDE_O_NO_SE,   // el altavoz no responde o no se suelta
    TX_EL_SEGUNDO_PITIDO_FALLA,   // el segundo pitido falla
    TX_TRAS_EL_PRIMER_PITIDO_FALTAN_B,   // tras el primer pitido faltan %ld B de RAM interna
    TX_CADA_PITIDO_SE_QUEDA_B_DE_RAM,   // cada pitido se queda %ld B de RAM interna
    TX_MIENTRAS_SUENA_USA_B_DE_RAM_2,   // mientras suena usa %ld B de RAM interna y los suelta al callar (lib...
    TX_SALIDA_8_22,   // Salida: 8:22
    TX_PUESTA_17_48,   // Puesta: 17:48
    TX_SALIDA,   // Salida: 
    TX_EN_MADRID_EL_5_12_2026_SALE,   // en Madrid el 5-12-2026 sale «%s» (debería: salida 8:22, puesta 17:48)
    TX_MADRID_5_12_2026,   // Madrid, 5-12-2026: %s
    TX_LA_LECTURA_NO_TIENE_SENTIDO_MV,   // la lectura no tiene sentido (%lu mV)
    TX_LA_BATERIA_MARCA_MV_FUERA_DE_2_5,   // la batería marca %lu mV (fuera de 2,5-4,7 V)
    TX_TRAS_LEER_LA_BATERIA_EL_TRNG_NO,   // tras leer la batería, el TRNG no funciona
    TX_V_EL_TRNG_SIGUE_BIEN_DESPUES,   // %s V (%d %%); el TRNG sigue bien después
    TX_NO_SE_PUEDE_LEER_EL_ESPACIO_DE,   // no se puede leer el espacio de la microSD
    TX_LOS_NUMEROS_NO_TIENEN_SENTIDO_DE,   // los números no tienen sentido (%llu de %llu bytes)
    TX_EN_TOTAL_LIBRES,   // %s en total, %s libres
    TX_AMBAR,   // Ámbar
    TX_TURQUESA,   // Turquesa
    TX_VERDE,   // Verde
    TX_ROJO,   // Rojo
    TX_VIOLETA,   // Violeta
    TX_AZUL,   // Azul
    TX_ROSA,   // Rosa
    TX_GRIS,   // Gris
    TX_ULTIMO_CAMBIO,   // Último cambio: 
    TX_NO_HAY_MEMORIA_PARA_GUARDAR_NO,   // No hay memoria para guardar: no ha cambiado nada. (E-BD-02)
    TX_ABRIENDO_LA_BOVEDA,   // Abriendo la bóveda…
    TX_NO_SE_PUEDE_LEER_LA_BASE_DE,   // No se puede leer la base de datos de la microSD (ni sus copias). Pa...
    TX_AUN_NO_HAY_NOTAS_CREA_UNA_CON,   // Aún no hay notas: crea una con «Nueva nota».
    TX_NO_HAY_CONTRASENAS_DEL_CSV_DE,   // No hay contraseñas del CSV de Google. Se importan desde Transferir ...
    TX_AUN_NO_HAY_CONTRASENAS_TUYAS,   // Aún no hay contraseñas tuyas: añade una con «Nueva contraseña».
    TX_ENCONTRADAS_INTRO_IR_A_LA_LISTA,   // Encontradas: %u. Intro = ir a la lista.
    TX_N_1_NOTA_ESCRIBE_PARA_BUSCAR_INTRO,   // 1 nota. Escribe para buscar; Intro = ir a la lista.
    TX_NOTAS_ESCRIBE_PARA_BUSCAR_INTRO,   // %u notas. Escribe para buscar; Intro = ir a la lista.
    TX_N_1_WEB,   // 1 web
    TX_WEBS,   // %u webs
    TX_N_1_CONTRASENA,   // 1 contraseña
    TX_CONTRASENAS_2,   // %u contraseñas
    TX_ESCRIBE_PARA_BUSCAR_INTRO_IR_A,   // %s, %s%s. Escribe para buscar; Intro = ir a la lista.
    TX_DEL_CSV_DE_GOOGLE,   //  del CSV de Google
    TX_VER_MAS,   // {LV_SYMBOL_DOWN}  Ver %u más
    TX_MIAS,   // Mías
    TX_BORRAR_TODAS_LAS_DE_GOOGLE,   // {LV_SYMBOL_TRASH}  Borrar todas las de Google
    TX_NUEVA_CONTRASENA,   // {LV_SYMBOL_PLUS}  Nueva contraseña
    TX_SIN_USUARIO,   // (sin usuario)
    TX_USUARIOS,   // %u usuarios
    TX_NOTA_NUEVA,   // Nota nueva
    TX_CAMBIO_DE_CONTRASENA_PENDIENTE,   // {LV_SYMBOL_REFRESH}  Cambio de contraseña pendiente: termínalo
    TX_CAMBIAR_LA_CONTRASENA_EN_LA_WEB_2,   // {LV_SYMBOL_REFRESH}  Cambiar la contraseña en la web
    TX_CONTRASENAS_ANTIGUAS_2,   // {LV_SYMBOL_LIST}  Contraseñas antiguas · %u
    TX_CONTRASENA_GOOGLE,   // Contraseña · Google
    TX_NO_HAY_MEMORIA_PARA_GUARDAR_NO_2,   // No hay memoria para guardar: no se ha borrado nada. (E-BD-03)
    TX_BORRANDO,   // Borrando…
    TX_BORRAR_LA_CONTRASENA_IMPORTADA,   // ¿Borrar la contraseña importada del CSV de Google? Las de «Mías» no...
    TX_BORRAR_LAS_CONTRASENAS,   // ¿Borrar las %u contraseñas importadas del CSV de Google? Las de «Mí...
    TX_BORRAR_TODAS,   // {LV_SYMBOL_TRASH}  Borrar todas
    TX_BUSCAR,   // Buscar…
    TX_N_1_USUARIO_EN,   // 1 usuario en %s
    TX_USUARIOS_EN,   // %u usuarios en %s
    TX_YA_NO_QUEDA_NINGUN_USUARIO_EN,   // Ya no queda ningún usuario en esta web.
    TX_ANADIR_USUARIO,   // {LV_SYMBOL_PLUS}  Añadir usuario
    TX_BORRAR_ESTA_NOTA_NO_SE_PODRA,   // ¿Borrar esta nota? No se podrá recuperar.
    TX_TIRAR_ESTA_NOTA_NUEVA,   // ¿Tirar esta nota nueva?
    TX_TITULO,   // Título
    TX_ESCRIBE_AQUI,   // Escribe aquí…
    TX_BORRAR_ESTA_CONTRASENA_NO_SE,   // ¿Borrar esta contraseña? No se podrá recuperar.
    TX_TIRAR_ESTA_CONTRASENA_NUEVA,   // ¿Tirar esta contraseña nueva?
    TX_ESCRIBIR_USUARIO,   // Escribir usuario
    TX_ESCRIBIR_CONTRASENA,   // Escribir contraseña
    TX_USUARIO_TAB_CONTRASENA,   // Usuario + Tab + contraseña
    TX_CONTRASENA_PUESTA_PULSA_GUARDAR,   // Contraseña puesta: pulsa Guardar para guardarla.
    TX_SUGERIR_CONTRASENA,   // Sugerir contraseña
    TX_ESTA_CONTRASENA_YA_NO_ESTA,   // Esta contraseña ya no está.
    TX_WEB_O_ENLACE_P_EJ_GOOGLE_COM,   // Web o enlace (p. ej. google.com)
    TX_USUARIO_O_CORREO,   // Usuario o correo
    TX_ESCRIBIR_USUARIO_2,   // {LV_SYMBOL_KEYBOARD}  Escribir usuario
    TX_ESCRIBIR_CONTRASENA_2,   // {LV_SYMBOL_KEYBOARD}  Escribir contraseña
    TX_USUARIO_TAB_CONTRASENA_2,   // {LV_SYMBOL_KEYBOARD}  Usuario + Tab + contraseña
    TX_SUGERIR_CONTRASENA_2,   // {LV_SYMBOL_REFRESH}  Sugerir contraseña
    TX_PASAR_A_MIS_CONTRASENAS,   // Pasar a «Mis contraseñas»
    TX_NOMBRE_OPCIONAL,   // Nombre (opcional)
    TX_NOTA_OPCIONAL,   // Nota (opcional)
    TX_YA_HAY_UNA_CONTRASENA_NUEVA,   // Ya hay una contraseña nueva pendiente. Si ya la has escrito en la w...
    TX_HACER_OTRA,   // {LV_SYMBOL_REFRESH}  Hacer otra
    TX_ESCRITA_DOS_VECES_NUEVA_TAB_Y,   // Escrita dos veces (nueva, Tab y nueva). Pulsa tú Intro en el ordena...
    TX_ESCRITA_UNA_VEZ_PULSA_TU_INTRO,   // Escrita una vez. Pulsa tú Intro en el ordenador: el T-Deck nunca lo...
    TX_ESCRIBIR_ANTIGUA,   // Escribir antigua
    TX_PRIMERO_GENERAR_NUEVA,   // Primero, «Generar nueva».
    TX_ESCRIBIR_NUEVA_DOS_VECES,   // Escribir nueva (dos veces)
    TX_ESCRIBIR_NUEVA_UNA_VEZ,   // Escribir nueva (una vez)
    TX_LA_WEB_YA_HA_ACEPTADO_LA,   // ¿La web ya ha aceptado la contraseña nueva? Al confirmar, la nueva ...
    TX_SI_CONFIRMAR,   // {LV_SYMBOL_OK}  Sí, confirmar
    TX_DESCARTAR_LA_CONTRASENA_NUEVA_SI,   // ¿Descartar la contraseña nueva? Si ya la has cambiado en la web, no...
    TX_DESCARTAR_LA_NUEVA,   // {LV_SYMBOL_TRASH}  Descartar la nueva
    TX_HAY_UNA_CONTRASENA_NUEVA,   // Hay una contraseña nueva pendiente de antes: sigue con «Escribir nu...
    TX_EN_EL_ORDENADOR_ABRE_EN_LA_WEB,   // En el ordenador, abre en la web la página de cambiar la contraseña....
    TX_N_1_ESCRIBIR_ANTIGUA,   // {LV_SYMBOL_KEYBOARD}  1. Escribir antigua
    TX_N_2_GENERAR_NUEVA,   // {LV_SYMBOL_REFRESH}  2. Generar nueva
    TX_OTRO_TIPO_SI_LA_WEB_PIDE_OTRA,   // Otro tipo (si la web pide otra cosa)
    TX_NUEVA_PENDIENTE_HASTA_CONFIRMAR,   // Nueva, pendiente: hasta «Confirmar cambio», la contraseña de esta c...
    TX_ESCRIBIR_NUEVA_LA_ESCRIBE_DOS,   // «Escribir nueva» la escribe dos veces (nueva, Tab y nueva), para el...
    TX_N_3_ESCRIBIR_NUEVA,   // {LV_SYMBOL_KEYBOARD}  3. Escribir nueva
    TX_SOLO_UNA_VEZ,   // {LV_SYMBOL_KEYBOARD}  Solo una vez
    TX_CUANDO_LA_WEB_DIGA_QUE_LA,   // Cuando la web diga que la contraseña ha cambiado:
    TX_N_4_CONFIRMAR_CAMBIO,   // {LV_SYMBOL_OK}  4. Confirmar cambio
    TX_USADA_HASTA_EL,   // Usada hasta el 
    TX_SIN_FECHA_LA_HORA_NO_ERA_FIABLE,   // Sin fecha (la hora no era fiable)
    TX_BORRAR_LA_CONTRASENA_ANTIGUA_DE,   // ¿Borrar la contraseña antigua de esta cuenta? No se podrá recuperar.
    TX_BORRAR_LAS_CONTRASENAS_ANTIGUAS,   // ¿Borrar las %u contraseñas antiguas de esta cuenta? No se podrán re...
    TX_LAS_5_ULTIMAS_CONTRASENAS_DE,   // Las 5 últimas contraseñas de esta cuenta, de la más reciente a la m...
    TX_ESTA_CUENTA_NO_TIENE_CONTRASENAS,   // Esta cuenta no tiene contraseñas antiguas.
    TX_BORRAR_LAS_CONTRASENAS_ANTIGUAS_2,   // {LV_SYMBOL_TRASH}  Borrar las contraseñas antiguas
    TX_CONTRASENAS_ANTIGUAS_BORRADAS,   // Contraseñas antiguas borradas.
    TX_NUEVA_CONTRASENA_GUARDADA,   // Nueva contraseña guardada (cifrada) como pendiente. Ahora, «Escribi...
    TX_CAMBIO_CONFIRMADO_LA_NUEVA_YA_ES,   // Cambio confirmado: la nueva ya es la contraseña de esta cuenta, y l...
    TX_NUEVA_DESCARTADA_LA_CONTRASENA,   // Nueva descartada: la contraseña sigue siendo la de antes.
    TX_NO_SE_PUDO_LEER_LA_BASE_DE_DATOS,   // No se pudo leer la base de datos de notas y contraseñas (ni su .tmp...
    TX_LA_BASE_DE_DATOS_SE_DESCIFRO,   // La base de datos se descifró, pero su contenido no es válido (E-BD-19)
    TX_SE_TERMINO_DE_GUARDAR_UN_CAMBIO,   // Se terminó de guardar un cambio que quedó a medias (corte de luz).
    TX_EL_ARCHIVO_ESTABA_DANADO_SE_HA,   // El archivo estaba dañado: se ha recuperado la copia de seguridad má...
    TX_NO_SE_PUDO_GUARDAR_LA_BASE_DE,   // No se pudo guardar la base de datos (Utilidades; no ha cambiado nad...
    TX_NO_SE_PUDO_GUARDAR_LA_BASE_DE_2,   // No se pudo guardar la base de datos de notas y contraseñas (no ha c...
    TX_NO_SE_PUDO_GUARDAR_EN_LA_MICROSD_8,   // No se pudo guardar en la microSD: no se ha borrado nada. Revisa la ...
    TX_NOTA_GUARDADA,   // Nota guardada.
    TX_NOTA_BORRADA,   // Nota borrada.
    TX_PASADA_A_MIS_CONTRASENAS,   // Pasada a «Mis contraseñas».
    TX_CONTRASENA_GUARDADA,   // Contraseña guardada.
    TX_BORRADA_1_CONTRASENA_DEL_CSV_DE,   // Borrada 1 contraseña del CSV de Google.
    TX_BORRADAS_CONTRASENAS_DEL_CSV_DE,   // Borradas %u contraseñas del CSV de Google.
    TX_CONTRASENA_BORRADA,   // Contraseña borrada.
    TX_GUARDADO,   // Guardado.
    TX_NUEVA_NOTA,   // {LV_SYMBOL_PLUS}  Nueva nota
    TX_LA_TAREA_DE_FONDO_NO_TERMINA_MAS,   // la tarea de fondo no termina (más de 30 s)
    TX_LA_PRUEBA_SE_CORTO_NO_SE_TOCA,   // la prueba se cortó: no se toca nada
    TX_LA_BOVEDA_NO_ESTA_ABIERTA_2,   // la bóveda no está abierta
    TX_TU_BOVEDA_AUN_SE_ESTA_ABRIENDO_O,   // tu bóveda aún se está abriendo o guardando: espera un momento y repite
    TX_NO_HAY_MEMORIA_PARA_TOMAR_LA,   // no hay memoria para tomar la huella de tus datos
    TX_EL_GENERADOR_ALEATORIO_TRNG_NO_2,   // el generador aleatorio (TRNG) no responde
    TX_NO_SE_PUEDE_ESCRIBIR_EN_LA,   // no se puede escribir en la microSD
    TX_TUS_NOTAS_Y_CONTRASENAS,   // tus notas y contraseñas, apartadas; la prueba va en %s/
    TX_EL_EDITOR_NO_ABRE_UNA_NOTA_NUEVA,   // el editor no abre una nota nueva
    TX_NO_SE_GUARDO,   // «%s» no se guardó: %s
    TX_NO_ESTA_TRAS_GUARDARLA,   // «%s» no está tras guardarla: %s
    TX_ZAPATO_ARBOL_NANDU_Y_NUBE,   // Zapato, árbol, Ñandú y nube: guardadas (cifradas) en la carpeta de ...
    TX_EN_LA_LISTA,   // en la lista
    TX_SALE_Y_DEBIA_SER_ARBOL_NUBE,   // sale (y debía ser árbol, nube, Ñandú, Zapato)
    TX_NANDU_ENCUENTRA,   // «nandu» encuentra: %s
    TX_NADA_2,   // nada
    TX_BLANCA_DENTRO_DEL_TEXTO_DE_NUBE,   // «blanca» (dentro del texto de «nube») encuentra: %s
    TX_NO_SE_ABRE_LA_NOTA_NUBE,   // no se abre la nota «nube»
    TX_NO_SE_DIO_CUENTA_DE_QUE_LA_NOTA,   // no se dio cuenta de que la nota había cambiado
    TX_ATRAS_NO_PREGUNTO_GUARDAR_O,   // Atrás no preguntó «¿Guardar o descartar cambios?» con sus botones
    TX_TRAS_DESCARTAR_LA_NOTA_CAMBIO_O,   // tras «Descartar», la nota cambió o la pregunta siguió abierta
    TX_PREGUNTO_GUARDAR_O_DESCARTAR,   // preguntó «¿Guardar o descartar cambios?» y, al descartar, la nota s...
    TX_ATRAS_NO_PREGUNTO_GUARDAR_O_2,   // Atrás no preguntó «¿Guardar o descartar cambios?»
    TX_TRAS_GUARDAR_EL_TEXTO_NO_CAMBIO,   // tras «Guardar» el texto no cambió (%s)
    TX_GUARDADA_DESDE_LA_PREGUNTA,   // guardada desde la pregunta: «%s»
    TX_NO_SE_ABRE_LA_NOTA_ZAPATO,   // no se abre la nota «Zapato»
    TX_BORRAR_ESTA_NOTA,   // ¿Borrar esta nota?
    TX_NO_PIDIO_CONFIRMACION_ANTES_DE,   // no pidió confirmación antes de borrar
    TX_ZAPATO_SIGUE_AHI_TRAS_BORRARLA,   // «Zapato» sigue ahí tras borrarla
    TX_PIDIO_CONFIRMACION_Y_ZAPATO_YA,   // pidió confirmación y «Zapato» ya no está (quedan 3)
    TX_NO_SE_GUARDO_2,   // no se guardó: %s
    TX_NO_ESTA_TRAS_GUARDARLA_2,   // no está tras guardarla
    TX_GOOGLE_COM_ANA_CORREO_ES,   // google.com · ana@correo.es: guardada
    TX_NO_SE_ABRE_LA_CONTRASENA_DE,   // no se abre la contraseña de google.com
    TX_LA_CONTRASENA_NO_SALE_OCULTA_AL,   // la contraseña NO sale oculta al abrirla
    TX_SALE_OCULTA_EL_OJO_ESTA,   // sale oculta (el ojo está desactivado en Accesibilidad: no se prueba)
    TX_EL_OJO_NO_LA_ENSENA,   // el ojo no la enseña
    TX_AL_PULSAR_OTRA_VEZ_EL_OJO_NO_SE,   // al pulsar otra vez el ojo no se oculta
    TX_SALE_OCULTA_SOLO_PUNTOS_EL_OJO,   // sale oculta (solo puntos), el ojo la enseña y la vuelve a ocultar
    TX_NO_SE_ABRE_EL_EDITOR,   // no se abre el editor
    TX_SUGERIR_CONTRASENA_NO_ABRE_SU,   // «Sugerir contraseña» no abre su panel
    TX_AL_ABRIR_EL_PANEL_LOS_MIOS_SE,   // al abrir el panel, «Los míos» (#%%&*) se corta: «%s»
    TX_LA_SUGERIDA_NO_TIENE_18,   // la sugerida no tiene 18 caracteres con - o _ (tiene %u)
    TX_AL_ABRIRSE_EL_FOCO_NO_ESTA_EN,   // al abrirse, el foco no está en «Usar esta»
    TX_ATRAS_NO_CIERRA_EL_PANEL_O_TOCA,   // Atrás no cierra el panel, o toca la contraseña
    TX_AL_CERRARLO_LO_SUGERIDO_SE_QUEDA,   // al cerrarlo, lo sugerido se queda en el panel
    TX_USAR_ESTA_NO_LA_PONE_OCULTA_EN,   // «Usar esta» no la pone (oculta) en el campo de la contraseña
    TX_TRAS_GUARDAR_Y_LEER_DE_LA,   // tras guardar y leer de la tarjeta, no está (o no es «Mía», o es otr...
    TX_LAS_OPCIONES_18_CARACTERES_LOS,   // las opciones (18 caracteres, - _, «Los míos» #%%&*) no se guardaron...
    TX_N_18_CARACTERES_CON_O_LOS_MIOS,   // 18 caracteres con - o _; «Los míos» intactos; Atrás no toca nada; «...
    TX_EL_SEGUNDO_USUARIO_NO_SE_GUARDO,   // el segundo usuario no se guardó: %s
    TX_NO_SALE_GOOGLE_COM,   // (no sale google.com)
    TX_N_2_USUARIOS,   // 2 usuarios
    TX_LA_LISTA_ENSENA_GOOGLE_COM,   // la lista enseña «google.com: %s»%s
    TX_DEBIA_SER_2_USUARIOS,   //  (debía ser «2 usuarios»)
    TX_DEJO_GUARDAR_EL_MISMO_USUARIO,   // dejó guardar el mismo usuario otra vez
    TX_YA_HAY_UNA_CONTRASENA_DE_ESE_2,   // Ya hay una contraseña de ese usuario
    TX_NO_AVISO,   // no avisó: «%s»
    TX_ANA_CORREO_ES_EN_GOOGLE_COM,   // «ANA@correo.es» en google.com: avisa «Ya hay una contraseña de ese ...
    TX_BORRAR_TODAS_2,   // Borrar todas
    TX_GOOGLE_COM_2_USUARIOS,   // google.com: 2 usuarios
    TX_NUEVA_CONTRASENA_2,   // Nueva contraseña
    TX_LA_LISTA_DE_GOOGLE_ENSENA,   // la lista de «Google» enseña «%s»
    TX_LA_LISTA_DE_MIAS_ENSENA,   // la lista de «Mías» enseña «%s»
    TX_EL_BOTON_GRANDE_NO_CAMBIA_NUEVA,   // el botón grande no cambia («Nueva contraseña» / «Borrar todas»)
    TX_NO_SE_ABRE_UNA_DE_GOOGLE,   // no se abre una de «Google»
    TX_NO_SE_GUARDA_UNA_DE_GOOGLE,   // no se guarda una de «Google»
    TX_NO_SE_ABRE_TRAS_PASARLA,   // no se abre tras pasarla
    TX_PASAR_A_MIS_CONTRASENAS_NO_SALE,   // «Pasar a Mis contraseñas» no sale (solo) en las de «Google»
    TX_AL_EDITARLA_EN_EL_T_DECK_UNA_DE,   // al editarla en el T-Deck, una de «Google» cambia de grupo
    TX_PASAR_A_MIS_CONTRASENAS_NO_LA,   // «Pasar a Mis contraseñas» no la pasa
    TX_BORRAR_LAS_2_CONTRASENAS,   // ¿Borrar las 2 contraseñas
    TX_NO_PREGUNTA_ANTES_DE_BORRAR,   // no pregunta antes de borrar («%s»)
    TX_BORRAR_TODAS_LAS_DE_GOOGLE_TOCA_2,   // «Borrar todas las de Google» toca las mías o deja alguna
    TX_TRAS_VOLVER_A_ABRIR_LA_BOVEDA_EL,   // tras volver a abrir la bóveda, el borrado no está guardado
    TX_CADA_GRUPO_CON_SU_LISTA_EDITAR,   // cada grupo con su lista; editar no cambia de grupo; «Pasar a Mis co...
    TX_EL_EDITOR_NO_ABRE_UNA_CONTRASENA,   // el editor no abre una contraseña nueva
    TX_EN_UNA_CONTRASENA_NUEVA_AUN_SIN,   // en una contraseña nueva (aún sin guardar) salen los botones de escr...
    TX_NO_HAY_MEMORIA_PSRAM_PARA_EL,   // no hay memoria (PSRAM) para el ordenador de mentira
    TX_EN_UNA_CONTRASENA_GUARDADA_NO,   // en una contraseña guardada no salen los botones de escribir por USB
    TX_USUARIO_TAB_CONTRASENA_TECLAS,   // «Usuario + Tab + contraseña»: %u teclas (debían ser %u), %u Tab (en...
    TX_Y_PULSO_INTRO,   // , ¡y pulsó Intro!
    TX_CON_CAMBIOS_SIN_GUARDAR_NO,   // con cambios sin guardar, no pregunta «¿Guardar o descartar cambios?...
    TX_TRAS_DESCARTAR_EL_USUARIO_NO,   // tras «Descartar», el usuario no vuelve a ser el guardado
    TX_TRAS_DESCARTAR_ESCRIBIR_USUARIO,   // tras «Descartar», «Escribir usuario» escribe %u teclas (debían ser %u)
    TX_CON_CAMBIOS_SIN_GUARDAR_NO_2,   // con cambios sin guardar, no pregunta antes de escribir
    TX_GUARDAR_EN_LA_PREGUNTA_NO_GUARDA,   // «Guardar» (en la pregunta) no guarda antes de escribir
    TX_TRAS_GUARDAR_ESCRIBIR_CONTRASENA,   // tras «Guardar», «Escribir contraseña» escribe %u teclas (debían ser...
    TX_SOLO_EN_LAS_GUARDADAS_USUARIO,   // solo en las guardadas; «Usuario + Tab + contraseña» = %u teclas, un...
    TX_NO_ESTA_LA_CONTRASENA_DE_GOOGLE,   // no está la contraseña de google.com
    TX_SIN_CAMBIO_EN_MARCHA_YA_SALEN,   // sin cambio en marcha ya salen los pasos 3 y 4
    TX_ESCRIBIR_ANTIGUA_ESCRIBE_TECLAS,   // «Escribir antigua» escribe %u teclas (debían ser %u)
    TX_TRAS_VOLVER_A_ABRIR_LA_BOVEDA_LA,   // tras volver a abrir la bóveda, la contraseña no está
    TX_LA_NUEVA_PENDIENTE_NO_ES_FACIL,   // la nueva pendiente no es «Fácil de recordar» (o no se guardó en la ...
    TX_AL_GENERAR_LA_NUEVA_LA_ANTIGUA,   // al generar la nueva, la antigua ha cambiado: debe seguir hasta «Con...
    TX_LA_NUEVA_NO_SALE_OCULTA_EN_SU,   // la nueva no sale oculta en su campo, con los pasos 3 y 4
    TX_SE_PUEDE_ESCRIBIR_O_BORRAR_EN_EL,   // se puede escribir o borrar en el campo de la nueva
    TX_YA_HAY_UNA_CONTRASENA_NUEVA_2,   // Ya hay una contraseña nueva pendiente
    TX_CON_UNA_NUEVA_PENDIENTE_GENERAR,   // con una nueva pendiente, «Generar nueva» no pregunta antes
    TX_CANCELAR_HA_CAMBIADO_LA_NUEVA,   // «Cancelar» ha cambiado la nueva
    TX_ESCRIBIR_NUEVA_TECLAS_DEBIAN_SER,   // «Escribir nueva»: %u teclas (debían ser %u: nueva, Tab y nueva), %u...
    TX_SOLO_UNA_VEZ_TECLAS_DEBIAN_SER,   // «Solo una vez»: %u teclas (debían ser %u)
    TX_LA_WEB_YA_HA_ACEPTADO,   // ¿La web ya ha aceptado
    TX_CONFIRMAR_CAMBIO_NO_PREGUNTA,   // «Confirmar cambio» no pregunta antes
    TX_TRAS_CONFIRMAR_LA_CONTRASENA_YA,   // tras confirmar, la contraseña ya no está
    TX_TRAS_CONFIRMAR_LA_CONTRASENA_NO,   // tras confirmar, la contraseña no es la nueva (o la nueva sigue pend...
    TX_TRAS_CONFIRMAR_LA_ANTIGUA_NO,   // tras confirmar, la antigua no está la primera en «Contraseñas antig...
    TX_TRAS_CONFIRMAR_LA_NUEVA_SIGUE_EN,   // tras confirmar, la nueva sigue en la pantalla como pendiente
    TX_OTRO_TIPO_NO_ABRE_EL_PANEL_DEL,   // «Otro tipo» no abre el panel del generador (o su «Fácil de recordar...
    TX_USAR_ESTA_NO_CIERRA_EL_PANEL,   // «Usar esta» no cierra el panel
    TX_USAR_ESTA_EN_OTRO_TIPO_NO_LA,   // «Usar esta» (en «Otro tipo») no la deja como nueva pendiente
    TX_DESCARTAR_LA_CONTRASENA_NUEVA,   // ¿Descartar la contraseña nueva?
    TX_DESCARTAR_LA_NUEVA_NO_PREGUNTA,   // «Descartar la nueva» no pregunta antes
    TX_TRAS_DESCARTAR_LA_CONTRASENA_YA,   // tras descartar, la contraseña ya no está
    TX_DESCARTAR_LA_NUEVA_HA_TOCADO,   // «Descartar la nueva» ha tocado algo más que la nueva
    TX_ESCRIBE_LA_ANTIGUA_NUEVA_FACIL,   // escribe la antigua; nueva fácil de recordar, pendiente y cifrada; n...
    TX_NO_SE_GUARDO_EL_CAMBIO,   // no se guardó el cambio %d: %s
    TX_LA_CONTRASENA_DE_GOOGLE_COM_YA,   // la contraseña de google.com ya no está
    TX_TRAS_6_CAMBIOS_NO_QUEDAN_LAS_5,   // tras 6 cambios no quedan las 5 últimas antiguas, de la más reciente...
    TX_SIN_FECHA_2,   // Sin fecha
    TX_BORRAR_LAS_5_CONTRASENAS,   // ¿Borrar las 5 contraseñas antiguas
    TX_EL_EDITOR_NO_ENSENA_CONTRASENAS,   // el editor no enseña «Contraseñas antiguas · 5»
    TX_LAS_ANTIGUAS_NO_SALEN_OCULTAS,   // las antiguas no salen ocultas (solo puntos) en sus campos
    TX_LAS_ANTIGUAS_NO_LLEVAN_SU_NUMERO,   // las antiguas no llevan su número y su fecha («1. Usada hasta el…» o...
    TX_SE_PUEDE_ESCRIBIR_EN_EL_CAMPO_DE,   // se puede escribir en el campo de una antigua
    TX_EL_OJO_NO_ENSENA_Y_VUELVE_A,   // el ojo no enseña (y vuelve a ocultar) una antigua
    TX_BORRAR_LAS_CONTRASENAS_ANTIGUAS_3,   // «Borrar las contraseñas antiguas» no pregunta antes
    TX_TRAS_BORRARLAS_Y_VOLVER_A_ABRIR,   // tras borrarlas (y volver a abrir la bóveda) siguen ahí, o la contra...
    TX_LA_PANTALLA_NO_SE_QUEDA_VACIA_O,   // la pantalla no se queda vacía, o las antiguas siguen en sus campos ...
    TX_TRAS_6_CAMBIOS_LAS_5_ULTIMAS_LA,   // tras 6 cambios, las 5 últimas (la más reciente primero), ocultas, d...
    TX_NO_SE_PUDO_VOLVER_A_ABRIR,   // no se pudo volver a abrir
    TX_AL_VOLVER_A_ABRIRLA_ALGO_HA,   // al volver a abrirla, algo ha cambiado
    TX_CERRADA_Y_ABIERTA_OTRA_VEZ_NOTAS,   // cerrada y abierta otra vez: %u notas y %u contraseñas, iguales
    TX_A_MEDIAS,   // a medias
    TX_AL_ABRIR_NO_SE_TERMINO_EL,   // al abrir no se terminó el guardado que quedó a medias
    TX_AL_ABRIR_SE_TERMINO_EL_GUARDADO,   // al abrir se terminó el guardado («Corte de luz» está) y avisa del c...
    TX_NO_SE_PUDO_PREPARAR_EL_TMP_A,   // no se pudo preparar el .tmp a medias
    TX_NO_QUEDO_LA_VERSION_ANTERIOR,   // no quedó la versión anterior entera (o el .tmp roto sigue ahí)
    TX_QUEDA_LA_VERSION_ANTERIOR_ENTERA,   // queda la versión anterior, entera; el .tmp roto se descarta
    TX_SE_HABRIA_BLOQUEADO_SIN_GUARDAR,   // se habría bloqueado sin guardar lo escrito
    TX_DESPUES_DE_GUARDAR_AUN_NO_DEJABA,   // después de guardar aún no dejaba bloquear
    TX_LO_ESCRITO_NO_ESTA_TRAS_VOLVER_A,   // lo escrito no está tras volver a abrir
    TX_LO_ESCRITO_SE_GUARDO_ANTES_DE,   // lo escrito se guardó antes de bloquear (comprobado tras volver a ab...
    TX_NO_HABIA_ARCHIVO_Y_COPIAS_QUE,   // no había archivo y copias que dañar
    TX_NO_SE_PUEDE_LEER_LA_BASE_DE_2,   // No se puede leer la base de datos
    TX_CON_EL_ARCHIVO_Y_SUS_COPIAS,   // con el archivo y sus copias dañados, se abrió como si nada
    TX_NO_SALE_EL_AVISO_ROJO_NO_SE,   // no sale el aviso rojo «No se puede leer la base de datos…»
    TX_CON_LA_BASE_DE_DATOS_DANADA_AUN,   // con la base de datos dañada aún se podía crear o guardar
    TX_SE_ESCRIBIO_ENCIMA_DE_LOS,   // ¡se escribió encima de los archivos dañados!
    TX_AVISO_ROJO_NUEVA_NOTA,   // aviso rojo, «Nueva nota» desactivado y los %d archivos dañados, sin...
    TX_NO_SE_PUDO_EMPEZAR_A_GUARDAR,   // no se pudo empezar a guardar: %s
    TX_NO_SE_PUDO_GUARDAR_EN_LA_MICROSD_9,   // no se pudo guardar en la microSD
    TX_LA_MEMORIA_ESTA_DANADA_MARCAS_DE,   // ¡la memoria está dañada (marcas de control rotas)!
    TX_LVGL_HA_USADO_LA_RAM_INTERNA,   // LVGL ha usado la RAM interna (%u bloques ahora, máximo %u bytes): d...
    TX_LA_MEMORIA_LIBRE_VA_BAJANDO_B_DE,   // la memoria libre va bajando: %ld B de RAM interna y %ld de PSRAM en...
    TX_INTERNA,   // interna
    TX_RONDAS_DE_120_NOTAS_Y_120,   // %d rondas de 120 notas y 120 contraseñas. Libre: RAM interna %u → %...
    TX_CARPETA_DE_PRUEBA_BORRADA_TUS,   // carpeta de prueba borrada (tus datos no se llegaron a apartar)
    TX_TUS_NOTAS_Y_CONTRASENAS_EN_LA,   // ¡tus notas y contraseñas en la RAM no son iguales que al empezar!
    TX_TU_BASE_DE_DATOS_DE_LA_TARJETA_O,   // ¡tu base de datos de la tarjeta (o sus copias) ha cambiado!
    TX_TUS_NOTAS_Y_CONTRASENAS_IGUALES,   // tus notas y contraseñas, iguales que antes (también tus archivos de...
    TX_LA_BOVEDA_NO_ESTA_ABIERTA_3,   // La bóveda no está abierta.
    TX_ABRIENDO_LA_BOVEDA_UN_MOMENTO,   // Abriendo la bóveda… Un momento.
    TX_BD_NUEVA_AVISO,   // Estos datos son de una versión más nueva de Bóveda: esta no sabe le...
    TX_NO_SE_PUEDE_LEER_LA_BASE_DE_3,   // No se puede leer la base de datos: no se guarda nada encima (mira N...
    TX_GUARDANDO_UN_MOMENTO,   // Guardando… Un momento.
    TX_IDIOMA_LANGUAGE,   // Idioma · Language
    TX_ELIGE_EL_IDIOMA_CHOOSE,   // Elige el idioma · Choose your language
    TX_SE_PUEDE_CAMBIAR_DESPUES_IDIOMA,   // Se puede cambiar después en Configuración → Idioma. You can change ...
    TX_TECLADO_DEL_ORDENADOR,   // Teclado del ordenador
    TX_QUE_TECLADO_TIENE_TU_ORDENADOR,   // ¿Qué teclado tiene tu ordenador?
    TX_TECLADO_ESPANOL_ESPANA,   // Español (España)
    TX_TECLADO_INGLES_EE_UU,   // Inglés (EE. UU.)
    TX_EL_T_DECK_PUEDE_ESCRIBIR_POR_USB,   // El T-Deck puede escribir tus usuarios y contraseñas por el cable US...
    TX_EL_IDIOMA_DE_LAS_PANTALLAS,   // El idioma de las pantallas, los mensajes, los informes de Diagnósti...
    TX_EL_TECLADO_DEL_ORDENADOR_APARTE,   // El teclado del ordenador (para escribir por USB) se elige aparte, e...
    TX_NO_SE_PUDO_GUARDAR_EL_IDIOMA,   // No se pudo guardar el idioma: se usa hasta que se apague el T-Deck....
    TX_PANT_IDIOMA_INICIAL,   // Idioma (primer arranque)
    TX_PANT_TECLADO_INICIAL,   // Teclado del ordenador (primer arranque)
    TX_IDIOMA_DOS_IDIOMAS,   // Idioma: español e inglés
    TX_COMPRUEBA_QUE_CADA_TEXTO_ESTA_EN,   // Comprueba que cada texto de la Bóveda está en español y en inglés, ...
    TX_TODOS_LOS_TEXTOS_EN_LOS_DOS,   // Todos los textos, en los dos idiomas
    TX_LOS_MISMOS_HUECOS_D_S_EN_LOS,   // Los mismos huecos (números, nombres) en los dos
    TX_LOS_MISMOS_CODIGOS_DE_ERROR,   // Los mismos códigos de error en los dos
    TX_FECHAS_Y_NUMEROS_EN_CADA,   // Fechas y números, en cada idioma
    TX_ERRORES_TECNICOS_EN_LOS_DOS,   // Errores técnicos, con su código en los dos
    TX_EL_TEXTO_N_FALTA_EN_UN_IDIOMA,   // al texto %u le falta un idioma
    TX_TEXTOS_EN_ESPANOL_Y_EN_INGLES,   // %u textos, en español y en inglés
    TX_EL_TEXTO_N_NO_TIENE_LOS_MISMOS,   // el texto %u no tiene los mismos huecos: «%s» y «%s»
    TX_LOS_MISMOS_HUECOS_EN_LOS_DOS,   // en cada texto, los mismos huecos y en el mismo orden en los dos idi...
    TX_EL_CODIGO_DEL_TEXTO_N_NO_ES_EL,   // el código de error del texto %u no es el mismo en los dos idiomas
    TX_EL_CODIGO_ESTA_EN_DOS_TEXTOS,   // el código %s está en dos textos
    TX_CODIGOS_DE_ERROR_CADA_UNO_EN_UN,   // %u códigos de error: cada uno en un solo texto e igual en los dos i...
    TX_LAS_FECHAS_O_LOS_NUMEROS_NO,   // las fechas o los números no salen según el idioma
    TX_FECHAS_Y_NUMEROS_SEGUN_EL_IDIOMA,   // «5 de diciembre de 2026» y «December 5, 2026»; 13,5 y 20 000 · 13.5...
    TX_UN_ERROR_TECNICO_NO_LLEVA_EL_MISMO,   // un error técnico no lleva el mismo código en los dos idiomas
    TX_UN_ERROR_TECNICO_LLEVA_EL_MISMO,   // un error de la microSD sale con %s en español y en inglés, con su t...
    TX_PRUEBAS_DEL_IDIOMA,   // Pruebas del idioma
    TX_ESCRIBIR_POR_USB,   // Escribir por USB
    TX_LA_ESCRIBISTE_POR_USB_Y_NO_ESTA,   // Escribiste esta contraseña por USB y no está guardada. ¿Guardarla c...
    TX_SEGUIR_EN_EL_GENERADOR,   // Seguir aquí
    TX_GENERADOR_ESCRIBIR_POR_USB_Y,   // Generador: escribir por USB y preguntar al salir
    TX_ESCRIBIR_POR_USB_TECLAS_EN_VEZ_DE,   // «Escribir por USB» mandó %u y %u teclas en vez de %u (o pulsó Intro...
    TX_AL_SALIR_NO_PREGUNTA_SI_GUARDARLA,   // tras escribirla por USB, al salir no pregunta si guardarla
    TX_SEGUIR_AQUI_NO_CIERRA_LA_PREGUNTA,   // «Seguir aquí» no cierra la pregunta o se olvida de que se escribió
    TX_GUARDAR_EN_LA_PREGUNTA_NO_ABRE_LA,   // «Guardar» en la pregunta no abre la contraseña nueva con la generada
    TX_TRAS_GUARDARLA_SIGUE_PREGUNTANDO,   // tras guardarla, al salir sigue preguntando
    TX_ESCRIBE_LA_MISMA_DOS_VECES_SIN,   // escribe la misma contraseña dos veces (%u teclas cada vez, sin Intr...
    TX_TR_P_LETRAS,   // Teclado y ratón: letras y signos (español e inglés)
    TX_TR_P_ESPECIALES,   // Teclado y ratón: Intro, Retroceso, Tab, Esc, Supr, flechas y F1–F12
    TX_TR_P_MODIFICADORES,   // Teclado y ratón: Ctrl, Alt, Mayús y Windows, para la siguiente tecla
    TX_TR_P_MOVER,   // Teclado y ratón: mover el ratón con aceleración
    TX_TR_P_CLIC,   // Teclado y ratón: clic, arrastrar, clic derecho y Ctrl+clic
    TX_TR_P_DESPLAZAR,   // Teclado y ratón: «Desplazar» mueve la página
    TX_TR_P_SOLTAR,   // Teclado y ratón: soltar todo, sin ordenador y si deja de responder
    TX_TR_SIN_MEMORIA_PRUEBA,   // no hay memoria para el ordenador de mentira
    TX_TR_TECLAS_N_DEBIAN_SER,   // %s: %u teclas pulsadas, debían ser %u
    TX_TR_TECLA_ES_DEBIA_SER,   // %s: la tecla %u es %02X:%02X y debía ser %02X:%02X
    TX_TR_QUEDO_ALGO_PULSADO,   // %s: quedó algo pulsado en el ordenador
    TX_TR_NO_SALE_Y_ENVIO,   // U+%04X no existe en esta distribución y aun así se envió algo
    TX_TR_NO_SE_ENVIO,   // %s: no se envió
    TX_TR_LETRAS_BIEN,   // 13 caracteres con las dos distribuciones: las mismas teclas que «Es...
    TX_TR_CODIGO_MAL,   // tecla especial %d: código %02X, debía ser %02X
    TX_TR_ESPECIALES_BIEN,   // %u teclas especiales con su código, también Intro; nada queda pulsado
    TX_TR_CTRL_NO_SE_PUSO,   // tocar Ctrl no lo pone
    TX_TR_CTRL_NO_SE_QUITO,   // tocar Ctrl dos veces no lo quita (o envía algo)
    TX_TR_CTRL_NO_SE_GASTO,   // Ctrl sigue puesto después de una tecla
    TX_TR_WIN_ENVIO_ANTES,   // tocar Windows una vez ya envía algo
    TX_TR_WIN_SOLA_MAL,   // Windows dos veces no envía la tecla de Windows sola (o no la suelta)
    TX_TR_MODIFICADORES_BIEN,   // Ctrl+C, Ctrl+Alt+Supr, Mayús+á = Á; valen para una tecla, otro toqu...
    TX_TR_PIXELES_MAL,   // con %d pulsos (velocidad %d) no se mueve bien
    TX_TR_SIN_ACELERACION,   // sin aceleración con %d pulsos (velocidad %d)
    TX_TR_VELOCIDAD_MAL,   // la velocidad %d no es más rápida que la anterior
    TX_TR_INFORME_RATON_RARO,   // al mover llegó un informe que no es solo de mover
    TX_TR_SUMA_MAL,   // se movió %d, %d y debía ser %d, -%d (en %u informes)
    TX_TR_MOVER_BIEN,   // con aceleración: 1 pulso = %d px, 5 pulsos = %d px (normal); partid...
    TX_TR_CLIC_MAL,   // al pulsar la bola no llega el botón izquierdo
    TX_TR_ARRASTRAR_MAL,   // al girar la bola pulsada no arrastra
    TX_TR_CLIC_NO_SE_SOLTO,   // al soltar la bola no se suelta el botón
    TX_TR_CLIC_DERECHO_MAL,   // con «Clic derecho» no llega el botón derecho
    TX_TR_CLIC_DERECHO_SIGUE,   // «Clic derecho» sigue puesto después de un clic
    TX_TR_CTRL_CLIC_MAL,   // Ctrl+clic no pulsa Ctrl durante el clic o no lo suelta
    TX_TR_CLIC_BIEN,   // clic izquierdo, arrastrar con la bola pulsada, «Clic derecho» para ...
    TX_TR_DESPLAZAR_MOVIO,   // con «Desplazar» se movió la flecha
    TX_TR_DESPLAZAR_MAL,   // con «Desplazar», rueda %d y a los lados %d (debían ser 1 y 1)
    TX_TR_DESPLAZAR_NO_SE_QUITO,   // sin «Desplazar» la bola sigue moviendo la página
    TX_TR_DESPLAZAR_BIEN,   // la bola mueve la página arriba, abajo y a los lados (un paso cada %...
    TX_TR_NADA_PULSADO_ANTES,   // antes de soltar todo no había nada pulsado
    TX_TR_NO_SOLTO_TODO,   // «soltar todo» deja algo pulsado
    TX_TR_SIN_ORDENADOR_ENVIO,   // sin ordenador se envió algo (o no lo dice)
    TX_TR_FALLO_NO_DICHO,   // cuando el ordenador deja de responder no lo dice
    TX_TR_SOLTAR_BIEN,   // todo se suelta (teclas, botones, Ctrl, «Clic derecho»); sin ordenad...
    TX_TECLADO_Y_RATON,   // Teclado y ratón
    TX_PRUEBAS_DE_TECLADO_Y_RATON,   // Pruebas de teclado y ratón
    TX_EL_T_DECK_COMO_TECLADO_Y_RATON,   // El T-Deck como teclado y ratón del ordenador (cable USB)
    TX_TECLADO_Y_RATON_LOGICA,   // Teclado y ratón: la lógica
    TX_TECLADO_Y_RATON_EN_EL_T_DECK,   // Teclado y ratón: la pantalla y el aparato
    TX_PRIMERO_LA_LOGICA_TR,   // Primero la lógica (teclas, Ctrl, Alt, Mayús, Windows, ratón, clic, ...
    TX_TR_CONECTADO_VA_AL_ORDENADOR,   // Conectado: lo que escribes y la bola van al ordenador.
    TX_TR_CONECTA_EL_CABLE,   // Conecta el cable USB a un ordenador tuyo.
    TX_TR_NO_EXISTE_EN_EL_TECLADO,   // «%s» no existe en el teclado %s del ordenador: no se ha enviado.
    TX_TR_DIST_INGLES,   // inglés (EE. UU.)
    TX_TR_DIST_ESPANOL,   // español
    TX_TR_EL_ORDENADOR_NO_RESPONDE,   // El ordenador no recoge las teclas: se ha soltado todo. (E-USB-03)
    TX_TR_SIN_MEMORIA,   // No hay memoria para el modo teclado y ratón. (E-USB-04)
    TX_TR_SALIR,   // Salir
    TX_TR_CTRL,   // Ctrl
    TX_TR_ALT,   // Alt
    TX_TR_MAYUS,   // Mayús
    TX_TR_CLIC_DERECHO,   // Clic dcho.
    TX_TR_DESPLAZAR,   // Desplazar
    TX_TR_ESC,   // Esc
    TX_TR_TAB,   // Tab
    TX_TR_SUPR,   // Supr
    TX_TR_MAS_TECLAS,   // Más teclas: Windows, Inicio, Fin, F1–F12 {LV_SYMBOL_RIGHT}
    TX_TR_WIN,   // Windows
    TX_TR_INICIO,   // Inicio
    TX_TR_FIN,   // Fin
    TX_TR_REPAG,   // Re Pág
    TX_TR_AVPAG,   // Av Pág
    TX_TR_VOLVER_A_LAS_TECLAS,   // {LV_SYMBOL_LEFT} Volver a las teclas
    TX_TR_AYUDA,   // La bola mueve el ratón; pulsarla es un clic, y si la giras pulsada,...
    TX_TR_P_TECLAS_AL_ORDENADOR,   // Teclado y ratón: las teclas del T-Deck van al ordenador; Alt+C sale
    TX_TR_P_LA_BOLA,   // Teclado y ratón: la bola mueve, hace clic y arrastra
    TX_TR_P_BOTONES,   // Teclado y ratón: los botones de la pantalla
    TX_TR_P_SALIR,   // Teclado y ratón: salir, bloquear y quitar el cable lo sueltan todo
    TX_TR_P_MEMORIA,   // Teclado y ratón: lo que ve el ordenador y la memoria
    TX_TR_NO_SE_ENCENDIO_EL_MODO,   // no se encendió el modo teclado y ratón (o el envío libre)
    TX_TR_TECLA_FUE_A_LA_PANTALLA,   // una tecla fue a la pantalla del T-Deck en vez de al ordenador
    TX_TR_TECLAS_RECIBIDAS_MAL,   // el ordenador recibió %u teclas en vez de %u (o sin Intro y Retroces...
    TX_TR_RETROCESO_FUE_ATRAS,   // Retroceso hizo Atrás en el T-Deck
    TX_TR_DESLIZAR_FUE_ATRAS,   // deslizar el dedo sería Atrás (debe no salir)
    TX_TR_ALT_C_NO_SALE,   // Alt+C no sale (o fue al ordenador)
    TX_TR_TECLAS_BIEN,   // «hola», ñ, Intro y Retroceso llegan al ordenador; Retroceso y desli...
    TX_TR_BOLA_NO_MUEVE,   // girar la bola no mueve el ratón (o hacia el lado contrario)
    TX_TR_BOLA_NO_ARRASTRA,   // con la bola pulsada no arrastra
    TX_TR_BOLA_NO_SUELTA,   // al soltar la bola no se suelta el botón
    TX_TR_BOLA_FUE_AL_MENU,   // la bola pulsada pidió algo al T-Deck (menú o clic)
    TX_TR_BOLA_BIEN,   // la bola mueve el ratón, pulsada hace clic y arrastra, y nunca va al...
    TX_TR_CTRL_NO_SE_MARCA,   // el botón Ctrl no se marca al tocarlo
    TX_TR_CTRL_C_PANTALLA_MAL,   // Ctrl de la pantalla + c no da Ctrl+C (o Ctrl sigue marcado)
    TX_TR_CLIC_DERECHO_PANTALLA_MAL,   // «Clic dcho.» de la pantalla no hace un clic derecho (o sigue marcado)
    TX_TR_DESPLAZAR_PANTALLA_MAL,   // «Desplazar» de la pantalla no mueve la página
    TX_TR_ENE_PANTALLA_MAL,   // la ñ de la pantalla no envía lo que debe con este teclado
    TX_TR_PAGINA_2_MAL,   // «Más teclas» no enseña la segunda página
    TX_TR_F5_MAL,   // F5 de la segunda página no envía F5
    TX_TR_BOTONES_BIEN,   // Ctrl+C, «Clic dcho.», «Desplazar», la ñ y F5 de la segunda página f...
    TX_TR_NO_SOLTO_AL_SALIR,   // caso %d (1 salir, 2 bloquear, 3 quitar el cable): quedó algo pulsad...
    TX_TR_LIBRE_FUERA_MAL,   // sin la pantalla abierta, el envío libre aún manda teclas o el ratón
    TX_TR_SALIR_BIEN,   // salir, bloquear y quitar el cable lo sueltan todo; fuera de la pant...
    TX_TR_SIN_RATON,   // el ratón no se apuntó al encender el USB (sin PSRAM)
    TX_TR_RAM_INTERNA_CRECE,   // abrir y cerrar el modo 3 veces gasta %ld B de RAM interna
    TX_TR_MEMORIA_BIEN,   // el ordenador ve 1 teclado y 1 ratón; abrir y cerrar no gasta RAM in...
    TX_SB_LOGIN_CERRADA,   // La bóveda está cerrada. Sin contraseña puedes seguir en Utilidades:...
    TX_SB_VOLVER_A_UTILIDADES,   // Volver a Utilidades
    TX_SB_BLOQUEAR_DEL_TODO_BOTON,   // Bloquear del todo
    TX_SB_BLOQUEADA_DEL_TODO,   // Bloqueada del todo: Utilidades ya no se abre sin la contraseña.
    TX_SB_CERRADA_LO_GUARDADO,   // La bóveda está cerrada. Para ver lo guardado, escribe la contraseña...
    TX_SB_CALC_SOLO_MEMORIA,   // Bóveda cerrada: estas cuentas no se guardan y se borran al salir de...
    TX_SB_GEN_OCULTA,   // La contraseña de antes está oculta. Para verla, escribirla por USB ...
    TX_SB_GEN_OCULTA_ESCRITA,   // La contraseña de antes la escribiste por USB y no está guardada. ¿G...
    TX_SB_GEN_RECUPERADA,   // Aquí está la contraseña de antes (oculta: toca el ojo para verla).
    TX_SB_GEN_VER_LA_DE_ANTES,   // Ver la de antes (pide la contraseña)
    TX_SB_OPCION_SI,   // Utilidades sin bloqueo: sí
    TX_SB_OPCION_NO,   // Utilidades sin bloqueo: no
    TX_SB_OPCION_EXPLICACION,   // Si se cierra estando en Utilidades, sigues allí sin contraseña (cal...
    TX_SB_ENCENDIDA_AVISO,   // Encendida. Ojo: quien coja el T-Deck en Utilidades podrá usar «Tecl...
    TX_SB_APAGADA,   // Apagada: al cerrarse, la bóveda se bloquea entera, como siempre.
    TX_SB_PRUEBAS_TITULO,   // Utilidades sin bloqueo
    TX_SB_PRUEBAS_EXPLICACION,   // Primero las reglas (qué se abre sin contraseña, cuándo se cierra po...
    TX_SB_SECCION_REGLAS,   // Utilidades sin bloqueo: reglas
    TX_SB_SECCION_EQUIPO,   // Utilidades sin bloqueo: en el T-Deck
    TX_SB_P_LIBRES,   // Sin contraseña, solo las utilidades que no usan lo guardado
    TX_SB_P_CUANDO,   // Solo el bloqueo automático en Utilidades, con la opción, cierra por...
    TX_SB_P_DESTINOS,   // A dónde se va al cerrarse y a dónde se vuelve tras la contraseña
    TX_SB_P_OPCION,   // La opción se guarda cifrada en la bóveda (y sin ella, apagada)
    TX_SB_P_CALC_MEMORIA,   // Historial de la calculadora en memoria: el mismo límite
    TX_SB_P_DEBERIA_LIBRE,   // la pantalla %d debería abrirse sin contraseña
    TX_SB_P_NO_DEBERIA_LIBRE,   // la pantalla %d se abriría sin contraseña y no debe
    TX_SB_P_CUANTAS_LIBRES,   // se abren %d pantallas sin contraseña (tienen que ser 11)
    TX_SB_P_LIBRES_BIEN,   // %d pantallas de Utilidades sin contraseña; Notas, Contraseñas, Conf...
    TX_SB_P_NO_CIERRA_DETRAS,   // el bloqueo automático en Utilidades con la opción encendida no cier...
    TX_SB_P_A_MANO_DETRAS,   // bloquear a mano cerraría por detrás (tiene que bloquearlo todo)
    TX_SB_P_APAGADA_DETRAS,   // con la opción apagada cerraría por detrás
    TX_SB_P_FUERA_DETRAS,   // fuera de Utilidades (pantalla %d) cerraría por detrás
    TX_SB_P_CUANDO_BIEN,   // solo el automático, con la opción y en Utilidades; a mano o fuera d...
    TX_SB_P_DESTINO_MAL,   // cerrándose en la pantalla %d va a la %d
    TX_SB_P_VOLVER_MAL,   // tras la contraseña pedida en la pantalla %d vuelve a la %d
    TX_SB_P_DESTINOS_BIEN,   // la nota de un día vuelve al calendario, un lugar al GPS, las claves...
    TX_SB_P_SIN_MEMORIA,   // no hay memoria para la prueba
    TX_SB_P_OPCION_NO_VUELVE,   // guardada como %d, al leerla no sale igual
    TX_SB_P_OPCION_JSON_MAL,   // el JSON lleva «ul» cuando está apagada o no lo lleva cuando está en...
    TX_SB_P_OPCION_VIEJA_MAL,   // una bóveda de antes (sin la opción) no sale apagada
    TX_SB_P_OPCION_VACIAR_MAL,   // al vaciar la base de datos, la opción no vuelve a apagada
    TX_SB_P_OPCION_BIEN,   // encendida y apagada se leen igual; las bóvedas de antes la tienen a...
    TX_SB_P_CALC_LIMITE_MAL,   // tras 105 cuentas hay %u (o no salen las más viejas)
    TX_SB_P_CALC_VACIA_MAL,   // acepta una cuenta vacía
    TX_SB_P_CALC_BIEN,   // como mucho %u cuentas; las más viejas salen
    TX_SB_P_E_CALC,   // Calculadora con la bóveda cerrada: solo en memoria
    TX_SB_P_E_GEN_OCULTA,   // Generador: la de antes, oculta hasta escribir la contraseña
    TX_SB_P_E_GEN_USB,   // Generador con la bóveda cerrada: generar y escribir por USB
    TX_SB_P_E_LOGIN,   // Pantalla de la contraseña: «Volver a Utilidades» y «Bloquear del todo»
    TX_SB_P_E_TR,   // Teclado y ratón: al cerrarse suelta todo y sigue
    TX_SB_P_VE_LA_BOVEDA,   // simulando la bóveda cerrada, las Utilidades aún ven lo guardado
    TX_SB_P_CALC_NO_A_MEMORIA,   // la cuenta no fue al historial de memoria (hay %u) o quiso guardarse
    TX_SB_P_CALC_NO_SE_BORRA,   // al salir de la calculadora, el historial de memoria no se borra
    TX_SB_P_CALC_A_LA_BOVEDA,   // la cuenta hecha con la bóveda cerrada llegó al historial guardado
    TX_SB_P_CALC_BIEN_EQUIPO,   // la cuenta va al historial de memoria, nunca a la bóveda, y se borra...
    TX_SB_P_GEN_NO_OCULTA,   // con la bóveda cerrada, la contraseña de antes no queda oculta (o fa...
    TX_SB_P_GEN_NO_VUELVE,   // al abrir la bóveda, la contraseña de antes no vuelve igual a su campo
    TX_SB_P_GEN_OCULTA_BIEN,   // oculta mientras está cerrada; al abrirla vuelve la misma (y si se e...
    TX_SB_P_GEN_USB_MAL,   // llegaron %u teclas en vez de %u (o un Intro o un Tab)
    TX_SB_P_GEN_USB_BIEN,   // genera y la escribe entera, sin Intro; al salir pregunta si guardarla
    TX_SB_P_LOGIN_SIN_CERRAR,   // sin estar cerrada por detrás salen «Volver a Utilidades» o «Bloquea...
    TX_SB_P_LOGIN_CERRADA_MAL,   // cerrada por detrás no salen «Volver a Utilidades» y «Bloquear del t...
    TX_SB_P_LOGIN_BIEN,   // los dos botones solo salen con la bóveda cerrada por detrás
    TX_SB_P_TR_NO_SUELTA,   // al cerrarse se queda algo pulsado en el ordenador
    TX_SB_P_TR_NO_SIGUE,   // después de cerrarse ya no envía las teclas al ordenador
    TX_SB_P_TR_BIEN,   // suelta Ctrl y el botón, y las teclas siguen yendo al ordenador
    TX_RAPIDA_TITULO,   // Grabación rápida
    TX_RAPIDA_GUARDADA,   // Guardada y cifrada (%s). Puedes oírla aquí ahora; al entrar con tu ...
    TX_RAPIDA_GUARDADA_AL_ENTRAR,   // Guardada y cifrada. Al entrar con tu contraseña, estará en la lista...
    TX_RAPIDA_LIMITE_PARADA,   // Se llegó al límite sin contraseña (10 grabaciones o 2 horas en tota...
    TX_RAPIDA_CLAVE_NO_COINCIDE,   // No se puede grabar sin contraseña: la clave de las grabaciones de l...
    TX_RAPIDA_ENTRA_PARA_GRABAR_MAS,   // Entra con tu contraseña para grabar más.
    TX_RAPIDA_INFO,   // Sin contraseña: hasta 10 grabaciones o 2 horas en total. Queda: %s....
    TX_RAPIDA_INFO_GRABANDO,   // Cifrado mientras graba. A los 30 s se apaga la luz de la pantalla: ...
    TX_RAPIDA_INFO_SUELTA,   // Sigue la grabación de la Grabadora (la bóveda está bloqueada). Al p...
    TX_RAPIDA_PARA_PRIMERO,   // Para primero la grabación.
    TX_RAPIDA_DESCARTAR,   // Descartar
    TX_RAPIDA_DESCARTAR_PREGUNTA,   // ¿Descartar la grabación que acabas de hacer? Se borra de forma segu...
    TX_RAPIDA_DESCARTADA,   // Descartada: borrada de forma segura.
    TX_RAPIDA_NO_SE_PUDO_DESCARTAR,   // No se pudo borrar de la microSD (¿se ha quitado?). Sigue cifrada en...
    TX_RAPIDA_YA_NO_SE_PUEDE_OIR,   // Ya no se puede oír aquí: entra con tu contraseña para oírla en la G...
    TX_RAPIDA_NOMBRE_SIN_HORA,   // Grabación rápida
    TX_TR_AVISO_DESDE_LOGIN,   // ¡Ojo! Lo que escribas va al ORDENADOR, no a la Bóveda: nunca escrib...
    TX_NO_VA_CON_LA_CLAVE_PUBLICA,   // no graba con la clave pública de la bóveda (modo 2)
    TX_AL_BLOQUEAR_SE_PARA_LA_GRABACION,   // al bloquear se para la grabación (tenía que seguir)
    TX_CON_LA_BOVEDA_CERRADA_NO_SIGUE,   // con la bóveda cerrada no sigue escribiendo en la microSD
    TX_ESCUCHAR_MAS_DE_2_MIN_LEYENDO,   // Escuchar una de más de 2 min leyendo la microSD (pantalla redibuján...
    TX_NO_EMPIEZA_LEYENDO_LA_MICROSD,   // no empieza a sonar leyendo la microSD: %s
    TX_TARDA_MAS_DE_3_S_EN_EMPEZAR,   // tarda más de 3 s en empezar a sonar
    TX_LARGA_DE_LA_MICROSD_BIEN,   // 2 min 5 s leyendo la microSD por trozos grandes: empieza en %lu ms ...
    TX_GRABACION_RAPIDA_PRUEBA,   // Grabación rápida: sin índice, oírla solo con su clave, «Descartar» ...
    TX_RAPIDA_P_NO_QUEDA_PARA_OIR,   // al parar no queda para oírla justo después
    TX_RAPIDA_P_VA_AL_INDICE,   // la rápida aparece en el índice antes de entrar
    TX_RAPIDA_P_NOMBRE,   // el nombre y la fecha no se leen con la DEK
    TX_RAPIDA_P_NO_SE_OYE,   // no se oye entera justo después: %s
    TX_RAPIDA_P_SE_ABRE_SIN_CLAVE,   // después de olvidarla, se abre sin la DEK
    TX_RAPIDA_P_DESCARTAR_NO_BORRA,   // «Descartar» no la borra
    TX_RAPIDA_P_DESCARTAR_AVISO,   // «Descartar» dice: «%s»
    TX_RAPIDA_P_DESCARTAR_BORRA_OTRA,   // «Descartar» borra también la anterior
    TX_RAPIDA_P_NO_PASA,   // al entrar no pasa a la lista de la Grabadora
    TX_RAPIDA_P_NOMBRE_O_DURACION,   // en la lista, el nombre, la fecha o la duración no cuadran
    TX_RAPIDA_P_SE_QUEDA,   // se queda también en la carpeta de las rápidas
    TX_RAPIDA_P_BIEN,   // graba sin índice, se oye entera solo con su clave, después ya no; «...
    TX_LUZ_AL_GRABAR_PRUEBA,   // La luz al grabar: la primera tecla, toque o movimiento solo la enci...
    TX_LUZ_P_CON_LUZ,   // con la luz encendida se traga una tecla o un toque
    TX_LUZ_P_TECLA,   // con la luz apagada, una tecla no la enciende
    TX_LUZ_P_SEGUNDA,   // la tecla siguiente también se pierde
    TX_LUZ_P_TOQUE,   // el toque o el botón (%d) no se traga entero hasta soltarlo
    TX_LUZ_P_MOVER,   // mover la bola no enciende la luz
    TX_LUZ_P_BIEN,   // apagada, la primera tecla, toque, clic o movimiento solo la enciend...
    TX_TR_P_DESDE_LOGIN,   // Desde la pantalla de la contraseña: aviso, se cierra a los 5 min si...
    TX_TR_P_LOGIN_PUBLICA,   // se ve sin entrar cuando no se abrió desde la pantalla de la contras...
    TX_TR_P_LOGIN_AVISO,   // no sale el aviso de que lo tecleado va al ordenador
    TX_TR_P_LOGIN_CADUCA,   // la cuenta de los 5 minutos sin usar no cuadra
    TX_TR_P_LOGIN_USO,   // una tecla no cuenta como uso
    TX_TR_P_LOGIN_BIEN,   // se ve sin entrar solo si se abrió desde allí, con el aviso; se cier...
    TX_BAT_CON_CABLE,   // con cable
    TX_BAT_PCT,   // %d %%
    TX_BAT_ICONO_V,   // %s%s%s V
    TX_BAT_ICONO_PCT_V,   // %s%s%s %s V
    TX_BAT_CAL_TITULO,   // Calibración de la batería (descarga)
    TX_BAT_CAL_CABECERA,   // Factor: %u (×10000) · calibración de fábrica del ADC: %u Una línea ...
    TX_BAT_CAL_CANCELADA_LINEA,   // # Cancelada 
    TX_BAT_CAL_CABLE_LINEA,   // # Parada: se puso el cable 
    TX_BAT_CAL_DEMASIADO_LINEA,   // # Parada: más de 48 horas 
    TX_BAT_CAL_RESULTADO_LINEA,   // # Curva guardada (%u minutos). mV crudos del 100 %% al 0 %%:
    TX_BAT_CAL_NO_VALE_LINEA,   // # No vale para calibrar (%u minutos): muy corta, con muchos huecos ...
    TX_BAT_TITULO,   // Batería
    TX_BAT_SIN_MEMORIA,   // No hay memoria para medir la batería.
    TX_BAT_ESTADO_CABLE,   // Con cable: con el cable puesto no se puede medir la batería. Si car...
    TX_BAT_ESTADO_MIDIENDO,   // Midiendo la batería…
    TX_BAT_ESTADO_PCT_V,   // %d %% · %s V
    TX_BAT_CURVA_PROPIA,   // la de esta batería (descarga de %u h %u min)
    TX_BAT_CURVA_LITIO_TXT,   // la normal de una batería de litio
    TX_BAT_ADC_NINGUNA,   // ninguna (valores por defecto)
    TX_BAT_ADC_VREF,   // tensión de referencia
    TX_BAT_ADC_DOS_PUNTOS,   // dos puntos
    TX_BAT_ADC_CURVA,   // dos puntos y curva
    TX_BAT_AJUSTADO,   // ajustado con «Batería llena ahora»
    TX_BAT_SIN_AJUSTAR,   // sin ajustar
    TX_BAT_DETALLE,   // Lectura: %s V (sin corregir) · corrección ×%s (%s) Curva: %s Calibr...
    TX_BAT_MOSTRAR_TXT,   // Arriba a la derecha se ve:
    TX_BAT_VER_PCT_BOTON,   // Porcentaje
    TX_BAT_VER_V_BOTON,   // Voltaje
    TX_BAT_VER_AMBOS_BOTON,   // Los dos
    TX_BAT_LLENA_EXPLICA,   // Para afinar el voltaje: carga el T-Deck hasta que se apague la luz ...
    TX_BAT_LLENA_BOTON,   // Batería llena ahora
    TX_BAT_QUITAR_AJUSTE_BOTON,   // Quitar el ajuste
    TX_BAT_LLENA_HECHO,   // Ajustado: la corrección es ×%s. A partir de ahora marca 4,20 V con ...
    TX_BAT_LLENA_QUITA_CABLE,   // Quita el cable primero: con él no se puede medir la batería.
    TX_BAT_LLENA_ESPERA_TXT,   // Espera un poco más: hace falta medir 30 segundos sin cable y sin Wi...
    TX_BAT_LLENA_RARA_TXT,   // La lectura no es la de una batería llena (está muy lejos de 4,20 V)...
    TX_BAT_AJUSTE_QUITADO,   // Ajuste quitado: vuelve la corrección normal.
    TX_BAT_CAL_EXPLICA,   // Calibrar con una descarga (mejor de noche): carga el T-Deck del tod...
    TX_BAT_CAL_EMPEZAR_BOTON,   // Calibrar con una descarga
    TX_BAT_CAL_CANCELAR_BOTON,   // Cancelar la calibración (%lu min)
    TX_BAT_CAL_EMPEZADA,   // Calibrando. Déjalo así hasta que se apague solo. Se apunta en %s
    TX_BAT_CAL_CANCELADA,   // Calibración cancelada.
    TX_BAT_CAL_QUITA_CABLE,   // Quita el cable primero: la calibración mide cómo se descarga la bat...
    TX_BAT_QUITAR_CURVA_BOTON,   // Volver a la curva normal
    TX_BAT_CURVA_QUITADA,   // Vuelve la curva normal de una batería de litio.
    TX_BAT_E_GUARDAR,   // No se pudo guardar el ajuste de la batería (E-BAT-01)
    TX_BAT_E_CAL_ARCHIVO,   // No se pudo empezar: no se puede escribir en la microSD (E-BAT-02)
    TX_ATAJO_CON_TRANSFERIR,   // Con Transferir encendido no se puede grabar. Pulsa «Detener» en Tra...
    TX_DESPLAZAR_EN_LOS_BORDES,   // Desplazar en los bordes: %s
    TX_BAT_P_NOMBRE_MEDIDA,   // Batería: media, corrección y filtro
    TX_BAT_P_NOMBRE_CABLE,   // Batería: cable, carga y texto
    TX_BAT_P_NOMBRE_CURVA,   // Batería: curva de una descarga
    TX_BAT_P_MEDIA,   // la media sin las lecturas raras da %lu mV (debería ser 3900)
    TX_BAT_P_CORREGIR,   // 4000 mV corregidos dan %lu (deberían ser 4200)
    TX_BAT_P_LLENA,   // «Batería llena ahora» no calcula bien el ajuste (o acepta uno dispa...
    TX_BAT_P_PRIMERA,   // la primera medida no sale bien (%d %%, %u mV)
    TX_BAT_P_SUBE,   // sin cable, el porcentaje sube con una lectura rara (%d %% tras %d %%)
    TX_BAT_P_SALTO,   // una lectura rara hace saltar el porcentaje (%d %% → %d %%)
    TX_BAT_P_NO_BAJA,   // la batería baja y el porcentaje no (%d %% → %d %%)
    TX_BAT_P_MEDIDA_BIEN,   // media y filtro bien; %d %% → %d %% al bajar
    TX_BAT_P_CABLE,   // con el cable no sale el rayo con «con cable» (sale «%s»)
    TX_BAT_P_CABLE_BAILA,   // entre los dos umbrales deja de ver el cable
    TX_BAT_P_SIN_CABLE,   // al quitar el cable da un número antes de asentarse
    TX_BAT_P_VUELVE,   // al quitar el cable el número no vuelve
    TX_BAT_P_CARGA,   // con carga (Wi-Fi, grabar) el porcentaje cambia de golpe (%d %% → %d...
    TX_BAT_P_TEXTO,   // el texto del indicador no es el elegido («%s»)
    TX_BAT_P_CABLE_BIEN,   // cable, carga y textos bien (%d %%)
    TX_BAT_P_CURVA_NO,   // no saca la curva de una descarga buena
    TX_BAT_P_CURVA_SUBE,   // la curva sube en el punto %d
    TX_BAT_P_CURVA_EXTREMOS,   // la curva empieza en %u mV y acaba en %u mV (debería ser unos 4040 y...
    TX_BAT_P_CURVA_MITAD,   // a mitad de la descarga marca %d %% (debería ser unos 50 %%)
    TX_BAT_P_CURVA_CORTA,   // acepta una descarga demasiado corta
    TX_BAT_P_CURVA_PLANA,   // acepta una descarga que no baja
    TX_BAT_P_CURVA_HUECOS,   // acepta una descarga con la mitad de los minutos sin lectura
    TX_BAT_P_LINEAS,   // no lee bien las líneas «minuto;mV» del archivo
    TX_BAT_P_CURVA_BIEN,   // curva de %u minutos bien: siempre baja y a mitad marca la mitad
    TX_BAT_P_TAREA_OCUPADA,   // la tarea de fondo está ocupada: vuelve a probar
    TX_BAT_P_A_LA_VEZ_TRNG,   // la batería se leyó mientras el TRNG tenía el cerrojo
    TX_ATAJO_P_NOMBRE,   // Atajo: dos pulsaciones del micrófono graban y paran
    TX_ATAJO_P_UNA,   // una pulsación sola (o dos separadas) hace algo fuera de la Grabadora
    TX_ATAJO_P_USB,   // escribiendo por USB, las dos pulsaciones no cancelan la escritura (...
    TX_ATAJO_P_NO_GRABA,   // dos pulsaciones no empiezan a grabar (%s)
    TX_ATAJO_P_NO_PARA,   // otras dos pulsaciones no paran la grabación
    TX_ATAJO_P_BIEN,   // una no graba, dos graban y otras dos paran; escribiendo por USB, so...
    TX_BORDE_P_NOMBRE,   // Desplazar en los bordes con la flecha de la bola
    TX_BORDE_P_ARRIBA,   // arriba del todo, con la flecha en el borde de arriba, se desplaza
    TX_BORDE_P_ESPERA,   // empieza a desplazar antes de 0,4 s
    TX_BORDE_P_ACELERA,   // no empieza despacio y luego más rápido (%d px y luego %d px en medi...
    TX_BORDE_P_APARTAR,   // al apartar la flecha sigue desplazando
    TX_BORDE_P_FINAL,   // no llega al final o sigue al llegar
    TX_BORDE_P_APAGADO,   // apagado en Accesibilidad, se desplaza igual
    TX_BORDE_P_ARRIBA_ANCHA,   // con la flecha a 25 px del borde de arriba de la lista, no sube (la ...
    TX_BORDE_P_BARRA,   // con la flecha sobre la barra (a %d px de arriba) se desplaza la lis...
    TX_BORDE_P_DENTRO,   // con una lista dentro de otra no se mueve la de dentro (o se mueve t...
    TX_BORDE_P_BIEN,   // espera 0,4 s, empieza despacio (%d px) y acelera (%d px); para al a...
    TX_ANTES_TITULO,   // Copia de antes de cambiar de formato
    TX_ANTES_NO_HAY_COPIA,   // No hay copia de antes: esta versión no ha tenido que convertir tus ...
    TX_ANTES_HAY_COPIA,   // Esta versión convirtió tus datos a un formato nuevo y antes guardó ...
    TX_ANTES_VERSION_SIN_APUNTAR,   // la versión que usabas antes, de la V1 a la V7; si no lo sabes, la V...
    TX_ANTES_VOLVER_BOTON,   // Preparar para volver a la versión anterior
    TX_ANTES_VOLVER_SUB,   // Pone la copia en su sitio; luego instalas la otra versión desde Lau...
    TX_ANTES_BORRAR_BOTON,   // Borrar la copia de antes
    TX_ANTES_BORRAR_SUB,   // Con borrado seguro; ya no podrás volver a la versión anterior
    TX_ANTES_VOLVER_PREGUNTA,   // ¿Volver a como estaban tus datos antes de la conversión? Se pierde ...
    TX_ANTES_VOLVER_SI,   // {LV_SYMBOL_LOOP}  Sí, preparar
    TX_ANTES_VUELTA_LISTA,   // Listo: tus datos están como antes de la conversión. Ahora apaga el ...
    TX_ANTES_ACEPTAR_BLOQUEAR,   // {LV_SYMBOL_OK}  Aceptar (se bloquea)
    TX_ANTES_LISTA_BLOQUEO,   // Lista para volver a la versión anterior.
    TX_ANTES_BORRAR_PREGUNTA,   // ¿Borrar la copia de antes de cambiar de formato? Se sobrescribe y s...
    TX_ANTES_BORRADA,   // Copia de antes borrada.
    TX_ANTES_E_BORRAR,   // No se pudo borrar del todo la copia de antes: vuelve a intentarlo. ...
    TX_ANTES_E_VOLVER,   // E-BOV-15 copia de antes: no se pudo poner en su sitio
    TX_ANTES_AVISO_CAMBIO,   // Al cambiar la contraseña maestra o el código de recuperación se bor...
    TX_ANTES_GRABADORA_OCUPADA,   // Espera a que la Grabadora termine (grabar o escuchar).
    TX_ANTES_TRANSFERIR_ENCENDIDO,   // Detén Transferir antes.
    TX_ANTES_SEGUIR,   // {LV_SYMBOL_RIGHT}  Sí, seguir
    TX_ANTES_E_COPIAR_AVISO,   // No se pudo hacer la copia de antes de cambiar de formato: tus datos...
    TX_COPIA_YA_SE_ESTA_DESCARGANDO,   // La copia de seguridad ya se está descargando: espera a que termine.
    TX_COPIA_ENLACE_YA_NO_VALE,   // Ese enlace de descarga ya no vale: vuelve a pedir la copia de segur...
    TX_COPIA_E_LEER,   // E-WEB-33 copia de seguridad: no se pudo leer la carpeta de la bóveda
    TX_COPIA_DESCARGANDO,   // Descargando la copia de seguridad: %s de %s. Mientras tanto no se g...
    TX_COPIA_DEJAR_DESCARGAR,   // ¿Dejar descargar la copia de seguridad (%s)? Número: %04u Va cifrad...
    TX_COPIA_TIPO_COMPLETA,   // completa
    TX_COPIA_TIPO_SIN_GRABACIONES,   // sin grabaciones
    TX_COPIA_SI_DEJAR,   // Sí, dejar descargar
    TX_COPIA_ENVIADA,   // Copia de seguridad enviada entera.
    TX_COPIA_CORTADA,   // La descarga de la copia de seguridad se cortó: la del ordenador est...
    TX_COPIA_P_NOMBRE,   // Descargar copia de seguridad (de verdad, por la web)
    TX_COPIA_P_ENLACE_INVENTADO,   // Un enlace de descarga inventado se acepta: %s
    TX_COPIA_P_SIN_SESION,   // Se puede pedir la copia sin la sesión: %s
    TX_COPIA_P_SIN_ENLACE,   // Tras el «Sí» no llega el enlace de descarga: %s
    TX_COPIA_P_NO_LLEGA,   // La copia no se descarga: %s
    TX_COPIA_P_NO_ES_UN_TAR,   // Lo descargado no es un .tar entero (%u bytes)
    TX_COPIA_P_MANIFIESTO_MAL,   // El MANIFIESTO falta o no cuadra con lo que llegó en el .tar (%s)
    TX_COPIA_P_ENLACE_DOS_VECES,   // El enlace de descarga vale más de una vez (o la descarga sigue «en ...
    TX_COPIA_P_LLEVA_GRABACIONES,   // La copia «sin grabaciones» lleva grabaciones
    TX_COPIA_P_BIEN,   // Copia de seguridad bien: el T-Deck pregunta, el enlace vale una vez...
    TX_ANTES_P_NOMBRE,   // Copia antes de cambiar de formato (bóveda falsa de formato viejo)
    TX_ANTES_P_SIN_MEMORIA,   // No hay memoria para la prueba
    TX_ANTES_P_NO_VE_EL_FORMATO_VIEJO,   // No ve que la bóveda falsa es de un formato viejo
    TX_ANTES_P_NO_COPIA,   // No hace la copia (o su formato.txt no dice de qué versión es)
    TX_ANTES_P_COPIA_DISTINTA,   // La copia no es igual a los archivos de antes
    TX_ANTES_P_NO_RESTAURA,   // «Volver a la versión anterior» no lo deja todo como estaba
    TX_ANTES_P_NO_BORRA,   // La copia no se destruye o no se borra entera
    TX_ANTES_P_BIEN,   // Se copia igual, vuelve a como estaba y se borra (también con la des...
    TX_ANTES_AVISO_RECUPERAR,   // Si hay una copia de antes de cambiar de formato, se borra al guarda...
    TX_AP_ESPERANDO_DIRECCION,   // conectado, pidiendo dirección (señal %d dBm)
    TX_AP_NO_PIDE_DIRECCION,   // E-WEB-35 Wi-Fi: un aparato se ha conectado, pero al T-Deck no le ll...
    TX_AP_NO_LLEGA_LA_DIRECCION,   // E-WEB-36 Wi-Fi: un aparato se ha conectado y ha pedido dirección, p...
    TX_AP_P_NOMBRE,   // El T-Deck da dirección a quien se conecta (DHCP)
    TX_AP_P_NO_CONTESTA,   // el T-Deck no contesta a una petición de dirección falsa (%d)
    TX_AP_P_BIEN,   // contesta en %u ms, en difusión y también directa al aparato
    TX_WEB_P_DHCP_NOMBRE,   // Respuesta DHCP directa (cabeceras y sumas)
    TX_WEB_P_DHCP_MAL,   // la respuesta DHCP directa está mal hecha (paso %d)
    TX_WEB_P_DHCP_BIEN,   // va al aparato que la pidió, con sus sumas bien; lo que no es una re...
    TX_N
};

// El idioma de la pantalla, los mensajes, los informes y la web (src/idioma.cpp).
Idioma idioma_actual();
// El texto en el idioma actual. Nunca devuelve nullptr (un número fuera de la tabla da "").
const char *texto_de(IdTexto id);
// El texto en un idioma concreto (pruebas y web).
const char *texto_idioma(IdTexto id, Idioma idioma);

// En el código: TXT(NOMBRE) es el texto de @NOMBRE en el idioma actual (en las tablas, TX_NOMBRE y
// texto_de()). NO_T("…") marca lo que NO se traduce (datos de prueba, cabeceras HTTP, nombres de
// archivo…): pruebas/prueba_textos.py avisa de los textos sin marcar.
#ifdef COMPROBAR_TEXTOS
#include "textos_comprobar.h"   // comprobación de los huecos (%d, %s…): TXT(X) es el literal
#define TXT(id) TXTC_##id
#else
#define TXT(id) texto_de(TX_##id)
#endif
#define NO_T(x) x
