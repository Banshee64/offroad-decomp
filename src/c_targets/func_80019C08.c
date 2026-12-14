/* kmc-flags: -g */
#include "offroad_track.h"

typedef RacerVec3 Vec3f;

extern Vec3f gBodyScratchVec;
extern u32 gPadEnableMask;
extern u32 gPadInputPressed[];
extern s32 RacerPlayerIndex(Racer *);
extern s32 AngleAtan2Lerp(float, float);
extern float FloatRecipSafe(float);

/* CPU steering: aims at the outer edge point three points behind
 * prevPathPoint on the left or right edge (by roadPos), converts the heading
 * error to degrees, wraps it to +-180, scales by 1/steerRange and blends it into
 * the steering value. Also resets throttle/brake and handles the respawn flags. */
void RacerAutoSteer(Racer *racer)
{
    s32 id = RacerPlayerIndex(racer);
    s32 i;
    s32 ang;
    float *pt;
    u32 base; /* the edge as an address: headingErr TrackXZ pointer swaps the addu operands */
    float headingErr;
    float steer;

    racer->throttle = 1.0f;
    racer->brake = 0.0f;
    racer->gear = -1;
    if (racer->forwardSpeed > 0.0f || racer->controlTimer < 10) {
        racer->brake = 0.4f;
        if (racer->controlTimer < 10) {
            racer->throttle = 0.0f;
        }
    }
    i = racer->prevPathPoint - 3;
    if (i < 0) {
        i = 0;
    }
    racer->grip[0] = 1.0f;
    racer->grip[1] = 1.0f;
    if (racer->roadPos < 0.5f) {
        base = (u32)racer->path->outerLeft;
    } else {
        base = (u32)racer->path->outerRight;
    }
    pt = (float *)(i * 8 + base);
    gBodyScratchVec.x = pt[0] - racer->pos.x;
    gBodyScratchVec.z = pt[1] - racer->pos.z;
    ang = AngleAtan2Lerp(gBodyScratchVec.x, gBodyScratchVec.z) - 0x80000000;
    headingErr = racer->body->angle[1] - ang;
    headingErr *= 8.38190317e-08f;
    if (headingErr > 180.0f) {
        headingErr -= 360.0f;
    } else if (headingErr < -180.0f) {
        headingErr += 360.0f;
    }
    headingErr *= 11930465.0f;
    steer = headingErr * FloatRecipSafe(racer->params->steerRange);
    if (steer > 1.0f) {
        steer = 1.0f;
    } else if (steer < -1.0f) {
        steer = -1.0f;
    }
    racer->steer = racer->steer * 0.8f + steer * 0.2f;
    if (racer->controlTimer == 0 || (racer->flags & 0x38)) {
        racer->controlFunc = racer->defaultControlFunc;
        racer->flags |= (racer->flags & 0x80000000) >> 1;
        if (racer->flags & 2) {
            gPadEnableMask |= 0x40000000;
            gPadInputPressed[id] &= ~0x40000000;
        }
    }
}
