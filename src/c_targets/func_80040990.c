/* kmc-flags: -g */
/* Wheel-object upkeep: while a wheel standing on the racer's wheel object
 * has flags bit 31 set, copy the parent's position and angles to it;
 * otherwise clear the attached flag, release it and clear the wheels'
 * references to it. */
#include "offroad_scene.h"

extern void ObjRelease(SceneObject *);
void RacerUpdateWheelObj(Racer *racer)
{
    SceneObject *companion = racer->wheelObj;
    SceneObject *parent = (SceneObject *)companion->slot;
    s32 i;
    for (i = 0; i < 4; i++) {
        if (racer->wheel[i].groundObj == companion && (racer->wheel[i].flags & 0x80000000)) {
            companion->pos.x = parent->pos.x;
            companion->pos.y = parent->pos.y;
            companion->pos.z = parent->pos.z;
            companion->angle[0] = parent->angle[0];
            companion->angle[1] = parent->angle[1];
            companion->angle[2] = parent->angle[2];
            return;
        }
    }
    racer->flags &= 0xFDFFFFFF;
    ObjRelease(companion);
    racer->wheelObj = 0;
    for (i = 0; i < 4; i++) {
        if (racer->wheel[i].groundObj == companion) {
            racer->wheel[i].groundObj = 0;
            racer->wheel[i].groundKey = -1;
        }
    }
}
