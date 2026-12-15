/* kmc-flags: -g */
#include "offroad_object.h"

/* Progression-task destroy helper: kill the task linked at +0x58. */
void ObjKillTask(SceneObject *object)
{
    TaskKill(object->task);
}
