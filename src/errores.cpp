// errores.cpp — Ver errores.h.
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "errores.h"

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

static void EN_IRAM apuntar(uint8_t tipo, const char *donde, int32_t codigo, uint32_t extra)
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

void err_apuntar(TipoError tipo, const char *donde, int32_t codigo, uint32_t extra)
{
    apuntar(tipo, donde ? donde : "?", codigo, extra);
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
    case -0x0001: return "el AES o el SHA por hardware no pudo trabajar (p. ej. sin RAM interna para el DMA)";
    case -0x0012: return "GCM_AUTH_FAILED: la etiqueta no cuadra (otra clave o datos alterados)";
    case -0x0013: return "GCM_HW_ACCEL_FAILED";
    case -0x0014: return "GCM_BAD_INPUT";
    case -0x0020: return "AES_INVALID_KEY_LENGTH";
    case -0x0021: return "AES_BAD_INPUT_DATA";
    case -0x0022: return "AES_INVALID_INPUT_LENGTH";
    case -0x0023: return "AES_FEATURE_UNAVAILABLE";
    case -0x0025: return "AES_HW_ACCEL_FAILED";
    case -0x0037: return "SHA256_HW_ACCEL_FAILED";
    case -0x0074: return "SHA256_BAD_INPUT_DATA";
    case -0x2e00: return "PKCS5_PASSWORD_MISMATCH";
    case -0x2e80: return "PKCS5_FEATURE_UNAVAILABLE";
    case -0x2f00: return "PKCS5_INVALID_FORMAT";
    case -0x2f80: return "PKCS5_BAD_INPUT_DATA";
    case -0x5080: return "MD_FEATURE_UNAVAILABLE";
    case -0x5100: return "MD_BAD_INPUT_DATA";
    case -0x5180: return "MD_ALLOC_FAILED: sin RAM interna";
    case -0x5200: return "MD_FILE_IO_ERROR";
    case -0x5280: return "MD_HW_ACCEL_FAILED";
    case -0x6080: return "CIPHER_FEATURE_UNAVAILABLE";
    case -0x6100: return "CIPHER_BAD_INPUT_DATA";
    case -0x6180: return "CIPHER_ALLOC_FAILED: sin RAM interna";
    case -0x6300: return "CIPHER_AUTH_FAILED";
    case -0x6380: return "CIPHER_INVALID_CONTEXT";
    case -0x6400: return "CIPHER_HW_ACCEL_FAILED";
    default: return nullptr;
    }
}

static const char *nombre_errno(int32_t c)
{
    switch (c) {
    case ENOENT: return "ENOENT: no existe";
    case EIO: return "EIO: error de lectura o escritura de la tarjeta";
    case ENOMEM: return "ENOMEM: sin memoria";
    case EACCES: return "EACCES: acceso denegado";
    case EBUSY: return "EBUSY: ocupado";
    case EEXIST: return "EEXIST: ya existe";
    case ENOTDIR: return "ENOTDIR: no es una carpeta";
    case EISDIR: return "EISDIR: es una carpeta";
    case EINVAL: return "EINVAL: dato no válido";
    case ENFILE: return "ENFILE: demasiados archivos abiertos";
    case EMFILE: return "EMFILE: demasiados archivos abiertos";
    case ENOSPC: return "ENOSPC: tarjeta llena";
    case EROFS: return "EROFS: tarjeta de solo lectura";
    case ENAMETOOLONG: return "ENAMETOOLONG: nombre demasiado largo";
    case ENOTEMPTY: return "ENOTEMPTY: la carpeta no está vacía";
    default: return nullptr;
    }
}

static const char *tipo_memoria(uint32_t caps)
{
    if (caps & CAP_DMA) return "RAM interna para DMA";
    if (caps & CAP_SPIRAM) return "PSRAM";
    if (caps & CAP_INTERNAL) return "RAM interna";
    if (caps & CAP_DEFAULT) return "memoria normal (malloc)";
    return "memoria";
}

const char *err_texto(const ErrorTecnico &e, char *buf, size_t n)
{
    if (!buf || n == 0) return "";
    const char *donde = e.donde ? e.donde : "?";
    const char *nombre = nullptr;
    switch (e.tipo) {
    case ERR_MBEDTLS:
        nombre = nombre_mbedtls(e.codigo);
        if (e.codigo < 0)
            snprintf(buf, n, "%s: -0x%04lX (%s)", donde, (unsigned long)(-(int64_t)e.codigo),
                     nombre ? nombre : "código de mbedTLS");
        else
            snprintf(buf, n, "%s: %ld (código de mbedTLS)", donde, (long)e.codigo);
        break;
    case ERR_ERRNO:
        nombre = nombre_errno(e.codigo);
        snprintf(buf, n, "%s: errno %ld (%s)", donde, (long)e.codigo, nombre ? nombre : "otro");
        break;
    case ERR_MEMORIA:
        snprintf(buf, n, "%s: no hubo %ld bytes de %s (caps 0x%08lX)", donde, (long)e.codigo,
                 tipo_memoria(e.extra), (unsigned long)e.extra);
        break;
    default:
        if (e.codigo) snprintf(buf, n, "%s (código %ld)", donde, (long)e.codigo);
        else snprintf(buf, n, "%s", donde);
        break;
    }
    return buf;
}

// --- Reservas fallidas del ESP-IDF ------------------------------------------------------------
#ifdef ARDUINO
// La llama el ESP-IDF cuando una reserva falla del todo (no cuando malloc() pasa de la RAM
// interna a la PSRAM). 'funcion' es un texto fijo del ESP-IDF, p. ej. "heap_caps_malloc".
static void EN_IRAM al_fallar_reserva(size_t tam, uint32_t caps, const char *funcion)
{
    apuntar(ERR_MEMORIA, funcion ? funcion : "reserva de memoria", (int32_t)tam, caps);
}

void err_iniciar() { heap_caps_register_failed_alloc_callback(al_fallar_reserva); }
#else
void err_iniciar() {}
#endif
