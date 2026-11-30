#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "led.h"
#include "log.h"
#include "device.h"
#define LINE_SIZE 32
static char line[LINE_SIZE];
static uint line_length;
static bool line_overflow;
#include "clock.h"

const uint BLINK_HALF_PERIOD_MS = 500;
static uint64_t last_toggle_us;
static void blink(void)
{
    uint64_t now_us = time_us_64();
    if (now_us-last_toggle_us >= BLINK_HALF_PERIOD_MS*1000u) { last_toggle_us=now_us; led_toggle(); }
}

#include "profiling.h"
#include "command.h"
#include "memory.h"
static void cmd_info(void) { device_info(); }
static void cmd_version(void) { log_version(); }
static void cmd_ping(void) { printf("pong\n"); }

// Estimate: 585 cycles/term, 1000000 terms at 125 MHz is about 4.7 s.
const uint CALC_PI_TERMS = 1000000;
static volatile double pi_result;
static double calc_pi(uint terms)
{
    double sum=0.0, sign=1.0;
    for (uint k=0; k<terms; ++k) { sum += sign/(2.0*k+1.0); sign=-sign; }
    return sum*4.0;
}
static void cmd_calc_pi(void)
{
    uint64_t start_us=time_us_64();
    pi_result=calc_pi(CALC_PI_TERMS);
    uint64_t spent_us=time_us_64()-start_us;
    printf("pi: %.8f\ntime: %llu ms\n", pi_result, (unsigned long long)(spent_us/1000));
}

static void main_time_exec(void) { printf("iteration avg %.2f us, max %u us\n", (double)profiling_avg_us(), (unsigned)profiling_max_us()); }
static void main_time_reset(void) { profiling_reset_max(); printf("iteration max reset\n"); }
#if COMMAND_TABLE_MUTABLE
struct command_t commands[] = {
    {"info", cmd_info},
    {"version", cmd_version},
    {"ping", cmd_ping},
    {"mem_info", mem_info},
    {"fw_info", fw_info},
    {"dev_info", dev_info},
    {"boot_info", boot_info},
    {"clk_info", clk_info},
    {"uptime", uptime},
    {"calc_pi", cmd_calc_pi},
    {"main_time_exec", main_time_exec},
    {"main_time_reset", main_time_reset},
    {"clk_sys_low", clk_sys_low},
    {"clk_sys_default", clk_sys_default},
};
#else
const struct command_t commands[] = {
    {"info", cmd_info},
    {"version", cmd_version},
    {"ping", cmd_ping},
    {"mem_info", mem_info},
    {"fw_info", fw_info},
    {"dev_info", dev_info},
    {"boot_info", boot_info},
    {"clk_info", clk_info},
    {"uptime", uptime},
    {"calc_pi", cmd_calc_pi},
    {"main_time_exec", main_time_exec},
    {"main_time_reset", main_time_reset},
    {"clk_sys_low", clk_sys_low},
    {"clk_sys_default", clk_sys_default},
};
#endif
const uint command_count = sizeof(commands) / sizeof(commands[0]);

void handle_command(const char *command)
{
    for (uint i = 0; i < command_count; ++i) {
        if (strcmp(command, commands[i].name) == 0) {
            if (commands[i].handler != NULL) commands[i].handler();
            return;
        }
    }
    LOG_ERR("unknown command: %s\n", command);
}

void read_line(void)
{
    int symbol = getchar_timeout_us(0);
    if (symbol == PICO_ERROR_TIMEOUT) return;
    if (symbol == '\r' || symbol == '\n') {
        putchar('\n');
        line[line_length] = '\0';
        if (line_overflow) LOG_ERR("command too long\n");
        else if (line_length > 0) handle_command(line);
        line_length = 0;
        line_overflow = false;
        return;
    }
    if (line_length + 1 < LINE_SIZE) {
        line[line_length++] = (char)symbol;
        putchar(symbol);
    } else line_overflow = true;
}
int main(void)
{
    stdio_init_all(); led_init(); profiling_init();
    while (1) { profiling_iteration(); blink(); read_line(); }
}
