#include "offroad_types.h"

extern unsigned long long osGetTime(void);

u32 TimeGetLow32(void) {
    return (u32)osGetTime();
}
