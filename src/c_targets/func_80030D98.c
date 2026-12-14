#include "offroad_types.h"
/* strlen: number of characters before the terminator. */
s32 StrLen(char *source)
{
    s32 length=0;
    while(*source++) length++;
    return length;
}
