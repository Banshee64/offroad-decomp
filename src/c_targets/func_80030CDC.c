/* kmc-flags: -g */
#include "offroad_types.h"

void func_80030CDC(char *destination, char *source)
{
    char c;

    while ((c = *source++)) {
        *destination++ = c;
    }
    *destination = 0;
}
