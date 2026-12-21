/* Front-end overlay: best-times name entry and best-times table
 * (0x803140A0-0x80315880). One retail object: pad words follow it. */
/* Draft (not built): 10 of 11 functions match; FeCycleStep differs only
 * in its frame size (2 words). Move to src/frontend/ with this line as a
 * module line and add the rows when all match:
 * module: 0x803140A0 0x80315880 */
/* kmc-flags: -g */
/* kmc-rodata: 0x80320D7C */
#include "offroad_types.h"
#include "offroad_race.h"
#include "offroad_draw.h"
#include "offroad_names.h"
#include "offroad_sound.h"

/* A best-times row as the overlay reads it: three letter codes (0-36,
 * 39 blank) and a pad byte, the time, the truck. */
typedef struct FeRecord {
    /* 0x00 */ s8 initials[4];
    /* 0x04 */ u32 minutes;
    /* 0x08 */ u32 seconds;
    /* 0x0C */ u32 hundredths;
    /* 0x10 */ s32 truck;
} FeRecord; /* 0x14 bytes */

/* A sprite rectangle for FeBlitRect. */
typedef struct FeRect {
    s32 x, y, u, v, w, h;
} FeRect;

/* Sprite source in the front-end sheets: u, image row, palette. */
typedef struct FeSprite {
    s32 u;
    s32 image;
    s32 palette;
} FeSprite;

typedef struct FeMenuTask {
    u8 pad[0x14];
    /* 0x14 */ void *menu;
    /* 0x18 */ s32 flag;
} FeMenuTask;

extern void TextSetFont(s32);
extern void TaskExit(void);
extern void MusicPlayAtMusicVolume(s32);
extern void FrontEndMenuTask(void);
extern void GameModeStartTask(void);

extern s16 gContinuePlayer;
extern s32 gNewRecordRank, gRecordTrack, gCreditStartUnused, gFirstBootMenu;
extern FeRecord gBestTimeTables[][10];
extern char *gTrackNames[];        /* track names */
extern u32 gFeSheetImage;            /* front-end sheet image base */
extern u32 gFeSheetPalette;            /* front-end sheet palette base */
extern FeRecord *gRecordRows;      /* best-times table of gRecordTrack */
extern s32 gBestTimesView;
extern s32 D_800903B4;
extern s32 gFeRowCount;
extern s32 gFeCycle;
extern u8 D_800903C9;
extern s32 D_80090410;            /* row drop offset, halves each frame */
extern s32 D_80096158;            /* last row that ticks as it scrolls in */
extern s32 gFeBlinkTimer;            /* blink timer: shown while >= 0 */
extern float D_80096A94;          /* table slide speed */
extern s32 gFeEntryPos;            /* letter being entered (0-2, 3 done) */
extern s32 gFeLetterCursor;            /* letter under the cursor (0-38) */
extern FeRecord gNewRecordName;       /* the new record: initials, then gNewRecordTime, gNewRecordTruck */
extern float D_800D4268;          /* table scroll */
extern s32 D_800D5308;
extern s32 gFePanelSlide;            /* panel slide offset: 100 off screen */
extern float D_8012C360;          /* row drop position */

extern s32 gFeRecordInserted;
extern u8 gFeMenuViewBestTimes[], gFeMenuSaveTimes[];
extern s32 D_80322B54, gFePanelOffset, D_80322C10, D_80322C3C, D_80322C64, gMenuScreen;

extern void FeInputReset(void);
extern void FeBlitRect(FeRect *rect, u32 image, u32 palette, s32 mode);
void FeDrawLetter(s32 x, s32 y, s32 letter, s32 palette);
void FeDrawRecordRow(s32 y, FeRecord *rec, s32 mode);
void FeNameEntryDraw(void);
void FeCountdownSound(u32 sound);
void FeRecordTableEnter(void);

