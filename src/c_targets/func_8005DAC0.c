#include "offroad_names.h"
extern void __osSpSetStatus(int value);

/* osSpTaskYield: ask the running SP task to yield (SP status set-signal-0). */
void osSpTaskYield(void) {
    __osSpSetStatus(0x400);
}
