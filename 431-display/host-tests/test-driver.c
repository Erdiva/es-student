#include "ili9341/ili9341-driver.h"
#include <assert.h>
#include <string.h>

typedef struct {
    bool cs,dc,reset,light,short_write,short_read,ignore_a8;
    uint8_t command,orientation,format,index,column[4],row[4],bytes[256];
    size_t pixel_bytes,transactions;
} panel_t;
static size_t tx(void *context,const uint8_t *data,size_t count) {
    panel_t *p=context; assert(!p->cs);
    if (p->short_write) return 0;
    if (!p->dc) { assert(count==1);p->command=data[0];return count; }
    switch(p->command) {
    case 0x36: assert(count==1);if (!p->ignore_a8 || *data!=0xA8) p->orientation=*data;break;
    case 0x3A: assert(count==1);p->format=*data;break;
    case 0xD9: assert(count==1);p->index=*data;break;
    case 0x2A: assert(count==4);memcpy(p->column,data,count);break;
    case 0x2B: assert(count==4);memcpy(p->row,data,count);break;
    case 0x2C: assert(p->pixel_bytes+count<=sizeof p->bytes);memcpy(p->bytes+p->pixel_bytes,data,count);p->pixel_bytes+=count;break;
    default: assert(!"unexpected parameter");
    }
    return count;
}
static size_t rx(void *context,uint8_t *buffer,size_t count) {
    panel_t *p=context;assert(!p->cs && p->dc);
    if (p->short_read) return 0;
    assert(count==1);
    if (p->command==0x0B) *buffer=p->orientation;
    else { assert(p->command==0xD3);assert(p->index==0x12 || p->index==0x13);*buffer=p->index==0x12?0x93:0x41; }
    return count;
}
static void cs(void *context,bool high) { panel_t *p=context;assert(p->cs!=high);p->cs=high;if(!high)++p->transactions; }
static void dc(void *context,bool high) { ((panel_t *)context)->dc=high; }
static void reset(void *context,bool high) { panel_t *p=context;p->reset=high;if(!high)p->orientation=0; }
static void light(void *context,bool on) { ((panel_t *)context)->light=on; }
static void delay(void *context,uint32_t ms) { (void)context;assert(ms>0); }
int main(void) {
    panel_t p={.cs=true,.orientation=0x08};
    spi_pif_t spi={.context=&p,.read=rx,.write=tx};
    gpio_pif_t c={.context=&p,.set=cs},d={.context=&p,.set=dc},r={.context=&p,.set=reset},l={.context=&p,.set=light};
    time_pif_t time={.context=&p,.delay_ms=delay};
    ili9341_driver_t driver;display_mif_t display;
    ili9341_init(&driver,&display,&spi,&c,&d,&r,&l,&time);
    assert(ili9341_bus_test(&driver) && p.orientation==0x08 && p.cs);
    p.ignore_a8=true;assert(!ili9341_bus_test(&driver) && p.orientation==0x08 && p.cs);p.ignore_a8=false;
    uint16_t id=0;assert(ili9341_read_id(&driver,&id) && id==0x9341);
    p.short_read=true;assert(!ili9341_read_id(&driver,&id) && id==0x9341 && p.cs);p.short_read=false;
    p.short_write=true;assert(!ili9341_bus_test(&driver) && p.cs);p.short_write=false;
    assert(ili9341_start(&driver) && p.format==0x55 && p.orientation==0x48 && p.light && p.reset);
    uint32_t colors[]={0xFF0000,0x00FF00,0x0000FF,0xFFFFFF};
    assert(display.write(display.context,2,4,2,2,colors));
    assert(!memcmp(p.column,(uint8_t[]){0,2,0,3},4));
    assert(!memcmp(p.row,(uint8_t[]){0,4,0,5},4));
    assert(p.pixel_bytes==8 && !memcmp(p.bytes,(uint8_t[]){0xF8,0,7,0xE0,0,0x1F,0xFF,0xFF},8));
    p.pixel_bytes=0;assert(display.fill(display.context,0,255,65,1,0x0000FF));
    assert(p.pixel_bytes==130);
    for(size_t i=0;i<130;i+=2) assert(p.bytes[i]==0 && p.bytes[i+1]==0x1F);
    size_t transactions=p.transactions;
    assert(!display.fill(display.context,239,0,2,1,0));
    assert(!display.fill(display.context,65535,0,2,1,0));
    assert(!display.write(display.context,0,0,1,1,NULL));
    assert(transactions==p.transactions && p.cs);
    p.short_write=true;assert(!display.fill(display.context,0,0,1,1,0) && p.cs);
}
