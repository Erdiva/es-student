#pragma once
#include "pico/types.h"
typedef void (*command_handler_t)(void);
struct command_t { const char *name; command_handler_t handler; };

#ifndef COMMAND_TABLE_MUTABLE
#define COMMAND_TABLE_MUTABLE 0
#endif
#if COMMAND_TABLE_MUTABLE
extern struct command_t commands[];
#else
extern const struct command_t commands[];
#endif
extern const uint command_count;
