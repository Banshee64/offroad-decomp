/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_race.h"
#include "offroad_draw.h"
extern SheetDesc gHudSheetDesc, gHudGlyphSheetDesc, gMarkerSheetDesc;
extern u32 gEngineSoundUnused;
extern u32 D_800D5324,gAirTimeBonus,D_8015E634;
extern u32 D_8006E774;
extern u16 gObjSerial;
extern void ParticleInit(void);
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
    D_800D5324 = 0;
    gHudBlinkTimer = 0;
    gAirTimeBonus = 0;
    gAirTimeRecord = 30;
    D_8015E634 = 0;
    gNitroBlinkTimer = 0;
    gNitroIconFrame = 0;
    gLeadLampTimer = 0;
    gTachLevel[0] = 0;
    D_8006E774 = 0;
    gHudSpeed = 0;
    gObjSerial = 0;
}
