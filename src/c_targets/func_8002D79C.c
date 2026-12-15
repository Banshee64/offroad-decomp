/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_object.h"
#include "offroad_collision.h"

extern s32 gObjGroundNormalPtr;
extern s32 ObjFollowKeyframes(s32, float, s32);
extern s32 CameraProgressDelta(s32);

/* Ground-following object task (sibling of ObjPathLeaderStep): ends when
 * ObjFollowKeyframes reports the object expired, otherwise snaps the object to
 * the surface, starts sound 141 once it is within 12800 units, and stores
 * the surface cell in bits 16-23 of tag. One register variable holds
 * both the expiry result and the 0x80000000 mask, as in retail. */
void ObjPathFollowerStep(void)
{
    float t;
    s32 type;
    register u32 bits;
    s32 unused[2]; /* unused; reproduces the retail 8-byte frame slot */

    bits = ObjFollowKeyframes(2, 0.5f, 5);
    if (bits != 0) {
        TASK_CTX(ObjKeyPathCtx)->obj->flags &= ~gObjFlagHasTask;
        TASK_CTX(ObjKeyPathCtx)->obj->task = 0;
        ObjFree(TASK_CTX(ObjKeyPathCtx)->obj);
        TaskSetNext(TASK_CTX(ObjKeyPathCtx)->callback, -1);
        return;
    }
    if (CollGroundHeightSkip(TASK_CTX(ObjKeyPathCtx)->obj->pos.x, TASK_CTX(ObjKeyPathCtx)->obj->pos.z, &TASK_CTX(ObjKeyPathCtx)->section, (void *)gObjGroundNormalPtr, &TASK_CTX(ObjKeyPathCtx)->groundHit, &TASK_CTX(ObjKeyPathCtx)->groundKey) != 1.1754942e-38f) { /* gObjGroundNormalPtr holds the normal buffer address */
        type = ObjFindTaggedInList(TASK_CTX(ObjKeyPathCtx)->groundHit, gCollHitCellIndex, TASK_CTX(ObjKeyPathCtx)->section, TASK_CTX(ObjKeyPathCtx)->obj->prevSlot);
        bits = 0x80000000;
        if (type < 0 && !(TASK_CTX(ObjKeyPathCtx)->obj->prevSlot & bits)) {
            ObjListMoveToLinked(TASK_CTX(ObjKeyPathCtx)->obj);
        }
        if (TASK_CTX(ObjKeyPathCtx)->obj->prevSlot & bits) {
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
        if (t < 0.0f ? -t < 12800.0f : t < 12800.0f) {
            TASK_CTX(ObjKeyPathCtx)->sound = SoundPlayInOwnSlot(141);
        }
    }
    TASK_CTX(ObjKeyPathCtx)->obj->tag &= 0xFF00FFFF;
    TASK_CTX(ObjKeyPathCtx)->obj->tag |= TASK_CTX(ObjKeyPathCtx)->section << 16;
    TaskSetNext(TASK_CTX(ObjKeyPathCtx)->callback, 1);
}
