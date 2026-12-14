/* kmc-flags: -g */
/* Thread for a piece of debris thrown up by a collision: it spins and
   falls onto the collision grid, bounces off the ground with a sound
   (each bounce keeps 0.75 of its speed) and ends once a bounce is too
   weak. Same shape as ObjHopTask/ObjBounceRun: the scratch float f is
   address-taken (sp+0x18), the bounce factor is read through a pointer
   (here the reused p) and d carries the ground sum and the bounce. */
#include "offroad_collision.h"
#include "offroad_object.h"

extern void SoundPlayAtObject(s32, SceneObject *, s32);
extern s32 MathAngleFromFloat(float *);
extern float CollGroundHeightSkip(float, float, s32 *, void *, TrackItem **, s32 *);
extern s32 ObjFindTaggedInList(TrackItem *, s32, s32, s32);
extern void TaskWait(s32, s32);
extern void TaskExit(void);
extern float *ObjBoxLowestCorner(SceneObject *);
extern float gGravity;
extern s32 gObjFlagHasTask;
extern s32 *gSectionObjCounts;
extern s32 gCollHitCellIndex[];
extern s32 gFrameTicks;
extern ObjBounceCtx *gCurrentTask;

extern RacerVec3 gObjLowCorner;
extern RacerVec3 gObjGroundNormal;

void ObjDebrisTask(void)
{
    ObjBounceCtx *self;
    SceneObject *obj;
    float f;
    float dt;
    float d;
    float x;
    float z;
    float *pos;
    float *p;
    s32 hi;
    s32 id;
    s32 n;

    self = gCurrentTask;
    obj = self->obj;
    id = *(u16 *)&obj->tag;
    obj->task = (SceneTask *)self;
    obj->flags |= 0x20000;
    hi = id;
    id &= 0xFF;
    self->cell = id;
    hi &= 0xFF00;
    self->tri = 0;
    self->pos = 0;
    self->surface = -1;
    self->ground = 1.1754942e-38f;
    self->prevDepth = 0;
    self->depthDelta = 0;
    f = -self->vel[1] * 0.2f;
    self->bounce.factor = f;
fall:
    dt = gFrameTicks;
    f = dt * self->spin[0];
    obj->angle[0] += MathAngleFromFloat(&f);
    f = dt * self->spin[1];
    obj->angle[1] += MathAngleFromFloat(&f);
    f = dt * self->spin[2];
    obj->angle[2] += MathAngleFromFloat(&f);
    obj->pos.x += dt * self->vel[0];
    f = dt * self->vel[1];
    obj->pos.y += f;
    f = dt * -gGravity;
    self->vel[1] += f;
    dt *= self->vel[2];
    obj->pos.z += dt;
    self->pos = pos = ObjBoxLowestCorner(obj);
    gObjLowCorner.x = pos[0];
    gObjLowCorner.y = pos[1];
    gObjLowCorner.z = pos[2];
    gSectionObjCounts[self->cell]--;
    f = CollGroundHeightSkip(obj->pos.x, obj->pos.z, &self->cell, &gObjGroundNormal, &self->tri, &self->surface);
    if (f != 1.1754942e-38f) {
        self->ground = f;
        obj->slot = ObjFindTaggedInList(self->tri, gCollHitCellIndex[0], self->cell, obj->slot);
    } else {
        self->tri = 0;
        self->surface = -1;
    }
    id = self->cell;
    gSectionObjCounts[id]++;
    id |= hi;
    id <<= 16;
    id |= 0x8000;
    obj->tag = id;
    n = (s32)self->tri;
    if (n < 0) {
        obj->progress = ((TrackItem *)n)->progress;
    }
    if (self->ground == 1.1754942e-38f) {
        self->ground = 1e-05f;
    }
    f = self->ground;
    d = gObjLowCorner.y + obj->pos.y;
    f = f - d;
    if (!(f >= 0.0f)) {
next:
        TaskWait(0, 1);
        goto fall;
    }
    f = f + obj->pos.y;
    obj->pos.y = f;
    if (self->vel[1] >= 0.0f) {
        goto next;
    }
    if (self->sound > 0) {
        SoundPlayAtObject(self->sound, obj, self->volume);
    }
    self->volume -= 16;
    if (self->volume < 32) {
        self->volume = 32;
    }
    x = self->vel[0] * 0.75f;
    f = x;
    z = self->vel[2] * 0.75f;
    f = z;
    p = &self->bounce.factor;
    d = *p * 0.75f;
    *p = d;
    self->vel[1] = d;
    d += d;
    self->vel[0] = x;
    self->vel[2] = z;
    if (gGravity < d) {
        goto next;
    }
    obj->task = 0;
    obj->flags &= ~0x20000;
    obj->flags &= ~gObjFlagHasTask;
    TaskExit();
}
