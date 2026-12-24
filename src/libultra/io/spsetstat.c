/* libultra: __osSpSetStatus. One retail object (spsetstat.o in the SDK archive). */
/* module: 0x80066130 0x80066140 */
#include "offroad_names.h"
#include "offroad_os.h"

/* __osSpSetStatus: writes SP_STATUS (0xA4040010). */
void __osSpSetStatus(u32 value) {
    *(volatile u32 *)0xA4040010 = value;
}
