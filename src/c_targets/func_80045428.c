/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_object.h"
/* Relink pass over the track objects (gTrackObjSentinel) on axis. */
void ObjRelinkList1000(s32 axis)
{
    ObjListRelink(0, (SceneObject *)gTrackObjSentinel, axis); /* the sentinel is read as a list head object */
}
