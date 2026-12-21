/* Front-end overlay: best-times name entry and best-times table
 * (0x803140A0-0x80315880). One retail object: pad words follow it. */
/* Draft (not built): 10 of 11 functions match; func_803146C0 differs only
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

/* A sprite rectangle for func_8030F5F8. */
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
extern char *D_80082758[];        /* track names */
extern u32 D_8009048C;            /* front-end sheet image base */
extern u32 D_8012C34C;            /* front-end sheet palette base */
extern FeRecord *D_8006E120;      /* best-times table of gRecordTrack */
extern s32 D_8006D9C4;
extern s32 D_800903B4;
extern s32 D_800903C4;
extern s32 D_800903C8;
extern u8 D_800903C9;
extern s32 D_80090410;            /* row drop offset, halves each frame */
extern s32 D_80096158;            /* last row that ticks as it scrolls in */
extern s32 D_80096360;            /* blink timer: shown while >= 0 */
extern float D_80096A94;          /* table slide speed */
extern s32 D_80097138;            /* letter being entered (0-2, 3 done) */
extern s32 D_80097170;            /* letter under the cursor (0-38) */
extern FeRecord D_80097188;       /* the new record: initials, then gNewRecordTime, gNewRecordTruck */
extern float D_800D4268;          /* table scroll */
extern s32 D_800D5308;
extern s32 D_80103B7C;            /* panel slide offset: 100 off screen */
extern float D_8012C360;          /* row drop position */

extern s32 D_8031DF30;
extern u8 D_8031F158[], D_8031FAD0[];
extern s32 D_80322B54, D_80322B5C, D_80322C10, D_80322C3C, D_80322C64, D_80322C70;

extern void func_8030DDF8(void);
extern void func_8030F5F8(FeRect *rect, u32 image, u32 palette, s32 mode);
void func_803140A0(s32 x, s32 y, s32 letter, s32 palette);
void func_8031414C(s32 y, FeRecord *rec, s32 mode);
void func_80314784(void);
void func_80314AF4(u32 sound);
void func_80314EE8(void);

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
void func_803140A0(s32 x, s32 y, s32 letter, s32 palette)
{
    FeRect r;

    r.x = x;
    r.y = y;
    r.u = (letter % 10) * 24;
    r.v = (letter / 10) * 40;
    r.w = 24;
    r.h = 40;
    func_8030F5F8(&r, D_8009048C + 0x8000, D_8012C34C + 0x2A0 + palette * 2, 0x300);
}

/* One best-times row at y: panel, initials, truck, time. Mode 0 is the
 * row being entered (letters up to the current one, the current one
 * blinking), 1 the new record's row, 2 other rows. */
