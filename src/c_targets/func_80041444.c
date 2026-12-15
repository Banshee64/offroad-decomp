/* kmc-flags: -g */
/* Runs one setup frame for each of the two player views, then hands the frame loop to FrameTwoPlayer. */
#include "offroad_scene.h"
#include "offroad_camera.h"
#include "offroad_race.h"
#include "offroad_draw.h"
#include "offroad_os.h"
extern s32 gPausePlayer;
extern s32 D_8009639C; /* write-only: set to 1 at every frame end, never read */
extern u32 gFrameCount;
extern u32 gPlayerSectionId[];
extern void FrameTwoPlayer(void), GfxBeginFrame(s32), TaskRunAll(void);
extern void RacerUpdateCells(s32);
extern void SpriteDrawFullScreen(void), SkyDraw(s32), ObjSortAll(s32);
extern void ObjDrawAll(void), ObjDeactivateOutside(s32), ObjChildrenUnresolve(void);
extern void TextFlushBatch(void);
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
    if (gTrackSections[gPlayerSectionId[gViewIndex]].flags & 4) SpriteDrawFullScreen();
    else SkyDraw(0);
    ObjSortAll(gViewIndex);
    ObjDrawAll();
    if (!gPausePlayer && (u32)(gGameMode - 3) < 2) {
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
    if (gTrackSections[gPlayerSectionId[gViewIndex]].flags & 4) SpriteDrawFullScreen();
    else SkyDraw(0);
    ObjSortAll(gViewIndex);
    ObjDrawAll();
    if (!gPausePlayer && (u32)(gGameMode - 3) < 2) {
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
