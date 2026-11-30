#include "api-commands.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <errno.h>
#include "device/device.h"
#include "systime/systime.h"
#include "firmware.h"
static bool parse_u32(const char *text, uint32_t *value)
{
    if (!text || !*text) return false;
    for (const char *p=text; *p; ++p) if (*p<'0' || *p>'9') return false;
    errno=0;
    char *end;
    unsigned long number=strtoul(text,&end,10);
    if (errno==ERANGE || *end || number>UINT32_MAX) return false;
    *value=(uint32_t)number;
    return true;
}
static void cmd_uptime(const command_t *c) { (void)c; printf("uptime: %llu ms\n",(unsigned long long)systime_ms()); }

static void cmd_info(const command_t *c)
{
    (void)c;
    device_info_t info;
    device_get_info(&info);
    printf("name: %s\nversion: %s\nproject: %s\nrepo: %s\n", FIRMWARE_NAME,FIRMWARE_VERSION,FIRMWARE_PROJECT,FIRMWARE_REPO);
    printf("board: %s\nserial: %s\n",info.board,info.serial);
    printf("chip: manufacturer 0x%03x, part 0x%04x, revision %u\n",(unsigned)info.manufacturer,(unsigned)info.part,(unsigned)info.revision);
    printf("pico-sdk: %s\n",info.sdk_version);
}

#include "led-task/led-task.h"
static void led_reply(void)
{
    const char *states[]={"off","on","blink"};
    printf("led: %s, period %u ms\n",states[led_task_get_state()],(unsigned)led_task_get_period_ms());
}
static void cmd_led_enable(const command_t *c) { (void)c; led_task_set_state(LED_STATE_ON); led_reply(); }
static void cmd_led_disable(const command_t *c) { (void)c; led_task_set_state(LED_STATE_OFF); led_reply(); }
static void cmd_led_blink(const command_t *c) { (void)c; led_task_set_state(LED_STATE_BLINK); led_reply(); }
static void cmd_led_period(const command_t *c)
{
    uint32_t value;
    if (c->argc!=1 || !parse_u32(c->argv[0],&value)) { printf("error: usage led_period <period_ms>\n"); return; }
    if (value==0) { printf("error: period_ms must be greater than 0\n"); return; }
    led_task_set_period_ms(value); led_reply();
}

#include "button-task/button-task.h"
static void cmd_button(const command_t *c)
{
    (void)c;
    printf("button: %s, presses %u\n",button_task_is_pressed() ? "pressed":"released",(unsigned)button_task_get_press_count());
}

#include "pi-task/pi-task.h"
static void cmd_pi_start(const command_t *c)
{
    uint32_t terms=1000000;
    if (c->argc>1 || (c->argc==1 && !parse_u32(c->argv[0],&terms))) { printf("error: usage pi_start [<terms>]\n"); return; }
    if (terms==0) { printf("error: terms must be greater than 0\n"); return; }
    if (!pi_task_start(terms)) { printf("error: pi is busy\n"); return; }
    printf("pi: started, %u terms\n",(unsigned)terms);
}
static void cmd_pi(const command_t *c)
{
    (void)c;
    if (pi_task_state()==PI_NOT_STARTED) printf("pi: not started\n");
    else if (pi_task_state()==PI_RUNNING) printf("pi: running\n");
    else printf("pi: %.9f in %llu ms\n",pi_task_get_result(),(unsigned long long)pi_task_time_ms());
}

#include "profiling/profiling.h"
static void cmd_profiling(const command_t *c)
{
    (void)c;
#if PROFILING_ENABLED
    profiling_result_t result;
    for (uint32_t id=0; id<PROFILING_STOPWATCH_COUNT; ++id)
        if (profiling_get(id,&result)) printf("%-10s count %llu mean %.2f us max %u us\n",result.name,(unsigned long long)result.count,result.mean_us,(unsigned)result.max_us);
#else
    printf("profiling is disabled in this build\n");
#endif
}
static void cmd_profiling_reset(const command_t *c) { (void)c; profiling_reset(); printf("profiling reset\n"); }


#include "edge-task/edge-task.h"
static void print_edge(platform_line_mode_t mode,bool ok,uint32_t rise_us,uint32_t fall_us)
{
    const char *name=mode==PLATFORM_LINE_PUSH_PULL ? "pp":"od";
    if (!ok) printf("edge %s: timeout\n",name);
    else printf("edge %s: rise %.1f ms, fall %.1f ms\n",name,(double)rise_us/1000,(double)fall_us/1000);
}
static void cmd_edge(const command_t *c)
{
    if (platform_block_active()) { printf("error: adc busy\n"); return; }
    if (c->argc!=1 || (strcmp(c->argv[0],"pp") && strcmp(c->argv[0],"od"))) { printf("error: usage edge pp|od\n"); return; }
    platform_line_mode_t mode=strcmp(c->argv[0],"pp")==0 ? PLATFORM_LINE_PUSH_PULL:PLATFORM_LINE_OPEN_DRAIN;
    if (!edge_task_start(mode,print_edge)) printf("error: edge is busy\n");
}


