/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_scene.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    Vec3f pos;
    Vec3f rot;
} PathNode; /* 24 bytes */

typedef struct {
    u8 pad0[8];
    s32 unk8;
} Thing;

typedef struct Ctx Ctx;
struct Ctx {
    u8 pad0[0x4];
    u32 callback;
    u8 pad8[0xC];
    SceneObject *obj;
    s32 timer;
    PathNode *path;
    volatile s32 count; /* volatile: retail reloads it for the last-node index */
    s32 idx;
    s32 unk28;
    Thing *unk2C;
    s32 unk30;
    s32 sound;
}; /* 0x38 bytes */

extern Ctx *gCurrentTask; /* current scheduler context */
extern s32 gFrameTicks;
extern Vec3f gPathLeaderEndPos;
extern u32 gObjFlagHasTask, gObjFlagActive;
extern s32 gPathLeaderDone;
extern Vec3f *gXformVertsPtr;
extern s32 gObjGroundNormalPtr, gCollHitCellIndex;
extern u8 D_801EC91C[], D_801E44C0[];
extern s32 gSharedFxAsset, gFxSheetPalette;
extern void ObjFree(SceneObject *);
extern void ObjListMoveToLinked(SceneObject *);
extern float CollGroundHeightSkip(float, float, s32 *, s32, Thing **, s32 *);
extern s32 ObjFindTaggedInList(Thing *, s32, s32, s32);
extern s32 CameraProgressDelta(s32);
extern SceneObject *ObjCloneCurrent(void *, s32);
extern void TaskSetNext(u32 callback, s32 delay);

/* Path-follower object task: advances along a 24-byte node path at half a
   node per tick, interpolating the object's position and wrapped rotation
   (degrees -> binary angle) between nodes, snaps it to the ground/surface
   (CollGroundHeightSkip/ObjFindTaggedInList), plays a sound while near, and spawns a
   marker object (ObjCloneCurrent) every 32 nodes. At the last node it stores
   the final position in gPathLeaderEndPos, frees the object and ends the task. */
void ObjPathLeaderStep(void)
{
    s32 step = 0;
    PathNode *n;
    float t;
    s32 type;
    SceneObject *o;
    register u32 mask;
    s32 unused[2];

    gCurrentTask->timer += gFrameTicks;
    while (gCurrentTask->timer >= 2) {
        gCurrentTask->timer -= 2;
        gCurrentTask->idx++;
        if (step == 0 && gCurrentTask->idx >= 97) {
            step = -1;
        } else if (!(gCurrentTask->idx & 0x1F)) {
            step = 1;
        }
    }
    n = gCurrentTask->path;
    if (gCurrentTask->idx >= gCurrentTask->count - 1) {
        n += gCurrentTask->count - 1;
        gPathLeaderEndPos.x = n->pos.x;
        gPathLeaderEndPos.y = n->pos.y;
        gPathLeaderEndPos.z = n->pos.z;
        gCurrentTask->obj->flags &= ~gObjFlagHasTask;
        gCurrentTask->obj->task = 0;
        gPathLeaderDone = 1;
        ObjFree(gCurrentTask->obj);
        TaskSetNext(gCurrentTask->callback, -1);
        return;
    }
    n += gCurrentTask->idx;
    gXformVertsPtr->x = n[1].pos.x - n->pos.x;
    gXformVertsPtr->y = n[1].pos.y - n->pos.y;
    gXformVertsPtr->z = n[1].pos.z - n->pos.z;
    t = gCurrentTask->timer * 0.5f;
    gCurrentTask->obj->pos.x = n->pos.x + t * gXformVertsPtr->x;
    gCurrentTask->obj->pos.y = n->pos.y + t * gXformVertsPtr->y;
    gCurrentTask->obj->pos.z = n->pos.z + t * gXformVertsPtr->z;
    gXformVertsPtr->x = n[1].rot.x - n->rot.x;
    gXformVertsPtr->z = n[1].rot.z - n->rot.z;
    while (gXformVertsPtr->x > 180.0f) {
        gXformVertsPtr->x -= 360.0f;
    }
    while (gXformVertsPtr->x < -180.0f) {
        gXformVertsPtr->x += 360.0f;
    }
    while (gXformVertsPtr->z > 180.0f) {
        gXformVertsPtr->z -= 360.0f;
    }
    while (gXformVertsPtr->z < -180.0f) {
        gXformVertsPtr->z += 360.0f;
    }
    gXformVertsPtr->x = n->rot.x + t * gXformVertsPtr->x;
    gXformVertsPtr->z = n->rot.z + t * gXformVertsPtr->z;
    gCurrentTask->obj->angle[0] = gXformVertsPtr->x * 11930465.0f;
    gCurrentTask->obj->angle[2] = gXformVertsPtr->z * 11930465.0f;
    t = gFrameTicks * 71582792.0f;
    gCurrentTask->obj->angle[1] += (s32)t;
    if (CollGroundHeightSkip(gCurrentTask->obj->pos.x, gCurrentTask->obj->pos.z, &gCurrentTask->unk28, gObjGroundNormalPtr, &gCurrentTask->unk2C, &gCurrentTask->unk30) != 1.1754942e-38f) {
        type = ObjFindTaggedInList(gCurrentTask->unk2C, gCollHitCellIndex, gCurrentTask->unk28, gCurrentTask->obj->prevSlot);
        mask = 0x80000000;
        if (type < 0 && !(gCurrentTask->obj->prevSlot & mask)) {
            ObjListMoveToLinked(gCurrentTask->obj);
        }
        if (gCurrentTask->obj->prevSlot & mask) {
            if (gCurrentTask->obj->prevSlot != type) {
                gCurrentTask->obj->slot = gCurrentTask->obj->prevSlot;
            }
        }
        gCurrentTask->obj->prevSlot = type;
        gCurrentTask->obj->progress = gCurrentTask->unk2C->unk8;
    }
    t = CameraProgressDelta(gCurrentTask->obj->progress);
    if (t > 0.0f) {
        t *= 0.5f;
    }
    if (gCurrentTask->sound == 0) {
        if (t < 0.0f ? -t < 25600.0f : t < 25600.0f) {
            gCurrentTask->sound = SoundPlayScaled(156, 255, 1.0f);
        }
    }
    gCurrentTask->obj->tag &= 0xFF00FFFF;
    gCurrentTask->obj->tag |= gCurrentTask->unk28 << 16;
    if (step > 0) {
        o = ObjCloneCurrent(D_801EC91C, gCurrentTask->unk28);
        if (o != 0) {
            if (gCurrentTask->obj->flags & gObjFlagActive) {
                SoundPlayScaled(48, 255, 1.0f);
            }
            n -= 2;
            o->pos.x = n->pos.x;
            o->pos.y = n->pos.y;
            o->pos.z = n->pos.z;
            o->sheet = (s32)D_801E44C0;
            o->image = gSharedFxAsset;
            o->palette = gFxSheetPalette;
        }
    } else if (step < 0) {
        o = ObjCloneCurrent(D_801EC91C, gCurrentTask->unk28);
        if (o != 0) {
            n -= 1;
            o->pos.x = n->pos.x;
            o->pos.y = n->pos.y;
            o->pos.z = n->pos.z;
            o->sheet = (s32)D_801E44C0;
            o->image = gSharedFxAsset;
            o->palette = gFxSheetPalette;
        }
    }
    TaskSetNext(gCurrentTask->callback, 1);
}
