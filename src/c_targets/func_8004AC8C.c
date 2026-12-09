/* kmc-flags: -g */
/* Object-thread template plus a tilt test (a three-term dot product of
 * gObjGroundNormal with D_800969C4) and a settle loop.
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
#include "offroad_types.h"

typedef struct {
    u32 flags;
    float *radius;
    s32 unk8;
} Tri;

typedef struct Obj {
    u8 unk0[0x8];
    s32 unk8;
    u8 unkC[0x14 - 0xC];
    u32 flags;
    s32 id;
    u8 unk1C[0x20 - 0x1C];
    s32 node;
    u8 unk24[0x30 - 0x24];
    float x;
    float y;
    float z;
    s32 rx;
    s32 ry;
    s32 rz;
    s32 unk48;
    u8 unk4C[0x58 - 0x4C];
    struct Self *self;
} Obj;

typedef struct Self {
    u8 unk0[0x14];
    Obj *obj;
    float vx;
    float vy;
    float vz;
    float spinx;
    float spiny;
    float spinz;
    s32 sound;
    s32 volume;
    s32 cell;
    Tri *tri;
    s32 surface;
    float ground;
    union {
        float *pos;
        float dspinx;
    } u48;
    float bounce;
    float dspinz;
    union {
        float tilt;
        s32 count;
    } u54;
} Self;

extern void SoundPlayAtObject(s32, Obj *, s32);
extern s32 MathAngleFromFloat(float *);
extern float CollGroundHeightSkip(float, float, s32 *, void *, Tri **, s32 *);
extern s32 ObjFindTaggedInList(Tri *, s32, s32, s32);
extern void TaskWait(s32, s32);
extern void TaskExit(void);
extern float *ObjBoxLowestCorner(Obj *);
extern void ObjGroundTiltAngles(Obj *, Self *, float *, float *);
extern void ObjSpinBoost(Self *, float);
extern float gGravity;
extern s32 gObjFlagHasTask;
extern s32 *gSectionObjCounts;
extern s32 gCollHitCellIndex[];
extern s32 gFrameTicks;
extern float D_800969C4[];
extern Self *gCurrentTask;
typedef struct {
    float x;
    float y;
    float z;
} Vec3;

extern Vec3 gObjLowCorner;
extern Vec3 gObjGroundNormal;

void ObjTumbleTask(void)
{
    Self *self;
    Obj *o;
    float f;
    float x;
    float z;
    float dt;
    float d;
    float *pos;
    float *g;
    float *bounce;
    float *p;
    float *q;
    float k2;
    s32 hi;
    s32 id;
    s32 n;
    s32 k;
    float w;
    float a;

    self = gCurrentTask;
    o = self->obj;
    id = *(u16 *)&o->id;
    o->self = self;
    o->flags |= 0x20000;
    hi = id;
    id &= 0xFF;
    self->cell = id;
    hi &= 0xFF00;
    self->tri = 0;
    self->u48.pos = 0;
    self->surface = -1;
    self->ground = 1.1754942e-38f;
    self->u54.count = 0;
    f = self->vy;
    self->bounce = f;
    if (self->spinx > 59652324.0f) {
        self->spinx = 59652324.0f;
    }
fall:
    dt = gFrameTicks;
    f = dt * self->spinx;
    o->rx += MathAngleFromFloat(&f);
    f = dt * self->spiny;
    o->ry += MathAngleFromFloat(&f);
    f = dt * self->spinz;
    o->rz += MathAngleFromFloat(&f);
    w = dt * self->vx;
    o->x += w;
    f = dt * self->vy;
    o->y += f;
    a = -gGravity;
    a *= 1.5f;
    f = dt * a;
    self->vy += f;
    dt *= self->vz;
    o->z += dt;
    self->u48.pos = pos = ObjBoxLowestCorner(o);
    gObjLowCorner.x = pos[0];
    gObjLowCorner.y = pos[1];
    gObjLowCorner.z = pos[2];
    gSectionObjCounts[self->cell]--;
    f = CollGroundHeightSkip(o->x, o->z, &self->cell, &gObjGroundNormal, &self->tri, &self->surface);
    if (f != 1.1754942e-38f) {
        self->ground = f;
        o->unk8 = ObjFindTaggedInList(self->tri, gCollHitCellIndex[0], self->cell, o->unk8);
    } else {
        self->tri = 0;
        self->surface = -1;
    }
    id = self->cell;
    gSectionObjCounts[id]++;
    id |= hi;
    id <<= 16;
    id |= 0x8000;
    o->id = id;
    n = (s32)self->tri;
    if (n < 0) {
        o->node = ((Tri *)n)->unk8;
    }
    if (self->ground == 1.1754942e-38f) {
        self->ground = 1e-05f;
    }
    f = self->ground;
    d = gObjLowCorner.y + o->y;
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
    f = w + o->y;
    o->y = f;
    if (self->sound > 0) {
        SoundPlayAtObject(self->sound, o, self->volume);
    }
    self->volume -= 16;
    if (self->volume < 32) {
        self->volume = 32;
    }
    f = self->vx * 0.7f;
    self->vx = f;
    f = self->vz * 0.7f;
    self->vz = f;
    p = &gObjGroundNormal.x;
    q = D_800969C4;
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
        f = self->spinx * -0.1f;
        self->spinx = f;
        f = self->spinz * -0.1f;
        self->spinz = f;
    }
    if (self->vy >= 0.0f) {
        goto next;
    }
    f = self->spiny * 0.7f;
    bounce = &self->bounce;
    d = *bounce * 0.7f;
    *bounce = d;
    self->vy = d;
    d *= 0.1f;
    self->spiny = f;
    if (gGravity < d) {
        goto next;
    }
    self->surface = 7;
    self->vx = gObjGroundNormal.x;
    self->vy = gObjGroundNormal.y;
    self->vz = gObjGroundNormal.z;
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
        ObjGroundTiltAngles(o, self, &x, &z);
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
        self->spinx = x;
        self->u48.dspinx = x;
        z *= 0.0182f;
        self->spinz = z;
        self->dspinz = z;
spin:
        TaskWait(0, 1);
        f = self->spiny * 0.9f;
        z = gFrameTicks;
        self->spiny = f;
        o->rx += MathAngleFromFloat(&self->spinx);
        z = z * self->spiny;
        o->ry += MathAngleFromFloat(&z);
        o->rz += MathAngleFromFloat(&self->spinz);
        f = self->spinx;
        f = f + self->u48.dspinx;
        self->spinx = f;
        f = self->spinz;
        f = f + self->dspinz;
        self->spinz = f;
        f = ObjBoxLowestCorner(o)[1];
        f = f + o->y;
        g = &self->ground;
        f = *g - f;
        f = f + o->y;
        o->y = f;
        n = self->u54.count;
        n--;
        if (n > 0) {
            self->u54.count = n;
            goto spin;
        }
        goto settle;
    }
    o->self = 0;
    o->flags &= ~0x20000;
    o->flags &= ~gObjFlagHasTask;
    TaskExit();
}
