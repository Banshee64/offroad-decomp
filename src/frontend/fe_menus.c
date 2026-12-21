/* Front-end overlay: the last retail object (0x80315AD0-0x8031D0B0): the
 * intro logo zoom, Controller Pak save and note screens, message pages,
 * the saved-game list, circuit records, option menus and adjusters,
 * Controller Pak load/save of times and options, game starts, menu text
 * and the menu task. One translation unit: string literals are shared
 * across the whole range and its .rodata runs in source order. .data
 * (0x8031EBD0-0x803204D0) and .rodata (0x80320E60-0x803222D8) compile to
 * the retail bytes. */
/* module: 0x80315AD0 0x8031D0B0 */
/* kmc-flags: -g */
/* kmc-rodata: 0x80320E60 */
#include "offroad_types.h"
#include "offroad_os.h"
#include "offroad_race.h"
#include "offroad_racer.h"
#include "offroad_draw.h"
#include "offroad_names.h"
#include "offroad_sound.h"
#include "offroad_object.h"
#include "offroad_scene.h"
#include "offroad_camera.h"
#include "offroad_track.h"

/* A menu line: text at (x, y); the cursor arrows sit at +-cursorX. func
 * is called with -1/+1 for left/right when it is in the adjuster list
 * gFeAdjusters, else with no argument on A; (void *)-2 means "back". */
typedef struct FeMenuItem {
    /* 0x00 */ s32 x; /* -1: the cursor cannot move off this line (a list drawn by update) */
    /* 0x04 */ s32 y;
    /* 0x08 */ s32 cursorX;
    /* 0x0C */ s32 cursorY;
    /* 0x10 */ char *text;
    /* 0x14 */ void (*func)();
} FeMenuItem; /* 0x18 bytes */

/* A front-end menu (overlay data): a header, then `count` items. */
typedef struct FeMenu {
    /* 0x00 */ s32 x;
    /* 0x04 */ s32 y;
    /* 0x08 */ char *title;
    /* 0x0C */ s32 players; /* 4 bits per item: 0 any pad, else pad + 1 */
    /* 0x10 */ struct FeMenu *parent;
    /* 0x14 */ s32 parentItem;
    /* 0x18 */ s32 (*update)(void); /* nonzero: run it again before drawing */
    /* 0x1C */ s32 count;
    /* 0x20 */ FeMenuItem items[0]; /* count items follow */
} FeMenu;

/* The cursor arrow tasks (FeCursorArrowTask). */
typedef struct FeCursorTask {
    GAME_TASK_HEAD
    /* 0x14 */ s32 x;
    /* 0x18 */ s32 y;
    /* 0x1C */ s32 spin; /* added to the yaw each frame */
    /* 0x20 */ s32 alive;
} FeCursorTask;

/* One saved game (0xA4 bytes) of the Controller Pak save block. */
typedef struct FeSaveSlot {
    /* 0x00 */ u8 number; /* drawn as two digits into the truck name */
    /* 0x01 */ u8 tuning[6]; /* gPlayerTuning[0].value[0..5] */
    /* 0x07 */ u8 manualShift;
    /* 0x08 */ u8 truck; /* gTruckChoice */
    /* 0x09 */ u8 circuit; /* gQualifyStage */
    /* 0x0A */ u8 race; /* gCircuitRace */
    /* 0x0B */ u8 difficulty; /* gAiDifficulty */
    /* 0x0C */ float carriedDifficulty;
    /* 0x10 */ s32 cash;
    /* 0x14 */ u32 times[36]; /* gCircuitResults */
} FeSaveSlot; /* 0xA4 bytes */

/* The 0x800-byte Controller Pak save block (PakLoadSave/PakWriteSave). */
typedef struct FePakSave {
    /* 0x000 */ s32 timesValid;
    /* 0x004 */ s32 optionsValid;
    /* 0x008 */ u32 checksum;
    /* 0x00C */ u8 slotFree[8]; /* 1: the saved-game slot is free */
    /* 0x014 */ u8 times[90 * 7]; /* best-time rows: name[3], min, sec, hund, truck */
    /* 0x28A */ u8 buttons[2][8]; /* accel..radio (7), steer sensitivity */
    /* 0x29A */ u8 effects;
    /* 0x29B */ u8 music;
    /* 0x29C */ u8 winShowTrack;
    /* 0x29D */ u8 aiPacing;
    /* 0x29E */ u8 aiDifficulty;
    /* 0x29F */ u8 speedInMph;
    /* 0x2A0 */ s8 unk2A0;
    /* 0x2A2 */ u16 inputFlags; /* gRaceInputActive >> 16 */
    /* 0x2A4 */ FeSaveSlot slots[8];
} FePakSave;

/* A best-time row as the overlay copies it (gBestTimeTables, 90 rows). */
typedef struct FeTimeRow {
    /* 0x00 */ u8 name[4];
    /* 0x04 */ s32 minutes;
    /* 0x08 */ s32 seconds;
    /* 0x0C */ s32 hundredths;
    /* 0x10 */ s32 truck;
} FeTimeRow;

extern volatile u32 gPadInputPressed[];
extern s16 gAiDifficulty, gAiPacing;
extern s32 gQualifyMode, gQualifyStage;
extern s32 gSkyChoice, gWinShowTrackSprite, gSpeedInMph;
extern s32 gMusicSetting, gEffectsSetting;
extern s32 gFirstBoot, gFirstBootMenu;
extern s32 gSteerSensitivity[];
extern s32 gPrizeLastPlace[], gPlayerCash[], gManualShift[];
extern s32 gTruckPickMap[];
extern s32 gRumblePresent[];
extern s32 gRecordTrack, gNewRecordRank;
extern s32 gContinuing, gCreditStartUnused;
extern s32 gPakNoteCreated;
extern FeTimeRow gBestTimeTables[];
extern float gTextScale;
extern s32 gTextCharMap[];
extern void (*gFrameFuncRace)(void);
extern DrawBlit *gFullScreenSprite;
extern u32 gDigitImageBase;
extern SheetDesc gHudGlyphSheetDesc;
extern char *gTrackNames[]; /* track names, in race order */
extern s32 gTimesLoaded, gOptionsLoaded, gBestTimesView, gHiddenTrackWon;
extern s32 gCircuitRace;
extern u32 gFeSheetImage;
extern s32 gSaveSlot; /* last saved-game slot, -1 for none */
extern s32 gCircuitSaved[]; /* saved season: six tuning words, then the cash */
extern s32 gTruckSlot[];          /* per player: chosen truck slot */
extern s32 gLogoMusic;
extern s32 gCircuitResults[];
extern s32 gTruckChoice[];          /* per player: its truck */
extern u32 gFeSheetPalette;
extern SheetDesc D_801FD7C0, D_80227E80, D_8025A7A0, D_802E18C0, D_802FC0A0;
extern ObjTemplate D_8016E2C8[]; /* the cursor arrow object */

extern s32 PadIsConnected(s32 port);
extern void PakReadDirectory(OSPfs *pfs, OSPfsState *records, s32 *results, s32 *count);
extern s32 PakInitPort(s32 port);
extern s32 PakIsFull(s32 port);
extern s32 PakCheckRepair(s32 port);
extern s32 PakLoadSave(s32 port, FePakSave *save);
extern s32 PakWriteSave(s32 port, FePakSave *save);
extern u32 PakSaveChecksum(FePakSave *save);
extern s32 PakDeleteNote(OSPfs *pfs, OSPfsState *note);
extern void SpriteQuadDraw3D(DrawSprite3D *input, u32 paletteBase, u32 imageBase);
extern void SpriteQuadEndStub(void);
extern void SpriteQuadSetView(s32 viewX, s32 centerY, s32 depth, s32 angleZ, s32 angleY, s32 angleX);
extern void SoundApplySettings(void);
extern void SoundApplyEffectsSetting(void);
extern void MusicPlayAtMusicVolume(s32 song);
extern void AssetLoadFrontEndBankE(void);
extern void TextSetFont(s32 font);
extern void ObjPoolInit(void);
extern SceneObject *ObjAllocClear(ObjTemplate *tmpl);
extern void ObjAddActive(SceneObject *obj);
extern void TaskExit(void);
extern void ObjDrawAll(void);
extern void SkyLoad(s32 sky);
extern void RaceSetupEntrants(void);
extern void RaceChooseAiTrucks(void);
extern void CameraTask(void);
extern void GameModeStartTask(void);
extern void CreditsStartWatchTask(void);
extern void CreditsPromptTask(void);
extern void RaceStartTask(void);
extern void FrameTwoPlayer(void);
extern char *strcpy(char *, const char *);
extern void *memcpy(void *, const void *, unsigned int);

/* Functions of the earlier front-end objects. */
extern void FrontEndAssetsInit(void);
extern void FeCreditsIdleTask(void);
extern void FeCreditsScrollTask(void);
extern void FrontEndResultsTask(void);
extern void FrontEndStateTask(void);
extern void FrontEndSplashTask(void);

/* Data of the first front-end object. */
extern char *gFeOrdinals; /* "1ST2ND3RD4TH": ordinals, three letters each */

/* This object's menus and pak notes, defined after FePakErrorReplace. */
extern FeMenu gFeMenuMain, gFeMenuOnePlayer, gFeMenuResumeEnter, gFeMenuResumeList, gFeMenuBestTimes,
    gFeMenuViewBestTimes, gFeMenuOptions, gFeMenuFeatures, gFeMenuCircuitFeatures, gFeMenuControls, gFeMenuController,
    gFeMenuDefaultControls, gFeMenuCircuit, gFeMenuRankTooLow, gFeMenuCircuitOptions, gFeMenuPakNotInserted, gFeMenuCircuitSaved,
    gFeMenuPakFullDelete, gFeMenuNotesEnter, gFeMenuNotes, gFeMenuDeleteNote, gFeMenuDataCorrupt, gFeMenuPakChanged,
    gFeMenuCheckConnection, gFeMenuNoFreeSlot, gFeMenuDeleteEnter, gFeMenuDeleteList, gFeMenuDeleteConfirm, gFeMenuSaveCircuit,
    gFeMenuLegal, gFeMenuPakDamaged, gFeMenuRepairFailed, gFeMenuReconnectFailed, gFeMenuPakRepaired, gFeMenuPakReconnected,
    gFeMenuPakFull, gFeMenuPakFullRace, gFeMenuNoPad2, gFeMenuNoPad1, gFeMenuCircuitRecords, gFeMenuHiddenTrack,
    gFeMenuConfigLoaded, gFeMenuNoConfig, gFeMenuSavingConfig, gFeMenuOverwriteConfig, gFeMenuConfigSaved, gFeMenuSavingTimes,
    gFeMenuSavingCircuit, gFeMenuLoaded, gFeMenuCircuitIntro, gFeMenuNoPak, gFeMenuNoController, gFeMenuControllerReset,
    gFeMenuOverwriteTimes, gFeMenuTimesSaved, gFeMenuTimesLoaded, gFeMenuNoTimes, gFeMenuQuitConfirm, gFeMenuButtonsRemapped,
    gFeMenuRumble2P, gFeMenuRumble1P;
extern OSPfsState gFeNotes[16];
extern void *gFeAdjusters[];

/* Overlay BSS. */
extern DrawBlit gFeBlitScratch;
extern s8 gFeGlyphs[];
extern FePakSave gFePakSave;
extern u32 gFeLogoPalette; /* logo palette */
extern s32 D_80322B7C;
extern s32 D_80322B80;
extern s32 gFeListRow; /* highlighted note / saved game */
extern s32 D_80322B8C;
extern s32 D_80322BD8;
extern s32 D_80322BF8;
extern s32 gFeMenuCursor; /* menu cursor */
extern s32 D_80322C20;
extern s32 D_80322C38;
extern u32 D_80322C40;
extern FeMenu *gFeMenu; /* current menu */
extern s32 D_80322C60;
extern s32 D_80322C68;
extern s32 gMenuScreen;
extern u32 D_80322C74;
extern u32 gFeLogoImage; /* logo image */
extern u32 D_80322C84, D_80322C8C;
extern char *gFeSavedName;
extern s32 D_80322CAC;
extern u32 D_80322CB0;
extern s32 gFeConfigPlayer;
extern u32 D_80322CC4;
extern s32 gFeMenuDone;
extern s32 gFeListCount; /* notes listed */
extern s32 gFeNoteIndex;

void FeLogoDraw(void);
s32 FePakErrorEnter(s32 error);
s32 FePakErrorReplace(s32 error);
s32 FeNoteListPage(void);
s32 FeSelectedNotePage(void);
s32 FeNotesEnter(void);
s32 FeLegalScreen(void);
s32 FeMsgPakDamaged(void);
s32 FeMsgPakReconnected(void);
s32 FeMsgReconnectFailed(void);
s32 FeMsgPakRepaired(void);
s32 FeMsgRepairFailed(void);
s32 FeMsgButtonsRemapped(void);
s32 FeMsgPakFull(void);
s32 FeMsgCircuitIntro(void);
s32 FeMsgNoPak(void);
s32 FeMsgNoController(void);
s32 FeMsgControllerReset(void);
s32 FeMsgOverwriteConfig(void);
s32 FeMsgOverwriteTimes(void);
s32 FeSavingCircuitPage(void);
s32 FeSavingConfigPage(void);
s32 FeSavingTimesPage(void);
s32 FeLoadedPage(void);
s32 FeMsgConfigSaved(void);
s32 FeMsgTimesSaved(void);
s32 FeMsgConfigLoaded(void);
s32 FeMsgTimesLoaded(void);
s32 FeHiddenTrackPage(void);
s32 FeMsgNoConfig(void);
s32 FeMsgNoTimes(void);
s32 FeMsgQuitConfirm(void);
s32 FeMsgRumble1P(void);
s32 FeMsgRumble2P(void);
s32 FeMsgCircuitSaved(void);
s32 FeMsgPakNotInserted(void);
s32 FeMsgDataCorrupt(void);
s32 FeMsgCheckConnection(void);
s32 FeMsgPakChanged(void);
s32 FeMsgPakFullDelete(void);
s32 FeMsgNoFreeSlot(void);
s32 FeSaveCircuitEnter(void);
s32 FeSaveListScreen(void);
s32 FeDeleteListEnter(void);
s32 FeDeleteConfirmPage(void);
s32 FeResumeListEnter(void);
s32 FeMsgRankTooLow(void);
s32 FeMsgNoPad1(void);
s32 FeMsgNoPad2(void);
s32 FeCircuitRecordsDraw(void);
s32 FeCircuitRecordsScreen(void);
s32 FeFeaturesLabels(void);
s32 FeCircuitFeaturesLabels(void);
s32 FeControllerLabels(void);
void FeHiddenTrackContinue(void);
void FeOpenSaveCircuit(void);
void FeOpenControls(void);
void FeMenuBack(void);
void FeDefaultControls1(void);
void FeDefaultControls2(void);
void FeOpenController1(void);
void FeOpenController2(void);
void FeOpenDefaultControls(void);
void FeOpenOnePlayer(void);
void FeOpenFeatures(void);
void FeOpenCircuitFeatures(void);
void FeMenuPush(FeMenu *menu, s32 item);
void FeMenuReplace(FeMenu *menu, s32 item);
void FeMenuSet(FeMenu *menu, s32 item);
void FeMenuQuit(void);
void FeStartRace(void);
void FePakConnectAgain(void);
void FePakRepair(void);
void FeFirstBootLoad(void);
void FeOpenDeleteNote(void);
void FePakDeleteNoteAction(void);
void FeOpenNotes(void);
void FeSaveDeleteSlot(void);
void FeOpenDeleteList(void);
void FeOpenDeleteConfirm(void);
void FeBackToCircuitMenu(void);
void FeSaveLoadSlot(void);
void FeOpenQuitConfirm(void);
void FeToMainMenu(void);
void FeAdjustMusic(s32 dir);
void FeAdjustEffects(s32 dir);
void FeAdjustSky(s32 dir);
void FeAdjustTrophyGirls(s32 dir);
void FeAdjustAiPacing(s32 dir);
void FeAdjustAiDifficulty(s32 dir);
void FeAdjustSpeedUnits(s32 dir);
void FeAdjustSteering(s32 dir);
void FeButtonSetupExit(void);
void FeAdjustButton(s32 dir);
void FeStartTwoPlayer(void);
void FeStartRaceRumbleCheck(void);
void FeNewCircuit(void);
void FeOpenDeleteCircuit(void);
void FeOpenCircuitOptions(void);
void FeOpenOptions(void);
void FeOpenBestTimes(void);
void FeOpenViewBestTimes(void);
void FePakLoadOptions(void);
void FePakLoadTimes(void);
void FeSaveTimesConfirm(void);
void FeSaveTimesAsk(void);
void FePakSaveTimes(void);
void FeSaveOptionsConfirm(void);
void FeSaveOptionsAsk(void);
void FePakSaveOptions(void);
void FeShowBestTimes(void);
void FeCircuitStart(void);
void FeCircuitContinue(void);
void FeCircuitRetry(void);
void FeOpenResumeCircuit(void);
void FeAfterCircuitRace(void);
void FeJustPlay(void);
void FeTextDrawCentered(s32 x, s32 y, char *str);

/* This object's .data starts here. Its string literals go to .rodata where
 * each initializer is defined (in reverse order within one initializer):
 * retail has these names before FePakErrorShow's jump table, and the menu
 * strings between FePakErrorReplace's jump table and the first function
 * literal, so the menus are defined after FePakErrorReplace. */
