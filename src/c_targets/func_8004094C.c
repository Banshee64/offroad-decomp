/* kmc-flags: -g */
#include "offroad_racer.h"
/* Point the four wheels' ground at the racer's wheel object and set the
   attached flag. Retail walks the wheels from their surface word (Racer
   0x160 = wheel[0].surface, base register racer + 0x160, then offsets 0,
   0xC, 0x10, 0x18), so the loop uses a view of each RacerWheel that starts
   there; &object->wheel[i] gives offsets from 0x118 instead. */
typedef struct {
    s32 surface; /* RacerWheel.surface */
    u32 surfaceFlags;
    u32 terrainFlags;
    struct SceneObject *groundObj; /* RacerWheel.groundObj */
    void *groundTri; /* RacerWheel.groundTri */
    s32 cell;
    s32 groundKey; /* RacerWheel.groundKey */
    u8 pad1C[0x68 - 0x1C];
} WheelGroundView;
void RacerAttachWheelObj(Racer *object, u32 value)
{
    s32 i;
    WheelGroundView *slot = (WheelGroundView *)&object->wheel[0].surface;
    for (i = 0; i < 4; i++) {
        struct SceneObject *companion = object->wheelObj;
        slot[i].groundTri = 0;
        slot[i].groundKey = -1;
        slot[i].surface = value;
        slot[i].groundObj = companion;
    }
    object->flags |= 0x02000000u;
}