void func_8031414C(s32 y, FeRecord *rec, s32 mode)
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
    func_8030F5F8(&r, D_8009048C + 0x16600, D_8012C34C + 0x100, 0x300);
    r.x = 212;
    r.w = 78;
    r.h = 66 - inset;
    r.u = 120;
    func_8030F5F8(&r, D_8009048C + 0x17A00, D_8012C34C + 0x120, 0x300);
    r.x = 290;
    r.w = 134 - inset;
    r.h = 66 - inset;
    r.u = 0;
    func_8030F5F8(&r, D_8009048C + 0x14500, D_8012C34C + 0x140, 0x300);
    if (mode == 0) {
        for (i = 0; i <= D_80097138; i++) {
            if ((i != D_80097138 || D_80096360 >= 0) && i != 3) {
                func_803140A0(114 + i * 31, y + 14, rec->initials[i], 0);
            }
        }
    } else {
        palette = mode == 2 ? 0x70 : 0;
        for (i = 0; i < 3; i++) {
            func_803140A0(114 + i * 31, y + 14, rec->initials[i], palette);
        }
    }
    truck = rec->truck;
    r.x = 215;
    r.y = y + 6;
    r.u = D_80320D7C[truck].u;
    r.v = 0;
    r.w = 72;
    r.h = 52;
    func_8030F5F8(&r, D_8009048C + (D_80320D7C[truck].image << 7),
                  D_8012C34C + D_80320D7C[truck].palette * 2, 0x300);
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
void func_803144DC(s32 y)
{
    FeRect r;
    FeSprite pic; /* unused: retail has 16 unused frame bytes here */

    r.x = 26;
    r.y = y;
    r.w = 154;
    r.h = 64;
    r.u = 0;
    r.v = 0;
    func_8030F5F8(&r, D_8009048C + 0x10500, D_8012C34C + 0x160, 0x300);
    r.x = 180;
    r.w = 150;
    r.h = 64;
    r.u = 0;
    func_8030F5F8(&r, D_8009048C + 0x12500, D_8012C34C + 0x180, 0x300);
    r.x = 330;
    r.w = 154;
    r.h = 64;
    r.u = 0;
    func_8030F5F8(&r, D_8009048C + 0xE500, D_8012C34C + 0x1A0, 0x300);
    r.x = 48;
    r.y = y + 4;
    r.u = D_80320DDC[gRecordTrack].u;
    r.v = 0;
    r.w = 72;
    r.h = 52;
    func_8030F5F8(&r, D_8009048C + (D_80320DDC[gRecordTrack].image << 7),
                  D_8012C34C + D_80320DDC[gRecordTrack].palette * 2, 0x300);
    TextSetFont(0);
    gTextPalette = 96;
    gTextFlags |= 4;
    TextDraw(230, y + 5, D_80082758[gRecordTrack]);
    TextSetFont(0);
}

/* Steps the cycling index in the low byte of D_800903C8 every 8 ticks
 * (byte 1 is the tick count): up to count, then down to 0, bit 31 holds
 * the direction. Returns the index. */
/* 2 words differ: retail frame is 16 bytes, ours 8 (one phantom pseudo
 * short). */
s32 func_803146C0(s32 count)
{
    s32 ticks;
    s32 state;

    ticks = D_800903C9;
    ticks -= gFrameTicks;
    state = D_800903C8;
    if (ticks <= 0) {
        if (state & 0x80000000) {
            if (((D_800903C8 = D_800903C8 - 1) & 0xFF) == 0) {
                D_800903C8 ^= 0x80000000;
            }
        } else {
            if (((D_800903C8 = D_800903C8 + 1) & 0xFF) == count) {
                D_800903C8 ^= 0x80000000;
            }
        }
        D_800903C8 &= ~0x80000;
        ticks += 8;
    }
    D_800903C8 = (D_800903C8 & 0xFF00FFFF) | (ticks << 16);
    return D_800903C8 & 0xFF;
}

/* Draws the name-entry screen: frame, blinking arrows, the letter strip
 * around the cursor and the new record's row. */
