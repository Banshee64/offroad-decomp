/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
#include "offroad_racer.h"
extern float gPhysicsStep;

#define CONSTANT_HAZARD(value) ((void)0)

#define HAZARD_ONE() 1.0f

#define STEP_AXIS(axis) \
    if (entity->vel.axis < 0.0f ? HAZARD_ONE() < -entity->vel.axis : \
        entity->vel.axis > 1.0f) \
        output->axis = entity->pos.axis + gPhysicsStep * entity->vel.axis; \
    else output->axis = entity->pos.axis

/* Axis-wise dead zone, not a vector-length threshold. */
void RacerStepPosition(Racer *entity, RacerVec3 *output) {
    STEP_AXIS(x);
    STEP_AXIS(y);
    STEP_AXIS(z);
}
