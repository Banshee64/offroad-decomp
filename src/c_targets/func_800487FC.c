/* kmc-flags: -g */
#include "offroad_track.h"
#include "offroad_camera.h"
#include "offroad_draw.h"

extern void AnimInitPool(void);
extern void ObjPoolInit(void), TrackClearSectionFlags(void);
extern void TrackRefreshWindows(void);
extern void ObjSortActive(s32);
extern u32 gTrackPlacements;
extern s32 gPropKnockedBitCount;
extern u32 *gTrackSectionInit;
extern u32 gPlayerSectionId[];
extern u32 gSectionObjCountBuf[];

/* TrackObjectsInit for a restart at section sectionId: also frees the anim
   pool and the 0xA00 task class, takes the section table from the descriptor desc,
   resets both players' windows to sectionId, clears the knocked-prop bits and
   reloads the per-section object counts. */
void TrackObjectsRestart(TrackDesc *desc, s32 sectionId)
{
    s32 i, j;
    u32 sections, sectionAddr;

    AnimInitPool();
    TaskKillClass(0xA00, 0xA00);
    ObjPoolInit();
    TrackClearSectionFlags();
    MtxEulerTransInv(gCamera->angle, &gCamera->eye.x, (MtxF34 *)gCamera->mtx); /* Camera.mtx has MtxF34 layout */
    sections = desc->sections;
    sectionAddr = sections + ((u32)sectionId << 4);
    gTrackSections = (TrackSection *)sections; /* section addresses are integer sums here, as in retail */
    for (i = 0; i < 2; i++) {
        gWindowBackCount[i] = 0;
        gWindowAheadCount[i] = 0;
        gPlayerSectionId[i] = sectionId;
        gWindowBackEndId[i] = sectionId;
        gWindowAheadEndId[i] = sectionId;
        gWindowBackEnd[i] = (TrackSection *)sectionAddr;
        gWindowAheadEnd[i] = (TrackSection *)sectionAddr;
        gPlayerSection[i] = (TrackSection *)sectionAddr;
    }
    for (j = 0; j < gPropKnockedBitCount >> 5; j++)
        gPropKnockedBits[j] = 0;
    for (j = 0; j <= gTrackSectionCount; j++)
        gSectionObjCountBuf[j] = gTrackSectionInit[j];
    TrackSpawnPlacements((u32 *)gTrackPlacements); /* gTrackPlacements holds the list address */
    TrackRefreshWindows();
    ObjResolveLinks(ObjActivateInside(0), 0);
    ObjSortActive(0);
}
