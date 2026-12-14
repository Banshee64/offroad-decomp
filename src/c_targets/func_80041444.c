/* kmc-flags: -g */
/* Runs one setup frame for each of the two player views, then hands the frame loop to FrameTwoPlayer. */
#include "offroad_scene.h"
extern s32 gFrameTicks, gViewIndex, gPausePlayer;
extern s32 D_8009639C; /* write-only: set to 1 at every frame end, never read */
extern u32 gFrameParity, gGameMode, gFrameCount;
extern Camera gCameras[];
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
extern void GfxEndList(void), FrameEndStub(void);

/* First two-player frame: run the tasks once with 2 ticks, draw both views
 * back to back (each with its camera, objects, sky and HUD), then switch the
 * frame function to FrameTwoPlayer. */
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
    gCamera = &gCameras[1];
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
    FrameEndStub();
    gFrameFunc = FrameTwoPlayer;
    gFrameCount++;
    gFrameParity ^= 1;
}
