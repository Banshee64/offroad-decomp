/* kmc-flags: -g */
#include "offroad_sound.h"

typedef signed char s8;

typedef struct {
    u8 unk0[0x18];
} Sprite; /* 24 bytes */

typedef struct {
    s32 x;
    s32 y;
} Point;

typedef struct {
    u32 flags;
    s32 type;
    u8 unk8[0x24 - 0x8];
    float throttle;
    u8 unk28[0x2C - 0x28];
    s32 gear;
    u8 unk30[0x64 - 0x30];
    s32 place;
    u8 unk68[0xC8 - 0x68];
    s32 unkC8;
    s32 unkCC;
    u8 unkD0[0xD8 - 0xD0];
    float rpm;
    u8 unkDC[0xE4 - 0xDC];
    float unkE4;
    u8 unkE8[0xF0 - 0xE8];
    float speed;
    float unkF4;
    u8 unkF8[0x2BC - 0xF8];
    s32 nitroTimer;
    s32 unk2C0;
    u8 unk2C4[0x2C8 - 0x2C4];
    s32 nitroCount;
    u8 unk2CC[0x2F4 - 0x2CC];
} Racer; /* 0x2F4 bytes */

extern s32 gPlayerRacers[];
extern Racer gRacers[];
extern Racer *gRacersByPlace[];
extern s32 gHudBlitMode;
extern u32 gTextFlags;
extern s32 gHudTexels;
extern s32 gHudPalette;
extern s32 gDigitTexels;
extern s32 gDigitPalette;
extern float gTextScale;
extern s32 gTextPalette;
extern s32 gTextX;
extern s32 gHudRacerCount;
extern s32 gRaceHudActive;
extern float gTachLevel[];
extern s32 gSpeedInMph;
extern s32 gLinkSession;
extern float gHudSpeed;
extern s32 gNitroIconFrame;
extern u8 gCabinetLamps;
extern s32 D_800963AC;
extern s32 gNitroBlinkTimer;
extern s8 D_8012C5A4;
extern float D_8012C51C;
extern s32 gRaceTime[];
extern s32 gFinishTime[];
extern Sprite D_801BE820[];
extern Sprite D_801BE8E0[];
extern Sprite D_801BE8F8[];
extern Sprite D_801BE838[];
extern Sprite D_801BE808[];
extern Sprite D_801BE7F0[];
extern Sprite D_801BE910[];

extern s32 gGameMode;
extern s32 gHudRateTimer;
extern s32 gFrameTicks;
extern s32 gRaceStarted;
extern s32 gEngineSoundVolume;
extern s32 gEnginePitchRange[];
extern s32 gEnginePitchBase[];
extern s32 gEngineVolumeBase[];
extern s32 gEngineGearVolume[];
extern s32 gCameraMode[];
extern float gEngineVolCamBias;
extern u8 D_8012C257;
extern s32 gShiftSoundCooldown[];
extern s32 gManualShift[];
extern float gHudPrevGear[];
extern float gPrevRpm[];
extern float gHudPrevThrottle[];
extern s32 gEngineRevSounds[];
extern Point gGearSpritePos[];
extern s32 gGearSpriteIds[];
extern s32 gTextY;
extern Sprite gHudGlyphSprites[];
extern Sprite D_801ACD90[];
extern Sprite D_801BE970[];
extern Sprite D_801BE7D8[];
extern Sprite D_801BE8C8[];
extern Sprite gHudSprites[];
extern Sprite D_801BE790[];
extern s32 D_8012C598[3];
extern s32 D_8006E650;
extern s32 D_8012C244;
extern Racer *gRaceWinner;
extern s32 gWinShowTrackSprite;
extern s32 gNumPlayers;
extern s32 gCountdownSprite;
extern s32 gCountdownScale;
extern void TextSetFont(s32);
extern void TextDrawInt(s32, s32, s32);
extern void TextDrawChar(s32, s32, s32);
extern void HudDrawSprite(Sprite *, s32, s32, s32, s32);
extern void HudDrawPlace(s32, s32, s32, s32, s32, s32);
extern void HudClearTachBg(s32);
extern void HudDrawTachNeedle(s32, float, s32);
extern void HudDrawTrackSprite(void);
extern void HudBlinkSprite(s32, s32);
extern void HudDrawCentredSprite(s32, s32);
extern void MarkerDraw(void);
extern void HudClearTimeBg(s32);
extern void HudDrawTimeLeft(s32, s32);
extern void HudDrawTime(u16, u16, u16, s32);
extern void HudClearSpeedoBg(void);
extern void HudDrawNumber(s32, s32, s32, s32, s32, s32);
extern float func_8001A1DC(Racer *);
extern void HudDrawProgressStrip(Sprite *, Racer *);