#include "uart-task/uart-task.h"
#include <ctype.h>
static void print_bytes(const uint8_t *data,size_t size) { for(size_t i=0;i<size;++i)putchar(isprint((unsigned char)data[i]) ? data[i]:'.'); }
static void print_errors(uint32_t errors)
{
    printf(" err:");
    if (!errors) printf(" none");
    if (errors & PLATFORM_UART_FE) printf(" FE");
    if (errors & PLATFORM_UART_PE) printf(" PE");
    if (errors & PLATFORM_UART_BE) printf(" BE");
    if (errors & PLATFORM_UART_OE) printf(" OE");
    printf("\n");
}
static void print_echo(const uint8_t *data,size_t size,uint32_t errors) { printf("rx: "); print_bytes(data,size); print_errors(errors); }


static void cmd_loop(const command_t *c)
{
    if (c->argc!=1 || (strcmp(c->argv[0],"internal") && strcmp(c->argv[0],"pins"))) { printf("error: usage loop internal|pins\n"); return; }
    if (uart_task_is_busy()) { printf("error: uart is busy\n"); return; }
    platform_uart_loop_set(strcmp(c->argv[0],"internal")==0); printf("loop: %s\n",c->argv[0]);
}


static void cmd_echo(const command_t *c)
{
    if (c->argc!=1) { printf("error: usage echo <text>\n"); return; }
    size_t size=strlen(c->argv[0]);
    if (size>32) { printf("error: text longer than 32\n"); return; }
    if (!uart_task_start(PLATFORM_UART0,PLATFORM_UART0,(const uint8_t *)c->argv[0],size,print_echo)) printf("error: uart is busy\n");
}


static void print_link_back(const uint8_t *data,size_t size,uint32_t errors) { printf("1->0: "); print_bytes(data,size); print_errors(errors); }
static void print_link_forth(const uint8_t *data,size_t size,uint32_t errors)
{
    printf("0->1: "); print_bytes(data,size); print_errors(errors);
    if(!uart_task_start(PLATFORM_UART1,PLATFORM_UART0,data,size,print_link_back))printf("error: uart is busy\n");
}
static void cmd_link(const command_t *c)
{
    if (c->argc!=1) { printf("error: usage link <text>\n"); return; }
    size_t size=strlen(c->argv[0]);
    if (size>32) { printf("error: text longer than 32\n"); return; }
    if(!uart_task_start(PLATFORM_UART0,PLATFORM_UART1,(const uint8_t *)c->argv[0],size,print_link_forth))printf("error: uart is busy\n");
}


static void cmd_baud_shift(const command_t *c)
{
    if(c->argc!=1) { printf("error: usage baud_shift <percent>\n"); return; }
    const char *s=c->argv[0]; bool negative=*s=='-'; if(negative || *s=='+')++s;
    uint32_t magnitude;
    if(!parse_u32(s,&magnitude)) { printf("error: usage baud_shift <percent>\n"); return; }
    if(magnitude>50) { printf("error: percent must be -50..50\n"); return; }
    int32_t percent=negative ? -(int32_t)magnitude:(int32_t)magnitude;
    uint32_t baud=115200u*(uint32_t)(100+percent)/100u;
    printf("baud_shift: uart1 %u baud\n",(unsigned)platform_uart_baud_set(PLATFORM_UART1,baud));
}


static const char text_line[]="0123456789ABCDEFGHIJKLMNOPQRSTUV";
static void print_text(const uint8_t *data,size_t size,uint32_t errors) { printf("text: %u chars ",(unsigned)size); print_bytes(data,size); print_errors(errors); }
static void cmd_text(const command_t *c) { (void)c; if(!uart_task_start(PLATFORM_UART1,PLATFORM_UART0,(const uint8_t *)text_line,strlen(text_line),print_text))printf("error: uart is busy\n"); }


static int parse_parity(const char *s) { if(!strcmp(s,"none"))return PLATFORM_PARITY_NONE; if(!strcmp(s,"even"))return PLATFORM_PARITY_EVEN; if(!strcmp(s,"odd"))return PLATFORM_PARITY_ODD; return -1; }
static void cmd_parity(const command_t *c)
{
    int rx=-1,tx=-1;
    if(c->argc==2) { rx=parse_parity(c->argv[0]); tx=parse_parity(c->argv[1]); }
    if(rx<0 || tx<0) { printf("error: usage parity none|even|odd none|even|odd\n"); return; }
    platform_uart_parity_set(PLATFORM_UART0,(platform_parity_t)rx); platform_uart_parity_set(PLATFORM_UART1,(platform_parity_t)tx);
    printf("parity: uart0 %s, uart1 %s\n",c->argv[0],c->argv[1]);
}


