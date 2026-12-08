#include "api/api.h"
#include "platform/platform.h"
#include "stdio-text-protocol/stdio-text-protocol.h"
void logic_handle(void);
int main(void) {
    platform_init();
    stdio_text_protocol_init();
    while (1) {
        const command_t *command=stdio_text_protocol_handle();
        if (command) api_handle(command);
        logic_handle();
    }
}
