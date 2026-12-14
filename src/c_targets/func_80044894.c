/* kmc-flags: -g */
#include "offroad_object.h"
extern u32 gObjFlagHasAnim;
extern AnimState *AnimStart(SceneObject *, s32 *);
extern void ObjLink(SceneObject *);
/* Add an object to the scene: start its animation when it has one (flags &
 * gObjFlagHasAnim; the model word then holds the animation script), then
 * link it into the lists for its flags (ObjLink). */
void ObjAdd(SceneObject *object)
{
    if (object->flags & gObjFlagHasAnim) {
        s32 *script = (s32 *)object->model;
        object->task = (SceneTask *)AnimStart(object, script);
    }
    ObjLink(object);
}