static const FeSprite D_80320D7C[8] = {
    { 0x48, 0x406, 0x00 }, { 0x00, 0x3DE, 0x10 }, { 0x90, 0x3D2, 0x20 }, { 0x48, 0x3D2, 0x30 },
    { 0x00, 0x3AA, 0x40 }, { 0x90, 0x39E, 0x50 }, { 0x48, 0x39E, 0x60 }, { 0x00, 0x376, 0x70 },
};

static const FeSprite D_80320DDC[9] = {
    { 0x90, 0x36A, 0x160 }, { 0x48, 0x36A, 0x170 }, { 0x90, 0x336, 0x190 },
    { 0x00, 0x342, 0x180 }, { 0x48, 0x336, 0x1A0 }, { 0x00, 0x30E, 0x1B0 },
    { 0x90, 0x36A, 0x160 }, { 0x48, 0x36A, 0x170 }, { 0x90, 0x336, 0x190 },
};

/* One 24x40 letter from the letter sheet (10 per row). */
void FeDrawLetter(s32 x, s32 y, s32 letter, s32 palette)
{
    FeRect r;

    r.x = x;
    r.y = y;
    r.u = (letter % 10) * 24;
    r.v = (letter / 10) * 40;
    r.w = 24;
    r.h = 40;
    FeBlitRect(&r, gFeSheetImage + 0x8000, gFeSheetPalette + 0x2A0 + palette * 2, 0x300);
}

/* One best-times row at y: panel, initials, truck, time. Mode 0 is the
 * row being entered (letters up to the current one, the current one
 * blinking), 1 the new record's row, 2 other rows. */
void FeDrawRecordRow(s32 y, FeRecord *rec, s32 mode)
{
    FeRect r;
    FeSprite pic; /* unused: retail has 16 unused frame bytes here */
    s32 inset;
    s32 i;
    s32 palette;
    s32 ty;
    s32 truck;

    inset = (mode != 0) * 4;
    r.x = 92;
    r.y = y;
    r.w = 120;
    r.h = 66 - inset;
    r.u = 0;
    r.v = 0;
    FeBlitRect(&r, gFeSheetImage + 0x16600, gFeSheetPalette + 0x100, 0x300);
    r.x = 212;
    r.w = 78;
    r.h = 66 - inset;
    r.u = 120;
    FeBlitRect(&r, gFeSheetImage + 0x17A00, gFeSheetPalette + 0x120, 0x300);
    r.x = 290;
    r.w = 134 - inset;
    r.h = 66 - inset;
    r.u = 0;
    FeBlitRect(&r, gFeSheetImage + 0x14500, gFeSheetPalette + 0x140, 0x300);
    if (mode == 0) {
        for (i = 0; i <= gFeEntryPos; i++) {
            if ((i != gFeEntryPos || gFeBlinkTimer >= 0) && i != 3) {
                FeDrawLetter(114 + i * 31, y + 14, rec->initials[i], 0);
            }
        }
    } else {
        palette = mode == 2 ? 0x70 : 0;
        for (i = 0; i < 3; i++) {
            FeDrawLetter(114 + i * 31, y + 14, rec->initials[i], palette);
        }
    }
    truck = rec->truck;
    r.x = 215;
    r.y = y + 6;
    r.u = D_80320D7C[truck].u;
    r.v = 0;
    r.w = 72;
    r.h = 52;
    FeBlitRect(&r, gFeSheetImage + (D_80320D7C[truck].image << 7),
                  gFeSheetPalette + D_80320D7C[truck].palette * 2, 0x300);
    palette = gDigitPaletteBase;
    if (mode < 2) {
        palette += 64;
    }
    ty = y + 18;
    HudDrawNumber(rec->minutes, 310, ty, palette, gDigitImageBase, 10);
    gTextX = 335;
    if (rec->seconds < 10) {
        HudDrawNumber(0, 335, ty, palette, gDigitImageBase, 10);
    }
    HudDrawNumber(rec->seconds, gTextX, ty, palette, gDigitImageBase, 10);
    gTextX = 374;
    if (rec->hundredths < 10) {
        HudDrawNumber(0, 374, ty, palette, gDigitImageBase, 10);
    }
    HudDrawNumber(rec->hundredths, gTextX, ty, palette, gDigitImageBase, 10);
}