/* section: .data 0x8031EBD0 */
s32 gFeMsgTimer = 0; /* message page timer */
s32 D_8031EBD4 = 0;
s32 gFeNoteStatus[16] = { 0 }; /* PakReadDirectory results per note */
s32 gFeFreePages = 0; /* free pages */
/* Truck names by truck; "XX" takes the saved game's number. */
char *gFeSaveNames[] = { "TROPHYXX", "MINIXX", "BUGGYXX", "HEAVYXX", "MONSTERXX", "THUNDERXX", "PUNISHERXX", "CRUSHERXX" };
char *gFeDifficultyNames[] = { "VERY EASY", "EASY", "NORMAL", "HARD", "VERY HARD" }; /* difficulty names */
s32 gFeSaveNameDigits[] = { 6, 4, 5, 5, 7, 7, 8, 7 }; /* offset of the "XX" */
/* The intro logo pieces (FeLogoDraw). */
DrawSprite3D D_8031EC70 = { 128, 108, { { -128, -108, 0 }, { 128, -108, 0 }, { 128, 108, 0 }, { -128, 108, 0 } }, 0, 255, 215, 0, 610 };
DrawSprite3D D_8031ECBC = { 384, 108, { { -128, -108, 0 }, { 128, -108, 0 }, { 128, 108, 0 }, { -128, 108, 0 } }, 0, 255, 215, 0, 480 };
DrawSprite3D D_8031ED08 = { 128, 244, { { -128, -28, 0 }, { 128, -28, 0 }, { 128, 28, 0 }, { -128, 28, 0 } }, 0, 255, 55, 0, 894 };
DrawSprite3D D_8031ED54 = { 384, 244, { { -128, -28, 0 }, { 128, -28, 0 }, { 128, 28, 0 }, { -128, 28, 0 } }, 0, 255, 55, 0, 860 };
DrawSprite3D D_8031EDA0 = { 128, 244, { { -128, -28, 0 }, { 128, -28, 0 }, { 128, 28, 0 }, { -128, 28, 0 } }, 0, 255, 55, 0, 826 };
DrawSprite3D D_8031EDEC = { 384, 244, { { -128, -28, 0 }, { 128, -28, 0 }, { 128, 28, 0 }, { -128, 28, 0 } }, 0, 255, 55, 0, 826 };
DrawSprite3D D_8031EE38 = { 128, 307, { { -128, -35, 0 }, { 128, -35, 0 }, { 128, 35, 0 }, { -128, 35, 0 } }, 0, 255, 70, 0, 783 };
DrawSprite3D D_8031EE84 = { 384, 307, { { -128, -35, 0 }, { 128, -35, 0 }, { 128, 35, 0 }, { -128, 35, 0 } }, 0, 255, 70, 0, 740 };
DrawSprite3D D_8031EED0 = { 128, 371, { { -128, -28, 0 }, { 128, -28, 0 }, { 128, 28, 0 }, { -128, 28, 0 } }, 0, 255, 55, 0, 826 };
DrawSprite3D D_8031EF1C = { 384, 371, { { -128, -28, 0 }, { 128, -28, 0 }, { 128, 28, 0 }, { -128, 28, 0 } }, 0, 255, 55, 0, 826 };

void FeLogoZoomInit(void)
{
    D_80322B80 = D_80322C38 = D_80322C20 = 0x40000000;
    D_80322BD8 = 0x200;
    D_80322CAC = 0;
    D_80322C60 = 0;
    D_80322C68 = 0x180;
}

void FeLogoZoomInStep(void)
{
    s32 i;

    i = 0; /* one step: FeLogoZoomOutStep's frame loop with a count of 1 */
    do {
        if (D_80322C68 > 320) {
            D_80322B80 += 0xFF000000;
            D_80322C38 += 0xFF000000;
            D_80322C20 += 0xFF000000;
            D_80322BD8 -= 8;
        } else if (D_80322C68 == 320) {
            MusicPlayAtMusicVolume(gLogoMusic);
        }
        D_80322C68--;
    } while (--i >= 0);
    FeLogoDraw();
}

void FeLogoDraw(void)
{
    SpriteQuadSetView(D_80322C60, D_80322CAC, D_80322BD8, D_80322C20, D_80322C38, D_80322B80);
    SpriteQuadDraw3D(&D_8031EC70, gFeLogoPalette, gFeLogoImage);
    SpriteQuadDraw3D(&D_8031ECBC, gFeLogoPalette, gFeLogoImage);
    if (gLinkDisabled & 1) {
        SpriteQuadDraw3D(&D_8031EDA0, gFeLogoPalette, gFeLogoImage);
        SpriteQuadDraw3D(&D_8031EDEC, gFeLogoPalette, gFeLogoImage);
    } else {
        SpriteQuadDraw3D(&D_8031ED08, gFeLogoPalette, gFeLogoImage);
        SpriteQuadDraw3D(&D_8031ED54, gFeLogoPalette, gFeLogoImage);
    }
    SpriteQuadDraw3D(&D_8031EE38, gFeLogoPalette, gFeLogoImage);
    SpriteQuadDraw3D(&D_8031EE84, gFeLogoPalette, gFeLogoImage);
    SpriteQuadDraw3D(&D_8031EED0, gFeLogoPalette, gFeLogoImage);
    SpriteQuadDraw3D(&D_8031EF1C, gFeLogoPalette, gFeLogoImage);
    SpriteQuadEndStub();
}

/* Draws a w x h texel CI8 block of the logo image (row `row`, palette
 * offset `palette`) at (x, y), scaled from texels to screen units. */
void FeDrawImageBlock(s32 x, s32 y, s32 w, s32 h, s32 row, s32 palette)
{
    DrawBlit blit;

    blit.flags = 0x4300;
    blit.palette = gFeLogoPalette + palette * 2;
    blit.x0 = x;
    blit.x1 = x + w / 0.625f;
    blit.x2 = x + w / 0.625f;
    blit.x3 = x;
    blit.st[0] = 0;
    blit.st[1] = w;
    blit.y2 = y + h / 0.6f;
    blit.y3 = y + h / 0.6f;
    h <<= 8;
    blit.st[2] = w | h;
    blit.st[3] = h;
    blit.y0 = y;
    blit.y1 = y;
    blit.texture = gFeLogoImage + (row << 8);
    GfxDrawSprite(&blit);
}

void FeDrawBackdropA(void)
{
    FeDrawImageBlock(0, 0, 160, 130, 610, 0);
    FeDrawImageBlock(256, 0, 160, 130, 480, 0);
}

void FeDrawBackdropB(void)
{
    FeDrawImageBlock(0, 0, 160, 240, 240, 256);
    FeDrawImageBlock(256, 0, 160, 240, 0, 256);
}

void FeLogoZoomOutStep(void)
{
    s32 i;

    if (D_80322C68 == 0) {
        D_80322C68 = -1;
        SoundPlay(0x417);
    }
    D_80322BD8 += 36;
    if (D_80322BD8 < 5000) {
        i = gFrameTicks - 1;
        do {
            D_80322C20 += 0xFE000000;
            if (D_80322C38 < 0x40000000) {
                D_80322C38 += 0x02000000;
            }
            D_80322C60 += 8;
        } while (--i >= 0);
        FeLogoDraw();
    }
}

void FeLogoTask(void)
{
    gSpriteQuad = gFullScreenSprite;
    FeLogoZoomInit();
    SoundPlay(0x40E);
    while (1) {
        if (D_80322C68 <= 0) {
            TaskCreateRaw(FeCreditsIdleTask, 0xC000);
            gPadInputPressed[0] &= 0xC083;
            gPadInputPressed[1] &= 0xC083;
            TaskExit();
        }
        FeLogoZoomInStep();
        TaskWait(0, 1);
    }
}

/* Pak error 1-6: the message menu for it (FeMenuSet); 0 for none, -1
 * when there was an error. FePakErrorEnter and FePakErrorReplace are the same
 * with FeMenuPush and FeMenuReplace. Only the jump-table load differs
 * (rodata placement, see the file header). */
s32 FePakErrorShow(s32 error)
{
    s32 result = -1;

    switch (error) {
    case 1:
        FeMenuSet(&gFeMenuPakNotInserted, 0);
        break;
    case 2:
        FeMenuSet(&gFeMenuPakDamaged, 1);
        break;
    case 3:
        FeMenuSet(&gFeMenuPakFullDelete, 1);
        break;
    case 4:
        FeMenuSet(&gFeMenuDataCorrupt, 0);
        break;
    case 5:
        FeMenuSet(&gFeMenuPakChanged, 0);
        break;
    case 6:
        FeMenuSet(&gFeMenuCheckConnection, 0);
        break;
    case 0:
        result = 0;
        break;
    }
    return result;
}

s32 FePakErrorEnter(s32 error)
{
    s32 result = -1;

    switch (error) {
    case 1:
        FeMenuPush(&gFeMenuPakNotInserted, 0);
        break;
    case 2:
        FeMenuPush(&gFeMenuPakDamaged, 1);
        break;
    case 3:
        FeMenuPush(&gFeMenuPakFullDelete, 1);
        break;
    case 4:
        FeMenuPush(&gFeMenuDataCorrupt, 0);
        break;
    case 5:
        FeMenuPush(&gFeMenuPakChanged, 0);
        break;
    case 6:
        FeMenuPush(&gFeMenuCheckConnection, 0);
        break;
    case 0:
        result = 0;
        break;
    }
    return result;
}

s32 FePakErrorReplace(s32 error)
{
    s32 result = -1;

    switch (error) {
    case 1:
        FeMenuReplace(&gFeMenuPakNotInserted, 0);
        break;
    case 2:
        FeMenuReplace(&gFeMenuPakDamaged, 1);
        break;
    case 3:
        FeMenuReplace(&gFeMenuPakFullDelete, 1);
        break;
    case 4:
        FeMenuReplace(&gFeMenuDataCorrupt, 0);
        break;
    case 5:
        FeMenuReplace(&gFeMenuPakChanged, 0);
        break;
    case 6:
        FeMenuReplace(&gFeMenuCheckConnection, 0);
        break;
    case 0:
        result = 0;
        break;
    }
    return result;
}

