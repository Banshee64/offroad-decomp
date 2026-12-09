/* kmc-flags: -g */
/* Thread for a piece of debris thrown up by a collision: it spins and
   falls onto the collision grid, bounces off the ground with a sound
   (each bounce keeps 0.75 of its speed) and ends once a bounce is too
   weak. Same shape as ObjHopTask/ObjBounceRun: the scratch float f is
   address-taken (sp+0x18), the bounce factor is read through a pointer
   (here the reused p) and d carries the ground sum and the bounce. */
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
    float *pos;
    float bounce;
    float prev;
    float delta;
} Self;

extern void SoundPlayAtObject(s32, Obj *, s32);
extern s32 MathAngleFromFloat(float *);
extern float CollGroundHeightSkip(float, float, s32 *, void *, Tri **, s32 *);
extern s32 ObjFindTaggedInList(Tri *, s32, s32, s32);
extern void TaskWait(s32, s32);
extern void TaskExit(void);
extern float *ObjBoxLowestCorner(Obj *);
extern float gGravity;
extern s32 gObjFlagHasTask;
extern s32 *gSectionObjCounts;
extern s32 gCollHitCellIndex[];
extern s32 gFrameTicks;
extern Self *gCurrentTask;
typedef struct {
    float x;
    float y;
    float z;
} Vec3;

extern Vec3 gObjLowCorner;
extern Vec3 gObjGroundNormal;

void ObjDebrisTask(void)
{
    Self *self;
    Obj *o;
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
    o = self->obj;
    id = *(u16 *)&o->id;
    o->self = self;
    o->flags |= 0x20000;
    hi = id;
    id &= 0xFF;
    self->cell = id;
    hi &= 0xFF00;
    self->tri = 0;
    self->pos = 0;
    self->surface = -1;
    self->ground = 1.1754942e-38f;
    self->prev = 0;
    self->delta = 0;
    f = -self->vy * 0.2f;
    self->bounce = f;
fall:
    dt = gFrameTicks;
    f = dt * self->spinx;
    o->rx += MathAngleFromFloat(&f);
    f = dt * self->spiny;
    o->ry += MathAngleFromFloat(&f);
    f = dt * self->spinz;
    o->rz += MathAngleFromFloat(&f);
    o->x += dt * self->vx;
    f = dt * self->vy;
    o->y += f;
    f = dt * -gGravity;
    self->vy += f;
    dt *= self->vz;
    o->z += dt;
    self->pos = pos = ObjBoxLowestCorner(o);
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
    f = f - d;
    if (!(f >= 0.0f)) {
next:
        TaskWait(0, 1);
        goto fall;
    }
    f = f + o->y;
    o->y = f;
    if (self->vy >= 0.0f) {
        goto next;
    }
    if (self->sound > 0) {
        SoundPlayAtObject(self->sound, o, self->volume);
    }
    self->volume -= 16;
    if (self->volume < 32) {
        self->volume = 32;
    }
    x = self->vx * 0.75f;
    f = x;
    z = self->vz * 0.75f;
    f = z;
    p = &self->bounce;
    d = *p * 0.75f;
    *p = d;
    self->vy = d;
    d += d;
    self->vx = x;
    self->vz = z;
    if (gGravity < d) {
        goto next;
    }
    o->self = 0;
    o->flags &= ~0x20000;
    o->flags &= ~gObjFlagHasTask;
    TaskExit();
}
