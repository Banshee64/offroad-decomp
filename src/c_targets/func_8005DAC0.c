#include "offroad_names.h"
#include "offroad_os.h"

/* osSpTaskYield: ask the running SP task to yield (SP status set-signal-0). */
void osSpTaskYield(void) {
    __osSpSetStatus(0x400);
}
