/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"

typedef union MovementVector {
    float f[3];
    u32 words[3];
} MovementVector;
typedef struct MovementBounds { float radius; } MovementBounds;
typedef struct MovementDescriptor {
    u8 unknown00[0x40];
    u32 angle;
    u8 unknown44[0x10];
    MovementBounds *shape;
} MovementDescriptor;
typedef struct MovementEntity {
    u32 flags, unknown04;
    int index;
    u32 unknown0C;
    MovementDescriptor *descriptor;
    u8 unknown14[0x20];
    int stage;
    u8 unknown38[0x38];
    MovementVector position, motion;
} MovementEntity;
typedef struct MovementStage {
    u8 unknown00[0xC];
    u8 *data;
} MovementStage;
#ifndef OFFROAD_HOST_TEST
typedef char MovementEntitySize[(sizeof(MovementEntity) == 0x88) ? 1 : -1];
typedef char MovementDescriptorSize[(sizeof(MovementDescriptor) == 0x58) ? 1 : -1];
typedef char MovementStageSize[(sizeof(MovementStage) == 0x10) ? 1 : -1];
#endif
extern MovementStage *gTrackSections;
extern float *gRacerMatrices, *gCollRacerMtx;
extern MovementDescriptor *gCollObj;
extern u8 *gCollSectionProps;
extern int gCollSection;
extern MovementBounds *gCollBounds;
extern float gCollRadius, gCollRadiusSq;
extern float gCollYawCos, gCollYawSin;
extern MovementVector gCollProposedPos;
extern float AngleSinCosLerp(u32, float *);
extern void RacerStepPosition(MovementEntity *, MovementVector *);
extern int RacerCollideEdge(MovementEntity *, MovementVector *);
extern int RacerCollideCeiling(MovementEntity *, MovementVector *);
extern void RacerCollectPickups(MovementEntity *);

/* Twin of 80010C1C that runs only the first two collision passes. */
int RacerMoveCollideGround(MovementEntity *entity) {
    MovementVector *proposed;
    int result;

    gCollSection = entity->stage;
    gCollSectionProps = gTrackSections[gCollSection].data + 0x28;
    gCollObj = entity->descriptor;
    gCollBounds = gCollObj->shape;
    gCollRacerMtx = gRacerMatrices + entity->index * 12;
    gCollRadius = gCollBounds->radius;
    gCollRadiusSq = gCollRadius * gCollRadius;
    gCollYawSin = AngleSinCosLerp(gCollObj->angle, &gCollYawCos);
    if (entity->flags & 0x04000000) {
        entity->motion.f[0] *= 0.95f;
        entity->motion.f[2] *= 0.95f;
        if (entity->motion.f[1] > 0.0f) entity->motion.f[1] *= 0.95f;
    }
    proposed = &gCollProposedPos;
    RacerStepPosition(entity, proposed);
    result = RacerCollideEdge(entity, proposed);
    result |= RacerCollideCeiling(entity, proposed);
    if (result) RacerStepPosition(entity, &entity->position);
    else entity->position = *proposed;
    RacerCollectPickups(entity);
    return result;
}
