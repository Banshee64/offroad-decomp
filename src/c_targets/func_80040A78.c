/* kmc-flags: -g */
#include "offroad_racer.h"
/* Detach the racer's wheel object: clear the attached flag, release it, and
   reset any wheel still standing on it. */
extern void ObjRelease(struct SceneObject *);
void RacerDetachWheelObj(Racer *object)
{
    struct SceneObject *detached = object->wheelObj;
    s32 i;

    object->flags &= ~0x02000000u;
    ObjRelease(detached);
    object->wheelObj = 0;
    for (i = 0; i < 4; i++) {
        if (object->wheel[i].groundObj == detached) {
            object->wheel[i].groundObj = 0;
            object->wheel[i].groundKey = -1;
        }
    }
}
