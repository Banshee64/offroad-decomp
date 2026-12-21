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
 * D_803204A8, else with no argument on A; (void *)-2 means "back". */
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

/* The cursor arrow tasks (func_8031C318). */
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
    /* 0x08 */ u8 truck; /* D_8010232C */
    /* 0x09 */ u8 circuit; /* gQualifyStage */
    /* 0x0A */ u8 race; /* D_80090478 */
    /* 0x0B */ u8 difficulty; /* gAiDifficulty */
    /* 0x0C */ float carriedDifficulty;
    /* 0x10 */ s32 cash;
    /* 0x14 */ u32 times[36]; /* D_80102120 */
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
extern char *D_80082758[]; /* track names, in race order */
extern s32 D_8006D9BC, D_8006D9C0, D_8006D9C4, D_8006D9E4;
extern s32 D_80090478;
extern u32 D_8009048C;
extern s32 D_80096A44; /* last saved-game slot, -1 for none */
extern s32 D_800907C8[]; /* saved season: six tuning words, then the cash */
extern s32 D_800D531C[];          /* per player: chosen truck slot */
extern s32 D_80101D5C;
extern s32 D_80102120[];
extern s32 D_8010232C[];          /* per player: its truck */
extern u32 D_8012C34C;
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
extern void func_8030EF04(void);
extern void func_80313DCC(void);
extern void func_80313E80(void);
extern void FrontEndResultsTask(void);
extern void FrontEndStateTask(void);
extern void FrontEndSplashTask(void);

/* Data of the first front-end object. */
extern char *D_8031E6A0; /* "1ST2ND3RD4TH": ordinals, three letters each */

/* This object's menus and pak notes, defined after func_80316254. */
extern FeMenu D_8031EF68, D_8031EFD0, D_8031F080, D_8031F0A0, D_8031F0F0,
    D_8031F158, D_8031F220, D_8031F2B8, D_8031F398, D_8031F448, D_8031F4C8,
    D_8031F5C0, D_8031F628, D_8031F690, D_8031F6E0, D_8031F760, D_8031F798,
    D_8031F7D0, D_8031F820, D_8031F840, D_8031F890, D_8031F8E0, D_8031F918,
    D_8031F968, D_8031F9A0, D_8031F9F0, D_8031FA10, D_8031FA60, D_8031FAB0,
    D_8031FB20, D_8031FB40, D_8031FB90, D_8031FBC8, D_8031FC00, D_8031FC38,
    D_8031FCA8, D_8031FD10, D_8031FD60, D_8031FD98, D_8031FDD0, D_8031FE08,
    D_8031FE58, D_8031FE90, D_8031FEC8, D_8031FEE8, D_8031FF38, D_8031FF70,
    D_8031FF90, D_8031FFB0, D_8031FFD0, D_80320008, D_80320040, D_80320060,
    D_80320098, D_803200E8, D_80320120, D_80320158, D_80320190, D_803201E0,
    D_80320218, D_80320250;
extern OSPfsState D_80320288[16];
extern void *D_803204A8[];

/* Overlay BSS. */
extern DrawBlit D_803222E0;
extern s8 D_80322320[];
extern FePakSave D_80322350;
extern u32 D_80322B58; /* logo palette */
extern s32 D_80322B7C;
extern s32 D_80322B80;
extern s32 D_80322B84; /* highlighted note / saved game */
extern s32 D_80322B8C;
extern s32 D_80322BD8;
extern s32 D_80322BF8;
extern s32 D_80322C18; /* menu cursor */
extern s32 D_80322C20;
extern s32 D_80322C38;
extern u32 D_80322C40;
extern FeMenu *D_80322C48; /* current menu */
extern s32 D_80322C60;
extern s32 D_80322C68;
extern s32 D_80322C70;
extern u32 D_80322C74;
extern u32 D_80322C80; /* logo image */
extern u32 D_80322C84, D_80322C8C;
extern char *D_80322C98;
extern s32 D_80322CAC;
extern u32 D_80322CB0;
extern s32 D_80322CB8;
extern u32 D_80322CC4;
extern s32 D_80322CC8;
extern s32 D_80322CCC; /* notes listed */
extern s32 D_80322CD4;

void func_80315C04(void);
s32 func_80316198(s32 error);
s32 func_80316254(s32 error);
s32 func_80316B3C(void);
s32 func_80316CFC(void);
s32 func_80316D34(void);
s32 func_80316DA0(void);
s32 func_803170FC(void);
s32 func_80317198(void);
s32 func_803171F8(void);
s32 func_80317230(void);
s32 func_8031727C(void);
s32 func_803172C8(void);
s32 func_8031733C(void);
s32 func_803173D8(void);
s32 func_80317610(void);
s32 func_80317670(void);
s32 func_80317720(void);
s32 func_80317780(void);
s32 func_80317824(void);
s32 func_803178B4(void);
s32 func_80317930(void);
s32 func_803179A8(void);
s32 func_80317A20(void);
s32 func_80317B20(void);
s32 func_80317BB4(void);
s32 func_80317C34(void);
s32 func_80317C94(void);
s32 func_80317CE0(void);
s32 func_80317F74(void);
s32 func_80317FFC(void);
s32 func_80318070(void);
s32 func_803180B8(void);
s32 func_8031812C(void);
s32 func_803181A0(void);
s32 func_80318220(void);
s32 func_803182A8(void);
s32 func_803182F4(void);
s32 func_80318354(void);
s32 func_803183D0(void);
s32 func_8031844C(void);
s32 func_803184C8(void);
s32 func_80318C44(void);
s32 func_80318D08(void);
s32 func_80318D4C(void);
s32 func_80318D6C(void);
s32 func_80318DB0(void);
s32 func_80318EB0(void);
s32 func_80318F24(void);
s32 func_80318F98(void);
s32 func_80319404(void);
s32 func_8031988C(void);
s32 func_80319994(void);
s32 func_80319A34(void);
void func_80319BC8(void);
void func_80319C14(void);
void func_80319C3C(void);
void func_80319C64(void);
void func_80319D90(void);
void func_80319DC0(void);
void func_80319DF0(void);
void func_80319E20(void);
void func_80319E54(void);
void func_80319E7C(void);
void func_80319EA4(void);
void func_80319ECC(void);
void func_80319EF4(FeMenu *menu, s32 item);
void func_80319F20(FeMenu *menu, s32 item);
void func_80319F6C(FeMenu *menu, s32 item);
void func_80319F84(void);
void func_80319FA0(void);
void func_8031A000(void);
void func_8031A058(void);
void func_8031A0C4(void);
void func_8031A420(void);
void func_8031A448(void);
void func_8031A4C0(void);
void func_8031A4E8(void);
void func_8031A5D0(void);
void func_8031A5F8(void);
void func_8031A620(void);
void func_8031A648(void);
void func_8031A7F0(void);
void func_8031A818(void);
void func_8031A930(s32 dir);
void func_8031A9A8(s32 dir);
void func_8031A9F8(s32 dir);
void func_8031AA2C(s32 dir);
void func_8031AA60(s32 dir);
void func_8031AA94(s32 dir);
void func_8031AAC8(s32 dir);
void func_8031AAFC(s32 dir);
void func_8031AB50(void);
void func_8031AC34(s32 dir);
void func_8031AEBC(void);
void func_8031AF84(void);
void func_8031AFD4(void);
void func_8031B0C0(void);
void func_8031B0E8(void);
void func_8031B110(void);
void func_8031B138(void);
void func_8031B160(void);
void func_8031B188(void);
void func_8031B3BC(void);
void func_8031B4F0(void);
void func_8031B524(void);
void func_8031B5B0(void);
void func_8031B71C(void);
void func_8031B750(void);
void func_8031B7E8(void);
void func_8031BA38(void);
void func_8031BB18(void);
void func_8031BB70(void);
void func_8031BB9C(void);
void func_8031BC60(void);
void func_8031BCA4(void);
void func_8031BE74(void);
void func_8031BF08(s32 x, s32 y, char *str);

/* This object's .data starts here. Its string literals go to .rodata where
 * each initializer is defined (in reverse order within one initializer):
 * retail has these names before func_803160DC's jump table, and the menu
 * strings between func_80316254's jump table and the first function
 * literal, so the menus are defined after func_80316254. */
/* section: .data 0x8031EBD0 */
s32 D_8031EBD0 = 0; /* message page timer */
s32 D_8031EBD4 = 0;
s32 D_8031EBD8[16] = { 0 }; /* PakReadDirectory results per note */
s32 D_8031EC18 = 0; /* free pages */
/* Truck names by truck; "XX" takes the saved game's number. */
char *D_8031EC1C[] = { "TROPHYXX", "MINIXX", "BUGGYXX", "HEAVYXX", "MONSTERXX", "THUNDERXX", "PUNISHERXX", "CRUSHERXX" };
char *D_8031EC3C[] = { "VERY EASY", "EASY", "NORMAL", "HARD", "VERY HARD" }; /* difficulty names */
s32 D_8031EC50[] = { 6, 4, 5, 5, 7, 7, 8, 7 }; /* offset of the "XX" */
/* The intro logo pieces (func_80315C04). */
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

void func_80315AD0(void)
{
    D_80322B80 = D_80322C38 = D_80322C20 = 0x40000000;
    D_80322BD8 = 0x200;
    D_80322CAC = 0;
    D_80322C60 = 0;
    D_80322C68 = 0x180;
}

void func_80315B1C(void)
{
    s32 i;

    i = 0; /* one step: func_80315F70's frame loop with a count of 1 */
    do {
        if (D_80322C68 > 320) {
            D_80322B80 += 0xFF000000;
            D_80322C38 += 0xFF000000;
            D_80322C20 += 0xFF000000;
            D_80322BD8 -= 8;
        } else if (D_80322C68 == 320) {
            MusicPlayAtMusicVolume(D_80101D5C);
        }
        D_80322C68--;
    } while (--i >= 0);
    func_80315C04();
}

void func_80315C04(void)
{
    SpriteQuadSetView(D_80322C60, D_80322CAC, D_80322BD8, D_80322C20, D_80322C38, D_80322B80);
    SpriteQuadDraw3D(&D_8031EC70, D_80322B58, D_80322C80);
    SpriteQuadDraw3D(&D_8031ECBC, D_80322B58, D_80322C80);
    if (gLinkDisabled & 1) {
        SpriteQuadDraw3D(&D_8031EDA0, D_80322B58, D_80322C80);
        SpriteQuadDraw3D(&D_8031EDEC, D_80322B58, D_80322C80);
    } else {
        SpriteQuadDraw3D(&D_8031ED08, D_80322B58, D_80322C80);
        SpriteQuadDraw3D(&D_8031ED54, D_80322B58, D_80322C80);
    }
    SpriteQuadDraw3D(&D_8031EE38, D_80322B58, D_80322C80);
    SpriteQuadDraw3D(&D_8031EE84, D_80322B58, D_80322C80);
    SpriteQuadDraw3D(&D_8031EED0, D_80322B58, D_80322C80);
    SpriteQuadDraw3D(&D_8031EF1C, D_80322B58, D_80322C80);
    SpriteQuadEndStub();
}

/* Draws a w x h texel CI8 block of the logo image (row `row`, palette
 * offset `palette`) at (x, y), scaled from texels to screen units. */
void func_80315DB4(s32 x, s32 y, s32 w, s32 h, s32 row, s32 palette)
{
    DrawBlit blit;

    blit.flags = 0x4300;
    blit.palette = D_80322B58 + palette * 2;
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
    blit.texture = D_80322C80 + (row << 8);
    GfxDrawSprite(&blit);
}

void func_80315EB8(void)
{
    func_80315DB4(0, 0, 160, 130, 610, 0);
    func_80315DB4(256, 0, 160, 130, 480, 0);
}

void func_80315F10(void)
{
    func_80315DB4(0, 0, 160, 240, 240, 256);
    func_80315DB4(256, 0, 160, 240, 0, 256);
}

void func_80315F70(void)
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
        func_80315C04();
    }
}

void func_80316038(void)
{
    gSpriteQuad = gFullScreenSprite;
    func_80315AD0();
    SoundPlay(0x40E);
    while (1) {
        if (D_80322C68 <= 0) {
            TaskCreateRaw(func_80313DCC, 0xC000);
            gPadInputPressed[0] &= 0xC083;
            gPadInputPressed[1] &= 0xC083;
            TaskExit();
        }
        func_80315B1C();
        TaskWait(0, 1);
    }
}

/* Pak error 1-6: the message menu for it (func_80319F6C); 0 for none, -1
 * when there was an error. func_80316198 and func_80316254 are the same
 * with func_80319EF4 and func_80319F20. Only the jump-table load differs
 * (rodata placement, see the file header). */
