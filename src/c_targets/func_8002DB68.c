/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_object.h"

/* The path leader's and follower's thread (ObjPathLeaderStep,
 * ObjPathFollowerStep: one layout, no shared type yet). */
typedef struct Ctx Ctx;
struct Ctx {
    GAME_TASK_HEAD
    /* 0x14 */ SceneObject *obj;
    /* 0x18 */ s32 timer;
    /* 0x1C */ TrackObjKey *path;
    /* 0x20 */ volatile s32 count; /* volatile: retail reloads it for the last-node index */
    /* 0x24 */ s32 idx;
    /* 0x28 */ s32 section; /* CollGroundHeightSkip's cell; ORed into the tag */
    /* 0x2C */ TrackItem *groundHit;
    /* 0x30 */ s32 groundKey;
    /* 0x34 */ s32 sound;
}; /* 0x38 bytes */

extern Ctx *gCurrentTask; /* current scheduler context */
extern s32 gFrameTicks;
extern RacerVec3 gPathLeaderEndPos;
extern u32 gObjFlagHasTask, gObjFlagActive;
extern s32 gPathLeaderDone;
extern RacerVec3 *gXformVertsPtr;
extern s32 gObjGroundNormalPtr, gCollHitCellIndex;
extern u8 gFxPuffTemplate[], gFxPaletteTable[];
extern s32 gFxPaletteBase, gFxImageBase;
extern void ObjFree(SceneObject *);
extern void ObjListMoveToLinked(SceneObject *);
extern float CollGroundHeightSkip(float, float, s32 *, s32, TrackItem **, s32 *);
extern s32 ObjFindTaggedInList(TrackItem *, s32, s32, s32);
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
    TrackObjKey *n;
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
    if (CollGroundHeightSkip(gCurrentTask->obj->pos.x, gCurrentTask->obj->pos.z, &gCurrentTask->section, gObjGroundNormalPtr, &gCurrentTask->groundHit, &gCurrentTask->groundKey) != 1.1754942e-38f) {
        type = ObjFindTaggedInList(gCurrentTask->groundHit, gCollHitCellIndex, gCurrentTask->section, gCurrentTask->obj->prevSlot);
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
        gCurrentTask->obj->progress = gCurrentTask->groundHit->progress;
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
    gCurrentTask->obj->tag |= gCurrentTask->section << 16;
    if (step > 0) {
        o = ObjCloneCurrent(gFxPuffTemplate, gCurrentTask->section);
        if (o != 0) {
            if (gCurrentTask->obj->flags & gObjFlagActive) {
                SoundPlayScaled(48, 255, 1.0f);
            }
            n -= 2;
            o->pos.x = n->pos.x;
            o->pos.y = n->pos.y;
            o->pos.z = n->pos.z;
            o->paletteTable = (s32)gFxPaletteTable;
            o->paletteBase = gFxPaletteBase;
            o->imageBase = gFxImageBase;
        }
    } else if (step < 0) {
        o = ObjCloneCurrent(gFxPuffTemplate, gCurrentTask->section);
        if (o != 0) {
            n -= 1;
            o->pos.x = n->pos.x;
            o->pos.y = n->pos.y;
            o->pos.z = n->pos.z;
            o->paletteTable = (s32)gFxPaletteTable;
            o->paletteBase = gFxPaletteBase;
            o->imageBase = gFxImageBase;
        }
    }
    TaskSetNext(gCurrentTask->callback, 1);
}