/* The table's header panel at y: track picture and name. */
void FeDrawRecordHeader(s32 y)
{
    FeRect r;
    FeSprite pic; /* unused: retail has 16 unused frame bytes here */

    r.x = 26;
    r.y = y;
    r.w = 154;
    r.h = 64;
    r.u = 0;
    r.v = 0;
    FeBlitRect(&r, gFeSheetImage + 0x10500, gFeSheetPalette + 0x160, 0x300);
    r.x = 180;
    r.w = 150;
    r.h = 64;
    r.u = 0;
    FeBlitRect(&r, gFeSheetImage + 0x12500, gFeSheetPalette + 0x180, 0x300);
    r.x = 330;
    r.w = 154;
    r.h = 64;
    r.u = 0;
    FeBlitRect(&r, gFeSheetImage + 0xE500, gFeSheetPalette + 0x1A0, 0x300);
    r.x = 48;
    r.y = y + 4;
    r.u = D_80320DDC[gRecordTrack].u;
    r.v = 0;
    r.w = 72;
    r.h = 52;
    FeBlitRect(&r, gFeSheetImage + (D_80320DDC[gRecordTrack].image << 7),
                  gFeSheetPalette + D_80320DDC[gRecordTrack].palette * 2, 0x300);
    TextSetFont(0);
    gTextPalette = 96;
    gTextFlags |= 4;
    TextDraw(230, y + 5, gTrackNames[gRecordTrack]);
    TextSetFont(0);
}

/* Steps the cycling index in the low byte of gFeCycle every 8 ticks
 * (byte 1 is the tick count): up to count, then down to 0, bit 31 holds
 * the direction. Returns the index. */
/* 2 words differ: retail frame is 16 bytes, ours 8 (one phantom pseudo
 * short). */
s32 FeCycleStep(s32 count)
{
    s32 ticks;
    s32 state;

    ticks = D_800903C9;
    ticks -= gFrameTicks;
    state = gFeCycle;
    if (ticks <= 0) {
        if (state & 0x80000000) {
            if (((gFeCycle = gFeCycle - 1) & 0xFF) == 0) {
                gFeCycle ^= 0x80000000;
            }
        } else {
            if (((gFeCycle = gFeCycle + 1) & 0xFF) == count) {
                gFeCycle ^= 0x80000000;
            }
        }
        gFeCycle &= ~0x80000;
        ticks += 8;
    }
    gFeCycle = (gFeCycle & 0xFF00FFFF) | (ticks << 16);
    return gFeCycle & 0xFF;
}

/* Draws the name-entry screen: frame, blinking arrows, the letter strip
 * around the cursor and the new record's row. */
