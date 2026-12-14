/* kmc-flags: -g */
#include "offroad_types.h"

/* strcat: append source to the end of destination. */
void StrCat(char *destination, char *source)
{
    char character;

    while (*destination) destination++;
    while ((character = *source++) != 0) {
        *destination++ = character;
    }
    *destination = 0;
}
