/* kmc-flags: -g */
#include "offroad_types.h"
void StrCopyN(char *destination, char *source, u32 count)
{
    char c;

    while (count--) {
        if ((c = *source++) == 0) break;
        *destination++ = c;
    }
    *destination = 0;
}
