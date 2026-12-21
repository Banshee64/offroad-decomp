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
extern s32 D_8031E760[];
extern s32 D_80322C9C;
extern void func_8030EAC8(void);
extern void func_80315F70(void);

/* Shared setup: a 240-frame countdown in D_80322C9C, func_8030EAC8 and
 * the keyframe camera. */
void func_80313C80(void)
{
    D_80322C9C = 240;
    func_8030EAC8();
    CameraStartKeyTrack();
}

void func_80313CB4(void)
{
}

/* Draw the sky and objects until D_80322C9C counts down to 0, then clear
 * the pads, kill the front-end tasks and start the attract-mode demo race
 * (DemoRaceStartTask, start time 30, game mode 1). */
void func_80313CBC(void)
{
    for (;;) {
        SkyDraw(2);
        func_80313CB4();
        ObjSortAll(0);
        ObjDrawAll();
        if (--D_80322C9C != 0) {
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
 * over to func_80313CBC with 30 frames. */
void func_80313DCC(void)
{
    gSpriteQuad = gFullScreenSprite;
    func_80313C80();
    for (;;) {
        SkyDraw(2);
        func_80313CB4();
        ObjSortAll(0);
        ObjDrawAll();
        func_80315F70();
        if (--D_80322C9C != 0) {
            TaskWait(0, 1);
            continue;
        }
        D_80322C9C = 30;
        TaskCreateRaw(func_80313CBC, 0xC000);
        TaskExit();
    }
}

/* Credits: lay the lines out from y 400 (gaps after font 0 palette 0 and
 * 96 lines and font 1 palette 64 lines), then scroll them up one row a
 * frame over the sky and objects, drawing the lines with y 1-399, until
 * the offset passes -3799; then reset the racer trucks and start
 * func_80313CBC. */
void func_80313E80(void)
{
    s32 *line;
    s32 y; /* line y while laying out, then the scroll offset */

    line = D_8031E760;
    gDemoRacer = 0;
    gSpriteQuad = gFullScreenSprite;
    y = 400;
    RaceSetupEntrants();
    RaceChooseAiTrucks();
    RacerSpawnTruckObjs(gRacerTrucks, gNumRacers);
    func_80313C80();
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
        line = D_8031E760;
        do {
            if ((u32)(line[0] + y - 1) < 399) {
                TextSetFont(line[1]);
                gTextPalette = line[2];
                TextDraw(40, line[0] + y, (char *)line[3]);
            }
            line += 4;
        } while (line[0] != -1);
        SkyDraw(2);
        func_80313CB4();
        ObjSortAll(0);
        ObjDrawAll();
        func_80315F70();
        if (y >= -3799) {
            TaskWait(0, 1);
            continue;
        }
        gRacerTrucks[0] = 0;
        gRacerTrucks[1] = 1;
        gRacerTrucks[2] = 2;
        gRacerTrucks[3] = 3;
        D_80322C9C = 30;
        TaskCreateRaw(func_80313CBC, 0xC000);
        SoundStopAll();
        gNewRecordRank = -1;
        TaskExit();
    }
}
