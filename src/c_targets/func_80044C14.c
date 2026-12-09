/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u32 *gObjActiveList;
extern s32 gWindowAheadEndId[], gWindowBackEndId[], D_80102058;
extern u32 D_8015E688, D_8010223C, D_800970B0, gPickupList;
extern void ObjListResolveIds(void *, s32, s32, s32);
extern void ObjChildrenResolve(void *, void *, s32, s32);

void ObjResolveLinks(s32 searchCount, s32 index)
{
    /* These globals contain spatial-window endpoint IDs, not timestamps. */
    s32 window_span;
    if (searchCount != 0 && gObjActiveList[0] != 0) {
        window_span = (s32)((u32)gWindowAheadEndId[index] - (u32)gWindowBackEndId[index]);
        if (window_span < 0) window_span = (s32)((u32)window_span + (u32)D_80102058);
        ObjListResolveIds(&D_8015E688, searchCount, window_span, index);
        ObjChildrenResolve(&D_8010223C, &D_800970B0, searchCount, window_span);
        ObjListResolveIds(&gPickupList, searchCount, window_span, index);
    }
}
