/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_object.h"
#include "offroad_race.h"
#include "offroad_collision.h"
#include "offroad_draw.h"
extern s32 gObjGroundNormalPtr;
extern s32 CameraProgressDelta(s32);

#define CTX TASK_CTX(ObjHoverCtx)
#define OBJ TASK_CTX(ObjHoverCtx)->obj

/* Scheduler task driving its object over the ground at speed per tick
   along its heading: keeps its cell counts and
   ground slot current, eases its height towards 96 above the ground (at
   most 32 per tick), starts sound 129 when CameraProgressDelta reports it within
   9600, and frees it after 32000 units. */
void ObjHoverRunStep(void)
{
    float step;
    float dist;
    float height;

    dist = CTX->dist;
    if (dist >= 32000.0f) {
        OBJ->flags &= ~gObjFlagHasTask;
        OBJ->task = 0;
        ObjFree(OBJ);
        TaskSetNext(CTX->callback, -1);
        return;
    }
    step = CTX->speed * (float)gFrameTicks;
    CTX->dist = dist + step;
    MtxEuler(OBJ->angle, gScratchMtx->m);
    OBJ->pos.x += gScratchMtx->m[0][2] * step;
    OBJ->pos.z += gScratchMtx->m[2][2] * step;
    gSectionObjCounts[CTX->section]--;
    step = CollGroundHeightSkip(OBJ->pos.x, OBJ->pos.z, &CTX->section, (void *)gObjGroundNormalPtr, (TrackItem **)&CTX->groundHit, &CTX->groundKey); /* the normal pointer and groundHit are words here */
    if (step != 1.17549421e-38f) {
        OBJ->slot = ObjFindTaggedInList((TrackItem *)CTX->groundHit, gCollHitCellIndex, CTX->section, OBJ->slot); /* groundHit is a word field in this context */
        OBJ->progress = ((TrackItem *)CTX->groundHit)->progress;
        height = OBJ->pos.y;
        step = height - step - 96.0f;
        if (step < -32.0f) {
            OBJ->pos.y = height + 32.0f;
        } else if (step > 32.0f) {
            OBJ->pos.y = height - 32.0f;
        } else {
            OBJ->pos.y = height - step;
        }
    }
    OBJ->tag &= 0xFF00FFFF;
    OBJ->tag |= CTX->section << 16;
    gSectionObjCounts[CTX->section]++;
    if (CTX->sound == 0 && CameraProgressDelta(OBJ->progress) < 9600 && gSoundSlotsPtr[CTX->sound].id != 129) {
        CTX->sound = SoundPlayScaled(129, 255, 1.0f);
    }
    TaskSetNext(CTX->callback, 1);
}
