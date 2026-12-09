/* kmc-flags: -g */
#include "offroad_types.h"
/* Initialize four 0x68-byte slots and enable the companion flag. */
typedef struct {
    u32 value;
    u32 pad04[2];
    u32 companion;
    u32 zero;
    u32 pad14;
    s32 sentinel;
    u8 pad1C[0x68 - 0x1C];
} CompanionSlot;
typedef struct {
    u32 flags;
    u8 pad04[0x4C - 0x04];
    u32 companion;
    u8 pad50[0x160 - 0x50];
    CompanionSlot slots[4];
} CompanionOwner;
void RacerAttachWheelObj(CompanionOwner *object, u32 value)
{
    s32 i;
    CompanionSlot *slot = object->slots;
    for (i = 0; i < 4; i++) {
        u32 companion = object->companion;
        slot[i].zero = 0;
        slot[i].sentinel = -1;
        slot[i].value = value;
        slot[i].companion = companion;
    }
    object->flags |= 0x02000000u;
}
