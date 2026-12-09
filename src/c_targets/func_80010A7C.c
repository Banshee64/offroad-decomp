/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"

typedef struct PositionStepEntity {
    u8 unknown00[0x70];
    float position[3];
    float motion[3];
} PositionStepEntity;
extern float gPhysicsStep;

#define CONSTANT_HAZARD(value) ((void)0)

#define HAZARD_ONE() 1.0f

#define STEP_AXIS(axis) \
    if (entity->motion[axis] < 0.0f ? HAZARD_ONE() < -entity->motion[axis] : \
        entity->motion[axis] > 1.0f) \
        output[axis] = entity->position[axis] + gPhysicsStep * entity->motion[axis]; \
    else output[axis] = entity->position[axis]

/* Axis-wise dead zone, not a vector-length threshold. */
void RacerStepPosition(PositionStepEntity *entity, float *output) {
    STEP_AXIS(0);
    STEP_AXIS(1);
    STEP_AXIS(2);
}
