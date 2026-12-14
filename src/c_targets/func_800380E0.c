/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_racer.h"
#include "offroad_draw.h"

typedef signed char s8;

extern s32 gPlayerRacers[];
extern Racer gRacers[];
extern Racer *gRacersByPlace[];
extern s32 gHudBlitMode;
extern u32 gTextFlags;
extern s32 gHudPaletteBase;
extern s32 gHudImageBase;
extern s32 gDigitPaletteBase;
extern s32 gDigitImageBase;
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
extern s32 gLeadLampTimer;
extern s32 gNitroBlinkTimer;
extern s8 gRoadFeelLevel;
extern float gRoadFeelRate;
extern s32 gRaceTime[];
extern s32 gFinishTime[];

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
extern DrawPoint gGearSpritePos[];
extern s32 gGearSpriteIds[];
extern s32 gTextY;
extern DrawSprite gHudGlyphSprites[];
extern DrawSprite gHudSprites[];
extern s32 D_8012C598[3]; /* zeroed at race HUD reset only; never read */
extern s32 gFrontScrubSum;
extern s32 D_8012C244; /* zeroed at race HUD reset only; never read */
extern Racer *gRaceWinner;
extern s32 gWinShowTrackSprite;
extern s32 gNumPlayers;
extern s32 gCountdownSprite;
extern s32 gCountdownScale;
extern void TextSetFont(s32);
extern void TextDrawInt(s32, s32, s32);
extern void TextDrawChar(s32, s32, s32);
extern void HudDrawSprite(DrawSprite *, s32, s32, s32, s32);
extern void HudDrawPlace(s32, s32, s32, s32, s32, s32);
extern void HudDrawTachPanel(s32);
extern void HudDrawTachNeedle(s32, float, s32);
extern void HudDrawTrackSprite(void);
extern void HudBlinkSprite(s32, s32);
extern void HudDrawCentredSprite(s32, s32);
extern void MarkerDraw(void);
extern void HudDrawTimePanel(s32);
extern void HudDrawTimeLeft(s32, s32);
extern void HudDrawTime(u16, u16, u16, s32);
extern void HudDrawSpeedoPanel(void);
extern void HudDrawNumber(s32, s32, s32, s32, s32, s32);
extern float RacerRpmPerSpeed(Racer *);
extern void HudDrawProgressStrip(DrawSprite *, Racer *);


/* Single-player race HUD for player `player`: time, lap and position counters, the
   engine sound pitch (same block as HudDrawRace2P), the speedometer
   (gHudSpeed smoothed, red between 100 and 200), the item icon, the boost
   blink and the rumble strength/period (gRoadFeelLevel, gRoadFeelRate), then the
   finish banner. As in HudDrawRace2P one int (b), one index (i) and one
   float (f) are reused for several values. */
