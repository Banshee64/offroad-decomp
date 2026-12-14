/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_object.h"
extern ObjHoverCtx *gCurrentTask; /* current scheduler context */
extern u32 gObjFlagHasTask;
extern float *gScratchMtx; /* 3x4 matrix */
extern s32 gFrameTicks;
extern s32 *gSectionObjCounts;
extern s32 gObjGroundNormalPtr;
extern s32 gCollHitCellIndex;
extern SoundSlot *gSoundSlotsPtr;
extern void ObjFree(SceneObject *);
extern void MtxEuler(s32 *, float *);
extern float CollGroundHeightSkip(float, float, u32 *, s32, u32 *, u32 *);
extern s32 ObjFindTaggedInList(s32, s32, s32, s32);
extern s32 CameraProgressDelta(s32);
extern void TaskSetNext(u32 callback, s32 delay);

#define CTX gCurrentTask
#define OBJ gCurrentTask->obj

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
    MtxEuler(OBJ->angle, gScratchMtx);
    OBJ->pos.x += gScratchMtx[2] * step;
    OBJ->pos.z += gScratchMtx[10] * step;
    gSectionObjCounts[CTX->section]--;
    step = CollGroundHeightSkip(OBJ->pos.x, OBJ->pos.z, &CTX->section, gObjGroundNormalPtr, &CTX->groundHit, &CTX->groundKey);
    if (step != 1.17549421e-38f) {
        OBJ->slot = ObjFindTaggedInList(CTX->groundHit, gCollHitCellIndex, CTX->section, OBJ->slot);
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
