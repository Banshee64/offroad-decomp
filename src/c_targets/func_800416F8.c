/* kmc-flags: -g */
#include "offroad_dma_matching.h"
#include "offroad_camera.h"
#include "offroad_race.h"
#include "offroad_draw.h"
extern volatile s32 gRetraceCount, gPausePlayer;
extern volatile u32 gFrameCount;
extern volatile s32 D_8009639C; /* write-only: set to 1 at every frame end, never read */
extern u32 gPlayerSectionId[];
extern void GfxBeginFrame(s32), PadUpdateControls(void), PadRaceViewRadioButtons(void);
extern s32 PauseUpdate(s32);
extern void TaskRunAll(void);
extern void RacerUpdateCells(s32);
extern void SpriteDrawFullScreen(void), SkyDraw(s32), ObjSortAll(s32);
extern void ObjDrawAll(void), ObjDeactivateOutside(s32), ObjChildrenUnresolve(void);
extern void TextFlushBatch(void), PauseMenuDraw(s32);
extern void GfxEndList(void), FrameEndStub(void);
/* Two-player frame: pads, pause check and tasks, then draw the view selected
 * by the frame parity (its camera, objects, sky and 2P HUD) and the pause
 * menu; wait for gMinRetraces retraces, end the list and flip the parity so
 * the views alternate. */
void FrameTwoPlayer(void)
{
    s32 elapsed = gRetraceCount;
    gRetraceCount = 0;
    gFrameTicks = elapsed;
    GfxBeginFrame(1);
    PadUpdateControls();
    if (!PauseUpdate(1)) {
        PadRaceViewRadioButtons();
        TaskRunAll();
    }
    PadStartRead();
    if (gFrameFunc == FrameTwoPlayer) {
        u32 frame;
        Camera *camera;
        Camera *base;
        s32 view;
        frame = gFrameParity;
        base = gCameras;
        camera = (Camera *)(frame * 72 + (unsigned long)base); /* integer sum, as in retail */
        gViewIndex = frame;
        gCamera = camera;
        {
            s32 searchCount = ObjActivateInside(frame);
            ObjResolveLinks(searchCount, gViewIndex);
        }
        view = gViewIndex;
        RacerUpdateCells(view);
        if (gTrackSections[gPlayerSectionId[gViewIndex]].flags & 4) SpriteDrawFullScreen();
        else SkyDraw(0);
        view = gViewIndex;
        ObjSortAll(view);
        ObjDrawAll();
        ObjDeactivateOutside(1 - gViewIndex);
        ObjChildrenUnresolve();
        if (!gPausePlayer && (u32)(gGameMode - 3) < 2) {
            view = gFrameParity;
            HudDrawRace2P(view);
        }
        TextFlushBatch();
        PauseMenuDraw(1);
        GfxWaitIdle(0);
        {
            s32 now = gRetraceCount;
            s32 limit = gMinRetraces;
            if (now < limit) {
                do { now = gRetraceCount; } while (now < limit);
            }
        }
        GfxEndList();
        D_8009639C = 1;
        FrameEndStub();
        {
            u32 frames = gFrameCount;
            u32 parity = gFrameParity;
            gFrameCount = frames + 1;
            gFrameParity = parity ^ 1;
        }
    }
}
