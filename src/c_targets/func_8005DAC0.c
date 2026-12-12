#include "offroad_names.h"
extern void __osSpSetStatus(int value);

void osSpTaskYield(void) {
    __osSpSetStatus(0x400);
}
