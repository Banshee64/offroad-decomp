/* kmc-flags: -g */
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
extern MovementStage *D_80103AFC;
extern float *D_8007F8C8, *D_80103AF0;
extern MovementDescriptor *D_8012C2D4;
extern u8 *D_80090490;
extern int D_80101F5C;
extern MovementBounds *D_8012C264;
extern float D_80095F9C, D_8015E5D8;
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

/* Publish the entity's stage, descriptor, bounds and record globals, damp a
   flagged entity, then run the six collision passes on a proposed move and
   commit it unless one of them reports a hit. */
int func_80010C1C(MovementEntity *entity) {
    MovementVector *proposed;
    int result;

    D_80101F5C = entity->stage;
    D_80090490 = D_80103AFC[D_80101F5C].data + 0x28;
    D_8012C2D4 = entity->descriptor;
    D_8012C264 = D_8012C2D4->shape;
    D_80103AF0 = D_8007F8C8 + entity->index * 12;
    D_80095F9C = D_8012C264->radius;
    D_8015E5D8 = D_80095F9C * D_80095F9C;
    D_8010010C = func_8004239C(D_8012C2D4->angle, &D_80103948);
    if (entity->flags & 0x04000000) {
        entity->motion.f[0] *= 0.95f;
        entity->motion.f[2] *= 0.95f;
        if (entity->motion.f[1] > 0.0f) entity->motion.f[1] *= 0.95f;
    }
    proposed = &D_80096310;
    func_80010A7C(entity, proposed);
    result = func_80009C68(entity, proposed);
    result |= func_8000FC1C(entity, proposed);
    result |= func_80007B5C(entity, proposed);
    result |= func_8000B570(entity, proposed);
    result |= func_8000AB34(entity, proposed);
    result |= func_8000DA7C(entity, proposed);
    if (result) func_80010A7C(entity, &entity->position);
    else entity->position = *proposed;
    func_80010330(entity);
    return result;
}
