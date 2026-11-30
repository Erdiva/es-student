#include "pi-task/pi-task.h"
#include "systime/systime.h"
// At 585 cycles/term, 32 terms need about 150 us at 125 MHz: below 0.5 ms.
#define PI_TERMS_PER_CALL 32
static pi_state_t state;
static uint32_t requested, index;
static double sum, sign, result;
static uint64_t started_us, spent_ms;
void pi_task_init(void) { state=PI_NOT_STARTED; }
bool pi_task_start(uint32_t terms)
{
    if (state==PI_RUNNING || terms==0) return false;
    requested=terms; index=0; sum=0.0; sign=1.0;
    started_us=systime_us(); state=PI_RUNNING;
    return true;
}
void pi_task_handle(void)
{
    if (state!=PI_RUNNING) return;
    uint32_t remaining=requested-index;
    uint32_t batch=remaining<PI_TERMS_PER_CALL ? remaining : PI_TERMS_PER_CALL;
    for (uint32_t n=0; n<batch; ++n) {
        sum += sign/(2.0*(double)index+1.0); sign=-sign; ++index;
    }
    if (index==requested) { result=sum*4.0; spent_ms=(systime_us()-started_us)/1000; state=PI_READY; }
}
pi_state_t pi_task_state(void) { return state; }
double pi_task_get_result(void) { return result; }
uint64_t pi_task_time_ms(void) { return spent_ms; }
