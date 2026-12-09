/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u32 flags;
    u8 unk4[0x2BC - 0x4];
    s32 timer2BC;
    u8 unk2C0[0x2C8 - 0x2C0];
    s32 unk2C8;
} Record80103BF0;

/* Unless the record is flagged 8, mark it 0x10000000 once word 0x2C8 is
   positive and report whether its 0x2BC timer has run out. */
s32 RacerRequestNitro(Record80103BF0 *r)
{
    if (r->flags & 8) {
        return 0;
    }
    if (r->unk2C8 <= 0) {
        return 0;
    }
    r->flags |= 0x10000000;
    return r->timer2BC == 0;
}
