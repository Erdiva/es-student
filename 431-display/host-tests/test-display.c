#include "display/display.h"
#include "display/display-geometry.h"
#include "display/display-text.h"
#include <assert.h>
#include <stddef.h>
enum { W=32,H=31 };
typedef struct { uint32_t pixels[H][W];size_t writes;bool fail; } canvas_t;
static bool write(void *context,uint16_t x,uint16_t y,uint16_t w,uint16_t h,const uint32_t *pixels) {
    canvas_t *c=context;assert(w && h && (uint32_t)x+w<=W && (uint32_t)y+h<=H);
    if(c->fail)return false;
    ++c->writes;
    for(size_t row=y;row<(size_t)y+h;++row) for(size_t col=x;col<(size_t)x+w;++col)c->pixels[row][col]=*pixels++;
    return true;
}
static bool fill(void *context,uint16_t x,uint16_t y,uint16_t w,uint16_t h,uint32_t color) {
    canvas_t *c=context;assert(w && h && (uint32_t)x+w<=W && (uint32_t)y+h<=H);
    if(c->fail)return false;
    ++c->writes;
    for(size_t row=y;row<(size_t)y+h;++row) for(size_t col=x;col<(size_t)x+w;++col)c->pixels[row][col]=color;
    return true;
}
int main(void) {
    canvas_t c={0};display_mif_t d={.context=&c,.width=W,.height=H,.write=write,.fill=fill};
    assert(display_screen(&d,7));assert(display_rect(&d,1,1,4,4,8));
    assert(c.pixels[1][1]==8 && c.pixels[2][4]==8 && c.pixels[2][2]==7);
    assert(display_frect(&d,2,2,2,2,9) && c.pixels[3][3]==9);
    assert(display_line(&d,0,0,3,2,4));
    assert(c.pixels[0][0]==4 && c.pixels[1][1]==4 && c.pixels[1][2]==4 && c.pixels[2][3]==4);
    size_t writes=c.writes;
    assert(!display_frect(&d,1,1,0,4,0));assert(!display_frect(&d,65535,0,2,1,0));
    assert(!display_line(&d,0,0,W,4,0) && c.writes==writes);
    c=(canvas_t){0};
    assert(disp_text(&d,0,0,4,5,"2 2"));assert(c.writes==3);
    bool foreground=false;
    for(size_t row=0;row<13;++row)for(size_t col=0;col<7;++col) {
        assert(c.pixels[row][col]==c.pixels[row][col+14]);assert(c.pixels[row][col+7]==5);foreground|=c.pixels[row][col]==4;
    }
    assert(foreground);
    assert(disp_text(&d,W-7,H-13,3,4,"2"));
    assert(!disp_text(&d,W-6,H-13,3,4,"2"));
    assert(!disp_text(&d,W-7,H-12,3,4,"2"));
    writes=c.writes;assert(!disp_text(&d,0,0,4,5,"2\t") && c.writes==writes);
    assert(!disp_text(&d,0,0,4,5,""));
    assert(disp_text(&d,0,0,4,5,"Привет"));
    c.fail=true;assert(!display_pixel(&d,0,0,1));assert(!disp_text(&d,0,0,1,0,"A"));
}
