/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 gCountdownScale,gCountdownSprite,gHudPaletteBase,gDigitPaletteBase,gLinkSession,gMarkerPaletteBase;
extern u32 gHudSheetDesc[],gHudImageBase[],gHudGlyphSheetDesc[],gDigitImageBase[],gMarkerSheetDesc[],gMarkerImageBase[];
extern u32 gMarkers[],gShiftSoundCooldown[],gPrevRpm[],gHudPrevThrottle[],gHudPrevGear[];
extern u32 gEngineSoundVolume,gEngineSoundUnused,gRaceHudActive,gHudRateTimer,gEngineVolCamBias;
extern u32 D_800D5324,gHudBlinkTimer,gAirTimeBonus,gAirTimeRecord,D_8015E634,gNitroBlinkTimer;
extern u32 gNitroIconFrame,gLeadLampTimer,gTachLevel,D_8006E774,gHudSpeed;
extern u16 gObjSerial;
extern u32 AssetDescUnpack(u32 *,u32 *);
extern void ParticleInit(void);
/* Race HUD init: unpack the HUD and digit sheets (and the marker sheet in
   link play), init the particles, and reset the HUD timers, counters,
   markers and object serial. */
void HudRaceInit(void)
{
    s32 i;
    gCountdownScale = 0;
    gCountdownSprite = 0;
    gHudPaletteBase = AssetDescUnpack(gHudSheetDesc, gHudImageBase);
    gDigitPaletteBase = AssetDescUnpack(gHudGlyphSheetDesc, gDigitImageBase);
    ParticleInit();
    if (gLinkSession) {
        gMarkerPaletteBase = AssetDescUnpack(gMarkerSheetDesc, gMarkerImageBase);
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
    D_800D5324 = 0;
    gHudBlinkTimer = 0;
    gAirTimeBonus = 0;
    gAirTimeRecord = 30;
    D_8015E634 = 0;
    gNitroBlinkTimer = 0;
    gNitroIconFrame = 0;
    gLeadLampTimer = 0;
    gTachLevel = 0;
    D_8006E774 = 0;
    gHudSpeed = 0;
    gObjSerial = 0;
}
