#include "offroad_scheduler_matching.h"
#include "offroad_projection.h"

#ifdef OFFROAD_HOST_TEST
#define PENDING_REG(type, name, reg) type name
#else
#define PENDING_REG(type, name, reg) register type name __asm__(reg)
#endif

typedef struct OffroadPendingItem {
    u32 next;
    u32 reserved04[9];
    s32 depth[2];
    float position[3];
    u32 reserved3C[6];
    u32 model;
    u32 reserved58;
    u32 renderState;
} OffroadPendingItem;

typedef struct OffroadPendingModel {
    u32 reserved00[8];
    u32 vertices;
    u32 reserved24[2];
    u32 face;
} OffroadPendingModel;

extern u8 D_800D5500;
extern s32 D_8006D0A0;
extern float *D_80100100;
extern volatile float D_800970F0, D_800970F4, D_800970F8;
extern volatile float D_80097100, D_80097104, D_80097108;
extern volatile float D_80097110, D_80097114, D_80097118;
extern float D_80102074, D_80102078, D_80102080, D_80102084, D_80102088;
extern float D_8010208C, D_80102090, D_80102094, D_80102098, D_8010209C;
extern OffroadProjectedRecord D_801033F8[];
extern void func_80013E7C(void *, void *, OffroadProjectedRecord *);

typedef char PendingItemSizeCheck[sizeof(OffroadPendingItem) == 0x60 ? 1 : -1];
typedef char PendingModelSizeCheck[sizeof(OffroadPendingModel) == 0x30 ? 1 : -1];

/* The caller supplies a nonempty list. Links are read after face submission. */
void func_80013C70(void *head) {
    PENDING_REG(u32, savedState, "$19") = D_800D5500;
    PENDING_REG(OffroadPendingItem *, item, "$18") = head;
    PENDING_REG(OffroadPendingModel *, model, "$17");
    PENDING_REG(OffroadProjectedRecord *, output, "$16");
    float *source;
    OffroadProjectedRecord *destination;
    do {
        PENDING_REG(float *, camera, "$2") = D_80100100;
        PENDING_REG(float *, translation, "$4");
        PENDING_REG(float, f0, "$f0");
        PENDING_REG(float, f2, "$f2");
        PENDING_REG(float, f4, "$f4");
        PENDING_REG(float, f6, "$f6");
        PENDING_REG(float, f8, "$f8");
        PENDING_REG(float, f10, "$f10");
        PENDING_REG(float **, sourceArgument, "$5");
        PENDING_REG(s32, countArgument, "$6");
        PENDING_REG(u8 *, depthSlot, "$2");
        PENDING_REG(s32, depthIndex, "$2");
        PENDING_REG(u32, sourceWord, "$2");
        PENDING_REG(OffroadProjectedRecord **, destinationArgument, "$7");
        /* Preserve each float32 product and left-to-right translation sum. */
        f2 = item->position[0];
        f0 = camera[3];
        f0 *= f2;
        f6 = camera[4];
        f2 = item->position[1];
        f6 *= f2;
        f4 = item->position[2];
        f2 = camera[5];
        f2 *= f4;
        f0 += f6;
        f0 += f2;
        f2 = camera[6];
        f0 += f2;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : : "f"(f0) : "$4");
#endif
        translation = &D_80102070[0][3];
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=r"(translation) : "0"(translation), "f"(f0) : "memory");
#endif
        *translation = f0;
        f0 = camera[7];
        f2 = item->position[0];
        f0 *= f2;
        f6 = camera[8];
        f2 = item->position[1];
        f6 *= f2;
        f4 = item->position[2];
        f2 = camera[9];
        f2 *= f4;
        f0 += f6;
        f0 += f2;
        f2 = camera[10];
        f0 += f2;
        D_8010208C = f0;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : : : "memory");
#endif
        f4 = camera[11];
        f0 = item->position[0];
        f4 *= f0;
        f6 = camera[12];
        f0 = item->position[1];
        f6 *= f0;
        f2 = item->position[2];
        f0 = camera[13];
        f0 *= f2;
        f4 += f6;
        f4 += f0;
        f0 = camera[14];
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : : "f"(f0) : "$2", "memory");
#endif
        depthIndex = D_8006D0A0;
        f4 += f0;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=r"(depthIndex) : "0"(depthIndex), "f"(f4));
#endif
        depthIndex *= 4;
        depthSlot = (u8 *)((unsigned long)depthIndex + (unsigned long)item);
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=r"(depthSlot) : "0"(depthSlot), "f"(f4) : "memory");
#endif
        D_8010209C = f4;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : : : "memory");
#endif
        *(s32 *)(depthSlot + 0x28) = (s32)f4;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : : : "memory");
#endif
        /* Shared basis produced by 80012F90; translation remains item-specific. */
        f4 = D_800970F0;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : : "f"(f4) : "$17", "memory");
#endif
        model = (OffroadPendingModel *)(unsigned long)item->model;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=r"(model) : "0"(model), "f"(f4) : "memory");
#endif
        f0 = D_800970F4;
        f2 = D_800970F8;
        sourceArgument = &source;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : : "r"(sourceArgument), "f"(f4), "f"(f0), "f"(f2) : "memory");
#endif
        translation[-3] = f4;
        D_80102074 = f0;
        D_80102078 = f2;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : : : "memory");
#endif
        f0 = D_80097100;
        f2 = D_80097104;
        f4 = D_80097108;
        f6 = D_80097110;
        f8 = D_80097114;
        f10 = D_80097118;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : : "f"(f8), "f"(f10) : "$6", "$16");
#endif
        countArgument = 3;
        output = D_801033F8;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=r"(output) : "0"(output), "r"(countArgument),
                         "f"(f0), "f"(f2), "f"(f4), "f"(f6), "f"(f8), "f"(f10) : "memory");
#endif
        D_80102080 = f0;
        D_80102084 = f2;
        D_80102088 = f4;
        D_80102090 = f6;
        D_80102094 = f8;
        D_80102098 = f10;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : : : "memory", "$7");
#endif
        sourceWord = model->vertices;
        destinationArgument = &destination;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=r"(translation) : "0"(translation), "r"(sourceWord), "r"(destinationArgument));
#endif
        destination = output;
        source = (float *)(unsigned long)sourceWord;
        func_80017370((float (*)[4])(translation - 3), sourceArgument, countArgument, destinationArgument);
        /* Reload face/state after projection, and the link after rendering. */
        D_800D5500 = item->renderState;
        func_80013E7C(item, (void *)(unsigned long)model->face, output);
        head = (void *)(unsigned long)item->next;
        item->next = 0;
        item = head;
    } while (item);
    D_800D5500 = savedState;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
