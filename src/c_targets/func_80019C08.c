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
void RacerAutoSteer(Racer *r)
{
    s32 id = RacerPlayerIndex(r);
    s32 i;
    s32 ang;
    float *pt;
    u32 base; /* the edge as an address: a TrackXZ pointer swaps the addu operands */
    float a;
    float s;

    r->throttle = 1.0f;
    r->brake = 0.0f;
    r->gear = -1;
    if (r->forwardSpeed > 0.0f || r->controlTimer < 10) {
        r->brake = 0.4f;
        if (r->controlTimer < 10) {
            r->throttle = 0.0f;
        }
    }
    i = r->prevPathPoint - 3;
    if (i < 0) {
        i = 0;
    }
    r->grip[0] = 1.0f;
    r->grip[1] = 1.0f;
    if (r->roadPos < 0.5f) {
        base = (u32)r->path->outerLeft;
    } else {
        base = (u32)r->path->outerRight;
    }
    pt = (float *)(i * 8 + base);
    gBodyScratchVec.x = pt[0] - r->pos.x;
    gBodyScratchVec.z = pt[1] - r->pos.z;
    ang = AngleAtan2Lerp(gBodyScratchVec.x, gBodyScratchVec.z) - 0x80000000;
    a = r->body->angle[1] - ang;
    a *= 8.38190317e-08f;
    if (a > 180.0f) {
        a -= 360.0f;
    } else if (a < -180.0f) {
        a += 360.0f;
    }
    a *= 11930465.0f;
    s = a * FloatRecipSafe(r->params->steerRange);
    if (s > 1.0f) {
        s = 1.0f;
    } else if (s < -1.0f) {
        s = -1.0f;
    }
    r->steer = r->steer * 0.8f + s * 0.2f;
    if (r->controlTimer == 0 || (r->flags & 0x38)) {
        r->controlFunc = r->defaultControlFunc;
        r->flags |= (r->flags & 0x80000000) >> 1;
        if (r->flags & 2) {
            gPadEnableMask |= 0x40000000;
            gPadInputPressed[id] &= ~0x40000000;
        }
    }
}
