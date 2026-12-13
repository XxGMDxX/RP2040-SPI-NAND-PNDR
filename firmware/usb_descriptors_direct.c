#include "tusb.h"
#include <string.h>

#define PNDR_USB_PID 0x4002
enum { ITF_CDC = 0, ITF_CDC_DATA, ITF_TOTAL };
#define CONFIG_LEN (TUD_CONFIG_DESC_LEN + TUD_CDC_DESC_LEN)
#define EP_NOTIF 0x81
#define EP_OUT 0x02
#define EP_IN 0x82

tusb_desc_device_t const desc_device = {
    .bLength = sizeof(tusb_desc_device_t), .bDescriptorType = TUSB_DESC_DEVICE,
    .bcdUSB = 0x0200, .bDeviceClass = TUSB_CLASS_MISC,
    .bDeviceSubClass = MISC_SUBCLASS_COMMON, .bDeviceProtocol = MISC_PROTOCOL_IAD,
    .bMaxPacketSize0 = CFG_TUD_ENDPOINT0_SIZE, .idVendor = 0xCafe,
    .idProduct = PNDR_USB_PID, .bcdDevice = 0x0101, .iManufacturer = 1,
    .iProduct = 2, .iSerialNumber = 3, .bNumConfigurations = 1
};

uint8_t const *tud_descriptor_device_cb(void) { return (uint8_t const *)&desc_device; }

uint8_t const desc_fs_configuration[] = {
    TUD_CONFIG_DESCRIPTOR(1, ITF_TOTAL, 0, CONFIG_LEN, TUSB_DESC_CONFIG_ATT_REMOTE_WAKEUP, 100),
    TUD_CDC_DESCRIPTOR(ITF_CDC, 4, EP_NOTIF, 8, EP_OUT, EP_IN, 64),
};

uint8_t const *tud_descriptor_configuration_cb(uint8_t index) { (void)index; return desc_fs_configuration; }

char const *string_desc_arr[] = { (const char[]){0x09,0x04}, "Huawei SD5117P Lab", "RP2040 Direct NAND PNDR", "PNDR-3C-0001", "PNDR CDC" };
static uint16_t desc_str[32];
uint16_t const *tud_descriptor_string_cb(uint8_t index, uint16_t langid) {
    (void)langid; uint8_t n;
    if (index == 0) { memcpy(&desc_str[1], string_desc_arr[0], 2); n = 1; }
    else { if (index >= sizeof(string_desc_arr)/sizeof(string_desc_arr[0])) return NULL; const char *s = string_desc_arr[index]; n = (uint8_t)strlen(s); if (n > 31) n = 31; for (uint8_t i=0;i<n;i++) desc_str[1+i] = s[i]; }
    desc_str[0] = (TUSB_DESC_STRING << 8) | (2*n + 2); return desc_str;
}
