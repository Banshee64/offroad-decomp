/* Front-end overlay: the credits scroll (0x80313C80-0x803140A0). One retail
 * object: pad words follow it. */
/* module: 0x80313C80 0x803140A0 */
/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_race.h"
#include "offroad_racer.h"
#include "offroad_draw.h"
#include "offroad_names.h"
#include "offroad_sound.h"

extern DrawBlit *gFullScreenSprite;
extern void (*gFrameFuncRace)(void);
extern s32 gStartTime, gDemoRacer, gNewRecordRank;
extern void TextSetFont(s32);
extern void SkyDraw(s32);
extern void ObjSortAll(s32);
extern void ObjDrawAll(void);
extern void CameraStartKeyTrack(void);
extern void RaceSetupEntrants(void);
extern void RaceChooseAiTrucks(void);
extern void ClockClear(void);
extern void DemoRaceStartTask(void);

/* Credits lines, four words each: y in scroll space (-1 ends the list),
 * font, palette and the text address. Read as a word table: the y
 * reads must not pass the gTextPalette store (retail order). */
extern s32 gFeCreditLines[];
extern s32 gFeCreditsTimer;
extern void FeRecordSceneInit(void);
extern void FeLogoZoomOutStep(void);

/* Shared setup: a 240-frame countdown in gFeCreditsTimer, FeRecordSceneInit and
 * the keyframe camera. */
void FeCreditsSetup(void)
{
    gFeCreditsTimer = 240;
    FeRecordSceneInit();
    CameraStartKeyTrack();
}

void FeCreditsStub(void)
{
}

/* Draw the sky and objects until gFeCreditsTimer counts down to 0, then clear
 * the pads, kill the front-end tasks and start the attract-mode demo race
 * (DemoRaceStartTask, start time 30, game mode 1). */
void FeCreditsToDemoTask(void)
{
    for (;;) {
        SkyDraw(2);
        FeCreditsStub();
        ObjSortAll(0);
        ObjDrawAll();
        if (--gFeCreditsTimer != 0) {
            TaskWait(0, 1);
            continue;
        }
        GfxFullScreenQuad();
        gPadInputPressed[0] &= 0xC083;
        gPadInputPressed[1] &= 0xC083;
        TaskKillClass(0xC000, 0xC000);
        TaskWait(0, 2);
        TaskCreate(DemoRaceStartTask, 0xC000);
        gFrameFunc = gFrameFuncRace;
        ClockClear();
        gStartTime = 30;
        gGameMode = 1;
        TaskExit();
    }
}

/* Like the credits without text: run the scene for 240 frames, then hand
 * over to FeCreditsToDemoTask with 30 frames. */
void FeCreditsIdleTask(void)
{
    gSpriteQuad = gFullScreenSprite;
    FeCreditsSetup();
    for (;;) {
        SkyDraw(2);
        FeCreditsStub();
        ObjSortAll(0);
        ObjDrawAll();
        FeLogoZoomOutStep();
        if (--gFeCreditsTimer != 0) {
            TaskWait(0, 1);
            continue;
        }
        gFeCreditsTimer = 30;
        TaskCreateRaw(FeCreditsToDemoTask, 0xC000);
        TaskExit();
    }
}

/* Credits: lay the lines out from y 400 (gaps after font 0 palette 0 and
 * 96 lines and font 1 palette 64 lines), then scroll them up one row a
 * frame over the sky and objects, drawing the lines with y 1-399, until
 * the offset passes -3799; then reset the racer trucks and start
 * FeCreditsToDemoTask. */
void FeCreditsScrollTask(void)
{
    s32 *line;
    s32 y; /* line y while laying out, then the scroll offset */

    line = gFeCreditLines;
    gDemoRacer = 0;
    gSpriteQuad = gFullScreenSprite;
    y = 400;
    RaceSetupEntrants();
    RaceChooseAiTrucks();
    RacerSpawnTruckObjs(gRacerTrucks, gNumRacers);
    FeCreditsSetup();
    SoundStart(438, gEffectsVolume);
    do {
        line[0] = y;
        if (line[5] == 0) {
            if (line[6] == 0) {
                y += 35;
            }
            if (line[6] == 96) {
                y += 150;
            }
        }
        if (line[5] == 1 && line[6] == 64) {
            y += 70;
        }
        line += 4;
    } while (line[0] != -1);
    gScreenBlanked = 0;
    y = 0;
    for (;;) {
        y--;
        line = gFeCreditLines;
        do {
            if ((u32)(line[0] + y - 1) < 399) {
                TextSetFont(line[1]);
                gTextPalette = line[2];
                TextDraw(40, line[0] + y, (char *)line[3]);
            }
            line += 4;
        } while (line[0] != -1);
        SkyDraw(2);
        FeCreditsStub();
        ObjSortAll(0);
        ObjDrawAll();
        FeLogoZoomOutStep();
        if (y >= -3799) {
            TaskWait(0, 1);
            continue;
        }
        gRacerTrucks[0] = 0;
        gRacerTrucks[1] = 1;
        gRacerTrucks[2] = 2;
        gRacerTrucks[3] = 3;
        gFeCreditsTimer = 30;
        TaskCreateRaw(FeCreditsToDemoTask, 0xC000);
        SoundStopAll();
        gNewRecordRank = -1;
        TaskExit();
    }
}
