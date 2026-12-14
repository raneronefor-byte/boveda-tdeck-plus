// errores.cpp — Ver errores.h.
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "errores.h"
#include "textos.h"

#ifdef ARDUINO
#include "esp_attr.h"
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
// Se apunta desde dos tareas (pantalla y tarea de fondo) y desde el aviso de reserva fallida
// del ESP-IDF, que puede llegar con la caché de la flash apagada: por eso lo que se usa al
// apuntar está en IRAM/DRAM y la sección crítica vale en cualquier contexto.
static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;
#define ENTRAR() portENTER_CRITICAL_SAFE(&s_mux)
#define SALIR()  portEXIT_CRITICAL_SAFE(&s_mux)
#define EN_IRAM  IRAM_ATTR
#else
#define ENTRAR()
#define SALIR()
#define EN_IRAM
#endif

namespace {
const uint32_t N = 16;   // potencia de 2: el índice es n & (N - 1)
ErrorTecnico s_lista[N];
volatile uint32_t s_ultimo = 0;
volatile uint32_t s_reservas = 0;

// Mismos valores que MALLOC_CAP_* de esp_heap_caps.h (aquí también para la Pi).
const uint32_t CAP_DMA = 1u << 3, CAP_SPIRAM = 1u << 10, CAP_INTERNAL = 1u << 11, CAP_DEFAULT = 1u << 12;
}

static void EN_IRAM apuntar(uint8_t tipo, uint16_t donde, int32_t codigo, uint32_t extra)
{
    ENTRAR();
    uint32_t n = s_ultimo + 1;
    if (n == 0) n = 1;   // (tras 4 000 millones de errores: no pasa)
    s_ultimo = n;
    ErrorTecnico &e = s_lista[n & (N - 1)];
    e.n = n;
    e.tipo = tipo;
    e.donde = donde;
    e.codigo = codigo;
    e.extra = extra;
    if (tipo == ERR_MEMORIA) s_reservas = s_reservas + 1;
    SALIR();
}

void err_apuntar(TipoError tipo, IdTexto donde, int32_t codigo, uint32_t extra)
{
    apuntar(tipo, (uint16_t)donde, codigo, extra);
}

uint32_t err_ultimo() { return s_ultimo; }

uint32_t err_reservas_fallidas() { return s_reservas; }

size_t err_desde(uint32_t desde, ErrorTecnico *out, size_t max)
{
    size_t k = 0;
    ENTRAR();
    uint32_t ult = s_ultimo;
    uint32_t primero = ult > N ? ult - N + 1 : 1;
    if (desde >= primero) primero = desde + 1;
    for (uint32_t i = primero; i <= ult && k < max; i++) {
        const ErrorTecnico &e = s_lista[i & (N - 1)];
        if (e.n == i) out[k++] = e;
    }
    SALIR();
    return k;
}

// --- Textos -------------------------------------------------------------------------------
static const char *nombre_mbedtls(int32_t c)
{
    switch (c) {
    case -0x0001: return TXT(EL_AES_O_EL_SHA_POR_HARDWARE_NO);
    case -0x0012: return TXT(GCM_AUTH_FAILED_LA_ETIQUETA_NO);
    case -0x0013: return NO_T("GCM_HW_ACCEL_FAILED");
    case -0x0014: return NO_T("GCM_BAD_INPUT");
    case -0x0020: return NO_T("AES_INVALID_KEY_LENGTH");
    case -0x0021: return NO_T("AES_BAD_INPUT_DATA");
    case -0x0022: return NO_T("AES_INVALID_INPUT_LENGTH");
    case -0x0023: return NO_T("AES_FEATURE_UNAVAILABLE");
    case -0x0025: return NO_T("AES_HW_ACCEL_FAILED");
    case -0x0037: return NO_T("SHA256_HW_ACCEL_FAILED");
    case -0x0074: return NO_T("SHA256_BAD_INPUT_DATA");
    case -0x2e00: return NO_T("PKCS5_PASSWORD_MISMATCH");
    case -0x2e80: return NO_T("PKCS5_FEATURE_UNAVAILABLE");
    case -0x2f00: return NO_T("PKCS5_INVALID_FORMAT");
    case -0x2f80: return NO_T("PKCS5_BAD_INPUT_DATA");
    case -0x5080: return NO_T("MD_FEATURE_UNAVAILABLE");
    case -0x5100: return NO_T("MD_BAD_INPUT_DATA");
    case -0x5180: return TXT(MD_ALLOC_FAILED_SIN_RAM_INTERNA);
    case -0x5200: return NO_T("MD_FILE_IO_ERROR");
    case -0x5280: return NO_T("MD_HW_ACCEL_FAILED");
    case -0x6080: return NO_T("CIPHER_FEATURE_UNAVAILABLE");
    case -0x6100: return NO_T("CIPHER_BAD_INPUT_DATA");
    case -0x6180: return TXT(CIPHER_ALLOC_FAILED_SIN_RAM);
    case -0x6300: return NO_T("CIPHER_AUTH_FAILED");
    case -0x6380: return NO_T("CIPHER_INVALID_CONTEXT");
    case -0x6400: return NO_T("CIPHER_HW_ACCEL_FAILED");
    default: return nullptr;
    }
}

