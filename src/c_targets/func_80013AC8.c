#include "offroad_scheduler_matching.h"
#include "offroad_projection.h"
#include "offroad_model_geometry.h"

#ifdef OFFROAD_HOST_TEST
#define PLANE_REG(type, name, reg) type name
#define PLANE_HAZARD(value, before) ((void)0)
#else
#define PLANE_REG(type, name, reg) register type name __asm__(reg)
#define PLANE_HAZARD(value, before) \
    __asm__ volatile("nop" : "=f"(value) : "0"(value), "f"(before) : "memory")
#endif

extern float *D_80100100;
extern float D_801067F0[3][4];
extern float D_801067F4, D_80106804, D_8010680C, D_80106814, D_8010681C;
extern float D_8010207C, D_8010208C, D_8010209C;
extern u8 D_800D5500;
extern OffroadProjectedRecord D_801033F8[];
extern void func_80013E7C(void *, void *, OffroadProjectedRecord *);

/* Plane-gated model dispatch; the selected record is always at argument +0x1C. */
void func_80013AC8(void *incomingOwner, OffroadModelSubmesh *incomingModel) {
    PLANE_REG(void *, owner, "$19") = incomingOwner;
    PLANE_REG(float *, camera, "$4") = D_80100100;
    PLANE_REG(OffroadModelSubmesh *, model, "$17") = incomingModel;
    PLANE_REG(float *, translation, "$5") = &D_801067F0[0][3];
    PLANE_REG(u32, savedState, "$18");
    typedef float (*Matrix)[4];
    PLANE_REG(Matrix, product, "$16");
    PLANE_REG(s32, last, "$16");
    PLANE_REG(u8 *, face, "$17");
    PLANE_REG(float, f0, "$f0");
    PLANE_REG(float, f2, "$f2");
    PLANE_REG(float, f4, "$f4");
    PLANE_REG(float, f6, "$f6");
    PLANE_REG(float, f8, "$f8");
    PLANE_REG(Matrix, matrixArgument, "$4");
    PLANE_REG(float **, sourceArgument, "$5");
    PLANE_REG(OffroadProjectedRecord **, destinationArgument, "$7");
    PLANE_REG(u32, sourceWord, "$3");
    float *source;
    OffroadProjectedRecord *destination;

    /* Retail groups the signed plane sum as Z + (X + Y), rounded to float32. */
    f2 = *translation;
    f0 = camera[15];
    f0 -= f2;
    f8 = D_801067F4;
    f4 = camera[16];
    PLANE_HAZARD(f8, f4);
    f8 *= f0;
    f0 = D_8010680C;
    f4 -= f0;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : "f"(f4) : "$f6");
#endif
    f6 = D_80106804;
    f2 = camera[17];
    f0 = D_8010681C;
    PLANE_HAZARD(f6, f0);
    f6 *= f4;
    f2 -= f0;
    f0 = D_80106814;
    f0 *= f2;
    f8 += f6;
    f0 += f8;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : "f"(f0) : "$f2");
#endif
    f2 = 0.0f;
    PLANE_HAZARD(f2, f0);
    savedState = D_800D5500;
#ifndef OFFROAD_HOST_TEST
    /* IDO carries this FP condition across the state-byte update. */
    __asm__ volatile("c.lt.s $f0, $f2\n\tnop\n\tnop" : : "f"(f0), "f"(f2));
#endif
    D_800D5500 = 0x80;
#ifdef OFFROAD_HOST_TEST
    camera += 3;
    if (!(f0 < f2)) {
#else
    __asm__ volatile(".set noreorder\n\tbc1t L80013AC8_culled\n\taddiu $4, $4, 0xc\n\t.set reorder");
#endif
        translation -= 3;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=r"(translation) : "0"(translation) : "$16");
#endif
        product = D_80102070;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=r"(product) : "0"(product));
#endif
        func_8001317C((Matrix)camera, (Matrix)translation, product);
        {
            /* Matrix composition can change the global camera pointer. */
            PLANE_REG(float *, currentCamera, "$2") = D_80100100;
            f0 = D_8010207C;
            f2 = currentCamera[6];
            f0 += f2;
            D_8010207C = f0;
#ifndef OFFROAD_HOST_TEST
            __asm__ volatile("" : : : "memory");
#endif
            f0 = D_8010208C;
            f2 = currentCamera[10];
            f0 += f2;
            D_8010208C = f0;
#ifndef OFFROAD_HOST_TEST
            __asm__ volatile("" : : : "memory");
#endif
            f0 = D_8010209C;
            f2 = currentCamera[14];
            f0 += f2;
#ifndef OFFROAD_HOST_TEST
            __asm__ volatile("" : : "f"(f0) : "$4", "$5");
#endif
            matrixArgument = product;
            sourceArgument = &source;
#ifndef OFFROAD_HOST_TEST
            __asm__ volatile("" : : "r"(matrixArgument), "r"(sourceArgument), "f"(f0) : "memory");
#endif
            D_8010209C = f0;
        }
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : : : "memory");
#endif
        last = model->lods[0].vertexLast;
        sourceWord = model->lods[0].vertexSource;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : : "r"(last), "r"(sourceWord) : "$7");
#endif
        destinationArgument = &destination;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : : "r"(destinationArgument) : "$2");
#endif
        destination = D_801033F8;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : : : "$6", "memory");
#endif
        source = (float *)(unsigned long)sourceWord;
        func_80017370(matrixArgument, sourceArgument, last, destinationArgument);
        last = model->lods[0].faceLast;
        face = (u8 *)(unsigned long)model->lods[0].faceDescriptors;
#ifndef OFFROAD_HOST_TEST
        /* Prevent the assembler from moving the face load into the branch slot. */
        __asm__ volatile(".set noreorder\n\t.set reorder" : "=r"(last) : "0"(last), "r"(face));
#endif
        for (; last >= 0; last--) {
            func_80013E7C(owner, face, D_801033F8);
            face += 24;
        }
#ifdef OFFROAD_HOST_TEST
    }
#else
    __asm__ volatile("L80013AC8_culled:");
#endif
    /* Even a culled model briefly installs 0x80, then restores the entry byte. */
    D_800D5500 = savedState;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
