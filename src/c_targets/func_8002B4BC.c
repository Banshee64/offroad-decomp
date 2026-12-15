/* kmc-flags: -g */
#include "offroad_object.h"
#include "offroad_race.h"
#include "offroad_collision.h"
#include "offroad_draw.h"
extern s32 gObjGroundNormalPtr;
extern s32 CameraProgressDelta(s32);
extern void ObjFlySoundTask(void);

#define CTX TASK_CTX(ObjFlyPathCtx)
#define OBJ TASK_CTX(ObjFlyPathCtx)->obj

/* Scheduler task for a climbing, banking object (the task's obj): moves
   it along its matrix's third column at the task's speed per tick over
   the ground, pitches it up (angle[0]) and turns/banks it (angle[1], angle[2])
   by fixed steps per tick, and starts task ObjFlySoundTask once
   CameraProgressDelta reports it within 19200. Frees the object while its cell
   (the task's section) is below the last-place racer's section. */
void ObjFlyPathExit(void)
{
    s32 i;

    if ((s32)CTX->section < gRacersByPlace[gNumRacers - 1]->section - 1) {
        OBJ->flags &= ~gObjFlagHasTask;
        OBJ->task = 0;
        ObjFree(OBJ);
        TaskSetNext(CTX->callback, -1);
        return;
    }
    MtxEuler(OBJ->angle, gScratchMtx->m);
    OBJ->pos.x += gScratchMtx->m[0][2] * (float)gFrameTicks * CTX->speed;
    OBJ->pos.y += gScratchMtx->m[1][2] * (float)gFrameTicks * CTX->speed;
    OBJ->pos.z += gScratchMtx->m[2][2] * (float)gFrameTicks * CTX->speed;
    gSectionObjCounts[CTX->section]--;
    if (CollGroundHeight(OBJ->pos.x, OBJ->pos.z, &CTX->section, (void *)gObjGroundNormalPtr, &CTX->groundHit, &CTX->groundKey) != 1.17549421e-38f) { /* gObjGroundNormalPtr holds the normal buffer address */
        OBJ->slot = ObjFindTaggedInList(CTX->groundHit, gCollHitCellIndex, CTX->section, OBJ->slot);
        OBJ->progress = CTX->groundHit->progress;
    }
    for (i = 0; i < gFrameTicks; i++) {
        if (OBJ->angle[0] > 0x1555555D) {
            OBJ->angle[0] = 0x1555555E;
        } else {
            OBJ->angle[0] += 0x5B05B0;
        }
        if (CTX->exitTurn <= 0x1555555D) {
            CTX->exitTurn += 0x5B05B0;
            OBJ->angle[1] += 0x5B05B0;
            if (!(OBJ->angle[2] > 0x1C71C727)) {
                OBJ->angle[2] += 0xB60B61;
            }
        } else if (OBJ->angle[2] > 0) {
            OBJ->angle[2] += -0xB60B61;
        } else {
            OBJ->angle[2] = 0;
        }
    }
    if (CTX->soundStarted == 0 && CameraProgressDelta(OBJ->progress) < 19200) {
        CTX->soundStarted = 1;
        TaskCreate(ObjFlySoundTask, 10240);
    }
    OBJ->tag &= 0xFF00FFFF;
    OBJ->tag |= CTX->section << 16;
    gSectionObjCounts[CTX->section]++;
    TaskSetNext(CTX->callback, 1);
}
