#include "edge-task/edge-task.h"
#include "systime/systime.h"
#define EMPTY_V 0.05f
#define RISE_V 2.0f
#define FULL_V 3.2f
#define FALL_V 1.3f
#define TIMEOUT_US 2000000
typedef enum { IDLE, DISCHARGE, RISE, CHARGE, FALL } edge_state_t;
static edge_state_t state;
static platform_line_mode_t line_mode;
static edge_task_callback_t callback;
static uint64_t started_us;
static uint32_t rise_us;
static void enter(edge_state_t next,bool high) { platform_line_set(line_mode,high); started_us=systime_us(); state=next; }
static void finish(bool ok,uint32_t fall_us)
{
    edge_task_callback_t done=callback;
    state=IDLE; callback=0;
    if (done) done(line_mode,ok,rise_us,fall_us);
}
bool edge_task_start(platform_line_mode_t mode,edge_task_callback_t on_done)
{ if (state!=IDLE) return false; line_mode=mode; callback=on_done; rise_us=0; enter(DISCHARGE,false); return true; }
bool edge_task_is_busy(void) { return state!=IDLE; }
void edge_task_handle(void)
{
    if (state==IDLE) return;
    uint64_t elapsed=systime_us()-started_us;
    if (elapsed>TIMEOUT_US) { finish(false,0); return; }
    float voltage=platform_voltage_read();
    switch (state) {
    case IDLE: break;
    case DISCHARGE: if (voltage<EMPTY_V) enter(RISE,true); break;
    case RISE: if (voltage>RISE_V) { rise_us=(uint32_t)elapsed; state=CHARGE; } break;
    case CHARGE: if (voltage>FULL_V) enter(FALL,false); break;
    case FALL: if (voltage<FALL_V) finish(true,(uint32_t)elapsed); break;
    }
}
