/* kmc-flags: -g */
#include "offroad_scene.h"

extern RacerParams *gCurRacerParams;
extern RacerWheel *gCurWheel;
extern float gRearPitchGain;
extern RacerVec3 gWheel0WorldPos, gWheel1WorldPos, gWheelPos2, gWheelPos3, gBodyScratchVec;
extern s32 BodyAngleStep(u32, float, RacerBody *, float);
extern s32 AngleAtan2Lerp(float, float);

/* Copy a racer's state into its body record (called from RacerUpdateWheels):
   position, wheel heights, two BodyAngleStep adjustments (front and rear
   wheel pairs), the four wheel world positions (into gWheel0WorldPos,
   gWheel1WorldPos, gWheelPos2 and gWheelPos3), pitch and roll angles via
   AngleAtan2Lerp using gBodyScratchVec as scratch, and the wheel centroid.
   pitch/yaw/roll are probable names. */
void RacerSyncBody(Racer *racer, RacerBody *body)
{
    RacerParams *params = racer->params;
    float spin;

    body->steerAngle = racer->steer * 3.0f * params->steerRange;
    body->pos.x = racer->pos.x;
    body->pos.y = racer->pos.y;
    body->pos.z = racer->pos.z;
    body->wheel[0].y = racer->wheel[0].localY;
    body->wheel[1].y = racer->wheel[1].localY;
    body->wheel[2].y = racer->wheel[2].localY;
    body->wheel[3].y = racer->wheel[3].localY;
    body->flags &= ~0x300000;
    gCurRacerParams = params;
    spin = (racer->wheel[0].spin + racer->wheel[1].spin) * 0.5f;
    body->frontSpin -= BodyAngleStep(0x200000, spin, body, body->frontY);
    spin = (racer->wheel[2].spin + racer->wheel[3].spin) * 0.5f;
    if ((racer->wheel[2].flags | racer->wheel[3].flags) & 0x10) {
        if (racer->flags & 2) {
            gRearPitchGain = 6.25f;
        } else {
            spin *= 6.0f;
        }
    }
    if (racer->flags & 2) {
        if ((gRearPitchGain -= 0.25f) < 1.0f) {
            gRearPitchGain = 1.0f;
        }
        spin *= gRearPitchGain;
    }
    body->rearSpin -= BodyAngleStep(0x100000, spin, body, body->rearY);
    gCurWheel = &racer->wheel[0];
    gWheel0WorldPos.x = gCurWheel->worldPos.x;
    gWheel0WorldPos.y = gCurWheel->groundHeight;
    gWheel0WorldPos.z = gCurWheel->worldPos.z;
    gCurWheel = &racer->wheel[1];
    gWheel1WorldPos.x = gCurWheel->worldPos.x;
    gWheel1WorldPos.y = gCurWheel->groundHeight;
    gWheel1WorldPos.z = gCurWheel->worldPos.z;
    gCurWheel = &racer->wheel[2];
    gWheelPos2.x = gCurWheel->worldPos.x;
    gWheelPos2.y = gCurWheel->groundHeight;
    gWheelPos2.z = gCurWheel->worldPos.z;
    gCurWheel = &racer->wheel[3];
    gWheelPos3.x = gCurWheel->worldPos.x;
    gWheelPos3.y = gCurWheel->groundHeight;
    gWheelPos3.z = gCurWheel->worldPos.z;
    gBodyScratchVec.x = ((gWheel0WorldPos.x + gWheel1WorldPos.x) - (gWheelPos2.x + gWheelPos3.x)) * 0.5f;
    gBodyScratchVec.y = ((gWheel0WorldPos.y + gWheel1WorldPos.y) - (gWheelPos2.y + gWheelPos3.y)) * 0.5f;
    gBodyScratchVec.z = ((gWheel0WorldPos.z + gWheel1WorldPos.z) - (gWheelPos2.z + gWheelPos3.z)) * 0.5f;
    gBodyScratchVec.x = gBodyScratchVec.x * gBodyScratchVec.x;
    gBodyScratchVec.z = gBodyScratchVec.z * gBodyScratchVec.z;
    gBodyScratchVec.x = sqrtf(gBodyScratchVec.x + gBodyScratchVec.z);
    body->chassisAngle[0] = AngleAtan2Lerp(gBodyScratchVec.y, gBodyScratchVec.x);
    gBodyScratchVec.x = gWheel1WorldPos.x - gWheel0WorldPos.x;
    gBodyScratchVec.y = gWheel1WorldPos.y - gWheel0WorldPos.y;
    gBodyScratchVec.z = gWheel1WorldPos.z - gWheel0WorldPos.z;
    gBodyScratchVec.x = gBodyScratchVec.x * gBodyScratchVec.x;
    gBodyScratchVec.z = gBodyScratchVec.z * gBodyScratchVec.z;
    gBodyScratchVec.x = sqrtf(gBodyScratchVec.x + gBodyScratchVec.z);
    body->chassisAngle[2] = AngleAtan2Lerp(gBodyScratchVec.y, gBodyScratchVec.x);
    body->chassisAngle[1] = body->angle[1];
    body->chassisPos.x = (gWheel0WorldPos.x + gWheel1WorldPos.x + gWheelPos2.x + gWheelPos3.x) * 0.25f;
    body->chassisPos.y = (gWheel0WorldPos.y + gWheel1WorldPos.y + gWheelPos2.y + gWheelPos3.y) * 0.25f;
    body->chassisPos.z = (gWheel0WorldPos.z + gWheel1WorldPos.z + gWheelPos2.z + gWheelPos3.z) * 0.25f;
}
