/* kmc-flags: -g */
/* Runs one setup frame for each of the two player views, then hands the frame loop to FrameTwoPlayer. */
#include "offroad_types.h"
extern s32 gFrameTicks, gViewIndex, gPausePlayer, D_8009639C;
extern u32 gFrameParity, gGameMode, gFrameCount;
extern u8 gCameras[], D_80094AB8[];
extern void *gCamera;
extern u32 gPlayerSectionId[];
extern u32 *gTrackSections;
extern void (*gFrameFunc)(void);
extern void FrameTwoPlayer(void), GfxBeginFrame(s32), TaskRunAll(void);
extern s32 ObjActivateInside(s32), GfxWaitIdle(s32);
extern void ObjResolveLinks(s32, s32), RacerUpdateCells(s32);
extern void SpriteDrawFullScreen(void), SkyDraw(s32), ObjSortAll(s32);
extern void ObjDrawAll(void), ObjDeactivateOutside(s32), ObjChildrenUnresolve(void);
extern void HudDrawRace1P(u32), TextFlushBatch(void);
extern void GfxEndList(void), func_80048358(void);

void FrameTwoPlayerStart(void)
{
    s32 count;

    gFrameTicks = 2;
    TaskRunAll();
    gFrameParity = 0;
    gViewIndex = 0;
    gCamera = gCameras;
    GfxBeginFrame(1);
    count = ObjActivateInside(gViewIndex);
    ObjResolveLinks(count, gViewIndex);
    RacerUpdateCells(gViewIndex);
    if (gTrackSections[gPlayerSectionId[gViewIndex] * 4] & 4) SpriteDrawFullScreen();
    else SkyDraw(0);
    ObjSortAll(gViewIndex);
    ObjDrawAll();
    if (!gPausePlayer && gGameMode - 3 < 2) {
        HudDrawRace1P(gFrameParity);
    }
    GfxWaitIdle(0);
    GfxEndList();
    gFrameParity = 1;
    gViewIndex = 1;
    gCamera = D_80094AB8;
    GfxBeginFrame(1);
    count = ObjActivateInside(gViewIndex);
    ObjResolveLinks(count, gViewIndex);
    RacerUpdateCells(gViewIndex);
    if (gTrackSections[gPlayerSectionId[gViewIndex] * 4] & 4) SpriteDrawFullScreen();
    else SkyDraw(0);
    ObjSortAll(gViewIndex);
    ObjDrawAll();
    if (!gPausePlayer && gGameMode - 3 < 2) {
        HudDrawRace1P(gFrameParity);
    }
    ObjDeactivateOutside(1 - gViewIndex);
    ObjChildrenUnresolve();
    TextFlushBatch();
    GfxWaitIdle(0);
    GfxEndList();
    D_8009639C = 1;
    func_80048358();
    gFrameFunc = FrameTwoPlayer;
    gFrameCount++;
    gFrameParity ^= 1;
}
