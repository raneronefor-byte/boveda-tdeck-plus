// usb_hid_esp.cpp — Ver usb_hid_esp.h. Librería USB del framework (Arduino-ESP32 2.0.9, TinyUSB).
#include <Arduino.h>
#include <stdio.h>
#include <string.h>
#include "USB.h"
#include "USBHIDKeyboard.h"
#include "USBHIDMouse.h"
#include <new>
#include "esp_heap_caps.h"
#include "esp32-hal-tinyusb.h"
#include "esp_mac.h"
#include "soc/rtc_cntl_reg.h"
#include "crypto.h"
#include "textos.h"
#include "usb_hid_esp.h"
#include "version.h"

#if ARDUINO_USB_CDC_ON_BOOT || ARDUINO_USB_MSC_ON_BOOT || ARDUINO_USB_DFU_ON_BOOT || ARDUINO_USB_MODE
#error "El USB de la Bóveda es SOLO un teclado: sin puerto serie, pendrive ni DFU, y en modo TinyUSB."
#endif

static USBHIDKeyboard s_teclado;   // (su constructor apunta el teclado en la lista de dispositivos HID)
static USBHID s_hid;               // para mandar los informes y saber si el ordenador los ha recogido
static bool s_iniciado = false;
static volatile int8_t s_bloq = -1;
// El ratón (V6, «Teclado y ratón»): el objeto va en la PSRAM. La descripción para el ordenador (unos 80 B) la
// reserva la librería en la RAM interna al encender el USB (excepción de memoria aprobada). Se apunta ANTES de
// encender el USB: el ordenador lo ve siempre, pero solo se mueve con la pantalla de «Teclado y ratón» abierta.
static USBHIDMouse *s_raton = nullptr;
static bool s_libre = false;   // el envío «libre» (cualquier tecla, también Intro, y el ratón): solo esa pantalla

// La luz del Bloq Mayús que manda el ordenador (llega en la tarea de eventos del USB).
static void led_cb(void *arg, esp_event_base_t base, int32_t id, void *datos)
{
    (void)arg;
    (void)base;
    if (id != ARDUINO_USB_HID_KEYBOARD_LED_EVENT || !datos) return;
    const arduino_usb_hid_keyboard_event_data_t *d = (const arduino_usb_hid_keyboard_event_data_t *)datos;
    s_bloq = d->capslock ? 1 : 0;
}

// Versión en BCD para el descriptor («0.7.12» → 0x0712).
static uint16_t bcd_version()
{
    int a = 0, b = 0, c = 0;
    if (sscanf(BOVEDA_VERSION, "%d.%d.%d", &a, &b, &c) != 3) return 0x0100;
    (void)a;
    b %= 100;
    c %= 100;
    return (uint16_t)(((b / 10) << 12) | ((b % 10) << 8) | ((c / 10) << 4) | (c % 10));
}

