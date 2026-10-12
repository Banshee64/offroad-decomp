#include "offroad_scheduler_matching.h"
#include "offroad_model_geometry.h"
#include "offroad_projection.h"

#ifdef OFFROAD_HOST_TEST
#define WHEEL_REG(type, name, reg) type name
#else
#define WHEEL_REG(type, name, reg) register type name __asm__(reg)
#endif

typedef struct OffroadWheelModel {
    float headerValue;
    u32 reserved04[6];
    OffroadModelLodRecord lods[OFFROAD_SUBMESH_LOD_COUNT];
} OffroadWheelModel;

typedef struct OffroadWheelDescriptor {
    float x, y;
    u32 model;
    u32 pending;
    u32 reserved10;
} OffroadWheelDescriptor;
typedef char WheelDescriptorSizeCheck[sizeof(OffroadWheelDescriptor) == 20 ? 1 : -1];

extern s32 D_8007F7F4, D_8007F7C4;
extern OffroadProjectedRecord D_801033F8[];
extern void func_80014820(u8 *, void *, OffroadProjectedRecord *);
extern void func_80013E7C(u8 *, void *, OffroadProjectedRecord *);
extern void func_80013C70(void *);

/* The third argument points to a wheel descriptor on entry. Its home slot is
 * then reused as a typed projection cursor, and finally a pending-field pointer. */
void func_80013908(float height, void *unusedResource,
                   OffroadProjectedRecord *incomingScratch, float incomingTransform[][4], u8 *volatile incomingOwner) {
    WHEEL_REG(OffroadWheelDescriptor *, incoming, "$3") = (OffroadWheelDescriptor *)incomingScratch;
    WHEEL_REG(OffroadWheelModel *, model, "$17") = (OffroadWheelModel *)(unsigned long)incoming->model;
    WHEEL_REG(s32, lodIndex, "$19") = D_8007F7F4;
    WHEEL_REG(s32, lodOffset, "$2");
    WHEEL_REG(u8 *, selected, "$19");
    WHEEL_REG(u32 *, scan, "$17");
    WHEEL_REG(u8 *, owner, "$21");
    WHEEL_REG(OffroadWheelDescriptor *, wheel, "$20");
    WHEEL_REG(OffroadProjectedRecord *, output, "$22");
    typedef float (*Matrix)[4];
    WHEEL_REG(Matrix, left, "$4") = D_80103BB8;
    WHEEL_REG(Matrix, transform, "$5") = incomingTransform;
    WHEEL_REG(Matrix, product, "$16") = D_80102070;
    WHEEL_REG(Matrix, productArgument, "$6") = product;
    WHEEL_REG(float, headerValue, "$f0");
    WHEEL_REG(float, tx, "$f6");
    WHEEL_REG(float, ty, "$f2");
    WHEEL_REG(float, tz, "$f0");
    WHEEL_REG(float, translation, "$f4");
    WHEEL_REG(float **, sourceArgument, "$5");
    WHEEL_REG(OffroadProjectedRecord **, destinationArgument, "$7");
    WHEEL_REG(s32, countArgument, "$6");
    WHEEL_REG(u32, sourceWord, "$2");
    struct {
        float *source;
    } cursors;
    WHEEL_REG(u8 *, face, "$16");
    WHEEL_REG(s32, last, "$18");
    WHEEL_REG(u32, pending, "$19");

#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=m"(incomingScratch) : "m"(incomingScratch));
    __asm__ volatile("" : : "r"(left), "r"(transform), "r"(productArgument));
#endif
    headerValue = model->headerValue;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=f"(headerValue) : "0"(headerValue) : "memory");
#endif
    owner = incomingOwner;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(model) : "0"(model), "r"(owner));
#endif
    scan = (u32 *)((u8 *)model + OFFROAD_SUBMESH_LOD_OFFSET);
    D_8007F7C4 = (s32)headerValue;
    headerValue = incoming->x;
    lodIndex = lodIndex + lodIndex * 4;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(lodIndex) : "0"(lodIndex));
#endif
    transform[0][3] = headerValue;
    headerValue = incoming->y;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(lodIndex) : "0"(lodIndex), "f"(headerValue));
#endif
    lodOffset = lodIndex * 4;
    selected = (u8 *)scan + lodOffset;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(selected) : "0"(selected));
#endif
    transform[2][3] = height;
    transform[1][3] = headerValue;
    func_8001317C(left, transform, productArgument);
    wheel = (OffroadWheelDescriptor *)incomingScratch;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(wheel) : "0"(wheel));
#endif
    scan = (u32 *)selected;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(scan) : "0"(scan));
#endif
    output = D_801033F8;
    incomingScratch = output;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=m"(incomingScratch) : "m"(incomingScratch), "r"(output));
#endif
    tx = D_80102070[0][3];
    headerValue = D_80103BB8[0][3];
    selected -= OFFROAD_SUBMESH_LOD_OFFSET;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(selected) : "0"(selected), "f"(tx), "f"(headerValue) : "memory");
#endif
    ty = D_80102070[1][3];
    translation = D_80103BB8[1][3];
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=f"(tx), "=f"(translation)
                     : "0"(tx), "1"(translation), "f"(ty) : "memory");
#endif
    tx += headerValue;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(scan) : "0"(scan), "f"(tx) : "memory");
#endif
    last = *scan++;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(scan) : "0"(scan), "r"(last), "f"(tx) : "memory");
#endif
    tz = D_80102070[2][3];
    ty += translation;
    translation = D_80103BB8[2][3];
    left = product;
    sourceArgument = &cursors.source;
    tz += translation;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : "f"(tz) : "$7");
#endif
    destinationArgument = &incomingScratch;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : "r"(left), "r"(sourceArgument), "r"(destinationArgument), "f"(tz) : "memory");
#endif
    D_80102070[0][3] = tx;
    D_80102070[1][3] = ty;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : : "memory");
#endif
    D_80102070[2][3] = tz;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : : "memory", "$6");
#endif
    sourceWord = *scan;
    countArgument = last;
    scan += 2;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(scan) : "0"(scan), "r"(sourceWord), "r"(countArgument));
#endif
    cursors.source = (float *)(unsigned long)sourceWord;
    func_80017370(left, sourceArgument, countArgument, destinationArgument);
    last = scan[0];
    face = (u8 *)(unsigned long)scan[1];
    /* The batch renderer expects the selected record minus the header size. */
    if (*(s32 *)(selected + OFFROAD_SUBMESH_LOD_OFFSET) < 32) {
        func_80014820(owner, selected, output);
    } else {
        for (; last >= 0; last--) {
            func_80013E7C(owner, face, D_801033F8);
            face += 24;
        }
    }
    /* Retail reuses the incoming pointer's home slot for the pending field. */
    incomingScratch = (OffroadProjectedRecord *)&wheel->pending;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=m"(incomingScratch) : "m"(incomingScratch));
#endif
    pending = wheel->pending;
    wheel->pending = 0;
    if (pending) func_80013C70((void *)(unsigned long)pending);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
