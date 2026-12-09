/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u8 unk0[0x34];
    u32 left;   /* addresses of float x, z pairs */
    u32 right;
} Course;

typedef struct {
    u8 unk0[0x40];
    s32 rotY;
} Model;

typedef struct {
    u8 unk0[0x54];
    float grip;
} Tire;

typedef struct {
    u32 flags;
    u8 unk4[0x10 - 0x4];
    Model *model;
    u8 unk14[0x18 - 0x14];
    s32 unk18;
    s32 unk1C;
    float steer;
    float throttle;
    float brake;
    s32 unk2C;
    s32 unk30;
    u8 unk34[0x38 - 0x34];
    Course *course;
    s32 index;
    u8 unk40[0x5C - 0x40];
    float lane;
    u8 unk60[0x6C - 0x60];
    Tire *tire;
    float x;
    float y;
    float z;
    u8 unk7C[0xE8 - 0x7C];
    float speed;
    u8 unkEC[0xFC - 0xEC];
    float unkFC;
    float unk100;
} Racer;

typedef struct {
    float x, y, z;
} Vec3f;

extern Vec3f gBodyScratchVec;
extern u32 gPadEnableMask;
extern u32 gPadInputPressed[];
extern s32 RacerPlayerIndex(Racer *);
extern s32 AngleAtan2Lerp(float, float);
extern float FloatRecipSafe(float);

/* CPU steering toward the racing line: aims at the lane point three
 * nodes back on the left or right path (by lane), converts the heading
 * error to degrees, wraps it to +-180, scales by grip and blends it into the
 * steering value. Also resets throttle/brake and handles the respawn flags. */
void RacerAutoSteer(Racer *r)
{
    s32 id = RacerPlayerIndex(r);
    s32 i;
    s32 ang;
    float *pt;
    u32 base;
    float a;
    float s;

    r->throttle = 1.0f;
    r->brake = 0.0f;
    r->unk2C = -1;
    if (r->speed > 0.0f || r->unk30 < 10) {
        r->brake = 0.4f;
        if (r->unk30 < 10) {
            r->throttle = 0.0f;
        }
    }
    i = r->index - 3;
    if (i < 0) {
        i = 0;
    }
    r->unkFC = 1.0f;
    r->unk100 = 1.0f;
    if (r->lane < 0.5f) {
        base = r->course->left;
    } else {
        base = r->course->right;
    }
    pt = (float *)(i * 8 + base);
    gBodyScratchVec.x = pt[0] - r->x;
    gBodyScratchVec.z = pt[1] - r->z;
    ang = AngleAtan2Lerp(gBodyScratchVec.x, gBodyScratchVec.z) - 0x80000000;
    a = r->model->rotY - ang;
    a *= 8.38190317e-08f;
    if (a > 180.0f) {
        a -= 360.0f;
    } else if (a < -180.0f) {
        a += 360.0f;
    }
    a *= 11930465.0f;
    s = a * FloatRecipSafe(r->tire->grip);
    if (s > 1.0f) {
        s = 1.0f;
    } else if (s < -1.0f) {
        s = -1.0f;
    }
    r->steer = r->steer * 0.8f + s * 0.2f;
    if (r->unk30 == 0 || (r->flags & 0x38)) {
        r->unk18 = r->unk1C;
        r->flags |= (r->flags & 0x80000000) >> 1;
        if (r->flags & 2) {
            gPadEnableMask |= 0x40000000;
            gPadInputPressed[id] &= ~0x40000000;
        }
    }
}