s32 func_803160DC(s32 error)
{
    s32 result = -1;

    switch (error) {
    case 1:
        func_80319F6C(&D_8031F760, 0);
        break;
    case 2:
        func_80319F6C(&D_8031FB40, 1);
        break;
    case 3:
        func_80319F6C(&D_8031F7D0, 1);
        break;
    case 4:
        func_80319F6C(&D_8031F8E0, 0);
        break;
    case 5:
        func_80319F6C(&D_8031F918, 0);
        break;
    case 6:
        func_80319F6C(&D_8031F968, 0);
        break;
    case 0:
        result = 0;
        break;
    }
    return result;
}

s32 func_80316198(s32 error)
{
    s32 result = -1;

    switch (error) {
    case 1:
        func_80319EF4(&D_8031F760, 0);
        break;
    case 2:
        func_80319EF4(&D_8031FB40, 1);
        break;
    case 3:
        func_80319EF4(&D_8031F7D0, 1);
        break;
    case 4:
        func_80319EF4(&D_8031F8E0, 0);
        break;
    case 5:
        func_80319EF4(&D_8031F918, 0);
        break;
    case 6:
        func_80319EF4(&D_8031F968, 0);
        break;
    case 0:
        result = 0;
        break;
    }
    return result;
}

s32 func_80316254(s32 error)
{
    s32 result = -1;

    switch (error) {
    case 1:
        func_80319F20(&D_8031F760, 0);
        break;
    case 2:
        func_80319F20(&D_8031FB40, 1);
        break;
    case 3:
        func_80319F20(&D_8031F7D0, 1);
        break;
    case 4:
        func_80319F20(&D_8031F8E0, 0);
        break;
    case 5:
        func_80319F20(&D_8031F918, 0);
        break;
    case 6:
        func_80319F20(&D_8031F968, 0);
        break;
    case 0:
        result = 0;
        break;
    }
    return result;
}

