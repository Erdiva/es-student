#pragma once
#include <stdint.h>
#define DEVICE_NAME "es-led-module"
#define FIRMWARE_VERSION "1.0.0"
#define DEVICE_PROJECT "211-command-usb"
#define DEVICE_REPO "https://github.com/Erdiva/es-student"
#ifndef DEVICE_BOARD
#define DEVICE_BOARD "unknown"
#endif
void device_info(void);


#ifndef INFO_COMPACT_LAYOUT
#define INFO_COMPACT_LAYOUT 1
#endif
struct info_t {
#if INFO_COMPACT_LAYOUT
    uint32_t version;
    char name[13];
    uint8_t revision;
#else
    uint8_t revision;
    uint32_t version;
    char name[13];
#endif
};
extern struct info_t device_card;
void dev_info(void);
