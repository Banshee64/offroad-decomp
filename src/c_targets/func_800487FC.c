/* kmc-flags: -g */
#include "offroad_track.h"

extern void AnimInitPool(void), TaskKillClass(s32, s32);
extern void ObjPoolInit(void), TrackClearSectionFlags(void);
extern void MtxEulerTransInv(u8 *, u8 *, u8 *);
extern void TrackSpawnPlacements(u32), TrackRefreshWindows(void);
extern u32 ObjActivateInside(s32);
extern void ObjResolveLinks(u32, s32), ObjSortActive(s32);
extern u8 *gCamera;
extern u32 gTrackPlacements, gTrackSections;
extern s32 gPropKnockedBitCount, gTrackSectionCount;
extern u32 *gTrackSectionInit;
extern u32 gWindowBackCount[], gWindowAheadCount[], gPlayerSectionId[], gWindowBackEndId[];
extern u32 gWindowAheadEndId[], gWindowBackEnd[], gWindowAheadEnd[], gPlayerSection[];
extern u32 gPropKnockedBits[], gSectionObjCountBuf[];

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
    MtxEulerTransInv(gCamera, gCamera + 0x3C, gCamera + 0xC);
    sections = desc->sections;
    sectionAddr = sections + ((u32)sectionId << 4);
    gTrackSections = sections;
    for (i = 0; i < 2; i++) {
        gWindowBackCount[i] = 0;
        gWindowAheadCount[i] = 0;
        gPlayerSectionId[i] = sectionId;
        gWindowBackEndId[i] = sectionId;
        gWindowAheadEndId[i] = sectionId;
        gWindowBackEnd[i] = sectionAddr;
        gWindowAheadEnd[i] = sectionAddr;
        gPlayerSection[i] = sectionAddr;
    }
    for (j = 0; j < gPropKnockedBitCount >> 5; j++)
        gPropKnockedBits[j] = 0;
    for (j = 0; j <= gTrackSectionCount; j++)
        gSectionObjCountBuf[j] = gTrackSectionInit[j];
    TrackSpawnPlacements(gTrackPlacements);
    TrackRefreshWindows();
    ObjResolveLinks(ObjActivateInside(0), 0);
    ObjSortActive(0);
}
