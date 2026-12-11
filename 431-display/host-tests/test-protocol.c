#include "stdio-text-protocol/stdio-text-protocol.h"
#include "pico/stdlib.h"
#include <assert.h>
#include <string.h>
static const char *input;
int getchar_timeout_us(uint32_t timeout) { (void)timeout;return *input?(unsigned char)*input++:PICO_ERROR_TIMEOUT; }
static const command_t *read_command(const char *text,bool quoted,bool *invalid) {
    input=text;const command_t *result=NULL;bool bad=false;
    while(*input) {
        const command_t *command=quoted?stdio_text_protocol_handle_quoted(&bad):stdio_text_protocol_handle();
        if(command)result=command;
        if(bad)*invalid=true;
    }
    return result;
}
int main(void) {
    bool invalid=false;stdio_text_protocol_init();
    const command_t *c=read_command("hello 1 2 3 4\r\n",false,&invalid);
    assert(c && !c->truncated && c->argc==4 && !strcmp(c->argv[3],"4"));
    c=read_command("hello 1 2 3 4 5\n",false,&invalid);assert(c && c->truncated);
    c=read_command("disp_text 20 78 0xFFFFFF 0x245980 \"A  B\"\n",true,&invalid);
    assert(c && !invalid && !c->truncated && c->argc==5 && !strcmp(c->argv[4],"A  B"));
    c=read_command("disp_text 0 0 0xFFFFFF 0x000000 \"A\\\"B\\\\C\"\n",true,&invalid);
    assert(c && !invalid && !strcmp(c->argv[4],"A\"B\\C"));
    c=read_command("bad \"unterminated\n",true,&invalid);assert(!c && invalid);
    invalid=false;c=read_command("help\n",true,&invalid);assert(c && !invalid && !strcmp(c->name,"help"));
    char text[131];memset(text,'A',127);text[127]='\n';text[128]=0;
    c=read_command(text,true,&invalid);assert(c && !c->truncated);
    text[127]='A';text[128]='\n';text[129]=0;
    c=read_command(text,true,&invalid);assert(c && c->truncated);
    c=read_command("help\n",true,&invalid);assert(c && !c->truncated);
    c=read_command("x 1 2 3 4 5 6 7 8 9\n",true,&invalid);assert(c && c->truncated);
}