void FeNameEntryDraw(void)
{
    FeRect r = { 55, 0, 0, 0, 256, 256 };
    s32 shift;
    s32 i;
    s32 letter;

    TextSetFont(0);
    shift = gFePanelSlide * 4;
    r.x += shift;
    FeBlitRect(&r, gFeSheetImage, gFeSheetPalette + 0x1C0, 0xB00);
    r.u = 154;
    r.w = 80;
    r.h = 256;
    r.x += 256;
    FeBlitRect(&r, gFeSheetImage + 0xFA00, gFeSheetPalette + 0x1E0, 0xB00);
    r.u = 0;
    r.w = 70;
    r.h = 256;
    r.x += 80;
    FeBlitRect(&r, gFeSheetImage + 0x20900, gFeSheetPalette + 0x240, 0xB00);
    r.u = 144;
    r.w = 70;
    r.h = 42;
    r.y += 256;
    FeBlitRect(&r, gFeSheetImage + 0x20300, gFeSheetPalette + 0x260, 0xB00);
    r.u = 154;
    r.w = 80;
    r.h = 42;
    r.x -= 80;
    FeBlitRect(&r, gFeSheetImage + 0xE500, gFeSheetPalette + 0x220, 0xB00);
    r.u = 0;
    r.w = 256;
    r.h = 42;
    r.x -= 256;
    FeBlitRect(&r, gFeSheetImage + 0xD000, gFeSheetPalette + 0x200, 0xB00);
    if (gFeBlinkTimer >= 0) {
        r.x = shift + 247;
        r.y = 205;
        r.w = 20;
        r.h = 22;
        r.u = 234;
        r.v = 0;
        FeBlitRect(&r, gFeSheetImage + 0xF000, gFeSheetPalette + 0x280, 0xB00);
        r.w = 20;
        r.h = 22;
        r.u = 234;
        r.y += 61;
        FeBlitRect(&r, gFeSheetImage + 0xE500, gFeSheetPalette + 0x280, 0xB00);
    }
    for (i = 0; i < 7; i++) {
        letter = gFeLetterCursor + i - 3;
        if (letter < 0) {
            letter = 39;
        }
        if (letter >= 39) {
            letter = 39;
        }
        gTextX = shift + 137 + i * 36;
        if (letter == gFeLetterCursor) {
            FeDrawLetter(gTextX, 226, letter, 0);
        } else {
            FeDrawLetter(gTextX, 226, letter, 0x70);
        }
    }
    shift = 19 - gFePanelSlide * 4;
    if (gFeEntryPos < 7) {
        FeDrawRecordRow(shift, &gNewRecordName, 0);
    } else {
        FeDrawRecordRow(shift, &gNewRecordName, 1);
    }
}

/* Counts D_80322C10 down and plays sound when it runs out; no countdown
 * without a new record. */
void FeCountdownSound(u32 sound)
{
    if (gNewRecordRank == -1) {
        D_80322C10 = -1;
    }
    if (D_80322C10 >= 0 && --D_80322C10 == -1) {
        SoundPlayInOwnSlot(sound);
    }
}

/* Enter the name-entry screen. */
void FeNameEntryEnter(void)
{
    gNewRecordName.initials[0] = 39;
    gNewRecordName.initials[1] = 39;
    gNewRecordName.initials[2] = 39;
    gFeBlinkTimer = 15;
    D_800903B4 = 19;
    gFeLetterCursor = 19;
    D_80322C10 = 4;
    D_800D5308 = 0;
    gFePanelSlide = 100;
}

/* Name-entry input: right/left move the cursor over the letters, A or
 * Start picks (37 deletes, 38 ends). With three letters or the time up,
 * fills the rest and goes to the best-times table (state 6). */
void FeNameEntryUpdate(void)
{
    s32 i;

    gContinuePlayer = 0;
    gFeBlinkTimer -= gFrameTicks;
    if (gFeBlinkTimer < -15) {
        gFeBlinkTimer = 15;
    }
    if (gFePanelSlide > 16) {
        gFePanelSlide -= 8;
    } else {
        gFePanelSlide >>= 1;
    }
    if (gPadInput[gContinuePlayer] & 0x1000000) {
        if (gFeLetterCursor < 38 && D_80322C3C == 0) {
            gFeLetterCursor++;
            SoundPlay(0x444);
            D_80322C3C += 6;
        }
    } else if ((gPadInput[gContinuePlayer] & 0x800000) && gFeLetterCursor > 0 && D_80322C3C == 0) {
        gFeLetterCursor--;
        SoundPlay(0x444);
        D_80322C3C += 6;
    }
    FeCountdownSound(0x48C);
    D_80322C3C -= gFrameTicks;
    if (D_80322C3C < 0) {
        D_80322C3C = 0;
    }
    if (gFeLetterCursor < 37) {
        gNewRecordName.initials[gFeEntryPos] = gFeLetterCursor;
    } else {
        gNewRecordName.initials[gFeEntryPos] = 39;
    }
    if (gPadInputPressed[gContinuePlayer] & 0x24) {
        gPadInputPressed[gContinuePlayer] &= ~0x24;
        switch (gFeLetterCursor) {
        case 37:
            if (gFeEntryPos > 0) {
                SoundPlay(0x432);
                gFeEntryPos--;
            }
            break;
        case 38:
            SoundPlay(0x43B);
            gRaceTimeLeft = 0;
            break;
        default:
            SoundPlay(0x43B);
            gFeEntryPos++;
            if (gFeEntryPos > 3) {
                gFeEntryPos = 3;
            }
            break;
        }
    }
    if (gRaceTimeLeft == 0 || gFeEntryPos >= 3) {
        if (gFeEntryPos < 3) {
            if (gFeLetterCursor >= 37) {
                if (gFeEntryPos == 0) {
                    gFeLetterCursor = 0;
                } else {
                    gFeLetterCursor = 39;
                }
            }
            for (i = gFeEntryPos; i < 3; i++) {
                gNewRecordName.initials[i] = gFeLetterCursor;
            }
        }
        FeInputReset();
        gMenuScreen = 6;
        FeRecordTableEnter();
        gFePanelSlide += 20;
    }
}

