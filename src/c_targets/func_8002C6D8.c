/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_object.h"
extern void ObjPathEndEmitterWait(void);

/* Words 2 and 4 of the context object hold an index or a KSEG0 pointer
   (negative as s32) whose s16 at +0x18 is the index; resolve and clear both. */
void ObjPathEndEmitterTask(void)
{
    register u32 mask = 0x80000000; /* kept in a register: retail tests with AND, not a sign branch */
    s32 unused[2]; /* unused; reproduces the retail 8-byte frame slot */
    s32 value;

    TASK_CTX(u32)[6] = ((u8 *)TASK_CTX(u32)[5])[0x19];
    value = ((s32 *)TASK_CTX(u32)[5])[2];
    TASK_CTX(u32)[7] = value;
    if (value < 0) {
        TASK_CTX(u32)[7] = ((s16 *)((s32 *)TASK_CTX(u32)[5])[2])[12];
    }
    ((s32 *)TASK_CTX(u32)[5])[2] = 0;
    value = ((s32 *)TASK_CTX(u32)[5])[4];
    TASK_CTX(u32)[8] = value;
    if (value & mask) {
        TASK_CTX(u32)[8] = ((s16 *)((s32 *)TASK_CTX(u32)[5])[4])[12];
    }
    ((s32 *)TASK_CTX(u32)[5])[4] = 0;
    TaskSetNext((u32)ObjPathEndEmitterWait, 0);
}
