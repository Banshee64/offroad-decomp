/* kmc-flags: -g */
/* Start an object's behaviour: find its tag's high half in gObjBehaviorMap and call
   that entry's starter. With no entry, flags &= gObjFlagHasTask (retail does not
   invert the mask, so this keeps only that bit). */
#include "offroad_object.h"

extern ObjBehaviorEntry *gObjBehaviorMap;
extern u32 gObjFlagHasTask;
extern s32 (*gObjBehaviorStarters[])(SceneObject *,u32,u32);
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
