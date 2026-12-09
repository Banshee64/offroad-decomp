/* kmc-flags: -g */
#include "offroad_types.h"
/* Detach the object's companion: clear the enable flag, release it, and reset any slot that still refers to it. */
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
extern void ObjRelease(u32);
void RacerDetachWheelObj(CompanionOwner *object)
{
    u32 detached = object->companion;
    s32 i;

    object->flags &= ~0x02000000u;
    ObjRelease(detached);
    object->companion = 0;
    for (i = 0; i < 4; i++) {
        if (object->slots[i].companion == detached) {
            object->slots[i].companion = 0;
            object->slots[i].sentinel = -1;
        }
    }
}