/* Single-player race HUD for player p: time, lap and position counters, the
   engine sound pitch (same block as HudDrawRace2P), the speedometer
   (gHudSpeed smoothed, red between 100 and 200), the item icon, the boost
   blink and the rumble strength/period (D_8012C5A4, D_8012C51C), then the
   finish banner. As in HudDrawRace2P one int (b), one index (i) and one
   float (f) are reused for several values. */
void HudDrawRace1P(s32 p)
{
    Racer *r = &gRacers[gPlayerRacers[p]];
    s32 i;
    s32 b;
    float t;
    float f;
    float w;

    TextSetFont(0);
    gHudBlitMode = 0;
    HudClearTimeBg(0);
    HudDrawSprite(D_801BE820, 0x1B6, 0x20, gHudTexels, gHudPalette);
    gTextPalette = 0;
    gTextScale = 1.0f;
    HudDrawTimeLeft(0x1CE, 0x36);
    gTextPalette = 0;
    if ((r->flags & 8) || gGameMode == 4) {
        gNitroIconFrame = 0;
    }
    if (r->flags & 0x01000000) {
        HudDrawSprite(D_801BE8F8, 0x1B8, 0x56, gHudTexels, gHudPalette);
    } else {
        HudDrawSprite(D_801BE8E0, 0x1B8, 0x56, gHudTexels, gHudPalette);
    }
    i = gNitroIconFrame >> 1;
    if (i != 0) {
        HudDrawSprite(&D_801BE8F8[i], 0x1D7, 0x53, gHudTexels, gHudPalette);
    }
    TextSetFont(1);
    gTextFlags |= 4;
    TextDrawInt(0x1CC, 0xB7, r->nitroCount);
    TextSetFont(0);
    if (r->unk2C0 != 0) {
        f = r->unk2C0 * 0.06666667f;
        b = f;
        if (r->unk2C0 > 240 || !(b & 1)) {
            HudDrawSprite(D_801BE970, 13, 0x79, gHudTexels, gHudPalette);
        }
    }
    b = 0;
    for (i = r->place - 1; i >= 0; i--) {
        if (!(gRacersByPlace[i]->flags & 4)) {
            b++;
        }
    }
    gTextScale = 1.0f;
    HudDrawPlace(b + 1, 0x25, 0x20, gDigitTexels, gDigitPalette, 0);
    gTextPalette = 0;
    TextDrawChar(gTextX - 6, 0x2A, 0x2F);
    TextDrawInt(gTextX + 1, 0x2A, gHudRacerCount);
    gTextPalette = 0;
    if (gLinkSession != 0 && b == 0) {
        D_800963AC -= gFrameTicks;
        if (D_800963AC < 0) {
            gCabinetLamps &= 0x3F;
            if (D_800963AC < -15) {
                D_800963AC = 15;
            }
        } else {
            gCabinetLamps |= 0xC0;
        }
    } else if (gLinkSession != 0) {
        D_800963AC = 15;
        gCabinetLamps |= 0xC0;
    } else {
        gCabinetLamps &= 0x3F;
    }
    HudDrawSprite(D_801BE838, 0x1D, 0x4D, gHudTexels, gHudPalette);
    gTextY = 0x63;
    gTextPalette = 0;
    gTextX = 0x1D;
    gTextScale = 1.0f;
    if (!(r->flags & 8)) {
        HudDrawTime(gRaceTime[0], gRaceTime[1], gRaceTime[2], 0);
    } else {
        HudDrawTime(gFinishTime[0], gFinishTime[1], gFinishTime[2], 0);
    }
    TextSetFont(0);
    if (gRaceHudActive != 0) {
        if ((gTachLevel[0] = r->rpm * 0.000125f) > 1.0f) {
            gTachLevel[0] = 1.0f;
        }
        if (gGameMode == 3 && !(r->flags & 8)) {
            gHudRateTimer -= gFrameTicks;
            if (gHudRateTimer < 0) {
                if (gRaceStarted != 0) {
                    gEngineSoundVolume--;
                    if (gEngineSoundVolume < 16) {
                        gEngineSoundVolume = 16;
                    }
                } else {
                    gEngineSoundVolume += 4;
                    if (gEngineSoundVolume > 40) {
                        gEngineSoundVolume = 40;
                    }
                }
                gHudRateTimer += 15;
            }
            t = gTachLevel[0];
            f = t * 0.75f + t * 0.25f * t;
            i = (s32)(f * (float)gEnginePitchRange[r->type]) + gEnginePitchBase[r->type];
            b = (s32)(t * 32.0f) + gEngineVolumeBase[r->type];
            f = 0.0f;
            if (gCameraMode[p] == 0) {
                f = 40.0f;
            } else if (gCameraMode[p] == 1) {
                f = 16.0f;
            }
            if (r->nitroTimer != 0) {
                i += 0x20;
                f += 24.0f;
            }
            gEngineVolCamBias = f * 0.33f + gEngineVolCamBias * 0.67f;
            b += (s32)gEngineVolCamBias;
            if (r->gear > 0) {
                b += gEngineGearVolume[r->gear];
            } else {
                b += gEngineGearVolume[0];
            }
            SoundUpdateEngine(i & 0xFF, (gEngineSoundVolume + b) & 0xFF, D_8012C257, p);
            if (gShiftSoundCooldown[p] != 0) {
                gShiftSoundCooldown[p] -= gFrameTicks;
                if (gShiftSoundCooldown[p] < 0) {
                    gShiftSoundCooldown[p] = 0;
                }
            }
            if (gManualShift[p] == 1 && (float)r->gear < gHudPrevGear[p] && r->gear != 0) {
                if (gShiftSoundCooldown[p] == 0) {
                    SoundPlayScaledForPlayer(0x294, 0xEF, 1.0f, p);
                    gShiftSoundCooldown[p] = 60;
                }
                gEngineSoundVolume += 9;
                if (gEngineSoundVolume > 32) {
                    gEngineSoundVolume = 32;
                }
            }
            if (r->rpm - gPrevRpm[p] > 450.0f && r->throttle != 0.0f && r->gear == 0) {
                if (gShiftSoundCooldown[p] == 0) {
                    SoundPlayScaledForPlayer(gEngineRevSounds[r->type], 0xEF, 1.0f, p);
                    gShiftSoundCooldown[p] = 60;
                }
                gEngineSoundVolume += 9;
                if (gEngineSoundVolume > 32) {
                    gEngineSoundVolume = 32;
                }
            }
            gPrevRpm[p] = r->rpm;
            gHudPrevThrottle[p] = r->throttle;
            gHudPrevGear[p] = r->gear;
        }
        HudClearTachBg(0);
        HudDrawSprite(D_801BE7D8, 0x1AA, 0x109, gHudTexels, gHudPalette);
        HudDrawSprite(D_801BE7D8 - 2, 0x192, 0x109, gHudTexels, gHudPalette);
        f = gTachLevel[0] * 16.0f;
        i = (s32)((float)(s32)f + 0.01f);
        HudDrawTachNeedle(i, f - (float)i, 0);
    }
    HudClearSpeedoBg();
    if (gSpeedInMph != 0) {
        HudDrawSprite(D_801BE808, 0xEA, 0x19, gHudTexels, gHudPalette);
        f = (r->unkF4 > 0.0f) ? r->unkF4 * 1.2784091f : 0.0f;
    } else {
        HudDrawSprite(D_801BE7F0, 0xEA, 0x19, gHudTexels, gHudPalette);
        f = (r->unkF4 > 0.0f) ? r->unkF4 * 2.0569603f : 0.0f;
    }
    gHudSpeed = gHudSpeed * 0.75f + f * 0.25f;
    f = gHudSpeed * 0.457136f;
    gTextX = 0xFF;
    gTextFlags |= 4;
    if ((f > 100.0f) & (f < 200.0f)) {
        gTextX = 0xFD;
    }
    HudDrawNumber((s32)f, gTextX, 0x28, gDigitTexels, gDigitPalette, 10);
    gTextFlags &= ~4;
    if (r->gear >= 0) {
        gTextX = gGearSpritePos[r->gear].x;
        gTextY = gGearSpritePos[r->gear].y;
        HudDrawSprite(&gHudGlyphSprites[gGearSpriteIds[r->gear]], gTextX, gTextY, gDigitTexels, gDigitPalette);
    } else {
        HudDrawSprite(D_801ACD90, 0x1C8, 0x130, gDigitTexels, gDigitPalette);
        HudDrawSprite(D_801BE8C8, 0xC2, 0xA5, gHudTexels, gHudPalette);
    }
    if (gManualShift[p] == 1) {
        HudDrawSprite(D_801BE790, 0x1B6, 0x15F, gHudTexels, gHudPalette);
    } else {
        HudDrawSprite(gHudSprites, 0x1B6, 0x15F, gHudTexels, gHudPalette);
    }
    gTextPalette = 0;
    if (r->nitroTimer != 0) {
        gCabinetLamps |= 1;
        if (++gNitroIconFrame >= 6) {
            gNitroIconFrame = 0;
        }
    } else {
        if (r->nitroCount != 0 && gRaceStarted != 0 && gGameMode == 3) {
            gNitroBlinkTimer -= gFrameTicks;
            if (gNitroBlinkTimer <= 0) {
                gNitroBlinkTimer += 30;
            }
            if (gNitroBlinkTimer >= 16) {
                gCabinetLamps |= 1;
            } else {
                gCabinetLamps &= ~1;
            }
        } else {
            gNitroBlinkTimer = 0;
            gCabinetLamps &= ~1;
        }
        gNitroIconFrame = 0;
    }
    f = r->speed * 1.45f * func_8001A1DC(r);
    if (f > 1.0f) {
        f = 1.0f;
    }
    f = 1.0f - f;
    f *= f;
    f = 1.0f - f;
    w = f * 0.25f + 0.65f + r->unkE4 * 0.45f;
    if (w > 1.0f) {
        w = 1.0f;
    }
    w *= 127.0f;
    f += r->unkE4 * 1.5f;
    if (!(r->flags & 8) && ((r->unkC8 | r->unkCC) & 3)) {
        D_8012C51C = D_8012C51C * 0.7f + (f * 4.5f + 1.0f) * 0.3f;
        D_8012C5A4 = (s32)(D_8012C5A4 * 0.7f + w * 0.3f);
    } else {
        D_8012C51C = D_8012C51C * 0.8f + 0.2f;
        D_8012C5A4 = (s32)(D_8012C5A4 * 0.7f + 24.765001f);
    }
    D_8012C598[0] = 0;
    D_8012C598[1] = 0;
    D_8012C598[2] = 0;
    D_8006E650 = 0;
    D_8012C244 = 0;
    if ((r->flags & 8) && r == gRaceWinner) {
        if (gWinShowTrackSprite != 0 && gNumPlayers == 1) {
            HudDrawTrackSprite();
            HudBlinkSprite(0x84, 0xF5);
        } else {
            HudBlinkSprite(0x84, 0xA5);
        }
    }
    if (gCountdownSprite != 0) {
        HudDrawCentredSprite(gCountdownSprite - 1, gCountdownScale);
    }
    HudDrawProgressStrip(D_801BE910, r);
    MarkerDraw();
}
