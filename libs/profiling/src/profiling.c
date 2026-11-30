#include "profiling/profiling.h"
#include "systime/systime.h"
#include <stddef.h>
typedef struct { const char *name; uint64_t start_us, count, sum_us; uint32_t max_us; } stopwatch_t;
static stopwatch_t watches[PROFILING_STOPWATCH_COUNT];
void profiling_stopwatch_init(uint32_t id, const char *name)
{
    if (id<PROFILING_STOPWATCH_COUNT) watches[id]=(stopwatch_t){.name=name};
}
#if PROFILING_ENABLED
void profiling_start(uint32_t id) { if (id<PROFILING_STOPWATCH_COUNT) watches[id].start_us=systime_us(); }
void profiling_stop(uint32_t id)
{
    if (id>=PROFILING_STOPWATCH_COUNT || !watches[id].name) return;
    stopwatch_t *watch=&watches[id];
    uint64_t duration=systime_us()-watch->start_us;
    ++watch->count; watch->sum_us+=duration;
    if (duration>watch->max_us) watch->max_us=(uint32_t)duration;
}
#endif
bool profiling_get(uint32_t id, profiling_result_t *result)
{
    if (id>=PROFILING_STOPWATCH_COUNT || !watches[id].name || !result) return false;
    stopwatch_t *w=&watches[id];
    *result=(profiling_result_t){w->name,w->count,w->count ? (double)w->sum_us/w->count : 0.0,w->max_us};
    return true;
}
void profiling_reset(void)
{
    for (uint32_t i=0; i<PROFILING_STOPWATCH_COUNT; ++i) { watches[i].count=0; watches[i].sum_us=0; watches[i].max_us=0; }
}
