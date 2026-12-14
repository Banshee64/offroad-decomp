#include "offroad_names.h"
/* __osSpSetStatus: writes SP_STATUS (0xA4040010). */
void __osSpSetStatus(int value) {
    *(volatile int *)0xA4040010 = value;
}
