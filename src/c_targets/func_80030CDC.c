/* kmc-flags: -g */
#include "offroad_types.h"

void StrCopy(char *destination, char *source)
{
    char c;

    while ((c = *source++)) {
        *destination++ = c;
    }
    *destination = 0;
}