void usb_hid_iniciar()
{
    if (s_iniciado) return;
    USB.VID(0x303A);                 // Espressif
    USB.PID(0x4004);                 // el de TinyUSB para «solo teclado/HID»
    USB.productName(NO_T("Boveda teclado"));
    USB.manufacturerName(NO_T("Boveda"));
    USB.serialNumber("0001");        // fijo: nunca la MAC (lo de por defecto en el S3)
    USB.firmwareVersion(bcd_version());
    USB.usbClass(0);                 // la clase la dice la interfaz: teclado (HID)
    USB.usbSubClass(0);
    USB.usbProtocol(0);
    s_teclado.onEvent(ARDUINO_USB_HID_KEYBOARD_LED_EVENT, led_cb);
    void *mem = heap_caps_malloc(sizeof(USBHIDMouse), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (mem) s_raton = new (mem) USBHIDMouse();   // (el constructor lo apunta en la lista de dispositivos HID)
    s_teclado.begin();
    s_iniciado = USB.begin();
}

bool usb_hid_iniciado() { return s_iniciado; }

bool usb_hid_conectado() { return s_iniciado && tud_mounted() && !tud_suspended(); }

int8_t usb_hid_bloq_mayus() { return usb_hid_conectado() ? s_bloq : (int8_t)-1; }

static bool sal_conectado(void *) { return usb_hid_conectado(); }

static bool sal_enviar(void *, uint8_t mod, uint8_t tecla)
{
    // Nunca Intro. Única excepción: el salto de línea de un .txt, que el plan marca con el
    // modificador TU_INTRO_TXT (no existe en ningún teclado; solo lo pone tu_planear_txt) y se envía sin él.
    if (tecla == HIDT_INTRO && mod == TU_INTRO_TXT) mod = 0;
    else if (tecla == HIDT_INTRO || tecla == HIDT_INTRO_N || mod == TU_INTRO_TXT) return false;
    if (!usb_hid_conectado()) return false;
    hid_keyboard_report_t r;
    memset(&r, 0, sizeof(r));
    r.modifier = mod;
    r.keycode[0] = tecla;
    bool ok = s_hid.SendReport(HID_REPORT_ID_KEYBOARD, &r, sizeof(r), 50);   // espera a que lo recoja
    cripto_borrar(&r, sizeof(r));
    return ok;
}

static int8_t sal_bloq(void *) { return usb_hid_bloq_mayus(); }
static void sal_esperar(void *, uint32_t ms) { delay(ms); }
static uint32_t sal_ms(void *) { return millis(); }

static const SalidaUsb SALIDA = {nullptr, sal_conectado, sal_enviar, sal_bloq, sal_esperar, sal_ms};
const SalidaUsb &usb_hid_salida() { return SALIDA; }

// --- El envío «libre» de «Teclado y ratón» (V6): cualquier tecla (también Intro) y el ratón --------------------
void usb_hid_libre(bool si) { s_libre = si; }
bool usb_hid_libre_activo() { return s_libre; }
bool usb_hid_hay_raton() { return s_raton != nullptr; }

static bool libre_conectado(void *) { return s_libre && usb_hid_conectado(); }

static bool libre_teclado(void *, uint8_t mod, uint8_t tecla)
{
    if (!s_libre) return false;
    if (!usb_hid_conectado()) return false;
    hid_keyboard_report_t r;
    memset(&r, 0, sizeof(r));
    r.modifier = mod;
    r.keycode[0] = tecla;
    bool ok = s_hid.SendReport(HID_REPORT_ID_KEYBOARD, &r, sizeof(r), 50);
    cripto_borrar(&r, sizeof(r));
    return ok;
}

static bool libre_raton(void *, uint8_t botones, int8_t dx, int8_t dy, int8_t rueda, int8_t lado)
{
    if (!s_libre) return false;
    if (!s_raton || !usb_hid_conectado()) return false;
    hid_mouse_report_t r;
    memset(&r, 0, sizeof(r));
    r.buttons = botones;
    r.x = dx;
    r.y = dy;
    r.wheel = rueda;
    r.pan = lado;
    return s_hid.SendReport(HID_REPORT_ID_MOUSE, &r, sizeof(r), 50);
}

static const SalidaHid SALIDA_LIBRE = {nullptr, libre_conectado, libre_teclado, libre_raton};
const SalidaHid &usb_hid_salida_libre() { return SALIDA_LIBRE; }

bool usb_hid_info(InfoUsb *out)
{
    if (!out) return false;
    *out = InfoUsb();
    out->descarga_forzada = (REG_READ(RTC_CNTL_OPTION1_REG) & RTC_CNTL_FORCE_DOWNLOAD_BOOT) != 0;   // (solo se lee)
    // ¿A quién van los cables USB del chip? Con el teclado encendido, al USB OTG (TinyUSB): los dos bits a 1. Con
    // el de fábrica (puerto serie y JTAG, el que deja reiniciar y poner el modo descarga), el segundo estaría a 0.
    uint32_t conf = REG_READ(RTC_CNTL_USB_CONF_REG);   // (solo se lee)
    out->phy_teclado = (conf & RTC_CNTL_SW_HW_USB_PHY_SEL) && (conf & RTC_CNTL_SW_USB_PHY_SEL);
    if (!s_iniciado) return false;
    const uint8_t *dd = tud_descriptor_device_cb();
    if (dd && dd[0] >= 18) {
        out->clase = dd[4];
        out->vid = (uint16_t)(dd[8] | (dd[9] << 8));
        out->pid = (uint16_t)(dd[10] | (dd[11] << 8));
        out->bcd = (uint16_t)(dd[12] | (dd[13] << 8));
    }
    const uint8_t *cd = tud_descriptor_configuration_cb(0);
    uint16_t largo_informes = 0;   // de la descripción de informes de la interfaz HID
    if (cd && cd[1] == TUSB_DESC_CONFIGURATION) {
        uint16_t total = (uint16_t)(cd[2] | (cd[3] << 8));
        for (uint16_t i = 0; i + 1 < total && cd[i] >= 2; i += cd[i]) {
            if (cd[i + 1] == TUSB_DESC_INTERFACE_ASSOCIATION) out->iad = true;
            if (cd[i + 1] == TUSB_DESC_INTERFACE && i + 5 < total && cd[i + 3] == 0) {   // (alternativa 0)
                out->interfaces++;
                if (cd[i + 5] == TUSB_CLASS_HID) out->hid++;
            }
            if (cd[i + 1] == HID_DESC_TYPE_HID && cd[i] >= 9 && i + 8 < total)
                largo_informes = (uint16_t)(cd[i + 7] | (cd[i + 8] << 8));
        }
    }
    // Lo que hay dentro de la interfaz HID: cada colección «Application» del primer nivel (teclado, ratón u otra).
    const uint8_t *rd = largo_informes ? tud_hid_descriptor_report_cb(0) : nullptr;
    if (rd) {
        uint16_t pagina = 0, uso = 0;
        int nivel = 0;
        for (uint16_t i = 0; i < largo_informes;) {
            uint8_t b = rd[i];
            if (b == 0xFE) {   // (elemento largo: no hay en estos, pero se salta bien)
                if (i + 1 >= largo_informes) break;
                i += (uint16_t)(3 + rd[i + 1]);
                continue;
            }
            uint8_t tam = (uint8_t)((b & 3) == 3 ? 4 : (b & 3));
            if (i + tam >= largo_informes) break;
            uint32_t v = 0;
            for (uint8_t k = 0; k < tam; k++) v |= (uint32_t)rd[i + 1 + k] << (8 * k);
            uint8_t sin_tam = b & 0xFC;
            if (sin_tam == 0x04) pagina = (uint16_t)v;          // Usage Page
            else if (sin_tam == 0x08) uso = (uint16_t)v;        // Usage
            else if (sin_tam == 0xA0) {                         // Collection
                if (nivel == 0 && v == 0x01) {                  // Application, en el primer nivel
                    if (pagina == 0x01 && uso == 0x06) out->teclados++;
                    else if (pagina == 0x01 && uso == 0x02) out->ratones++;
                    else out->otras++;
                }
                nivel++;
            } else if (sin_tam == 0xC0) {                       // End Collection
                if (nivel > 0) nivel--;
            }
            i += (uint16_t)(1 + tam);
        }
    }
    snprintf(out->serie, sizeof(out->serie), "%s", USB.serialNumber());
    uint8_t m[6] = {0};
    if (esp_efuse_mac_get_default(m) == ESP_OK) {   // (la MAC de fábrica: leerla no quema nada)
        char mac[13];
        snprintf(mac, sizeof(mac), "%02X%02X%02X%02X%02X%02X", m[0], m[1], m[2], m[3], m[4], m[5]);
        out->serie_es_mac = strcasecmp(out->serie, mac) == 0;
        cripto_borrar(mac, sizeof(mac));
    }
    cripto_borrar(m, sizeof(m));
    return true;
}
