/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u32 flags;
    u8 pad4[0x2BC - 0x4];
    u32 nitroTimer;
    u8 pad2C0[0x2C8 - 0x2C0];
    u32 nitroCount;
    u8 pad2CC[0x2D0 - 0x2CC];
    float unk2D0;
    float unk2D4;
    float unk2D8;
    float unk2DC;
    u8 pad2E0[0x2F4 - 0x2E0];
} Racer; /* 0x2F4 bytes */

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