/* Enter the best-times table: inserts the new record at gNewRecordRank
 * (once) and sets the rows to drop in from the top. */
void FeRecordTableEnter(void)
{
    s32 i;
    s32 rows;

    gFeBlinkTimer = 15;
    gFePanelSlide = 100;
    gRaceTimeLeft = 0;
    D_80322C3C = 0;
    D_80322C10 = 4;
    D_80322B54 = 0;
    D_800D4268 = 69.0f;
    gRecordRows = gBestTimeTables[gRecordTrack];
    D_80096A94 = 5.75f;
    if (gNewRecordRank != -1 && gFeRecordInserted == 0) {
        for (i = 9; i >= gNewRecordRank; i--) {
            if (i != 9) {
                gRecordRows[i + 1] = gRecordRows[i];
            }
        }
        gRecordRows[gNewRecordRank] = gNewRecordName;
        gFeRowCount = 10;
        gFePanelOffset = 200;
    } else {
        /* Same stores in both arms: retail cross-jumps them and reloads
         * gFeRowCount after the join. */
        gFeRowCount = 10;
        gFePanelOffset = 200;
    }
    rows = gFeRowCount;
    D_800D4268 = (10 - rows) * 65;
    if (D_800D4268 >= 371.0f) {
        D_800D4268 = 371.0f;
    }
    D_8012C360 = -D_800D4268;
    D_80322C64 = rows + 1;
    if (D_80322C64 > 10) {
        D_80322C64 = 10;
    }
    D_80096158 = rows - 7;
    if (D_80096158 < -1) {
        D_80096158 = -1;
    }
    D_80090410 = 0;
}

/* Draws the best-times table: rows drop in one by one, then the table
 * scrolls up to the header. */
