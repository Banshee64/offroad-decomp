/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u32 *gObjActiveList;
extern s32 gWindowAheadEndId[], gWindowBackEndId[], gTrackSectionCount;
extern u32 gTrackObjSentinel, gObjOrphanList, gObjChildLinked, gPickupList;
extern void ObjListResolveIds(void *, s32, s32, s32);
extern void ObjChildrenResolve(void *, void *, s32, s32);

/* Turn the packed object IDs of records inside player index's spatial window
   (ahead end minus back end, wrapped by the section count) into object
   pointers: track objects, orphaned children (moved to gObjChildLinked once
   resolved) and pickups. Does nothing if searchCount is 0 or no object is active. */
void ObjResolveLinks(s32 searchCount, s32 index)
{
    /* These globals contain spatial-window endpoint IDs, not timestamps. */
    s32 window_span;
    if (searchCount != 0 && gObjActiveList[0] != 0) {
        window_span = (s32)((u32)gWindowAheadEndId[index] - (u32)gWindowBackEndId[index]);
        if (window_span < 0) window_span = (s32)((u32)window_span + (u32)gTrackSectionCount);
        ObjListResolveIds(&gTrackObjSentinel, searchCount, window_span, index);
        ObjChildrenResolve(&gObjOrphanList, &gObjChildLinked, searchCount, window_span);
        ObjListResolveIds(&gPickupList, searchCount, window_span, index);
    }
}
