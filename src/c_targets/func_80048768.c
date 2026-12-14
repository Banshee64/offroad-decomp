/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
#include "offroad_scene.h"

extern Camera *gCamera;
extern u32 gCameraYawCos[], gTrackPlacements;
extern float gCameraYawSin;
extern void ObjPoolInit(void), TrackClearSectionFlags(void);
extern void MtxEulerTransInv(s32 *, float *, float (*)[4]);
extern float AngleSinCos(u32, u32 *);
extern void TrackSpawnPlacements(u32), TrackRefreshWindows(void);
extern u32 ObjActivateInside(s32);
extern void ObjResolveLinks(u32, s32), ObjSortActive(s32);

/* Set up the track objects for a race: reset the object pool and section
   flags, build the camera matrix and yaw sine/cosine, spawn the placements,
   refresh the section windows, then activate, link and sort the objects near
   the camera (axis 0). */
void TrackObjectsInit(void)
{
    ObjPoolInit();
    TrackClearSectionFlags();
    MtxEulerTransInv(gCamera->angle, &gCamera->eye.x, gCamera->mtx);
    gCameraYawSin = AngleSinCos(gCamera->angle[1], gCameraYawCos);
    TrackSpawnPlacements(gTrackPlacements);
    TrackRefreshWindows();
    ObjResolveLinks(ObjActivateInside(0), 0);
    ObjSortActive(0);
}
