/* Race HUD, particles and track markers (0x80037EA0-0x8003D0A0).
 * One retail object: a pad word follows it. */
/* module: 0x80037EA0 0x8003D0A0 */
/* kmc-flags: -g */
/* kmc-rodata: 0x80087960 */
#include "offroad_types.h"
#include "offroad_race.h"
#include "offroad_draw.h"
#include "offroad_object.h"
#include "offroad_sound.h"
#include "offroad_racer.h"
#include "offroad_camera.h"
#include "offroad_dma_matching.h"
#include "offroad_collision.h"
#include "offroad_scene.h"

extern SheetDesc gHudSheetDesc, gHudGlyphSheetDesc, gMarkerSheetDesc;
extern u32 gEngineSoundUnused;
extern u32 gHudResetUnused1, gAirTimeBonus, gHudResetUnused4;
extern u32 gTachLevel1;
extern u16 gObjSerial;
extern void ParticleInit(void);
extern SheetDesc gParticleSheetDesc, gParticleSheet2Desc;
extern u32 gParticle2ImageBase;
extern u32 gParticle2PaletteBase;
extern Particle gParticlePool[], *gParticleFree, *gParticleList;
extern float gTextScale; /* text scale */
extern s32 gHudRacerCount;
extern s32 gSpeedInMph;
extern float gRoadFeelRate;
extern s32 gEnginePitchRange[];
extern s32 gEnginePitchBase[];
extern s32 gEngineVolumeBase[];
extern s32 gEngineGearVolume[];
extern u8 gEngineSoundUnusedByte;
extern s32 gManualShift[];
extern s32 gEngineRevSounds[];
extern DrawPoint gGearSpritePos[];
extern s32 gGearSpriteIds[];
extern DrawSprite gHudSprites[];
extern s32 gHudResetUnused3[3]; /* zeroed at race HUD reset only; never read */
extern s32 gHudResetUnused2; /* zeroed at race HUD reset only; never read */
extern s32 gWinShowTrackSprite;
extern void TextSetFont(s32);
extern void HudDrawPlace(s32, s32, s32, s32, s32, s32);
extern void HudDrawTachPanel(s32);
extern void HudDrawTachNeedle(s32, float, s32);
extern void HudDrawTrackSprite(void);
extern void MarkerDraw(void);
extern void HudDrawTimePanel(s32);
extern void HudDrawTimeLeft(s32, s32);
extern void HudDrawSpeedoPanel(void);
extern float RacerRpmPerSpeed(Racer *);
extern DrawBlit gBlitCmd;
extern void HudFillRect(s32, s32, s32, s32, s32);
extern HudNeedleKey gTachNeedleKeys[];
extern s32 gOrdinalSuffixSprite[];            /* last digit -> suffix index */
extern signed char gGlyphMap[];
extern char gTextBuf[];
extern signed char gSizedDigitSprites[];
extern s32 gDigitSizes[]; /* (width, height) pairs per digit */
extern s32 gCountdownSpriteIds[];
extern u32 gHudSpriteBlink[];
extern char gTextOrdinalTh[];   /* default ("th") suffix text */
extern char *gOrdinalSuffixes[];  /* suffix text by last digit */
extern void RacerSurfaceSoundTask(void);
extern s32 gSurfaceSoundPriority[]; /* surface priority */
extern s32 gSurfaceRollSounds[], gSurfaceRearSlipSounds[], gSurfaceSlideSounds[], gSurfaceBrakeSounds[];
extern u32 *gSurfaceParticleTemplates[];
extern u32 gSurfaceParticleFlags[];
extern u32 gSurface9TemplateA[], gSurface9TemplateB[];
extern ParticleSprite *ParticleSpawnTemplate(Racer *, RacerBody *, s32, u32 *);
extern Particle *ParticleInitWheel(ParticleSprite *, Racer *, RacerBody *, s32, u32);
extern u32 *gRandomParticleTemplates[];
extern Particle *ParticleInitWheelAlt(ParticleSprite *, Racer *, RacerBody *, s32, u32);
extern u32 gSurfaceParticlePaletteOffs[], gSurfaceParticleMode[], gParticleDetachFlag;
extern u32 gParticle2PaletteTable[], gSurfaceParticleAltPaletteOffs[];
extern u32 gRacerHitParticleTemplate[];
extern float RandSignedA(void);
extern s32 *gMarkerTemplatesPtr;
extern Racer *gMarkerRacers[];
extern u8 gMarkerPaletteTable[];
extern u32 gLow16Mask;
extern SheetDesc *gTrackSpriteSheets[];
extern DrawSprite *gTrackSpriteDescs[];
extern u32 gTrackSpriteSlot, gTrackSpriteImageBase, gTrackSpritePaletteBase, gTrackSpriteMode;
extern u32 gTrackSpriteKey, gTrackSpriteStep;
extern float gTrackSpriteX, gTrackSpriteY;
extern float gTrackSpriteSlideY[];

/* Race HUD init: unpack the HUD and digit sheets (and the marker sheet in
   link play), init the particles, and reset the HUD timers, counters,
   markers and object serial. */
void HudRaceInit(void)
{
    s32 i;
    gCountdownScale = 0;
    gCountdownSprite = 0;
    gHudPaletteBase = AssetDescUnpack(&gHudSheetDesc, &gHudImageBase);
    gDigitPaletteBase = AssetDescUnpack(&gHudGlyphSheetDesc, &gDigitImageBase);
    ParticleInit();
    if (gLinkSession) {
        gMarkerPaletteBase = AssetDescUnpack(&gMarkerSheetDesc, &gMarkerImageBase);
    }
    for (i = 3; i >= 0; i--) {
        gMarkers[i] = 0;
    }
    gEngineSoundVolume = 16;
    gEngineSoundUnused = 0;
    gRaceHudActive = 0;
    gHudRateTimer = 15;
    gEngineVolCamBias = 0;
    for (i = 0; i < 2; i++) {
        gHudPrevGear[i] = 0;
        gHudPrevThrottle[i] = 0;
        gPrevRpm[i] = 0;
        gShiftSoundCooldown[i] = 0;
    }
    gHudResetUnused1 = 0;
    gHudBlinkTimer = 0;
    gAirTimeBonus = 0;
    gAirTimeRecord = 30;
    gHudResetUnused4 = 0;
    gNitroBlinkTimer = 0;
    gNitroIconFrame = 0;
    gLeadLampTimer = 0;
    gTachLevel[0] = 0;
    gTachLevel1 = 0;
    gHudSpeed = 0;
    gObjSerial = 0;
}

/* Unpack the two particle sheets (palette and image bases), clear the
 * particle counters and thread the particle pool (0x28-byte entries) into
 * the free list. Retail walks the pool by byte offset (an index or pointer
 * walk compiles differently). */