/* The menus (FeMenu header, then its items). */
FeMenu D_8031EF68 = { 0, 0, " ", 0x1, 0, 0, 0, 3, {
    { 256, 225, 350, -105, "ONE_PLAYER", func_80319E7C },
    { 256, 260, 360, -210, "TWO_PLAYER", func_8031AEBC },
    { 256, 295, 280, -315, "OPTIONS", func_8031B110 },
} };
FeMenu D_8031EFD0 = { 256, 40, "ONE PLAYER", 0x111111, 0, 0, 0, 6, {
    { 256, 120, 320, 210, "JUST PLAY", func_8031BE74 },
    { 256, 155, 430, 105, "START CIRCUIT", func_8031AFD4 },
    { 256, 190, 460, 0, "RESUME CIRCUIT", func_8031BC60 },
    { 256, 225, 440, -105, "DELETE CIRCUIT", func_8031B0C0 },
    { 256, 260, 360, -210, "BEST TIMES", func_8031B138 },
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu D_8031F080 = { 0, 0, " ", 0, 0, 0, func_80318D6C, 0 };
FeMenu D_8031F0A0 = { 0, 0, " ", 0x11, 0, 0, func_80318C44, 2, {
    { -1, 0, 900, -900, " ", func_8031A648 },
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu D_8031F0F0 = { 256, 40, "BEST TIMES", 0x111, 0, 0, 0, 3, {
    { 256, 155, 490, 105, "LOAD BEST TIMES", func_8031B3BC },
    { 256, 190, 480, 0, "VIEW BEST TIMES", func_8031B160 },
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu D_8031F158 = { 256, 40, "VIEW BEST TIMES", 0x1111111, 0, 0, 0, 7, {
    { 256, 85, 260, 315, "MOJAVE", func_8031BA38 },
    { 256, 120, 260, 210, "EL PASO", func_8031BA38 },
    { 256, 155, 220, 105, "VEGAS", func_8031BA38 },
    { 256, 190, 360, 0, "PIKES PEAK", func_8031BA38 },
    { 256, 225, 330, -105, "OL' SOUTH", func_8031BA38 },
    { 256, 260, 200, -210, "BAJA", func_8031BA38 },
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu D_8031F220 = { 256, 40, "OPTIONS", 0x1100, 0, 0, 0, 5, {
    { 256, 120, 320, 210, "FEATURES", func_80319EA4 },
    { 256, 155, 330, 105, "CONTROLS", func_80319C3C },
    { 256, 190, 530, 0, "LOAD GAME CONFIG", func_8031B188 },
    { 256, 225, 530, -105, "SAVE GAME CONFIG", func_8031B750 },
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu D_8031F2B8 = { 0, 0, " ", 0, 0, 0, func_8031988C, 8, {
    { 256, 50, 530, 420, "MUSIC: 0 IIIIII.... 10", func_8031A930 },
    { 256, 85, 610, 315, "SOUND FX: 0 .......... 10", func_8031A9A8 },
    { 256, 120, 570, 210, "SKY TYPE: RANDOM ", func_8031A9F8 },
    { 256, 155, 520, 105, "TROPHY GIRLS: OFF", func_8031AA2C },
    { 256, 190, 430, 0, "ARCADE AI: OFF", func_8031AA60 },
    { 256, 225, 620, -105, "DIFFICULTY: VERY HARD ", func_8031AA94 },
    { 256, 260, 185, -210, "MPH", func_8031AAC8 },
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu D_8031F398 = { 256, 40, "FEATURES", 0x111111, 0, 0, func_80319994, 6, {
    { 256, 120, 530, 210, "MUSIC: 0 IIIIII.... 10", func_8031A930 },
    { 256, 155, 610, 105, "SOUND FX: 0 .......... 10", func_8031A9A8 },
    { 256, 190, 570, 0, "SKY TYPE: RANDOM ", func_8031A9F8 },
    { 256, 225, 520, -105, "TROPHY GIRLS: OFF", func_8031AA2C },
    { 256, 260, 185, -210, "MPH", func_8031AAC8 },
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu D_8031F448 = { 256, 40, "CONTROLS", 0x21, 0, 0, 0, 4, {
    { 256, 155, 300, 105, "PLAYER 1", func_80319DF0 },
    { 256, 190, 310, 0, "PLAYER 2", func_80319E20 },
    { 256, 225, 320, -105, "DEFAULTS", func_80319E54 },
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu D_8031F4C8 = { 256, 0, " ", 0, 0, 0, func_80319A34, 9, {
    { 256, 45, 620, 420, "STEER: LOOSE ..... TIGHT", func_8031AAFC },
    { 256, 80, 460, 315, "ACCELERATE: XX", func_8031AC34 },
    { 256, 115, 320, 210, "BRAKE: XX", func_8031AC34 },
    { 256, 150, 310, 110, "NITRO: XX", func_8031AC34 },
    { 256, 185, 370, 10, "GEAR UP: XX", func_8031AC34 },
    { 256, 220, 450, -95, "GEAR DOWN: XX", func_8031AC34 },
    { 256, 255, 300, -200, "RADIO: XX", func_8031AC34 },
    { 256, 290, 360, -300, "CAMERA: XX", func_8031AC34 },
    { 256, 325, 190, -400, "EXIT", func_8031AB50 },
} };
FeMenu D_8031F5C0 = { 256, 40, "DEFAULT CONTROLS", 0x21, 0, 0, 0, 3, {
    { 256, 155, 450, 105, "PLYR 1 DEFAULT", func_80319D90 },
    { 256, 190, 460, 0, "PLYR 2 DEFAULT", func_80319DC0 },
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu D_8031F628 = { 0, 0, " ", 0x111, 0, 0, func_80319404, 3, {
    { 256, 255, 310, -190, "CONTINUE", func_8031BB70 },
    { 256, 290, 400, -295, "SAVE CIRCUIT", func_80319C14 },
    { 256, 325, 500, -400, "CIRCUIT OPTIONS", func_8031B0E8 },
} };
FeMenu D_8031F690 = { 0, 0, " ", 0x11, 0, 0, func_80318DB0, 2, {
    { 256, 260, 240, -210, "RETRY", func_8031BB9C },
    { 256, 295, 190, -315, "QUIT", func_8031A818 },
} };
FeMenu D_8031F6E0 = { 256, 40, "CIRCUIT OPTIONS", 0x111, 0, 0, 0, 4, {
    { 256, 155, 320, 105, "FEATURES", func_80319ECC },
    { 256, 190, 330, 0, "CONTROLS", func_80319C3C },
    { 256, 225, 410, -105, "QUIT CIRCUIT", func_8031A7F0 },
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu D_8031F760 = { 0, 0, " ", 0x1, 0, 0, func_80318220, 1, {
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu D_8031F798 = { 0, 0, " ", 0x1, 0, 0, func_803181A0, 1, {
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu D_8031F7D0 = { 0, 0, " ", 0x11, 0, 0, func_803183D0, 2, {
    { 256, 260, 180, -210, "YES", func_8031A4C0 },
    { 256, 295, 165, -315, "NO", (void (*)())-2 },
} };
FeMenu D_8031F820 = { 0, 0, " ", 0, 0, 0, func_80316D34, 0 };
FeMenu D_8031F840 = { 0, 0, " ", 0x11, 0, 0, func_80316B3C, 2, {
    { -1, 0, 900, -900, " ", func_8031A420 },
    { 256, 325, 190, -400, "EXIT", func_8031A0C4 },
} };
FeMenu D_8031F890 = { 256, 225, "DELETE THIS NOTE?", 0x11, 0, 0, func_80316CFC, 2, {
    { 256, 260, 180, -210, "YES", func_8031A448 },
    { 256, 295, 165, -315, "NO", (void (*)())-2 },
} };
FeMenu D_8031F8E0 = { 0, 0, " ", 0x1, 0, 0, func_803182A8, 1, {
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu D_8031F918 = { 0, 0, " ", 0x11, 0, 0, func_80318354, 2, {
    { 256, 260, 180, -210, "YES", func_8031A620 },
    { 256, 295, 165, -315, "NO", (void (*)())-2 },
} };
FeMenu D_8031F968 = { 0, 0, " ", 0x1, 0, 0, func_803182F4, 1, {
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu D_8031F9A0 = { 0, 0, " ", 0x11, 0, 0, func_8031844C, 2, {
    { 256, 260, 180, -210, "YES", func_8031A5D0 },
    { 256, 295, 165, -315, "NO", (void (*)())-2 },
} };
FeMenu D_8031F9F0 = { 0, 0, " ", 0, 0, 0, func_80318D08, 0 };
FeMenu D_8031FA10 = { 0, 0, " ", 0x11, 0, 0, func_80318C44, 2, {
    { -1, 0, 900, -900, " ", func_8031A5F8 },
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu D_8031FA60 = { 256, 225, "DELETE THIS SAVED GAME?", 0x11, 0, 0, func_80318D4C, 2, {
    { 256, 260, 180, -210, "YES", func_8031A4E8 },
    { 256, 295, 165, -315, "NO", (void (*)())-2 },
} };
FeMenu D_8031FAB0 = { 0, 0, " ", 0x1, 0, 0, func_803184C8, 0 };
FeMenu D_8031FAD0 = { 256, 40, "BEST TIMES", 0x111, 0, 0, 0, 2, {
    { 256, 155, 500, 105, "SAVE BEST TIMES", func_8031B524 },
    { 256, 190, 310, 0, "CONTINUE", func_8031BCA4 },
} };
FeMenu D_8031FB20 = { 0, 0, " ", 0x111, 0, 0, func_80316DA0, 0 };
FeMenu D_8031FB40 = { 256, 0, " ", 0x11, 0, 0, func_803170FC, 2, {
    { 256, 290, 240, -295, "REPAIR", func_8031A058 },
    { 256, 325, 460, -400, "CONNECT AGAIN", func_8031A000 },
} };
FeMenu D_8031FB90 = { 0, 0, " ", 0x1, 0, 0, func_8031727C, 1, {
    { 256, 296, 565, -350, "CONTINUE WITHOUT", func_80319C64 },
} };
FeMenu D_8031FBC8 = { 256, 0, " ", 0x1, 0, 0, func_803171F8, 1, {
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu D_8031FC00 = { 256, 0, " ", 0x1, 0, 0, func_80317230, 1, {
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu D_8031FC38 = { 256, 0, " ", 0x1, 0, 0, func_80317198, 1, {
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu D_8031FC70 = { 0, 0, " ", 0x1, 0, 0, func_8031727C, 1, {
    { 256, 296, 580, -350, "CONTINUE WITHOUT", func_8031BB18 },
} };
FeMenu D_8031FCA8 = { 256, 0, " ", 0x1, 0, 0, func_8031733C, 3, {
    { 256, 255, 310, -190, "CONTINUE", func_8031BB18 },
    { 256, 290, 400, -295, "DELETE NOTES", func_8031A4C0 },
    { 256, 325, 190, -400, "QUIT", (void (*)())-2 },
} };
FeMenu D_8031FD10 = { 256, 0, " ", 0x1, 0, 0, func_8031733C, 2, {
    { 256, 290, 310, -295, "CONTINUE", func_80319FA0 },
    { 256, 325, 400, -400, "DELETE NOTES", func_8031A4C0 },
} };
FeMenu D_8031FD60 = { 0, 0, " ", 0, 0, 0, func_80318F24, 1, {
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu D_8031FD98 = { 0, 0, " ", 0, 0, 0, func_80318EB0, 1, {
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu D_8031FDD0 = { 0, 0, " ", 0x1, 0, 0, func_80318F98, 1, {
    { 256, 275, 310, -255, "CONTINUE", func_80319F84 },
} };
FeMenu D_8031FE08 = { 0, 0, " ", 0, 0, 0, func_80317CE0, 2, {
    { 256, 290, 530, -300, "SAVE GAME CONFIG", func_8031B750 },
    { 256, 325, 310, -400, "CONTINUE", func_80319BC8 },
} };
FeMenu D_8031FE58 = { 0, 0, " ", 0, 0, 0, func_80317C34, 1, {
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu D_8031FE90 = { 0, 0, " ", 0, 0, 0, func_80317F74, 1, {
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu D_8031FEC8 = { 0, 0, " ", 0, 0, 0, func_80317930, 0 };
FeMenu D_8031FEE8 = { 0, 0, " ", 0x11, 0, 0, func_80317780, 2, {
    { 256, 260, 180, -210, "YES", func_8031B71C },
    { 256, 295, 165, -315, "NO", (void (*)())-2 },
} };
FeMenu D_8031FF38 = { 0, 0, " ", 0, 0, 0, func_80317B20, 1, {
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu D_8031FF70 = { 0, 0, " ", 0, 0, 0, func_803179A8, 0 };
FeMenu D_8031FF90 = { 0, 0, " ", 0, 0, 0, func_803178B4, 0 };
FeMenu D_8031FFB0 = { 0, 0, " ", 0, 0, 0, func_80317A20, 0 };
FeMenu D_8031FFD0 = { 0, 0, " ", 0, 0, 0, func_803173D8, 1, {
    { 256, 325, 340, -400, "LET'S RACE", func_8031AF84 },
} };
FeMenu D_80320008 = { 0, 0, " ", 0, 0, 0, func_80317610, 1, {
    { 256, 325, 190, -400, "EXIT", func_8031A0C4 },
} };
FeMenu D_80320040 = { 0, 0, " ", 0, 0, 0, func_80317670, 0 };
FeMenu D_80320060 = { 0, 0, " ", 0, 0, 0, func_80317720, 1, {
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu D_80320098 = { 0, 0, " ", 0x11, 0, 0, func_80317824, 2, {
    { 256, 260, 180, -210, "YES", func_8031B4F0 },
    { 256, 295, 165, -315, "NO", (void (*)())-2 },
} };
FeMenu D_803200E8 = { 0, 0, " ", 0, 0, 0, func_80317BB4, 1, {
    { 256, 325, 310, -400, "CONTINUE", func_8031BCA4 },
} };
FeMenu D_80320120 = { 0, 0, " ", 0, 0, 0, func_80317C94, 1, {
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu D_80320158 = { 0, 0, " ", 0, 0, 0, func_80317FFC, 1, {
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu D_80320190 = { 0, 0, " ", 0x11, 0, 0, func_80318070, 2, {
    { 256, 260, 180, -210, "YES", func_8031A818 },
    { 256, 295, 165, -315, "NO", (void (*)())-2 },
} };
FeMenu D_803201E0 = { 0, 0, " ", 0, 0, 0, func_803172C8, 1, {
    { 256, 325, 190, -400, "EXIT", (void (*)())-2 },
} };
FeMenu D_80320218 = { 0, 0, " ", 0, 0, 0, func_8031812C, 1, {
    { 256, 325, 340, -400, "LET'S RACE", func_80319FA0 },
} };
FeMenu D_80320250 = { 0, 0, " ", 0x1, 0, 0, func_803180B8, 1, {
    { 256, 325, 340, -400, "LET'S RACE", func_80319FA0 },
} };
/* The pak's notes, as PakReadDirectory fills them. */
OSPfsState D_80320288[16] = {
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
void *D_803204A8[] = { func_8031A930, func_8031A9A8, func_8031A9F8, func_8031AA2C, func_8031AA60, func_8031AA94, func_8031AAC8, func_8031AAFC, func_8031AC34, (void *)-1 };

/* First free circuit slot in the save block, or -1. */
s32 func_80316310(void)
{
    s32 i;

    for (i = 0; i < 8; i++) {
        if (D_80322350.slotFree[i] != 0) {
            return i;
        }
    }
    return -1;
}

/* Saves the current circuit into a slot of the save block (the last one
 * used if it is still taken, else the first free one), numbering it after
 * the other saves of the same circuit, and writes the block to the pak. */
s32 func_80316344(void)
{
    s32 slot;
    s32 number;
    s32 i;
    s32 offset;
    s32 error;
    s32 *truck;
    s32 *src;
    s32 j;

    slot = func_80316310();
    /* i doubles as the found flag: retail keeps both in one register and
     * starts the search loop without clearing it. */
    i = 0;
    if (D_80096A44 == -1 || D_80322350.slotFree[D_80096A44] != 0) {
        D_80096A44 = slot;
    } else {
        slot = D_80096A44;
        number = D_80322350.slots[slot].number;
        i = 1;
    }
    if (i == 0) {
        number = 0;
        truck = &D_8010232C[0]; /* retail loads it through a hoisted address each pass */
        for (; i < 8; i++) {
            if (D_80322350.slotFree[i] == 0 && D_80322350.slots[i].truck == *truck
                && D_80322350.slots[i].number == number) {
                number++;
                i = -1;
            }
        }
    }
    D_80322350.slotFree[slot] = 0;
    D_80322350.slots[slot].number = number;
    offset = D_8031EC50[D_8010232C[0]];
    D_80322C98 = D_8031EC1C[D_8010232C[0]];
    D_80322C98[offset] = number % 100 / 10 + '0';
    D_80322C98[offset + 1] = number % 10 + '0';
    D_80322350.slots[slot].tuning[0] = gPlayerTuning[0].value[0];
    D_80322350.slots[slot].tuning[1] = gPlayerTuning[0].value[1];
    D_80322350.slots[slot].tuning[2] = gPlayerTuning[0].value[2];
    D_80322350.slots[slot].tuning[3] = gPlayerTuning[0].value[3];
    D_80322350.slots[slot].tuning[4] = gPlayerTuning[0].value[4];
    D_80322350.slots[slot].tuning[5] = gPlayerTuning[0].value[5];
    D_80322350.slots[slot].truck = D_8010232C[0];
    D_80322350.slots[slot].manualShift = gManualShift[0];
    D_80322350.slots[slot].circuit = gQualifyStage;
    D_80322350.slots[slot].race = D_80090478;
    D_80322350.slots[slot].difficulty = gAiDifficulty;
    D_80322350.slots[slot].carriedDifficulty = gCarriedDifficulty;
    D_80322350.slots[slot].cash = gPlayerCash[0];
    src = D_80102120;
    for (j = 0; j < 36; j++) {
        D_80322350.slots[slot].times[j] = src[j];
    }
    D_80322350.checksum = PakSaveChecksum(&D_80322350);
    error = PakWriteSave(0, &D_80322350);
    if (error != 0) {
        D_80322350.slotFree[slot] = 1;
        D_80322350.checksum = PakSaveChecksum(&D_80322350);
    }
    return func_80316254(error);
}

/* Reads the save block from the pak in port 1. */
s32 func_803166DC(void)
{
    s32 error;

    if (func_80316254(PakInitPort(0)) != 0) {
        return -1;
    }
    error = PakLoadSave(0, &D_80322350);
    if (error == 0) {
        return 0;
    }
    return func_80316254(error);
}

/* Note name as text: game name glyph codes mapped through the pak
 * character set ('*' for codes outside it), then '.' and the extension. */
void func_8031672C(OSPfsState *state, char *out)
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
void func_80316808(OSPfsState *notes, s32 *status, s32 freePages)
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
        if (count - 1 == D_80322B84) {
            break;
        }
    }
    D_80322CD4 = i;
    func_8031672C(&notes[i], name);
    gTextPalette = 0x20;
    TextDrawInt(40, 62, i + 1);
    gTextPalette = 0x40;
    TextDraw(70, 62, name);
    TextDrawInt(412, 62, notes[i].file_size >> 8);
}

/* The note list: every used note with its pages, the highlighted one in
 * colour 0x40, then the pages used and free. */
void func_80316928(OSPfsState *notes, s32 *status, s32 freePages)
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
        if (shown == D_80322B84) {
            gTextPalette = 0x40;
        } else {
            gTextPalette = 0;
        }
        if (status[i] == 0) {
            func_8031672C(&notes[i], name);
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
    D_80322CCC = shown;
}

/* Note list page: up/down move the highlight; past either end it moves to
 * the menu items. */
s32 func_80316B3C(void)
{
    s32 count;
    s32 i;

    count = 0;
    for (i = 0; i < 16; i++) {
        count += D_8031EBD8[i] == 0;
    }
    if (count == 0) {
        gTextPalette = 0x60;
        func_8031BF08(256, 50, "THERE ARE NO");
        func_8031BF08(256, 85, "NOTES SAVED ON THIS");
        func_8031BF08(256, 120, "CONTROLLER PAK");
        D_80322CCC = -1;
        return 0;
    }
    func_80316928(D_80320288, D_8031EBD8, D_8031EC18);
    if ((D_80322C48->items + D_80322C18)->x == -1) {
        if (gPadInputPressed[0] & 0x02000000) {
            SoundPlay(0x42F);
            if (D_80322B84 < D_80322CCC - 1) {
                D_80322B84++;
            } else {
                D_80322B84 = 99;
                D_80322C18 = 1;
            }
        } else if (gPadInputPressed[0] & 0x04000000) {
            SoundPlay(0x42F);
            if (D_80322B84 > 0) {
                D_80322B84--;
                if (D_80322CCC - 1 < D_80322B84) {
                    D_80322B84 = D_80322CCC - 1;
                }
            } else {
                D_80322B84 = 99;
                D_80322C18 = 1;
            }
        }
    }
    return 0;
}

s32 func_80316CFC(void)
{
    func_80316808(D_80320288, D_8031EBD8, D_8031EC18);
    return 0;
}

s32 func_80316D34(void)
{
    if (func_803166DC() == 0) {
        PakReadDirectory(gPakFs, D_80320288, D_8031EBD8, &D_8031EC18);
        func_80319F20(&D_8031F840, 1);
        D_80322B84 = 99;
    }
    return -1;
}

/* Legal screen; when its timer runs out, checks the pak in port 1. */
s32 func_80316DA0(void)
{
    s32 error;

    if (--D_8031EBD0 <= 0) {
        if (PadIsConnected(0) == 0) {
            func_80319F6C(&D_80320040, 0);
            return -1;
        }
        error = PakInitPort(0);
        if (error == 1) {
            func_80319F6C(&D_80320008, 0);
            return -1;
        }
        if (D_8031EBD4 != 0) {
            func_80319F6C(&D_8031F820, 0);
            return -1;
        }
        if (error != 0) {
            return func_803160DC(error);
        }
        if (PakIsFull(0) != 0) {
            func_80319F6C(&D_8031FD10, 1);
            return -1;
        }
        func_8031A0C4();
        return 0;
    }
    TextSetFont(1);
    gTextPalette = 0;
    if (osTvType != 0) {
        func_8031BF08(256, 48, "| 1997 MIDWAY HOME");
        func_8031BF08(256, 66, "ENTERTAINMENT INC. ALL RIGHTS");
        func_8031BF08(256, 84, "RESERVED. OFF ROAD CHALLENGE}");
        func_8031BF08(256, 102, "IS A TRADEMARK OF MIDWAY");
        func_8031BF08(256, 120, "HOME ENTERTAINMENT INC.");
        func_8031BF08(256, 138, "MIDWAY{ IS A TRADEMARK OF");
        func_8031BF08(256, 156, "MIDWAY GAMES INC. LIKENESS OF");
        func_8031BF08(256, 174, "IVAN STEWART USED UNDER");
        func_8031BF08(256, 192, "LICENSE. TOYOTA IS A TRADEMARK");
        func_8031BF08(256, 210, "OF TOYOTA MOTOR CORPORATION.");
        func_8031BF08(256, 228, "ALL OTHER TRADEMARKS ARE");
        func_8031BF08(256, 246, "THE PROPERTY OF THEIR");
        func_8031BF08(256, 264, "RESPECTIVE COMPANIES. DISTRIBUTED");
        func_8031BF08(256, 282, "BY MIDWAY HOME ENTERTAINMENT");
        func_8031BF08(256, 300, "INC. UNDER LICENSE.");
        func_8031BF08(256, 318, "LICENSED BY NINTENDO.");
    } else {
        func_8031BF08(256, 30, "| 1997 MIDWAY HOME ENTERTAINMENT INC.");
        func_8031BF08(256, 48, "ALL RIGHTS RESERVED. OFF ROAD CHALLENGE}");
        func_8031BF08(256, 66, "IS A TRADEMARK OF MIDWAY HOME");
        func_8031BF08(256, 84, "ENTERTAINMENT INC. MIDWAY{ IS A TRADEMARK");
        func_8031BF08(256, 102, "OF MIDWAY GAMES INC. USED BY PERMISSION");
        func_8031BF08(256, 120, "LIKENESS OF IVAN STEWART USED UNDER");
        func_8031BF08(256, 138, "LICENSE.  TOYOTA IS A TRADEMARK OF");
        func_8031BF08(256, 156, "TOYOTA MOTOR CORPORATION. ALL OTHER");
        func_8031BF08(256, 174, "TRADEMARKS ARE THE PROPERTY OF THEIR");
        func_8031BF08(256, 192, "RESPECTIVE COMPANIES. DISTRIBUTED BY GT");
        func_8031BF08(256, 210, "INTERACTIVE SOFTWARE CORP. UNDER");
        func_8031BF08(256, 228, "LICENSE FROM MIDWAY HOME");
        func_8031BF08(256, 246, "ENTERTAINMENT INC.");
        func_8031BF08(256, 264, "LICENSED BY NINTENDO.");
    }
    return 0;
}

s32 func_803170FC(void)
{
    gTextPalette = 0x60;
    func_8031BF08(256, 50, "CONTROLLER PAK MAY NOT");
    func_8031BF08(256, 85, "BE INSERTED PROPERLY OR");
    func_8031BF08(256, 120, "THE CONTENT MAY HAVE");
    func_8031BF08(256, 155, "BEEN DESTROYED OR");
    func_8031BF08(256, 190, "DAMAGED - NOTE REPAIRING");
    func_8031BF08(256, 225, "MAY CAUSE LOSS OF DATA");
    return 0;
}

s32 func_80317198(void)
{
    gTextPalette = 0x60;
    func_8031BF08(256, 120, "CONTROLLER PAK HAS");
    func_8031BF08(256, 155, "BEEN RECONNECTED");
    func_8031BF08(256, 190, "PROPERLY");
    return 0;
}

s32 func_803171F8(void)
{
    gTextPalette = 0x60;
    func_8031BF08(256, 120, "RECONNECT FAILED");
    return 0;
}

s32 func_80317230(void)
{
    gTextPalette = 0x60;
    func_8031BF08(256, 120, "CONTROLLER PAK");
    func_8031BF08(256, 155, "SUCCESSFULLY REPAIRED");
    return 0;
}

s32 func_8031727C(void)
{
    gTextPalette = 0x60;
    func_8031BF08(256, 155, "REPAIR FAILED");
    func_8031BF08(256, 325, "SAVING");
    return 0;
}

s32 func_803172C8(void)
{
    gTextPalette = 0x60;
    func_8031BF08(256, 85, "MORE THAN ONE");
    func_8031BF08(256, 120, "CONTROL HAS BEEN");
    func_8031BF08(256, 155, "REMAPPED TO THE");
    func_8031BF08(256, 190, "SAME BUTTON");
    return 0;
}

s32 func_8031733C(void)
{
    gTextPalette = 0x60;
    func_8031BF08(256, 45, "THERE IS NOT ENOUGH");
    func_8031BF08(256, 80, "FREE SPACE IN THE");
    func_8031BF08(256, 115, "CONTROLLER PAK IN");
    func_8031BF08(256, 150, "CONTROLLER 1");
    func_8031BF08(256, 185, "YOU WILL NOT BE ABLE");
    func_8031BF08(256, 220, "TO SAVE DATA");
    return 0;
}

/* Circuit introduction for the current qualify stage. */
s32 func_803173D8(void)
{
    gTextPalette = 0x60;
    switch (gQualifyStage) {
    case 0:
        func_8031BF08(256, 50, "WELCOME TO THE");
        func_8031BF08(256, 85, "ROOKIE CIRCUIT!");
        func_8031BF08(256, 120, "TO GET TO THE");
        func_8031BF08(256, 155, "NEXT CIRCUIT YOU");
        func_8031BF08(256, 190, "MUST PLACE AT");
        func_8031BF08(256, 225, "LEAST 4TH IN");
        func_8031BF08(256, 260, "EVERY RACE!");
        break;
    case 1:
        func_8031BF08(256, 50, "GOOD DRIVING!");
        func_8031BF08(256, 85, "YOU HAVE MADE IT TO");
        func_8031BF08(256, 120, "THE NOVICE CIRCUIT");
        func_8031BF08(256, 155, "YOU MUST PLACE AT");
        func_8031BF08(256, 190, "LEAST 3RD IN");
        func_8031BF08(256, 225, "EVERY RACE!");
        break;
    case 2:
        func_8031BF08(256, 50, "GREAT RACING!");
        func_8031BF08(256, 85, "YOU ARE NOW AT");
        func_8031BF08(256, 120, "THE PRO LEVEL!");
        func_8031BF08(256, 155, "YOU MUST PLACE");
        func_8031BF08(256, 190, "2ND OR BETTER");
        func_8031BF08(256, 225, "IN EVERY RACE!");
        break;
    default:
        func_8031BF08(256, 50, "YOU HAVE MADE IT");
        func_8031BF08(256, 85, "TO THE MASTER");
        func_8031BF08(256, 120, "CIRCUIT! TO COMPLETE");
        func_8031BF08(256, 155, "THIS FINAL CIRCUIT");
        func_8031BF08(256, 190, "YOU MUST WIN");
        func_8031BF08(256, 225, "EVERY RACE!");
        break;
    }
    return 0;
}

s32 func_80317610(void)
{
    gTextPalette = 0x60;
    func_8031BF08(256, 85, "NO CONTROLLER PAK");
    func_8031BF08(256, 120, "FOUND - GAME DATA");
    func_8031BF08(256, 155, "CANNOT BE SAVED");
    return 0;
}

s32 func_80317670(void)
{
    gTextPalette = 0x60;
    func_8031BF08(256, 50, "THERE IS NO");
    func_8031BF08(256, 85, "CONTROLLER CONNECTED");
    func_8031BF08(256, 120, "IN CONTROLLER");
    func_8031BF08(256, 155, "SOCKET 1");
    func_8031BF08(256, 200, "SHUT OFF POWER");
    func_8031BF08(256, 235, "INSERT A CONTROLLER");
    func_8031BF08(256, 270, "AND RESTART");
    return 0;
}

s32 func_80317720(void)
{
    gTextPalette = 0x60;
    func_8031BF08(256, 85, "YOUR CONTROLLER");
    func_8031BF08(256, 120, "HAS BEEN RESET");
    func_8031BF08(256, 155, "TO DEFAULT VALUES");
    return 0;
}

s32 func_80317780(void)
{
    gTextPalette = 0x60;
    func_8031BF08(256, 40, "THIS WILL OVERWRITE");
    func_8031BF08(256, 75, "ANY FEATURES AND");
    func_8031BF08(256, 110, "CONTROL CONFIGURATION");
    func_8031BF08(256, 145, "SAVED ON THIS");
    func_8031BF08(256, 180, "CONTROLLER PAK");
    gTextPalette = 0;
    func_8031BF08(256, 225, "SAVE ANYWAY?");
    return 0;
}

s32 func_80317824(void)
{
    gTextPalette = 0x60;
    func_8031BF08(256, 50, "THIS WILL OVERWRITE");
    func_8031BF08(256, 85, "ANY SAVED BEST");
    func_8031BF08(256, 120, "TIMES ON THIS");
    func_8031BF08(256, 155, "CONTROLLER PAK");
    gTextPalette = 0;
    func_8031BF08(256, 225, "SAVE ANYWAY?");
    return 0;
}

s32 func_803178B4(void)
{
    if (--D_8031EBD0 <= 0) {
        if (func_80316344() == 0) {
            func_80319F20(&D_8031F798, 0);
        }
        return -1;
    }
    gTextPalette = 0x60;
    func_8031BF08(256, 155, "SAVING CIRCUIT DATA");
    return 0;
}

s32 func_80317930(void)
{
    if (--D_8031EBD0 <= 0) {
        func_8031B7E8();
        return -1;
    }
    gTextPalette = 0x60;
    func_8031BF08(256, 120, "SAVING GAME");
    func_8031BF08(256, 155, "CONFIGURATION DATA");
    return 0;
}

s32 func_803179A8(void)
{
    if (--D_8031EBD0 <= 0) {
        func_8031B5B0();
        return -1;
    }
    gTextPalette = 0x60;
    func_8031BF08(256, 120, "SAVING");
    func_8031BF08(256, 155, "BEST TIMES DATA");
    return 0;
}

s32 func_80317A20(void)
{
    if (--D_8031EBD0 <= 0) {
        D_80322CC8 = 1;
    } else if (gSteerSensitivity[2] == 1 && gSteerSensitivity[3] == 0) {
        func_80317C94();
    } else if (gSteerSensitivity[3] == 1 && gSteerSensitivity[2] == 0) {
        func_80317C34();
    } else {
        gTextPalette = 0x60;
        func_8031BF08(256, 85, "YOUR GAME");
        func_8031BF08(256, 120, "CONFIGURATION");
        func_8031BF08(256, 155, "AND BEST TIMES");
        func_8031BF08(256, 190, "HAVE BEEN LOADED");
    }
    return 0;
}

s32 func_80317B20(void)
{
    gTextPalette = 0x60;
    if (gPakNoteCreated != 0) {
        func_8031BF08(256, 50, "NOTE CREATED");
        func_8031BF08(256, 85, "8 PAGES USED");
    }
    func_8031BF08(256, 125, "YOUR GAME");
    func_8031BF08(256, 160, "CONFIGURATION HAS");
    func_8031BF08(256, 195, "BEEN SAVED");
    return 0;
}

s32 func_80317BB4(void)
{
    gTextPalette = 0x60;
    if (gPakNoteCreated != 0) {
        func_8031BF08(256, 50, "NOTE CREATED");
        func_8031BF08(256, 85, "8 PAGES USED");
    }
    func_8031BF08(256, 125, "YOUR BEST TIMES");
    func_8031BF08(256, 160, "HAVE BEEN SAVED");
    return 0;
}

s32 func_80317C34(void)
{
    gTextPalette = 0x60;
    func_8031BF08(256, 120, "YOUR GAME");
    func_8031BF08(256, 155, "CONFIGURATION HAS");
    func_8031BF08(256, 190, "BEEN LOADED");
    return 0;
}

s32 func_80317C94(void)
{
    gTextPalette = 0x60;
    func_8031BF08(256, 120, "YOUR BEST TIMES");
    func_8031BF08(256, 155, "HAVE BEEN LOADED");
    return 0;
}

/* Hidden track won: how to pick it (7 Mojave, 8 El Paso, 9 Vegas). */
s32 func_80317CE0(void)
{
    s32 track;
    s32 stage;

    track = D_80090478;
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
    func_8031BF08(256, 25, "CONGRATULATIONS! YOU'VE");
    func_8031BF08(256, 45, "BEATEN A HIDDEN TRACK!");
    gTextPalette = 0;
    func_8031BF08(256, 65, "YOU CAN NOW ACCESS THIS TRACK");
    func_8031BF08(256, 85, "AT ANY TIME IN 1 OR 2 PLAYER MODE");
    func_8031BF08(256, 105, "BY HOLDING DOWN THE \"Z\" BUTTON");
    switch (track - 7) {
    case 0:
        func_8031BF08(256, 125, "AND SELECTING MOJAVE.");
        break;
    case 1:
        func_8031BF08(256, 125, "AND SELECTING EL PASO.");
        break;
    case 2:
        func_8031BF08(256, 125, "AND SELECTING VEGAS.");
        break;
    }
    gTextPalette = 0;
    func_8031BF08(256, 145, "TO ACCESS THIS TRACK IN");
    func_8031BF08(256, 165, "FUTURE GAMES, GO TO THE");
    func_8031BF08(256, 185, "TRACK SELECT SCREEN AND PRESS");
    gTextPalette = 0x20;
    switch (track - 7) {
    case 0:
        func_8031BF08(256, 215, "CONTROL PAD LEFT + L-BUTTON");
        gTextPalette = 0;
        func_8031BF08(256, 245, "THEN, SELECT MOJAVE");
        break;
    case 1:
        func_8031BF08(256, 205, "CONTROL PAD UP + L-BUTTON");
        func_8031BF08(256, 225, "+ R-BUTTON");
        gTextPalette = 0;
        func_8031BF08(256, 245, "THEN, SELECT EL PASO");
        break;
    case 2:
        func_8031BF08(256, 215, "CONTROL PAD DOWN + R-BUTTON");
        gTextPalette = 0;
        func_8031BF08(256, 245, "THEN, SELECT VEGAS");
        break;
    }
    func_8031BF08(256, 265, "WHILE HOLDING THE \"Z\" BUTTON.");
    TextSetFont(0);
    gTextPalette = 0x60;
    return 0;
}

s32 func_80317F74(void)
{
    gTextPalette = 0x60;
    func_8031BF08(256, 50, "THERE IS NO");
    func_8031BF08(256, 85, "GAME CONFIGURATION");
    func_8031BF08(256, 120, "SAVED ON THE");
    func_8031BF08(256, 155, "CONTROLLER PAK");
    func_8031BF08(256, 190, "IN SOCKET 1");
    return 0;
}

s32 func_80317FFC(void)
{
    gTextPalette = 0x60;
    func_8031BF08(256, 50, "THERE ARE NO");
    func_8031BF08(256, 85, "BEST TIMES SAVED");
    func_8031BF08(256, 120, "ON THE CONTROLLER PAK");
    func_8031BF08(256, 155, "IN CONTROLLER 1");
    return 0;
}

s32 func_80318070(void)
{
    gTextPalette = 0;
    func_8031BF08(256, 190, "ARE YOU SURE YOU");
    func_8031BF08(256, 225, "WANT TO QUIT?");
    return 0;
}

s32 func_803180B8(void)
{
    gTextPalette = 0x60;
    func_8031BF08(256, 50, "IF YOU WANT TO USE");
    func_8031BF08(256, 85, "THE RUMBLE PAK");
    func_8031BF08(256, 120, "INSERT ONE NOW INTO");
    func_8031BF08(256, 155, "CONTROLLER 1");
    return 0;
}

s32 func_8031812C(void)
{
    gTextPalette = 0x60;
    func_8031BF08(256, 50, "IF EITHER PLAYER");
    func_8031BF08(256, 85, "WANTS TO USE A RUMBLE");
    func_8031BF08(256, 120, "PAK INSERT ONE INTO");
    func_8031BF08(256, 155, "YOUR CONTROLLER NOW");
    return 0;
}

s32 func_803181A0(void)
{
    gTextPalette = 0x60;
    if (gPakNoteCreated != 0) {
        func_8031BF08(256, 50, "NOTE CREATED");
        func_8031BF08(256, 85, "8 PAGES USED");
    }
    func_8031BF08(256, 125, "CIRCUIT HAS BEEN SAVED AS");
    func_8031BF08(256, 160, D_80322C98);
    return 0;
}

s32 func_80318220(void)
{
    gTextPalette = 0x60;
    func_8031BF08(256, 50, "THERE IS NO CONTROLLER");
    func_8031BF08(256, 85, "PAK INSERTED IN");
    func_8031BF08(256, 120, "CONTROLLER 1");
    func_8031BF08(256, 155, "MAKE SURE A CONTROLLER");
    func_8031BF08(256, 190, "PAK IS INSERTED NOW");
    return 0;
}

s32 func_803182A8(void)
{
    gTextPalette = 0x60;
    func_8031BF08(256, 50, "THE DATA RETRIEVED");
    func_8031BF08(256, 85, "HAS BEEN CORRUPTED");
    return 0;
}

s32 func_803182F4(void)
{
    gTextPalette = 0x60;
    func_8031BF08(256, 50, "CHECK THE CONNECTION");
    func_8031BF08(256, 85, "OF THE CONTROLLER PAK");
    func_8031BF08(256, 120, "IN CONTROLLER 1");
    return 0;
}

s32 func_80318354(void)
{
    gTextPalette = 0x60;
    func_8031BF08(256, 50, "THE CONTROLLER PAK IN");
    func_8031BF08(256, 85, "CONTROLLER 1 HAS CHANGED");
    gTextPalette = 0;
    func_8031BF08(256, 190, "DO YOU WANT TO USE THE");
    func_8031BF08(256, 225, "NEW CONTROLLER PAK?");
    return 0;
}

s32 func_803183D0(void)
{
    gTextPalette = 0x60;
    func_8031BF08(256, 50, "THE CONTROLLER PAK IN");
    func_8031BF08(256, 85, "CONTROLLER 1 IS FULL");
    gTextPalette = 0;
    func_8031BF08(256, 190, "DO YOU WANT TO");
    func_8031BF08(256, 225, "DELETE OTHER NOTES?");
    return 0;
}

s32 func_8031844C(void)
{
    gTextPalette = 0x60;
    func_8031BF08(256, 50, "THERE IS NO FREE SAVE");
    func_8031BF08(256, 85, "GAME SLOT");
    gTextPalette = 0;
    func_8031BF08(256, 190, "DO YOU WANT TO");
    func_8031BF08(256, 225, "DELETE A SLOT?");
    return 0;
}

s32 func_803184C8(void)
{
    s32 slot;

    if (func_803166DC() == 0) {
        slot = func_80316310();
        if (slot == -1 && D_80096A44 == slot) {
            func_80319F20(&D_8031F9A0, 0);
        } else {
            D_8031EBD0 = 90;
            func_80319F20(&D_8031FF90, 0);
        }
    }
    return -1;
}

/* Index of the n-th (0-based) used save slot. */
s32 func_80318540(s32 n)
{
    s32 count = 0;
    s32 i;

    for (i = 0; i < 8; i++) {
        count += D_80322350.slotFree[i] == 0;
        if (count == n + 1) {
            return i;
        }
    }
    /* no return: retail falls out with the loop test (0) in v0 */
}

/* The saved-game list: number and truck, difficulty, circuit/race and
 * transmission per saved game; the row D_80322B84 is highlighted. */
void func_80318584(void)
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
        if (D_80322350.slotFree[i] == 0) {
            if (row == D_80322B84) {
                gTextPalette = 0x40;
            } else {
                gTextPalette = 0;
            }
            D_80322C98 = D_8031EC1C[D_80322350.slots[i].truck];
            digits = D_8031EC50[D_80322350.slots[i].truck];
            D_80322C98[digits] = D_80322350.slots[i].number / 10 + '0';
            D_80322C98[digits + 1] = D_80322350.slots[i].number % 10 + '0';
            race = D_80322350.slots[i].race;
            circuit = D_80322350.slots[i].circuit;
            if (race == 0) {
                circuit--;
                race = 6;
                if (gAiDifficulty >= 2) {
                    race = circuit + 6;
                }
            }
            TextDrawInt(40, y, row + 1);
            TextDraw(70, y, D_80322C98);
            func_8031BF08(286, y, D_8031EC3C[D_80322350.slots[i].difficulty]);
            gTextX = 360;
            TextDrawInt(360, y, circuit + 1);
            TextDrawChar(gTextX, y, '/');
            TextDrawInt(gTextX, y, race);
            if (D_80322350.slots[i].manualShift == 0) {
                TextDraw(428, y, "AUTO");
            } else {
                TextDraw(415, y, "MANUAL");
            }
            row++;
        }
    }
    D_80322CCC = row;
}

/* One row of the saved-game list: the slot picked by D_80322B84. */
void func_8031887C(void)
{
    s32 row;
    s32 i;
    s32 circuit;
    s32 race;
    s32 digits;

    row = D_80322B84;
    i = func_80318540(row);
    race = D_80322350.slots[i].race;
    circuit = D_80322350.slots[i].circuit;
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
    D_80322C98 = D_8031EC1C[D_80322350.slots[i].truck];
    digits = D_8031EC50[D_80322350.slots[i].truck];
    D_80322C98[digits] = D_80322350.slots[i].number / 10 + '0';
    D_80322C98[digits + 1] = D_80322350.slots[i].number % 10 + '0';
    TextDrawInt(40, 62, row + 1);
    TextDraw(70, 62, D_80322C98);
    func_8031BF08(286, 62, D_8031EC3C[D_80322350.slots[i].difficulty]);
    gTextX = 360;
    TextDrawInt(360, 62, circuit + 1);
    TextDrawChar(gTextX, 62, '/');
    TextDrawInt(gTextX, 62, race);
    if (D_80322350.slots[i].manualShift == 0) {
        TextDraw(428, 62, "AUTO");
    } else {
        TextDraw(415, 62, "MANUAL");
    }
}

/* The saved-game list with up/down moving D_80322B84; leaving either end
 * moves the cursor to the menu's next item. */
void func_80318B2C(void)
{
    func_80318584();
    if ((D_80322C48->items + D_80322C18)->x == -1) {
        if (gPadInputPressed[0] & 0x02000000) {
            SoundPlay(0x42F);
            if (D_80322B84 < D_80322CCC - 1) {
                D_80322B84++;
            } else {
                D_80322B84 = 99;
                D_80322C18 = 1;
            }
        } else if (gPadInputPressed[0] & 0x04000000) {
            SoundPlay(0x42F);
            if (D_80322B84 > 0) {
                D_80322B84--;
                if (D_80322B84 > D_80322CCC - 1) {
                    D_80322B84 = D_80322CCC - 1;
                }
            } else {
                D_80322B84 = 99;
                D_80322C18 = 1;
            }
        }
    }
}

s32 func_80318C44(void)
{
    s32 count = 0;
    s32 i;

    for (i = 0; i < 8; i++) {
        count += D_80322350.slotFree[i] == 0;
    }
    if (count == 0) {
        gTextPalette = 0x60;
        func_8031BF08(256, 50, "THERE ARE NO");
        func_8031BF08(256, 85, "OFFROAD CHALLENGE");
        func_8031BF08(256, 120, "SAVED GAMES ON THIS");
        func_8031BF08(256, 155, "CONTROLLER PAK");
        D_80322CCC = -1;
        return 0;
    }
    func_80318B2C();
    return 0;
}

s32 func_80318D08(void)
{
    if (func_803166DC() == 0) {
        func_80319F20(&D_8031FA10, 1);
        D_80322B84 = 99;
    }
    return -1;
}

s32 func_80318D4C(void)
{
    func_8031887C();
    return 0;
}

s32 func_80318D6C(void)
{
    if (func_803166DC() == 0) {
        func_80319F20(&D_8031F0A0, 1);
        D_80322B84 = 99;
    }
    return -1;
}

s32 func_80318DB0(void)
{
    char *text = "XXX IN THE XXX";
    s32 i;

    for (i = 0; i < 3; i++) {
        text[i] = D_8031E6A0[(gPrizeLastPlace[gQualifyStage] - 1) * 3 + i];
        text[i + 11] = D_8031E6A0[gQualifyStage * 3 + i];
    }
    gTextPalette = 0x60;
    func_8031BF08(256, 50, "SORRY - YOU NEED A");
    func_8031BF08(256, 85, "RANKING OF AT LEAST");
    func_8031BF08(256, 120, text);
    func_8031BF08(256, 155, "CIRCUIT TO CONTINUE");
    return 0;
}

s32 func_80318EB0(void)
{
    gTextPalette = 0x60;
    func_8031BF08(256, 50, "THERE IS NO");
    func_8031BF08(256, 85, "CONTROLLER CONNECTED");
    func_8031BF08(256, 120, "IN CONTROLLER");
    func_8031BF08(256, 155, "SOCKET 1");
    return 0;
}

s32 func_80318F24(void)
{
    gTextPalette = 0x60;
    func_8031BF08(256, 50, "THERE IS NO");
    func_8031BF08(256, 85, "CONTROLLER CONNECTED");
    func_8031BF08(256, 120, "IN CONTROLLER");
    func_8031BF08(256, 155, "SOCKET 2");
    return 0;
}

/* The circuit's records: per race the track name, place and time. */
s32 func_80318F98(void)
{
    char *title = "XXX CIRCUIT";
    char *sep = "'.\"";
    s16 t[3];
    s32 spacing[4] = { 27, 24, 20, 18 };
    s32 race, circuit, step, rows;
    s32 i, k, x, y;
    u32 *rec;
    u32 v;

    race = D_80090478;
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
        title[i] = D_8031E6A0[circuit * 3 + i];
    }
    TextSetFont(1);
    gTextPalette = 0x20;
    func_8031BF08(256, 40, title);
    gTextPalette = 0x40;
    TextDraw(40, 60, "TRACK");
    TextDraw(230, 60, "RANK");
    TextDraw(370, 60, "TIME");
    gTextPalette = 0;
    for (i = 0; i < rows; i++) {
        TextDraw(40, 80 + i * step, D_80082758[i]);
        if (i < race) {
            rec = &D_80102120[circuit * 9 + i];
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

s32 func_80319404(void)
{
    if (D_8006D9E4 != 0) {
        func_80319F6C(&D_8031FE08, 0);
        return -1;
    }
    if (gQualifyStage == 3
        && ((D_80090478 == 6 && gAiDifficulty < 2) || (D_80090478 == 9 && gAiDifficulty >= 2))) {
        func_80319F6C(&D_8031FDD0, 0);
        return -1;
    }
    func_80318F98();
    return 0;
}

/* Writes the sky choice into a menu label. */
void func_803194B0(char *label, s32 sky)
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
void func_80319650(char *label, s32 pos, s32 on)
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

/* As func_80319650 with the test reversed (1 gives "OFF"). */
void func_80319684(char *label, s32 pos, s32 off)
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
void func_803196BC(char *label, s32 pos, s32 level, s32 len)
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
void func_80319700(char *label, s32 pos, s32 level, s32 len)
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
void func_80319740(char *label, s32 pos, s32 value)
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
void func_803197E8(char *label, s32 pos, u32 button)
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
s32 func_8031988C(void)
{
    char *label;

    func_803196BC(D_8031F2B8.items[0].text, 9, gMusicSetting, 10);
    func_803196BC(D_8031F2B8.items[1].text, 12, gEffectsSetting, 10);
    func_803194B0(D_8031F2B8.items[2].text, gSkyChoice);
    func_80319650(D_8031F2B8.items[3].text, 15, gWinShowTrackSprite);
    func_80319684(D_8031F2B8.items[4].text, 12, gAiPacing);
    label = D_8031F2B8.items[5].text;
    memcpy(label + 12, D_8031EC3C[gAiDifficulty], 10);
    label = D_8031F2B8.items[6].text;
    if (gSpeedInMph == 0) {
        *label = 'K';
    } else {
        *label = 'M';
    }
    return 0;
}

/* Options menu labels (second variant). */
s32 func_80319994(void)
{
    char *label;

    func_803196BC(D_8031F398.items[0].text, 9, gMusicSetting, 10);
    func_803196BC(D_8031F398.items[1].text, 12, gEffectsSetting, 10);
    func_803194B0(D_8031F398.items[2].text, gSkyChoice);
    func_80319650(D_8031F398.items[3].text, 15, gWinShowTrackSprite);
    label = D_8031F398.items[4].text;
    if (gSpeedInMph == 0) {
        *label = 'K';
    } else {
        *label = 'M';
    }
    return 0;
}

/* Controller menu labels for player D_80322CB8. */
s32 func_80319A34(void)
{
    func_80319700(D_8031F4C8.items[0].text, 13, gSteerSensitivity[D_80322CB8], 5);
    func_803197E8(D_8031F4C8.items[1].text, 12, gPadButtonMaps[D_80322CB8].accel);
    func_803197E8(D_8031F4C8.items[2].text, 7, gPadButtonMaps[D_80322CB8].brake);
    func_803197E8(D_8031F4C8.items[3].text, 7, gPadButtonMaps[D_80322CB8].nitro);
    func_803197E8(D_8031F4C8.items[4].text, 9, gPadButtonMaps[D_80322CB8].shiftUp);
    func_803197E8(D_8031F4C8.items[5].text, 11, gPadButtonMaps[D_80322CB8].shiftDown);
    func_803197E8(D_8031F4C8.items[6].text, 7, gPadButtonMaps[D_80322CB8].radio);
    func_803197E8(D_8031F4C8.items[7].text, 8, gPadButtonMaps[D_80322CB8].view);
    return 0;
}

void func_80319BC8(void)
{
    D_8006D9E4 = 0;
    if (D_80090478 == 9) {
        func_80319F6C(&D_8031FDD0, 0);
    } else {
        func_80319F6C(&D_8031F628, 0);
    }
}

void func_80319C14(void)
{
    func_80319EF4(&D_8031FAB0, 0);
}

void func_80319C3C(void)
{
    func_80319EF4(&D_8031F448, 3);
}

/* Back: to the parent menu, or end the front end at the top. */
void func_80319C64(void)
{
    if (D_80322C48->parent == &D_8031EFD0 && D_80322C48->parentItem < 2) {
        func_8031BB18();
    } else if (D_80322C48->parent != 0) {
        D_80322C18 = D_80322C48->parentItem;
        D_80322C48 = D_80322C48->parent;
    } else {
        D_80322CC8 = 1;
    }
}

/* Default button map and steering for a player. */
void func_80319CF4(s32 player)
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

void func_80319D90(void)
{
    func_80319CF4(0);
    func_80319F20(&D_80320060, 0);
}

void func_80319DC0(void)
{
    func_80319CF4(1);
    func_80319F20(&D_80320060, 0);
}

void func_80319DF0(void)
{
    D_80322CB8 = 0;
    func_80319EF4(&D_8031F4C8, 8);
}

void func_80319E20(void)
{
    D_80322CB8 = 1;
    func_80319EF4(&D_8031F4C8, 8);
}

void func_80319E54(void)
{
    func_80319EF4(&D_8031F5C0, 2);
}

void func_80319E7C(void)
{
    func_80319EF4(&D_8031EFD0, 0);
}

void func_80319EA4(void)
{
    func_80319EF4(&D_8031F2B8, 7);
}

void func_80319ECC(void)
{
    func_80319EF4(&D_8031F398, 5);
}

/* Enter a submenu: remember the current menu and cursor as its parent. */
void func_80319EF4(FeMenu *menu, s32 cursor)
{
    FeMenu *parent = D_80322C48;
    s32 parentItem = D_80322C18;

    D_80322C48 = menu;
    D_80322C18 = cursor;
    menu->parent = parent;
    menu->parentItem = parentItem;
}

/* Replace the current menu, keeping its parent. */
void func_80319F20(FeMenu *menu, s32 cursor)
{
    menu->parent = D_80322C48->parent;
    menu->parentItem = D_80322C48->parentItem;
    D_80322C48 = menu;
    D_80322C18 = cursor;
}

void func_80319F4C(FeMenu *menu, s32 cursor, FeMenu *parent, s32 parentItem)
{
    D_80322C48 = menu;
    menu->parent = parent;
    menu->parentItem = parentItem;
    D_80322C18 = cursor;
}

void func_80319F6C(FeMenu *menu, s32 cursor)
{
    D_80322C48 = menu;
    D_80322C18 = cursor;
}

void func_80319F84(void)
{
    D_80322CC8 = 1;
    D_80322B8C = 1;
}

void func_80319FA0(void)
{
    s32 i;

    PakInitPort(0);
    gPlayerTruckPick[0] = D_8010232C[0];
    for (i = 7; i >= 0; i--) {
        gTruckPickMap[i] = i;
    }
    D_80322C70 = 0;
    D_80322CC8 = 1;
}

void func_8031A000(void)
{
    if ((u32)(PakInitPort(0) - 1) < 2) {
        func_80319EF4(&D_8031FBC8, 0);
    } else {
        func_80319F20(&D_8031FC38, 0);
    }
}

void func_8031A058(void)
{
    s32 result = PakCheckRepair(0);

    if (result == 0) {
        func_80319F20(&D_8031FC00, 0);
    } else if (result == 1) {
        func_80319EF4(&D_8031F760, 0);
    } else {
        func_80319F20(&D_8031FB90, 0);
    }
}

/* First boot: load best times and options from the Controller Pak. */
void func_8031A0C4(void)
{
    s32 i;
    s32 k;

    if (gFirstBoot == 1) {
        if (PakInitPort(0) == 0 && PakLoadSave(0, &D_80322350) == 0) {
            if (D_80322350.timesValid == 1) {
                for (i = 0, k = 0; i < 60; i++) {
                    gBestTimeTables[i].name[0] = D_80322350.times[k++];
                    gBestTimeTables[i].name[1] = D_80322350.times[k++];
                    gBestTimeTables[i].name[2] = D_80322350.times[k++];
                    gBestTimeTables[i].minutes = D_80322350.times[k++];
                    gBestTimeTables[i].seconds = D_80322350.times[k++];
                    gBestTimeTables[i].hundredths = D_80322350.times[k++];
                    gBestTimeTables[i].truck = D_80322350.times[k++];
                }
                D_8006D9BC = 1;
            }
            if (D_80322350.optionsValid == 1) {
                gEffectsSetting = D_80322350.effects;
                gMusicSetting = D_80322350.music;
                gWinShowTrackSprite = D_80322350.winShowTrack;
                gAiPacing = D_80322350.aiPacing;
                gAiDifficulty = D_80322350.aiDifficulty;
                gSpeedInMph = D_80322350.speedInMph;
                gPadButtonMaps[0].accel = D_80322350.buttons[0][0];
                gPadButtonMaps[0].brake = D_80322350.buttons[0][1];
                gPadButtonMaps[0].shiftUp = D_80322350.buttons[0][2];
                gPadButtonMaps[0].shiftDown = D_80322350.buttons[0][3];
                gPadButtonMaps[0].nitro = D_80322350.buttons[0][4];
                gPadButtonMaps[0].view = D_80322350.buttons[0][5];
                gPadButtonMaps[0].radio = D_80322350.buttons[0][6];
                gPadButtonMaps[0].unk9 = D_80322350.buttons[0][7];
                gPadButtonMaps[1].accel = D_80322350.buttons[1][0];
                gPadButtonMaps[1].brake = D_80322350.buttons[1][1];
                gPadButtonMaps[1].shiftUp = D_80322350.buttons[1][2];
                gPadButtonMaps[1].shiftDown = D_80322350.buttons[1][3];
                gPadButtonMaps[1].nitro = D_80322350.buttons[1][4];
                gPadButtonMaps[1].view = D_80322350.buttons[1][5];
                gPadButtonMaps[1].radio = D_80322350.buttons[1][6];
                gPadButtonMaps[1].unk9 = D_80322350.buttons[1][7];
                gRaceInputActive |= D_80322350.inputFlags << 16;
                D_8006D9C0 = 1;
            }
            if (D_8006D9BC != 0 || D_8006D9C0 != 0) {
                D_8031EBD0 = 90;
                func_80319F6C(&D_8031FFB0, 0);
                return;
            }
        }
        if (PakIsFull(0) != 0) {
            func_80319F6C(&D_8031FD10, 1);
        } else {
            D_80322CC8 = 1;
        }
    } else {
        D_80322C18 = D_80322C48->parentItem;
        D_80322C48 = D_80322C48->parent;
    }
}

void func_8031A420(void)
{
    func_80319EF4(&D_8031F890, 1);
}

void func_8031A448(void)
{
    s32 error = PakInitPort(0);

    if (error != 0) {
        func_80316198(error);
    } else {
        PakDeleteNote(gPakFs, &D_80320288[D_80322CD4]);
        func_80319F6C(&D_8031F820, 1);
        D_80322B84 = 99;
    }
}

void func_8031A4C0(void)
{
    func_80319F20(&D_8031F820, 0);
}

/* Delete the saved game picked by D_80322B84 (its slot becomes free). */
void func_8031A4E8(void)
{
    s32 i = func_80318540(D_80322B84);
    s32 error = PakInitPort(0);

    if (error != 0) {
        func_80316198(error);
        return;
    }
    D_80322350.slotFree[i] = 1;
    D_80322350.checksum = PakSaveChecksum(&D_80322350);
    error = PakWriteSave(0, &D_80322350);
    if (error != 0) {
        D_80322350.slotFree[i] = 0;
        D_80322350.checksum = PakSaveChecksum(&D_80322350);
        func_80316198(error);
        return;
    }
    func_80319F6C(&D_8031F9F0, 1);
    D_80322B84 = 99;
}

void func_8031A5D0(void)
{
    func_80319F20(&D_8031F9F0, 0);
}

void func_8031A5F8(void)
{
    func_80319EF4(&D_8031FA60, 0);
}

void func_8031A620(void)
{
    func_80319F6C(&D_8031F628, 1);
}

/* Load the saved game picked by D_80322B84 and start. */
void func_8031A648(void)
{
    s32 i = func_80318540(D_80322B84);
    s32 k;

    D_80096A44 = i;
    gPlayerTuning[0].value[0] = D_80322350.slots[i].tuning[0];
    gPlayerTuning[0].value[1] = D_80322350.slots[i].tuning[1];
    gPlayerTuning[0].value[2] = D_80322350.slots[i].tuning[2];
    gPlayerTuning[0].value[3] = D_80322350.slots[i].tuning[3];
    gPlayerTuning[0].value[4] = D_80322350.slots[i].tuning[4];
    gPlayerTuning[0].value[5] = D_80322350.slots[i].tuning[5];
    gPlayerTruckPick[0] = D_8010232C[0] = D_80322350.slots[i].truck;
    D_800D531C[0] = D_8010232C[0] & 3;
    gManualShift[0] = D_80322350.slots[i].manualShift;
    gQualifyStage = D_80322350.slots[i].circuit;
    D_80090478 = D_80322350.slots[i].race;
    gAiDifficulty = D_80322350.slots[i].difficulty;
    gCarriedDifficulty = D_80322350.slots[i].carriedDifficulty;
    gPlayerCash[0] = D_80322350.slots[i].cash;
    for (k = 0; k < 36; k++) {
        D_80102120[k] = D_80322350.slots[i].times[k];
    }
    gTrack = D_80090478;
    func_8031BB18();
}

void func_8031A7F0(void)
{
    func_80319EF4(&D_80320190, 1);
}

void func_8031A818(void)
{
    gGameMode = 2;
    func_8030EF04();
    gNewRecordRank = -1;
    func_80319F6C(&D_8031EF68, 0);
}

/* Step a menu value by dir (+1/-1): clamped to 0..max, or wrapping. */
s32 func_8031A860(s32 dir, s32 value, s32 max, s32 wrap)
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
void func_8031A930(s32 dir)
{
    s32 old = gMusicSetting;

    gMusicSetting = func_8031A860(dir, old, 10, 0);
    if (old != gMusicSetting) {
        SoundApplySettings();
        if (gMusicSetting != 0 && SoundGetPlaying(0) == 0) {
            MusicPlayAtMusicVolume(12);
        }
    }
}

/* Effects volume, 0-10. */
void func_8031A9A8(s32 dir)
{
    s32 old = gEffectsSetting;

    gEffectsSetting = func_8031A860(dir, old, 10, 0);
    if (old != gEffectsSetting) {
        SoundApplyEffectsSetting();
    }
}

void func_8031A9F8(s32 dir)
{
    gSkyChoice = func_8031A860(dir, gSkyChoice, 3, 1);
}

void func_8031AA2C(s32 dir)
{
    gWinShowTrackSprite = func_8031A860(dir, gWinShowTrackSprite, 1, 1);
}

void func_8031AA60(s32 dir)
{
    gAiPacing = func_8031A860(dir, gAiPacing, 1, 1);
}

void func_8031AA94(s32 dir)
{
    gAiDifficulty = func_8031A860(dir, gAiDifficulty, 4, 0);
}

void func_8031AAC8(s32 dir)
{
    gSpeedInMph = func_8031A860(dir, gSpeedInMph, 1, 1);
}

void func_8031AAFC(s32 dir)
{
    gSteerSensitivity[D_80322CB8] = func_8031A860(dir, gSteerSensitivity[D_80322CB8], 4, 0);
}

/* Leaving the button setup: two actions on one button show menu
 * D_803201E0, else back to the parent menu. */
void func_8031AB50(void)
{
    u8 used[16] = { 0 };
    u8 *keys;
    s32 i;

    keys = &gPadButtonMaps[D_80322CB8].accel;
    for (i = 0; i < 7; i++) {
        if (used[keys[i]] == 1) {
            func_80319EF4(&D_803201E0, 0);
            return;
        }
        used[keys[i]] = 1;
    }
    D_80322C18 = D_80322C48->parentItem;
    D_80322C48 = D_80322C48->parent;
}

/* Button setup: the selected action's button, 0-8. */
void func_8031AC34(s32 dir)
{
    switch (D_80322C18) {
    case 1:
        gPadButtonMaps[D_80322CB8].accel = func_8031A860(dir, gPadButtonMaps[D_80322CB8].accel, 8, 1);
        break;
    case 2:
        gPadButtonMaps[D_80322CB8].brake = func_8031A860(dir, gPadButtonMaps[D_80322CB8].brake, 8, 1);
        break;
    case 3:
        gPadButtonMaps[D_80322CB8].nitro = func_8031A860(dir, gPadButtonMaps[D_80322CB8].nitro, 8, 1);
        break;
    case 4:
        gPadButtonMaps[D_80322CB8].shiftUp = func_8031A860(dir, gPadButtonMaps[D_80322CB8].shiftUp, 8, 1);
        break;
    case 5:
        gPadButtonMaps[D_80322CB8].shiftDown = func_8031A860(dir, gPadButtonMaps[D_80322CB8].shiftDown, 8, 1);
        break;
    case 6:
        gPadButtonMaps[D_80322CB8].radio = func_8031A860(dir, gPadButtonMaps[D_80322CB8].radio, 8, 1);
        break;
    case 7:
        gPadButtonMaps[D_80322CB8].view = func_8031A860(dir, gPadButtonMaps[D_80322CB8].view, 8, 1);
        break;
    }
}

/* Two-player game: both pads must be connected, and with no Rumble Pak
 * in either it shows menu D_80320218 first. */
void func_8031AEBC(void)
{
    s32 rumble;

    D_80322B7C = 0;
    gQualifyMode = 0;
    gNumPlayers = 2;
    if (PadIsConnected(0) == 0) {
        func_80319EF4(&D_8031FD98, 0);
    } else if (PadIsConnected(1) == 0) {
        func_80319EF4(&D_8031FD60, 0);
    } else {
        PakInitPort(0);
        rumble = gRumblePresent[0];
        PakInitPort(1);
        if (rumble + gRumblePresent[1] == 0) {
            func_80319EF4(&D_80320218, 0);
        } else {
            func_80319FA0();
        }
    }
}

/* Start the race; with no Rumble Pak in port 0 show menu D_80320250. */
void func_8031AF84(void)
{
    PakInitPort(0);
    if (gRumblePresent[0] == 0) {
        func_80319EF4(&D_80320250, 0);
    } else {
        func_80319FA0();
    }
}

/* New one-player season: reset tuning and cash; a full Controller Pak
 * shows menu D_8031FCA8. */
void func_8031AFD4(void)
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
    D_80090478 = 0;
    D_80096A44 = -1;
    error = PakInitPort(0);
    if (error != 1) {
        if (error != 0) {
            func_80316198(error);
            return;
        }
        if (PakIsFull(0) != 0) {
            func_80319EF4(&D_8031FCA8, 2);
            return;
        }
    }
    func_8031BB18();
}

void func_8031B0C0(void)
{
    func_80319EF4(&D_8031F9F0, 0);
}

void func_8031B0E8(void)
{
    func_80319EF4(&D_8031F6E0, 3);
}

void func_8031B110(void)
{
    func_80319EF4(&D_8031F220, 4);
}

void func_8031B138(void)
{
    func_80319EF4(&D_8031F0F0, 2);
}

void func_8031B160(void)
{
    func_80319EF4(&D_8031F158, 6);
}

/* Load the options from the Controller Pak. */
void func_8031B188(void)
{
    s32 error;

    error = PakInitPort(0);
    if (error == 0) {
        error = PakLoadSave(0, &D_80322350);
        if (error == 0) {
            if (D_80322350.optionsValid == 0) {
                func_80319EF4(&D_8031FE90, 0);
                return;
            }
            gEffectsSetting = D_80322350.effects;
            gMusicSetting = D_80322350.music;
            gWinShowTrackSprite = D_80322350.winShowTrack;
            gAiPacing = D_80322350.aiPacing;
            gAiDifficulty = D_80322350.aiDifficulty;
            gSpeedInMph = D_80322350.speedInMph;
            gPadButtonMaps[0].accel = D_80322350.buttons[0][0];
            gPadButtonMaps[0].brake = D_80322350.buttons[0][1];
            gPadButtonMaps[0].shiftUp = D_80322350.buttons[0][2];
            gPadButtonMaps[0].shiftDown = D_80322350.buttons[0][3];
            gPadButtonMaps[0].nitro = D_80322350.buttons[0][4];
            gPadButtonMaps[0].view = D_80322350.buttons[0][5];
            gPadButtonMaps[0].radio = D_80322350.buttons[0][6];
            gSteerSensitivity[0] = D_80322350.buttons[0][7];
            gPadButtonMaps[1].accel = D_80322350.buttons[1][0];
            gPadButtonMaps[1].brake = D_80322350.buttons[1][1];
            gPadButtonMaps[1].shiftUp = D_80322350.buttons[1][2];
            gPadButtonMaps[1].shiftDown = D_80322350.buttons[1][3];
            gPadButtonMaps[1].nitro = D_80322350.buttons[1][4];
            gPadButtonMaps[1].view = D_80322350.buttons[1][5];
            gPadButtonMaps[1].radio = D_80322350.buttons[1][6];
            gSteerSensitivity[1] = D_80322350.buttons[1][7];
            gRaceInputActive |= D_80322350.inputFlags << 16;
            D_8006D9C0 = 1;
            func_80319EF4(&D_8031FE58, 0);
            return;
        }
    }
    func_80316198(error);
}

/* Load the best times from the Controller Pak. */
void func_8031B3BC(void)
{
    s32 error;
    s32 i;
    s32 k;
    FeMenu *menu;

    error = PakInitPort(0);
    if (error == 0) {
        error = PakLoadSave(0, &D_80322350);
        if (error == 0) {
            if (D_80322350.timesValid == 0) {
                menu = &D_80320158;
            } else {
                for (i = 0, k = 0; i < 90; i++) {
                    gBestTimeTables[i].name[0] = D_80322350.times[k++];
                    gBestTimeTables[i].name[1] = D_80322350.times[k++];
                    gBestTimeTables[i].name[2] = D_80322350.times[k++];
                    gBestTimeTables[i].minutes = D_80322350.times[k++];
                    gBestTimeTables[i].seconds = D_80322350.times[k++];
                    gBestTimeTables[i].hundredths = D_80322350.times[k++];
                    gBestTimeTables[i].truck = D_80322350.times[k++];
                }
                D_8006D9BC = 1;
                menu = &D_80320120;
            }
            func_80319EF4(menu, 0);
            return;
        }
    }
    func_80316198(error);
}

void func_8031B4F0(void)
{
    D_8031EBD0 = 60;
    func_80319EF4(&D_8031FF70, 0);
}

/* Save the best times: ask first (menu D_80320098) when the pak holds
 * times and none were loaded. */
void func_8031B524(void)
{
    s32 error;

    error = PakInitPort(0);
    if (error != 0) {
        func_80316198(error);
        return;
    }
    PakLoadSave(0, &D_80322350);
    if (D_8006D9BC == 0 && D_80322350.timesValid == 1) {
        func_80319EF4(&D_80320098, 1);
        return;
    }
    func_8031B4F0();
}

/* Write the best times to the Controller Pak. */
void func_8031B5B0(void)
{
    s32 error;
    s32 i;
    s32 k;

    error = PakInitPort(0);
    if (error == 0) {
        error = PakLoadSave(0, &D_80322350);
        if (error == 0) {
            D_80322350.timesValid = 1;
            for (i = 0, k = 0; i < 90; i++) {
                D_80322350.times[k++] = gBestTimeTables[i].name[0];
                D_80322350.times[k++] = gBestTimeTables[i].name[1];
                D_80322350.times[k++] = gBestTimeTables[i].name[2];
                D_80322350.times[k++] = gBestTimeTables[i].minutes;
                D_80322350.times[k++] = gBestTimeTables[i].seconds;
                D_80322350.times[k++] = gBestTimeTables[i].hundredths;
                D_80322350.times[k++] = gBestTimeTables[i].truck;
            }
            D_80322350.checksum = PakSaveChecksum(&D_80322350);
            error = PakWriteSave(0, &D_80322350);
            if (error == 0) {
                func_80319F20(&D_803200E8, 0);
                D_8006D9BC = 1;
                return;
            }
            D_80322350.timesValid = 0;
            D_80322350.checksum = PakSaveChecksum(&D_80322350);
        }
    }
    func_80316254(error);
}

void func_8031B71C(void)
{
    D_8031EBD0 = 60;
    func_80319F20(&D_8031FEC8, 0);
}

/* Save the options: ask first (menu D_8031FEE8) when the pak holds
 * options and none were loaded. */
void func_8031B750(void)
{
    s32 error;
    FeMenu *menu;
    s32 item;

    error = PakInitPort(0);
    if (error != 0) {
        func_80316198(error);
        return;
    }
    PakLoadSave(0, &D_80322350);
    if (D_8006D9C0 == 0 && D_80322350.optionsValid == 1) {
        menu = &D_8031FEE8;
        item = 1;
    } else {
        D_8031EBD0 = 60;
        menu = &D_8031FEC8;
        item = 0;
    }
    func_80319EF4(menu, item);
}

/* Write the options to the Controller Pak. */
void func_8031B7E8(void)
{
    s32 error;

    error = PakInitPort(0);
    if (error == 0) {
        error = PakLoadSave(0, &D_80322350);
        if (error == 0) {
            D_80322350.optionsValid = 1;
            D_80322350.unk2A0 = 0;
            D_80322350.effects = gEffectsSetting;
            D_80322350.music = gMusicSetting;
            D_80322350.winShowTrack = gWinShowTrackSprite;
            D_80322350.aiPacing = gAiPacing;
            D_80322350.aiDifficulty = gAiDifficulty;
            D_80322350.speedInMph = gSpeedInMph;
            D_80322350.buttons[0][0] = gPadButtonMaps[0].accel;
            D_80322350.buttons[0][1] = gPadButtonMaps[0].brake;
            D_80322350.buttons[0][2] = gPadButtonMaps[0].shiftUp;
            D_80322350.buttons[0][3] = gPadButtonMaps[0].shiftDown;
            D_80322350.buttons[0][4] = gPadButtonMaps[0].nitro;
            D_80322350.buttons[0][5] = gPadButtonMaps[0].view;
            D_80322350.buttons[0][6] = gPadButtonMaps[0].radio;
            D_80322350.buttons[0][7] = gSteerSensitivity[0];
            D_80322350.buttons[1][0] = gPadButtonMaps[1].accel;
            D_80322350.buttons[1][1] = gPadButtonMaps[1].brake;
            D_80322350.buttons[1][2] = gPadButtonMaps[1].shiftUp;
            D_80322350.buttons[1][3] = gPadButtonMaps[1].shiftDown;
            D_80322350.buttons[1][4] = gPadButtonMaps[1].nitro;
            D_80322350.buttons[1][5] = gPadButtonMaps[1].view;
            D_80322350.buttons[1][6] = gPadButtonMaps[1].radio;
            D_80322350.buttons[1][7] = gSteerSensitivity[1];
            D_80322350.inputFlags = gRaceInputActive >> 16;
            D_80322350.checksum = PakSaveChecksum(&D_80322350);
            error = PakWriteSave(0, &D_80322350);
            if (error == 0) {
                func_80319F20(&D_8031FF38, 0);
                D_8006D9C0 = 1;
                return;
            }
            D_80322350.optionsValid = 0;
            D_80322350.checksum = PakSaveChecksum(&D_80322350);
        }
    }
    func_80316254(error);
}

/* Best-times screen for the selected track (held 0x40000000 on pad 0
 * picks the reversed set when unlocked) via game mode 7. */
void func_8031BA38(void)
{
    s32 bits[3] = { 0x10000, 0x20000, 0x40000 };

    SoundStopAll();
    SoundClearSlots();
    gRecordTrack = D_80322C18;
    if ((gPadInput[0] & 0x40000000) && D_80322C18 < 3 && (gRaceInputActive & bits[D_80322C18])) {
        gRecordTrack = D_80322C18 + 6;
    }
    gNewRecordRank = -1;
    gGameMode = 7;
    D_8006D9C4 = 1;
    D_80322BF8 = 1;
    D_80322CC8 = 1;
}

void func_8031BB18(void)
{
    if (D_80090478 == 0 && gQualifyMode == 1) {
        func_80319EF4(&D_8031FFD0, 0);
        return;
    }
    func_8031AF84();
}

void func_8031BB70(void)
{
    D_80322B7C = 1;
    func_8031BB18();
}

/* Continue a season from the saved tuning and cash. */
void func_8031BB9C(void)
{
    D_80322B7C = 1;
    gPlayerTruckPick[0] = D_8010232C[0];
    if (D_800907C8[0] < 2) {
        D_800907C8[0] = 2;
    }
    gPlayerTuning[0].value[0] = D_800907C8[0];
    gPlayerTuning[0].value[1] = D_800907C8[1];
    gPlayerTuning[0].value[2] = D_800907C8[2];
    gPlayerTuning[0].value[3] = D_800907C8[3];
    gPlayerTuning[0].value[4] = D_800907C8[4];
    gPlayerTuning[0].value[5] = D_800907C8[5];
    gPlayerCash[0] = D_800907C8[6];
    func_8031AF84();
}

void func_8031BC60(void)
{
    D_80322B7C = 1;
    gQualifyMode = 1;
    gNumPlayers = 1;
    func_80319EF4(&D_8031F080, 0);
}

/* After a season race: the last race of stage 3 records the result in
 * D_80102120 and picks menu D_8031F628 (next) or D_8031F690. */
void func_8031BCA4(void)
{
    FeMenu *menu;

    D_80322BF8 = 1;
    if (gQualifyMode == 0) {
        func_8031AF84();
        return;
    }
    if (gQualifyStage == 3 && ((D_80090478 == 5 && gAiDifficulty < 2) || (D_80090478 == 8 && gAiDifficulty >= 2))) {
        D_80322BF8 = 0;
        if (D_80090478 == 8 && !(gRaceInputActive & 0x40000)) {
            D_8006D9E4 = 1;
            gRaceInputActive |= 0x40000;
        }
        D_80102120[gQualifyStage * 9 + D_80090478] = gRacers[gPlayerRacers[0]].place << 24;
        D_80102120[gQualifyStage * 9 + D_80090478] |= gFinishTime.minutes << 16;
        D_80102120[gQualifyStage * 9 + D_80090478] |= gFinishTime.seconds << 8;
        D_80102120[gQualifyStage * 9 + D_80090478] |= gFinishTime.hundredths;
        if ((D_80102120[gQualifyStage * 9 + D_80090478] >> 24) >= gPrizeLastPlace[gQualifyStage]) {
            menu = &D_8031F690;
        } else {
            D_80090478++;
            menu = &D_8031F628;
        }
        func_80319F6C(menu, 0);
        return;
    }
    func_80319FA0();
}

void func_8031BE74(void)
{
    s32 error;

    D_80322B7C = 0;
    gQualifyMode = 0;
    gNumPlayers = 1;
    error = PakInitPort(0);
    if (error != 1) {
        if (error != 0) {
            func_80316198(error);
            return;
        }
        if (PakIsFull(0) != 0) {
            func_80319EF4(&D_8031FCA8, 2);
            return;
        }
    }
    func_8031AF84();
}

/* Draw text centred on x (at most 40 characters). The width sum of the
 * first pass reuses the glyph width variable, as retail's s1 does. */
void func_8031BF08(s32 x, s32 y, char *str)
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
        D_80322320[len] = gTextCharMap[c];
        width += 1 + gTextGlyphs[D_80322320[len]].width;
        len++;
        str++;
    }
    if (len + gTextQuadCount < 0x145) {
        quad = &D_803222E0;
        height = gTextGlyphHeight;
        gTextX -= (s32)(width * gTextScale * 1.6f + 0.5f) / 2;
        for (i = 0; i != len; i++) {
            packed = gTextGlyphs[D_80322320[i]].cell;
            width = gTextGlyphs[D_80322320[i]].width;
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
void func_8031C298(void)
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
void func_8031C318(void)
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
s32 func_8031C40C(void *func)
{
    s32 i;

    for (i = 0; D_803204A8[i] != (void *)-1; i++) {
        if (D_803204A8[i] == func) {
            return 1;
        }
    }
    return 0;
}

/* The menu task: draws the current menu D_80322C48 with cursor arrows and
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
    D_80322B58 = AssetDescUnpack(&D_801FD7C0, &D_80322C80);
    gRacerTrucks[0] = 1;
    TruckLoadAsset(1);
    idle = 0;
    PakSaveClear((u32 *)&D_80322350);
    TaskKillClass(0xC000, 0xC000);
    timeout = 400;
    ObjPoolInit();
    TaskWait(0, 2);
    SoundStopAll();
    D_80322C70 = 10;
    D_80322B7C = 0;
    D_80322CC8 = 0;
    gSpriteQuad = gFullScreenSprite;
    TextSetFont(0);
    D_80322C18 = 0;
    gScreenBlanked = 0;
    D_80322C48 = (FeMenu *)TASK_CTX(FrontEndMenuCtx)->menu;
    func_8031C298();
    if (!(gQualifyMode == 1 && gQualifyStage == 3
          && ((D_80090478 == 5 && gAiDifficulty < 2) || (D_80090478 == 8 && gAiDifficulty >= 2)))) {
        MusicPlayAtMusicVolume(12);
    }
    left = TaskCreateRaw(func_8031C318, 0xC000);
    left->spin = 0xFC000000;
    right = TaskCreateRaw(func_8031C318, 0xC000);
    right->spin = 0x04000000;
    D_8031EBD0 = 2000;
    if (D_80322C48 == &D_8031FB20) {
        D_8031EBD0 = 150;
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
        menu = (s32 *)D_80322C48;
        count = ((FeMenu *)menu)->count;
        if (((FeMenu *)menu)->update != 0 && ((FeMenu *)menu)->update() != 0) {
            goto again;
        }
        TextSetFont(0);
        gTextPalette = 0;
        func_8031BF08(menu[0], menu[1], (char *)menu[2]);
        if (count == 0) {
            left->x = -1000;
            left->y = -1000;
            right->x = -1000;
            right->y = -1000;
        } else {
            menu += 8;
            left->x = -((FeMenuItem *)menu)[D_80322C18].cursorX;
            left->y = ((FeMenuItem *)menu)[D_80322C18].cursorY;
            right->x = ((FeMenuItem *)menu)[D_80322C18].cursorX;
            right->y = ((FeMenuItem *)menu)[D_80322C18].cursorY;
            for (i = 0; i < count; i++) {
                if (i == D_80322C18) {
                    gTextPalette = 0x60;
                } else {
                    gTextPalette = 0;
                }
                func_8031BF08(((FeMenuItem *)menu)->x, ((FeMenuItem *)menu)->y, ((FeMenuItem *)menu)->text);
                menu += 6;
            }
        }
        TaskWait(0, 1);
        if (D_80322C48 == &D_8031EF68) {
            func_80315EB8();
        } else {
            func_80315F10();
        }
        if (count != 0) {
            TextSetFont(1);
            gTextPalette = 0x20;
            if (D_80322C48->parent != 0) {
                if (func_8031C40C((D_80322C48->items + D_80322C18)->func)) {
                    func_8031BF08(256, 360, "LEFT/RIGHT-SELECT   B-LAST MENU");
                } else {
                    func_8031BF08(256, 360, "A-SELECT   B-LAST MENU");
                }
            } else if (func_8031C40C((D_80322C48->items + D_80322C18)->func)) {
                func_8031BF08(256, 360, "JOYSTICK");
            } else {
                func_8031BF08(256, 360, "A-SELECT");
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
            sel = D_80322C18;
            if ((D_80322C48->items + sel)->x != -1) {
                if (*pressed & 0x02000000) {
                    D_80322C18 = sel + 1;
                    SoundPlay(0x42F);
                    if (D_80322C18 >= count) {
                        D_80322C18 = 0;
                        D_80322B84 = 0;
                        *pressed = 0;
                    }
                } else if ((*pressed & 0x04000000) && ((D_80322C48->items + sel - 1)->x != -1 || D_80322CCC != -1)) {
                    D_80322C18 = sel - 1;
                    SoundPlay(0x432);
                    if (D_80322C18 < 0) {
                        D_80322C18 = count - 1;
                    }
                }
            }
            if (gPadInputPressed[pad] & 0x10000) {
                if (D_80322C48 == &D_8031F4C8) {
                    SoundPlay(0x43B);
                    func_8031AB50();
                } else if (D_80322C48->parent != 0) {
                    SoundPlay(0x43B);
                    D_80322C18 = D_80322C48->parentItem;
                    D_80322C48 = D_80322C48->parent;
                }
            }
            if (func_8031C40C((D_80322C48->items + D_80322C18)->func)) {
                pressed = &gPadInputPressed[pad];
                if (*pressed & 0x800000) {
                    (D_80322C48->items + D_80322C18)->func(-1);
                }
                if (*pressed & 0x01000000) {
                    (D_80322C48->items + D_80322C18)->func(1);
                }
            } else if (gPadInputPressed[pad] & 0x20) {
                if ((D_80322C48->items + D_80322C18)->func == (void *)-2) {
                    if (D_80322C48->parent != 0) {
                        SoundPlay(0x43B);
                        D_80322C18 = D_80322C48->parentItem;
                        D_80322C48 = D_80322C48->parent;
                    } else {
                        D_80322CC8 = 1;
                    }
                } else {
                    players = (D_80322C48->players & (0xF << (D_80322C18 * 4))) >> (D_80322C18 * 4);
                    if (players == 0 || players - 1 == pad) {
                        gFirstBootMenu = players;
                        SoundPlay(0x43B);
                        (D_80322C48->items + D_80322C18)->func();
                    } else {
                        SoundPlay(0x44D);
                    }
                }
            }
        }
        timeout--;
        if (timeout <= 0 && TASK_CTX(FrontEndMenuCtx)->flag == 1 && D_80322C48 != &D_8031F4C8
            && D_80322C48 != &D_803201E0) {
            gFirstBoot = 1;
            D_80322CC8 = 1;
        }
    } while (D_80322CC8 == 0);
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
            D_80322C70 = -1;
            TaskCreate(GameModeStartTask, 0xC000);
            TaskExit();
        }
        D_80322CC4 = AssetDescUnpack(&D_802E18C0, &D_80322CB0);
        D_8012C34C = AssetDescUnpack(&D_80227E80, &D_8009048C);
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
        gPlayerTruckPick[0] = D_8010232C[0];
        pick = &gTruckPickMap[7];
        for (i = 7; i >= 0; i--) {
            *pick-- = i;
        }
        i = 8; /* retail keeps the 8 in the loop counter's register */
        gNumRacers = i;
        RaceSetupEntrants();
        RaceChooseAiTrucks();
        RacerSpawnTruckObjs(gRacerTrucks, gNumRacers);
        TaskCreateRaw(func_80313E80, 0xC000);
        TaskExit();
    }
    D_800907C8[0] = gPlayerTuning[0].value[0];
    D_800907C8[1] = gPlayerTuning[0].value[1];
    D_800907C8[2] = gPlayerTuning[0].value[2];
    D_800907C8[3] = gPlayerTuning[0].value[3];
    D_800907C8[4] = gPlayerTuning[0].value[4];
    D_800907C8[5] = gPlayerTuning[0].value[5];
    D_800907C8[6] = gPlayerCash[0];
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
