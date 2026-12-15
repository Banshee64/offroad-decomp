/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
#include "offroad_scene.h"
#include "offroad_camera.h"
#include "offroad_draw.h"

extern u32 gTrackPlacements;
extern void ObjPoolInit(void), TrackClearSectionFlags(void);
extern void TrackRefreshWindows(void);
extern void ObjSortActive(s32);

/* Set up the track objects for a race: reset the object pool and section
   flags, build the camera matrix and yaw sine/cosine, spawn the placements,
   refresh the section windows, then activate, link and sort the objects near
   the camera (axis 0). */
void TrackObjectsInit(void)
{
    ObjPoolInit();
    TrackClearSectionFlags();
    MtxEulerTransInv(gCamera->angle, &gCamera->eye.x, (MtxF34 *)gCamera->mtx); /* Camera.mtx has MtxF34 layout */
    gCameraYawSin[0] = AngleSinCos(gCamera->angle[1], gCameraYawCos);
    TrackSpawnPlacements((u32 *)gTrackPlacements); /* gTrackPlacements holds the list address */
    TrackRefreshWindows();
    ObjResolveLinks(ObjActivateInside(0), 0);
    ObjSortActive(0);
}
