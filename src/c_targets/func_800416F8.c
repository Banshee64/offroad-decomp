/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern volatile s32 gRetraceCount, gFrameTicks, gViewIndex, gPausePlayer;
extern volatile u32 gFrameParity, gGameMode, gFrameCount;
extern volatile s32 gMinRetraces;
extern volatile s32 D_8009639C; /* write-only: set to 1 at every frame end, never read */
extern u8 gCameras[];
extern void *gCamera;
extern u32 gPlayerSectionId[];
extern u32 *gTrackSections;
extern void (*volatile gFrameFunc)(void);
extern void GfxBeginFrame(s32), PadUpdateControls(void), PadRaceViewRadioButtons(void);
extern s32 PauseUpdate(s32);
extern void TaskRunAll(void), PadStartRead(void);
extern s32 ObjActivateInside(s32);
extern void ObjResolveLinks(s32, s32), RacerUpdateCells(s32);
extern void SpriteDrawFullScreen(void), SkyDraw(s32), ObjSortAll(s32);
extern void ObjDrawAll(void), ObjDeactivateOutside(s32), ObjChildrenUnresolve(void);
extern void HudDrawRace2P(u32), TextFlushBatch(void), PauseMenuDraw(s32);
extern s32 GfxWaitIdle(s32);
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
        u8 *camera;
        u8 *base;
        s32 view;
        frame = gFrameParity;
        base = gCameras;
        camera = (u8 *)(frame * 72 + (unsigned long)base);
        gViewIndex = frame;
        gCamera = camera;
        {
            s32 searchCount = ObjActivateInside(frame);
            ObjResolveLinks(searchCount, gViewIndex);
        }
        view = gViewIndex;
        RacerUpdateCells(view);
        if (gTrackSections[gPlayerSectionId[gViewIndex] * 4] & 4) SpriteDrawFullScreen();
        else SkyDraw(0);
        view = gViewIndex;
        ObjSortAll(view);
        ObjDrawAll();
        ObjDeactivateOutside(1 - gViewIndex);
        ObjChildrenUnresolve();
        if (!gPausePlayer && gGameMode - 3 < 2) {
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
