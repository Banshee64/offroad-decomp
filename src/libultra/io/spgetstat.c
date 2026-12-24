/* libultra: __osSpGetStatus. One retail object (spgetstat.o in the SDK archive). */
/* module: 0x80066120 0x80066130 */
#include "offroad_names.h"
#include "offroad_os.h"

/* __osSpGetStatus: reads SP_STATUS (0xA4040010). */
u32 __osSpGetStatus(void) {
    return *(volatile u32 *)0xA4040010;
}
