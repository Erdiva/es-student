#include "telemetry-task/telemetry-task.h"
#include "platform/platform.h"
#include "systime/systime.h"
static telemetry_state_t state;
static uint32_t period_ms;
static uint64_t last_us;
static bool first;
static telemetry_task_callback_t callback;
void telemetry_task_init(telemetry_task_callback_t on_record) { callback=on_record; state=TELEMETRY_STATE_IDLE; period_ms=100; }
bool telemetry_task_start(uint32_t ms)
{
    if (ms<10) return false;
    period_ms=ms; first=true; state=TELEMETRY_STATE_RUN; return true;
}
void telemetry_task_stop(void) { state=TELEMETRY_STATE_IDLE; }
void telemetry_task_handle(void)
{
    if (state!=TELEMETRY_STATE_RUN) return;
    if (first || systime_period_elapsed(&last_us,(uint64_t)period_ms*1000u)) {
        if (first) { last_us=systime_us(); first=false; }
        telemetry_record_t record={systime_us(),platform_voltage_read(),platform_temp_read()};
        if (callback) callback(&record);
    }
}
telemetry_state_t telemetry_task_get_state(void) { return state; }
uint32_t telemetry_task_get_period_ms(void) { return period_ms; }
