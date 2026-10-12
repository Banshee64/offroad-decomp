/* Parked non-matching draft (2026-10-12): asm_diff penalty 745.
 * Remaining: retail stores D_80103360 before loading the z node and keeps
 * a - 0x80000000 as its own subtraction. */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, z;
} Vec2f;

typedef struct {
    u8 unk0[0x34];
    float *pathA;
    float *pathB;
} Track;

typedef struct {
    u8 unk0[0x40];
    s32 angle;
} Body;

typedef struct {
    u8 unk0[0x54];
    float unk54;
} Tuning;

typedef struct {
    u32 flags;
    u8 unk4[0x10 - 0x4];
    Body *body;
    u8 unk14[0x18 - 0x14];
    s32 unk18;
    s32 unk1C;
    float steer;
    float throttle;
    float brake;
    s32 unk2C;
    s32 unk30;
    u8 unk34[0x38 - 0x34];
    Track *track;
    s32 node;
    u8 unk40[0x5C - 0x40];
    float side;
    u8 unk60[0x6C - 0x60];
    Tuning *tuning;
    float x;
    float unk74;
    float z;
    u8 unk7C[0xE8 - 0x7C];
    float unkE8;
    u8 unkEC[0xFC - 0xEC];
    float unkFC;
    float unk100;
} Racer;

extern float D_80103360;
extern float D_80103368;
extern u32 D_8006D068;
extern volatile u32 D_800903BC[];
extern s32 func_8003142C(Racer *);
extern s32 func_80042868(float, float);
extern float func_80042A30(float);

/* AI driving for one racer: full throttle (eased off with the brake when
   field 0xE8 is positive or word 0x30 is below 10), and steer towards the
   path node three behind the current one: the heading error in degrees,
   scaled by the tuning's 0x54 field, clamped to +-1 and blended 20% into
   the steering. When stopped (word 0x30 zero) or flagged 0x38, refresh
   word 0x18 and the flags, releasing the player's 0x40000000 button bit. */
void func_80019C08(Racer *r)
{
    s32 slot = func_8003142C(r);
    s32 i;
    float *path;
    float d;
    float s;

    r->brake = 0;
    r->unk2C = -1;
    r->throttle = 1.0f;
    if (0.0f < r->unkE8 || r->unk30 < 10) {
        r->brake = 0.4f;
        if (r->unk30 < 10) {
            r->throttle = 0.0f;
        }
    }
    i = r->node - 3;
    if (i < 0) {
        i = 0;
    }
    r->unkFC = 1.0f;
    r->unk100 = 1.0f;
    if (r->side < 0.5f) {
        path = r->track->pathA;
    } else {
        path = r->track->pathB;
    }
    D_80103360 = path[i * 2] - r->x;
    D_80103368 = path[i * 2 + 1] - r->z;
    d = r->body->angle - (s32)(func_80042868(D_80103360, D_80103368) - 0x80000000);
    d *= 8.38190317e-08f;
    if (d > 180.0f) {
        d -= 360.0f;
    } else if (d < -180.0f) {
        d += 360.0f;
    }
    d *= 11930465.0f;
    s = d * func_80042A30(r->tuning->unk54);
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
            D_8006D068 |= 0x40000000;
            D_800903BC[slot] &= ~0x40000000;
        }
    }
}
