/* kmc-flags: -g */
/* Retail'yawSin variable reuse: `off` also holds the yawSin*speed product and `old`
   holds the initial cell and the tag built from it. The off test shares the
   flag'yawSin source line (with -g a .line switch between them moves the
   assembler'yawSin hazard nop past the join label), and the tag'yawSin final shift and
   or are one statement, which keeps counts[old]++ in retail'yawSin registers. */
#include "offroad_object.h"

extern s32 gFrameTicks;
extern s32 gCollHitCellIndex;
extern s32 *gSectionObjCounts;
extern s32 gObjPathGroundNormal;
extern float AngleSinCosLerp(s32, float *);
extern void TaskWait(s32, s32);
extern s32 RaceAnyPlayerPast(s32);
extern AnimState *AnimFind(SceneObject *);
extern void ObjFreeAndExit(SceneObject *);
extern float CollGroundHeightSkip(float, float, s32 *, s32 *, s32 *, s32 *);
extern s32 ObjFindTaggedInList(s32, s32, s32, s32);

/* Thread moving `obj` straight along its heading (angle[1]) at `ctx->speed`
   per tick: waits until RaceAnyPlayerPast accepts obj->progress minus the
   start distance, then each frame moves it, keeps its cell counts in
   gSectionObjCounts and its ground slot (slot, previous in prevSlot) up to date, and hands
   it to ObjFreeAndExit after 11520 units. */
void ObjMoveStraight(SceneObject *obj, ObjMoveCtx *ctx)
{
    float yawCos;
    float yawSin;
    float dt;
    float y;
    float off;
    s32 *counts;
    u32 hi;
    AnimState *link;
    s32 slot;
    s32 old;

    yawSin = AngleSinCosLerp(obj->angle[1], &yawCos);
    off = yawSin * (float)ctx->speed;
    ctx->vx = off;
    yawCos = yawCos * (float)ctx->speed;
    counts = gSectionObjCounts;
    ctx->groundHit = 0;
    ctx->groundKey = -1;
    ctx->vz = yawCos;
    hi = obj->tag >> 16;
    old = hi & 0xFF;
    ctx->cell = old;
    hi &= 0xFF00;
    do {
        TaskWait(0, 1);
    } while (!RaceAnyPlayerPast(obj->progress - ctx->distance));
    ctx->distance = 0;
    link = AnimFind(obj);
    if (link != 0) {
        link->timer &= 0x7FFFFFFF;
    }
move:
    TaskWait(0, 1);
    if ((float)ctx->distance >= 11520.0f) {
        ObjFreeAndExit(obj);
        return;
    }
    dt = (float)gFrameTicks;
    ctx->distance = (float)ctx->distance + dt * (float)ctx->speed;
    obj->pos.x += dt * (float)ctx->vx;
    obj->pos.z += dt * (float)ctx->vz;
    counts[ctx->cell]--;
    y = CollGroundHeightSkip(obj->pos.x, obj->pos.z, &ctx->cell, &gObjPathGroundNormal, &ctx->groundHit, &ctx->groundKey);
    off = (y == 1.17549421e-38f) ? 1.0f : 0.0f; if (off == 0.0f) {
        slot = ObjFindTaggedInList(ctx->groundHit, gCollHitCellIndex, ctx->cell, obj->slot);
        if (obj->slot < 0) {
            if (obj->slot != slot) {
                obj->prevSlot = obj->slot;
            }
        }
        obj->slot = slot;
    }
    old = ctx->cell;
    counts[old]++;
    old |= hi;
    old = (old << 16) | 0x8000;
    obj->tag = old;
    goto move; /* as a C loop, loop weighting reallocates the registers */
}
