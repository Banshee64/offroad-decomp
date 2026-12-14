/* kmc-flags: -g */
#include "offroad_object.h"

extern ObjBounceCtx *gCurrentTask;
extern s32 gFrameTicks;
extern s32 gNumPlayers;
extern float gGravity;
extern u32 gObjFlagActive, gObjFlagHasTask;
extern s32 *gSectionObjCounts;
extern s32 gCollHitCellIndex[]; /* read as [0]: an array access keeps the height
                              store ahead of it, as in retail */
extern s32 gObjGroundNormal;
extern void TaskWait(s32, s32);
extern void TaskExit(void);
extern void ObjFree(SceneObject *);
extern float CollGroundHeightSkip(float, float, s32 *, void *, TrackItem **, s32 *);
extern s32 ObjFindTaggedInList(TrackItem *, s32, s32, s32);

/* Task for a falling object: it moves with its velocity under a third of
   gravity, keeps its section, tag and ground up to date, fades out when its
   alpha word asks for it, and frees itself once inactive (in two-player games
   only after two inactive frames). */
void ObjDropTask(void)
{
    ObjBounceCtx *ctx = gCurrentTask;
    SceneObject *obj = ctx->obj;
    u32 hi;
    u32 v;
    float dt;
    float h;

    v = OBJ_TAG_HI(obj);
    obj->task = (SceneTask *)ctx;
    obj->flags |= 0x20000;
    hi = v;
    v &= 0xFF;
    hi &= 0xFF00;
    ctx->cell = v;
    ctx->tri = 0;
    ctx->pos = 0;
    ctx->ground = 1.1754942e-38f;
    ctx->surface = -1;
    h = ctx->vel[1];
    ctx->bounce.factor = h;
    goto step; /* goto-entered loop: retail block order */
loop:
    TaskWait(0, 1);
    v = obj->alpha;
    if ((v & 0x60000000) == 0x60000000) {
        u32 n = (s32)(v & 0xFF00) >> 8;

        if (n < (v & 0xFF)) {
            n = v - n;
            obj->alpha = (v & ~0xFF) | (n & 0xFF);
        }
    }
    if (!(obj->flags & gObjFlagActive)) {
        if (gNumPlayers == 1) {
            obj->task = 0;
            obj->flags &= ~gObjFlagHasTask;
            ObjFree(obj);
            TaskExit();
        } else {
            if (ctx->hidden == 1) {
                obj->task = 0;
                obj->flags &= ~gObjFlagHasTask;
                ObjFree(obj);
                TaskExit();
            }
            ctx->hidden = 1;
        }
    } else {
        ctx->hidden = 0;
    }
step:
    dt = gFrameTicks;
    obj->pos.x += dt * ctx->vel[0];
    h = dt * ctx->vel[1];
    obj->pos.y += h;
    h = -gGravity;
    h *= dt;
    h *= 0.33f;
    obj->pos.y += h;
    obj->pos.z += dt * ctx->vel[2];
    gSectionObjCounts[ctx->cell]--;
    h = CollGroundHeightSkip(obj->pos.x, obj->pos.z, &ctx->cell, &gObjGroundNormal, &ctx->tri, &ctx->surface);
    if (h != 1.1754942e-38f) {
        ctx->ground = h;
        obj->slot = ObjFindTaggedInList(ctx->tri, gCollHitCellIndex[0], ctx->cell, obj->slot);
    } else {
        ctx->tri = 0;
        ctx->surface = -1;
    }
    v = ctx->cell;
    gSectionObjCounts[v]++;
    v |= hi;
    v <<= 16;
    v |= 0x8000;
    obj->tag = v;
    goto loop;
}
