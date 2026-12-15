/* kmc-flags: -g */
#include "offroad_object.h"
extern s32 RaceAnyPlayerPast(s32);
extern void ObjMoveForwardStep(void);

/* Wait until a player is within 0x25800 of the object's progress; then reset the
   move state, keep the object's section (OBJ_SECTION, tag byte 1) as the cell
   and start
   ObjMoveForwardStep. */
void ObjMoveForwardTask(void)
{
    if (RaceAnyPlayerPast(TASK_CTX(ObjMoveForwardCtx)->obj->progress - 0x25800) != 0) {
        u32 section = OBJ_SECTION(TASK_CTX(ObjMoveForwardCtx)->obj);

        TASK_CTX(ObjMoveForwardCtx)->dist = 0;
        TASK_CTX(ObjMoveForwardCtx)->groundHit = 0;
        TASK_CTX(ObjMoveForwardCtx)->groundKey = -1;
        TASK_CTX(ObjMoveForwardCtx)->groundHit = 0;
        TASK_CTX(ObjMoveForwardCtx)->section = section;
        TaskSetNext((u32)ObjMoveForwardStep, 0);
        return;
    }
    TaskSetNext(TASK_CTX(ObjMoveForwardCtx)->callback, 1);
}
