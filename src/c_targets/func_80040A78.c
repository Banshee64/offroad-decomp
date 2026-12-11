/* kmc-flags: -g */
#include "offroad_types.h"
/* Detach the racer's wheel object: clear the attached flag, release it, and
   reset any wheel still standing on it. The owner is the Racer, seen through
   the same wheel view as RacerAttachWheelObj (each RacerWheel from its
   surface word at 0x160), which retail's offsets follow. */
typedef struct {
    s32 surface; /* RacerWheel.surface */
    u32 pad04[2];
    u32 groundObj; /* RacerWheel.groundObj */
    u32 groundTri; /* RacerWheel.groundTri */
    u32 pad14;
    s32 groundKey; /* RacerWheel.groundKey */
    u8 pad1C[0x68 - 0x1C];
} WheelGroundView;
typedef struct {
    u32 flags;
    u8 pad04[0x4C - 0x04];
    u32 wheelObj; /* Racer.wheelObj */
    u8 pad50[0x160 - 0x50];
    WheelGroundView wheels[4];
} RacerWheelGroundView;
extern void ObjRelease(u32);
void RacerDetachWheelObj(RacerWheelGroundView *object)
{
    u32 detached = object->wheelObj;
    s32 i;

    object->flags &= ~0x02000000u;
    ObjRelease(detached);
    object->wheelObj = 0;
    for (i = 0; i < 4; i++) {
        if (object->wheels[i].groundObj == detached) {
            object->wheels[i].groundObj = 0;
            object->wheels[i].groundKey = -1;
        }
    }
}
