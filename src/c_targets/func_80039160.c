/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_racer.h"
#include "offroad_draw.h"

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

/* Per-player race HUD (player `player`, rows 15 px apart): lap counter, position,
   the speed gauge and, in race mode 3, the engine sound pitch (smoothed with
   gEngineVolCamBias) plus boost/skid sound triggers; then the item icon and the
   finish banner. One int (b) is reused for the blink test, the position
   count and the engine volume, and one float (f) likewise; that is what gives
   retail's registers. */
void HudDrawRace2P(s32 player)
{
    Racer *racer = &gRacers[gPlayerRacers[player]];
    s32 i;
    s32 y;
    s32 pitch;
    s32 b;
    float tach;
    float f;

    TextSetFont(0);
    gHudBlitMode = 0;
    TextSetFont(1);
    gTextFlags |= 4;
    TextDrawInt(0x1CC, 0x9C - player * 15, racer->nitroCount);
    TextSetFont(0);
    if (racer->helmetValue != 0) {
        f = racer->helmetValue * 0.06666667f;
        b = f;
        if (racer->helmetValue > 240 || !(b & 1)) {
            HudDrawSprite(&gHudSprites[21], 13, 0xAB, gHudPaletteBase, gHudImageBase);
        }
    }
    b = 0;
    for (i = racer->place - 1; i >= 0; i--) {
        if (!(gRacersByPlace[i]->flags & 4)) {
            b++;
        }
    }
    gTextScale = 1.0f;
    HudDrawPlace(b + 1, 0x25, 0x8E - player * 15, gDigitPaletteBase, gDigitImageBase, 0);
    gTextPalette = 0;
    TextDrawChar(gTextX - 6, 0x98 - player * 15, 0x2F);
    TextDrawInt(gTextX + 1, 0x98 - player * 15, gHudRacerCount);
    gTextPalette = 0;
    TextSetFont(0);
    if (gRaceHudActive != 0) {
        if ((gTachLevel[player] = racer->rpm * 0.000125f) > 1.0f) {
            gTachLevel[player] = 1.0f;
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
            tach = gTachLevel[player];
            f = tach * 0.75f + tach * 0.25f * tach;
            pitch = (s32)(f * (float)gEnginePitchRange[racer->truck]) + gEnginePitchBase[racer->truck];
            b = (s32)(tach * 32.0f) + gEngineVolumeBase[racer->truck];
            f = 0.0f;
            if (gCameraMode[player] == 0) {
                f = 40.0f;
            } else if (gCameraMode[player] == 1) {
                f = 16.0f;
            }
            if (racer->nitroTimer != 0) {
                pitch += 0x20;
                f += 24.0f;
            }
            gEngineVolCamBias = f * 0.33f + gEngineVolCamBias * 0.67f;
            b += (s32)gEngineVolCamBias;
            if (racer->gear > 0) {
                b += gEngineGearVolume[racer->gear];
            } else {
                b += gEngineGearVolume[0];
            }
            SoundUpdateEngine(pitch & 0xFF, (gEngineSoundVolume + b) & 0xFF, D_8012C257, player);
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
        y = -90 - player * 15;
        HudDrawTachPanel(y);
        HudDrawSprite(&gHudSprites[4], 0x1AA, 0xAF - player * 15, gHudPaletteBase, gHudImageBase);
        HudDrawSprite(&gHudSprites[2], 0x192, 0xAF - player * 15, gHudPaletteBase, gHudImageBase);
        f = gTachLevel[player] * 16.0f;
        i = (s32)((float)(s32)f + 0.01f);
        HudDrawTachNeedle(i, f - (float)i, y);
    }
    if (racer->gear >= 0) {
        gTextX = gGearSpritePos[racer->gear].x;
        gTextY = gGearSpritePos[racer->gear].y - 90 - player * 15;
        HudDrawSprite(&gHudGlyphSprites[gGearSpriteIds[racer->gear]], gTextX, gTextY, gDigitPaletteBase, gDigitImageBase);
    } else {
        HudDrawSprite(&gHudGlyphSprites[14], 0x1C8, 0xD6 - player * 15, gDigitPaletteBase, gDigitImageBase);
        HudDrawSprite(&gHudSprites[14], 0xC2, 0xA5 - player * 15, gHudPaletteBase, gHudImageBase);
    }
    if (gManualShift[player] == 1) {
        HudDrawSprite(&gHudSprites[1], 0x1B6, 0x105 - player * 15, gHudPaletteBase, gHudImageBase);
    } else {
        HudDrawSprite(gHudSprites, 0x1B6, 0x105 - player * 15, gHudPaletteBase, gHudImageBase);
    }
    D_8012C598[0] = 0;
    D_8012C598[1] = 0;
    D_8012C598[2] = 0;
    gTextPalette = 0;
    gFrontScrubSum = 0;
    D_8012C244 = 0;
    if ((racer->flags & 8) && gRaceWinner == racer) {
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
