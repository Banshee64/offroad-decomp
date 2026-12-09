/* kmc-flags: -g */
/* Thread that throws an object with a random speed and spin, lets it fall
   onto the collision grid and respawns it at its home triangle. The scratch
   float f is address-taken (sp+0x18); spinx is stored before f is set from
   it, n carries the tri test and the walk counter, gCollHitCellIndex is read as an
   array element and the bounce factor through a pointer, which keeps the
   retail order of those loads against the stores before them. */
#include "offroad_types.h"

typedef struct {
    u32 flags;
    float *radius;
    s32 unk8;
    u8 unkC[0x14 - 0xC];
    float x;
    float y;
    float z;
    u8 unk20[0x24 - 0x20];
} Tri;

typedef struct {
    u8 unk0[0xC];
    s32 *block;
} Cell;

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
    s32 home;
    s32 unk34;
    s32 cell;
    Tri *tri;
    s32 surface;
    float ground;
    float *pos;
    float bounce;
} Self;

extern s32 MathAngleFromFloat(float *);
extern s32 RaceAnyPlayerBetween(s32, s32);
extern float CollGroundHeightSkip(float, float, s32 *, void *, Tri **, s32 *);
extern s32 ObjFindTaggedInList(Tri *, s32, s32, s32);
extern float AngleCos(s32);
extern float AngleSin(s32);
extern void TaskWait(s32, s32);
extern float RandSigned(void);
extern float *ObjBoxLowestCorner(Obj *);
extern float gGravity;
extern s32 *gSectionObjCounts;
extern s32 gCollHitCellIndex[];
extern s32 gFrameTicks;
extern Cell *gTrackSections;
extern Self *gCurrentTask;
typedef struct {
    float x;
    float y;
    float z;
} Vec3;

extern Vec3 gObjLowCorner;
extern s32 gObjGroundNormal;

void ObjHopTask(void)
{
    Self *self;
    Obj *o;
    float f;
    float speed;
    float dt;
    float *pos;
    s32 *p;
    s32 hi;
    s32 id;
    s32 n;
    s32 k;
    float *bounce;

    self = gCurrentTask;
    o = self->obj;
    o->self = self;
    f = (RandSigned() * 0.5f + 1.0f) * 24.9f;
    speed = f;
    f = AngleCos(o->ry) * speed;
    self->vx = f;
    f = AngleSin(-o->ry) * speed;
    self->vz = f;
    f = (RandSigned() * 0.5f + 1.0f) * 8.0f;
    self->spiny = 0.0f;
    speed = 6.0f;
    self->spinz = 71582792.0f;
    f = f * gGravity;
    self->vy = f;
    f = 71582792.0f;
    self->spinx = RandSigned() * speed;
    id = *(u16 *)&o->id;
    f = self->spinx;
    o->flags |= 0x20000;
    f = self->vy;
    hi = id;
    id &= 0xFF;
    self->home = self->cell = id;
    hi &= 0xFF00;
    self->bounce = f;
reset:
        self->tri = 0;
        self->pos = 0;
        self->surface = -1;
        self->ground = 1.1754942e-38f;
wait:
        n = 0x8980;
        if (!RaceAnyPlayerBetween(o->node - n, o->node + 0x1130)) {
            TaskWait(0, 1);
            goto wait;
        }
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
            f = -gGravity;
            f = dt * (f * 0.8f);
            self->vy += f;
            o->z += dt * self->vz;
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
            f = f - (gObjLowCorner.y + o->y);
            if (f >= 0.0f) {
                f = f + o->y;
                o->y = f;
                if (!(self->vy >= 0.0f)) {
                    bounce = &self->bounce;
                    f = RandSigned() * 0.5f + 1.0f;
                    f = f * *bounce;
                    self->vy = f;
                    if (self->tri == 0) {
                        goto land;
                    }
                }
            }
            TaskWait(0, 1);
            goto fall;
land:
        gSectionObjCounts[self->cell]--;
        self->cell = self->home;
        gSectionObjCounts[self->cell]++;
        id = self->cell;
        id |= hi;
        id <<= 16;
        id |= 0x8000;
        o->id = id;
        p = gTrackSections[self->cell].block;
        n = *p++;
        p += n * 4;
        n = *p++;
        p += n * 4;
        p += 6;
        k = *p++;
        n = (u32)id >> 24;
        n = k - n;
        n--;
        n *= 36;
        p = (s32 *)((u8 *)p + n);
        o->x = ((Tri *)p)->x;
        o->y = ((Tri *)p)->y;
        o->z = ((Tri *)p)->z;
        TaskWait(0, 1);
        goto reset;
}
