/* kmc-flags: -g */
#include "offroad_types.h"

/* strcat: append source to the end of destination. */
void StrCat(char *destination, char *source)
{
    char c;

    while (*destination) destination++;
    while ((c = *source++) != 0) {
        *destination++ = c;
    }
    *destination = 0;
}
