#include "stream-task/stream-task.h"
#include "platform/platform.h"
static stream_state_t state;
static uint8_t stream_bits;
static uint32_t frames,samples;
static stream_task_callback_t callback;
_Static_assert(sizeof(stream_header_t)==6,"stream header must be exactly six bytes");
void stream_task_init(stream_task_callback_t on_frame) { callback=on_frame; state=STREAM_STATE_IDLE; }
bool stream_task_start(uint8_t bits)
{
    if (state==STREAM_STATE_RUN || !platform_stream_start(bits)) return false;
    frames=0; samples=0; stream_bits=bits; state=STREAM_STATE_RUN; return true;
}
void stream_task_stop(void) { platform_stream_stop(); state=STREAM_STATE_IDLE; }
void stream_task_handle(void)
{
    if (state!=STREAM_STATE_RUN) return;
    uint32_t count;
    const uint8_t *data=platform_stream_next(&count);
    if (!data) return;
    stream_header_t header={STREAM_SYNC_WORD,(uint16_t)frames,(uint16_t)count};
    if (callback) callback(&header,data,count*(stream_bits/8));
    platform_stream_release(); ++frames; samples+=count;
}
stream_state_t stream_task_get_state(void) { return state; }
uint8_t stream_task_get_bits(void) { return stream_bits; }
uint32_t stream_task_get_frames(void) { return frames; }
uint32_t stream_task_get_samples(void) { return samples; }
uint32_t stream_task_get_overruns(void) { return platform_stream_overruns(); }
