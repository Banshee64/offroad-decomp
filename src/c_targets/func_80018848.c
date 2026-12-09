/* kmc-flags: -g */
#include "offroad_scene.h"

typedef struct {
    float x, y, z;
} Vec3f;
struct RacerParams {
    u8 pad0[0x54];
    float unk54;
};
typedef struct RacerParams RacerParams;
extern RacerParams *gCurRacerParams;
extern RacerWheel *gCurWheel;
extern float gRearPitchGain;
extern Vec3f gWheel0WorldPos, gWheel1WorldPos, gWheelPos2, gWheelPos3, gBodyScratchVec;
extern s32 BodyAngleStep(u32, float, RacerBody *, float);
extern s32 AngleAtan2Lerp(float, float);

/* Copy a racer's state into its body record (called from RacerUpdateWheels):
   position, wheel z offsets, two BodyAngleStep adjustments (front and rear
   wheel pairs), the four wheel world positions (into gWheel0WorldPos,
   gWheel1WorldPos, gWheelPos2 and gWheelPos3), pitch and roll angles via
   AngleAtan2Lerp using gBodyScratchVec as scratch, and the wheel centroid.
   pitch/yaw/roll are probable names. */
void RacerSyncBody(Racer *r, RacerBody *b)
{
    RacerParams *p = r->params;
    float f;

    b->steerAngle = r->steer * 3.0f * p->unk54;
    b->pos.x = r->pos.x;
    b->pos.y = r->pos.y;
    b->pos.z = r->pos.z;
    b->wheel[0].height = r->wheel[0].localY;
    b->wheel[1].height = r->wheel[1].localY;
    b->wheel[2].height = r->wheel[2].localY;
    b->wheel[3].height = r->wheel[3].localY;
    b->flags &= ~0x300000;
    gCurRacerParams = p;
    f = (r->wheel[0].spin + r->wheel[1].spin) * 0.5f;
    b->frontSpin -= BodyAngleStep(0x200000, f, b, b->frontY);
    f = (r->wheel[2].spin + r->wheel[3].spin) * 0.5f;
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
    b->rearSpin -= BodyAngleStep(0x100000, f, b, b->rearY);
    gCurWheel = &r->wheel[0];
    gWheel0WorldPos.x = gCurWheel->worldPos.x;
    gWheel0WorldPos.y = gCurWheel->groundHeight;
    gWheel0WorldPos.z = gCurWheel->worldPos.z;
    gCurWheel = &r->wheel[1];
    gWheel1WorldPos.x = gCurWheel->worldPos.x;
    gWheel1WorldPos.y = gCurWheel->groundHeight;
    gWheel1WorldPos.z = gCurWheel->worldPos.z;
    gCurWheel = &r->wheel[2];
    gWheelPos2.x = gCurWheel->worldPos.x;
    gWheelPos2.y = gCurWheel->groundHeight;
    gWheelPos2.z = gCurWheel->worldPos.z;
    gCurWheel = &r->wheel[3];
    gWheelPos3.x = gCurWheel->worldPos.x;
    gWheelPos3.y = gCurWheel->groundHeight;
    gWheelPos3.z = gCurWheel->worldPos.z;
    gBodyScratchVec.x = ((gWheel0WorldPos.x + gWheel1WorldPos.x) - (gWheelPos2.x + gWheelPos3.x)) * 0.5f;
    gBodyScratchVec.y = ((gWheel0WorldPos.y + gWheel1WorldPos.y) - (gWheelPos2.y + gWheelPos3.y)) * 0.5f;
    gBodyScratchVec.z = ((gWheel0WorldPos.z + gWheel1WorldPos.z) - (gWheelPos2.z + gWheelPos3.z)) * 0.5f;
    gBodyScratchVec.x = gBodyScratchVec.x * gBodyScratchVec.x;
    gBodyScratchVec.z = gBodyScratchVec.z * gBodyScratchVec.z;
    gBodyScratchVec.x = sqrtf(gBodyScratchVec.x + gBodyScratchVec.z);
    b->chassisAngle[0] = AngleAtan2Lerp(gBodyScratchVec.y, gBodyScratchVec.x);
    gBodyScratchVec.x = gWheel1WorldPos.x - gWheel0WorldPos.x;
    gBodyScratchVec.y = gWheel1WorldPos.y - gWheel0WorldPos.y;
    gBodyScratchVec.z = gWheel1WorldPos.z - gWheel0WorldPos.z;
    gBodyScratchVec.x = gBodyScratchVec.x * gBodyScratchVec.x;
    gBodyScratchVec.z = gBodyScratchVec.z * gBodyScratchVec.z;
    gBodyScratchVec.x = sqrtf(gBodyScratchVec.x + gBodyScratchVec.z);
    b->chassisAngle[2] = AngleAtan2Lerp(gBodyScratchVec.y, gBodyScratchVec.x);
    b->chassisAngle[1] = b->angle[1];
    b->chassisPos.x = (gWheel0WorldPos.x + gWheel1WorldPos.x + gWheelPos2.x + gWheelPos3.x) * 0.25f;
    b->chassisPos.y = (gWheel0WorldPos.y + gWheel1WorldPos.y + gWheelPos2.y + gWheelPos3.y) * 0.25f;
    b->chassisPos.z = (gWheel0WorldPos.z + gWheel1WorldPos.z + gWheelPos2.z + gWheelPos3.z) * 0.25f;
}
