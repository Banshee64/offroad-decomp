/* kmc-flags: -g */
/* Thread that drops an object (mode 0: half bounce, else 0.75) onto the
   collision grid: it spins and falls, hands a lost triangle to
   ObjRailBounce, bounces off the ground with a sound, and once it settles
   (mode != 1) slides to rest along gObjGroundNormal. The scratch float f is
   address-taken (sp+0x18) and every assignment to it is stored. As in
   ObjHopTask the ground and bounce fields are read through pointers,
   which keeps those loads after the stores to f; k carries the
   gCollHitCellIndex value and then the lost triangle, t the ground value and the
   landing height, and each `x = ...; x *= scale;` sits on two lines. */
#include "offroad_collision.h"
#include "offroad_object.h"

extern void SoundPlayAtObject(s32, SceneObject *, s32);
extern s32 MathAngleFromFloat(float *);
extern float CollGroundHeight(float, float, s32 *, void *, TrackItem **, s32 *);
extern s32 ObjFindTaggedInList(TrackItem *, s32, s32, s32);
extern float CollSectionItemsHeight(float, float, s32 *, void *, void *);
extern void TaskWait(s32, s32);
extern void TaskExit(void);
extern float *ObjBoxLowestCorner(SceneObject *);
extern float ObjBoxTopY(void);
extern s32 ObjSettleSpin(SceneObject *, ObjBounceCtx *);
extern void ObjRailBounce(TrackItem *, SceneObject *, ObjBounceCtx *);
extern float gGravity;
extern s32 gObjFlagHasTask;
extern s32 *gSectionObjCounts;
extern s32 D_800959A8; /* only passed as a fifth argument that CollSectionItemsHeight (four parameters) ignores */
extern RacerVec3 gBounceGroundNormal;
extern s32 gCollHitCellIndex[];
extern s32 gFrameTicks;
extern TrackSection *gTrackSections;
extern ObjBounceCtx *gCurrentTask;

extern RacerVec3 gObjLowCorner;
extern RacerVec3 gObjGroundNormal;

