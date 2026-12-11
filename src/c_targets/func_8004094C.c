/* kmc-flags: -g */
#include "offroad_types.h"
/* Point the four wheels' ground at the racer's wheel object and set the
   attached flag. The owner is the Racer; retail walks the wheels from their
   surface word (Racer 0x160 = wheel[0].surface), so this file keeps a view
   of each RacerWheel that starts there (the shared Racer's wheel[] base at
   0x118 gives different offsets). */
typedef struct {
    s32 surface; /* RacerWheel.surface */
    u32 pad04[2];
    u32 groundObj; /* RacerWheel.groundObj */
    u32 groundTri; /* RacerWheel.groundTri */
    u32 cell;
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
void RacerAttachWheelObj(RacerWheelGroundView *object, u32 value)
{
    s32 i;
    WheelGroundView *slot = object->wheels;
    for (i = 0; i < 4; i++) {
        u32 companion = object->wheelObj;
        slot[i].groundTri = 0;
        slot[i].groundKey = -1;
        slot[i].surface = value;
        slot[i].groundObj = companion;
    }
    object->flags |= 0x02000000u;
}
