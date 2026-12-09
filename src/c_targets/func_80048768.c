/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"

typedef struct {
    s32 angle[3];
    float mtx[3][4];
    float eye[3];
} Camera; /* 0x48 bytes */

extern Camera *gCamera;
extern u32 gCameraYawCos[], gTrackPlacements;
extern float gCameraYawSin;
extern void ObjPoolInit(void), TrackClearSectionFlags(void);
extern void MtxEulerTransInv(s32 *, float *, float (*)[4]);
extern float AngleSinCos(u32, u32 *);
extern void TrackSpawnPlacements(u32), TrackRefreshWindows(void);
extern u32 ObjActivateInside(s32);
extern void ObjResolveLinks(u32, s32), ObjSortActive(s32);

void TrackObjectsInit(void)
{
    ObjPoolInit();
    TrackClearSectionFlags();
    MtxEulerTransInv(gCamera->angle, gCamera->eye, gCamera->mtx);
    gCameraYawSin = AngleSinCos(gCamera->angle[1], gCameraYawCos);
    TrackSpawnPlacements(gTrackPlacements);
    TrackRefreshWindows();
    ObjResolveLinks(ObjActivateInside(0), 0);
    ObjSortActive(0);
}