void ObjBounceRun(s32 mode)
{
    ObjBounceCtx *self;
    SceneObject *obj;
    float f;
    float dt;
    float d;
    float scale;
    float x;
    float z;
    float t;
    float *pos;
    float *groundPtr;
    float *bounce;
    s32 hi;
    s32 id;
    s32 n;
    s32 k;
    s32 cell;
    s32 slot;

    scale = 0.75f;
    if (mode == 0) {
        scale = 0.5f;
    }
    self = gCurrentTask;
    obj = self->obj;
    hi = *(u16 *)&obj->tag;
    obj->task = (SceneTask *)self;
    obj->flags |= 0x20000;
    id = hi & 0xFF;
    self->cell = id;
    hi &= 0xFF00;
    self->tri = 0;
    self->pos = 0;
    self->surface = -1;
    self->ground = 1.1754942e-38f;
    self->prevDepth = 0;
    self->depthDelta = 0;
    self->bounce.factor = self->vel[1];
fall:
    dt = gFrameTicks;
    f = dt * self->spin[0];
    obj->angle[0] += MathAngleFromFloat(&f);
    f = dt * self->spin[1];
    obj->angle[1] += MathAngleFromFloat(&f);
    f = dt * self->spin[2];
    obj->angle[2] += MathAngleFromFloat(&f);
    obj->pos.x += dt * self->vel[0];
    obj->pos.y += dt * self->vel[1];
    self->vel[1] += dt * -gGravity;
    dt *= self->vel[2];
    obj->pos.z += dt;
    self->pos = pos = ObjBoxLowestCorner(obj);
    gObjLowCorner.x = pos[0];
    gObjLowCorner.y = pos[1];
    gObjLowCorner.z = pos[2];
    gSectionObjCounts[self->cell]--;
    f = CollGroundHeight(obj->pos.x, obj->pos.z, &self->cell, &gObjGroundNormal, &self->tri, &self->surface);
    k = gCollHitCellIndex[0];
    slot = obj->slot;
    cell = self->cell;
    if (f != 1.1754942e-38f) {
        self->ground = f;
        obj->slot = ObjFindTaggedInList(self->tri, k, cell, slot);
    } else {
        k = (s32)self->tri;
        self->tri = 0;
        self->surface = -1;
        if (k != 0) {
            ObjRailBounce((TrackItem *)k, obj, self);
            if (((gTrackSections[self->cell].flags >> 1) & 1) & (mode == 0)) {
                if (self->sound > 0) {
                    SoundPlayAtObject(self->sound, obj, self->volume);
                }
            }
        }
    }
    id = self->cell;
    gSectionObjCounts[id]++;
    id |= hi;
    id <<= 16;
    id |= 0x8000;
    obj->tag = id;
    if (self->tri != 0) {
        obj->progress = self->tri->progress;
    }
    if (self->ground == 1.1754942e-38f) {
        self->ground = 1e-05f;
    }
    f = self->ground;
    d = gObjLowCorner.y + obj->pos.y;
    f = f - d;
    if (!(f >= 0.0f)) {
        f = f + obj->pos.y;
        groundPtr = &self->ground;
        t = *groundPtr;
        f = f - t;
        d = f;
        if (gTrackSections[self->cell].flags & 2) {
            d -= self->prevDepth;
            self->prevDepth = f;
            self->depthDelta = d;
            if (!(d < 0.0f)) {
                f = CollSectionItemsHeight(obj->pos.x, obj->pos.z, &self->cell, &gBounceGroundNormal, &D_800959A8);
                if (f != 1.1754942e-38f) {
                    t = ObjBoxTopY() + obj->pos.y;
                    if (!(t < f)) {
                        f = gBounceGroundNormal.y;
                        f = f * self->vel[1];
                        self->vel[1] = f;
                        d = gFrameTicks;
                        f = f * d;
                        f = f + obj->pos.y;
                        obj->pos.y = f;
                        if (self->sound > 0) {
                            SoundPlayAtObject(self->sound, obj, self->volume);
                        }
                    }
                }
            }
        }
next:
        TaskWait(0, 1);
        goto fall;
    }
    f = f + obj->pos.y;
    obj->pos.y = f;
    d = self->vel[1];
    if (d >= 0.0f) {
        goto next;
    }
    if (self->sound > 0) {
        SoundPlayAtObject(self->sound, obj, self->volume);
    }
    self->volume -= 16;
    if (self->volume < 32) {
        self->volume = 32;
    }
    x = self->vel[0];
    x *= scale;
    f = x;
    z = self->vel[2];
    z *= scale;
    f = z;
    bounce = &self->bounce.factor;
    d = *bounce;
    d *= scale;
    *bounce = d;
    self->vel[0] = x;
    self->vel[2] = z;
    self->vel[1] = d;
    d *= 0.5f;
    if (gGravity < d) {
        goto next;
    }
    if (mode != 1) {
        self->bounce.settleTicks = 18;
        self->vel[0] = gObjGroundNormal.x;
        self->vel[1] = gObjGroundNormal.y;
        self->vel[2] = gObjGroundNormal.z;
        n = ObjSettleSpin(obj, self);
        do {
            TaskWait(0, 1);
            dt = gFrameTicks;
            n -= gFrameTicks;
            if (n < 0) {
                dt += n;
            }
            f = dt * self->spin[0];
            obj->angle[0] += MathAngleFromFloat(&f);
            f = dt * self->spin[1];
            obj->angle[1] += MathAngleFromFloat(&f);
            f = dt * self->spin[2];
            obj->angle[2] += MathAngleFromFloat(&f);
            f = ObjBoxLowestCorner(obj)[1];
            f = f + obj->pos.y;
            groundPtr = &self->ground;
            f = *groundPtr - f;
            f = f + obj->pos.y;
            obj->pos.y = f;
        } while (n > 0);
    }
    obj->task = 0;
    obj->flags &= ~0x20000;
    obj->flags &= ~gObjFlagHasTask;
    TaskExit();
}
