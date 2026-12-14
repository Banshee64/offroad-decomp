/* kmc-flags: -g */
#include "offroad_racer.h"
/* Detach the racer's wheel object: clear the attached flag, release it, and
   reset any wheel still standing on it. */
extern void ObjRelease(struct SceneObject *);
void RacerDetachWheelObj(Racer *racer)
{
    struct SceneObject *detached = racer->wheelObj;
    s32 i;

    racer->flags &= ~0x02000000u;
    ObjRelease(detached);
    racer->wheelObj = 0;
    for (i = 0; i < 4; i++) {
        if (racer->wheel[i].groundObj == detached) {
            racer->wheel[i].groundObj = 0;
            racer->wheel[i].groundKey = -1;
        }
    }
}
