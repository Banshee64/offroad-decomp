#include "offroad_names.h"
#include "offroad_os.h"
/* __osSpSetStatus: writes SP_STATUS (0xA4040010). */
void __osSpSetStatus(u32 value) {
    *(volatile u32 *)0xA4040010 = value;
}
