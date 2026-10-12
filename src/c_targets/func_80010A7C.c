#include "offroad_scheduler_matching.h"

typedef struct PositionStepEntity {
    u8 unknown00[0x70];
    float position[3];
    float motion[3];
} PositionStepEntity;
extern float D_80105EA8;

#ifdef OFFROAD_HOST_TEST
#define CONSTANT_HAZARD(value) ((void)0)
#else
/* Keep the ROM's constant-load hazard slot without encoding the arithmetic. */
#define CONSTANT_HAZARD(value) __asm__ volatile("nop" : "=f"(value) : "0"(value))
#endif

#ifdef OFFROAD_HOST_TEST
#define HAZARD_ONE() 1.0f
#else
/* KMC matching constraint; the original local declaration is unknown. */
#define HAZARD_ONE() ({ register float one __asm__("$f2") = 1.0f; \
    CONSTANT_HAZARD(one); one; })
#endif

#define STEP_AXIS(axis) \
    if (entity->motion[axis] < 0.0f ? HAZARD_ONE() < -entity->motion[axis] : \
        entity->motion[axis] > 1.0f) \
        output[axis] = entity->position[axis] + D_80105EA8 * entity->motion[axis]; \
    else output[axis] = entity->position[axis]

/* Axis-wise dead zone, not a vector-length threshold. */
void func_80010A7C(PositionStepEntity *entity, float *output) {
    STEP_AXIS(0);
    STEP_AXIS(1);
    STEP_AXIS(2);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
