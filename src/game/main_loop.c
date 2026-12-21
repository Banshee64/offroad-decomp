/* Main loop, frame functions, retrace callback and pause menu
 * (0x80041030-0x80041F50).
 * One retail object: a pad word follows it. */
/* module: 0x80041030 0x80041F50 */
/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_race.h"
#include "offroad_os.h"
#include "offroad_dma_matching.h"
#include "offroad_camera.h"
#include "offroad_draw.h"
#include "offroad_scene.h"
#include "offroad_scheduler_matching.h"
#include "offroad_sequencer.h"

extern void VideoInit(void), RetraceCallback(void);
extern volatile s32 gRetraceCount;
extern u8 gAssetRomTable[];
extern void AssetLoadHudFonts(void), PadInit(void), TaskInit(void);
extern void BootStub(void), BootClearWriteOnlyFlags(void);
extern void GameStateInit(void), GameMainStub(void);
extern void ClockClear(void), GameModeStartTask(void);
extern void GameLoop(void);
extern s32 gFrameEndFlag; /* write-only: set to 1 at every frame end, never read */
extern u32 gFrameCount;
extern void GfxBeginFrame(s32), PadUpdateControls(void), PadRaceViewRadioButtons(void);
extern void TaskRunAll(void), TextFlushBatch(void);
extern void GfxEndList(void), FrameEndStub(void);
extern s32 gPausePlayer;
extern u32 gPlayerSectionId[];
extern s32 PauseUpdate(s32);
extern void RacerUpdateCells(s32);
extern void SpriteDrawFullScreen(void), SkyDraw(s32), ObjSortAll(s32);
extern void ObjDrawAll(void), ObjDeactivateOutside(s32), ObjChildrenUnresolve(void);
extern void PauseMenuDraw(s32);
extern void FrameTwoPlayer(void);
extern void ClockTick(void);
extern s32 PauseMenuUpdate(void), PauseCheckStart(s32);
extern s32 gPauseSelection;
extern void SeqRequestPauseAll(s32, s32);
extern void SeqRequestResumeAll(s32);
extern char gTextPaused[], gTextContinue[], gTextQuit[];
extern char gTextQuitQuery[], gTextNo[], gTextYes[];
extern void TextSetFont(s32);

/* Game entry: start video and wait five retraces, set up the asset table,
 * fonts, pads, tasks, sound and game state, then start GameModeStartTask and
 * run the main loop. */
void GameMain(void)
{
    VideoInit();
    VideoSetTickCallback(RetraceCallback);
    while (gRetraceCount < 5) {}
    gRetraceCount = 0;
    AssetTableSet((AssetEntry *)gAssetRomTable, 41); /* the ROM table holds AssetEntry records */
    AssetLoadHudFonts();
    PadInit();
    TaskInit();
    BootStub();
    BootClearWriteOnlyFlags();
    SoundInit();
    MasterVolumeInit();
    GameStateInit();
    gNumPlayers = 1;
    GameMainStub();
    ClockClear();
    PadStartRead();
    TaskCreate(GameModeStartTask, 0xD000);
    gFrameFunc = gFrameFuncDefault;
    GameLoop();
}

/* Main loop: call the current frame function forever. */
void GameLoop(void)
{
    for (;;) {
        gFrameFunc();
    }
}

/* Frame function without a 3D scene: run the tasks and pads, flush the text
 * batch, wait for at least gMinRetraces retraces, end the display list and
 * flip the frame parity. */
void FrameNoScene(void)
{
    s32 elapsed = gRetraceCount;
    gRetraceCount = 0;
    gFrameTicks = elapsed;
    GfxBeginFrame(0);
    {
        s32 current = gFrameTicks;
        s32 maximum = gFrameTicksMax;
        if ((s32)((u32)current - (u32)maximum) > 0) gFrameTicksMax = current;
    }
    PadUpdateControls();
    PadRaceViewRadioButtons();
    TaskRunAll();
    PadStartRead();
    TextFlushBatch();
    GfxWaitIdle(0);
    {
        s32 now = gRetraceCount;
        s32 limit = gMinRetraces;
        if (now < limit) {
            do { now = gRetraceCount; } while (now < limit);
        }
    }
    GfxEndList();
    gFrameEndFlag = 1;
    FrameEndStub();
    {
        u32 frames = gFrameCount;
        u32 parity = gFrameParity;
        gFrameCount = frames + 1;
        gFrameParity = parity ^ 1;
    }
}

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
        gFrameEndFlag = 1;
        FrameEndStub();
        {
            u32 frames = gFrameCount;
            u32 parity = gFrameParity;
            gFrameCount = frames + 1;
            gFrameParity = parity ^ 1;
        }
    }
}

/* Runs one setup frame for each of the two player views, then hands the frame loop to FrameTwoPlayer. */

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
    gFrameEndFlag = 1;
    FrameEndStub();
    gFrameFunc = FrameTwoPlayer;
    gFrameCount++;
    gFrameParity ^= 1;
}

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
        gFrameEndFlag = 1;
        FrameEndStub();
        {
            u32 frames = gFrameCount;
            u32 parity = gFrameParity;
            gFrameCount = frames + 1;
            gFrameParity = parity ^ 1;
        }
    }
}

/* Retrace callback: tick the race clock unless paused, count the retrace,
 * and drop gMinRetraces back to 2 when it reached 5 or more. */
void RetraceCallback(void)
{
    if (!gPausePlayer) ClockTick();
    {
        u32 ticks = gRetraceCount;
        u32 limit = gMinRetraces;
        gRetraceCount = ticks + 1;
        (void)gRetraceCount;
        if (limit >= 5) gMinRetraces = 2;
    }
}

