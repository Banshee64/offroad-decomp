/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 gCountdownScale,gCountdownSprite,D_800928E0,D_800907E4,D_80105D84,D_80096A78;
extern u32 D_801BE768[],D_800CF618[],D_801ACC30[],D_80095F90[],D_801E4060[],D_801067A8[];
extern u32 gMarkers[],D_80105FD0[],D_8015E674[],D_80095F80[],D_8009717C[];
extern u32 D_800970E8,D_8012C254,gRaceHudActive,D_80090434,D_8009628C;
extern u32 D_800D5324,D_800903D8,D_80103A60,D_80103898,D_8015E634,D_80103BE8;
extern u32 D_80097130,D_800963AC,gTachLevel,D_8006E774,gHudSpeed;
extern u16 gObjSerial;
extern u32 AssetDescUnpack(u32 *,u32 *);
extern void ParticleInit(void);
/* Load paired asset outputs, then reset runtime lists, counters, and serial. */
void HudRaceInit(void)
{
    s32 i;
    gCountdownScale = 0;
    gCountdownSprite = 0;
    D_800928E0 = AssetDescUnpack(D_801BE768, D_800CF618);
    D_800907E4 = AssetDescUnpack(D_801ACC30, D_80095F90);
    ParticleInit();
    if (D_80105D84) {
        D_80096A78 = AssetDescUnpack(D_801E4060, D_801067A8);
    }
    for (i = 3; i >= 0; i--) {
        gMarkers[i] = 0;
    }
    D_800970E8 = 16;
    D_8012C254 = 0;
    gRaceHudActive = 0;
    D_80090434 = 15;
    D_8009628C = 0;
    for (i = 0; i < 2; i++) {
        D_8009717C[i] = 0;
        D_80095F80[i] = 0;
        D_8015E674[i] = 0;
        D_80105FD0[i] = 0;
    }
    D_800D5324 = 0;
    D_800903D8 = 0;
    D_80103A60 = 0;
    D_80103898 = 30;
    D_8015E634 = 0;
    D_80103BE8 = 0;
    D_80097130 = 0;
    D_800963AC = 0;
    gTachLevel = 0;
    D_8006E774 = 0;
    gHudSpeed = 0;
    gObjSerial = 0;
}
