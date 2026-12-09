/* kmc-flags: -g */
/* Retain a referenced companion while an associated slot is active; otherwise
 * release it and clear all matching slot references. */
#include "offroad_types.h"

typedef struct SceneObj SceneObj;
struct SceneObj {
    u8 pad0[0x8];
    SceneObj *parent;
    u8 padC[0x24];
    float pos[3];
    u32 angle[3];
};

typedef struct {
    u32 flags;
    u8 pad4[0x50];
    SceneObj *groundObj;
    u8 pad58[0x8];
    s32 unk60;
    u8 pad64[0x4];
} Wheel; /* 0x68 bytes */

typedef struct {
    u32 flags;
    u8 pad4[0x48];
    SceneObj *wheelObj;
    u8 pad50[0xC8];
    Wheel wheels[4];
} Racer;

extern void ObjRelease(SceneObj *);
void RacerUpdateWheelObj(Racer *racer)
{
    SceneObj *companion = racer->wheelObj;
    SceneObj *parent = companion->parent;
    s32 i;
    for (i = 0; i < 4; i++) {
        if (racer->wheels[i].groundObj == companion && (racer->wheels[i].flags & 0x80000000)) {
            companion->pos[0] = parent->pos[0];
            companion->pos[1] = parent->pos[1];
            companion->pos[2] = parent->pos[2];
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
        if (racer->wheels[i].groundObj == companion) {
            racer->wheels[i].groundObj = 0;
            racer->wheels[i].unk60 = -1;
        }
    }
}
