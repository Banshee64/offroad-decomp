#include "offroad_names.h"
#include "offroad_os.h"
/* __osSpGetStatus: reads SP_STATUS (0xA4040010). */
u32 __osSpGetStatus(void) {
    return *(volatile u32 *)0xA4040010;
}
