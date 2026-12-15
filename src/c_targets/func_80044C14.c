/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
#include "offroad_object.h"

/* Turn the packed object IDs of records inside player index's spatial window
   (ahead end minus back end, wrapped by the section count) into object
   pointers: track objects, orphaned children (moved to gObjChildLinked once
   resolved) and pickups. Does nothing if searchCount is 0 or no object is active. */
void ObjResolveLinks(s32 searchCount, s32 index)
{
    /* These globals contain spatial-window endpoint IDs, not timestamps. */
    s32 window_span;
    if (searchCount != 0 && gObjActiveList->next != 0) {
        window_span = (s32)((u32)gWindowAheadEndId[index] - (u32)gWindowBackEndId[index]);
        if (window_span < 0) window_span = (s32)((u32)window_span + (u32)gTrackSectionCount);
        ObjListResolveIds((SceneObject *)&gTrackObjSentinel, searchCount, window_span, index);
        ObjChildrenResolve((SceneObject *)&gObjOrphanList, (SceneObject *)gObjChildLinked, searchCount, window_span);
        ObjListResolveIds((SceneObject *)gPickupList, searchCount, window_span, index);
    }
}
