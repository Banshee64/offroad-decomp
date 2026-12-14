/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern s32 RaceAnyPlayerPast(s32);
extern void ObjMoveForwardStep(void);

/* Wait until a player is within 0x25800 of the object's progress; then reset the
   move state, keep the object's section (OBJ_SECTION, tag byte 1) in task word 7
   and start
   ObjMoveForwardStep. */
void ObjMoveForwardTask(void)
{
    if (RaceAnyPlayerPast(((s32 *)gCurrentTask[5])[8] - 0x25800) != 0) {
        u32 section = ((u8 *)gCurrentTask[5])[0x19];

        gCurrentTask[8] = 0;
        gCurrentTask[9] = 0;
        gCurrentTask[10] = -1;
        gCurrentTask[9] = 0;
        gCurrentTask[7] = section;
        TaskSetNext((u32)ObjMoveForwardStep, 0);
        return;
    }
    TaskSetNext(gCurrentTask[1], 1);
}
