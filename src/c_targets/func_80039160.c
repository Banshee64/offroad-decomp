/* kmc-flags: -g */
#include "offroad_sound.h"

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
    u8 unk68[0xD8 - 0x68];
    float rpm;
    u8 unkDC[0x2BC - 0xDC];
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

/* Per-player race HUD (player p, rows 15 px apart): lap counter, position,
   the speed gauge and, in race mode 3, the engine sound pitch (smoothed with
   gEngineVolCamBias) plus boost/skid sound triggers; then the item icon and the
   finish banner. One int (b) is reused for the blink test, the position
   count and the engine pitch, and one float (f) likewise; that is what gives
   retail's registers. */
void HudDrawRace2P(s32 p)
{
    Racer *r = &gRacers[gPlayerRacers[p]];
    s32 i;
    s32 y;
    s32 a;
    s32 b;
    float t;
    float f;

    TextSetFont(0);
    gHudBlitMode = 0;
    TextSetFont(1);
    gTextFlags |= 4;
    TextDrawInt(0x1CC, 0x9C - p * 15, r->nitroCount);
    TextSetFont(0);
    if (r->unk2C0 != 0) {
        f = r->unk2C0 * 0.06666667f;
        b = f;
        if (r->unk2C0 > 240 || !(b & 1)) {
            HudDrawSprite(D_801BE970, 13, 0xAB, gHudTexels, gHudPalette);
        }
    }
    b = 0;
    for (i = r->place - 1; i >= 0; i--) {
        if (!(gRacersByPlace[i]->flags & 4)) {
            b++;
        }
    }
    gTextScale = 1.0f;
    HudDrawPlace(b + 1, 0x25, 0x8E - p * 15, gDigitTexels, gDigitPalette, 0);
    gTextPalette = 0;
    TextDrawChar(gTextX - 6, 0x98 - p * 15, 0x2F);
    TextDrawInt(gTextX + 1, 0x98 - p * 15, gHudRacerCount);
    gTextPalette = 0;
    TextSetFont(0);
    if (gRaceHudActive != 0) {
        if ((gTachLevel[p] = r->rpm * 0.000125f) > 1.0f) {
            gTachLevel[p] = 1.0f;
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
            t = gTachLevel[p];
            f = t * 0.75f + t * 0.25f * t;
            a = (s32)(f * (float)gEnginePitchRange[r->type]) + gEnginePitchBase[r->type];
            b = (s32)(t * 32.0f) + gEngineVolumeBase[r->type];
            f = 0.0f;
            if (gCameraMode[p] == 0) {
                f = 40.0f;
            } else if (gCameraMode[p] == 1) {
                f = 16.0f;
            }
            if (r->nitroTimer != 0) {
                a += 0x20;
                f += 24.0f;
            }
            gEngineVolCamBias = f * 0.33f + gEngineVolCamBias * 0.67f;
            b += (s32)gEngineVolCamBias;
            if (r->gear > 0) {
                b += gEngineGearVolume[r->gear];
            } else {
                b += gEngineGearVolume[0];
            }
            SoundUpdateEngine(a & 0xFF, (gEngineSoundVolume + b) & 0xFF, D_8012C257, p);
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
        y = -90 - p * 15;
        HudClearTachBg(y);
        HudDrawSprite(D_801BE7D8, 0x1AA, 0xAF - p * 15, gHudTexels, gHudPalette);
        HudDrawSprite(D_801BE7D8 - 2, 0x192, 0xAF - p * 15, gHudTexels, gHudPalette);
        f = gTachLevel[p] * 16.0f;
        i = (s32)((float)(s32)f + 0.01f);
        HudDrawTachNeedle(i, f - (float)i, y);
    }
    if (r->gear >= 0) {
        gTextX = gGearSpritePos[r->gear].x;
        gTextY = gGearSpritePos[r->gear].y - 90 - p * 15;
        HudDrawSprite(&gHudGlyphSprites[gGearSpriteIds[r->gear]], gTextX, gTextY, gDigitTexels, gDigitPalette);
    } else {
        HudDrawSprite(D_801ACD90, 0x1C8, 0xD6 - p * 15, gDigitTexels, gDigitPalette);
        HudDrawSprite(D_801BE8C8, 0xC2, 0xA5 - p * 15, gHudTexels, gHudPalette);
    }
    if (gManualShift[p] == 1) {
        HudDrawSprite(D_801BE790, 0x1B6, 0x105 - p * 15, gHudTexels, gHudPalette);
    } else {
        HudDrawSprite(gHudSprites, 0x1B6, 0x105 - p * 15, gHudTexels, gHudPalette);
    }
    D_8012C598[0] = 0;
    D_8012C598[1] = 0;
    D_8012C598[2] = 0;
    gTextPalette = 0;
    D_8006E650 = 0;
    D_8012C244 = 0;
    if ((r->flags & 8) && gRaceWinner == r) {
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
    MarkerDraw();
}
