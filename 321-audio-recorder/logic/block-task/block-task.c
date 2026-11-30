#include "block-task/block-task.h"
#include "platform/platform.h"
static block_task_callback_t callback;
static uint32_t count;
bool block_task_start(uint32_t n, block_task_callback_t on_block)
{
    if (callback || !on_block || !platform_block_start(n)) return false;
    count=n; callback=on_block; return true;
}
void block_task_handle(void)
{
    if (!callback || !platform_block_done()) return;
    block_task_callback_t ready=callback; callback=0;
    ready(platform_block_samples(),count,platform_block_time_us());
}
