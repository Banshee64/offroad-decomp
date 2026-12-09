/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    u8 pad0[0x54];
    float unk54;
} Params;

typedef struct Wheel Wheel;
struct Wheel {
    u32 flags;
    float load;
    u8 pad8[0x8];
    float z;
    u8 pad14[0x8];
    float wx;
    u8 pad20[0x4];
    float wz;
    u8 pad28[0x18];
    float wy;
    u8 pad44[0x24];
}; /* 0x68 bytes */

typedef struct Racer Racer;
struct Racer {
    u32 flags;
    u8 pad4[0x1C];
    float speed;
    u8 pad24[0x48];
    Params *params;
    float pos[3];
    u8 pad7C[0x9C];
    Wheel wheel[4];
    u8 pad2B8[0x3C];
}; /* 0x2F4 bytes */

typedef struct Body Body;
struct Body {
    u8 pad0[0x14];
    u32 flags;
    u8 pad18[0x18];
    float pos[3];
    u8 pad3C[0x4];
    s32 heading;
    u8 pad44[0x20];
    s32 unk64;
    s32 unk68;
    u8 pad6C[0x4];
    s32 unk70;
    s32 unk74;
    u8 pad78[0x4];
    s32 unk7C;
    u8 pad80[0x4];
    float wheelZ0;
    u8 pad88[0x10];
    float wheelZ1;
    u8 pad9C[0x10];
    float wheelZ2;
    u8 padB0[0x10];
    float wheelZ3;
    u8 padC4[0x10];
    float center[3];
    s32 pitch;
    s32 yaw;
    s32 roll;
    u8 padEC[0x14];
}; /* 0x100 bytes */

extern Params *gCurRacerParams;
extern Wheel *gCurWheel;
extern float D_8006D1D0;
extern Vec3f D_8009631C, D_8009614C, D_8012C328, D_801032E0, D_80103360;
extern s32 BodyAngleStep(u32, float, Body *, s32);
extern s32 AngleAtan2Lerp(float, float);

/* Copy a racer's state into its body record (called from RacerUpdateWheels):
   position, wheel z offsets, two BodyAngleStep adjustments (front and rear
   wheel pairs), the four wheel world positions (into D_8009631C,
   D_8009614C, D_8012C328 and D_801032E0), pitch and roll angles via
   AngleAtan2Lerp using D_80103360 as scratch, and the wheel centroid.
   pitch/yaw/roll are probable names. */
void RacerSyncBody(Racer *r, Body *b)
{
    Params *p = r->params;
    float f;

    b->unk64 = r->speed * 3.0f * p->unk54;
    b->pos[0] = r->pos[0];
    b->pos[1] = r->pos[1];
    b->pos[2] = r->pos[2];
    b->wheelZ0 = r->wheel[0].z;
    b->wheelZ1 = r->wheel[1].z;
    b->wheelZ2 = r->wheel[2].z;
    b->wheelZ3 = r->wheel[3].z;
    b->flags &= ~0x300000;
    gCurRacerParams = p;
    f = (r->wheel[0].load + r->wheel[1].load) * 0.5f;
    b->unk68 -= BodyAngleStep(0x200000, f, b, b->unk70);
    f = (r->wheel[2].load + r->wheel[3].load) * 0.5f;
    if ((r->wheel[2].flags | r->wheel[3].flags) & 0x10) {
        if (r->flags & 2) {
            D_8006D1D0 = 6.25f;
        } else {
            f *= 6.0f;
        }
    }
    if (r->flags & 2) {
        if ((D_8006D1D0 -= 0.25f) < 1.0f) {
            D_8006D1D0 = 1.0f;
        }
        f *= D_8006D1D0;
    }
    b->unk74 -= BodyAngleStep(0x100000, f, b, b->unk7C);
    gCurWheel = &r->wheel[0];
    D_8009631C.x = gCurWheel->wx;
    D_8009631C.y = gCurWheel->wy;
    D_8009631C.z = gCurWheel->wz;
    gCurWheel = &r->wheel[1];
    D_8009614C.x = gCurWheel->wx;
    D_8009614C.y = gCurWheel->wy;
    D_8009614C.z = gCurWheel->wz;
    gCurWheel = &r->wheel[2];
    D_8012C328.x = gCurWheel->wx;
    D_8012C328.y = gCurWheel->wy;
    D_8012C328.z = gCurWheel->wz;
    gCurWheel = &r->wheel[3];
    D_801032E0.x = gCurWheel->wx;
    D_801032E0.y = gCurWheel->wy;
    D_801032E0.z = gCurWheel->wz;
    D_80103360.x = ((D_8009631C.x + D_8009614C.x) - (D_8012C328.x + D_801032E0.x)) * 0.5f;
    D_80103360.y = ((D_8009631C.y + D_8009614C.y) - (D_8012C328.y + D_801032E0.y)) * 0.5f;
    D_80103360.z = ((D_8009631C.z + D_8009614C.z) - (D_8012C328.z + D_801032E0.z)) * 0.5f;
    D_80103360.x = D_80103360.x * D_80103360.x;
    D_80103360.z = D_80103360.z * D_80103360.z;
    D_80103360.x = sqrtf(D_80103360.x + D_80103360.z);
    b->pitch = AngleAtan2Lerp(D_80103360.y, D_80103360.x);
    D_80103360.x = D_8009614C.x - D_8009631C.x;
    D_80103360.y = D_8009614C.y - D_8009631C.y;
    D_80103360.z = D_8009614C.z - D_8009631C.z;
    D_80103360.x = D_80103360.x * D_80103360.x;
    D_80103360.z = D_80103360.z * D_80103360.z;
    D_80103360.x = sqrtf(D_80103360.x + D_80103360.z);
    b->roll = AngleAtan2Lerp(D_80103360.y, D_80103360.x);
    b->yaw = b->heading;
    b->center[0] = (D_8009631C.x + D_8009614C.x + D_8012C328.x + D_801032E0.x) * 0.25f;
    b->center[1] = (D_8009631C.y + D_8009614C.y + D_8012C328.y + D_801032E0.y) * 0.25f;
    b->center[2] = (D_8009631C.z + D_8009614C.z + D_8012C328.z + D_801032E0.z) * 0.25f;
}
