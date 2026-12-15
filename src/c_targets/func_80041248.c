/* kmc-flags: -g */
#include "offroad_dma_matching.h"
#include "offroad_camera.h"
#include "offroad_race.h"
#include "offroad_draw.h"
extern volatile s32 gRetraceCount, gPausePlayer;
extern volatile s32 D_8009639C; /* write-only: set to 1 at every frame end, never read */
extern volatile u32 gFrameCount;
extern u32 gPlayerSectionId[];
extern void GfxBeginFrame(s32), PadUpdateControls(void), PadRaceViewRadioButtons(void);
extern s32 PauseUpdate(s32);
extern void TaskRunAll(void);
extern void RacerUpdateCells(s32);
extern void SpriteDrawFullScreen(void), SkyDraw(s32), ObjSortAll(s32);
extern void ObjDrawAll(void), ObjDeactivateOutside(s32), ObjChildrenUnresolve(void);
extern void TextFlushBatch(void), PauseMenuDraw(s32);
extern void GfxEndList(void), FrameEndStub(void);

/* One-player frame: pads, pause check and tasks, then (unless a task changed
 * the frame function) object activation on alternate frames, sky or full-
 * screen sprite, objects, the race HUD, text and pause menu; wait for
 * gMinRetraces retraces, end the list and flip the parity. */
void FrameOnePlayer(void)
{
    s32 elapsed = gRetraceCount;
    gRetraceCount = 0;
    gViewIndex = 0;
    gFrameTicks = elapsed;
    GfxBeginFrame(0);
    PadUpdateControls();
    if (!PauseUpdate(0)) {
        PadRaceViewRadioButtons();
        TaskRunAll();
    }
    PadStartRead();
    if (gFrameFunc == FrameOnePlayer) {
        if (!gFrameParity) {
            ObjDeactivateOutside(0);
            ObjChildrenUnresolve();
        } else {
            ObjResolveLinks(ObjActivateInside(0), 0);
        }
        RacerUpdateCells(0);
        {
            s32 current = gFrameTicks;
            s32 maximum = gFrameTicksMax;
            if ((s32)((u32)current - (u32)maximum) > 0) gFrameTicksMax = current;
        }
        if (gTrackSections[gPlayerSectionId[0]].flags & 4) SpriteDrawFullScreen();
        else SkyDraw(0);
        ObjSortAll(0);
        ObjDrawAll();
        if (!gPausePlayer && (u32)(gGameMode - 3) < 2) HudDrawRace1P(0);
        TextFlushBatch();
        PauseMenuDraw(0);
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
