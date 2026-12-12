/* kmc-flags: -g */
#include "offroad_race.h"

extern RaceLinkPacket *gLinkPackets;
extern u32 gLinkInitMask;
extern float gLinkSteerBase;

/* Load the racer's controls from its gLinkPackets slot (setting unkE0 to
   -0.363 first when the slot's gear is above the racer's), merge the slot's
   racer flags (0x10002400 bits) and init mask, clamp steer to [-1, 1] and
   throttle, brake to [0, 1], then scale steer by gLinkSteerBase +/- (1 - gLinkSteerBase) * steer. */
void RacerControlFromLink(Racer *r)
{
    float k;

    if (!(r->flags & 0x20000000) && r->gear != 0) {
        if (gLinkPackets[r->slot].controls.gear != 0 && r->gear < gLinkPackets[r->slot].controls.gear) {
            r->longAccel = -0.36300004f;
        }
    }
    *(RacerControls *)&r->steer = gLinkPackets[r->slot].controls; /* one block copy, as retail */
    r->flags |= gLinkPackets[r->slot].racerFlags & 0x10002400;
    gLinkInitMask |= gLinkPackets[r->slot].initMask;
    if (r->steer < -1.0f) {
        r->steer = -1.0f;
    }
    if (r->throttle < 0.0f) {
        r->throttle = 0.0f;
    }
    if (r->brake < 0.0f) {
        r->brake = 0.0f;
    }
    if (r->steer > 1.0f) {
        r->steer = 1.0f;
    }
    if (r->throttle > 1.0f) {
        r->throttle = 1.0f;
    }
    if (r->brake > 1.0f) {
        r->brake = 1.0f;
    }
    if (r->steer < 0.0f) {
        k = gLinkSteerBase - (1.0f - gLinkSteerBase) * r->steer;
    } else {
        k = gLinkSteerBase + (1.0f - gLinkSteerBase) * r->steer;
    }
    r->steer *= k;
}
