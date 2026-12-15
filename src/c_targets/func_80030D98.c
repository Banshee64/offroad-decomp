#include "offroad_types.h"
#include "offroad_draw.h"
/* strlen: number of characters before the terminator. */
s32 StrLen(const char *source)
{
    s32 length=0;
    while(*source++) length++;
    return length;
}
