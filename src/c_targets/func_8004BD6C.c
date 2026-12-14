/* kmc-flags: -g */
/* Thread that slides an object along its heading until it leaves the grid,
   spawning trail objects on flagged triangles. Retail's variable reuse: v
   carries the ground pointer, the spawn slot and the saved node; h the
   height and the 4x vel[0] product; node holds obj->progress for both
   RaceAnyPlayerBetween range tests, which keeps it in a1 as in retail. The
   spawned test reads the object spawned on an earlier frame (s3), as
   retail does, and tests gObjDoubleListMask against its word 0 (the list
   link `next`, not the flags at 0x14 that ObjLink tests). */
#include "offroad_object.h"

extern ObjSlideTrailCtx *gCurrentTask;
extern s32 gFrameTicks;
extern u32 gObjFlagHasTask, gSlideBoostItemFlag, gObjDoubleListMask;
extern s32 gCollHitCellIndex[];
extern s32 gObjGroundNormal;
extern s32 gSlideSpawnTemplates[];
extern void TaskWait(s32, s32);
extern void TaskExit(void);
extern void ObjFree(SceneObject *);
extern float AngleSinCos(s32, float *);
extern s32 RaceAnyPlayerBetween(s32, s32);
extern float CollGroundHeightSkip(float, float, s32 *, s32 *, TrackItem **, s32 *);
extern s32 ObjFindTaggedInList(TrackItem *, s32, s32, s32);
extern void SoundPlayAtObject(s32, SceneObject *, s32);
extern SceneObject *ObjAlloc(s32);
extern void ObjAdd(SceneObject *);

void ObjSlideTask(void)
{
    ObjSlideTrailCtx *ctx = gCurrentTask;
    SceneObject *obj = ctx->obj;
    TrackItem *ground;
    SceneObject *spawned;
    u32 cell;
    u32 hi;
    s32 v;
    s32 templateId;
    s32 node;
    float dt;
    float h;

    obj->task = (SceneTask *)ctx;
    h = AngleSinCos(obj->angle[1], &ctx->vel[0]) * 26.0f;
    ctx->vel[2] = h;
    ctx->misses = 0;
    h = ctx->vel[0];
    h *= -26.0f;
    ctx->vel[0] = h;
    cell = OBJ_TAG_HI(obj);
    ctx->tri = 0;
    ctx->pos = 0;
    ctx->ground = 1.1754942e-38f;
    ctx->surface = -1;
    ctx->spawn = -1;
    hi = cell;
    cell &= 0xFF;
    hi &= 0xFF00;
    ctx->cell = cell;
    h = ctx->vel[1];
    ctx->bounce = h;
wait:
    TaskWait(0, 1);
    v = 0x8980;
    node = obj->progress;
    if (RaceAnyPlayerBetween(node - v, node + 0x1130) == 0) {
        goto wait; /* a do-while loop does not match */
    }
loop:
    {
        dt = gFrameTicks;
        obj->pos.x += dt * ctx->vel[0];
        obj->pos.z += dt * ctx->vel[2];
        h = CollGroundHeightSkip(obj->pos.x, obj->pos.z, &ctx->cell, &gObjGroundNormal, &ctx->tri, &ctx->surface);
        if (h != 1.1754942e-38f) {
            ctx->ground = h;
            obj->slot = ObjFindTaggedInList(ctx->tri, gCollHitCellIndex[0], ctx->cell, obj->slot);
        } else {
            ctx->tri = 0;
            ctx->surface = -1;
            if (++ctx->misses >= 11) {
                goto done;
            }
        }
        cell = ctx->cell;
        cell |= hi;
        cell <<= 16;
        cell |= 0x8000;
        obj->tag = cell;
        v = (s32)ctx->tri;
        if (v < 0) {
            ground = (TrackItem *)v;
            obj->progress = ground->progress;
            node = obj->progress;
            v = ctx->spawn;
            if (v < 0) {
                if ((ground->flags & gSlideBoostItemFlag) && RaceAnyPlayerBetween(node - 0x1900, node) != 0) {
                    h = ctx->vel[0] * 4.0f;
                    ctx->vel[0] = h;
                    ctx->vel[2] *= 4.0f;
                    v = obj->progress;
                    obj->progress = v - 0x1900;
                    SoundPlayAtObject(0xC9, obj, 0xFF);
                    obj->progress = v;
                }
            } else if ((u32)spawned->next & gObjDoubleListMask) {
                /* Retail tests spawned before assigning it (s3 holds the
                   object spawned on an earlier frame). */
                templateId = gSlideSpawnTemplates[v];
                v++;
                v &= 3;
                ctx->spawn = v;
                spawned = ObjAlloc(templateId);
                spawned->slot = obj->slot;
                spawned->tag = obj->tag;
                spawned->progress = obj->progress;
                spawned->pos.x = obj->pos.x;
                spawned->pos.y = obj->pos.y;
                spawned->pos.z = obj->pos.z;
                spawned->angle[0] = 0;
                spawned->angle[1] = 0;
                spawned->angle[2] = 0;
                ObjAdd(spawned);
            }
        }
        h = ctx->ground;
        obj->pos.y = h;
        TaskWait(0, 1);
        goto loop;
    }
done:
    obj->task = 0;
    obj->flags &= ~gObjFlagHasTask;
    ObjFree(obj);
    TaskExit();
}
