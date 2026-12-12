#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
extern int func_80066100(void);
extern void func_80066130(unsigned int status);

/* osSpTaskStartGo: wait for SP readiness, then clear halt/broke/signals. */
void osSpTaskStartGo(void *task)
{
    while (func_80066100()) {
    }
    func_80066130(0x125);
}

