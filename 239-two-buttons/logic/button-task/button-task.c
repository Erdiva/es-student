#include "button-task/button-task.h"
#include "systime/systime.h"
#define DEBOUNCE_MS (20000 / 1000)
#define LONG_PRESS_MS 1000
typedef enum { RELEASED, PRESS_FILTER, PRESSED, RELEASE_FILTER } button_state_t;
typedef struct { button_state_t state; bool stable; uint64_t changed_ms; uint32_t presses; button_task_callback_t callback, long_callback; uint64_t pressed_ms; bool long_sent; } button_t;
static button_t buttons[PLATFORM_BUTTON_COUNT];
void button_task_init(platform_button_t id, button_task_callback_t on_press, button_task_callback_t on_long_press)
{ if (id<PLATFORM_BUTTON_COUNT) buttons[id]=(button_t){.callback=on_press,.long_callback=on_long_press}; }
static void handle_button(platform_button_t id)
{
    button_t *b=&buttons[id];
    bool pressed=platform_button_read(id);
    uint64_t now=systime_ms();
    switch (b->state) {
    case RELEASED: if (pressed) { b->changed_ms=now; b->state=PRESS_FILTER; } break;
    case PRESS_FILTER:
        if (!pressed) b->state=RELEASED;
        else if (now-b->changed_ms>=DEBOUNCE_MS) { b->stable=true; ++b->presses; b->state=PRESSED; b->pressed_ms=now; b->long_sent=false; if (!b->long_callback && b->callback) b->callback(); }
        break;
    case PRESSED:
        if (pressed && b->long_callback && !b->long_sent && now-b->pressed_ms>=LONG_PRESS_MS) { b->long_sent=true; b->long_callback(); }
        if (!pressed) { b->changed_ms=now; b->state=RELEASE_FILTER; } break;
    case RELEASE_FILTER:
        if (pressed) b->state=PRESSED;
        else if (now-b->changed_ms>=DEBOUNCE_MS) { b->stable=false; b->state=RELEASED; if (b->long_callback && !b->long_sent && b->callback) b->callback(); }
        break;
    }
}
void button_task_handle(void) { for (uint32_t id=0; id<PLATFORM_BUTTON_COUNT; ++id) handle_button((platform_button_t)id); }
bool button_task_is_pressed(platform_button_t id) { return id<PLATFORM_BUTTON_COUNT && buttons[id].stable; }
uint32_t button_task_get_press_count(platform_button_t id) { return id<PLATFORM_BUTTON_COUNT ? buttons[id].presses:0; }
