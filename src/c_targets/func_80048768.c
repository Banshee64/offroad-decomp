/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u8 *gCamera;
extern u32 gCameraYawCos[], gTrackPlacements;
extern float gCameraYawSin;
extern void ObjPoolInit(void), TrackClearSectionFlags(void);
extern void MtxEulerTransInv(u8 *, u8 *, u8 *);
extern float AngleSinCos(u32, u32 *);
extern void TrackSpawnPlacements(u32), TrackRefreshWindows(void);
extern u32 ObjActivateInside(s32);
extern void ObjResolveLinks(u32, s32), ObjSortActive(s32);

void TrackObjectsInit(void)
{
    ObjPoolInit();
    TrackClearSectionFlags();
    MtxEulerTransInv(gCamera, gCamera + 60, gCamera + 12);
    gCameraYawSin = AngleSinCos(((u32 *)gCamera)[1], gCameraYawCos);
    TrackSpawnPlacements(gTrackPlacements);
    TrackRefreshWindows();
    ObjResolveLinks(ObjActivateInside(0), 0);
    ObjSortActive(0);
}
