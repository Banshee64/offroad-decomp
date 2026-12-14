/* kmc-flags: -g */
/* Thread for a tumbling object: it spins and falls (1.5x gravity) onto the
   collision grid, bounces with a sound (0.7 of its speed, spin reversed
   when it lands steeply tilted) and, once a bounce is weak, rocks itself
   flat on the ground over seven settle rounds. */
/* Object-thread template plus a tilt test (a three-term dot product of
 * gObjGroundNormal with column 1 of gObjRotMtx) and a settle loop.
 * Forms with retail evidence:
 * - Term 1 is `*q * *p++` (retail ties the product to the q value); term 3
 *   goes into k2, and the settle block reuses k2 for the z conversion, so k2
 *   inherits dt's f2 preference and z2/x2 take f2/f8 as in retail.
 * - Term 3 is written `*q` / `* *p++` over two lines: under -g the line
 *   note keeps sched1 from moving the p load ahead, giving retail's
 *   matrix-value-first load order.
 * - `q` is reused for `&x` in the settle block (same-type reuse, like k2).
 *   Without the extra references q stays block-local and local-alloc ranks
 *   it above p, swapping the two pointers (v0/v1); retail's p in v0 needs q
 *   to be a global pseudo. Found by a clean-weight permuter run (pass 52).
 * Semtested in passes 43-45 (dot block + settle, 5,000 seeds identical). */
#include "offroad_collision.h"
#include "offroad_object.h"

extern void SoundPlayAtObject(s32, SceneObject *, s32);
extern s32 MathAngleFromFloat(float *);
extern float CollGroundHeightSkip(float, float, s32 *, void *, TrackItem **, s32 *);
extern s32 ObjFindTaggedInList(TrackItem *, s32, s32, s32);
extern void TaskWait(s32, s32);
extern void TaskExit(void);
extern float *ObjBoxLowestCorner(SceneObject *);
extern void ObjGroundTiltAngles(SceneObject *, ObjTumbleCtx *, float *, float *);
extern void ObjSpinBoost(ObjTumbleCtx *, float);
extern float gGravity;
extern s32 gObjFlagHasTask;
extern s32 *gSectionObjCounts;
extern s32 gCollHitCellIndex[];
extern s32 gFrameTicks;
extern float gObjRotMtx[3][4];
extern ObjTumbleCtx *gCurrentTask;

extern RacerVec3 gObjLowCorner;
extern RacerVec3 gObjGroundNormal;

