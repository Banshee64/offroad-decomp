/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_object.h"

typedef struct MovementStage {
    u8 unknown00[0xC];
    u8 *data;
} MovementStage;
#ifndef OFFROAD_HOST_TEST
typedef char MovementStageSize[(sizeof(MovementStage) == 0x10) ? 1 : -1];
#endif
extern MovementStage *gTrackSections;
extern float *gRacerMatrices, *gCollRacerMtx;
extern RacerBody *gCollObj;
extern u8 *gCollSectionProps;
extern int gCollSection;
extern SceneModel *gCollBounds;
extern float gCollRadius, gCollRadiusSq;
extern float gCollYawCos, gCollYawSin;
extern RacerVec3 gCollProposedPos;
extern float AngleSinCosLerp(u32, float *);
extern void RacerStepPosition(Racer *, RacerVec3 *);
extern int RacerCollideEdge(Racer *, RacerVec3 *);
extern int RacerCollideCeiling(Racer *, RacerVec3 *);
extern void RacerCollectPickups(Racer *);

/* Twin of 80010C1C that runs only the first two collision passes. */
int RacerMoveCollideGround(Racer *entity) {
    RacerVec3 *proposed;
    int result;

    gCollSection = entity->section;
    gCollSectionProps = gTrackSections[gCollSection].data + 0x28;
    gCollObj = entity->body;
    gCollBounds = gCollObj->model;
    gCollRacerMtx = gRacerMatrices + entity->index * 12;
    gCollRadius = gCollBounds->radius;
    gCollRadiusSq = gCollRadius * gCollRadius;
    gCollYawSin = AngleSinCosLerp(gCollObj->angle[1], &gCollYawCos);
    if (entity->flags & 0x04000000) {
        entity->vel.x *= 0.95f;
        entity->vel.z *= 0.95f;
        if (entity->vel.y > 0.0f) entity->vel.y *= 0.95f;
    }
    proposed = &gCollProposedPos;
    RacerStepPosition(entity, proposed);
    result = RacerCollideEdge(entity, proposed);
    result |= RacerCollideCeiling(entity, proposed);
    if (result) RacerStepPosition(entity, &entity->pos);
    else entity->pos = *proposed;
    RacerCollectPickups(entity);
    return result;
}
