/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_object.h"
#include "offroad_race.h"
#include "offroad_collision.h"
#include "offroad_draw.h"

extern RacerVec3 gPathLeaderEndPos;
extern s32 gPathLeaderDone;
extern s32 gObjGroundNormalPtr;
extern u8 gFxPaletteTable[];
extern s32 CameraProgressDelta(s32);

/* Path-follower object task: advances along a 24-byte node path at half a
   node per tick, interpolating the object's position and wrapped rotation
   (degrees -> binary angle) between nodes, snaps it to the ground/surface
   (CollGroundHeightSkip/ObjFindTaggedInList), plays a sound while near, and spawns a
   marker object (ObjSpawnDropAtCurrent) every 32 nodes. At the last node it stores
   the final position in gPathLeaderEndPos, frees the object and ends the task. */
void ObjPathLeaderStep(void)
{
    s32 step = 0;
    TrackObjKey *n;
    float t;
    s32 type;
    SceneObject *puff;
    register u32 mask;
    s32 unused[2]; /* unused; reproduces the retail 8-byte frame slot */

    TASK_CTX(ObjKeyPathCtx)->timer += gFrameTicks;
    while (TASK_CTX(ObjKeyPathCtx)->timer >= 2) {
        TASK_CTX(ObjKeyPathCtx)->timer -= 2;
        TASK_CTX(ObjKeyPathCtx)->idx++;
        if (step == 0 && TASK_CTX(ObjKeyPathCtx)->idx >= 97) {
            step = -1;
        } else if (!(TASK_CTX(ObjKeyPathCtx)->idx & 0x1F)) {
            step = 1;
        }
    }
    n = TASK_CTX(ObjKeyPathCtx)->path;
    if (TASK_CTX(ObjKeyPathCtx)->idx >= TASK_CTX(ObjKeyPathCtx)->count - 1) {
        n += TASK_CTX(ObjKeyPathCtx)->count - 1;
        gPathLeaderEndPos.x = n->pos.x;
        gPathLeaderEndPos.y = n->pos.y;
        gPathLeaderEndPos.z = n->pos.z;
        TASK_CTX(ObjKeyPathCtx)->obj->flags &= ~gObjFlagHasTask;
        TASK_CTX(ObjKeyPathCtx)->obj->task = 0;
        gPathLeaderDone = 1;
        ObjFree(TASK_CTX(ObjKeyPathCtx)->obj);
        TaskSetNext(TASK_CTX(ObjKeyPathCtx)->callback, -1);
        return;
    }
    n += TASK_CTX(ObjKeyPathCtx)->idx;
    gXformVertsPtr->x = n[1].pos.x - n->pos.x;
    gXformVertsPtr->y = n[1].pos.y - n->pos.y;
    gXformVertsPtr->z = n[1].pos.z - n->pos.z;
    t = TASK_CTX(ObjKeyPathCtx)->timer * 0.5f;
    TASK_CTX(ObjKeyPathCtx)->obj->pos.x = n->pos.x + t * gXformVertsPtr->x;
    TASK_CTX(ObjKeyPathCtx)->obj->pos.y = n->pos.y + t * gXformVertsPtr->y;
    TASK_CTX(ObjKeyPathCtx)->obj->pos.z = n->pos.z + t * gXformVertsPtr->z;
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
    TASK_CTX(ObjKeyPathCtx)->obj->angle[0] = gXformVertsPtr->x * 11930465.0f;
    TASK_CTX(ObjKeyPathCtx)->obj->angle[2] = gXformVertsPtr->z * 11930465.0f;
    t = gFrameTicks * 71582792.0f;
    TASK_CTX(ObjKeyPathCtx)->obj->angle[1] += (s32)t;
    if (CollGroundHeightSkip(TASK_CTX(ObjKeyPathCtx)->obj->pos.x, TASK_CTX(ObjKeyPathCtx)->obj->pos.z, &TASK_CTX(ObjKeyPathCtx)->section, (void *)gObjGroundNormalPtr, &TASK_CTX(ObjKeyPathCtx)->groundHit, &TASK_CTX(ObjKeyPathCtx)->groundKey) != 1.1754942e-38f) { /* gObjGroundNormalPtr holds the normal buffer address */
        type = ObjFindTaggedInList(TASK_CTX(ObjKeyPathCtx)->groundHit, gCollHitCellIndex, TASK_CTX(ObjKeyPathCtx)->section, TASK_CTX(ObjKeyPathCtx)->obj->prevSlot);
        mask = 0x80000000;
        if (type < 0 && !(TASK_CTX(ObjKeyPathCtx)->obj->prevSlot & mask)) {
            ObjListMoveToLinked(TASK_CTX(ObjKeyPathCtx)->obj);
        }
        if (TASK_CTX(ObjKeyPathCtx)->obj->prevSlot & mask) {
            if (TASK_CTX(ObjKeyPathCtx)->obj->prevSlot != type) {
                TASK_CTX(ObjKeyPathCtx)->obj->slot = TASK_CTX(ObjKeyPathCtx)->obj->prevSlot;
            }
        }
        TASK_CTX(ObjKeyPathCtx)->obj->prevSlot = type;
        TASK_CTX(ObjKeyPathCtx)->obj->progress = TASK_CTX(ObjKeyPathCtx)->groundHit->progress;
    }
    t = CameraProgressDelta(TASK_CTX(ObjKeyPathCtx)->obj->progress);
    if (t > 0.0f) {
        t *= 0.5f;
    }
    if (TASK_CTX(ObjKeyPathCtx)->sound == 0) {
        if (t < 0.0f ? -t < 25600.0f : t < 25600.0f) {
            TASK_CTX(ObjKeyPathCtx)->sound = SoundPlayScaled(156, 255, 1.0f);
        }
    }
    TASK_CTX(ObjKeyPathCtx)->obj->tag &= 0xFF00FFFF;
    TASK_CTX(ObjKeyPathCtx)->obj->tag |= TASK_CTX(ObjKeyPathCtx)->section << 16;
    if (step > 0) {
        puff = ObjSpawnDropAtCurrent(&gFxPuffTemplate, TASK_CTX(ObjKeyPathCtx)->section);
        if (puff != 0) {
            if (TASK_CTX(ObjKeyPathCtx)->obj->flags & gObjFlagActive) {
                SoundPlayScaled(48, 255, 1.0f);
            }
            n -= 2;
            puff->pos.x = n->pos.x;
            puff->pos.y = n->pos.y;
            puff->pos.z = n->pos.z;
            puff->paletteTable = (s32)gFxPaletteTable;
            puff->paletteBase = gFxPaletteBase;
            puff->imageBase = gFxImageBase;
        }
    } else if (step < 0) {
        puff = ObjSpawnDropAtCurrent(&gFxPuffTemplate, TASK_CTX(ObjKeyPathCtx)->section);
        if (puff != 0) {
            n -= 1;
            puff->pos.x = n->pos.x;
            puff->pos.y = n->pos.y;
            puff->pos.z = n->pos.z;
            puff->paletteTable = (s32)gFxPaletteTable;
            puff->paletteBase = gFxPaletteBase;
            puff->imageBase = gFxImageBase;
        }
    }
    TaskSetNext(TASK_CTX(ObjKeyPathCtx)->callback, 1);
}
