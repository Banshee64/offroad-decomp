/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern void ObjPathEndEmitterWait(void);

/* Words 2 and 4 of the context object hold an index or a KSEG0 pointer
   (negative as s32) whose s16 at +0x18 is the index; resolve and clear both. */
void ObjPathEndEmitterTask(void)
{
    register u32 mask = 0x80000000; /* kept in a register: retail tests with AND, not a sign branch */
    s32 unused[2]; /* unused; reproduces the retail 8-byte frame slot */
    s32 value;

    gCurrentTask[6] = ((u8 *)gCurrentTask[5])[0x19];
    value = ((s32 *)gCurrentTask[5])[2];
    gCurrentTask[7] = value;
    if (value < 0) {
        gCurrentTask[7] = ((s16 *)((s32 *)gCurrentTask[5])[2])[12];
    }
    ((s32 *)gCurrentTask[5])[2] = 0;
    value = ((s32 *)gCurrentTask[5])[4];
    gCurrentTask[8] = value;
    if (value & mask) {
        gCurrentTask[8] = ((s16 *)((s32 *)gCurrentTask[5])[4])[12];
    }
    ((s32 *)gCurrentTask[5])[4] = 0;
    TaskSetNext((u32)ObjPathEndEmitterWait, 0);
}
