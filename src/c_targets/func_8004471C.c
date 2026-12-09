#include "offroad_types.h"

typedef struct {
    u8 pad0[0x4];
    s32 listNext;
    s32 unk8;
    s32 unkC;
    s32 unk10;
    u32 flags;
    u8 pad18[0x18];
    float pos[3];
    s32 angle[3];
    u8 pad48[0x10];
    void *task;
    u8 pad5C[0x4];
    float *aux;
    s32 unk64;
    s32 unk68;
    u8 pad6C[0x8];
    s32 unk74;
    u8 pad78[0xC];
    float unk84;
    u8 pad88[0x4];
    s32 unk8C;
    float unk90;
    u8 pad94[0x4];
    float unk98;
    u8 pad9C[0x4];
    s32 unkA0;
    float unkA4;
    u8 padA8[0x4];
    float unkAC;
    u8 padB0[0x4];
    s32 unkB4;
    float unkB8;
    u8 padBC[0x4];
    float unkC0;
    u8 padC4[0x4];
    s32 unkC8;
    float unkCC;
    u8 padD0[0x4];
    s32 unkD4[3];
    s32 unkE0[3];
} VehObj; /* 0xEC bytes */

/* Reset a model instance without releasing its mesh or free-list linkage. */
void VehObjReset(VehObj *object)
{
    u32 flags = object->flags;
    float *auxiliary = object->aux;
    float height;

    object->unkC = 0;
    object->listNext = 0;
    object->unk8 = 0;
    object->unk10 = 0;
    object->angle[0] = 0;
    object->angle[1] = 0;
    object->angle[2] = 0;
    object->task = 0;
    object->unk64 = 0;
    object->unk68 = 0;
    object->unk74 = 0;
    object->unkE0[0] = 0;
    object->unkE0[1] = 0;
    object->unkE0[2] = 0;
    object->unk8C = 0;
    object->unkA0 = 0;
    object->unkB4 = 0;
    object->unkC8 = 0;
    object->pos[0] = 0;
    object->pos[1] = 0;
    object->pos[2] = 0;
    object->unkD4[0] = 0;
    object->unkD4[1] = 0;
    object->unkD4[2] = 0;
    object->flags = flags & ~0x20000000U;

    height = auxiliary[0];
    object->unk84 = height;
    object->unk90 = height;
    object->unk98 = height;
    object->unkA4 = height;
    height = auxiliary[1];
    object->unkAC = height;
    object->unkB8 = height;
    object->unkC0 = height;
    object->unkCC = height;
}
