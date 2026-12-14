/* kmc-flags: -g */
#include "offroad_racer.h"

extern void ArcadeStubCount(u32), RumbleRacerNitro(Racer *, u32);
extern float RacerDriveRatioAddTopSpeed(Racer *, float);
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
        float torque, boost, grip;
        if (racer->flags & 0x1000000) racer->nitroTimer = 360;
        else racer->nitroTimer = 180;
        torque = racer->torqueScale + 0.67f;
        boost = racer->boost + 0.3f;
        grip = racer->gripScale - 0.15f;
        racer->torqueScale = torque;
        racer->boost = boost;
        racer->gripScale = grip;
        racer->driveRatio = RacerDriveRatioAddTopSpeed(racer, 39.11111068725586f);
    } else {
        racer->nitroTimer = timer + ((racer->flags & 0x1000000) ? 360 : 180);
    }
    RumbleRacerNitro(racer, racer->nitroTimer);
    gNitroCamFrames = 15;
}
