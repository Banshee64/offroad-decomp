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
extern float gRearPitchGain;
extern Vec3f gWheel0WorldPos, gWheel1WorldPos, gWheelPos2, gWheelPos3, gBodyScratchVec;
extern s32 BodyAngleStep(u32, float, Body *, s32);
extern s32 AngleAtan2Lerp(float, float);

/* Copy a racer's state into its body record (called from RacerUpdateWheels):
   position, wheel z offsets, two BodyAngleStep adjustments (front and rear
   wheel pairs), the four wheel world positions (into gWheel0WorldPos,
   gWheel1WorldPos, gWheelPos2 and gWheelPos3), pitch and roll angles via
   AngleAtan2Lerp using gBodyScratchVec as scratch, and the wheel centroid.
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
            gRearPitchGain = 6.25f;
        } else {
            f *= 6.0f;
        }
    }
    if (r->flags & 2) {
        if ((gRearPitchGain -= 0.25f) < 1.0f) {
            gRearPitchGain = 1.0f;
        }
        f *= gRearPitchGain;
    }
    b->unk74 -= BodyAngleStep(0x100000, f, b, b->unk7C);
    gCurWheel = &r->wheel[0];
    gWheel0WorldPos.x = gCurWheel->wx;
    gWheel0WorldPos.y = gCurWheel->wy;
    gWheel0WorldPos.z = gCurWheel->wz;
    gCurWheel = &r->wheel[1];
    gWheel1WorldPos.x = gCurWheel->wx;
    gWheel1WorldPos.y = gCurWheel->wy;
    gWheel1WorldPos.z = gCurWheel->wz;
    gCurWheel = &r->wheel[2];
    gWheelPos2.x = gCurWheel->wx;
    gWheelPos2.y = gCurWheel->wy;
    gWheelPos2.z = gCurWheel->wz;
    gCurWheel = &r->wheel[3];
    gWheelPos3.x = gCurWheel->wx;
    gWheelPos3.y = gCurWheel->wy;
    gWheelPos3.z = gCurWheel->wz;
    gBodyScratchVec.x = ((gWheel0WorldPos.x + gWheel1WorldPos.x) - (gWheelPos2.x + gWheelPos3.x)) * 0.5f;
    gBodyScratchVec.y = ((gWheel0WorldPos.y + gWheel1WorldPos.y) - (gWheelPos2.y + gWheelPos3.y)) * 0.5f;
    gBodyScratchVec.z = ((gWheel0WorldPos.z + gWheel1WorldPos.z) - (gWheelPos2.z + gWheelPos3.z)) * 0.5f;
    gBodyScratchVec.x = gBodyScratchVec.x * gBodyScratchVec.x;
    gBodyScratchVec.z = gBodyScratchVec.z * gBodyScratchVec.z;
    gBodyScratchVec.x = sqrtf(gBodyScratchVec.x + gBodyScratchVec.z);
    b->pitch = AngleAtan2Lerp(gBodyScratchVec.y, gBodyScratchVec.x);
    gBodyScratchVec.x = gWheel1WorldPos.x - gWheel0WorldPos.x;
    gBodyScratchVec.y = gWheel1WorldPos.y - gWheel0WorldPos.y;
    gBodyScratchVec.z = gWheel1WorldPos.z - gWheel0WorldPos.z;
    gBodyScratchVec.x = gBodyScratchVec.x * gBodyScratchVec.x;
    gBodyScratchVec.z = gBodyScratchVec.z * gBodyScratchVec.z;
    gBodyScratchVec.x = sqrtf(gBodyScratchVec.x + gBodyScratchVec.z);
    b->roll = AngleAtan2Lerp(gBodyScratchVec.y, gBodyScratchVec.x);
    b->yaw = b->heading;
    b->center[0] = (gWheel0WorldPos.x + gWheel1WorldPos.x + gWheelPos2.x + gWheelPos3.x) * 0.25f;
    b->center[1] = (gWheel0WorldPos.y + gWheel1WorldPos.y + gWheelPos2.y + gWheelPos3.y) * 0.25f;
    b->center[2] = (gWheel0WorldPos.z + gWheel1WorldPos.z + gWheelPos2.z + gWheelPos3.z) * 0.25f;
}
