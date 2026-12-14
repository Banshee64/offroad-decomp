#include "offroad_names.h"
/* __osSpGetStatus: reads SP_STATUS (0xA4040010). */
int __osSpGetStatus(void) {
    return *(volatile int *)0xA4040010;
}
