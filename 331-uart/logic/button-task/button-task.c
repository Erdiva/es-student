#include "button-task/button-task.h"
#include "platform/platform.h"
#include "systime/systime.h"
#define DEBOUNCE_MS (20000 / 1000)
typedef enum { RELEASED, PRESS_FILTER, PRESSED, RELEASE_FILTER } button_state_t;
static button_state_t button_state;
static button_task_callback_t callback;
static uint64_t changed_ms;
static uint32_t presses;
static bool stable;
void button_task_init(button_task_callback_t on_press) { callback=on_press; button_state=RELEASED; presses=0; stable=false; }
void button_task_handle(void)
{
    bool pressed=platform_button_read();
    uint64_t now=systime_ms();
    switch (button_state) {
    case RELEASED:
        if (pressed) { changed_ms=now; button_state=PRESS_FILTER; } break;
    case PRESS_FILTER:
        if (!pressed) button_state=RELEASED;
        else if (now-changed_ms>=DEBOUNCE_MS) {
            stable=true; ++presses; button_state=PRESSED;
            if (callback) callback();
        }
        break;
    case PRESSED:
        if (!pressed) { changed_ms=now; button_state=RELEASE_FILTER; } break;
    case RELEASE_FILTER:
        if (pressed) button_state=PRESSED;
        else if (now-changed_ms>=DEBOUNCE_MS) { stable=false; button_state=RELEASED; }
        break;
    }
}
bool button_task_is_pressed(void) { return stable; }
uint32_t button_task_get_press_count(void) { return presses; }
