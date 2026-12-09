/* kmc-flags: -g */
#include "offroad_types.h"

/* Set flag 0x01000000 in word 0 when the floats at 0x20/0x24/0x28 all exceed 0.95. */
void RacerCheckFullInput(u32 *record)
{
    float *value = (float *)record;

    if (value[8] > 0.95f && value[9] > 0.95f && value[10] > 0.95f) {
        record[0] |= 0x01000000;
    }
}
