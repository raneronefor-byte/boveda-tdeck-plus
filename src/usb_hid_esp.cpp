// usb_hid_esp.cpp — Ver usb_hid_esp.h. Librería USB del framework (Arduino-ESP32 2.0.9, TinyUSB).
#include <Arduino.h>
#include <stdio.h>
#include <string.h>
#include "USB.h"
#include "USBHIDKeyboard.h"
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
    if (cd && cd[1] == TUSB_DESC_CONFIGURATION) {
        uint16_t total = (uint16_t)(cd[2] | (cd[3] << 8));
        for (uint16_t i = 0; i + 1 < total && cd[i] >= 2; i += cd[i]) {
            if (cd[i + 1] == TUSB_DESC_INTERFACE_ASSOCIATION) out->iad = true;
            if (cd[i + 1] == TUSB_DESC_INTERFACE && i + 5 < total && cd[i + 3] == 0) {   // (alternativa 0)
                out->interfaces++;
                if (cd[i + 5] == TUSB_CLASS_HID) out->hid++;
            }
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