void func_80314784(void)
{
    FeRect r = { 55, 0, 0, 0, 256, 256 };
    s32 shift;
    s32 i;
    s32 letter;

    TextSetFont(0);
    shift = D_80103B7C * 4;
    r.x += shift;
    func_8030F5F8(&r, D_8009048C, D_8012C34C + 0x1C0, 0xB00);
    r.u = 154;
    r.w = 80;
    r.h = 256;
    r.x += 256;
    func_8030F5F8(&r, D_8009048C + 0xFA00, D_8012C34C + 0x1E0, 0xB00);
    r.u = 0;
    r.w = 70;
    r.h = 256;
    r.x += 80;
    func_8030F5F8(&r, D_8009048C + 0x20900, D_8012C34C + 0x240, 0xB00);
    r.u = 144;
    r.w = 70;
    r.h = 42;
    r.y += 256;
    func_8030F5F8(&r, D_8009048C + 0x20300, D_8012C34C + 0x260, 0xB00);
    r.u = 154;
    r.w = 80;
    r.h = 42;
    r.x -= 80;
    func_8030F5F8(&r, D_8009048C + 0xE500, D_8012C34C + 0x220, 0xB00);
    r.u = 0;
    r.w = 256;
    r.h = 42;
    r.x -= 256;
    func_8030F5F8(&r, D_8009048C + 0xD000, D_8012C34C + 0x200, 0xB00);
    if (D_80096360 >= 0) {
        r.x = shift + 247;
        r.y = 205;
        r.w = 20;
        r.h = 22;
        r.u = 234;
        r.v = 0;
        func_8030F5F8(&r, D_8009048C + 0xF000, D_8012C34C + 0x280, 0xB00);
        r.w = 20;
        r.h = 22;
        r.u = 234;
        r.y += 61;
        func_8030F5F8(&r, D_8009048C + 0xE500, D_8012C34C + 0x280, 0xB00);
    }
    for (i = 0; i < 7; i++) {
        letter = D_80097170 + i - 3;
        if (letter < 0) {
            letter = 39;
        }
        if (letter >= 39) {
            letter = 39;
        }
        gTextX = shift + 137 + i * 36;
        if (letter == D_80097170) {
            func_803140A0(gTextX, 226, letter, 0);
        } else {
            func_803140A0(gTextX, 226, letter, 0x70);
        }
    }
    shift = 19 - D_80103B7C * 4;
    if (D_80097138 < 7) {
        func_8031414C(shift, &D_80097188, 0);
    } else {
        func_8031414C(shift, &D_80097188, 1);
    }
}

/* Counts D_80322C10 down and plays sound when it runs out; no countdown
 * without a new record. */
void func_80314AF4(u32 sound)
{
    if (gNewRecordRank == -1) {
        D_80322C10 = -1;
    }
    if (D_80322C10 >= 0 && --D_80322C10 == -1) {
        SoundPlayInOwnSlot(sound);
    }
}

/* Enter the name-entry screen. */
void func_80314B4C(void)
{
    D_80097188.initials[0] = 39;
    D_80097188.initials[1] = 39;
    D_80097188.initials[2] = 39;
    D_80096360 = 15;
    D_800903B4 = 19;
    D_80097170 = 19;
    D_80322C10 = 4;
    D_800D5308 = 0;
    D_80103B7C = 100;
}

/* Name-entry input: right/left move the cursor over the letters, A or
 * Start picks (37 deletes, 38 ends). With three letters or the time up,
 * fills the rest and goes to the best-times table (state 6). */
void func_80314BB0(void)
{
    s32 i;

    gContinuePlayer = 0;
    D_80096360 -= gFrameTicks;
    if (D_80096360 < -15) {
        D_80096360 = 15;
    }
    if (D_80103B7C > 16) {
        D_80103B7C -= 8;
    } else {
        D_80103B7C >>= 1;
    }
    if (gPadInput[gContinuePlayer] & 0x1000000) {
        if (D_80097170 < 38 && D_80322C3C == 0) {
            D_80097170++;
            SoundPlay(0x444);
            D_80322C3C += 6;
        }
    } else if ((gPadInput[gContinuePlayer] & 0x800000) && D_80097170 > 0 && D_80322C3C == 0) {
        D_80097170--;
        SoundPlay(0x444);
        D_80322C3C += 6;
    }
    func_80314AF4(0x48C);
    D_80322C3C -= gFrameTicks;
    if (D_80322C3C < 0) {
        D_80322C3C = 0;
    }
    if (D_80097170 < 37) {
        D_80097188.initials[D_80097138] = D_80097170;
    } else {
        D_80097188.initials[D_80097138] = 39;
    }
    if (gPadInputPressed[gContinuePlayer] & 0x24) {
        gPadInputPressed[gContinuePlayer] &= ~0x24;
        switch (D_80097170) {
        case 37:
            if (D_80097138 > 0) {
                SoundPlay(0x432);
                D_80097138--;
            }
            break;
        case 38:
            SoundPlay(0x43B);
            gRaceTimeLeft = 0;
            break;
        default:
            SoundPlay(0x43B);
            D_80097138++;
            if (D_80097138 > 3) {
                D_80097138 = 3;
            }
            break;
        }
    }
    if (gRaceTimeLeft == 0 || D_80097138 >= 3) {
        if (D_80097138 < 3) {
            if (D_80097170 >= 37) {
                if (D_80097138 == 0) {
                    D_80097170 = 0;
                } else {
                    D_80097170 = 39;
                }
            }
            for (i = D_80097138; i < 3; i++) {
                D_80097188.initials[i] = D_80097170;
            }
        }
        func_8030DDF8();
        D_80322C70 = 6;
        func_80314EE8();
        D_80103B7C += 20;
    }
}

