#include "offroad_types.h"
s32 StrLen(char *source)
{
    s32 length=0;
    while(*source++) length++;
    return length;
}
