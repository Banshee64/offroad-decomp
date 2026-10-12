#include "offroad_scheduler_matching.h"

typedef union MovementVector {
    float f[3];
    u32 words[3];
} MovementVector;
typedef struct MovementDescriptor {
    u8 unknown00[0x40];
    u32 angle;
    u8 unknown44[0x10];
    float *shape;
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
typedef struct MovementRecord { u8 bytes[0x30]; } MovementRecord;
#ifndef OFFROAD_HOST_TEST
typedef char MovementEntitySize[(sizeof(MovementEntity) == 0x88) ? 1 : -1];
typedef char MovementDescriptorSize[(sizeof(MovementDescriptor) == 0x58) ? 1 : -1];
typedef char MovementStageSize[(sizeof(MovementStage) == 0x10) ? 1 : -1];
#endif
extern MovementStage *D_80103AFC;
extern MovementRecord *D_8007F8C8, *D_80103AF0;
extern MovementDescriptor *D_8012C2D4;
extern u8 *D_80090490;
extern int D_80101F5C;
extern float *D_8012C264, D_80095F9C, D_8015E5D8;
extern float D_80103948, D_8010010C;
extern MovementVector D_80096310;
extern float func_8004239C(u32, float *);
extern void func_80010A7C(MovementEntity *, MovementVector *);
extern int func_80009C68(MovementEntity *, MovementVector *);
extern int func_8000FC1C(MovementEntity *, MovementVector *);
extern int func_80007B5C(MovementEntity *, MovementVector *);
extern int func_8000B570(MovementEntity *, MovementVector *);
extern int func_8000AB34(MovementEntity *, MovementVector *);
extern int func_8000DA7C(MovementEntity *, MovementVector *);
extern void func_80010330(MovementEntity *);

#ifndef OFFROAD_HOST_TEST
__asm__(".set nomove");
#endif

/* Experimental: register/barrier constraints match the setup prefix only.
 * Damping scheduling still differs; this is not an active ROM replacement. */
int func_80010E04(MovementEntity *entity) {
#ifdef OFFROAD_HOST_TEST
    MovementDescriptor *descriptor;
    float *shape, *cosine;
    u8 *data;
#else
    register MovementDescriptor *descriptor __asm__("$6");
    register float *shape __asm__("$6"), *cosine __asm__("$5");
    register u8 *data __asm__("$7");
#endif
    int result;
#ifdef OFFROAD_HOST_TEST
    int index, stage;
    MovementStage *stages, *selected;
#else
    register int index __asm__("$3");
    register int stage __asm__("$2");
    register MovementStage *stages __asm__("$3");
    register MovementStage *selected __asm__("$2");
#endif
    u32 angle;
#ifdef OFFROAD_HOST_TEST
    float radius, radiusSquared;
    int offset;
    MovementRecord *base;
#else
    register float radius __asm__("$f0"), radiusSquared __asm__("$f2");
    register int offset __asm__("$2");
    register MovementRecord *base __asm__("$3");
#endif
    MovementVector *proposed;
    SCHEDULER_RESULT(int, returned);
    descriptor = entity->descriptor;
    stage = entity->stage;
    stages = D_80103AFC;
    angle = descriptor->angle;
    D_80101F5C = stage;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : "r"(stage), "r"(stages), "r"(angle) : "memory");
#endif
    selected = (MovementStage *)((unsigned long)stage * sizeof(MovementStage) +
                                (unsigned long)stages);
    index = entity->index;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : "r"(selected), "r"(index) : "memory");
#endif
    data = selected->data;
    cosine = &D_80103948;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : "r"(descriptor), "r"(data), "r"(cosine),
                     "r"(angle), "r"(index) : "memory");
#endif
    D_8012C2D4 = descriptor;
    shape = descriptor->shape;
    offset = index * 3;
    radius = shape[0];
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(offset) : "0"(offset), "f"(radius) : "memory");
#endif
    base = D_8007F8C8;
    offset *= 16;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("nop" : "=f"(radius) : "0"(radius),
                     "r"(offset), "r"(base) : "memory");
#endif
    radiusSquared = radius * radius;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(data) : "0"(data), "f"(radiusSquared) : "memory");
#endif
    D_80090490 = data + 0x28;
    D_8012C264 = shape;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(base), "=r"(offset) : "0"(base), "1"(offset) : "memory");
#endif
    base = (MovementRecord *)((u8 *)base + offset);
    D_80103AF0 = base;
    D_80095F9C = radius;
    D_8015E5D8 = radiusSquared;
    __asm__ volatile("" : : : "memory");
    D_8010010C = func_8004239C(angle, cosine);
    if (entity->flags & 0x04000000) {
#ifdef OFFROAD_HOST_TEST
        entity->motion.f[0] *= 0.95f;
        entity->motion.f[2] *= 0.95f;
        if (entity->motion.f[1] > 0.0f) entity->motion.f[1] *= 0.95f;
#else
        register float dampedX __asm__("$f4");
        register float dampedZ __asm__("$f2");
        register float vertical __asm__("$f6");
        register float zero __asm__("$f0");
        register float scale __asm__("$f8");

        dampedX = entity->motion.f[0];
        scale = 0.95f;
        dampedX *= scale;
        dampedZ = entity->motion.f[2];
        dampedZ *= scale;
        __asm__ volatile("" : : "f"(dampedZ));
        vertical = entity->motion.f[1];
        zero = 0.0f;
        __asm__ volatile("c.lt.s $f0, $f6\n\tnop\n\tnop" : : "f"(zero), "f"(vertical));
        entity->motion.f[0] = dampedX;
        __asm__ volatile(".set noreorder\n\tbc1f L80010E04_damping_done\n\tswc1 $f2, 0x84($16)\n\tnop\n\t.set reorder");
        {
            register float dampedY __asm__("$f0");
            dampedY = vertical * scale;
            entity->motion.f[1] = dampedY;
        }
#endif
    }
#ifndef OFFROAD_HOST_TEST
    {
        register MovementEntity *callEntity __asm__("$4") = entity;
        __asm__ volatile("L80010E04_damping_done:" : : "r"(callEntity));
    }
#endif
    proposed = &D_80096310;
    func_80010A7C(entity, proposed);
    result = func_80009C68(entity, proposed);
    result |= func_8000FC1C(entity, proposed);
    if (result) func_80010A7C(entity, &entity->position);
    else entity->position = *proposed;
    func_80010330(entity);
    returned = result;
    SCHEDULER_RETURN_BARRIER(returned);
    return returned;
}
SCHEDULER_RETURN_TAIL();
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif
#ifndef OFFROAD_HOST_TEST
__asm__("nop");
#endif