void ObjTumbleTask(void)
{
    ObjTumbleCtx *self;
    SceneObject *obj;
    float f;
    float x;
    float z;
    float dt;
    float d;
    float *pos;
    float *groundPtr;
    float *bounce;
    float *p;
    float *q;
    float k2;
    s32 hi;
    s32 id;
    s32 n;
    s32 k;
    float w;
    float accel;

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
    self->u48.pos = 0;
    self->surface = -1;
    self->ground = 1.1754942e-38f;
    self->u54.count = 0;
    f = self->vel[1];
    self->bounce = f;
    if (self->spin[0] > 59652324.0f) {
        self->spin[0] = 59652324.0f;
    }
fall:
    dt = gFrameTicks;
    f = dt * self->spin[0];
    obj->angle[0] += MathAngleFromFloat(&f);
    f = dt * self->spin[1];
    obj->angle[1] += MathAngleFromFloat(&f);
    f = dt * self->spin[2];
    obj->angle[2] += MathAngleFromFloat(&f);
    w = dt * self->vel[0];
    obj->pos.x += w;
    f = dt * self->vel[1];
    obj->pos.y += f;
    accel = -gGravity;
    accel *= 1.5f;
    f = dt * accel;
    self->vel[1] += f;
    dt *= self->vel[2];
    obj->pos.z += dt;
    self->u48.pos = pos = ObjBoxLowestCorner(obj);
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
    w = f - d;
    f = w;
    if (!(w >= 0.0f)) {
        f = self->u54.tilt;
        if (f != 0.0f) {
            ObjSpinBoost(self, (float)gFrameTicks);
        }
next:
        TaskWait(0, 1);
        goto fall;
    }
    f = w + obj->pos.y;
    obj->pos.y = f;
    if (self->sound > 0) {
        SoundPlayAtObject(self->sound, obj, self->volume);
    }
    self->volume -= 16;
    if (self->volume < 32) {
        self->volume = 32;
    }
    f = self->vel[0] * 0.7f;
    self->vel[0] = f;
    f = self->vel[2] * 0.7f;
    self->vel[2] = f;
    p = &gObjGroundNormal.x;
    q = &gObjRotMtx[0][1];
    f = *q * *p++;
    q += 4;
    d = *q * *p++;
    q += 4;
    k2 = *q
        * *p++;
    dt = f + d + k2;
    f = dt;
    d = dt;
    if (d < 0.0f) {
        d = -d;
    }
    if (!(d < 0.7071f)) {
        self->u54.tilt = dt;
        f = self->spin[0] * -0.1f;
        self->spin[0] = f;
        f = self->spin[2] * -0.1f;
        self->spin[2] = f;
    }
    if (self->vel[1] >= 0.0f) {
        goto next;
    }
    f = self->spin[1] * 0.7f;
    bounce = &self->bounce;
    d = *bounce * 0.7f;
    *bounce = d;
    self->vel[1] = d;
    d *= 0.1f;
    self->spin[1] = f;
    if (gGravity < d) {
        goto next;
    }
    self->surface = 7;
    self->vel[0] = gObjGroundNormal.x;
    self->vel[1] = gObjGroundNormal.y;
    self->vel[2] = gObjGroundNormal.z;
settle:
    n = self->surface;
    n--;
    self->surface = n;
    if (n >= 0) {
        if (n > 0) {
            n = 11;
        } else {
            n = 10;
        }
        self->u54.count = n;
        ObjGroundTiltAngles(obj, self, &x, &z);
        x *= 4.656613e-10f;
        z *= 4.656613e-10f;
        q = &x;
        n = MathAngleFromFloat(q);
        k2 = MathAngleFromFloat(&z);
        f = n;
        x -= f;
        f = 0.0f;
        if (x > 0.5f) {
            f = 1.0f;
        }
        if (x < -0.5f) {
            f = -1.0f;
        }
        x -= f;
        z -= k2;
        f = 0.0f;
        if (z > 0.5f) {
            f = 1.0f;
        }
        if (z < -0.5f) {
            f = -1.0f;
        }
        z -= f;
        x *= 2147483648.0f;
        z *= 2147483648.0f;
        x *= 0.0182f;
        self->spin[0] = x;
        self->u48.dspinx = x;
        z *= 0.0182f;
        self->spin[2] = z;
        self->dspinz = z;
spin:
        TaskWait(0, 1);
        f = self->spin[1] * 0.9f;
        z = gFrameTicks;
        self->spin[1] = f;
        obj->angle[0] += MathAngleFromFloat(&self->spin[0]);
        z = z * self->spin[1];
        obj->angle[1] += MathAngleFromFloat(&z);
        obj->angle[2] += MathAngleFromFloat(&self->spin[2]);
        f = self->spin[0];
        f = f + self->u48.dspinx;
        self->spin[0] = f;
        f = self->spin[2];
        f = f + self->dspinz;
        self->spin[2] = f;
        f = ObjBoxLowestCorner(obj)[1];
        f = f + obj->pos.y;
        groundPtr = &self->ground;
        f = *groundPtr - f;
        f = f + obj->pos.y;
        obj->pos.y = f;
        n = self->u54.count;
        n--;
        if (n > 0) {
            self->u54.count = n;
            goto spin;
        }
        goto settle;
    }
    obj->task = 0;
    obj->flags &= ~0x20000;
    obj->flags &= ~gObjFlagHasTask;
    TaskExit();
}
