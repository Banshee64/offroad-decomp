/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct Context Context;

typedef struct {
    u8 unk0[0x14];
    u32 flags;
    u8 unk18[0x20 - 0x18];
    u32 unk20;
    u8 unk24[0x58 - 0x24];
    Context *owner;
} Object;

typedef struct {
    u32 unk0;
    u32 flags;
    u8 unk8[0x24 - 0x8];
} Record;

struct Context {
    u32 unk0;
    u32 callback;
    u8 unk8[0x14 - 0x8];
    Object *object;
    u32 unk18;
    Record *records;
    u32 index;
    u32 unk24;
    u32 unk28;
    u32 unk2C;
    u32 unk30;
    u32 unk34;
};

extern u32 D_80102210, D_8007F96C;
extern Context *D_80106000;
extern void func_8002ECEC(void);
extern void func_80043EBC(u32, s32);

/* Finish the current context step: release the context's object (clearing
   its active flag) and schedule the next callback. */
void func_8002EBBC(void)
{
    Context *context = D_80106000;
    Object *object;

    if (D_80102210 != 3) {
        object = context->object;
        if (object->owner == context) {
            object->owner = 0;
            context->object->flags &= ~D_8007F96C;
        }
        func_80043EBC(D_80106000->callback, -1);
        return;
    }
    context->index = 0;
    context->unk28 = 0;
    context->unk2C = 0;
    context->unk30 = 0;
    if (context->records[context->index].flags & 4) {
        context->unk18 = 0;
        context->unk34 = context->object->unk20;
    }
    if (context->records[context->index].flags & 6) {
        Context *current = D_80106000;
        Context *owner;

        object = current->object;
        owner = object->owner;
        if (owner == current) {
            object->owner = 0;
            owner->object->flags &= ~D_8007F96C;
        }
    }
    func_80043EBC((u32)func_8002ECEC, 0);
}
