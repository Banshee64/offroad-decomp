/* kmc-flags: -g */
#include "offroad_types.h"
/* Copy at most count characters of source into destination (stops at the
 * terminator) and terminate it. */
void StrCopyN(char *destination, char *source, u32 count)
{
    char character;

    while (count--) {
        if ((character = *source++) == 0) break;
        *destination++ = character;
    }
    *destination = 0;
}
