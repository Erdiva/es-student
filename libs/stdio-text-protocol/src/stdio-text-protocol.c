#include "stdio-text-protocol/stdio-text-protocol.h"
#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
static char line[STDIO_TEXT_PROTOCOL_LINE_SIZE];
static uint32_t length;
static bool overflow, returned;
static command_t command;
void stdio_text_protocol_init(void) { length=0; overflow=false; returned=false; }
const command_t *stdio_text_protocol_handle(void)
{
    if (returned) { length=0; overflow=false; returned=false; }
    int symbol=getchar_timeout_us(0);
    if (symbol==PICO_ERROR_TIMEOUT) return NULL;
    if (symbol=='\r' || symbol=='\n') {
        if (length==0 && !overflow) return NULL;
        putchar('\n');
        line[length]='\0';
        memset(&command,0,sizeof(command));
        command.truncated=overflow;
        char *word=strtok(line," ");
        command.name=word;
        while (word && (word=strtok(NULL," "))!=NULL) {
            if (command.argc<STDIO_TEXT_PROTOCOL_MAX_ARGS) command.argv[command.argc++]=word;
            else command.truncated=true;
        }
        returned=true;
        return command.name || command.truncated ? &command : NULL;
    }
    if (symbol==0x08 || symbol==0x7f) {
        if (length) { --length; overflow=false; printf("\b \b"); }
        return NULL;
    }
    if (symbol>=0x20 && symbol<=0x7e) {
        if (length+1<sizeof(line)) { line[length++]=(char)symbol; putchar(symbol); }
        else overflow=true;
    }
    return NULL;
}
