#include "memory.h"
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include "hardware/regs/addressmap.h"
#include "hardware/regs/sio.h"
#include "hardware/gpio.h"
#include "pico/stdlib.h"
#include "command.h"
#include "device.h"
#include "led.h"
extern char __flash_binary_start;
extern char __flash_binary_end;
extern char __boot2_start__;
extern char __boot2_end__;
extern char __etext;
extern char __data_start__;
extern char __data_end__;
extern char __bss_start__;
extern char __bss_end__;
extern char __HeapLimit;
extern char __StackBottom;
extern char __StackTop;
static uint32_t data_variable = 100;
static uint32_t bss_variable;
int main(void);
static void row(const char *name, uintptr_t start, uintptr_t end)
{
    printf("%-10s 0x%08x 0x%08x %8u\n", name, (unsigned)start, (unsigned)end, (unsigned)(end-start));
}
void mem_info(void)
{
    printf("region     start      end        bytes\n");
    row("flash", XIP_BASE, XIP_BASE + PICO_FLASH_SIZE_BYTES);
    row("sram", SRAM_BASE, SRAM_BASE + 264u*1024u);
    row("rom", ROM_BASE, ROM_BASE + 16u*1024u);
    row("image", (uintptr_t)&__flash_binary_start, (uintptr_t)&__flash_binary_end);
    row("free", (uintptr_t)&__flash_binary_end, XIP_BASE + PICO_FLASH_SIZE_BYTES);
    row("boot2", (uintptr_t)&__boot2_start__, (uintptr_t)&__boot2_end__);
    row("text", (uintptr_t)&__boot2_end__, (uintptr_t)&__etext);
    uintptr_t data_size = (uintptr_t)&__data_end__ - (uintptr_t)&__data_start__;
    row("data flash", (uintptr_t)&__etext, (uintptr_t)&__etext + data_size);
    row("data ram", (uintptr_t)&__data_start__, (uintptr_t)&__data_end__);
    row("bss", (uintptr_t)&__bss_start__, (uintptr_t)&__bss_end__);
    row("heap", (uintptr_t)&__bss_end__, (uintptr_t)&__HeapLimit);
    row("stack", (uintptr_t)&__StackBottom, (uintptr_t)&__StackTop);
    unsigned flash_used = (unsigned)((uintptr_t)&__flash_binary_end-XIP_BASE);
    unsigned ram_used = (unsigned)((uintptr_t)&__bss_end__-SRAM_BASE);
    printf("flash: %u used, %u free\n", flash_used, (unsigned)PICO_FLASH_SIZE_BYTES-flash_used);
    printf("ram: %u used, %u free\n", ram_used, 264u*1024u-ram_used);
}

void fw_info(void)
{
    const uint16_t *main_code = (const uint16_t *)((uintptr_t)main & ~1u);
    const uint16_t *fw_code = (const uint16_t *)((uintptr_t)fw_info & ~1u);
    uint32_t stack_variable = 1946;
    uint32_t *heap_variable = malloc(sizeof(*heap_variable));
    if (heap_variable != NULL) *heap_variable = 1951;
    printf("object address value\n");
    printf("main 0x%08x %04x %04x\n", (unsigned)(uintptr_t)main, main_code[0], main_code[1]);
    printf("fw_info 0x%08x %04x %04x\n", (unsigned)(uintptr_t)fw_info, fw_code[0], fw_code[1]);
    printf("commands 0x%08x\n", (unsigned)(uintptr_t)commands);
    for (uint i=0; i<command_count; ++i)
        printf("%s 0x%08x\n", commands[i].name, (unsigned)(uintptr_t)commands[i].handler);
    printf("DEVICE_NAME %p %s\n", (const void *)DEVICE_NAME, DEVICE_NAME);
    printf("data_variable %p %u\n", (void *)&data_variable, (unsigned)data_variable);
    printf("bss_variable %p %u\n", (void *)&bss_variable, (unsigned)bss_variable);
    printf("stack_variable %p %u\n", (void *)&stack_variable, (unsigned)stack_variable);
    if (heap_variable != NULL) printf("heap_variable %p %u\n", (void *)heap_variable, (unsigned)*heap_variable);
    else printf("heap_variable allocation failed\n");
    free(heap_variable);
}

void boot_info(void)
{
    const uint32_t *vectors = (const uint32_t *)0x10000100;
    volatile uint32_t *gpio_in = (volatile uint32_t *)(SIO_BASE+SIO_GPIO_IN_OFFSET);
    uint32_t reset_handler = vectors[1];
    uint32_t level = (*gpio_in >> led_pin()) & 1u;
    printf("vector table 0x%08x\n", (unsigned)(uintptr_t)vectors);
    printf("  stack top 0x%08x\n", (unsigned)vectors[0]);
    printf("  reset 0x%08x\n", (unsigned)reset_handler);
    printf("  reset (even) 0x%08x\n", (unsigned)(reset_handler & ~1u));
    printf("gpio in 0x%08x\n", (unsigned)(uintptr_t)gpio_in);
    printf("  led bit %u\n  gpio_get %u\n", (unsigned)level, (unsigned)gpio_get(led_pin()));
}
