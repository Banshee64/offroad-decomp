#include "offroad_scheduler_matching.h"

/* 1 when a button in mask changed this frame and every button of mask is now held. */
int PadComboPressed(u32 changed, u32 current, u32 mask) {
    int result = 0;
    if (changed & mask) result = (current & mask) == mask;
    return result;
}