void HudDrawRace1P(s32 player)
{
    Racer *racer = &gRacers[gPlayerRacers[player]];
    s32 i;
    s32 b;
    float tach;
    float f;
    float feelLevel;

    TextSetFont(0);
    gHudBlitMode = 0;
    HudDrawTimePanel(0);
    HudDrawSprite(&gHudSprites[7], 0x1B6, 0x20, gHudPaletteBase, gHudImageBase);
    gTextPalette = 0;
    gTextScale = 1.0f;
    HudDrawTimeLeft(0x1CE, 0x36);
    gTextPalette = 0;
    if ((racer->flags & 8) || gGameMode == 4) {
        gNitroIconFrame = 0;
    }
    if (racer->flags & 0x01000000) {
        HudDrawSprite(&gHudSprites[16], 0x1B8, 0x56, gHudPaletteBase, gHudImageBase);
    } else {
        HudDrawSprite(&gHudSprites[15], 0x1B8, 0x56, gHudPaletteBase, gHudImageBase);
    }
    i = gNitroIconFrame >> 1;
    if (i != 0) {
        HudDrawSprite(&gHudSprites[16 + i], 0x1D7, 0x53, gHudPaletteBase, gHudImageBase);
    }
    TextSetFont(1);
    gTextFlags |= 4;
    TextDrawInt(0x1CC, 0xB7, racer->nitroCount);
    TextSetFont(0);
    if (racer->helmetValue != 0) {
        f = racer->helmetValue * 0.06666667f;
        b = f;
        if (racer->helmetValue > 240 || !(b & 1)) {
            HudDrawSprite(&gHudSprites[21], 13, 0x79, gHudPaletteBase, gHudImageBase);
        }
    }
    b = 0;
    for (i = racer->place - 1; i >= 0; i--) {
        if (!(gRacersByPlace[i]->flags & 4)) {
            b++;
        }
    }
    gTextScale = 1.0f;
    HudDrawPlace(b + 1, 0x25, 0x20, gDigitPaletteBase, gDigitImageBase, 0);
    gTextPalette = 0;
    TextDrawChar(gTextX - 6, 0x2A, 0x2F);
    TextDrawInt(gTextX + 1, 0x2A, gHudRacerCount);
    gTextPalette = 0;
    if (gLinkSession != 0 && b == 0) {
        gLeadLampTimer -= gFrameTicks;
        if (gLeadLampTimer < 0) {
            gCabinetLamps &= 0x3F;
            if (gLeadLampTimer < -15) {
                gLeadLampTimer = 15;
            }
        } else {
            gCabinetLamps |= 0xC0;
        }
    } else if (gLinkSession != 0) {
        gLeadLampTimer = 15;
        gCabinetLamps |= 0xC0;
    } else {
        gCabinetLamps &= 0x3F;
    }
    HudDrawSprite(&gHudSprites[8], 0x1D, 0x4D, gHudPaletteBase, gHudImageBase);
    gTextY = 0x63;
    gTextPalette = 0;
    gTextX = 0x1D;
    gTextScale = 1.0f;
    if (!(racer->flags & 8)) {
        HudDrawTime(gRaceTime[0], gRaceTime[1], gRaceTime[2], 0);
    } else {
        HudDrawTime(gFinishTime[0], gFinishTime[1], gFinishTime[2], 0);
    }
    TextSetFont(0);
    if (gRaceHudActive != 0) {
        if ((gTachLevel[0] = racer->rpm * 0.000125f) > 1.0f) {
            gTachLevel[0] = 1.0f;
        }
        if (gGameMode == 3 && !(racer->flags & 8)) {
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
            tach = gTachLevel[0];
            f = tach * 0.75f + tach * 0.25f * tach;
            i = (s32)(f * (float)gEnginePitchRange[racer->truck]) + gEnginePitchBase[racer->truck];
            b = (s32)(tach * 32.0f) + gEngineVolumeBase[racer->truck];
            f = 0.0f;
            if (gCameraMode[player] == 0) {
                f = 40.0f;
            } else if (gCameraMode[player] == 1) {
                f = 16.0f;
            }
            if (racer->nitroTimer != 0) {
                i += 0x20;
                f += 24.0f;
            }
            gEngineVolCamBias = f * 0.33f + gEngineVolCamBias * 0.67f;
            b += (s32)gEngineVolCamBias;
            if (racer->gear > 0) {
                b += gEngineGearVolume[racer->gear];
            } else {
                b += gEngineGearVolume[0];
            }
            SoundUpdateEngine(i & 0xFF, (gEngineSoundVolume + b) & 0xFF, D_8012C257, player);
            if (gShiftSoundCooldown[player] != 0) {
                gShiftSoundCooldown[player] -= gFrameTicks;
                if (gShiftSoundCooldown[player] < 0) {
                    gShiftSoundCooldown[player] = 0;
                }
            }
            if (gManualShift[player] == 1 && (float)racer->gear < gHudPrevGear[player] && racer->gear != 0) {
                if (gShiftSoundCooldown[player] == 0) {
                    SoundPlayScaledForPlayer(0x294, 0xEF, 1.0f, player);
                    gShiftSoundCooldown[player] = 60;
                }
                gEngineSoundVolume += 9;
                if (gEngineSoundVolume > 32) {
                    gEngineSoundVolume = 32;
                }
            }
            if (racer->rpm - gPrevRpm[player] > 450.0f && racer->throttle != 0.0f && racer->gear == 0) {
                if (gShiftSoundCooldown[player] == 0) {
                    SoundPlayScaledForPlayer(gEngineRevSounds[racer->truck], 0xEF, 1.0f, player);
                    gShiftSoundCooldown[player] = 60;
                }
                gEngineSoundVolume += 9;
                if (gEngineSoundVolume > 32) {
                    gEngineSoundVolume = 32;
                }
            }
            gPrevRpm[player] = racer->rpm;
            gHudPrevThrottle[player] = racer->throttle;
            gHudPrevGear[player] = racer->gear;
        }
        HudDrawTachPanel(0);
        HudDrawSprite(&gHudSprites[4], 0x1AA, 0x109, gHudPaletteBase, gHudImageBase);
        HudDrawSprite(&gHudSprites[2], 0x192, 0x109, gHudPaletteBase, gHudImageBase);
        f = gTachLevel[0] * 16.0f;
        i = (s32)((float)(s32)f + 0.01f);
        HudDrawTachNeedle(i, f - (float)i, 0);
    }
    HudDrawSpeedoPanel();
    if (gSpeedInMph != 0) {
        HudDrawSprite(&gHudSprites[6], 0xEA, 0x19, gHudPaletteBase, gHudImageBase);
        f = (racer->wheelSpeed > 0.0f) ? racer->wheelSpeed * 1.2784091f : 0.0f;
    } else {
        HudDrawSprite(&gHudSprites[5], 0xEA, 0x19, gHudPaletteBase, gHudImageBase);
        f = (racer->wheelSpeed > 0.0f) ? racer->wheelSpeed * 2.0569603f : 0.0f;
    }
    gHudSpeed = gHudSpeed * 0.75f + f * 0.25f;
    f = gHudSpeed * 0.457136f;
    gTextX = 0xFF;
    gTextFlags |= 4;
    if ((f > 100.0f) & (f < 200.0f)) {
        gTextX = 0xFD;
    }
    HudDrawNumber((s32)f, gTextX, 0x28, gDigitPaletteBase, gDigitImageBase, 10);
    gTextFlags &= ~4;
    if (racer->gear >= 0) {
        gTextX = gGearSpritePos[racer->gear].x;
        gTextY = gGearSpritePos[racer->gear].y;
        HudDrawSprite(&gHudGlyphSprites[gGearSpriteIds[racer->gear]], gTextX, gTextY, gDigitPaletteBase, gDigitImageBase);
    } else {
        HudDrawSprite(&gHudGlyphSprites[14], 0x1C8, 0x130, gDigitPaletteBase, gDigitImageBase);
        HudDrawSprite(&gHudSprites[14], 0xC2, 0xA5, gHudPaletteBase, gHudImageBase);
    }
    if (gManualShift[player] == 1) {
        HudDrawSprite(&gHudSprites[1], 0x1B6, 0x15F, gHudPaletteBase, gHudImageBase);
    } else {
        HudDrawSprite(gHudSprites, 0x1B6, 0x15F, gHudPaletteBase, gHudImageBase);
    }
    gTextPalette = 0;
    if (racer->nitroTimer != 0) {
        gCabinetLamps |= 1;
        if (++gNitroIconFrame >= 6) {
            gNitroIconFrame = 0;
        }
    } else {
        if (racer->nitroCount != 0 && gRaceStarted != 0 && gGameMode == 3) {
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
    f = racer->speed * 1.45f * RacerRpmPerSpeed(racer);
    if (f > 1.0f) {
        f = 1.0f;
    }
    f = 1.0f - f;
    f *= f;
    f = 1.0f - f;
    feelLevel = f * 0.25f + 0.65f + racer->uphill * 0.45f;
    if (feelLevel > 1.0f) {
        feelLevel = 1.0f;
    }
    feelLevel *= 127.0f;
    f += racer->uphill * 1.5f;
    if (!(racer->flags & 8) && ((racer->groundedWheels | racer->prevGroundedWheels) & 3)) {
        gRoadFeelRate = gRoadFeelRate * 0.7f + (f * 4.5f + 1.0f) * 0.3f;
        gRoadFeelLevel = (s32)(gRoadFeelLevel * 0.7f + feelLevel * 0.3f);
    } else {
        gRoadFeelRate = gRoadFeelRate * 0.8f + 0.2f;
        gRoadFeelLevel = (s32)(gRoadFeelLevel * 0.7f + 24.765001f);
    }
    D_8012C598[0] = 0;
    D_8012C598[1] = 0;
    D_8012C598[2] = 0;
    gFrontScrubSum = 0;
    D_8012C244 = 0;
    if ((racer->flags & 8) && racer == gRaceWinner) {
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
    HudDrawProgressStrip(&gHudSprites[17], racer);
    MarkerDraw();
}
