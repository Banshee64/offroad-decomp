/* libultra: osSpTaskYield. One retail object (sptaskyield.o in the SDK archive). */
/* module: 0x8005DAC0 0x8005DAE0 */
#include "offroad_names.h"
#include "offroad_os.h"

/* osSpTaskYield: ask the running SP task to yield (SP status set-signal-0). */
void osSpTaskYield(void) {
    __osSpSetStatus(0x400);
}
