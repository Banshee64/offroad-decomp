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
extern u32 gObjFlagHasTask;
extern s32 gObjGroundNormalPtr, gCollHitCellIndex;
extern s32 ObjFollowKeyframes(s32, float, s32);
extern void ObjFree(SceneObject *);
extern void ObjListMoveToLinked(SceneObject *);
extern float CollGroundHeightSkip(float, float, s32 *, s32, TrackItem **, s32 *);
extern s32 ObjFindTaggedInList(TrackItem *, s32, s32, s32);
extern s32 CameraProgressDelta(s32);
extern void TaskSetNext(u32 callback, s32 delay);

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
    s32 unused[2];

    bits = ObjFollowKeyframes(2, 0.5f, 5);
    if (bits != 0) {
        gCurrentTask->obj->flags &= ~gObjFlagHasTask;
        gCurrentTask->obj->task = 0;
        ObjFree(gCurrentTask->obj);
        TaskSetNext(gCurrentTask->callback, -1);
        return;
    }
    if (CollGroundHeightSkip(gCurrentTask->obj->pos.x, gCurrentTask->obj->pos.z, &gCurrentTask->section, gObjGroundNormalPtr, &gCurrentTask->groundHit, &gCurrentTask->groundKey) != 1.1754942e-38f) {
        type = ObjFindTaggedInList(gCurrentTask->groundHit, gCollHitCellIndex, gCurrentTask->section, gCurrentTask->obj->prevSlot);
        bits = 0x80000000;
        if (type < 0 && !(gCurrentTask->obj->prevSlot & bits)) {
            ObjListMoveToLinked(gCurrentTask->obj);
        }
        if (gCurrentTask->obj->prevSlot & bits) {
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
        if (t < 0.0f ? -t < 12800.0f : t < 12800.0f) {
            gCurrentTask->sound = SoundPlayInOwnSlot(141);
        }
    }
    gCurrentTask->obj->tag &= 0xFF00FFFF;
    gCurrentTask->obj->tag |= gCurrentTask->section << 16;
    TaskSetNext(gCurrentTask->callback, 1);
}
