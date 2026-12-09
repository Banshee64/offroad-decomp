/* kmc-flags: -g */
#include "offroad_types.h"

extern u32 gObjFlagHasTask;
extern u32 gObjSoundZones[], gObjBehaviorTasks[];
extern u32 *gObjSoundZoneTask;
extern s32 SoundZoneTaskFind(u32);
extern void ObjSoundZoneTask(void);
extern u32 *TaskCreate(u32, u32);
extern u32 *TaskCreateRaw(u32, u32);

/* Create missing companion work and attach the optional child task. */
u32 *ObjStartThreadSoundZone(u32 *object, u32 slot, u32 group)
{
    u32 index = slot;
    u32 packed;
    u32 *task;
    u32 *child;
    u32 code;
    u32 token;
    s32 present;
    u32 identity;

    object[5] &= ~gObjFlagHasTask;
    packed = (group << 16) | 0xA00;
    present = SoundZoneTaskFind(gObjSoundZones[index]);
    task = 0;
    if (!present) {
        task = TaskCreate((u32)(unsigned long)ObjSoundZoneTask, packed);
        if (!task) {
failed:
            return 0;
        }
    }
    code = gObjBehaviorTasks[index];
    gObjSoundZoneTask = task;
    if (code) {
        child = TaskCreateRaw(code, packed);
        if (!child) {
            goto failed;
        }
        child[5] = (u32)(unsigned long)object;
        child[24] = 2;
        object[22] = (u32)(unsigned long)child;
        object[5] |= gObjFlagHasTask;
        token = child[3];
    } else {
        token = 0;
    }
    /* The child allocator may replace the published companion pointer. */
    child = gObjSoundZoneTask;
    if (child) {
        child[6] = token;
        child[5] = (u32)(unsigned long)object;
        identity = gObjSoundZones[index];
        child[24] = 1;
        child[7] = identity;
    }
    return gObjSoundZoneTask;
}
