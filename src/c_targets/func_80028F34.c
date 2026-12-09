/* kmc-flags: -g */
/* Retail's variable reuse: `off` also holds the s*speed product and `old`
   holds the initial cell and the tag built from it. The off test shares the
   flag's source line (with -g a .line switch between them moves the
   assembler's hazard nop past the join label), and the tag's final shift and
   or are one statement, which keeps counts[old]++ in retail's registers. */
#include "offroad_types.h"

typedef struct {
    u8 unk0[0x18];
    s32 distance;
    s32 cell;
    s32 unk20;
    s32 unk24;
    s32 vx;
    s32 speed;
    s32 vz;
} Mover;

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    u8 pad0[0x8];
    s32 slot;
    u8 padC[0x10 - 0xC];
    s32 prevSlot;
    u8 pad14[0x18 - 0x14];
    union {
        s32 word;
        u16 half[2];
    } tag;
    u8 pad1C[0x20 - 0x1C];
    s32 progress;
    u8 pad24[0x30 - 0x24];
    Vec3f pos;
    s32 angle[3];
} SceneObject;

extern s32 gFrameTicks;
extern s32 gCollHitCellIndex;
extern s32 *gSectionObjCounts;
extern s32 D_80100110;
extern float AngleSinCosLerp(s32, float *);
extern void TaskWait(s32, s32);
extern s32 RaceAnyPlayerPast(s32);
extern u32 *AnimFind(SceneObject *);
extern void ObjFreeAndExit(SceneObject *);
extern float CollGroundHeightSkip(float, float, s32 *, s32 *, s32 *, s32 *);
extern s32 ObjFindTaggedInList(s32, s32, s32, s32);

/* Thread moving `obj` straight along its heading (angle[1]) at `m->speed`
   per tick: waits until RaceAnyPlayerPast accepts obj->progress minus the
   start distance, then each frame moves it, keeps its cell counts in
   gSectionObjCounts and its ground slot (slot, previous in prevSlot) up to date, and hands
   it to ObjFreeAndExit after 11520 units. */
void ObjMoveStraight(SceneObject *obj, Mover *m)
{
    float c;
    float s;
    float dt;
    float y;
    float off;
    s32 *counts;
    u32 hi;
    u32 *link;
    s32 slot;
    s32 old;

    s = AngleSinCosLerp(obj->angle[1], &c);
    off = s * (float)m->speed;
    m->vx = off;
    c = c * (float)m->speed;
    counts = gSectionObjCounts;
    m->unk20 = 0;
    m->unk24 = -1;
    m->vz = c;
    hi = obj->tag.half[0];
    old = hi & 0xFF;
    m->cell = old;
    hi &= 0xFF00;
wait:
    TaskWait(0, 1);
    if (!RaceAnyPlayerPast(obj->progress - m->distance)) {
        goto wait;
    }
    m->distance = 0;
    link = AnimFind(obj);
    if (link != 0) {
        link[2] &= 0x7FFFFFFF;
    }
move:
    TaskWait(0, 1);
    if ((float)m->distance >= 11520.0f) {
        ObjFreeAndExit(obj);
        return;
    }
    dt = (float)gFrameTicks;
    m->distance = (float)m->distance + dt * (float)m->speed;
    obj->pos.x += dt * (float)m->vx;
    obj->pos.z += dt * (float)m->vz;
    counts[m->cell]--;
    y = CollGroundHeightSkip(obj->pos.x, obj->pos.z, &m->cell, &D_80100110, &m->unk20, &m->unk24);
    off = (y == 1.17549421e-38f) ? 1.0f : 0.0f; if (off == 0.0f) {
        slot = ObjFindTaggedInList(m->unk20, gCollHitCellIndex, m->cell, obj->slot);
        if (obj->slot < 0) {
            if (obj->slot != slot) {
                obj->prevSlot = obj->slot;
            }
        }
        obj->slot = slot;
    }
    old = m->cell;
    counts[old]++;
    old |= hi;
    old = (old << 16) | 0x8000;
    obj->tag.word = old;
    goto move;
}
