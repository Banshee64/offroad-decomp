/* kmc-flags: -g */
#include "offroad_object.h"
extern SceneTask *gCurrentTask; /* current scheduler context */
extern u32 gObjFlagHasTask;
extern void TaskExit(void);

/* Place the context object at a fixed position and clear its active flags. */
void ObjPlaceFixedTask(void)
{
    SceneObject *object = gCurrentTask->obj;

    object->pos.x = -37815.85f;
    object->pos.y = -53810.06f;
    object->pos.z = 249865.19f;
    object->task = 0;
    object->flags &= ~gObjFlagHasTask;
    TaskExit();
}