void ParticleInit(void)
{
    SheetDesc * asset = &gParticleSheetDesc;
    u32 * output = &gParticleImageBase;
    u32 loaded;
    Particle *pool;
    s32 offset;
    Particle *next;
    loaded = AssetDescUnpack(asset, output);
    asset = &gParticleSheet2Desc;
    output = &gParticle2ImageBase;
    gParticlePaletteBase = loaded;
    loaded = AssetDescUnpack(asset, output);
    pool = gParticlePool;
    next = pool + 99;
    offset = 0xF50;
    gParticle2PaletteBase = loaded;
    gNumParticles = 0;
    gParticleList = 0;
    gParticleFree = pool;
    do {
        ((Particle *)((u8 *)gParticlePool + offset))->next = next;
        offset -= 0x28;
        next--;
    } while (offset >= 0);
    gParticlePool[99].next = 0;
}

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
        HudDrawTime(gRaceTime.minutes, gRaceTime.seconds, gRaceTime.hundredths, 0);
    } else {
        HudDrawTime(gFinishTime.minutes, gFinishTime.seconds, gFinishTime.hundredths, 0);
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
            SoundUpdateEngine(i & 0xFF, (gEngineSoundVolume + b) & 0xFF, gEngineSoundUnusedByte, player);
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
    gHudResetUnused3[0] = 0;
    gHudResetUnused3[1] = 0;
    gHudResetUnused3[2] = 0;
    gFrontScrubSum = 0;
    gHudResetUnused2 = 0;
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
            SoundUpdateEngine(pitch & 0xFF, (gEngineSoundVolume + b) & 0xFF, gEngineSoundUnusedByte, player);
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
    gHudResetUnused3[0] = 0;
    gHudResetUnused3[1] = 0;
    gHudResetUnused3[2] = 0;
    gTextPalette = 0;
    gFrontScrubSum = 0;
    gHudResetUnused2 = 0;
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

/* Blit the fixed rectangle 228..284 x 21..74 (mode 0x2000: untextured, translucent dark; the HUD panel behind a gauge). */
void HudDrawSpeedoPanel(void)
{
    DrawBlit *blit = &gBlitCmd;

    blit->flags = 0x2000;
    gBlitCmd.palette = 0;
    gBlitCmd.texture = 0;
    gBlitCmd.x0 = 228;
    gBlitCmd.x1 = 284;
    gBlitCmd.x2 = 284;
    gBlitCmd.x3 = 228;
    gBlitCmd.y0 = 21;
    gBlitCmd.y1 = 21;
    gBlitCmd.y2 = 74;
    gBlitCmd.y3 = 74;
    gBlitCmd.st[0] = 0;
    gBlitCmd.st[1] = 0;
    gBlitCmd.st[2] = 0;
    gBlitCmd.st[3] = 0;
    GfxDrawSprite(blit);
}

/* Blit the rectangle 24..134 x (y + 72)..(y + 122) (mode 0x2000: untextured, translucent dark; the HUD panel behind a gauge). */
void HudDrawTimePanel(s32 y)
{
    DrawBlit *blit = &gBlitCmd;

    blit->flags = 0x2000;
    gBlitCmd.palette = 0;
    gBlitCmd.texture = 0;
    gBlitCmd.x0 = 24;
    gBlitCmd.x1 = 134;
    gBlitCmd.x2 = 134;
    gBlitCmd.x3 = 24;
    gBlitCmd.y0 = y + 72;
    gBlitCmd.y1 = y + 72;
    gBlitCmd.y2 = y + 122;
    gBlitCmd.y3 = y + 122;
    gBlitCmd.st[0] = 0;
    gBlitCmd.st[1] = 0;
    gBlitCmd.st[2] = 0;
    gBlitCmd.st[3] = 0;
    GfxDrawSprite(blit);
}

/* Blit the quad 437/500/500/402 x (y + 290)/(y + 270)/(y + 370)/(y + 370) (mode 0x2000: untextured, translucent dark; the HUD panel behind a gauge). */
void HudDrawTachPanel(s32 y)
{
    DrawBlit *blit = &gBlitCmd;

    blit->flags = 0x2000;
    gBlitCmd.palette = 0;
    gBlitCmd.texture = 0;
    gBlitCmd.x0 = 437;
    gBlitCmd.x1 = 500;
    gBlitCmd.x2 = 500;
    gBlitCmd.x3 = 402;
    gBlitCmd.y0 = y + 290;
    gBlitCmd.y1 = y + 270;
    gBlitCmd.y2 = y + 370;
    gBlitCmd.y3 = y + 370;
    gBlitCmd.st[0] = 0;
    gBlitCmd.st[1] = 0;
    gBlitCmd.st[2] = 0;
    gBlitCmd.st[3] = 0;
    GfxDrawSprite(blit);
}

/* Draws a three-field number (first, then second and third with leading zeros)
   from the digit sheet at gDigitPaletteBase + offset * 2. */
void HudDrawTime(u16 first, u16 second, u16 third, u32 offset)
{
    HudDrawNumberSized(first, gTextX, gTextY, gDigitPaletteBase + offset * 2, gDigitImageBase, 20);
    HudDrawSpriteSized(gTextX, gTextY, 6, 18, &gHudGlyphSprites[37], gDigitPaletteBase + offset * 2, gDigitImageBase);
    if (second < 10) {
        HudDrawNumberSized(0, gTextX, gTextY, gDigitPaletteBase + offset * 2, gDigitImageBase, 20);
    }
    HudDrawNumberSized(second, gTextX, gTextY, gDigitPaletteBase + offset * 2, gDigitImageBase, 20);
    HudDrawSpriteSized(gTextX, gTextY, 4, 18, &gHudGlyphSprites[36], gDigitPaletteBase + offset * 2, gDigitImageBase);
    if (third < 10) {
        HudDrawNumberSized(0, gTextX, gTextY, gDigitPaletteBase + offset * 2, gDigitImageBase, 20);
    }
    HudDrawNumberSized(third, gTextX, gTextY, gDigitPaletteBase + offset * 2, gDigitImageBase, 20);
    HudDrawSpriteSized(gTextX, gTextY, 12, 18, &gHudGlyphSprites[38], gDigitPaletteBase + offset * 2, gDigitImageBase);
}

/* Draw the progress strip: a background box, then one marker per racer
   placed by its progress relative to `self` (within 16384 ahead or 32768
   behind, scaled differently each way) and its road position difference.
   Racers flagged 2 get a fixed marker; human racers (flag 1) are drawn with
   TextDrawChar as character 52 - slot, the others as small boxes. */
void HudDrawProgressStrip(DrawSprite *unused, Racer *self)
{
    s32 i;
    s32 delta;
    s32 x;
    Racer *other;

    TextSetFont(1);
    gBlitCmd.palette = 0;
    gTextFlags |= 0xC;
    gTextScale = 0.6875f;
    HudFillRect(0, 16, 256, 64, 128);
    gBlitCmd.palette = gHudPaletteBase + 288;
    for (i = 0; i < gNumRacers; i++) {
        other = &gRacers[i];
        if (other->flags & 2) {
            HudFillRect(8, 45, 295, 6, 6);
            continue;
        }
        delta = other->progress - self->progress;
        if (delta >= 0) {
            if (delta > 16384) {
                continue;
            }
            delta = (float)delta * -0.00238037109f;
        } else {
            if (delta < -32768) {
                continue;
            }
            delta = (float)delta * -0.00253295898f;
        }
        x = (s32)((other->roadPos - self->roadPos) * 29.0f) + 48;
        delta += 298;
        if (other->flags & 1) {
            TextDrawChar(x, delta, 52 - other->slot);
        } else {
            HudFillRect(13, x - 3, delta - 3, 6, 6);
        }
    }
    TextSetFont(0);
}

/* Blit a solid rectangle (flags 0 selects mode 0x2000). */
void HudFillRect(s32 flags, s32 x, s32 y, s32 width, s32 height)
{
    DrawBlit *blit = &gBlitCmd;

    blit->flags = flags;
    if (!flags) blit->flags = 0x2000;
    gBlitCmd.x2 = x + width;
    gBlitCmd.x1 = x + width;
    gBlitCmd.x3 = x;
    gBlitCmd.x0 = x;
    gBlitCmd.y1 = y;
    gBlitCmd.y0 = y;
    gBlitCmd.y3 = y + height;
    gBlitCmd.y2 = y + height;
    GfxDrawSprite(blit);
}

/* Draw a rotated needle sprite: interpolate centre and angle between key
   keyIndex and keyIndex + 1 by blend, rotate the four corners (-11..2,
   -5..5) and blit, dy pixels lower. */
void HudDrawTachNeedle(s32 keyIndex, float blend, s32 dy)
{
    HudNeedleKey *key = &gTachNeedleKeys[keyIndex];
    float cosA, sinA;
    float cx, cy;
    float x0, y0, x1, y1, x2, y2, x3, y3;

    cx = (key->x + 402) + blend * (key[1].x - key->x) + 0.5f;
    cy = (key->y + 265) + blend * (key[1].y - key->y) + 0.5f;
    sinA = AngleSinCosLerp((key->angle + blend * (key[1].angle - key->angle)) * 11930465.0f, &cosA);
    x0 = cx + (cosA * -11.0f + sinA * 5.0f);
    y0 = cy - (sinA * 11.0f + cosA * 5.0f);
    x1 = cx + (cosA * 2.0f + sinA * 5.0f);
    y1 = cy - (sinA * -2.0f + cosA * 5.0f);
    x2 = cx + (cosA * 2.0f - sinA * 5.0f);
    y2 = cy - (sinA * -2.0f - cosA * 5.0f);
    x3 = cx + (cosA * -11.0f - sinA * 5.0f);
    y3 = cy - (sinA * 11.0f - cosA * 5.0f);
    gBlitCmd.flags = 0x300;
    gBlitCmd.st[0] = 0xA8;
    gBlitCmd.st[1] = 0xB5;
    gBlitCmd.st[2] = 0xAB5;
    gBlitCmd.st[3] = 0xAA8;
    gBlitCmd.palette = gHudPaletteBase + 0x60;
    gBlitCmd.texture = gHudImageBase + 0x7800;
    gBlitCmd.x0 = x0;
    gBlitCmd.x1 = x1;
    gBlitCmd.x2 = x2;
    gBlitCmd.x3 = x3;
    gBlitCmd.y0 = (s32)y0 + dy;
    gBlitCmd.y1 = (s32)y1 + dy;
    gBlitCmd.y2 = (s32)y2 + dy;
    gBlitCmd.y3 = (s32)y3 + dy;
    GfxDrawSprite(&gBlitCmd);
}

/* Draw place as a number, then its ordinal suffix sprite (st/nd/rd, "th"
   for 10-20 and the rest) one position to the right. */
void HudDrawPlace(s32 place, s32 x, s32 y, s32 paletteBase, s32 imageBase, s32 bank)
{
    HudDrawNumber(place, x, y, paletteBase, imageBase, bank);
    x = ++gTextX;
    if (place > 100) {
        place -= (s32)(place * 0.01f + 0.001f) * 100;
    }
    if ((u32)(place - 10) < 11) {
        HudDrawSprite(&gHudGlyphSprites[3], x, y, paletteBase, imageBase);
        return;
    }
    place -= (s32)(place * 0.1f + 0.0100000007f) * 10;
    if (place != 0 && place < 4) {
        HudDrawSprite(&gHudGlyphSprites[gOrdinalSuffixSprite[place]], x, y, paletteBase, imageBase);
        return;
    }
    HudDrawSprite(&gHudGlyphSprites[3], x, y, paletteBase, imageBase);
}

/* Draw value (negative as 0) in decimal with the HUD glyph sprites of glyph
 * bank `bank` (gGlyphMap) at (x, y), centred on x when text flag 4 is set. */
void HudDrawNumber(s32 value, u32 x, u32 y, u32 paletteBase, u32 imageBase, s32 bank)
{
    char *cursor = &gTextNumBuf[15];
    s32 width = 0;
    if (value < 0) value = 0;
    *cursor = 0;
    if (!value) {
        *--cursor = '0';
        width = gHudGlyphSprites[gGlyphMap[bank + '0']].width;
    } else {
        float tenth;
        float bias;
        tenth = 0.1f;
        bias = 0.01f;
        do {
            s32 quotient = (s32)((float)value * tenth + bias);
            s32 digit = (u32)value - (u32)quotient * 10;
            *--cursor = digit + '0';
            width += gHudGlyphSprites[gGlyphMap[digit + bank + '0']].width;
            value = quotient;
        } while (value);
    }
    {
        u32 flags = gTextFlags;
        gTextX = x;
        if (flags & 4) gTextX = x - (width >> 1);
    }
    {
      signed char ch = *cursor;
      if (ch) {
        signed char *map = bank + gGlyphMap;
        do {
            s32 glyph = map[ch];
            cursor++;
            HudDrawSprite(&gHudGlyphSprites[glyph], gTextX, y, paletteBase, imageBase);
            ch = *cursor;
        } while (ch);
      }
    }
}

/* Draw `value` (negative values as 0) in decimal with the digit glyphs of
   `font` at (x, y), centred on x when text flag 4 is set. */
void HudDrawNumberSized(s32 value, s32 x, s32 y, s32 paletteBase, s32 imageBase, s32 font)
{
    char *cursor = &gTextBuf[39];
    s32 width = 0;
    s32 quotient;
    s32 digit;
    char digitChar;

    if (value < 0) {
        value = 0;
    }
    *cursor = 0;
    if (value == 0) {
        *--cursor = '0';
        width = gHudGlyphSprites[gSizedDigitSprites[font]].width;
    } else {
        do {
            quotient = (s32)((float)value * 0.1f + 0.01f);
            digit = value - quotient * 10;
            *--cursor = digit + '0';
            width += gHudGlyphSprites[gSizedDigitSprites[digit + font]].width;
            value = quotient;
        } while (value != 0);
    }
    gTextX = x;
    if (gTextFlags & 4) {
        gTextX = x - (width >> 1);
    }
    while (*cursor != 0) {
        digitChar = *cursor;
        HudDrawSpriteSized(gTextX, y, gDigitSizes[(digitChar - '0') << 1], gDigitSizes[((digitChar - '0') << 1) + 1],
                      &gHudGlyphSprites[gSizedDigitSprites[digitChar - '0' + font]], paletteBase, imageBase);
        cursor++;
    }
}

/* Blit a sprite into the rectangle at (x, y) of the given size. */
void HudDrawSpriteSized(s32 x, s32 y, s32 width, s32 height, DrawSprite *sprite,
                   s32 palBase, s32 imageBase)
{
    DrawBlit *blit;
    s32 right;
    s32 bottom;
    s32 mode = gHudBlitMode;
    s32 flags;
    s32 row;

    right = x + width;
    flags = sprite->flags;
    blit = &gBlitCmd;
    bottom = y + height;
    gTextX = right;
    blit->flags = flags | 0x200;
    if (mode) blit->flags = flags | 0x2200;
    gBlitCmd.palette = palBase + sprite->palette * 2;
    row = sprite->row;
    gBlitCmd.x0 = x;
    gBlitCmd.y0 = y;
    gBlitCmd.x1 = right;
    gBlitCmd.y1 = y;
    gBlitCmd.x2 = right;
    gBlitCmd.y2 = bottom;
    gBlitCmd.x3 = x;
    gBlitCmd.y3 = bottom;
    gBlitCmd.texture = imageBase + row * 128;
    gBlitCmd.st[0] = sprite->s;
    gBlitCmd.st[1] = sprite->s + sprite->width - 1;
    gBlitCmd.st[2] = ((sprite->height - 1) << 8) | (sprite->s + sprite->width - 1);
    gBlitCmd.st[3] = ((sprite->height - 1) << 8) | sprite->s;
    GfxDrawSprite(blit);
    gTextX++;
}

/* Blit HUD sprite descriptor (flags, palette, width, height, s, row) at (x,
 * y) with gBlitCmd, palette and image from the given bases; the text cursor
 * ends one past the right edge. flags and st[3] go through a non-volatile
 * view of gBlitCmd (command), as retail schedules them. */
void HudDrawSprite(volatile DrawSprite *descriptor, u32 x, u32 y, u32 paletteBase, u32 imageBase)
{
    DrawBlit *command;
    u32 width = descriptor->width;
    u32 flags = descriptor->flags;
    u32 mode = gHudBlitMode;
    u32 right;
    command = (DrawBlit *)&gBlitCmd;
    gTextY = y;
    right = x + width;
    gTextX = right;
    command->flags = flags | 0x200;
    if (mode) command->flags = flags | 0x2200;
    gBlitCmd.palette = paletteBase + descriptor->palette * 2;
    {
        u32 row = descriptor->row;
        u32 last = right - 1;
        gBlitCmd.x3 = x; gBlitCmd.x0 = x;
        gBlitCmd.y1 = y; gBlitCmd.y0 = y;
        gBlitCmd.x2 = last; gBlitCmd.x1 = last;
        gBlitCmd.texture = imageBase + row * 128;
    }
    {
        u32 bottom = y + descriptor->height - 1;
        gBlitCmd.y3 = bottom; gBlitCmd.y2 = bottom;
    }
    gBlitCmd.st[0] = descriptor->s;
    gBlitCmd.st[1] = descriptor->s + descriptor->width - 1;
    {
        u32 height = descriptor->height;
        u32 u = descriptor->s;
        u32 texWidth = descriptor->width;
        gBlitCmd.st[2] = ((height - 1) << 8) | (u + texWidth - 1);
    }
    {
        u32 height = descriptor->height;
        u32 u = descriptor->s;
        command->st[3] = ((height - 1) << 8) | u;
    }
    GfxDrawSprite(command);
    gTextX++;
}

/* Centre sprite id at 256x200 scaled by scale and fill the blit
   descriptor at gBlitCmd. It must be a struct:
   in-struct stores keep the sprite-table reloads in retail order. */
void HudDrawCentredSprite(s32 id, float scale)
{
    DrawSprite *sprite = &gHudSprites[gCountdownSpriteIds[id]];
    float scaledWidth = scale * sprite->width;
    float scaledHeight = scale * sprite->height;
    s32 left, top, right, bottom;

    gBlitCmd.flags = sprite->flags | 0x200;
    gBlitCmd.palette = gHudPaletteBase + sprite->palette * 2;
    left = 256.0f - scaledWidth * 0.5f;
    gBlitCmd.texture = gHudImageBase + (sprite->row << 7);
    top = 200.0f - scaledHeight * 0.5f;
    gBlitCmd.x0 = left;
    gBlitCmd.x3 = left;
    gBlitCmd.y0 = top;
    gBlitCmd.y1 = top;
    right = left + scaledWidth - 1.0f;
    gBlitCmd.x1 = right;
    gBlitCmd.x2 = right;
    bottom = top + scaledHeight - 1.0f;
    gBlitCmd.y2 = bottom;
    gBlitCmd.y3 = bottom;
    gBlitCmd.st[0] = sprite->s;
    gBlitCmd.st[1] = sprite->s + sprite->width - 1;
    gBlitCmd.st[2] = ((sprite->height - 1) << 8) | (sprite->s + sprite->width - 1);
    gTextX = left;
    gTextY = top;
    gBlitCmd.st[3] = ((sprite->height - 1) << 8) | sprite->s;
    GfxDrawSprite(&gBlitCmd);
}

/* Blink a HUD sprite (gHudSpriteBlink = gHudSprites[13]) at (x, y):
 * gHudBlinkTimer counts down by gFrameTicks, drawn while positive, re-armed
 * to 20 below -10. */
void HudBlinkSprite(u32 x, u32 y)
{
    s32 counter = (u32)gHudBlinkTimer - (u32)gFrameTicks;
    gHudBlinkTimer = counter;
    if (counter > 0)
        HudDrawSprite((DrawSprite *)gHudSpriteBlink, x, y, gHudPaletteBase, gHudImageBase); /* a sprite record */
    else if (counter < -10) gHudBlinkTimer = 20;
}

/* Draw an unsigned number, then its ordinal suffix at half scale. */
void TextDrawOrdinal(s32 x, s32 y, u32 n)
{
    float saved;

    TextDrawInt(x, y, n);
    saved = gTextScale;
    gTextScale = saved * 0.5f;
    if (n > 100) {
        n -= (s32)((float)n * 0.01f + 0.001f) * 100;
    }
    if (n - 10 >= 11) {
        n -= (s32)((float)n * 0.1f + 0.0100000007f) * 10;
        if (n != 0 && n < 4) {
            TextDraw(gTextX, gTextY, gOrdinalSuffixes[n]);
            gTextScale = saved;
            return;
        }
    }
    TextDraw(gTextX, gTextY, gTextOrdinalTh);
    gTextScale = saved;
}

/* Start one RacerSurfaceSoundTask per player (player set, timer to vol2
 * cleared: retail loops over the seven words after player). The two 255
 * stores go to the calling task's vol1 and vol2, not the new tasks'. */
void SurfaceSoundStart(void)
{
    s32 i;
    for (i = 0; i < gNumPlayers; i++) {
        SurfaceSoundCtx *task = TaskCreate(RacerSurfaceSoundTask, 0xC00);
        s32 j;
        task->player = i;
        for (j = 1; j < 8; j++) (&task->player)[j] = 0;
    }
    TASK_CTX(SurfaceSoundCtx)->vol1 = 255;
    TASK_CTX(SurfaceSoundCtx)->vol2 = 255;
}

/* Per-player surface sound task: tracks the air-time bonus, picks the
   loudest-priority rear and front wheel surfaces, then chooses a slide/
   brake/skid sound (voice 1, kept 10 ticks after it stops) and a rolling
   surface sound (voice 2), restarting or re-volumeing them as they change.
   Each surface-priority pair is read into priorityA/priorityB on its own
   lines: that keeps the first pair's table loads in symbol+offset form and
   puts the table base in a register for the second pair, as in retail.
   otherSurface holds the second surface of each pair, and the wheel-flag
   masks are built two-address. Retail's 'rollVolume = -slideVolume' bug is
   reproduced deliberately. */

void RacerSurfaceSoundTask(void)
{
    s32 i = TASK_CTX(RacerSurfaceSoundCtx)->player;
    Racer *racer = &gRacers[gPlayerRacers[i]];
    s32 slideSound = 0;
    s32 rollSound = 0;
    float slideVolume;
    float rollVolume;
    s32 rear;
    s32 front;
    u32 frontFlags;
    u32 rearFlags;
    float yawSlip;
    s32 priorityA;
    s32 otherSurface;
    s32 priorityB;

    if (gGameMode != 4) {
        if (!(racer->flags & 0x20)) {
            if (racer->vel.y >= 0.0f) {
                if (racer->airTime > gAirTimeRecord) {
                    gAirTimeBonus += racer->airTime - gAirTimeRecord;
                    gAirTimeRecord = racer->airTime;
                }
            } else if (gAirTimeBonus != 0) {
                if (RandUpToA(20) < gAirTimeBonus) {
                    gAnnouncerEvents |= 8;
                }
                gAirTimeBonus = 0;
            }
        }
        rear = racer->wheel[2].surface;
        otherSurface = racer->wheel[3].surface;
        priorityA = gSurfaceSoundPriority[rear];
        priorityB = gSurfaceSoundPriority[otherSurface];
        if (priorityA < priorityB) {
            rear = otherSurface;
        }
        front = racer->wheel[0].surface;
        otherSurface = racer->wheel[1].surface;
        priorityA = gSurfaceSoundPriority[front];
        priorityB = gSurfaceSoundPriority[otherSurface];
        if (priorityA < priorityB) {
            front = otherSurface;
        }
        frontFlags = racer->wheel[0].flags;
        frontFlags |= racer->wheel[1].flags;
        rearFlags = racer->wheel[2].flags;
        rearFlags |= racer->wheel[3].flags;
        if (racer->nitroTimer >= 91) {
            rearFlags |= 0x10;
        }
        if (!(racer->groundedWheels & 0xC)) {
            rearFlags &= ~0x3C;
        }
        if (!(racer->groundedWheels & 3)) {
            frontFlags &= ~0x3C;
        }
        if (racer->speed > 7.82222223f && !(racer->flags & 8)) {
            if (racer->groundedWheels != 0) {
                if (rear == 6 || front == 6) {
                    rollVolume = (racer->speed * 0.0036525426f + 1.0f) * 0.5f;
                    rollSound = 897;
                }
                if (rear == 2 || front == 2) {
                    rollVolume = (racer->speed * 0.0036525426f + 1.0f) * 0.5f;
                    rollSound = 933;
                }
                if (!((rearFlags | frontFlags) & 0x10)) {
                    if (gSurfaceLooseFlags[rear] != 0) {
                        rollVolume = (racer->speed * 0.0036525426f + 1.0f) * 0.5f;
                        rollSound = gSurfaceRollSounds[rear];
                    } else if (gSurfaceLooseFlags[front] != 0) {
                        rollVolume = (racer->speed * 0.0036525426f + 1.0f) * 0.5f;
                        rollSound = gSurfaceRollSounds[front];
                    }
                }
            }
            if (gTrackSections[racer->section].flags & 2) {
                rollVolume = (racer->speed * 0.0036525426f + 1.0f) * 0.5f;
                rollSound = 915;
                if (racer->groundedWheels == 0) {
                    rollVolume *= 0.5f;
                }
            }
        }
        if (racer->gear == -1 && racer->groundedWheels != 0) {
            rollSound = 951;
            rollVolume = 1.0f;
        }
        if ((frontFlags & 0x3C) || (rearFlags & 0x3C)) {
            if (racer->forwardSpeed > 0.782222211f) {
                if (rearFlags & 0x10) {
                    slideSound = gSurfaceRearSlipSounds[rear];
                    slideVolume = 1.0f;
                }
                if (frontFlags & 4) {
                    slideVolume = racer->speed * 0.0036525426f + 0.5f;
                    slideSound = gSurfaceSlideSounds[front];
                    if (slideVolume > 1.0f) {
                        slideVolume = 1.0f;
                    }
                }
                if (rearFlags & 4) {
                    slideVolume = racer->speed * 0.0036525426f + 0.5f;
                    slideSound = gSurfaceSlideSounds[rear];
                    if (slideVolume > 1.0f) {
                        slideVolume = 1.0f;
                    }
                }
            }
        }
        if (racer->brake > 0.850000024f) {
            if (racer->longAccel < -0.0109999999f) {
                slideSound = gSurfaceBrakeSounds[rear];
                slideVolume = 1.0f;
            }
        }
        if ((rearFlags & 0x3C) && (frontFlags & 0x3C)) {
            yawSlip = racer->angle[1] - racer->heading;
            if (yawSlip < 0.0f ? -yawSlip > 536870912.0f : yawSlip > 536870912.0f) {
                slideVolume = racer->speed * 0.5f * 0.0036525426f + 0.5f;
                slideSound = 75;
            }
        }
        if ((TASK_CTX(RacerSurfaceSoundCtx)->timer -= gFrameTicks) < 0) {
            TASK_CTX(RacerSurfaceSoundCtx)->timer = 0;
        }
    }
    if (slideSound != 0) {
        if (slideSound != TASK_CTX(RacerSurfaceSoundCtx)->id1) {
            if (TASK_CTX(RacerSurfaceSoundCtx)->voice1 != 0 && TASK_CTX(RacerSurfaceSoundCtx)->id1 == gSoundSlotsPtr[TASK_CTX(RacerSurfaceSoundCtx)->voice1].id) {
                SoundStopSlot(TASK_CTX(RacerSurfaceSoundCtx)->voice1);
            }
            TASK_CTX(RacerSurfaceSoundCtx)->voice1 = SoundPlayForPlayer(slideSound, i);
        }
        if (TASK_CTX(RacerSurfaceSoundCtx)->voice1 != 0) {
            TASK_CTX(RacerSurfaceSoundCtx)->id1 = gSoundSlotsPtr[TASK_CTX(RacerSurfaceSoundCtx)->voice1].id;
        } else {
            TASK_CTX(RacerSurfaceSoundCtx)->id1 = 0;
        }
        if (slideSound == TASK_CTX(RacerSurfaceSoundCtx)->id1) {
            TASK_CTX(RacerSurfaceSoundCtx)->timer = 10;
            if (slideVolume < 0.0f) {
                slideVolume = -slideVolume;
            }
            if (slideVolume > 1.0f) {
                slideVolume = 1.0f;
            }
            TASK_CTX(RacerSurfaceSoundCtx)->vol1 = slideVolume * 128.0f + 64.0f;
            SoundSetVolume(TASK_CTX(RacerSurfaceSoundCtx)->voice1, TASK_CTX(RacerSurfaceSoundCtx)->vol1);
        } else {
            TASK_CTX(RacerSurfaceSoundCtx)->voice1 = 0;
            TASK_CTX(RacerSurfaceSoundCtx)->id1 = 0;
            TASK_CTX(RacerSurfaceSoundCtx)->vol1 = 255;
        }
    } else if (TASK_CTX(RacerSurfaceSoundCtx)->voice1 != 0 && TASK_CTX(RacerSurfaceSoundCtx)->timer == 0) {
        if (TASK_CTX(RacerSurfaceSoundCtx)->id1 == gSoundSlotsPtr[TASK_CTX(RacerSurfaceSoundCtx)->voice1].id) {
            SoundStopSlot(TASK_CTX(RacerSurfaceSoundCtx)->voice1);
        }
        TASK_CTX(RacerSurfaceSoundCtx)->voice1 = 0;
        TASK_CTX(RacerSurfaceSoundCtx)->id1 = 0;
        TASK_CTX(RacerSurfaceSoundCtx)->vol1 = 255;
    }
    if (rollSound != 0) {
        if (rollSound != TASK_CTX(RacerSurfaceSoundCtx)->id2) {
            if (TASK_CTX(RacerSurfaceSoundCtx)->voice2 != 0 && TASK_CTX(RacerSurfaceSoundCtx)->id2 == gSoundSlotsPtr[TASK_CTX(RacerSurfaceSoundCtx)->voice2].id) {
                SoundStopSlot(TASK_CTX(RacerSurfaceSoundCtx)->voice2);
            }
            TASK_CTX(RacerSurfaceSoundCtx)->voice2 = SoundPlayInOwnSlot(rollSound);
        }
        if (TASK_CTX(RacerSurfaceSoundCtx)->voice2 != 0) {
            TASK_CTX(RacerSurfaceSoundCtx)->id2 = gSoundSlotsPtr[TASK_CTX(RacerSurfaceSoundCtx)->voice2].id;
        } else {
            TASK_CTX(RacerSurfaceSoundCtx)->id2 = 0;
        }
        if (rollSound == TASK_CTX(RacerSurfaceSoundCtx)->id2) {
            if (rollVolume < 0.0f) {
                rollVolume = -slideVolume; /* sic: retail negates slideVolume here */
            }
            if (rollVolume > 1.0f) {
                rollVolume = 1.0f;
            }
            TASK_CTX(RacerSurfaceSoundCtx)->vol2 = rollVolume * 128.0f + 127.0f;
            SoundSetVolume(TASK_CTX(RacerSurfaceSoundCtx)->voice2, TASK_CTX(RacerSurfaceSoundCtx)->vol2);
        } else {
            TASK_CTX(RacerSurfaceSoundCtx)->voice2 = 0;
            TASK_CTX(RacerSurfaceSoundCtx)->id2 = 0;
            TASK_CTX(RacerSurfaceSoundCtx)->vol2 = 255;
        }
    } else if (TASK_CTX(RacerSurfaceSoundCtx)->voice2 != 0) {
        if (TASK_CTX(RacerSurfaceSoundCtx)->id2 == gSoundSlotsPtr[TASK_CTX(RacerSurfaceSoundCtx)->voice2].id) {
            SoundStopSlot(TASK_CTX(RacerSurfaceSoundCtx)->voice2);
        }
        TASK_CTX(RacerSurfaceSoundCtx)->voice2 = 0;
        TASK_CTX(RacerSurfaceSoundCtx)->id2 = 0;
        TASK_CTX(RacerSurfaceSoundCtx)->vol2 = 255;
    }
    TaskSetNext(TASK_CTX(RacerSurfaceSoundCtx)->callback, 1);
}

/* Successful creation returns the variant table, not the allocated object. */
u32 *ParticleSpawnSurface(Racer *racer, u32 slot)
{
    RacerWheel *wheel = &racer->wheel[slot];
    RacerBody *owner;
    u32 *variants;
    ParticleSprite *object;

    if (!(wheel->flags & 0xC0000000)) {
        return 0;
    }
    owner = racer->body;
    if ((racer->flags & 2) && wheel->surface == 9) {
        if (!ParticleSpawnTemplate(racer, owner, slot, gSurface9TemplateA)) {
            return 0;
        }
        if (!ParticleSpawnTemplate(racer, owner, slot, gSurface9TemplateB)) {
            return 0;
        }
    }
    if ((s32)gNumParticles >= 90) {
        return 0;
    }
    variants = gSurfaceParticleTemplates[wheel->surface];
    if (variants) {
        object = ObjAlloc((u32 *)variants[gObjSerial & 3]); /* the table holds template addresses */
        if (object) {
            ParticleInitWheel(object, racer, owner, slot, gSurfaceParticleFlags[wheel->surface]);
        } else {
            variants = 0;
        }
    }
    return variants;
}

/* If the racer's wheel `slot` has either top flag bit set and fewer than 90
 * particles exist, spawn one of four random particle templates there
 * (ParticleInitWheelAlt). The wheel is addressed as racer->wheel + slot:
 * retail adds the scaled index first, which racer->wheel[slot] reverses. */
void ParticleSpawnRandom(Racer *racer, s32 slot)
{
    if ((racer->wheel + slot)->flags & 0xC0000000) {
        RacerBody *owner = racer->body;
        if (gNumParticles < 90) {
            s32 choice = RandUpToA(4);
            ParticleSprite *created;
            if (choice >= 4) choice = 3;
            {
                u32 *template = gRandomParticleTemplates[choice];
                created = ObjAlloc(template);
            }
            if (created) ParticleInitWheelAlt(created, racer, owner, slot, 32);
        }
    }
}

/* Spawn a particle from template at the racer's wheel `slot`
 * (ParticleInitWheel), unless 90 particles already exist. Returns it or 0. */
ParticleSprite *ParticleSpawnTemplate(Racer *racer, RacerBody *owner, s32 slot, u32 *template)
{
    ParticleSprite *created;
    if (gNumParticles >= 90) return 0;
    created = ObjAlloc(template);
    if (created) ParticleInitWheel(created, racer, owner, slot, 1);
    return created;
}

/* Take a link from the free list, push it on the active list for object,
   stamp the object with the next serial and inherit fields from owner. */
Particle *ParticleAlloc(ParticleSprite *object, SceneObject *owner, u32 flags)
{
    Particle *link = gParticleFree;
    Particle *head = gParticleList;
    Particle *next = link->next;

    gNumParticles++;
    link->next = head;
    link->sprite = object;
    gParticleList = link;
    object->tag = (gObjSerial++ << 16) | 0x1000 | flags;
    object->angle[0] = 0;
    object->angle[2] = 0;
    gParticleFree = next;
    object->anim = AnimStart((SceneObject *)object, (s32 *)object->model); /* the sprite has the object head; model is its script */
    object->owner = owner;
    object->viewDepth[0] = owner->viewDepth[0];
    object->viewDepth[1] = owner->viewDepth[1];
    return link;
}

/* Set up a wheel particle: bind it to the surface's particle palette and the
 * particle image, attach it to the owner's wheel slot (or link it free when
 * the owner has gParticleDetachFlag), and give it a velocity along the
 * racer's heading (scaled by -10.56 or -28.8, lift 0 / 5.94 / 9.68 by sprite
 * flags 1 / 2 / neither). */
Particle *ParticleInitWheel(ParticleSprite *object, Racer *racer, RacerBody *owner, s32 slot, u32 flags)
{
    RacerWheel *wheel = &racer->wheel[slot];
    Particle *entry = ParticleAlloc(object, (SceneObject *)owner, flags);
    u32 mode;

    object->paletteTable = gParticlePaletteTable;
    {
        u32 index = wheel->surface;
        u32 image = gParticleImageBase;
        u32 palette = gParticlePaletteBase;
        u32 base = gSurfaceParticlePaletteOffs[index];

        object->imageBase = image;
        object->paletteBase = palette + base;
    }
    mode = gSurfaceParticleMode[wheel->surface];
    object->alpha = mode;
    if (mode != 255) {
        object->alpha = mode | 0x60000000;
    }
    entry->wheel = wheel;
    entry->x = 0;
    entry->y = 0;
    entry->z = 0;
    entry->age = 0;
    if (owner->flags & gParticleDetachFlag) {
        object->tag |= 4;
        ObjLink((SceneObject *)object); /* particles share the object header */
    } else {
        object->wheel = &owner->wheel[slot];
    }
    entry->vx = AngleSinCosLerp(racer->heading, &entry->vz);
    if (object->tag & 1) {
        entry->vx *= -10.56f;
        entry->vz *= -10.56f;
        entry->vy = 0;
    } else if (object->tag & 2) {
        entry->vx *= -28.8f;
        entry->vz *= -28.8f;
        entry->vy = 5.94f;
    } else {
        entry->vx *= -28.8f;
        entry->vz *= -28.8f;
        entry->vy = 9.68f;
    }
    return entry;
}

/* Alternate wheel particle setup: like ParticleInitWheel but with the second
 * particle sheet and its surface palette offsets, no mode word, and a flat
 * velocity of -28.8 along the racer's heading. */
Particle *ParticleInitWheelAlt(ParticleSprite *object, Racer *racer, RacerBody *owner, s32 slot, u32 flags)
{
    RacerWheel *wheel;
    Particle *entry;
    float sine;
    wheel = &racer->wheel[slot];
    entry = ParticleAlloc(object, (SceneObject *)owner, flags);
    object->paletteTable = (s32)gParticle2PaletteTable;
    {
        u32 index = wheel->surface;
        u32 image = gParticle2ImageBase;
        u32 palette = gParticle2PaletteBase;
        u32 offset = gSurfaceParticleAltPaletteOffs[index];
        object->imageBase = image;
        object->paletteBase = palette + offset;
    }
    entry->wheel = wheel;
    entry->x = 0; entry->y = 0; entry->z = 0; entry->age = 0;
    if (owner->flags & gParticleDetachFlag) {
        object->tag |= 4;
        ObjLink((SceneObject *)object); /* particles share the object header */
    } else {
        object->wheel = &owner->wheel[slot];
    }
    sine = AngleSinCosLerp(racer->heading, &entry->vz);
    entry->vy = 0;
    entry->vx = sine * -28.8f;
    entry->vz *= -28.8f;
    return entry;
}

/* Spawn a racer-hit particle (fewer than 100 particles) on the FX sheet,
 * linked free, with velocity (vx, vy + 9.68, vz). Returns it or 0. */
ParticleSprite *ParticleSpawnAt(RacerBody *owner, RacerVec3 *velocity)
{
    ParticleSprite *object;
    Particle *entry;
    ParticleSprite *result;
    if (gNumParticles < 100) {
        u32 *template = gRacerHitParticleTemplate;
        float bias, first, last;
        object = ObjAlloc(template);
        entry = ParticleAlloc(object, (SceneObject *)owner, 12);
        object->paletteTable = gFxSheetData;
        object->paletteBase = gFxPaletteBase;
        object->imageBase = gFxImageBase;
        ObjLink((SceneObject *)object); /* particles share the object header */
        first = velocity->x;
        bias = 9.68f;
        entry->vx = first;
        entry->vy = velocity->y + bias;
        last = velocity->z;
        result = object;
        entry->vz = last;
    } else result = 0;
    return result;
}

/* Empty the trucks' wheel sprite lists, then advance every live particle by the
   frame time and free the ones whose sprite animation finished or whose
   timers ran out. Retail shares one register between the slot counter and
   `kill`, and another between `slot` and the sprite's wheel; the source
   reuses those variables to reproduce that. */
void ParticleUpdateTask(void)
{
    float dt;
    s32 i;
    Particle *prev;
    Particle *particle;
    ParticleSprite *sprite;
    AnimState *anim;
    RacerWheel *base;
    BodyWheel *slot;
    s32 kill;
    Particle *freeHead;
    Particle *next;

    dt = gFrameTicks;
    for (i = 0; i < gNumRacers; i++) {
        slot = gRacers[i].body->wheel;
        for (kill = 3; kill >= 0; kill--) {
            slot->sprites = 0;
            slot++;
        }
    }
    prev = (Particle *)&gParticleList;
    while ((particle = prev->next) != 0) {
        sprite = particle->sprite;
        anim = sprite->anim;
        kill = 0;
        if (gNumPlayers == 1) {
            if (sprite->viewDepth[0] < 0 || !(sprite->owner->flags & gObjFlagActive)) {
                kill = 1;
            }
        } else if (sprite->viewDepth[0] < 0 && sprite->viewDepth[1] < 0) {
            kill = 2;
            if (particle->age == 1) {
                kill = 1;
            } else {
                particle->age++;
            }
        }
        if (anim->pc >= *anim->script - 1 || kill == 1) {
            if (sprite->tag & 4) {
                ObjFree((SceneObject *)sprite); /* sprites are 0x60-byte pool objects */
            } else {
                ObjRelease((SceneObject *)sprite);
            }
            next = particle->next;
            freeHead = gParticleFree;
            gParticleFree = particle;
            prev->next = next;
            particle->next = freeHead;
            gNumParticles--;
            continue;
        }
        if (kill == 0) {
            sprite->viewDepth[0] = -1;
            sprite->viewDepth[1] = -1;
            particle->age = 0;
        }
        if (!(sprite->tag & 8)) {
            base = particle->wheel;
            if (sprite->tag & 1) {
                particle->x += dt * (RandSignedA() * 4.8f);
                particle->z += dt * (RandSignedA() * 4.8f);
            } else if (!(sprite->tag & 0x20)) {
                particle->x += dt * (RandSignedA() * 1.6f);
                particle->z += dt * (RandSignedA() * 1.6f);
                if (sprite->tag & 2) {
                    particle->vy -= dt * 0.66f;
                } else {
                    particle->vy -= dt * 0.22000001f;
                    particle->y += dt * (RandSignedA() * 3.2f);
                }
            }
            particle->x += dt * particle->vx;
            particle->y += dt * particle->vy;
            particle->z += dt * particle->vz;
            sprite->pos.x = base->worldPos.x + particle->x;
            sprite->pos.y = base->worldPos.y + particle->y;
            sprite->pos.z = base->worldPos.z + particle->z;
        } else {
            if (!(sprite->tag & 0x10)) {
                particle->vy -= dt * 0.22000001f;
            }
            sprite->pos.x += dt * particle->vx;
            sprite->pos.y += dt * particle->vy;
            sprite->pos.z += dt * particle->vz;
        }
        prev = particle;
        if (!(sprite->tag & 4)) {
            slot = sprite->wheel; /* BodyWheel.sprites: the wheel's pending sprite list */
            sprite->next = (ParticleSprite *)slot->sprites;
            slot->sprites = (SceneObject *)sprite;
        }
    }
    TaskSetNext(gCurrentTask->callback, 1);
}

/* Create the marker object for slot (from template 3 - slot), attached to
   the source racer's body; positioned 64 units above the body's model
   reference height. */
void MarkerCreate(s32 slot, Racer *source)
{
    SceneObject *object = ObjAlloc((u32 *)gMarkerTemplatesPtr[3 - slot]); /* the table holds template addresses */

    if (object != 0) {
        SceneObject *owner;
        u16 serial;

        gMarkers[slot] = object;
        gMarkerRacers[slot] = source;
        owner = (SceneObject *)source->body;
        object->flags |= 0x4006;
        serial = gObjSerial;
        object->tag = (serial << 16) | 0x1000;
        object->pos.x = owner->pos.x;
        {
            float y = owner->pos.y + owner->model->max.y;

            y += 64.0f;
            object->pos.y = y;
        }
        object->pos.z = owner->pos.z;
        gObjSerial = serial + 1;
        object->angle[0] = 0;
        object->angle[2] = 0;
        object->paletteTable = (s32)gMarkerPaletteTable;
        object->paletteBase = gMarkerPaletteBase;
        object->imageBase = gMarkerImageBase;
        object->slot = (s32)owner;
        ObjAdd(object);
    }
}

#define ABS(x) ((x) < 0 ? -(x) : (x))

/* Marker task for the task's player: for each of the four markers, when
   its racer's body is no deeper than half the camera target's view depth
   and within 32000 progress of the player's racer, set flag 1 and place it
   in screen space by road position difference, fading with distance;
   otherwise set flag 4 and float it 64 above the racer's body. */
void MarkerUpdateTask(void)
{
    s32 player = TASK_CTX(PlayerTask)->player;
    s32 i;
    SceneObject *marker;
    Racer *racer;
    RacerBody *body;

    for (i = 0; i < 4; i++) {
        marker = gMarkers[i];
        if (marker == 0) {
            continue;
        }
        racer = gMarkerRacers[i];
        body = racer->body;
        if (!(body->viewDepth[player] > (gCameraTargets[player]->viewDepth[player] >> 1))
            && ABS(racer->progress - gRacers[gPlayerRacers[player]].progress) < 32000) {
            marker->flags = (marker->flags | 1) & ~4;
            marker->pos.z = ABS(gRacers[gPlayerRacers[player]].progress - racer->progress) * 3.12500015e-05f;
        } else {
            marker->flags = (marker->flags & ~1) | 4;
        }
        if (marker->flags & 4) {
            marker->pos.x = body->pos.x;
            marker->pos.y = body->pos.y + body->model->max.y + 64.0f;
            marker->pos.z = body->pos.z;
            marker->slot = (s32)body; /* a marker's slot word holds the body it floats over */
        } else {
            marker->pos.x = (racer->roadPos - gRacers[gPlayerRacers[player]].roadPos + 1.0f) * 256.0f;
            marker->pos.y = 384.0f;
            marker->pos.z = marker->pos.z * 0.85f + ABS(gRacers[gPlayerRacers[player]].progress - racer->progress) * 4.68750022e-06f;
            marker->slot = 0;
        }
    }
    TaskSetNext(TASK_CTX(PlayerTask)->callback, 1);
}

/* For each of the four objects in gMarkers (skipping empty slots and flag
   4), project the model's vertices to x/y (pos + scale * vertex, scale
   0.8 - 0.4 * z) into gXformVertsPtr, then send each triangle through
   gBlitCmd to the textured-quad renderer GfxDrawSprite (vertex walks the
   model vertices, then the projected ones). */
void MarkerDraw(void)
{
    s32 i;
    s32 j;
    SceneObject *marker;
    SceneModel *model;
    RacerVec3 *xformed;
    CollFace *face;
    float scale;
    DrawBlit *blit;
    float *vertex;

    for (i = 0; i < 4; i++) {
        marker = gMarkers[i];
        if (marker == 0 || (marker->flags & 4)) {
            continue;
        }
        scale = 0.8f - marker->pos.z * 0.4f;
        xformed = gXformVertsPtr;
        model = marker->model;
        vertex = (float *)model->verts;
        for (j = 0; j <= model->lastVert; j++) {
            xformed->x = marker->pos.x + scale * vertex[0];
            xformed->y = marker->pos.y - scale * vertex[1];
            vertex += 3;
            xformed++;
        }
        xformed = gXformVertsPtr;
        face = model->faces;
        blit = &gBlitCmd;
        for (j = 0; j <= model->lastFace; j++) {
            blit->flags = face->tex & gLow16Mask;
            vertex = &((float *)xformed)[face->vert[0] & gLow16Mask];
            blit->x0 = vertex[0];
            blit->y0 = vertex[1];
            vertex = &((float *)xformed)[FACE_HI(face->vert[0])];
            blit->x1 = vertex[0];
            blit->y1 = vertex[1];
            vertex = &((float *)xformed)[face->vert[1] & gLow16Mask];
            blit->x2 = vertex[0];
            blit->y2 = vertex[1];
            vertex = &((float *)xformed)[FACE_HI(face->vert[1])];
            blit->x3 = vertex[0];
            blit->y3 = vertex[1];
            blit->st[0] = face->uv01 & gLow16Mask;
            blit->st[1] = FACE_HI(face->uv01);
            blit->st[2] = face->uv23 & gLow16Mask;
            blit->st[3] = FACE_HI(face->uv23);
            blit->texture = marker->imageBase + face->normal;
            blit->palette = ((s32 *)marker->paletteTable)[FACE_HI(face->tex)] + marker->paletteBase;
            GfxDrawSprite(blit);
            face++;
        }
    }
}

/* Load track sprite `index`: unpack its sheet (palette and image
 * bases), take its sprite descriptor, reset the slide-in key and timer and
 * place it at (180, -154). */
void HudLoadTrackSprite(u32 index)
{
    gTrackSpriteSlot = index * 2;
    gTrackSpritePaletteBase = AssetDescUnpack(gTrackSpriteSheets[index], &gTrackSpriteImageBase);
    gTrackSpriteMode = 5;
    gTrackSpriteKey = 0;
    gTrackSpriteStep = 0;
    gTrackSpriteTimer = 10;
    gTrackSprite = gTrackSpriteDescs[index];
    gTrackSpriteX = 180.0f;
    gTrackSpriteY = -154.0f;
}

/* Slide the track sprite in: step through the eight gTrackSpriteSlideY keys
 * every 10 ticks, interpolating gTrackSpriteY, then draw it with
 * HudDrawSpriteScaled. */
void HudDrawTrackSprite(void)
{
    u32 index = gTrackSpriteKey;
    s32 remaining = gTrackSpriteTimer - gFrameTicks;

    if (index < 8) {
        float from;
        float scale;
        float to;

        if (remaining <= 0) {
            remaining += 10;
            index++;
        }
        from = gTrackSpriteSlideY[index];
        scale = (float)remaining * 0.1f;
        to = gTrackSpriteSlideY[index + 1];
        gTrackSpriteTimer = remaining;
        gTrackSpriteKey = index;
        from -= to;
        gTrackSpriteY = to + from * scale + 10.0f;
    }
    HudDrawSpriteScaled(gTrackSprite, 0.0f, 0.0f);
}

/* Sprite quad setup (472 bytes). Matching notes:
 * - The origin offsets are added to the x/y parameters in place at the top
 *   (`x += gTrackSpriteX; y += gTrackSpriteY;`) and `x -= scaledWidth * 0.05f` comes after
 *   the scale products: that sched1 order gives local-alloc retail's FP
 *   registers (scaledWidth f8, x f2, the 1.667 constant f2 before it).
 * - corner stores y0/y1, y2/y3, then x0/x3, x1/x2 (exact.py: x1 before x2).
 */

/* Queue `sprite` as a screen quad at (x, y) plus the gTrackSpriteX/Y
   origin, scaled 1.6 x 1.667 (x shifted left by 5% of the width), with
   texture coordinates from the sprite's s column and size (CI8: 256-byte rows). */
void HudDrawSpriteScaled(DrawSprite *sprite, float x, float y)
{
    float scaledWidth;
    float scaledHeight;
    s32 x0;
    s32 y0;
    s32 x1;
    s32 y1;
    s32 t;
    s32 s;
    s32 sRight;
    s32 width;
    s32 height;

    x += gTrackSpriteX;
    y += gTrackSpriteY;
    gBlitCmd.flags = sprite->flags | 0x4200;
    gBlitCmd.palette = gTrackSpritePaletteBase + sprite->palette * 2;
    gBlitCmd.texture = gTrackSpriteImageBase + (sprite->row << 8);
    scaledWidth = (float)sprite->width * 1.6f;
    scaledHeight = (float)sprite->height * 1.66666663f;
    x -= scaledWidth * 0.05f;
    y0 = (s32)y;
    gBlitCmd.y0 = y0;
    gBlitCmd.y1 = y0;
    y1 = y0 + (s32)scaledHeight - 1;
    gBlitCmd.y2 = y1;
    gBlitCmd.y3 = y1;
    x0 = (s32)x;
    x1 = x0 + (s32)scaledWidth - 1;
    gBlitCmd.x0 = x0;
    gBlitCmd.x3 = x0;
    gBlitCmd.x1 = x1;
    gBlitCmd.x2 = x1;
    width = sprite->width;
    s = sprite->s;
    height = sprite->height;
    gBlitCmd.st[0] = s;
    t = (s32)(float)(height - 1) << 8;
    gBlitCmd.st[3] = s | t;
    sRight = (s32)(float)(width - 1) + s;
    gBlitCmd.st[1] = sRight;
    gBlitCmd.st[2] = sRight | t;
    GfxDrawSprite(&gBlitCmd);
}