static const char *nombre_errno(int32_t c)
{
    switch (c) {
    case ENOENT: return TXT(ENOENT_NO_EXISTE);
    case EIO: return TXT(EIO_ERROR_DE_LECTURA_O_ESCRITURA);
    case ENOMEM: return TXT(ENOMEM_SIN_MEMORIA);
    case EACCES: return TXT(EACCES_ACCESO_DENEGADO);
    case EBUSY: return TXT(EBUSY_OCUPADO);
    case EEXIST: return TXT(EEXIST_YA_EXISTE);
    case ENOTDIR: return TXT(ENOTDIR_NO_ES_UNA_CARPETA);
    case EISDIR: return TXT(EISDIR_ES_UNA_CARPETA);
    case EINVAL: return TXT(EINVAL_DATO_NO_VALIDO);
    case ENFILE: return TXT(ENFILE_DEMASIADOS_ARCHIVOS);
    case EMFILE: return TXT(EMFILE_DEMASIADOS_ARCHIVOS);
    case ENOSPC: return TXT(ENOSPC_TARJETA_LLENA);
    case EROFS: return TXT(EROFS_TARJETA_DE_SOLO_LECTURA);
    case ENAMETOOLONG: return TXT(ENAMETOOLONG_NOMBRE_DEMASIADO);
    case ENOTEMPTY: return TXT(ENOTEMPTY_LA_CARPETA_NO_ESTA);
    default: return nullptr;
    }
}

static const char *tipo_memoria(uint32_t caps)
{
    if (caps & CAP_DMA) return TXT(RAM_INTERNA_PARA_DMA);
    if (caps & CAP_SPIRAM) return NO_T("PSRAM");
    if (caps & CAP_INTERNAL) return TXT(RAM_INTERNA);
    if (caps & CAP_DEFAULT) return TXT(MEMORIA_NORMAL_MALLOC);
    return TXT(MEMORIA_2);
}

const char *err_texto(const ErrorTecnico &e, char *buf, size_t n)
{
    if (!buf || n == 0) return "";
    const char *donde = e.donde < TX_N ? texto_de((IdTexto)e.donde) : "?";
    const char *nombre = nullptr;
    switch (e.tipo) {
    case ERR_MBEDTLS:
        nombre = nombre_mbedtls(e.codigo);
        if (e.codigo < 0)
            snprintf(buf, n, "%s: -0x%04lX (%s)", donde, (unsigned long)(-(int64_t)e.codigo),
                     nombre ? nombre : TXT(CODIGO_DE_MBEDTLS));
        else
            snprintf(buf, n, TXT(CODIGO_DE_MBEDTLS_2), donde, (long)e.codigo);
        break;
    case ERR_ERRNO:
        nombre = nombre_errno(e.codigo);
        snprintf(buf, n, NO_T("%s: errno %ld (%s)"), donde, (long)e.codigo, nombre ? nombre : TXT(OTRO));
        break;
    case ERR_MEMORIA:
        snprintf(buf, n, TXT(NO_HUBO_BYTES_DE_CAPS_0X), donde, (long)e.codigo,
                 tipo_memoria(e.extra), (unsigned long)e.extra);
        break;
    default:
        if (e.codigo) snprintf(buf, n, TXT(CODIGO), donde, (long)e.codigo);
        else snprintf(buf, n, "%s", donde);
        break;
    }
    return buf;
}

// --- Reservas fallidas del ESP-IDF ------------------------------------------------------------
#ifdef ARDUINO
// La llama el ESP-IDF cuando una reserva falla del todo (no cuando malloc() pasa de la RAM
// interna a la PSRAM). Puede llegar con la caché de la flash apagada: solo se apunta el número
// del texto (una constante), nunca se lee un texto. ('funcion', p. ej. "heap_caps_malloc", no se usa.)
static void EN_IRAM al_fallar_reserva(size_t tam, uint32_t caps, const char *funcion)
{
    (void)funcion;
    apuntar(ERR_MEMORIA, (uint16_t)TX_RESERVA_DE_MEMORIA, (int32_t)tam, caps);
}

void err_iniciar() { heap_caps_register_failed_alloc_callback(al_fallar_reserva); }
#else
void err_iniciar() {}
#endif
