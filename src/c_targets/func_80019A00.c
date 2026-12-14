/* kmc-flags: -g */
#include "offroad_race.h"

extern RaceLinkPacket *gLinkPackets;
extern u32 gLinkInitMask;
extern float gLinkSteerBase;

/* Load the racer's controls from its gLinkPackets slot (setting unkE0 to
   -0.363 first when the slot's gear is above the racer's), merge the slot's
   racer flags (0x10002400 bits) and init mask, clamp steer to [-1, 1] and
   throttle, brake to [0, 1], then scale steer by gLinkSteerBase +/- (1 - gLinkSteerBase) * steer. */
void RacerControlFromLink(Racer *racer)
{
    float k;

    if (!(racer->flags & 0x20000000) && racer->gear != 0) {
        if (gLinkPackets[racer->slot].controls.gear != 0 && racer->gear < gLinkPackets[racer->slot].controls.gear) {
            racer->longAccel = -0.36300004f;
        }
    }
    *(RacerControls *)&racer->steer = gLinkPackets[racer->slot].controls; /* one block copy, as retail */
    racer->flags |= gLinkPackets[racer->slot].racerFlags & 0x10002400;
    gLinkInitMask |= gLinkPackets[racer->slot].initMask;
    if (racer->steer < -1.0f) {
        racer->steer = -1.0f;
    }
    if (racer->throttle < 0.0f) {
        racer->throttle = 0.0f;
    }
    if (racer->brake < 0.0f) {
        racer->brake = 0.0f;
    }
    if (racer->steer > 1.0f) {
        racer->steer = 1.0f;
    }
    if (racer->throttle > 1.0f) {
        racer->throttle = 1.0f;
    }
    if (racer->brake > 1.0f) {
        racer->brake = 1.0f;
    }
    if (racer->steer < 0.0f) {
        k = gLinkSteerBase - (1.0f - gLinkSteerBase) * racer->steer;
    } else {
        k = gLinkSteerBase + (1.0f - gLinkSteerBase) * racer->steer;
    }
    racer->steer *= k;
}
