/* kmc-flags: -g */
#include "offroad_types.h"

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

void TrackObjectsRestart(u32 *state, s32 slot)
{
    s32 i, j;
    u32 base, value;

    AnimInitPool();
    TaskKillClass(0xA00, 0xA00);
    ObjPoolInit();
    TrackClearSectionFlags();
    MtxEulerTransInv(gCamera, gCamera + 0x3C, gCamera + 0xC);
    base = state[3];
    value = base + ((u32)slot << 4);
    gTrackSections = base;
    for (i = 0; i < 2; i++) {
        gWindowBackCount[i] = 0;
        gWindowAheadCount[i] = 0;
        gPlayerSectionId[i] = slot;
        gWindowBackEndId[i] = slot;
        gWindowAheadEndId[i] = slot;
        gWindowBackEnd[i] = value;
        gWindowAheadEnd[i] = value;
        gPlayerSection[i] = value;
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