/* Enter the best-times table: inserts the new record at gNewRecordRank
 * (once) and sets the rows to drop in from the top. */
void func_80314EE8(void)
{
    s32 i;
    s32 rows;

    D_80096360 = 15;
    D_80103B7C = 100;
    gRaceTimeLeft = 0;
    D_80322C3C = 0;
    D_80322C10 = 4;
    D_80322B54 = 0;
    D_800D4268 = 69.0f;
    D_8006E120 = gBestTimeTables[gRecordTrack];
    D_80096A94 = 5.75f;
    if (gNewRecordRank != -1 && D_8031DF30 == 0) {
        for (i = 9; i >= gNewRecordRank; i--) {
            if (i != 9) {
                D_8006E120[i + 1] = D_8006E120[i];
            }
        }
        D_8006E120[gNewRecordRank] = D_80097188;
        D_800903C4 = 10;
        D_80322B5C = 200;
    } else {
        /* Same stores in both arms: retail cross-jumps them and reloads
         * D_800903C4 after the join. */
        D_800903C4 = 10;
        D_80322B5C = 200;
    }
    rows = D_800903C4;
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
void func_8031512C(void)
{
    s32 i;
    s32 y;
    s32 d;

    if (D_80103B7C < 100) {
        func_80314784();
        if (D_80103B7C < 16) {
            D_80103B7C *= 2;
        } else {
            D_80103B7C += 8;
            if (D_80103B7C > 100) {
                D_80103B7C = 100;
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
                if (D_80096360 >= 0) {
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
                func_8031414C(y, &D_8006E120[i], 1);
            } else {
                func_8031414C(y, &D_8006E120[i], 2);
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
        func_803144DC(y);
    }
    if (D_80103B7C >= 100 && D_80322B5C < 200) {
        D_80322B5C += 8;
    }
}

/* Best-times table input: on Start (results mode) or when the scroll has
 * ended, leaves to the menu or back to GameModeStartTask. */
void func_80315684(void)
{
    FeMenuTask *task;

    func_80314AF4(0x468);
    D_80096360 -= gFrameTicks;
    if (D_80096360 < -15) {
        D_80096360 = 15;
    }
    if ((gGameMode == 4 && (gPadInputPressed[gContinuePlayer] & 4))
        || (D_80322C3C <= 0 && D_80322B54 != 0)) {
        if (D_8006D9C4 == 1) {
            gFirstBootMenu = 1;
            gFrameFunc = gFrameFuncDefault;
            task = TaskCreateRaw(FrontEndMenuTask, 0xC000);
            task->menu = D_8031F158;
            task->flag = 0;
            D_8006D9C4 = 0;
            return;
        }
        if (gNewRecordRank != -1 && gGameMode != 7 && D_8031DF30 == 0) {
            gFirstBootMenu = 1;
            D_8031DF30 = 1;
            gFrameFunc = gFrameFuncDefault;
            task = TaskCreateRaw(FrontEndMenuTask, 0xC000);
            task->menu = D_8031FAD0;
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
        D_80322C70 = -1;
        D_8031DF30 = 0;
        TaskKillClass(0xC000, 0xC000);
        TaskCreate(GameModeStartTask, 0xC000);
        GfxFullScreenQuad();
    }
}
