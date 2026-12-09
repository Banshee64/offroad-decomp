/* kmc-flags: -g */
#include "offroad_scene.h"

typedef struct SceneTask Ctx;
struct SceneTask {
    u8 pad0[0x14];
    SceneObject *obj;
    float vx;
    float vy;
    float vz;
    u8 pad24[0x14];
    s32 cell;
    s32 unk3C;
    s32 unk40;
    float height;
    s32 unk48;
    float unk4C;
    u8 pad50[0xC];
    s32 unk5C;
}; /* 0x60 bytes */

extern Ctx *gCurrentTask;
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
extern float CollGroundHeightSkip(float, float, s32 *, s32 *, s32 *, s32 *);
extern s32 ObjFindTaggedInList(s32, s32, s32, s32);

void ObjDropTask(void)
{
    Ctx *ctx = gCurrentTask;
    SceneObject *obj = ctx->obj;
    u32 hi;
    u32 v;
    float dt;
    float h;

    v = *(u16 *)&obj->tag;
    obj->task = ctx;
    obj->flags |= 0x20000;
    hi = v;
    v &= 0xFF;
    hi &= 0xFF00;
    ctx->cell = v;
    ctx->unk3C = 0;
    ctx->unk48 = 0;
    ctx->height = 1.1754942e-38f;
    ctx->unk40 = -1;
    h = ctx->vy;
    ctx->unk4C = h;
    goto step;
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
            if (ctx->unk5C == 1) {
                obj->task = 0;
                obj->flags &= ~gObjFlagHasTask;
                ObjFree(obj);
                TaskExit();
            }
            ctx->unk5C = 1;
        }
    } else {
        ctx->unk5C = 0;
    }
step:
    dt = gFrameTicks;
    obj->pos.x += dt * ctx->vx;
    h = dt * ctx->vy;
    obj->pos.y += h;
    h = -gGravity;
    h *= dt;
    h *= 0.33f;
    obj->pos.y += h;
    obj->pos.z += dt * ctx->vz;
    gSectionObjCounts[ctx->cell]--;
    h = CollGroundHeightSkip(obj->pos.x, obj->pos.z, &ctx->cell, &gObjGroundNormal, &ctx->unk3C, &ctx->unk40);
    if (h != 1.1754942e-38f) {
        ctx->height = h;
        obj->slot = ObjFindTaggedInList(ctx->unk3C, gCollHitCellIndex[0], ctx->cell, obj->slot);
    } else {
        ctx->unk3C = 0;
        ctx->unk40 = -1;
    }
    v = ctx->cell;
    gSectionObjCounts[v]++;
    v |= hi;
    v <<= 16;
    v |= 0x8000;
    obj->tag = v;
    goto loop;
}