void FeRecordTableDraw(void)
{
    s32 i;
    s32 y;
    s32 d;

    if (gFePanelSlide < 100) {
        FeNameEntryDraw();
        if (gFePanelSlide < 16) {
            gFePanelSlide *= 2;
        } else {
            gFePanelSlide += 8;
            if (gFePanelSlide > 100) {
                gFePanelSlide = 100;
            }
        }
    }
    D_80322C3C -= gFrameTicks;
    if (D_80322C3C < 0) {
        D_80322C3C = 0;
    }
    if (D_80322C64 >= -1) {
        D_8012C360 += gFrameTicks * 6.75f;
        if (D_80322C64 > 0) {
            y = 376 - (10 - D_80322C64) * 65;
        } else {
            y = -343;
        }
        if (y <= D_8012C360) {
            D_80090410 = 46;
            D_80322C64--;
            D_8012C360 -= 197.0f;
            if (D_80322C64 >= D_80096158) {
                SoundPlay(0x3F3);
            } else if (D_80322C64 == D_80096158 - 1 && gNewRecordRank != -1) {
                MusicPlayAtMusicVolume(36);
            }
        }
    } else if (D_80322B54 == 0 && D_80322C3C == 0) {
        D_800D4268 += gFrameTicks * D_80096A94;
        if (D_800D4268 >= 286.0f) {
            D_80096A94 *= 0.9f;
            if (D_80096A94 < 1.0f) {
                D_80096A94 = 1.0f;
            }
        }
        if (D_800D4268 >= 371.0f) {
            D_80322B54 = 1;
            D_800D4268 = 371.0f;
            D_80322C3C = 180;
        }
    }
    D_80090410 >>= 1;
    TextSetFont(0);
    for (i = 9; i >= 0; i--) {
        d = D_80322C64 - i;
        if (i >= D_80322C64) {
            y = 376 - (10 - i) * 65;
            if (i == D_80322C64) {
                y -= D_80090410;
            }
        } else {
            y = D_8012C360 - d * 62 - (d - 1) * 135;
        }
        y += (s32)(D_800D4268 + 0.5f);
        if (y >= -66 && y < 377) {
            if (i == gNewRecordRank) {
                if (gFeBlinkTimer >= 0) {
                    gTextPalette = 0;
                    goto draw;
                }
            } else {
                gTextPalette = 96;
            draw:
                gTextFlags |= 10;
                TextDrawInt(80, y + 33, i + 1);
                TextDrawChar(gTextX, gTextY, '#');
                gTextPalette = 0;
                gTextFlags &= ~10;
            }
            if (i == gNewRecordRank) {
                FeDrawRecordRow(y, &gRecordRows[i], 1);
            } else {
                FeDrawRecordRow(y, &gRecordRows[i], 2);
            }
        }
    }
    if (D_80322C64 < 0) {
        y = -343;
        if (D_80322C64 == -1) {
            y -= D_80090410;
        }
    } else {
        y = D_8012C360 - D_80322C64 * 197 - 69.0f;
    }
    y += (s32)(D_800D4268 + 0.5f);
    if (y >= -63) {
        FeDrawRecordHeader(y);
    }
    if (gFePanelSlide >= 100 && gFePanelOffset < 200) {
        gFePanelOffset += 8;
    }
}

/* Best-times table input: on Start (results mode) or when the scroll has
 * ended, leaves to the menu or back to GameModeStartTask. */
void FeRecordTableUpdate(void)
{
    FeMenuTask *task;

    FeCountdownSound(0x468);
    gFeBlinkTimer -= gFrameTicks;
    if (gFeBlinkTimer < -15) {
        gFeBlinkTimer = 15;
    }
    if ((gGameMode == 4 && (gPadInputPressed[gContinuePlayer] & 4))
        || (D_80322C3C <= 0 && D_80322B54 != 0)) {
        if (gBestTimesView == 1) {
            gFirstBootMenu = 1;
            gFrameFunc = gFrameFuncDefault;
            task = TaskCreateRaw(FrontEndMenuTask, 0xC000);
            task->menu = gFeMenuViewBestTimes;
            task->flag = 0;
            gBestTimesView = 0;
            return;
        }
        if (gNewRecordRank != -1 && gGameMode != 7 && gFeRecordInserted == 0) {
            gFirstBootMenu = 1;
            gFeRecordInserted = 1;
            gFrameFunc = gFrameFuncDefault;
            task = TaskCreateRaw(FrontEndMenuTask, 0xC000);
            task->menu = gFeMenuSaveTimes;
            task->flag = 0;
            TaskExit();
            return;
        }
        if (gNewRecordRank != -1) {
            gCreditStartUnused = 1;
        } else {
            gGameMode = 0;
        }
        gNewRecordRank = -1;
        gMenuScreen = -1;
        gFeRecordInserted = 0;
        TaskKillClass(0xC000, 0xC000);
        TaskCreate(GameModeStartTask, 0xC000);
        GfxFullScreenQuad();
    }
}
