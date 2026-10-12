#include "offroad_scheduler_matching.h"
extern u32 D_800839A0, *D_800839A4;
extern s32 func_8004EBF0(u32, u32, u32, u32);
s32 func_8004E060(u32 index, u32 destination, u32 length)
{
    u32 *entry, available;
    SCHEDULER_RESULT(s32, result);
    if (index > D_800839A0) result = -1;
    else {
        if (!destination) destination = D_800839A4[index * 4 + 2];
        entry = (u32 *)((index << 4) + (unsigned long)D_800839A4);
        available = entry[1] - entry[0];
        if (length > available) length = available;
        result = entry[3] & 1;
        /* Retail rounds after clamping, including a possible one-byte overrun of available. */
        length += length & 1;
        if (!result) result = func_8004EBF0(entry[0], destination, length, 6);
    }
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
