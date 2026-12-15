/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_draw.h"

/* strcpy: copy the zero-terminated source into destination. */
void StrCopy(char *destination, const char *source)
{
    char character;

    while ((character = *source++)) {
        *destination++ = character;
    }
    *destination = 0;
}