/* The menus (FeMenu header, then its items). */
FeMenu gFeMenuMain = { 0, 0, " ", 0x1, 0, 0, 0, 3, {
    { 256, 225, 350, -105, "ONE_PLAYER", FeOpenOnePlayer },
    { 256, 260, 360, -210, "TWO_PLAYER", FeStartTwoPlayer },
    { 256, 295, 280, -315, "OPTIONS", FeOpenOptions },
} };
FeMenu gFeMenuOnePlayer = { 256, 40, "ONE PLAYER", 0x111111, 0, 0, 0, 6, {
    { 256, 120, 320, 210, "JUST PLAY", FeJustPlay },
    { 256, 155, 430, 105, "START CIRCUIT", FeNewCircuit },
    { 256, 190, 460, 0, "RESUME CIRCUIT", FeOpenResumeCircuit },
    { 256, 225, 440, -105, "DELETE CIRCUIT", FeOpenDeleteCircuit },
    { 256, 260, 360, -210, "BEST TIMES", FeOpenBestTimes },
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu gFeMenuResumeEnter = { 0, 0, " ", 0, 0, 0, FeResumeListEnter, 0 };
FeMenu gFeMenuResumeList = { 0, 0, " ", 0x11, 0, 0, FeSaveListScreen, 2, {
    { -1, 0, 900, -900, " ", FeSaveLoadSlot },
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu gFeMenuBestTimes = { 256, 40, "BEST TIMES", 0x111, 0, 0, 0, 3, {
    { 256, 155, 490, 105, "LOAD BEST TIMES", FePakLoadTimes },
    { 256, 190, 480, 0, "VIEW BEST TIMES", FeOpenViewBestTimes },
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu gFeMenuViewBestTimes = { 256, 40, "VIEW BEST TIMES", 0x1111111, 0, 0, 0, 7, {
    { 256, 85, 260, 315, "MOJAVE", FeShowBestTimes },
    { 256, 120, 260, 210, "EL PASO", FeShowBestTimes },
    { 256, 155, 220, 105, "VEGAS", FeShowBestTimes },
    { 256, 190, 360, 0, "PIKES PEAK", FeShowBestTimes },
    { 256, 225, 330, -105, "OL' SOUTH", FeShowBestTimes },
    { 256, 260, 200, -210, "BAJA", FeShowBestTimes },
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu gFeMenuOptions = { 256, 40, "OPTIONS", 0x1100, 0, 0, 0, 5, {
    { 256, 120, 320, 210, "FEATURES", FeOpenFeatures },
    { 256, 155, 330, 105, "CONTROLS", FeOpenControls },
    { 256, 190, 530, 0, "LOAD GAME CONFIG", FePakLoadOptions },
    { 256, 225, 530, -105, "SAVE GAME CONFIG", FeSaveOptionsAsk },
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu gFeMenuFeatures = { 0, 0, " ", 0, 0, 0, FeFeaturesLabels, 8, {
    { 256, 50, 530, 420, "MUSIC: 0 IIIIII.... 10", FeAdjustMusic },
    { 256, 85, 610, 315, "SOUND FX: 0 .......... 10", FeAdjustEffects },
    { 256, 120, 570, 210, "SKY TYPE: RANDOM ", FeAdjustSky },
    { 256, 155, 520, 105, "TROPHY GIRLS: OFF", FeAdjustTrophyGirls },
    { 256, 190, 430, 0, "ARCADE AI: OFF", FeAdjustAiPacing },
    { 256, 225, 620, -105, "DIFFICULTY: VERY HARD ", FeAdjustAiDifficulty },
    { 256, 260, 185, -210, "MPH", FeAdjustSpeedUnits },
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu gFeMenuCircuitFeatures = { 256, 40, "FEATURES", 0x111111, 0, 0, FeCircuitFeaturesLabels, 6, {
    { 256, 120, 530, 210, "MUSIC: 0 IIIIII.... 10", FeAdjustMusic },
    { 256, 155, 610, 105, "SOUND FX: 0 .......... 10", FeAdjustEffects },
    { 256, 190, 570, 0, "SKY TYPE: RANDOM ", FeAdjustSky },
    { 256, 225, 520, -105, "TROPHY GIRLS: OFF", FeAdjustTrophyGirls },
    { 256, 260, 185, -210, "MPH", FeAdjustSpeedUnits },
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu gFeMenuControls = { 256, 40, "CONTROLS", 0x21, 0, 0, 0, 4, {
    { 256, 155, 300, 105, "PLAYER 1", FeOpenController1 },
    { 256, 190, 310, 0, "PLAYER 2", FeOpenController2 },
    { 256, 225, 320, -105, "DEFAULTS", FeOpenDefaultControls },
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu gFeMenuController = { 256, 0, " ", 0, 0, 0, FeControllerLabels, 9, {
    { 256, 45, 620, 420, "STEER: LOOSE ..... TIGHT", FeAdjustSteering },
    { 256, 80, 460, 315, "ACCELERATE: XX", FeAdjustButton },
    { 256, 115, 320, 210, "BRAKE: XX", FeAdjustButton },
    { 256, 150, 310, 110, "NITRO: XX", FeAdjustButton },
    { 256, 185, 370, 10, "GEAR UP: XX", FeAdjustButton },
    { 256, 220, 450, -95, "GEAR DOWN: XX", FeAdjustButton },
    { 256, 255, 300, -200, "RADIO: XX", FeAdjustButton },
    { 256, 290, 360, -300, "CAMERA: XX", FeAdjustButton },
    { 256, 325, 190, -400, "EXIT", FeButtonSetupExit },
} };
FeMenu gFeMenuDefaultControls = { 256, 40, "DEFAULT CONTROLS", 0x21, 0, 0, 0, 3, {
    { 256, 155, 450, 105, "PLYR 1 DEFAULT", FeDefaultControls1 },
    { 256, 190, 460, 0, "PLYR 2 DEFAULT", FeDefaultControls2 },
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu gFeMenuCircuit = { 0, 0, " ", 0x111, 0, 0, FeCircuitRecordsScreen, 3, {
    { 256, 255, 310, -190, "CONTINUE", FeCircuitContinue },
    { 256, 290, 400, -295, "SAVE CIRCUIT", FeOpenSaveCircuit },
    { 256, 325, 500, -400, "CIRCUIT OPTIONS", FeOpenCircuitOptions },
} };
FeMenu gFeMenuRankTooLow = { 0, 0, " ", 0x11, 0, 0, FeMsgRankTooLow, 2, {
    { 256, 260, 240, -210, "RETRY", FeCircuitRetry },
    { 256, 295, 190, -315, "QUIT", FeToMainMenu },
} };
FeMenu gFeMenuCircuitOptions = { 256, 40, "CIRCUIT OPTIONS", 0x111, 0, 0, 0, 4, {
    { 256, 155, 320, 105, "FEATURES", FeOpenCircuitFeatures },
    { 256, 190, 330, 0, "CONTROLS", FeOpenControls },
    { 256, 225, 410, -105, "QUIT CIRCUIT", FeOpenQuitConfirm },
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu gFeMenuPakNotInserted = { 0, 0, " ", 0x1, 0, 0, FeMsgPakNotInserted, 1, {
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu gFeMenuCircuitSaved = { 0, 0, " ", 0x1, 0, 0, FeMsgCircuitSaved, 1, {
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu gFeMenuPakFullDelete = { 0, 0, " ", 0x11, 0, 0, FeMsgPakFullDelete, 2, {
    { 256, 260, 180, -210, "YES", FeOpenNotes },
    { 256, 295, 165, -315, "NO", (void (*)())-2 },
} };
FeMenu gFeMenuNotesEnter = { 0, 0, " ", 0, 0, 0, FeNotesEnter, 0 };
FeMenu gFeMenuNotes = { 0, 0, " ", 0x11, 0, 0, FeNoteListPage, 2, {
    { -1, 0, 900, -900, " ", FeOpenDeleteNote },
    { 256, 325, 190, -400, "EXIT", FeFirstBootLoad },
} };
FeMenu gFeMenuDeleteNote = { 256, 225, "DELETE THIS NOTE?", 0x11, 0, 0, FeSelectedNotePage, 2, {
    { 256, 260, 180, -210, "YES", FePakDeleteNoteAction },
    { 256, 295, 165, -315, "NO", (void (*)())-2 },
} };
FeMenu gFeMenuDataCorrupt = { 0, 0, " ", 0x1, 0, 0, FeMsgDataCorrupt, 1, {
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu gFeMenuPakChanged = { 0, 0, " ", 0x11, 0, 0, FeMsgPakChanged, 2, {
    { 256, 260, 180, -210, "YES", FeBackToCircuitMenu },
    { 256, 295, 165, -315, "NO", (void (*)())-2 },
} };
FeMenu gFeMenuCheckConnection = { 0, 0, " ", 0x1, 0, 0, FeMsgCheckConnection, 1, {
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu gFeMenuNoFreeSlot = { 0, 0, " ", 0x11, 0, 0, FeMsgNoFreeSlot, 2, {
    { 256, 260, 180, -210, "YES", FeOpenDeleteList },
    { 256, 295, 165, -315, "NO", (void (*)())-2 },
} };
FeMenu gFeMenuDeleteEnter = { 0, 0, " ", 0, 0, 0, FeDeleteListEnter, 0 };
FeMenu gFeMenuDeleteList = { 0, 0, " ", 0x11, 0, 0, FeSaveListScreen, 2, {
    { -1, 0, 900, -900, " ", FeOpenDeleteConfirm },
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu gFeMenuDeleteConfirm = { 256, 225, "DELETE THIS SAVED GAME?", 0x11, 0, 0, FeDeleteConfirmPage, 2, {
    { 256, 260, 180, -210, "YES", FeSaveDeleteSlot },
    { 256, 295, 165, -315, "NO", (void (*)())-2 },
} };
FeMenu gFeMenuSaveCircuit = { 0, 0, " ", 0x1, 0, 0, FeSaveCircuitEnter, 0 };
FeMenu gFeMenuSaveTimes = { 256, 40, "BEST TIMES", 0x111, 0, 0, 0, 2, {
    { 256, 155, 500, 105, "SAVE BEST TIMES", FeSaveTimesAsk },
    { 256, 190, 310, 0, "CONTINUE", FeAfterCircuitRace },
} };
FeMenu gFeMenuLegal = { 0, 0, " ", 0x111, 0, 0, FeLegalScreen, 0 };
FeMenu gFeMenuPakDamaged = { 256, 0, " ", 0x11, 0, 0, FeMsgPakDamaged, 2, {
    { 256, 290, 240, -295, "REPAIR", FePakRepair },
    { 256, 325, 460, -400, "CONNECT AGAIN", FePakConnectAgain },
} };
FeMenu gFeMenuRepairFailed = { 0, 0, " ", 0x1, 0, 0, FeMsgRepairFailed, 1, {
    { 256, 296, 565, -350, "CONTINUE WITHOUT", FeMenuBack },
} };
FeMenu gFeMenuReconnectFailed = { 256, 0, " ", 0x1, 0, 0, FeMsgReconnectFailed, 1, {
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu gFeMenuPakRepaired = { 256, 0, " ", 0x1, 0, 0, FeMsgPakRepaired, 1, {
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu gFeMenuPakReconnected = { 256, 0, " ", 0x1, 0, 0, FeMsgPakReconnected, 1, {
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu gFeMenuRepairFailedRace = { 0, 0, " ", 0x1, 0, 0, FeMsgRepairFailed, 1, {
    { 256, 296, 580, -350, "CONTINUE WITHOUT", FeCircuitStart },
} };
FeMenu gFeMenuPakFull = { 256, 0, " ", 0x1, 0, 0, FeMsgPakFull, 3, {
    { 256, 255, 310, -190, "CONTINUE", FeCircuitStart },
    { 256, 290, 400, -295, "DELETE NOTES", FeOpenNotes },
    { 256, 325, 190, -400, "QUIT", (void (*)())-2 },
} };
FeMenu gFeMenuPakFullRace = { 256, 0, " ", 0x1, 0, 0, FeMsgPakFull, 2, {
    { 256, 290, 310, -295, "CONTINUE", FeStartRace },
    { 256, 325, 400, -400, "DELETE NOTES", FeOpenNotes },
} };
FeMenu gFeMenuNoPad2 = { 0, 0, " ", 0, 0, 0, FeMsgNoPad2, 1, {
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu gFeMenuNoPad1 = { 0, 0, " ", 0, 0, 0, FeMsgNoPad1, 1, {
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu gFeMenuCircuitRecords = { 0, 0, " ", 0x1, 0, 0, FeCircuitRecordsDraw, 1, {
    { 256, 275, 310, -255, "CONTINUE", FeMenuQuit },
} };
FeMenu gFeMenuHiddenTrack = { 0, 0, " ", 0, 0, 0, FeHiddenTrackPage, 2, {
    { 256, 290, 530, -300, "SAVE GAME CONFIG", FeSaveOptionsAsk },
    { 256, 325, 310, -400, "CONTINUE", FeHiddenTrackContinue },
} };
FeMenu gFeMenuConfigLoaded = { 0, 0, " ", 0, 0, 0, FeMsgConfigLoaded, 1, {
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu gFeMenuNoConfig = { 0, 0, " ", 0, 0, 0, FeMsgNoConfig, 1, {
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu gFeMenuSavingConfig = { 0, 0, " ", 0, 0, 0, FeSavingConfigPage, 0 };
FeMenu gFeMenuOverwriteConfig = { 0, 0, " ", 0x11, 0, 0, FeMsgOverwriteConfig, 2, {
    { 256, 260, 180, -210, "YES", FeSaveOptionsConfirm },
    { 256, 295, 165, -315, "NO", (void (*)())-2 },
} };
FeMenu gFeMenuConfigSaved = { 0, 0, " ", 0, 0, 0, FeMsgConfigSaved, 1, {
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu gFeMenuSavingTimes = { 0, 0, " ", 0, 0, 0, FeSavingTimesPage, 0 };
FeMenu gFeMenuSavingCircuit = { 0, 0, " ", 0, 0, 0, FeSavingCircuitPage, 0 };
FeMenu gFeMenuLoaded = { 0, 0, " ", 0, 0, 0, FeLoadedPage, 0 };
FeMenu gFeMenuCircuitIntro = { 0, 0, " ", 0, 0, 0, FeMsgCircuitIntro, 1, {
    { 256, 325, 340, -400, "LET'S RACE", FeStartRaceRumbleCheck },
} };
FeMenu gFeMenuNoPak = { 0, 0, " ", 0, 0, 0, FeMsgNoPak, 1, {
    { 256, 325, 190, -400, "EXIT", FeFirstBootLoad },
} };
FeMenu gFeMenuNoController = { 0, 0, " ", 0, 0, 0, FeMsgNoController, 0 };
FeMenu gFeMenuControllerReset = { 0, 0, " ", 0, 0, 0, FeMsgControllerReset, 1, {
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu gFeMenuOverwriteTimes = { 0, 0, " ", 0x11, 0, 0, FeMsgOverwriteTimes, 2, {
    { 256, 260, 180, -210, "YES", FeSaveTimesConfirm },
    { 256, 295, 165, -315, "NO", (void (*)())-2 },
} };
FeMenu gFeMenuTimesSaved = { 0, 0, " ", 0, 0, 0, FeMsgTimesSaved, 1, {
    { 256, 325, 310, -400, "CONTINUE", FeAfterCircuitRace },
} };
FeMenu gFeMenuTimesLoaded = { 0, 0, " ", 0, 0, 0, FeMsgTimesLoaded, 1, {
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu gFeMenuNoTimes = { 0, 0, " ", 0, 0, 0, FeMsgNoTimes, 1, {
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu gFeMenuQuitConfirm = { 0, 0, " ", 0x11, 0, 0, FeMsgQuitConfirm, 2, {
    { 256, 260, 180, -210, "YES", FeToMainMenu },
    { 256, 295, 165, -315, "NO", (void (*)())-2 },
} };
FeMenu gFeMenuButtonsRemapped = { 0, 0, " ", 0, 0, 0, FeMsgButtonsRemapped, 1, {
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu gFeMenuRumble2P = { 0, 0, " ", 0, 0, 0, FeMsgRumble2P, 1, {
    { 256, 325, 340, -400, "LET'S RACE", FeStartRace },
} };
FeMenu gFeMenuRumble1P = { 0, 0, " ", 0x1, 0, 0, FeMsgRumble1P, 1, {
    { 256, 325, 340, -400, "LET'S RACE", FeStartRace },
} };
/* The pak's notes, as PakReadDirectory fills them. */
OSPfsState gFeNotes[16] = {
    { 0x500, 0x41414141, 0x4141, { 0x26, 0x00, 0x00, 0x00 }, { 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99 } },
    { 0x500, 0x41414141, 0x4141, { 0x26, 0x00, 0x00, 0x00 }, { 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99 } },
    { 0x500, 0x41414141, 0x4141, { 0x26, 0x00, 0x00, 0x00 }, { 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99 } },
    { 0x500, 0x41414141, 0x4141, { 0x26, 0x00, 0x00, 0x00 }, { 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99 } },
    { 0x500, 0x41414141, 0x4141, { 0x26, 0x00, 0x00, 0x00 }, { 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99 } },
    { 0x500, 0x41414141, 0x4141, { 0x26, 0x00, 0x00, 0x00 }, { 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99 } },
    { 0x500, 0x41414141, 0x4141, { 0x99, 0x00, 0x00, 0x00 }, { 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30 } },
    { 0x500, 0x41414141, 0x4141, { 0x99, 0x00, 0x00, 0x00 }, { 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30 } },
    { 0x500, 0x41414141, 0x4141, { 0x26, 0x00, 0x00, 0x00 }, { 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30 } },
    { 0x500, 0x41414141, 0x4141, { 0x26, 0x00, 0x00, 0x00 }, { 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30 } },
    { 0x500, 0x41414141, 0x4141, { 0x26, 0x00, 0x00, 0x00 }, { 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30 } },
    { 0x500, 0x41414141, 0x4141, { 0x26, 0x00, 0x00, 0x00 }, { 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30 } },
    { 0x500, 0x41414141, 0x4141, { 0x26, 0x00, 0x00, 0x00 }, { 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30 } },
    { 0x500, 0x41414141, 0x4141, { 0x26, 0x00, 0x00, 0x00 }, { 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30 } },
    { 0x500, 0x41414141, 0x4141, { 0x26, 0x00, 0x00, 0x00 }, { 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30 } },
    { 0x500, 0x41414141, 0x4141, { 0x26, 0x00, 0x00, 0x00 }, { 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30 } },
};
s32 D_80320488[8] = { 0 }; /* unreferenced */
/* Left/right adjusters: a menu item whose func is listed here is called
 * with -1/+1. */
void *gFeAdjusters[] = { FeAdjustMusic, FeAdjustEffects, FeAdjustSky, FeAdjustTrophyGirls, FeAdjustAiPacing, FeAdjustAiDifficulty, FeAdjustSpeedUnits, FeAdjustSteering, FeAdjustButton, (void *)-1 };

/* First free circuit slot in the save block, or -1. */
s32 FeSaveFindFreeSlot(void)
{
    s32 i;

    for (i = 0; i < 8; i++) {
        if (gFePakSave.slotFree[i] != 0) {
            return i;
        }
    }
    return -1;
}

/* Saves the current circuit into a slot of the save block (the last one
 * used if it is still taken, else the first free one), numbering it after
 * the other saves of the same circuit, and writes the block to the pak. */
s32 FeSaveCircuit(void)
{
    s32 slot;
    s32 number;
    s32 i;
    s32 offset;
    s32 error;
    s32 *truck;
    s32 *src;
    s32 j;

    slot = FeSaveFindFreeSlot();
    /* i doubles as the found flag: retail keeps both in one register and
     * starts the search loop without clearing it. */
    i = 0;
    if (gSaveSlot == -1 || gFePakSave.slotFree[gSaveSlot] != 0) {
        gSaveSlot = slot;
    } else {
        slot = gSaveSlot;
        number = gFePakSave.slots[slot].number;
        i = 1;
    }
    if (i == 0) {
        number = 0;
        truck = &gTruckChoice[0]; /* retail loads it through a hoisted address each pass */
        for (; i < 8; i++) {
            if (gFePakSave.slotFree[i] == 0 && gFePakSave.slots[i].truck == *truck
                && gFePakSave.slots[i].number == number) {
                number++;
                i = -1;
            }
        }
    }
    gFePakSave.slotFree[slot] = 0;
    gFePakSave.slots[slot].number = number;
    offset = gFeSaveNameDigits[gTruckChoice[0]];
    gFeSavedName = gFeSaveNames[gTruckChoice[0]];
    gFeSavedName[offset] = number % 100 / 10 + '0';
    gFeSavedName[offset + 1] = number % 10 + '0';
    gFePakSave.slots[slot].tuning[0] = gPlayerTuning[0].value[0];
    gFePakSave.slots[slot].tuning[1] = gPlayerTuning[0].value[1];
    gFePakSave.slots[slot].tuning[2] = gPlayerTuning[0].value[2];
    gFePakSave.slots[slot].tuning[3] = gPlayerTuning[0].value[3];
    gFePakSave.slots[slot].tuning[4] = gPlayerTuning[0].value[4];
    gFePakSave.slots[slot].tuning[5] = gPlayerTuning[0].value[5];
    gFePakSave.slots[slot].truck = gTruckChoice[0];
    gFePakSave.slots[slot].manualShift = gManualShift[0];
    gFePakSave.slots[slot].circuit = gQualifyStage;
    gFePakSave.slots[slot].race = gCircuitRace;
    gFePakSave.slots[slot].difficulty = gAiDifficulty;
    gFePakSave.slots[slot].carriedDifficulty = gCarriedDifficulty;
    gFePakSave.slots[slot].cash = gPlayerCash[0];
    src = gCircuitResults;
    for (j = 0; j < 36; j++) {
        gFePakSave.slots[slot].times[j] = src[j];
    }
    gFePakSave.checksum = PakSaveChecksum(&gFePakSave);
    error = PakWriteSave(0, &gFePakSave);
    if (error != 0) {
        gFePakSave.slotFree[slot] = 1;
        gFePakSave.checksum = PakSaveChecksum(&gFePakSave);
    }
    return FePakErrorReplace(error);
}

/* Reads the save block from the pak in port 1. */
s32 FePakReadSave(void)
{
    s32 error;

    if (FePakErrorReplace(PakInitPort(0)) != 0) {
        return -1;
    }
    error = PakLoadSave(0, &gFePakSave);
    if (error == 0) {
        return 0;
    }
    return FePakErrorReplace(error);
}

/* Note name as text: game name glyph codes mapped through the pak
 * character set ('*' for codes outside it), then '.' and the extension. */
void FePakNoteName(OSPfsState *state, char *out)
{
    char *charset;
    s32 i;
    s32 n;

    charset = " 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ!\"#'*+,-./:=?@";
    for (i = 0, n = 0; i < 16; i++) {
        if (state->game_name[i] == 0) {
            break;
        }
        if ((u8)(state->game_name[i] - 15) >= 51) {
            out[n++] = '*';
        } else {
            out[n++] = charset[state->game_name[i] - 15];
        }
    }
    if (state->ext_name[0] != 0) {
        out[n++] = '.';
        if ((u8)(state->ext_name[0] - 15) >= 51) {
            out[n++] = '*';
        } else {
            out[n++] = charset[state->ext_name[0] - 15];
        }
    }
    out[n] = 0;
}

/* The highlighted game note: number, name and pages. */
void FeDrawSelectedNote(OSPfsState *notes, s32 *status, s32 freePages)
{
    char name[24];
    s32 count;
    s32 i;

    TextSetFont(1);
    gTextMode = 0x800;
    gTextPalette = 0x40;
    TextDraw(100, 40, "NOTE NAME");
    TextDraw(390, 40, "PAGES");
    count = 0;
    for (i = 0; i < 16; i++) {
        count += status[i] == 0;
        if (count - 1 == gFeListRow) {
            break;
        }
    }
    gFeNoteIndex = i;
    FePakNoteName(&notes[i], name);
    gTextPalette = 0x20;
    TextDrawInt(40, 62, i + 1);
    gTextPalette = 0x40;
    TextDraw(70, 62, name);
    TextDrawInt(412, 62, notes[i].file_size >> 8);
}

/* The note list: every used note with its pages, the highlighted one in
 * colour 0x40, then the pages used and free. */
void FeDrawNoteList(OSPfsState *notes, s32 *status, s32 freePages)
{
    char name[24];
    s32 shown;
    u32 used;
    s32 i;
    s32 y;
    u32 flags;

    TextSetFont(1);
    gTextMode = 0x800;
    gTextPalette = 0x40;
    TextDraw(100, 30, "NOTE NAME");
    TextDraw(320, 30, "PAGES");
    shown = 0;
    used = 0;
    for (i = 0; i < 16; i++) {
        gTextPalette = 0x20;
        TextDrawInt(40, i * 16 + 52, i + 1);
        if (shown == gFeListRow) {
            gTextPalette = 0x40;
        } else {
            gTextPalette = 0;
        }
        if (status[i] == 0) {
            FePakNoteName(&notes[i], name);
            TextDraw(70, i * 16 + 52, name);
            TextDrawInt(346, i * 16 + 52, notes[i].file_size >> 8);
            shown++;
            used += notes[i].file_size >> 8;
        }
    }
    gTextPalette = 0x40;
    TextDraw(400, 100, "PAGES");
    TextDraw(407, 120, "USED");
    TextDraw(409, 200, "FREE");
    TextDraw(400, 220, "PAGES");
    flags = gTextFlags;
    gTextPalette = 0;
    gTextFlags = flags | 4;
    TextDrawInt(435, 140, used);
    TextDrawInt(435, 240, 123 - used);
    gTextFlags = flags;
    gFeListCount = shown;
}

/* Note list page: up/down move the highlight; past either end it moves to
 * the menu items. */
s32 FeNoteListPage(void)
{
    s32 count;
    s32 i;

    count = 0;
    for (i = 0; i < 16; i++) {
        count += gFeNoteStatus[i] == 0;
    }
    if (count == 0) {
        gTextPalette = 0x60;
        FeTextDrawCentered(256, 50, "THERE ARE NO");
        FeTextDrawCentered(256, 85, "NOTES SAVED ON THIS");
        FeTextDrawCentered(256, 120, "CONTROLLER PAK");
        gFeListCount = -1;
        return 0;
    }
    FeDrawNoteList(gFeNotes, gFeNoteStatus, gFeFreePages);
    if ((gFeMenu->items + gFeMenuCursor)->x == -1) {
        if (gPadInputPressed[0] & 0x02000000) {
            SoundPlay(0x42F);
            if (gFeListRow < gFeListCount - 1) {
                gFeListRow++;
            } else {
                gFeListRow = 99;
                gFeMenuCursor = 1;
            }
        } else if (gPadInputPressed[0] & 0x04000000) {
            SoundPlay(0x42F);
            if (gFeListRow > 0) {
                gFeListRow--;
                if (gFeListCount - 1 < gFeListRow) {
                    gFeListRow = gFeListCount - 1;
                }
            } else {
                gFeListRow = 99;
                gFeMenuCursor = 1;
            }
        }
    }
    return 0;
}

s32 FeSelectedNotePage(void)
{
    FeDrawSelectedNote(gFeNotes, gFeNoteStatus, gFeFreePages);
    return 0;
}

s32 FeNotesEnter(void)
{
    if (FePakReadSave() == 0) {
        PakReadDirectory(gPakFs, gFeNotes, gFeNoteStatus, &gFeFreePages);
        FeMenuReplace(&gFeMenuNotes, 1);
        gFeListRow = 99;
    }
    return -1;
}

/* Legal screen; when its timer runs out, checks the pak in port 1. */
s32 FeLegalScreen(void)
{
    s32 error;

    if (--gFeMsgTimer <= 0) {
        if (PadIsConnected(0) == 0) {
            FeMenuSet(&gFeMenuNoController, 0);
            return -1;
        }
        error = PakInitPort(0);
        if (error == 1) {
            FeMenuSet(&gFeMenuNoPak, 0);
            return -1;
        }
        if (D_8031EBD4 != 0) {
            FeMenuSet(&gFeMenuNotesEnter, 0);
            return -1;
        }
        if (error != 0) {
            return FePakErrorShow(error);
        }
        if (PakIsFull(0) != 0) {
            FeMenuSet(&gFeMenuPakFullRace, 1);
            return -1;
        }
        FeFirstBootLoad();
        return 0;
    }
    TextSetFont(1);
    gTextPalette = 0;
    if (osTvType != 0) {
        FeTextDrawCentered(256, 48, "| 1997 MIDWAY HOME");
        FeTextDrawCentered(256, 66, "ENTERTAINMENT INC. ALL RIGHTS");
        FeTextDrawCentered(256, 84, "RESERVED. OFF ROAD CHALLENGE}");
        FeTextDrawCentered(256, 102, "IS A TRADEMARK OF MIDWAY");
        FeTextDrawCentered(256, 120, "HOME ENTERTAINMENT INC.");
        FeTextDrawCentered(256, 138, "MIDWAY{ IS A TRADEMARK OF");
        FeTextDrawCentered(256, 156, "MIDWAY GAMES INC. LIKENESS OF");
        FeTextDrawCentered(256, 174, "IVAN STEWART USED UNDER");
        FeTextDrawCentered(256, 192, "LICENSE. TOYOTA IS A TRADEMARK");
        FeTextDrawCentered(256, 210, "OF TOYOTA MOTOR CORPORATION.");
        FeTextDrawCentered(256, 228, "ALL OTHER TRADEMARKS ARE");
        FeTextDrawCentered(256, 246, "THE PROPERTY OF THEIR");
        FeTextDrawCentered(256, 264, "RESPECTIVE COMPANIES. DISTRIBUTED");
        FeTextDrawCentered(256, 282, "BY MIDWAY HOME ENTERTAINMENT");
        FeTextDrawCentered(256, 300, "INC. UNDER LICENSE.");
        FeTextDrawCentered(256, 318, "LICENSED BY NINTENDO.");
    } else {
        FeTextDrawCentered(256, 30, "| 1997 MIDWAY HOME ENTERTAINMENT INC.");
        FeTextDrawCentered(256, 48, "ALL RIGHTS RESERVED. OFF ROAD CHALLENGE}");
        FeTextDrawCentered(256, 66, "IS A TRADEMARK OF MIDWAY HOME");
        FeTextDrawCentered(256, 84, "ENTERTAINMENT INC. MIDWAY{ IS A TRADEMARK");
        FeTextDrawCentered(256, 102, "OF MIDWAY GAMES INC. USED BY PERMISSION");
        FeTextDrawCentered(256, 120, "LIKENESS OF IVAN STEWART USED UNDER");
        FeTextDrawCentered(256, 138, "LICENSE.  TOYOTA IS A TRADEMARK OF");
        FeTextDrawCentered(256, 156, "TOYOTA MOTOR CORPORATION. ALL OTHER");
        FeTextDrawCentered(256, 174, "TRADEMARKS ARE THE PROPERTY OF THEIR");
        FeTextDrawCentered(256, 192, "RESPECTIVE COMPANIES. DISTRIBUTED BY GT");
        FeTextDrawCentered(256, 210, "INTERACTIVE SOFTWARE CORP. UNDER");
        FeTextDrawCentered(256, 228, "LICENSE FROM MIDWAY HOME");
        FeTextDrawCentered(256, 246, "ENTERTAINMENT INC.");
        FeTextDrawCentered(256, 264, "LICENSED BY NINTENDO.");
    }
    return 0;
}

s32 FeMsgPakDamaged(void)
{
    gTextPalette = 0x60;
    FeTextDrawCentered(256, 50, "CONTROLLER PAK MAY NOT");
    FeTextDrawCentered(256, 85, "BE INSERTED PROPERLY OR");
    FeTextDrawCentered(256, 120, "THE CONTENT MAY HAVE");
    FeTextDrawCentered(256, 155, "BEEN DESTROYED OR");
    FeTextDrawCentered(256, 190, "DAMAGED - NOTE REPAIRING");
    FeTextDrawCentered(256, 225, "MAY CAUSE LOSS OF DATA");
    return 0;
}

s32 FeMsgPakReconnected(void)
{
    gTextPalette = 0x60;
    FeTextDrawCentered(256, 120, "CONTROLLER PAK HAS");
    FeTextDrawCentered(256, 155, "BEEN RECONNECTED");
    FeTextDrawCentered(256, 190, "PROPERLY");
    return 0;
}

s32 FeMsgReconnectFailed(void)
{
    gTextPalette = 0x60;
    FeTextDrawCentered(256, 120, "RECONNECT FAILED");
    return 0;
}

s32 FeMsgPakRepaired(void)
{
    gTextPalette = 0x60;
    FeTextDrawCentered(256, 120, "CONTROLLER PAK");
    FeTextDrawCentered(256, 155, "SUCCESSFULLY REPAIRED");
    return 0;
}

s32 FeMsgRepairFailed(void)
{
    gTextPalette = 0x60;
    FeTextDrawCentered(256, 155, "REPAIR FAILED");
    FeTextDrawCentered(256, 325, "SAVING");
    return 0;
}

s32 FeMsgButtonsRemapped(void)
{
    gTextPalette = 0x60;
    FeTextDrawCentered(256, 85, "MORE THAN ONE");
    FeTextDrawCentered(256, 120, "CONTROL HAS BEEN");
    FeTextDrawCentered(256, 155, "REMAPPED TO THE");
    FeTextDrawCentered(256, 190, "SAME BUTTON");
    return 0;
}

s32 FeMsgPakFull(void)
{
    gTextPalette = 0x60;
    FeTextDrawCentered(256, 45, "THERE IS NOT ENOUGH");
    FeTextDrawCentered(256, 80, "FREE SPACE IN THE");
    FeTextDrawCentered(256, 115, "CONTROLLER PAK IN");
    FeTextDrawCentered(256, 150, "CONTROLLER 1");
    FeTextDrawCentered(256, 185, "YOU WILL NOT BE ABLE");
    FeTextDrawCentered(256, 220, "TO SAVE DATA");
    return 0;
}

/* Circuit introduction for the current qualify stage. */
s32 FeMsgCircuitIntro(void)
{
    gTextPalette = 0x60;
    switch (gQualifyStage) {
    case 0:
        FeTextDrawCentered(256, 50, "WELCOME TO THE");
        FeTextDrawCentered(256, 85, "ROOKIE CIRCUIT!");
        FeTextDrawCentered(256, 120, "TO GET TO THE");
        FeTextDrawCentered(256, 155, "NEXT CIRCUIT YOU");
        FeTextDrawCentered(256, 190, "MUST PLACE AT");
        FeTextDrawCentered(256, 225, "LEAST 4TH IN");
        FeTextDrawCentered(256, 260, "EVERY RACE!");
        break;
    case 1:
        FeTextDrawCentered(256, 50, "GOOD DRIVING!");
        FeTextDrawCentered(256, 85, "YOU HAVE MADE IT TO");
        FeTextDrawCentered(256, 120, "THE NOVICE CIRCUIT");
        FeTextDrawCentered(256, 155, "YOU MUST PLACE AT");
        FeTextDrawCentered(256, 190, "LEAST 3RD IN");
        FeTextDrawCentered(256, 225, "EVERY RACE!");
        break;
    case 2:
        FeTextDrawCentered(256, 50, "GREAT RACING!");
        FeTextDrawCentered(256, 85, "YOU ARE NOW AT");
        FeTextDrawCentered(256, 120, "THE PRO LEVEL!");
        FeTextDrawCentered(256, 155, "YOU MUST PLACE");
        FeTextDrawCentered(256, 190, "2ND OR BETTER");
        FeTextDrawCentered(256, 225, "IN EVERY RACE!");
        break;
    default:
        FeTextDrawCentered(256, 50, "YOU HAVE MADE IT");
        FeTextDrawCentered(256, 85, "TO THE MASTER");
        FeTextDrawCentered(256, 120, "CIRCUIT! TO COMPLETE");
        FeTextDrawCentered(256, 155, "THIS FINAL CIRCUIT");
        FeTextDrawCentered(256, 190, "YOU MUST WIN");
        FeTextDrawCentered(256, 225, "EVERY RACE!");
        break;
    }
    return 0;
}

s32 FeMsgNoPak(void)
{
    gTextPalette = 0x60;
    FeTextDrawCentered(256, 85, "NO CONTROLLER PAK");
    FeTextDrawCentered(256, 120, "FOUND - GAME DATA");
    FeTextDrawCentered(256, 155, "CANNOT BE SAVED");
    return 0;
}

s32 FeMsgNoController(void)
{
    gTextPalette = 0x60;
    FeTextDrawCentered(256, 50, "THERE IS NO");
    FeTextDrawCentered(256, 85, "CONTROLLER CONNECTED");
    FeTextDrawCentered(256, 120, "IN CONTROLLER");
    FeTextDrawCentered(256, 155, "SOCKET 1");
    FeTextDrawCentered(256, 200, "SHUT OFF POWER");
    FeTextDrawCentered(256, 235, "INSERT A CONTROLLER");
    FeTextDrawCentered(256, 270, "AND RESTART");
    return 0;
}

s32 FeMsgControllerReset(void)
{
    gTextPalette = 0x60;
    FeTextDrawCentered(256, 85, "YOUR CONTROLLER");
    FeTextDrawCentered(256, 120, "HAS BEEN RESET");
    FeTextDrawCentered(256, 155, "TO DEFAULT VALUES");
    return 0;
}

s32 FeMsgOverwriteConfig(void)
{
    gTextPalette = 0x60;
    FeTextDrawCentered(256, 40, "THIS WILL OVERWRITE");
    FeTextDrawCentered(256, 75, "ANY FEATURES AND");
    FeTextDrawCentered(256, 110, "CONTROL CONFIGURATION");
    FeTextDrawCentered(256, 145, "SAVED ON THIS");
    FeTextDrawCentered(256, 180, "CONTROLLER PAK");
    gTextPalette = 0;
    FeTextDrawCentered(256, 225, "SAVE ANYWAY?");
    return 0;
}

s32 FeMsgOverwriteTimes(void)
{
    gTextPalette = 0x60;
    FeTextDrawCentered(256, 50, "THIS WILL OVERWRITE");
    FeTextDrawCentered(256, 85, "ANY SAVED BEST");
    FeTextDrawCentered(256, 120, "TIMES ON THIS");
    FeTextDrawCentered(256, 155, "CONTROLLER PAK");
    gTextPalette = 0;
    FeTextDrawCentered(256, 225, "SAVE ANYWAY?");
    return 0;
}

s32 FeSavingCircuitPage(void)
{
    if (--gFeMsgTimer <= 0) {
        if (FeSaveCircuit() == 0) {
            FeMenuReplace(&gFeMenuCircuitSaved, 0);
        }
        return -1;
    }
    gTextPalette = 0x60;
    FeTextDrawCentered(256, 155, "SAVING CIRCUIT DATA");
    return 0;
}

s32 FeSavingConfigPage(void)
{
    if (--gFeMsgTimer <= 0) {
        FePakSaveOptions();
        return -1;
    }
    gTextPalette = 0x60;
    FeTextDrawCentered(256, 120, "SAVING GAME");
    FeTextDrawCentered(256, 155, "CONFIGURATION DATA");
    return 0;
}

s32 FeSavingTimesPage(void)
{
    if (--gFeMsgTimer <= 0) {
        FePakSaveTimes();
        return -1;
    }
    gTextPalette = 0x60;
    FeTextDrawCentered(256, 120, "SAVING");
    FeTextDrawCentered(256, 155, "BEST TIMES DATA");
    return 0;
}

s32 FeLoadedPage(void)
{
    if (--gFeMsgTimer <= 0) {
        gFeMenuDone = 1;
    } else if (gTimesLoaded == 1 && gOptionsLoaded == 0) {
        FeMsgTimesLoaded();
    } else if (gOptionsLoaded == 1 && gTimesLoaded == 0) {
        FeMsgConfigLoaded();
    } else {
        gTextPalette = 0x60;
        FeTextDrawCentered(256, 85, "YOUR GAME");
        FeTextDrawCentered(256, 120, "CONFIGURATION");
        FeTextDrawCentered(256, 155, "AND BEST TIMES");
        FeTextDrawCentered(256, 190, "HAVE BEEN LOADED");
    }
    return 0;
}

s32 FeMsgConfigSaved(void)
{
    gTextPalette = 0x60;
    if (gPakNoteCreated != 0) {
        FeTextDrawCentered(256, 50, "NOTE CREATED");
        FeTextDrawCentered(256, 85, "8 PAGES USED");
    }
    FeTextDrawCentered(256, 125, "YOUR GAME");
    FeTextDrawCentered(256, 160, "CONFIGURATION HAS");
    FeTextDrawCentered(256, 195, "BEEN SAVED");
    return 0;
}

s32 FeMsgTimesSaved(void)
{
    gTextPalette = 0x60;
    if (gPakNoteCreated != 0) {
        FeTextDrawCentered(256, 50, "NOTE CREATED");
        FeTextDrawCentered(256, 85, "8 PAGES USED");
    }
    FeTextDrawCentered(256, 125, "YOUR BEST TIMES");
    FeTextDrawCentered(256, 160, "HAVE BEEN SAVED");
    return 0;
}

s32 FeMsgConfigLoaded(void)
{
    gTextPalette = 0x60;
    FeTextDrawCentered(256, 120, "YOUR GAME");
    FeTextDrawCentered(256, 155, "CONFIGURATION HAS");
    FeTextDrawCentered(256, 190, "BEEN LOADED");
    return 0;
}

s32 FeMsgTimesLoaded(void)
{
    gTextPalette = 0x60;
    FeTextDrawCentered(256, 120, "YOUR BEST TIMES");
    FeTextDrawCentered(256, 155, "HAVE BEEN LOADED");
    return 0;
}

/* Hidden track won: how to pick it (7 Mojave, 8 El Paso, 9 Vegas). */
s32 FeHiddenTrackPage(void)
{
    s32 track;
    s32 stage;

    track = gCircuitRace;
    stage = gQualifyStage;
    if (track == 0) {
        stage--;
        track = 6;
        if (gAiDifficulty >= 2) {
            track = stage + 6;
        }
    }
    TextSetFont(1);
    gTextPalette = 0x40;
    FeTextDrawCentered(256, 25, "CONGRATULATIONS! YOU'VE");
    FeTextDrawCentered(256, 45, "BEATEN A HIDDEN TRACK!");
    gTextPalette = 0;
    FeTextDrawCentered(256, 65, "YOU CAN NOW ACCESS THIS TRACK");
    FeTextDrawCentered(256, 85, "AT ANY TIME IN 1 OR 2 PLAYER MODE");
    FeTextDrawCentered(256, 105, "BY HOLDING DOWN THE \"Z\" BUTTON");
    switch (track - 7) {
    case 0:
        FeTextDrawCentered(256, 125, "AND SELECTING MOJAVE.");
        break;
    case 1:
        FeTextDrawCentered(256, 125, "AND SELECTING EL PASO.");
        break;
    case 2:
        FeTextDrawCentered(256, 125, "AND SELECTING VEGAS.");
        break;
    }
    gTextPalette = 0;
    FeTextDrawCentered(256, 145, "TO ACCESS THIS TRACK IN");
    FeTextDrawCentered(256, 165, "FUTURE GAMES, GO TO THE");
    FeTextDrawCentered(256, 185, "TRACK SELECT SCREEN AND PRESS");
    gTextPalette = 0x20;
    switch (track - 7) {
    case 0:
        FeTextDrawCentered(256, 215, "CONTROL PAD LEFT + L-BUTTON");
        gTextPalette = 0;
        FeTextDrawCentered(256, 245, "THEN, SELECT MOJAVE");
        break;
    case 1:
        FeTextDrawCentered(256, 205, "CONTROL PAD UP + L-BUTTON");
        FeTextDrawCentered(256, 225, "+ R-BUTTON");
        gTextPalette = 0;
        FeTextDrawCentered(256, 245, "THEN, SELECT EL PASO");
        break;
    case 2:
        FeTextDrawCentered(256, 215, "CONTROL PAD DOWN + R-BUTTON");
        gTextPalette = 0;
        FeTextDrawCentered(256, 245, "THEN, SELECT VEGAS");
        break;
    }
    FeTextDrawCentered(256, 265, "WHILE HOLDING THE \"Z\" BUTTON.");
    TextSetFont(0);
    gTextPalette = 0x60;
    return 0;
}

s32 FeMsgNoConfig(void)
{
    gTextPalette = 0x60;
    FeTextDrawCentered(256, 50, "THERE IS NO");
    FeTextDrawCentered(256, 85, "GAME CONFIGURATION");
    FeTextDrawCentered(256, 120, "SAVED ON THE");
    FeTextDrawCentered(256, 155, "CONTROLLER PAK");
    FeTextDrawCentered(256, 190, "IN SOCKET 1");
    return 0;
}

s32 FeMsgNoTimes(void)
{
    gTextPalette = 0x60;
    FeTextDrawCentered(256, 50, "THERE ARE NO");
    FeTextDrawCentered(256, 85, "BEST TIMES SAVED");
    FeTextDrawCentered(256, 120, "ON THE CONTROLLER PAK");
    FeTextDrawCentered(256, 155, "IN CONTROLLER 1");
    return 0;
}

s32 FeMsgQuitConfirm(void)
{
    gTextPalette = 0;
    FeTextDrawCentered(256, 190, "ARE YOU SURE YOU");
    FeTextDrawCentered(256, 225, "WANT TO QUIT?");
    return 0;
}

s32 FeMsgRumble1P(void)
{
    gTextPalette = 0x60;
    FeTextDrawCentered(256, 50, "IF YOU WANT TO USE");
    FeTextDrawCentered(256, 85, "THE RUMBLE PAK");
    FeTextDrawCentered(256, 120, "INSERT ONE NOW INTO");
    FeTextDrawCentered(256, 155, "CONTROLLER 1");
    return 0;
}

s32 FeMsgRumble2P(void)
{
    gTextPalette = 0x60;
    FeTextDrawCentered(256, 50, "IF EITHER PLAYER");
    FeTextDrawCentered(256, 85, "WANTS TO USE A RUMBLE");
    FeTextDrawCentered(256, 120, "PAK INSERT ONE INTO");
    FeTextDrawCentered(256, 155, "YOUR CONTROLLER NOW");
    return 0;
}

s32 FeMsgCircuitSaved(void)
{
    gTextPalette = 0x60;
    if (gPakNoteCreated != 0) {
        FeTextDrawCentered(256, 50, "NOTE CREATED");
        FeTextDrawCentered(256, 85, "8 PAGES USED");
    }
    FeTextDrawCentered(256, 125, "CIRCUIT HAS BEEN SAVED AS");
    FeTextDrawCentered(256, 160, gFeSavedName);
    return 0;
}

s32 FeMsgPakNotInserted(void)
{
    gTextPalette = 0x60;
    FeTextDrawCentered(256, 50, "THERE IS NO CONTROLLER");
    FeTextDrawCentered(256, 85, "PAK INSERTED IN");
    FeTextDrawCentered(256, 120, "CONTROLLER 1");
    FeTextDrawCentered(256, 155, "MAKE SURE A CONTROLLER");
    FeTextDrawCentered(256, 190, "PAK IS INSERTED NOW");
    return 0;
}

s32 FeMsgDataCorrupt(void)
{
    gTextPalette = 0x60;
    FeTextDrawCentered(256, 50, "THE DATA RETRIEVED");
    FeTextDrawCentered(256, 85, "HAS BEEN CORRUPTED");
    return 0;
}

s32 FeMsgCheckConnection(void)
{
    gTextPalette = 0x60;
    FeTextDrawCentered(256, 50, "CHECK THE CONNECTION");
    FeTextDrawCentered(256, 85, "OF THE CONTROLLER PAK");
    FeTextDrawCentered(256, 120, "IN CONTROLLER 1");
    return 0;
}

s32 FeMsgPakChanged(void)
{
    gTextPalette = 0x60;
    FeTextDrawCentered(256, 50, "THE CONTROLLER PAK IN");
    FeTextDrawCentered(256, 85, "CONTROLLER 1 HAS CHANGED");
    gTextPalette = 0;
    FeTextDrawCentered(256, 190, "DO YOU WANT TO USE THE");
    FeTextDrawCentered(256, 225, "NEW CONTROLLER PAK?");
    return 0;
}

s32 FeMsgPakFullDelete(void)
{
    gTextPalette = 0x60;
    FeTextDrawCentered(256, 50, "THE CONTROLLER PAK IN");
    FeTextDrawCentered(256, 85, "CONTROLLER 1 IS FULL");
    gTextPalette = 0;
    FeTextDrawCentered(256, 190, "DO YOU WANT TO");
    FeTextDrawCentered(256, 225, "DELETE OTHER NOTES?");
    return 0;
}

s32 FeMsgNoFreeSlot(void)
{
    gTextPalette = 0x60;
    FeTextDrawCentered(256, 50, "THERE IS NO FREE SAVE");
    FeTextDrawCentered(256, 85, "GAME SLOT");
    gTextPalette = 0;
    FeTextDrawCentered(256, 190, "DO YOU WANT TO");
    FeTextDrawCentered(256, 225, "DELETE A SLOT?");
    return 0;
}

s32 FeSaveCircuitEnter(void)
{
    s32 slot;

    if (FePakReadSave() == 0) {
        slot = FeSaveFindFreeSlot();
        if (slot == -1 && gSaveSlot == slot) {
            FeMenuReplace(&gFeMenuNoFreeSlot, 0);
        } else {
            gFeMsgTimer = 90;
            FeMenuReplace(&gFeMenuSavingCircuit, 0);
        }
    }
    return -1;
}

/* Index of the n-th (0-based) used save slot. */
s32 FeSaveListSlot(s32 n)
{
    s32 count = 0;
    s32 i;

    for (i = 0; i < 8; i++) {
        count += gFePakSave.slotFree[i] == 0;
        if (count == n + 1) {
            return i;
        }
    }
    /* no return: retail falls out with the loop test (0) in v0 */
}

/* The saved-game list: number and truck, difficulty, circuit/race and
 * transmission per saved game; the row gFeListRow is highlighted. */
void FeSaveListDraw(void)
{
    s32 row;
    s32 i;
    s32 y;
    s32 circuit;
    s32 race;
    s32 digits;

    TextSetFont(1);
    gTextPalette = 0x40;
    TextDrawChar(40, 40, '#');
    TextDraw(70, 40, "SLOT NAME");
    TextDraw(262, 40, "DIFF");
    TextDraw(350, 40, "RACE");
    TextDraw(420, 40, "TRANS");
    row = 0;
    for (i = 0; i < 8; i++) {
        /* y from row each pass: retail strength-reduces it (its 62 is set
         * after the slot offset's start value). */
        y = row * 16 + 62;
        if (gFePakSave.slotFree[i] == 0) {
            if (row == gFeListRow) {
                gTextPalette = 0x40;
            } else {
                gTextPalette = 0;
            }
            gFeSavedName = gFeSaveNames[gFePakSave.slots[i].truck];
            digits = gFeSaveNameDigits[gFePakSave.slots[i].truck];
            gFeSavedName[digits] = gFePakSave.slots[i].number / 10 + '0';
            gFeSavedName[digits + 1] = gFePakSave.slots[i].number % 10 + '0';
            race = gFePakSave.slots[i].race;
            circuit = gFePakSave.slots[i].circuit;
            if (race == 0) {
                circuit--;
                race = 6;
                if (gAiDifficulty >= 2) {
                    race = circuit + 6;
                }
            }
            TextDrawInt(40, y, row + 1);
            TextDraw(70, y, gFeSavedName);
            FeTextDrawCentered(286, y, gFeDifficultyNames[gFePakSave.slots[i].difficulty]);
            gTextX = 360;
            TextDrawInt(360, y, circuit + 1);
            TextDrawChar(gTextX, y, '/');
            TextDrawInt(gTextX, y, race);
            if (gFePakSave.slots[i].manualShift == 0) {
                TextDraw(428, y, "AUTO");
            } else {
                TextDraw(415, y, "MANUAL");
            }
            row++;
        }
    }
    gFeListCount = row;
}

/* One row of the saved-game list: the slot picked by gFeListRow. */
void FeSaveListDrawOne(void)
{
    s32 row;
    s32 i;
    s32 circuit;
    s32 race;
    s32 digits;

    row = gFeListRow;
    i = FeSaveListSlot(row);
    race = gFePakSave.slots[i].race;
    circuit = gFePakSave.slots[i].circuit;
    if (race == 0) {
        circuit--;
        race = 6;
        if (gAiDifficulty >= 2) {
            race = circuit + 6;
        }
    }
    TextSetFont(1);
    gTextPalette = 0x40;
    TextDrawChar(40, 40, '#');
    TextDraw(70, 40, "SLOT NAME");
    TextDraw(262, 40, "DIFF");
    TextDraw(350, 40, "RACE");
    TextDraw(420, 40, "TRANS");
    gFeSavedName = gFeSaveNames[gFePakSave.slots[i].truck];
    digits = gFeSaveNameDigits[gFePakSave.slots[i].truck];
    gFeSavedName[digits] = gFePakSave.slots[i].number / 10 + '0';
    gFeSavedName[digits + 1] = gFePakSave.slots[i].number % 10 + '0';
    TextDrawInt(40, 62, row + 1);
    TextDraw(70, 62, gFeSavedName);
    FeTextDrawCentered(286, 62, gFeDifficultyNames[gFePakSave.slots[i].difficulty]);
    gTextX = 360;
    TextDrawInt(360, 62, circuit + 1);
    TextDrawChar(gTextX, 62, '/');
    TextDrawInt(gTextX, 62, race);
    if (gFePakSave.slots[i].manualShift == 0) {
        TextDraw(428, 62, "AUTO");
    } else {
        TextDraw(415, 62, "MANUAL");
    }
}

/* The saved-game list with up/down moving gFeListRow; leaving either end
 * moves the cursor to the menu's next item. */
void FeSaveListUpdate(void)
{
    FeSaveListDraw();
    if ((gFeMenu->items + gFeMenuCursor)->x == -1) {
        if (gPadInputPressed[0] & 0x02000000) {
            SoundPlay(0x42F);
            if (gFeListRow < gFeListCount - 1) {
                gFeListRow++;
            } else {
                gFeListRow = 99;
                gFeMenuCursor = 1;
            }
        } else if (gPadInputPressed[0] & 0x04000000) {
            SoundPlay(0x42F);
            if (gFeListRow > 0) {
                gFeListRow--;
                if (gFeListRow > gFeListCount - 1) {
                    gFeListRow = gFeListCount - 1;
                }
            } else {
                gFeListRow = 99;
                gFeMenuCursor = 1;
            }
        }
    }
}

s32 FeSaveListScreen(void)
{
    s32 count = 0;
    s32 i;

    for (i = 0; i < 8; i++) {
        count += gFePakSave.slotFree[i] == 0;
    }
    if (count == 0) {
        gTextPalette = 0x60;
        FeTextDrawCentered(256, 50, "THERE ARE NO");
        FeTextDrawCentered(256, 85, "OFFROAD CHALLENGE");
        FeTextDrawCentered(256, 120, "SAVED GAMES ON THIS");
        FeTextDrawCentered(256, 155, "CONTROLLER PAK");
        gFeListCount = -1;
        return 0;
    }
    FeSaveListUpdate();
    return 0;
}

s32 FeDeleteListEnter(void)
{
    if (FePakReadSave() == 0) {
        FeMenuReplace(&gFeMenuDeleteList, 1);
        gFeListRow = 99;
    }
    return -1;
}

s32 FeDeleteConfirmPage(void)
{
    FeSaveListDrawOne();
    return 0;
}

s32 FeResumeListEnter(void)
{
    if (FePakReadSave() == 0) {
        FeMenuReplace(&gFeMenuResumeList, 1);
        gFeListRow = 99;
    }
    return -1;
}

s32 FeMsgRankTooLow(void)
{
    char *text = "XXX IN THE XXX";
    s32 i;

    for (i = 0; i < 3; i++) {
        text[i] = gFeOrdinals[(gPrizeLastPlace[gQualifyStage] - 1) * 3 + i];
        text[i + 11] = gFeOrdinals[gQualifyStage * 3 + i];
    }
    gTextPalette = 0x60;
    FeTextDrawCentered(256, 50, "SORRY - YOU NEED A");
    FeTextDrawCentered(256, 85, "RANKING OF AT LEAST");
    FeTextDrawCentered(256, 120, text);
    FeTextDrawCentered(256, 155, "CIRCUIT TO CONTINUE");
    return 0;
}

s32 FeMsgNoPad1(void)
{
    gTextPalette = 0x60;
    FeTextDrawCentered(256, 50, "THERE IS NO");
    FeTextDrawCentered(256, 85, "CONTROLLER CONNECTED");
    FeTextDrawCentered(256, 120, "IN CONTROLLER");
    FeTextDrawCentered(256, 155, "SOCKET 1");
    return 0;
}

s32 FeMsgNoPad2(void)
{
    gTextPalette = 0x60;
    FeTextDrawCentered(256, 50, "THERE IS NO");
    FeTextDrawCentered(256, 85, "CONTROLLER CONNECTED");
    FeTextDrawCentered(256, 120, "IN CONTROLLER");
    FeTextDrawCentered(256, 155, "SOCKET 2");
    return 0;
}

/* The circuit's records: per race the track name, place and time. */
s32 FeCircuitRecordsDraw(void)
{
    char *title = "XXX CIRCUIT";
    char *sep = "'.\"";
    s16 t[3];
    s32 spacing[4] = { 27, 24, 20, 18 };
    s32 race, circuit, step, rows;
    s32 i, k, x, y;
    u32 *rec;
    u32 v;

    race = gCircuitRace;
    circuit = gQualifyStage;
    if (race == 0) {
        circuit--;
        race = 6;
        if (gAiDifficulty >= 2) {
            race = circuit + 6;
        }
    }
    rows = 6;
    if (gAiDifficulty >= 2 && race >= 7) {
        rows = race;
    }
    step = spacing[rows - 6];
    for (i = 0; i < 3; i++) {
        title[i] = gFeOrdinals[circuit * 3 + i];
    }
    TextSetFont(1);
    gTextPalette = 0x20;
    FeTextDrawCentered(256, 40, title);
    gTextPalette = 0x40;
    TextDraw(40, 60, "TRACK");
    TextDraw(230, 60, "RANK");
    TextDraw(370, 60, "TIME");
    gTextPalette = 0;
    for (i = 0; i < rows; i++) {
        TextDraw(40, 80 + i * step, gTrackNames[i]);
        if (i < race) {
            rec = &gCircuitResults[circuit * 9 + i];
            TextDrawInt(249, 80 + i * step, *(u8 *)rec + 1);
            v = *rec;
            t[0] = ((s32)(v & 0xFF0000) >> 16) % 100;
            t[1] = ((s32)(v & 0xFF00) >> 8) % 100;
            t[2] = (s32)(v & 0xFF) % 100;
            x = 350;
            for (k = 0; k < 3; k++) {
                if (t[k] < 10) {
                    TextDraw(x, 80 + i * step, "0");
                } else {
                    TextDrawInt(x, 80 + i * step, t[k] / 10);
                }
                x += 14;
                TextDrawInt(x, 80 + i * step, t[k] % 10);
                x += 14;
                TextDrawChar(x, 80 + i * step, sep[k]);
                x += 6;
            }
        } else {
            TextDraw(246, 80 + i * step, "--");
            TextDraw(385, 80 + i * step, "--");
        }
    }
    return 0;
}

s32 FeCircuitRecordsScreen(void)
{
    if (gHiddenTrackWon != 0) {
        FeMenuSet(&gFeMenuHiddenTrack, 0);
        return -1;
    }
    if (gQualifyStage == 3
        && ((gCircuitRace == 6 && gAiDifficulty < 2) || (gCircuitRace == 9 && gAiDifficulty >= 2))) {
        FeMenuSet(&gFeMenuCircuitRecords, 0);
        return -1;
    }
    FeCircuitRecordsDraw();
    return 0;
}

/* Writes the sky choice into a menu label. */
void FeLabelSetSky(char *label, s32 sky)
{
    switch (sky) {
    case 0:
        strcpy(label, "SKY TYPE: RANDOM");
        break;
    case 1:
        strcpy(label, "SKY TYPE: BLUE  ");
        break;
    case 2:
        strcpy(label, "SKY TYPE: STORMY");
        break;
    case 3:
        strcpy(label, "SKY TYPE: DUSK  ");
        break;
    }
}

/* "ON" or "OFF" at label + pos. */
void FeLabelSetOnOff(char *label, s32 pos, s32 on)
{
    if (on == 0) {
        (label + pos)[1] = 'F';
        (label + pos)[0] = 'F';
        (label + pos)[2] = '\0';
    } else {
        label[pos] = 'N';
        label[pos + 1] = '\0';
    }
}

/* As FeLabelSetOnOff with the test reversed (1 gives "OFF"). */
void FeLabelSetOffOn(char *label, s32 pos, s32 off)
{
    if (off == 1) {
        (label + pos)[1] = 'F';
        (label + pos)[0] = 'F';
        (label + pos)[2] = '\0';
    } else {
        label[pos] = 'N';
        label[pos + 1] = '\0';
    }
}

/* A bar of `len` characters: 'I' below `level`, '.' after. */
void FeLabelSetBar(char *label, s32 pos, s32 level, s32 len)
{
    s32 i;
    char *p = label + pos;

    for (i = 0; i < len; i++) {
        if (i < level) {
            p[i] = 'I';
        } else {
            p[i] = '.';
        }
    }
}

/* A scale of `len` dots with an 'I' at `level`. */
void FeLabelSetScale(char *label, s32 pos, s32 level, s32 len)
{
    s32 i;
    char *p = label + pos;

    for (i = 0; i < len; i++) {
        if (i == level) {
            p[i] = 'I';
        } else {
            p[i] = '.';
        }
    }
}

/* Steering sensitivity word: LOOSE, NORMAL or TIGHT. */
void FeLabelSetSteering(char *label, s32 pos, s32 value)
{
    switch (value) {
    case 0:
        label[pos] = 'L';
        label[pos + 1] = 'O';
        label[pos + 2] = 'O';
        label[pos + 3] = 'S';
        label[pos + 4] = 'E';
        label[pos + 5] = '\0';
        break;
    case 1:
        label[pos] = 'N';
        label[pos + 1] = 'O';
        label[pos + 2] = 'R';
        label[pos + 3] = 'M';
        label[pos + 4] = 'A';
        label[pos + 5] = 'L';
        label[pos + 6] = '\0';
        break;
    default:
        label[pos] = 'T';
        label[pos + 1] = 'I';
        label[pos + 2] = 'G';
        label[pos + 3] = 'H';
        label[pos + 4] = 'T';
        label[pos + 5] = '\0';
        break;
    }
}

/* Pad button name for a button-map bit number. */
void FeLabelSetButton(char *label, s32 pos, u32 button)
{
    switch (button) {
    case 0:
        label[pos] = 'B';
        label[pos + 1] = '\0';
        break;
    case 1:
        label[pos] = 'R';
        label[pos + 1] = '\0';
        break;
    case 2:
        label[pos] = 'A';
        label[pos + 1] = '\0';
        break;
    case 3:
        label[pos] = 'L';
        label[pos + 1] = '\0';
        break;
    case 4:
        label[pos] = 'U';
        label[pos + 1] = 'C';
        break;
    case 5:
        label[pos] = 'R';
        label[pos + 1] = 'C';
        break;
    case 6:
        label[pos] = 'D';
        label[pos + 1] = 'C';
        break;
    case 7:
        label[pos] = 'L';
        label[pos + 1] = 'C';
        break;
    case 8:
        label[pos] = 'Z';
        label[pos + 1] = '\0';
        break;
    }
}

/* Options menu labels (one player). */
s32 FeFeaturesLabels(void)
{
    char *label;

    FeLabelSetBar(gFeMenuFeatures.items[0].text, 9, gMusicSetting, 10);
    FeLabelSetBar(gFeMenuFeatures.items[1].text, 12, gEffectsSetting, 10);
    FeLabelSetSky(gFeMenuFeatures.items[2].text, gSkyChoice);
    FeLabelSetOnOff(gFeMenuFeatures.items[3].text, 15, gWinShowTrackSprite);
    FeLabelSetOffOn(gFeMenuFeatures.items[4].text, 12, gAiPacing);
    label = gFeMenuFeatures.items[5].text;
    memcpy(label + 12, gFeDifficultyNames[gAiDifficulty], 10);
    label = gFeMenuFeatures.items[6].text;
    if (gSpeedInMph == 0) {
        *label = 'K';
    } else {
        *label = 'M';
    }
    return 0;
}

/* Options menu labels (second variant). */
s32 FeCircuitFeaturesLabels(void)
{
    char *label;

    FeLabelSetBar(gFeMenuCircuitFeatures.items[0].text, 9, gMusicSetting, 10);
    FeLabelSetBar(gFeMenuCircuitFeatures.items[1].text, 12, gEffectsSetting, 10);
    FeLabelSetSky(gFeMenuCircuitFeatures.items[2].text, gSkyChoice);
    FeLabelSetOnOff(gFeMenuCircuitFeatures.items[3].text, 15, gWinShowTrackSprite);
    label = gFeMenuCircuitFeatures.items[4].text;
    if (gSpeedInMph == 0) {
        *label = 'K';
    } else {
        *label = 'M';
    }
    return 0;
}

/* Controller menu labels for player gFeConfigPlayer. */
s32 FeControllerLabels(void)
{
    FeLabelSetScale(gFeMenuController.items[0].text, 13, gSteerSensitivity[gFeConfigPlayer], 5);
    FeLabelSetButton(gFeMenuController.items[1].text, 12, gPadButtonMaps[gFeConfigPlayer].accel);
    FeLabelSetButton(gFeMenuController.items[2].text, 7, gPadButtonMaps[gFeConfigPlayer].brake);
    FeLabelSetButton(gFeMenuController.items[3].text, 7, gPadButtonMaps[gFeConfigPlayer].nitro);
    FeLabelSetButton(gFeMenuController.items[4].text, 9, gPadButtonMaps[gFeConfigPlayer].shiftUp);
    FeLabelSetButton(gFeMenuController.items[5].text, 11, gPadButtonMaps[gFeConfigPlayer].shiftDown);
    FeLabelSetButton(gFeMenuController.items[6].text, 7, gPadButtonMaps[gFeConfigPlayer].radio);
    FeLabelSetButton(gFeMenuController.items[7].text, 8, gPadButtonMaps[gFeConfigPlayer].view);
    return 0;
}

void FeHiddenTrackContinue(void)
{
    gHiddenTrackWon = 0;
    if (gCircuitRace == 9) {
        FeMenuSet(&gFeMenuCircuitRecords, 0);
    } else {
        FeMenuSet(&gFeMenuCircuit, 0);
    }
}

void FeOpenSaveCircuit(void)
{
    FeMenuPush(&gFeMenuSaveCircuit, 0);
}

void FeOpenControls(void)
{
    FeMenuPush(&gFeMenuControls, 3);
}

/* Back: to the parent menu, or end the front end at the top. */
void FeMenuBack(void)
{
    if (gFeMenu->parent == &gFeMenuOnePlayer && gFeMenu->parentItem < 2) {
        FeCircuitStart();
    } else if (gFeMenu->parent != 0) {
        gFeMenuCursor = gFeMenu->parentItem;
        gFeMenu = gFeMenu->parent;
    } else {
        gFeMenuDone = 1;
    }
}

/* Default button map and steering for a player. */
void FePadMapSetDefault(s32 player)
{
    gPadButtonMaps[player].accel = 2;
    gPadButtonMaps[player].nitro = 8;
    gPadButtonMaps[player].shiftUp = 1;
    gPadButtonMaps[player].shiftDown = 6;
    gPadButtonMaps[player].radio = 7;
    gPadButtonMaps[player].view = 5;
    gPadButtonMaps[player].brake = 0;
    gPadButtonMaps[player].accel = 2; /* stored twice in retail */
    gSteerSensitivity[player] = 2;
}

void FeDefaultControls1(void)
{
    FePadMapSetDefault(0);
    FeMenuReplace(&gFeMenuControllerReset, 0);
}

void FeDefaultControls2(void)
{
    FePadMapSetDefault(1);
    FeMenuReplace(&gFeMenuControllerReset, 0);
}

void FeOpenController1(void)
{
    gFeConfigPlayer = 0;
    FeMenuPush(&gFeMenuController, 8);
}

void FeOpenController2(void)
{
    gFeConfigPlayer = 1;
    FeMenuPush(&gFeMenuController, 8);
}

void FeOpenDefaultControls(void)
{
    FeMenuPush(&gFeMenuDefaultControls, 2);
}

void FeOpenOnePlayer(void)
{
    FeMenuPush(&gFeMenuOnePlayer, 0);
}

void FeOpenFeatures(void)
{
    FeMenuPush(&gFeMenuFeatures, 7);
}

void FeOpenCircuitFeatures(void)
{
    FeMenuPush(&gFeMenuCircuitFeatures, 5);
}

/* Enter a submenu: remember the current menu and cursor as its parent. */
void FeMenuPush(FeMenu *menu, s32 cursor)
{
    FeMenu *parent = gFeMenu;
    s32 parentItem = gFeMenuCursor;

    gFeMenu = menu;
    gFeMenuCursor = cursor;
    menu->parent = parent;
    menu->parentItem = parentItem;
}

/* Replace the current menu, keeping its parent. */
void FeMenuReplace(FeMenu *menu, s32 cursor)
{
    menu->parent = gFeMenu->parent;
    menu->parentItem = gFeMenu->parentItem;
    gFeMenu = menu;
    gFeMenuCursor = cursor;
}

void FeMenuSetWithParent(FeMenu *menu, s32 cursor, FeMenu *parent, s32 parentItem)
{
    gFeMenu = menu;
    menu->parent = parent;
    menu->parentItem = parentItem;
    gFeMenuCursor = cursor;
}

void FeMenuSet(FeMenu *menu, s32 cursor)
{
    gFeMenu = menu;
    gFeMenuCursor = cursor;
}

void FeMenuQuit(void)
{
    gFeMenuDone = 1;
    D_80322B8C = 1;
}

void FeStartRace(void)
{
    s32 i;

    PakInitPort(0);
    gPlayerTruckPick[0] = gTruckChoice[0];
    for (i = 7; i >= 0; i--) {
        gTruckPickMap[i] = i;
    }
    gMenuScreen = 0;
    gFeMenuDone = 1;
}

void FePakConnectAgain(void)
{
    if ((u32)(PakInitPort(0) - 1) < 2) {
        FeMenuPush(&gFeMenuReconnectFailed, 0);
    } else {
        FeMenuReplace(&gFeMenuPakReconnected, 0);
    }
}

void FePakRepair(void)
{
    s32 result = PakCheckRepair(0);

    if (result == 0) {
        FeMenuReplace(&gFeMenuPakRepaired, 0);
    } else if (result == 1) {
        FeMenuPush(&gFeMenuPakNotInserted, 0);
    } else {
        FeMenuReplace(&gFeMenuRepairFailed, 0);
    }
}

/* First boot: load best times and options from the Controller Pak. */
void FeFirstBootLoad(void)
{
    s32 i;
    s32 k;

    if (gFirstBoot == 1) {
        if (PakInitPort(0) == 0 && PakLoadSave(0, &gFePakSave) == 0) {
            if (gFePakSave.timesValid == 1) {
                for (i = 0, k = 0; i < 60; i++) {
                    gBestTimeTables[i].name[0] = gFePakSave.times[k++];
                    gBestTimeTables[i].name[1] = gFePakSave.times[k++];
                    gBestTimeTables[i].name[2] = gFePakSave.times[k++];
                    gBestTimeTables[i].minutes = gFePakSave.times[k++];
                    gBestTimeTables[i].seconds = gFePakSave.times[k++];
                    gBestTimeTables[i].hundredths = gFePakSave.times[k++];
                    gBestTimeTables[i].truck = gFePakSave.times[k++];
                }
                gTimesLoaded = 1;
            }
            if (gFePakSave.optionsValid == 1) {
                gEffectsSetting = gFePakSave.effects;
                gMusicSetting = gFePakSave.music;
                gWinShowTrackSprite = gFePakSave.winShowTrack;
                gAiPacing = gFePakSave.aiPacing;
                gAiDifficulty = gFePakSave.aiDifficulty;
                gSpeedInMph = gFePakSave.speedInMph;
                gPadButtonMaps[0].accel = gFePakSave.buttons[0][0];
                gPadButtonMaps[0].brake = gFePakSave.buttons[0][1];
                gPadButtonMaps[0].shiftUp = gFePakSave.buttons[0][2];
                gPadButtonMaps[0].shiftDown = gFePakSave.buttons[0][3];
                gPadButtonMaps[0].nitro = gFePakSave.buttons[0][4];
                gPadButtonMaps[0].view = gFePakSave.buttons[0][5];
                gPadButtonMaps[0].radio = gFePakSave.buttons[0][6];
                gPadButtonMaps[0].unk9 = gFePakSave.buttons[0][7];
                gPadButtonMaps[1].accel = gFePakSave.buttons[1][0];
                gPadButtonMaps[1].brake = gFePakSave.buttons[1][1];
                gPadButtonMaps[1].shiftUp = gFePakSave.buttons[1][2];
                gPadButtonMaps[1].shiftDown = gFePakSave.buttons[1][3];
                gPadButtonMaps[1].nitro = gFePakSave.buttons[1][4];
                gPadButtonMaps[1].view = gFePakSave.buttons[1][5];
                gPadButtonMaps[1].radio = gFePakSave.buttons[1][6];
                gPadButtonMaps[1].unk9 = gFePakSave.buttons[1][7];
                gRaceInputActive |= gFePakSave.inputFlags << 16;
                gOptionsLoaded = 1;
            }
            if (gTimesLoaded != 0 || gOptionsLoaded != 0) {
                gFeMsgTimer = 90;
                FeMenuSet(&gFeMenuLoaded, 0);
                return;
            }
        }
        if (PakIsFull(0) != 0) {
            FeMenuSet(&gFeMenuPakFullRace, 1);
        } else {
            gFeMenuDone = 1;
        }
    } else {
        gFeMenuCursor = gFeMenu->parentItem;
        gFeMenu = gFeMenu->parent;
    }
}

void FeOpenDeleteNote(void)
{
    FeMenuPush(&gFeMenuDeleteNote, 1);
}

void FePakDeleteNoteAction(void)
{
    s32 error = PakInitPort(0);

    if (error != 0) {
        FePakErrorEnter(error);
    } else {
        PakDeleteNote(gPakFs, &gFeNotes[gFeNoteIndex]);
        FeMenuSet(&gFeMenuNotesEnter, 1);
        gFeListRow = 99;
    }
}

void FeOpenNotes(void)
{
    FeMenuReplace(&gFeMenuNotesEnter, 0);
}

/* Delete the saved game picked by gFeListRow (its slot becomes free). */
void FeSaveDeleteSlot(void)
{
    s32 i = FeSaveListSlot(gFeListRow);
    s32 error = PakInitPort(0);

    if (error != 0) {
        FePakErrorEnter(error);
        return;
    }
    gFePakSave.slotFree[i] = 1;
    gFePakSave.checksum = PakSaveChecksum(&gFePakSave);
    error = PakWriteSave(0, &gFePakSave);
    if (error != 0) {
        gFePakSave.slotFree[i] = 0;
        gFePakSave.checksum = PakSaveChecksum(&gFePakSave);
        FePakErrorEnter(error);
        return;
    }
    FeMenuSet(&gFeMenuDeleteEnter, 1);
    gFeListRow = 99;
}

void FeOpenDeleteList(void)
{
    FeMenuReplace(&gFeMenuDeleteEnter, 0);
}

void FeOpenDeleteConfirm(void)
{
    FeMenuPush(&gFeMenuDeleteConfirm, 0);
}

void FeBackToCircuitMenu(void)
{
    FeMenuSet(&gFeMenuCircuit, 1);
}

/* Load the saved game picked by gFeListRow and start. */
void FeSaveLoadSlot(void)
{
    s32 i = FeSaveListSlot(gFeListRow);
    s32 k;

    gSaveSlot = i;
    gPlayerTuning[0].value[0] = gFePakSave.slots[i].tuning[0];
    gPlayerTuning[0].value[1] = gFePakSave.slots[i].tuning[1];
    gPlayerTuning[0].value[2] = gFePakSave.slots[i].tuning[2];
    gPlayerTuning[0].value[3] = gFePakSave.slots[i].tuning[3];
    gPlayerTuning[0].value[4] = gFePakSave.slots[i].tuning[4];
    gPlayerTuning[0].value[5] = gFePakSave.slots[i].tuning[5];
    gPlayerTruckPick[0] = gTruckChoice[0] = gFePakSave.slots[i].truck;
    gTruckSlot[0] = gTruckChoice[0] & 3;
    gManualShift[0] = gFePakSave.slots[i].manualShift;
    gQualifyStage = gFePakSave.slots[i].circuit;
    gCircuitRace = gFePakSave.slots[i].race;
    gAiDifficulty = gFePakSave.slots[i].difficulty;
    gCarriedDifficulty = gFePakSave.slots[i].carriedDifficulty;
    gPlayerCash[0] = gFePakSave.slots[i].cash;
    for (k = 0; k < 36; k++) {
        gCircuitResults[k] = gFePakSave.slots[i].times[k];
    }
    gTrack = gCircuitRace;
    FeCircuitStart();
}

void FeOpenQuitConfirm(void)
{
    FeMenuPush(&gFeMenuQuitConfirm, 1);
}

void FeToMainMenu(void)
{
    gGameMode = 2;
    FrontEndAssetsInit();
    gNewRecordRank = -1;
    FeMenuSet(&gFeMenuMain, 0);
}

/* Step a menu value by dir (+1/-1): clamped to 0..max, or wrapping. */
s32 FeMenuStepValue(s32 dir, s32 value, s32 max, s32 wrap)
{
    if (dir == 1) {
        if (wrap == 0 && value < max) {
            value++;
            SoundPlay(0x43B);
        } else if (wrap == 1) {
            value++;
            SoundPlay(0x43B);
            if (value > max) {
                value = 0;
            }
        }
    } else if (dir == -1) {
        if (wrap == 0 && value > 0) {
            value--;
            SoundPlay(0x43B);
        } else if (wrap == 1) {
            value--;
            SoundPlay(0x43B);
            if (value < 0) {
                value = max;
            }
        }
    }
    return value;
}

/* Music volume, 0-10; a change restarts the music if none plays. */
void FeAdjustMusic(s32 dir)
{
    s32 old = gMusicSetting;

    gMusicSetting = FeMenuStepValue(dir, old, 10, 0);
    if (old != gMusicSetting) {
        SoundApplySettings();
        if (gMusicSetting != 0 && SoundGetPlaying(0) == 0) {
            MusicPlayAtMusicVolume(12);
        }
    }
}

/* Effects volume, 0-10. */
void FeAdjustEffects(s32 dir)
{
    s32 old = gEffectsSetting;

    gEffectsSetting = FeMenuStepValue(dir, old, 10, 0);
    if (old != gEffectsSetting) {
        SoundApplyEffectsSetting();
    }
}

void FeAdjustSky(s32 dir)
{
    gSkyChoice = FeMenuStepValue(dir, gSkyChoice, 3, 1);
}

void FeAdjustTrophyGirls(s32 dir)
{
    gWinShowTrackSprite = FeMenuStepValue(dir, gWinShowTrackSprite, 1, 1);
}

void FeAdjustAiPacing(s32 dir)
{
    gAiPacing = FeMenuStepValue(dir, gAiPacing, 1, 1);
}

void FeAdjustAiDifficulty(s32 dir)
{
    gAiDifficulty = FeMenuStepValue(dir, gAiDifficulty, 4, 0);
}

void FeAdjustSpeedUnits(s32 dir)
{
    gSpeedInMph = FeMenuStepValue(dir, gSpeedInMph, 1, 1);
}

void FeAdjustSteering(s32 dir)
{
    gSteerSensitivity[gFeConfigPlayer] = FeMenuStepValue(dir, gSteerSensitivity[gFeConfigPlayer], 4, 0);
}

/* Leaving the button setup: two actions on one button show menu
 * gFeMenuButtonsRemapped, else back to the parent menu. */
void FeButtonSetupExit(void)
{
    u8 used[16] = { 0 };
    u8 *keys;
    s32 i;

    keys = &gPadButtonMaps[gFeConfigPlayer].accel;
    for (i = 0; i < 7; i++) {
        if (used[keys[i]] == 1) {
            FeMenuPush(&gFeMenuButtonsRemapped, 0);
            return;
        }
        used[keys[i]] = 1;
    }
    gFeMenuCursor = gFeMenu->parentItem;
    gFeMenu = gFeMenu->parent;
}

/* Button setup: the selected action's button, 0-8. */
void FeAdjustButton(s32 dir)
{
    switch (gFeMenuCursor) {
    case 1:
        gPadButtonMaps[gFeConfigPlayer].accel = FeMenuStepValue(dir, gPadButtonMaps[gFeConfigPlayer].accel, 8, 1);
        break;
    case 2:
        gPadButtonMaps[gFeConfigPlayer].brake = FeMenuStepValue(dir, gPadButtonMaps[gFeConfigPlayer].brake, 8, 1);
        break;
    case 3:
        gPadButtonMaps[gFeConfigPlayer].nitro = FeMenuStepValue(dir, gPadButtonMaps[gFeConfigPlayer].nitro, 8, 1);
        break;
    case 4:
        gPadButtonMaps[gFeConfigPlayer].shiftUp = FeMenuStepValue(dir, gPadButtonMaps[gFeConfigPlayer].shiftUp, 8, 1);
        break;
    case 5:
        gPadButtonMaps[gFeConfigPlayer].shiftDown = FeMenuStepValue(dir, gPadButtonMaps[gFeConfigPlayer].shiftDown, 8, 1);
        break;
    case 6:
        gPadButtonMaps[gFeConfigPlayer].radio = FeMenuStepValue(dir, gPadButtonMaps[gFeConfigPlayer].radio, 8, 1);
        break;
    case 7:
        gPadButtonMaps[gFeConfigPlayer].view = FeMenuStepValue(dir, gPadButtonMaps[gFeConfigPlayer].view, 8, 1);
        break;
    }
}

/* Two-player game: both pads must be connected, and with no Rumble Pak
 * in either it shows menu gFeMenuRumble2P first. */
void FeStartTwoPlayer(void)
{
    s32 rumble;

    D_80322B7C = 0;
    gQualifyMode = 0;
    gNumPlayers = 2;
    if (PadIsConnected(0) == 0) {
        FeMenuPush(&gFeMenuNoPad1, 0);
    } else if (PadIsConnected(1) == 0) {
        FeMenuPush(&gFeMenuNoPad2, 0);
    } else {
        PakInitPort(0);
        rumble = gRumblePresent[0];
        PakInitPort(1);
        if (rumble + gRumblePresent[1] == 0) {
            FeMenuPush(&gFeMenuRumble2P, 0);
        } else {
            FeStartRace();
        }
    }
}

/* Start the race; with no Rumble Pak in port 0 show menu gFeMenuRumble1P. */
void FeStartRaceRumbleCheck(void)
{
    PakInitPort(0);
    if (gRumblePresent[0] == 0) {
        FeMenuPush(&gFeMenuRumble1P, 0);
    } else {
        FeStartRace();
    }
}

/* New one-player season: reset tuning and cash; a full Controller Pak
 * shows menu gFeMenuPakFull. */
void FeNewCircuit(void)
{
    s32 error;

    gPlayerTuning[0].value[0] = 2;
    gPlayerTuning[0].value[1] = 0;
    gPlayerTuning[0].value[2] = 0;
    gPlayerTuning[0].value[3] = 0;
    gPlayerTuning[0].value[4] = 0;
    gPlayerTuning[0].value[5] = 0;
    gPlayerCash[0] = 0;
    D_80322B7C = 0;
    gQualifyMode = 1;
    gNumPlayers = 1;
    gQualifyStage = 0;
    gCircuitRace = 0;
    gSaveSlot = -1;
    error = PakInitPort(0);
    if (error != 1) {
        if (error != 0) {
            FePakErrorEnter(error);
            return;
        }
        if (PakIsFull(0) != 0) {
            FeMenuPush(&gFeMenuPakFull, 2);
            return;
        }
    }
    FeCircuitStart();
}

void FeOpenDeleteCircuit(void)
{
    FeMenuPush(&gFeMenuDeleteEnter, 0);
}

void FeOpenCircuitOptions(void)
{
    FeMenuPush(&gFeMenuCircuitOptions, 3);
}

void FeOpenOptions(void)
{
    FeMenuPush(&gFeMenuOptions, 4);
}

void FeOpenBestTimes(void)
{
    FeMenuPush(&gFeMenuBestTimes, 2);
}

void FeOpenViewBestTimes(void)
{
    FeMenuPush(&gFeMenuViewBestTimes, 6);
}

/* Load the options from the Controller Pak. */
void FePakLoadOptions(void)
{
    s32 error;

    error = PakInitPort(0);
    if (error == 0) {
        error = PakLoadSave(0, &gFePakSave);
        if (error == 0) {
            if (gFePakSave.optionsValid == 0) {
                FeMenuPush(&gFeMenuNoConfig, 0);
                return;
            }
            gEffectsSetting = gFePakSave.effects;
            gMusicSetting = gFePakSave.music;
            gWinShowTrackSprite = gFePakSave.winShowTrack;
            gAiPacing = gFePakSave.aiPacing;
            gAiDifficulty = gFePakSave.aiDifficulty;
            gSpeedInMph = gFePakSave.speedInMph;
            gPadButtonMaps[0].accel = gFePakSave.buttons[0][0];
            gPadButtonMaps[0].brake = gFePakSave.buttons[0][1];
            gPadButtonMaps[0].shiftUp = gFePakSave.buttons[0][2];
            gPadButtonMaps[0].shiftDown = gFePakSave.buttons[0][3];
            gPadButtonMaps[0].nitro = gFePakSave.buttons[0][4];
            gPadButtonMaps[0].view = gFePakSave.buttons[0][5];
            gPadButtonMaps[0].radio = gFePakSave.buttons[0][6];
            gSteerSensitivity[0] = gFePakSave.buttons[0][7];
            gPadButtonMaps[1].accel = gFePakSave.buttons[1][0];
            gPadButtonMaps[1].brake = gFePakSave.buttons[1][1];
            gPadButtonMaps[1].shiftUp = gFePakSave.buttons[1][2];
            gPadButtonMaps[1].shiftDown = gFePakSave.buttons[1][3];
            gPadButtonMaps[1].nitro = gFePakSave.buttons[1][4];
            gPadButtonMaps[1].view = gFePakSave.buttons[1][5];
            gPadButtonMaps[1].radio = gFePakSave.buttons[1][6];
            gSteerSensitivity[1] = gFePakSave.buttons[1][7];
            gRaceInputActive |= gFePakSave.inputFlags << 16;
            gOptionsLoaded = 1;
            FeMenuPush(&gFeMenuConfigLoaded, 0);
            return;
        }
    }
    FePakErrorEnter(error);
}

/* Load the best times from the Controller Pak. */
void FePakLoadTimes(void)
{
    s32 error;
    s32 i;
    s32 k;
    FeMenu *menu;

    error = PakInitPort(0);
    if (error == 0) {
        error = PakLoadSave(0, &gFePakSave);
        if (error == 0) {
            if (gFePakSave.timesValid == 0) {
                menu = &gFeMenuNoTimes;
            } else {
                for (i = 0, k = 0; i < 90; i++) {
                    gBestTimeTables[i].name[0] = gFePakSave.times[k++];
                    gBestTimeTables[i].name[1] = gFePakSave.times[k++];
                    gBestTimeTables[i].name[2] = gFePakSave.times[k++];
                    gBestTimeTables[i].minutes = gFePakSave.times[k++];
                    gBestTimeTables[i].seconds = gFePakSave.times[k++];
                    gBestTimeTables[i].hundredths = gFePakSave.times[k++];
                    gBestTimeTables[i].truck = gFePakSave.times[k++];
                }
                gTimesLoaded = 1;
                menu = &gFeMenuTimesLoaded;
            }
            FeMenuPush(menu, 0);
            return;
        }
    }
    FePakErrorEnter(error);
}

void FeSaveTimesConfirm(void)
{
    gFeMsgTimer = 60;
    FeMenuPush(&gFeMenuSavingTimes, 0);
}

/* Save the best times: ask first (menu gFeMenuOverwriteTimes) when the pak holds
 * times and none were loaded. */
void FeSaveTimesAsk(void)
{
    s32 error;

    error = PakInitPort(0);
    if (error != 0) {
        FePakErrorEnter(error);
        return;
    }
    PakLoadSave(0, &gFePakSave);
    if (gTimesLoaded == 0 && gFePakSave.timesValid == 1) {
        FeMenuPush(&gFeMenuOverwriteTimes, 1);
        return;
    }
    FeSaveTimesConfirm();
}

/* Write the best times to the Controller Pak. */
void FePakSaveTimes(void)
{
    s32 error;
    s32 i;
    s32 k;

    error = PakInitPort(0);
    if (error == 0) {
        error = PakLoadSave(0, &gFePakSave);
        if (error == 0) {
            gFePakSave.timesValid = 1;
            for (i = 0, k = 0; i < 90; i++) {
                gFePakSave.times[k++] = gBestTimeTables[i].name[0];
                gFePakSave.times[k++] = gBestTimeTables[i].name[1];
                gFePakSave.times[k++] = gBestTimeTables[i].name[2];
                gFePakSave.times[k++] = gBestTimeTables[i].minutes;
                gFePakSave.times[k++] = gBestTimeTables[i].seconds;
                gFePakSave.times[k++] = gBestTimeTables[i].hundredths;
                gFePakSave.times[k++] = gBestTimeTables[i].truck;
            }
            gFePakSave.checksum = PakSaveChecksum(&gFePakSave);
            error = PakWriteSave(0, &gFePakSave);
            if (error == 0) {
                FeMenuReplace(&gFeMenuTimesSaved, 0);
                gTimesLoaded = 1;
                return;
            }
            gFePakSave.timesValid = 0;
            gFePakSave.checksum = PakSaveChecksum(&gFePakSave);
        }
    }
    FePakErrorReplace(error);
}

void FeSaveOptionsConfirm(void)
{
    gFeMsgTimer = 60;
    FeMenuReplace(&gFeMenuSavingConfig, 0);
}

/* Save the options: ask first (menu gFeMenuOverwriteConfig) when the pak holds
 * options and none were loaded. */
void FeSaveOptionsAsk(void)
{
    s32 error;
    FeMenu *menu;
    s32 item;

    error = PakInitPort(0);
    if (error != 0) {
        FePakErrorEnter(error);
        return;
    }
    PakLoadSave(0, &gFePakSave);
    if (gOptionsLoaded == 0 && gFePakSave.optionsValid == 1) {
        menu = &gFeMenuOverwriteConfig;
        item = 1;
    } else {
        gFeMsgTimer = 60;
        menu = &gFeMenuSavingConfig;
        item = 0;
    }
    FeMenuPush(menu, item);
}

/* Write the options to the Controller Pak. */
void FePakSaveOptions(void)
{
    s32 error;

    error = PakInitPort(0);
    if (error == 0) {
        error = PakLoadSave(0, &gFePakSave);
        if (error == 0) {
            gFePakSave.optionsValid = 1;
            gFePakSave.unk2A0 = 0;
            gFePakSave.effects = gEffectsSetting;
            gFePakSave.music = gMusicSetting;
            gFePakSave.winShowTrack = gWinShowTrackSprite;
            gFePakSave.aiPacing = gAiPacing;
            gFePakSave.aiDifficulty = gAiDifficulty;
            gFePakSave.speedInMph = gSpeedInMph;
            gFePakSave.buttons[0][0] = gPadButtonMaps[0].accel;
            gFePakSave.buttons[0][1] = gPadButtonMaps[0].brake;
            gFePakSave.buttons[0][2] = gPadButtonMaps[0].shiftUp;
            gFePakSave.buttons[0][3] = gPadButtonMaps[0].shiftDown;
            gFePakSave.buttons[0][4] = gPadButtonMaps[0].nitro;
            gFePakSave.buttons[0][5] = gPadButtonMaps[0].view;
            gFePakSave.buttons[0][6] = gPadButtonMaps[0].radio;
            gFePakSave.buttons[0][7] = gSteerSensitivity[0];
            gFePakSave.buttons[1][0] = gPadButtonMaps[1].accel;
            gFePakSave.buttons[1][1] = gPadButtonMaps[1].brake;
            gFePakSave.buttons[1][2] = gPadButtonMaps[1].shiftUp;
            gFePakSave.buttons[1][3] = gPadButtonMaps[1].shiftDown;
            gFePakSave.buttons[1][4] = gPadButtonMaps[1].nitro;
            gFePakSave.buttons[1][5] = gPadButtonMaps[1].view;
            gFePakSave.buttons[1][6] = gPadButtonMaps[1].radio;
            gFePakSave.buttons[1][7] = gSteerSensitivity[1];
            gFePakSave.inputFlags = gRaceInputActive >> 16;
            gFePakSave.checksum = PakSaveChecksum(&gFePakSave);
            error = PakWriteSave(0, &gFePakSave);
            if (error == 0) {
                FeMenuReplace(&gFeMenuConfigSaved, 0);
                gOptionsLoaded = 1;
                return;
            }
            gFePakSave.optionsValid = 0;
            gFePakSave.checksum = PakSaveChecksum(&gFePakSave);
        }
    }
    FePakErrorReplace(error);
}

/* Best-times screen for the selected track (held 0x40000000 on pad 0
 * picks the reversed set when unlocked) via game mode 7. */
void FeShowBestTimes(void)
{
    s32 bits[3] = { 0x10000, 0x20000, 0x40000 };

    SoundStopAll();
    SoundClearSlots();
    gRecordTrack = gFeMenuCursor;
    if ((gPadInput[0] & 0x40000000) && gFeMenuCursor < 3 && (gRaceInputActive & bits[gFeMenuCursor])) {
        gRecordTrack = gFeMenuCursor + 6;
    }
    gNewRecordRank = -1;
    gGameMode = 7;
    gBestTimesView = 1;
    D_80322BF8 = 1;
    gFeMenuDone = 1;
}

void FeCircuitStart(void)
{
    if (gCircuitRace == 0 && gQualifyMode == 1) {
        FeMenuPush(&gFeMenuCircuitIntro, 0);
        return;
    }
    FeStartRaceRumbleCheck();
}

void FeCircuitContinue(void)
{
    D_80322B7C = 1;
    FeCircuitStart();
}

/* Continue a season from the saved tuning and cash. */
void FeCircuitRetry(void)
{
    D_80322B7C = 1;
    gPlayerTruckPick[0] = gTruckChoice[0];
    if (gCircuitSaved[0] < 2) {
        gCircuitSaved[0] = 2;
    }
    gPlayerTuning[0].value[0] = gCircuitSaved[0];
    gPlayerTuning[0].value[1] = gCircuitSaved[1];
    gPlayerTuning[0].value[2] = gCircuitSaved[2];
    gPlayerTuning[0].value[3] = gCircuitSaved[3];
    gPlayerTuning[0].value[4] = gCircuitSaved[4];
    gPlayerTuning[0].value[5] = gCircuitSaved[5];
    gPlayerCash[0] = gCircuitSaved[6];
    FeStartRaceRumbleCheck();
}

void FeOpenResumeCircuit(void)
{
    D_80322B7C = 1;
    gQualifyMode = 1;
    gNumPlayers = 1;
    FeMenuPush(&gFeMenuResumeEnter, 0);
}

/* After a season race: the last race of stage 3 records the result in
 * gCircuitResults and picks menu gFeMenuCircuit (next) or gFeMenuRankTooLow. */
void FeAfterCircuitRace(void)
{
    FeMenu *menu;

    D_80322BF8 = 1;
    if (gQualifyMode == 0) {
        FeStartRaceRumbleCheck();
        return;
    }
    if (gQualifyStage == 3 && ((gCircuitRace == 5 && gAiDifficulty < 2) || (gCircuitRace == 8 && gAiDifficulty >= 2))) {
        D_80322BF8 = 0;
        if (gCircuitRace == 8 && !(gRaceInputActive & 0x40000)) {
            gHiddenTrackWon = 1;
            gRaceInputActive |= 0x40000;
        }
        gCircuitResults[gQualifyStage * 9 + gCircuitRace] = gRacers[gPlayerRacers[0]].place << 24;
        gCircuitResults[gQualifyStage * 9 + gCircuitRace] |= gFinishTime.minutes << 16;
        gCircuitResults[gQualifyStage * 9 + gCircuitRace] |= gFinishTime.seconds << 8;
        gCircuitResults[gQualifyStage * 9 + gCircuitRace] |= gFinishTime.hundredths;
        if ((gCircuitResults[gQualifyStage * 9 + gCircuitRace] >> 24) >= gPrizeLastPlace[gQualifyStage]) {
            menu = &gFeMenuRankTooLow;
        } else {
            gCircuitRace++;
            menu = &gFeMenuCircuit;
        }
        FeMenuSet(menu, 0);
        return;
    }
    FeStartRace();
}

void FeJustPlay(void)
{
    s32 error;

    D_80322B7C = 0;
    gQualifyMode = 0;
    gNumPlayers = 1;
    error = PakInitPort(0);
    if (error != 1) {
        if (error != 0) {
            FePakErrorEnter(error);
            return;
        }
        if (PakIsFull(0) != 0) {
            FeMenuPush(&gFeMenuPakFull, 2);
            return;
        }
    }
    FeStartRaceRumbleCheck();
}

/* Draw text centred on x (at most 40 characters). The width sum of the
 * first pass reuses the glyph width variable, as retail's s1 does. */
void FeTextDrawCentered(s32 x, s32 y, char *str)
{
    s32 len;
    s32 c;
    s32 i;
    s32 height;
    DrawBlit *quad;
    u32 packed;
    s32 width;
    s32 v;
    s32 u;
    s32 lastColumn;
    s32 cx;
    s32 right;
    s32 left;
    s32 scaledWidth;
    s32 bottom;

    len = 0;
    width = 0;
    gTextX = x;
    while (len < 40) {
        c = *str - 0x20;
        if (c < 0) {
            break;
        }
        gFeGlyphs[len] = gTextCharMap[c];
        width += 1 + gTextGlyphs[gFeGlyphs[len]].width;
        len++;
        str++;
    }
    if (len + gTextQuadCount < 0x145) {
        quad = &gFeBlitScratch;
        height = gTextGlyphHeight;
        gTextX -= (s32)(width * gTextScale * 1.6f + 0.5f) / 2;
        for (i = 0; i != len; i++) {
            packed = gTextGlyphs[gFeGlyphs[i]].cell;
            width = gTextGlyphs[gFeGlyphs[i]].width;
            v = (packed >> 8) * gTextGlyphHeight;
            lastColumn = width - 1;
            u = packed & 0xFF;
            quad->st[0] = (v << 8) + u;
            quad->st[1] = (v << 8) + (u + lastColumn);
            quad->st[2] = ((v + height) << 8) + (u + lastColumn);
            quad->st[3] = ((v + height) << 8) + u;
            cx = gTextX;
            right = cx + (s32)(lastColumn * gTextScale * 1.6f + 0.5f);
            if (gTextScale == 1.0f) {
                s32 want = width;
                left = cx * 0.625f;
                do {
                    scaledWidth = (s32)(right * 0.625f) - left;
                    right -= (want < scaledWidth);
                    right += (scaledWidth < want);
                } while (scaledWidth != want);
            }
            bottom = y + (s32)(height * 1.67f + 0.5f);
            quad->texture = gTextFontTexels;
            quad->x0 = cx;
            quad->y0 = y;
            quad->x1 = right;
            quad->y1 = y;
            quad->x2 = right;
            quad->x3 = cx;
            quad->y2 = bottom;
            quad->y3 = bottom;
            quad->palette = gTextFontPalette + gTextPalette;
            quad->flags = (gTextMode & 0x2C00) | 0x300;
            GfxDrawSprite(quad);
            gTextX += (s32)((width + 1) * gTextScale * 1.6f + 0.5f);
        }
    }
}

/* Front-end camera: no rotation, 1500 back. */
void FeCameraReset(void)
{
    gCamera->angle[0] = gCamera->angle[1] = gCamera->angle[2] = 0;
    gCamera->eye.x = 0;
    gCamera->eye.y = 0;
    gCamera->eye.z = -1500.0f;
    gCamera->mtx[0][0] = 1.0f;
    gCamera->mtx[0][1] = 0;
    gCamera->mtx[0][2] = 0;
    gCamera->mtx[0][3] = 0;
    gCamera->mtx[1][0] = 0;
    gCamera->mtx[1][1] = 1.0f;
    gCamera->mtx[1][2] = 0;
    gCamera->mtx[1][3] = 0;
    gCamera->mtx[2][0] = 0;
    gCamera->mtx[2][1] = 0;
    gCamera->mtx[2][2] = 1.0f;
    gCamera->mtx[2][3] = 1500.0f;
}

/* Task: a spinning cursor arrow (a truck-textured object) at the task's
 * x/y until alive is cleared. */
void FeCursorArrowTask(void)
{
    SceneObject *obj;

    obj = ObjAllocClear(D_8016E2C8);
    obj->flags = 0;
    obj->paletteBase = gRacerObjs[0]->paletteBase;
    obj->imageBase = gRacerObjs[0]->imageBase;
    obj->paletteTable = gRacerObjs[0]->paletteTable;
    obj->tag = 0;
    ObjAddActive(obj);
    obj->angle[0] = 0x80000000;
    obj->angle[1] = 0x80000000;
    obj->pos.z = 0;
    obj->angle[2] = 0;
    TASK_CTX(FeCursorTask)->alive = 1;
    do {
        obj->pos.x = TASK_CTX(FeCursorTask)->x;
        obj->pos.y = TASK_CTX(FeCursorTask)->y;
        obj->angle[1] += TASK_CTX(FeCursorTask)->spin;
        TaskWait(0, 1);
    } while (TASK_CTX(FeCursorTask)->alive != 0);
    ObjFree(obj);
    TaskExit();
}

/* Whether func is in the left/right adjuster list. */
s32 FeIsAdjuster(void *func)
{
    s32 i;

    for (i = 0; gFeAdjusters[i] != (void *)-1; i++) {
        if (gFeAdjusters[i] == func) {
            return 1;
        }
    }
    return 0;
}

/* The menu task: draws the current menu gFeMenu with cursor arrows and
 * the hint line, moves the cursor (pad 1 can take over unless
 * gFirstBootMenu says otherwise), runs item functions, and after the menu
 * loop ends starts the race, the results/state task or the splash.
 * Items are addressed as menu->items + sel: retail adds the scaled index
 * to the menu pointer, which &menu->items[sel] does not. */
void FrontEndMenuTask(void)
{
    FeCursorTask *left;
    FeCursorTask *right;
    s32 *menu;
    s32 pad;
    s32 idle;
    s32 timeout;
    s32 count;
    s32 i;
    s32 sel;
    s32 players;
    volatile u32 *pressed;
    s32 *pick;

    D_80322B8C = 0;
    D_80322BF8 = 0;
    AssetLoadFrontEndBankE();
    pad = 0;
    gFeLogoPalette = AssetDescUnpack(&D_801FD7C0, &gFeLogoImage);
    gRacerTrucks[0] = 1;
    TruckLoadAsset(1);
    idle = 0;
    PakSaveClear((u32 *)&gFePakSave);
    TaskKillClass(0xC000, 0xC000);
    timeout = 400;
    ObjPoolInit();
    TaskWait(0, 2);
    SoundStopAll();
    gMenuScreen = 10;
    D_80322B7C = 0;
    gFeMenuDone = 0;
    gSpriteQuad = gFullScreenSprite;
    TextSetFont(0);
    gFeMenuCursor = 0;
    gScreenBlanked = 0;
    gFeMenu = (FeMenu *)TASK_CTX(FrontEndMenuCtx)->menu;
    FeCameraReset();
    if (!(gQualifyMode == 1 && gQualifyStage == 3
          && ((gCircuitRace == 5 && gAiDifficulty < 2) || (gCircuitRace == 8 && gAiDifficulty >= 2)))) {
        MusicPlayAtMusicVolume(12);
    }
    left = TaskCreateRaw(FeCursorArrowTask, 0xC000);
    left->spin = 0xFC000000;
    right = TaskCreateRaw(FeCursorArrowTask, 0xC000);
    right->spin = 0x04000000;
    gFeMsgTimer = 2000;
    if (gFeMenu == &gFeMenuLegal) {
        gFeMsgTimer = 150;
        D_8031EBD4 = 0;
        if (gPadInput[0] & 4) {
            D_8031EBD4 = 1;
        }
    }
    do {
        if (idle-- < 0) {
            idle = 0;
        }
    again:
        TextSetFont(0);
        /* The menu is walked as words (retail keeps the title x load after
         * the gTextPalette store, so it is not a struct field read), and
         * the same pointer then steps through the items. */
        menu = (s32 *)gFeMenu;
        count = ((FeMenu *)menu)->count;
        if (((FeMenu *)menu)->update != 0 && ((FeMenu *)menu)->update() != 0) {
            goto again;
        }
        TextSetFont(0);
        gTextPalette = 0;
        FeTextDrawCentered(menu[0], menu[1], (char *)menu[2]);
        if (count == 0) {
            left->x = -1000;
            left->y = -1000;
            right->x = -1000;
            right->y = -1000;
        } else {
            menu += 8;
            left->x = -((FeMenuItem *)menu)[gFeMenuCursor].cursorX;
            left->y = ((FeMenuItem *)menu)[gFeMenuCursor].cursorY;
            right->x = ((FeMenuItem *)menu)[gFeMenuCursor].cursorX;
            right->y = ((FeMenuItem *)menu)[gFeMenuCursor].cursorY;
            for (i = 0; i < count; i++) {
                if (i == gFeMenuCursor) {
                    gTextPalette = 0x60;
                } else {
                    gTextPalette = 0;
                }
                FeTextDrawCentered(((FeMenuItem *)menu)->x, ((FeMenuItem *)menu)->y, ((FeMenuItem *)menu)->text);
                menu += 6;
            }
        }
        TaskWait(0, 1);
        if (gFeMenu == &gFeMenuMain) {
            FeDrawBackdropA();
        } else {
            FeDrawBackdropB();
        }
        if (count != 0) {
            TextSetFont(1);
            gTextPalette = 0x20;
            if (gFeMenu->parent != 0) {
                if (FeIsAdjuster((gFeMenu->items + gFeMenuCursor)->func)) {
                    FeTextDrawCentered(256, 360, "LEFT/RIGHT-SELECT   B-LAST MENU");
                } else {
                    FeTextDrawCentered(256, 360, "A-SELECT   B-LAST MENU");
                }
            } else if (FeIsAdjuster((gFeMenu->items + gFeMenuCursor)->func)) {
                FeTextDrawCentered(256, 360, "JOYSTICK");
            } else {
                FeTextDrawCentered(256, 360, "A-SELECT");
            }
        }
        ObjDrawAll();
        if (count != 0) {
            if (gPadInputPressed[1] != 0 && idle == 0 && gFirstBootMenu != 1) {
                pad = 1;
            } else if (gPadInputPressed[0] != 0 && idle == 0) {
                if (gFirstBootMenu != 2) {
                    pad = 0;
                }
            }
            pressed = &gPadInputPressed[pad];
            if (*pressed != 0) {
                idle = 15;
                timeout = 400;
            }
            sel = gFeMenuCursor;
            if ((gFeMenu->items + sel)->x != -1) {
                if (*pressed & 0x02000000) {
                    gFeMenuCursor = sel + 1;
                    SoundPlay(0x42F);
                    if (gFeMenuCursor >= count) {
                        gFeMenuCursor = 0;
                        gFeListRow = 0;
                        *pressed = 0;
                    }
                } else if ((*pressed & 0x04000000) && ((gFeMenu->items + sel - 1)->x != -1 || gFeListCount != -1)) {
                    gFeMenuCursor = sel - 1;
                    SoundPlay(0x432);
                    if (gFeMenuCursor < 0) {
                        gFeMenuCursor = count - 1;
                    }
                }
            }
            if (gPadInputPressed[pad] & 0x10000) {
                if (gFeMenu == &gFeMenuController) {
                    SoundPlay(0x43B);
                    FeButtonSetupExit();
                } else if (gFeMenu->parent != 0) {
                    SoundPlay(0x43B);
                    gFeMenuCursor = gFeMenu->parentItem;
                    gFeMenu = gFeMenu->parent;
                }
            }
            if (FeIsAdjuster((gFeMenu->items + gFeMenuCursor)->func)) {
                pressed = &gPadInputPressed[pad];
                if (*pressed & 0x800000) {
                    (gFeMenu->items + gFeMenuCursor)->func(-1);
                }
                if (*pressed & 0x01000000) {
                    (gFeMenu->items + gFeMenuCursor)->func(1);
                }
            } else if (gPadInputPressed[pad] & 0x20) {
                if ((gFeMenu->items + gFeMenuCursor)->func == (void *)-2) {
                    if (gFeMenu->parent != 0) {
                        SoundPlay(0x43B);
                        gFeMenuCursor = gFeMenu->parentItem;
                        gFeMenu = gFeMenu->parent;
                    } else {
                        gFeMenuDone = 1;
                    }
                } else {
                    players = (gFeMenu->players & (0xF << (gFeMenuCursor * 4))) >> (gFeMenuCursor * 4);
                    if (players == 0 || players - 1 == pad) {
                        gFirstBootMenu = players;
                        SoundPlay(0x43B);
                        (gFeMenu->items + gFeMenuCursor)->func();
                    } else {
                        SoundPlay(0x44D);
                    }
                }
            }
        }
        timeout--;
        if (timeout <= 0 && TASK_CTX(FrontEndMenuCtx)->flag == 1 && gFeMenu != &gFeMenuController
            && gFeMenu != &gFeMenuButtonsRemapped) {
            gFirstBoot = 1;
            gFeMenuDone = 1;
        }
    } while (gFeMenuDone == 0);
    gScreenBlanked = 1;
    left->alive = 0;
    right->alive = 0;
    TaskWait(0, 2);
    if (gFirstBoot == 1) {
        gFirstBoot = 0;
        TaskCreate(CreditsPromptTask, 0xC000);
        TaskCreate(CreditsStartWatchTask, 0xC000);
        TaskCreateRaw(FrontEndSplashTask, 0xC000);
        TaskExit();
    }
    if (D_80322BF8 == 1) {
        if (gNewRecordRank != -1 && gGameMode != 7) {
            gCreditStartUnused = 1;
            gNewRecordRank = -1;
            gMenuScreen = -1;
            TaskCreate(GameModeStartTask, 0xC000);
            TaskExit();
        }
        D_80322CC4 = AssetDescUnpack(&D_802E18C0, &D_80322CB0);
        gFeSheetPalette = AssetDescUnpack(&D_80227E80, &gFeSheetImage);
        gDigitPaletteBase = AssetDescUnpack(&gHudGlyphSheetDesc, &gDigitImageBase);
        TaskCreateRaw(FrontEndStateTask, 0xC000);
        TaskExit();
    }
    gCameraMode[0] = 8;
    ((PlayerTask *)TaskCreate(CameraTask, 0xC000))->player = 0;
    D_80322CC4 = AssetDescUnpack(&D_802E18C0, &D_80322CB0);
    D_80322C84 = AssetDescUnpack(&D_8025A7A0, &D_80322C40);
    D_80322C74 = AssetDescUnpack(&D_802FC0A0, &D_80322C8C);
    SkyLoad(12);
    if (D_80322B8C != 0) {
        gPlayerTruckPick[0] = gTruckChoice[0];
        pick = &gTruckPickMap[7];
        for (i = 7; i >= 0; i--) {
            *pick-- = i;
        }
        i = 8; /* retail keeps the 8 in the loop counter's register */
        gNumRacers = i;
        RaceSetupEntrants();
        RaceChooseAiTrucks();
        RacerSpawnTruckObjs(gRacerTrucks, gNumRacers);
        TaskCreateRaw(FeCreditsScrollTask, 0xC000);
        TaskExit();
    }
    gCircuitSaved[0] = gPlayerTuning[0].value[0];
    gCircuitSaved[1] = gPlayerTuning[0].value[1];
    gCircuitSaved[2] = gPlayerTuning[0].value[2];
    gCircuitSaved[3] = gPlayerTuning[0].value[3];
    gCircuitSaved[4] = gPlayerTuning[0].value[4];
    gCircuitSaved[5] = gPlayerTuning[0].value[5];
    gCircuitSaved[6] = gPlayerCash[0];
    if (D_80322B7C != 1) {
        gNumRacers = 8;
        RaceSetupEntrants();
        RaceChooseAiTrucks();
        gGameMode = 2;
        gContinuing = 0;
        TaskCreateRaw(FrontEndResultsTask, 0xC000);
    } else {
        gNumRacers = 8;
        RaceSetupEntrants();
        RaceChooseAiTrucks();
        gPadInputPressed[0] &= ~0x24;
        gPadInputPressed[1] &= ~0x24;
        TaskCreate(RaceStartTask, 0x1800);
        gPathDirection = 1;
        if (gNumPlayers == 1) {
            gFrameFunc = gFrameFuncRace;
        } else {
            gFrameFunc = FrameTwoPlayer;
        }
        gGameMode = 3;
    }
    TaskExit();
}
