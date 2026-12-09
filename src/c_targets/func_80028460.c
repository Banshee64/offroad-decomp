/* kmc-flags: -g */
/* Dispatch the first matching unsigned object ID; the failure mask is not inverted. */
#include "offroad_types.h"

typedef struct SceneObject {
    u8 pad0[0x14];
    u32 flags;
    u16 tag;
} SceneObject;

typedef struct {
    u32 tag;
    u32 starter; /* index into gObjBehaviorStarters */
} BehaviorMapEntry;

extern BehaviorMapEntry *gObjBehaviorMap;
extern u32 gObjFlagHasTask;
extern s32 (*gObjBehaviorStarters[])(SceneObject *,u32,u32);
s32 ObjStartBehavior(SceneObject *object)
{
    BehaviorMapEntry *entry=gObjBehaviorMap;
    u32 key=object->tag;
    while(entry->tag!=65535){
        if(entry->tag==key)
            return gObjBehaviorStarters[entry->starter](object,entry->starter,entry->tag);
        entry++;
    }
    object->flags&=gObjFlagHasTask;
    return 0;
}
