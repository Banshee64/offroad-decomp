#include "offroad_scheduler_matching.h"

int func_80011A1C(u32 changed, u32 current, u32 mask) {
    int result = 0;
    if (changed & mask) result = (current & mask) == mask;
    return result;
}