/* Pause handling for the frame: run the pause menu while paused, else check
 * for a pause press. Returns nonzero while the game is paused. */
s32 PauseUpdate(s32 mode)
{
    s32 result;
    if (gPausePlayer) result = PauseMenuUpdate();
    else result = PauseCheckStart(mode);
    return result;
}

/* Pause check (race mode 3, screen shown): player 1's start button, or
 * either player's when allowSecond, stops the rumble, pauses the sequences
 * (SeqRequestPauseAll(1, 3)) and opens the pause menu for that player.
 * Returns gPausePlayer (0 if not paused). */
s32 PauseCheckStart(s32 allowSecond)
{
    s32 result;
    if (gGameMode != 3 || gScreenBlanked != 0) {
        result = 0;
    } else {
        if (allowSecond == 0) {
            if (gPadInputPressed[0] & 4) {
                RumbleStop(0);
                RumbleStop(1);
                SeqRequestPauseAll(1, 3);
                gPausePlayer = 1;
                gPauseSelection = 0;
            }
        } else if (gPadInputPressed[0] & 4) {
            RumbleStop(0);
            RumbleStop(1);
            SeqRequestPauseAll(1, 3);
            gPausePlayer = 1;
            gPauseSelection = 0;
        } else if (gPadInputPressed[1] & 4) {
            RumbleStop(0);
            RumbleStop(1);
            SeqRequestPauseAll(1, 3);
            gPausePlayer = 2;
            gPauseSelection = 0;
        }
        result = gPausePlayer;
    }
    return result;
}

/* gPausePlayer is 1-based: retail indexes from the word before
 * gPadInputPressed (0x800903B8, also gRearAxleBaseLoad's address). */
#define PAUSE_PAD_PRESSED ((volatile u32 *)gPadInputPressed - 1)

/* Pause menu input for gPausePlayer (1-based, so
 * PAUSE_PAD_PRESSED[gPausePlayer] is that player's gPadInputPressed word):
 * button 4 or 0x20 confirms (Continue resumes the sequences, Quit asks, No
 * goes back, Yes resets to the front end); pad bits 0x02000000 /
 * 0x04000000 move between the two choices. Returns gPausePlayer. */
s32 PauseMenuUpdate(void)
{
    s32 selection;
    s32 result = gPausePlayer;
    if (result >= 0) {
        if ((PAUSE_PAD_PRESSED[gPausePlayer] & 4) || (PAUSE_PAD_PRESSED[gPausePlayer] & 0x20)) {
            selection = gPauseSelection;
            if (selection == 1) {
                gPauseSelection = 2;
                SoundPlay(0x43B);
            } else if (selection == 2) {
                gPauseSelection = 0;
                SoundPlay(0x43B);
            } else if (selection == 3) {
                SoundStopAll();
                GfxFullScreenQuad();
                GameStateInit();
                GfxBeginFrame(0);
                GfxWaitIdle(0);
                GfxEndList();
                GfxBeginFrame(0);
                GfxWaitIdle(0);
                GfxEndList();
                TaskInit();
                TaskCreate(GameModeStartTask, 0xD000);
                gGameMode = 2;
                gPausePlayer = 0;
                gFrameFunc = gFrameFuncDefault;
            } else {
                SeqRequestResumeAll(1);
                gPausePlayer = 0;
            }
        }
        if ((PAUSE_PAD_PRESSED[gPausePlayer] & 0x02000000) && gPauseSelection == 0) {
            SoundPlay(0x42F);
            gPauseSelection = 1;
        }
        if ((PAUSE_PAD_PRESSED[gPausePlayer] & 0x04000000) && gPauseSelection == 1) {
            SoundPlay(0x42F);
            gPauseSelection = 0;
        }
        if ((PAUSE_PAD_PRESSED[gPausePlayer] & 0x02000000) && gPauseSelection == 2) {
            SoundPlay(0x42F);
            gPauseSelection = 3;
        }
        if ((PAUSE_PAD_PRESSED[gPausePlayer] & 0x04000000) && gPauseSelection == 3) {
            SoundPlay(0x42F);
            gPauseSelection = 2;
        }
        result = gPausePlayer;
    }
    return result;
}

/* Draw the pause menu ("paused" continue/quit, or the quit query no/yes)
 * with the selection highlighted in palette 32; in two-player mode (mode
 * set) only on the other player's view. */
void PauseMenuDraw(s32 mode)
{
    s32 pause = gPausePlayer;
    if ((pause == 0) | (pause < 0)) return;
    TextSetFont(0);
    {
        u32 flags = gTextFlags;
        gTextPalette = 0;
        gTextFlags = flags | 4;
    }
    if (mode && gViewIndex == gPausePlayer - 1) return;
    switch (gPauseSelection) {
    case 0:
        TextDraw(256, 170, gTextPaused);
        gTextPalette = 32;
        TextDraw(256, 200, gTextContinue);
        gTextPalette = 0;
        TextDraw(256, 230, gTextQuit);
        break;
    case 1:
        TextDraw(256, 170, gTextPaused);
        gTextPalette = 0;
        TextDraw(256, 200, gTextContinue);
        gTextPalette = 32;
        TextDraw(256, 230, gTextQuit);
        break;
    case 2:
        TextDraw(256, 170, gTextQuitQuery);
        gTextPalette = 32;
        TextDraw(256, 200, gTextNo);
        gTextPalette = 0;
        TextDraw(256, 230, gTextYes);
        break;
    case 3:
        TextDraw(256, 170, gTextQuitQuery);
        gTextPalette = 0;
        TextDraw(256, 200, gTextNo);
        gTextPalette = 32;
        TextDraw(256, 230, gTextYes);
        break;
    }
}
