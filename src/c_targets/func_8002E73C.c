/* kmc-flags: -g */
#include "offroad_object.h"
extern ObjMoveForwardCtx *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern s32 RaceAnyPlayerPast(s32);
extern void ObjMoveForwardStep(void);

/* Wait until a player is within 0x25800 of the object's progress; then reset the
   move state, keep the object's section (OBJ_SECTION, tag byte 1) as the cell
   and start
   ObjMoveForwardStep. */
void ObjMoveForwardTask(void)
{
    if (RaceAnyPlayerPast(gCurrentTask->obj->progress - 0x25800) != 0) {
        u32 section = OBJ_SECTION(gCurrentTask->obj);

        gCurrentTask->dist = 0;
        gCurrentTask->groundHit = 0;
        gCurrentTask->groundKey = -1;
        gCurrentTask->groundHit = 0;
        gCurrentTask->section = section;
        TaskSetNext((u32)ObjMoveForwardStep, 0);
        return;
    }
    TaskSetNext(gCurrentTask->callback, 1);
}
