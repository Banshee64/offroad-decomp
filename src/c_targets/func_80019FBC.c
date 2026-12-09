/* kmc-flags: -g */
#include "offroad_racer.h"

extern void ArcadeStubCount(u32), RumbleRacerNitro(Racer *, u32);
extern float func_8001A0E0(Racer *, float);
extern u32 gNitroCamFrames;

/* Use one nitro: start or extend nitroTimer (180 or 360 frames). */
void RacerStartNitro(Racer *racer)
{
    u32 timer;
    if (racer->flags & 2) ArcadeStubCount(111);
    racer->flags = (racer->flags | 0x1000) & ~0x10000000;
    racer->nitroCount--;
    timer = racer->nitroTimer;
    if (!timer) {
        float a, b, c;
        if (racer->flags & 0x1000000) racer->nitroTimer = 360;
        else racer->nitroTimer = 180;
        a = racer->unk2D8 + 0.67f;
        b = racer->unk2D0 + 0.3f;
        c = racer->unk2DC - 0.15f;
        racer->unk2D8 = a;
        racer->unk2D0 = b;
        racer->unk2DC = c;
        racer->unk2D4 = func_8001A0E0(racer, 39.11111068725586f);
    } else {
        racer->nitroTimer = timer + ((racer->flags & 0x1000000) ? 360 : 180);
    }
    RumbleRacerNitro(racer, racer->nitroTimer);
    gNitroCamFrames = 15;
}
