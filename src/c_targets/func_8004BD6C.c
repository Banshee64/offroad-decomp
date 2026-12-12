/* kmc-flags: -g */
/* Thread that slides an object along its heading until it leaves the grid,
   spawning trail objects on flagged triangles. Retail's variable reuse: v
   carries the ground pointer, the spawn slot and the saved node; h the
   height and the 4x vx product; node holds obj->unk20 for both
   RaceAnyPlayerBetween range tests, which keeps it in a1 as in retail. The
   spawned test reads the object spawned on an earlier frame (s3), as
   retail does. */
#include "offroad_track.h"

typedef struct Obj Obj;
struct Obj {
    u32 type;
    u8 pad4[0x4];
    s32 unk8;
    u8 padC[0x8];
    u32 flags;
    s32 cell;
    u8 pad1C[0x4];
    s32 unk20;
    u8 pad24[0xC];
    float x;
    float y;
    float z;
    s32 angleX;
    s32 rotY;
    s32 angleZ;
    u8 pad48[0x10];
    struct Ctx *ctx;
    u32 alpha;
}; /* 0x60 bytes */

typedef struct Ctx Ctx;
struct Ctx {
    u8 pad0[0x14];
    Obj *obj;
    float vx;
    float vy;
    float vz;
    u8 pad24[0xC];
    s32 spawn;
    s32 misses;
    s32 cell;
    TrackItem *ground; /* CollGroundHeightSkip's item */
    s32 unk40;
    float height;
    s32 unk48;
    float unk4C;
    u8 pad50[0x10];
}; /* 0x60 bytes */

extern Ctx *gCurrentTask;
extern s32 gFrameTicks;
extern u32 gObjFlagHasTask, gSlideBoostItemFlag, gObjDoubleListMask;
extern s32 gCollHitCellIndex[];
extern s32 gObjGroundNormal;
extern s32 gSlideSpawnTemplates[];
extern void TaskWait(s32, s32);
extern void TaskExit(void);
extern void ObjFree(Obj *);
extern float AngleSinCos(s32, float *);
extern s32 RaceAnyPlayerBetween(s32, s32);
extern float CollGroundHeightSkip(float, float, s32 *, s32 *, TrackItem **, s32 *);
extern s32 ObjFindTaggedInList(TrackItem *, s32, s32, s32);
extern void SoundPlayAtObject(s32, Obj *, s32);
extern Obj *ObjAlloc(s32);
extern void ObjAdd(Obj *);

void ObjSlideTask(void)
{
    Ctx *ctx = gCurrentTask;
    Obj *obj = ctx->obj;
    TrackItem *ground;
    Obj *spawned;
    u32 cell;
    u32 hi;
    s32 v;
    s32 n;
    s32 node;
    float dt;
    float h;

    obj->ctx = ctx;
    h = AngleSinCos(obj->rotY, &ctx->vx) * 26.0f;
    ctx->vz = h;
    ctx->misses = 0;
    h = ctx->vx;
    h *= -26.0f;
    ctx->vx = h;
    cell = *(u16 *)&obj->cell;
    ctx->ground = 0;
    ctx->unk48 = 0;
    ctx->height = 1.1754942e-38f;
    ctx->unk40 = -1;
    ctx->spawn = -1;
    hi = cell;
    cell &= 0xFF;
    hi &= 0xFF00;
    ctx->cell = cell;
    h = ctx->vy;
    ctx->unk4C = h;
wait:
    TaskWait(0, 1);
    v = 0x8980;
    node = obj->unk20;
    if (RaceAnyPlayerBetween(node - v, node + 0x1130) == 0) {
        goto wait;
    }
loop:
    {
        dt = gFrameTicks;
        obj->x += dt * ctx->vx;
        obj->z += dt * ctx->vz;
        h = CollGroundHeightSkip(obj->x, obj->z, &ctx->cell, &gObjGroundNormal, &ctx->ground, &ctx->unk40);
        if (h != 1.1754942e-38f) {
            ctx->height = h;
            obj->unk8 = ObjFindTaggedInList(ctx->ground, gCollHitCellIndex[0], ctx->cell, obj->unk8);
        } else {
            ctx->ground = 0;
            ctx->unk40 = -1;
            if (++ctx->misses >= 11) {
                goto done;
            }
        }
        cell = ctx->cell;
        cell |= hi;
        cell <<= 16;
        cell |= 0x8000;
        obj->cell = cell;
        v = (s32)ctx->ground;
        if (v < 0) {
            ground = (TrackItem *)v;
            obj->unk20 = ground->progress;
            node = obj->unk20;
            v = ctx->spawn;
            if (v < 0) {
                if ((ground->flags & gSlideBoostItemFlag) && RaceAnyPlayerBetween(node - 0x1900, node) != 0) {
                    h = ctx->vx * 4.0f;
                    ctx->vx = h;
                    ctx->vz *= 4.0f;
                    v = obj->unk20;
                    obj->unk20 = v - 0x1900;
                    SoundPlayAtObject(0xC9, obj, 0xFF);
                    obj->unk20 = v;
                }
            } else if (spawned->type & gObjDoubleListMask) {
                /* Retail tests spawned before assigning it (s3 holds the
                   object spawned on an earlier frame). */
                n = gSlideSpawnTemplates[v];
                v++;
                v &= 3;
                ctx->spawn = v;
                spawned = ObjAlloc(n);
                spawned->unk8 = obj->unk8;
                spawned->cell = obj->cell;
                spawned->unk20 = obj->unk20;
                spawned->x = obj->x;
                spawned->y = obj->y;
                spawned->z = obj->z;
                spawned->angleX = 0;
                spawned->rotY = 0;
                spawned->angleZ = 0;
                ObjAdd(spawned);
            }
        }
        h = ctx->height;
        obj->y = h;
        TaskWait(0, 1);
        goto loop;
    }
done:
    obj->ctx = 0;
    obj->flags &= ~gObjFlagHasTask;
    ObjFree(obj);
    TaskExit();
}
