/* Object behaviour starters and sound-zone task lookup
 * (0x80028460-0x800288B0).
 * One retail object: a pad word follows it. */
/* module: 0x80028460 0x800288B0 */
/* kmc-flags: -g */
#include "offroad_object.h"
#include "offroad_types.h"

extern s32 (*gObjBehaviorStarters[])(SceneObject *,u32,u32);
extern u32 gObjBehaviorTasks[];
extern SoundZone *gObjSoundZones[];
extern SoundZoneCtx *gObjSoundZoneTask;
extern void ObjSoundZoneTask(void);
extern int SoundZoneTaskMatch(OffroadSchedulerItem *item);
extern OffroadSchedulerItem *TaskFindIf(OffroadSchedulerCallback entry,
                                           OffroadSchedulerPredicate predicate);

/* Start an object's behaviour: find its tag's high half in gObjBehaviorMap and call
   that entry's starter. With no entry, flags &= gObjFlagHasTask (retail does not
   invert the mask, so this keeps only that bit). */
s32 ObjStartBehavior(SceneObject *object)
{
    ObjBehaviorEntry *entry=gObjBehaviorMap;
    u32 key=OBJ_TAG_HI(object);
    while(entry->tag!=65535){
        if(entry->tag==key)
            return gObjBehaviorStarters[entry->starter](object,entry->starter,entry->tag);
        entry++;
    }
    object->flags&=gObjFlagHasTask;
    return 0;
}

/* Progression-task destroy helper: kill the task linked at +0x58. */
void ObjKillTask(SceneObject *object)
{
    TaskKill(object->task);
}

/* Callback-table entry (ROM 0x6DDE4) that always reports 0. */
s32 ObjStartNoneB(void)
{
    return 0;
}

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
    OffroadSchedulerItem *present;
    SoundZone *identity;

    object->flags &= ~gObjFlagHasTask;
    packed = (group << 16) | 0xA00;
    present = SoundZoneTaskFind(gObjSoundZones[index]);
    task = 0;
    if (!present) {
        task = TaskCreate(ObjSoundZoneTask, packed);
        if (!task) {
failed:
            return 0;
        }
    }
    code = gObjBehaviorTasks[index];
    gObjSoundZoneTask = task;
    if (code) {
        child = TaskCreateRaw((OffroadSchedulerCallback)code, packed);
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

/* Same attachment protocol as 8002851C, using the alternate child allocator. */
SoundZoneCtx *ObjStartTaskSoundZone(SceneObject *object, u32 slot, u32 group)
{
    u32 index = slot;
    u32 packed;
    SoundZoneCtx *task;
    SceneTask *child;
    SoundZoneCtx *zoneTask;
    u32 code;
    u32 token;
    OffroadSchedulerItem *present;
    SoundZone *identity;

    object->flags &= ~gObjFlagHasTask;
    packed = (group << 16) | 0xA00;
    present = SoundZoneTaskFind(gObjSoundZones[index]);
    task = 0;
    if (!present) {
        task = TaskCreate(ObjSoundZoneTask, packed);
        if (!task) {
failed:
            return 0;
        }
    }
    code = gObjBehaviorTasks[index];
    gObjSoundZoneTask = task;
    if (code) {
        child = TaskCreate((OffroadSchedulerCallback)code, packed);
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

/* Start behaviour task gObjBehaviorTasks[index] (task class group) for an object and
   link the two (task->obj, object->task); when no task is free, clear the
   object's gObjFlagHasTask. Returns the task or 0. */
SceneTask *ObjStartThread(SceneObject *object, u32 index, u32 group)
{
    SceneTask *task = TaskCreateRaw((OffroadSchedulerCallback)gObjBehaviorTasks[index], (group << 16) | 0xA00);
    if (task == 0) {
        object->flags &= ~gObjFlagHasTask;
        return 0;
    }
    task->obj = object;
    object->task = task;
    return task;
}

/* Spawn the indexed child task for object; on failure clear its mask bits. */
SceneTask *ObjStartTask(SceneObject *object, u32 index, u32 group)
{
    SceneTask *child = TaskCreate((OffroadSchedulerCallback)gObjBehaviorTasks[index], (group << 16) | 0xA00);
    if (child == 0) {
        object->flags &= ~gObjFlagHasTask;
        return 0;
    }
    child->obj = object;
    object->task = child;
    return child;
}

/* Stub that returns 0. */
s32 ObjStartNone(void)
{
    return 0;
}

/* Task-search predicate: 1 when the task's word 7 is gSoundZoneFindKey. */
int SoundZoneTaskMatch(OffroadSchedulerItem *item) {
    return gSoundZoneFindKey == (void *)item->unk1C;
}

/* Store zones in gSoundZoneFindKey, then look up scheduler items for
   ObjSoundZoneTask with predicate SoundZoneTaskMatch. */
OffroadSchedulerItem *SoundZoneTaskFind(SoundZone *zones)
{
    gSoundZoneFindKey = zones;
    return TaskFindIf(ObjSoundZoneTask, SoundZoneTaskMatch);
}
