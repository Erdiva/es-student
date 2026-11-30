#include "device.h"
#include <stdio.h>
#include "pico/version.h"
#include "pico/unique_id.h"
#include "hardware/regs/addressmap.h"
#include "hardware/regs/sysinfo.h"
void device_info(void)
{
    printf("pico-sdk: %s\n", PICO_SDK_VERSION_STRING);
    char board_id[PICO_UNIQUE_BOARD_ID_SIZE_BYTES * 2 + 1];
    pico_get_unique_board_id_string(board_id, sizeof(board_id));
    volatile const uint32_t *chip_id = (volatile const uint32_t *)(SYSINFO_BASE + SYSINFO_CHIP_ID_OFFSET);
    uint32_t id = *chip_id;
    uint32_t manufacturer = (id & SYSINFO_CHIP_ID_MANUFACTURER_BITS) >> SYSINFO_CHIP_ID_MANUFACTURER_LSB;
    uint32_t part = (id & SYSINFO_CHIP_ID_PART_BITS) >> SYSINFO_CHIP_ID_PART_LSB;
    uint32_t revision = (id & SYSINFO_CHIP_ID_REVISION_BITS) >> SYSINFO_CHIP_ID_REVISION_LSB;
    printf("project: %s\nrepo: %s\nboard: %s\nserial: %s\n", DEVICE_PROJECT, DEVICE_REPO, DEVICE_BOARD, board_id);
    printf("chip: manufacturer 0x%03x, part 0x%04x, revision %u\n", (unsigned)manufacturer, (unsigned)part, (unsigned)revision);
}

#include <stddef.h>
struct info_t device_card = { .revision=1, .version=0x00010000, .name="es-led" };
void dev_info(void)
{
    printf("device_card %p sizeof %u\n", (const void *)&device_card, (unsigned)sizeof(device_card));
    printf("field address size offset value\n");
    printf("revision %p %u %u %u\n", (const void *)&device_card.revision, (unsigned)sizeof(device_card.revision), (unsigned)offsetof(struct info_t,revision), device_card.revision);
    printf("version %p %u %u 0x%08x\n", (const void *)&device_card.version, (unsigned)sizeof(device_card.version), (unsigned)offsetof(struct info_t,version), (unsigned)device_card.version);
    printf("name %p %u %u %s\n", (const void *)device_card.name, (unsigned)sizeof(device_card.name), (unsigned)offsetof(struct info_t,name), device_card.name);
    unsigned fields = sizeof(device_card.revision)+sizeof(device_card.version)+sizeof(device_card.name);
    printf("fields: %u, sizeof: %u, padding: %u\n", fields, (unsigned)sizeof(device_card), (unsigned)sizeof(device_card)-fields);
}