#define BLOCK_SIZE 64
static uint8_t test_block[BLOCK_SIZE];
static bool block_irq;
static void print_block(const uint8_t *data,size_t size,uint32_t errors)
{
    platform_uart_rx_irq_set(false);
    bool match=size>0 && size<=sizeof(test_block) && memcmp(data,test_block,size)==0;
    printf("block %s: %u/64 %s,",block_irq ? "irq":"poll",(unsigned)size,match ? "match":"mismatch"); print_errors(errors);
}
static void cmd_block(const command_t *c)
{
    if(c->argc!=1 || (strcmp(c->argv[0],"irq") && strcmp(c->argv[0],"poll"))) { printf("error: usage block irq|poll\n"); return; }
    if(uart_task_is_busy()) { printf("error: uart is busy\n"); return; }
    for(uint32_t i=0;i<BLOCK_SIZE;++i)test_block[i]=(uint8_t)i;
    block_irq=strcmp(c->argv[0],"irq")==0; platform_uart_rx_irq_set(block_irq);
    if(!uart_task_start(PLATFORM_UART1,PLATFORM_UART0,test_block,sizeof(test_block),print_block)) { platform_uart_rx_irq_set(false); printf("error: uart is busy\n"); }
}


#include "block-task/block-task.h"
#define SCOPE_SAMPLES PLATFORM_BLOCK_MAX
#define SCOPE_BAUD_MIN 9600
#define SCOPE_TEXT_MAX 4
static uint8_t scope_rx[UART_TASK_MAX];
static size_t scope_rx_size;
static uint32_t scope_errors,scope_baud;
static void print_scope_rx(const uint8_t *data,size_t size,uint32_t errors) { memcpy(scope_rx,data,size); scope_rx_size=size; scope_errors=errors; }
static void print_scope(const uint16_t *samples,uint32_t count,uint32_t time_us)
{
    (void)time_us;
    platform_uart_baud_set(PLATFORM_UART0,115200); platform_uart_baud_set(PLATFORM_UART1,115200);
    printf("scope: %u samples, %u Hz, %u baud, uart1 ",(unsigned)count,PLATFORM_SAMPLE_RATE_HZ,(unsigned)scope_baud);
    print_bytes(scope_rx,scope_rx_size); print_errors(scope_errors);
    for(uint32_t i=0;i<count;++i) { printf("%u",samples[i]); if(i%16==15 || i+1==count)printf("\n"); else putchar(' '); }
    printf("scope: end\n");
}
static void cmd_scope(const command_t *c)
{
    uint32_t baud;
    if(c->argc!=2 || !parse_u32(c->argv[0],&baud) || baud<SCOPE_BAUD_MIN || baud>115200 || strlen(c->argv[1])>SCOPE_TEXT_MAX) { printf("error: usage scope <baud> <text>\n"); return; }
    if(uart_task_is_busy() || edge_task_is_busy()) { printf("error: adc busy\n"); return; }
    platform_uart_baud_set(PLATFORM_UART0,baud); platform_uart_baud_set(PLATFORM_UART1,baud);
    scope_rx_size=0; scope_errors=0; scope_baud=baud;
    if(!block_task_start(SCOPE_SAMPLES,print_scope)) { platform_uart_baud_set(PLATFORM_UART0,115200); platform_uart_baud_set(PLATFORM_UART1,115200); printf("error: adc busy\n"); return; }
    (void)uart_task_start(PLATFORM_UART0,PLATFORM_UART1,(const uint8_t *)c->argv[1],strlen(c->argv[1]),print_scope_rx);
}

const api_command_t api_commands[] = {
    {"scope","scope <baud> <text>",cmd_scope},
    {"block","block irq|poll",cmd_block},
    {"parity","parity none|even|odd none|even|odd",cmd_parity},
    {"text","send 32 characters from UART1 to UART0",cmd_text},
    {"baud_shift","baud_shift <percent>",cmd_baud_shift},
    {"link","link <text>",cmd_link},
    {"echo","echo <text>",cmd_echo},
    {"loop","loop internal|pins",cmd_loop},
    {"edge","edge pp|od",cmd_edge},
    {"info", "device passport", cmd_info},
    {"uptime", "time since reset", cmd_uptime},
    {"led_enable", "turn LED on", cmd_led_enable},
    {"led_disable", "turn LED off", cmd_led_disable},
    {"led_blink", "blink LED", cmd_led_blink},
    {"led_period", "led_period <period_ms>", cmd_led_period},
    {"button", "button state and press count", cmd_button},
    {"pi_start", "pi_start [<terms>]", cmd_pi_start},
    {"pi", "pi result or state", cmd_pi},
    {"profiling", "stopwatch results", cmd_profiling},
    {"profiling_reset", "reset stopwatches", cmd_profiling_reset},
};
const uint32_t api_command_count=sizeof(api_commands)/sizeof(api_commands[0]);
