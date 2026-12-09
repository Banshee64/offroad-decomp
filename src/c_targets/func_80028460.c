/* kmc-flags: -g */
/* Dispatch the first matching unsigned object ID; the failure mask is not inverted. */
#include "offroad_types.h"
extern u32 *gObjBehaviorMap,gObjFlagHasTask;
extern s32 (*gObjBehaviorStarters[])(u32 *,u32,u32);
s32 ObjStartBehavior(u32 *object)
{
    u32 *entry=gObjBehaviorMap;
    u32 key=((u16 *)object)[12];
    while(entry[0]!=65535){
        if(entry[0]==key)
            return gObjBehaviorStarters[entry[1]](object,entry[1],entry[0]);
        entry+=2;
    }
    object[5]&=gObjFlagHasTask;
    return 0;
}
