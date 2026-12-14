/* kmc-flags: -g */
#include "offroad_object.h"

extern u32 gObjFlagHasTask;
extern u32 gObjBehaviorTasks[];
extern SoundZone *gObjSoundZones[];
extern SoundZoneCtx *gObjSoundZoneTask;
extern s32 SoundZoneTaskFind(SoundZone *);
extern void ObjSoundZoneTask(void);
extern void *TaskCreate(u32, u32);
extern void *TaskCreateRaw(u32, u32);

/* Create missing companion work and attach the optional child task. */
SoundZoneCtx *ObjStartThreadSoundZone(SceneObject *object, u32 slot, u32 group)
{
    u32 index = slot;
    u32 packed;
    SoundZoneCtx *task;
    SceneTask *child;
    SoundZoneCtx *zoneTask;
    u32 code;
    u32 token;
    s32 present;
    SoundZone *identity;

    object->flags &= ~gObjFlagHasTask;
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
            goto failed; /* retail shares one return-0 block */
        }
        child->obj = object;
        child->startKind = 2;
        object->task = child;
        object->flags |= gObjFlagHasTask;
        token = child->classMask;
    } else {
        token = 0;
    }
    /* The child allocator may replace the published companion pointer. */
    zoneTask = gObjSoundZoneTask;
    if (zoneTask) {
        zoneTask->d.wait = token;
        zoneTask->d.obj = object;
        identity = gObjSoundZones[index];
        zoneTask->startKind = 1;
        zoneTask->d.zones = identity;
    }
    return gObjSoundZoneTask;
}
