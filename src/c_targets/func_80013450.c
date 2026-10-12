#include "offroad_scheduler_matching.h"
#include "offroad_projection.h"

/* Register lifetimes and hazard slots are matching constraints; arithmetic stays
 * in C, and the host build omits these constraints. */
#ifdef OFFROAD_HOST_TEST
#define INDEXED_REG(type, name, reg) type name
#define INDEXED_HAZARD(value, before) ((void)0)
#define INDEXED_ADVANCE_AFTER(pointer, before) ((void)0)
#else
#define INDEXED_REG(type, name, reg) register type name __asm__(reg)
#define INDEXED_HAZARD(value, before) \
    __asm__ volatile("nop" : "=f"(value) : "0"(value), "f"(before) : "memory")
#define INDEXED_ADVANCE_AFTER(pointer, before) \
    __asm__ volatile("" : "=r"(pointer) : "0"(pointer), "f"(before) : "memory")
#endif

extern float *D_8007F89C;
extern OffroadProjectedRecord *D_8007F87C;
extern float D_8006D090;

typedef union IndexedProjectionWord {
    float f;
    s32 i;
} IndexedProjectionWord;

/* Full 0x1FC-byte retail span, verified by make indexed-projector.
 * The stream starts with an inclusive last index; retail enters the loop once
 * even for header -1. Output records are selected by vertex index. */
void func_80013450(float incomingHeight, float incomingVertices[][3], const s32 **streamCursor) {
    INDEXED_REG(float *, vertices, "$10") = (float *)incomingVertices;
    INDEXED_REG(const s32 *, stream, "$8");
    INDEXED_REG(float, height, "$f22");
    INDEXED_REG(s32, zOffset, "$11");
    INDEXED_REG(float, one, "$f20");
    INDEXED_REG(s32, last, "$9");
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : "r"(vertices) : "memory");
#endif
    stream = *streamCursor;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=f"(incomingHeight) : "0"(incomingHeight), "r"(stream));
#endif
    height = incomingHeight;
    zOffset = 8;
    one = 1.0f;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(zOffset) : "0"(zOffset));
#endif
    INDEXED_HAZARD(one, one);
    last = *stream++;
    do {
        INDEXED_REG(s32, index, "$4");
        INDEXED_REG(s32, wordIndex, "$5");
        INDEXED_REG(s32, outputOffset, "$5");
        INDEXED_REG(s32, vertexOffset, "$4");
        INDEXED_REG(float *, matrix, "$3");
        INDEXED_REG(float *, vertex, "$4");
        INDEXED_REG(float, x, "$f10");
        INDEXED_REG(float, m0, "$f0");
        INDEXED_REG(float, m1, "$f2");
        INDEXED_REG(float, first, "$f14");
        INDEXED_REG(float, z, "$f8");
        INDEXED_REG(float, m2, "$f0");
        INDEXED_REG(float, third, "$f18");
        INDEXED_REG(volatile IndexedProjectionWord *, destination, "$7");
        INDEXED_REG(float, y, "$f12");
        INDEXED_REG(float, m3, "$f4");
        INDEXED_REG(float, m4, "$f2");
        INDEXED_REG(float, second, "$f16");
        INDEXED_REG(float, m5, "$f0");
        INDEXED_REG(float, otherY, "$f18");
        INDEXED_REG(float, scratch, "$f0");
        INDEXED_REG(float, otherX, "$f16");
        INDEXED_REG(float, m6, "$f0");
        INDEXED_REG(float, otherZ, "$f0");
        INDEXED_REG(float, m7, "$f4");
        INDEXED_REG(float, m8, "$f6");
        INDEXED_REG(float, m9, "$f2");
        INDEXED_REG(float, depth, "$f14");
        INDEXED_REG(float, depthX, "$f18");
        INDEXED_REG(float, m10, "$f0");
        INDEXED_REG(float, depthZ, "$f16");
        INDEXED_REG(float, m11, "$f0");
        INDEXED_REG(float, factor, "$f0");
        INDEXED_REG(float, projectedX, "$f2");
        INDEXED_REG(float, projectedY, "$f0");
        INDEXED_REG(float, outputX, "$f16");
        INDEXED_REG(float, outputY, "$f18");
        INDEXED_REG(s32, integerDepth, "$4");
        INDEXED_REG(s32, halfDepth, "$2");

#ifndef OFFROAD_HOST_TEST
        /* Retail reloads the shared transform, destination and scale each pass. */
        __asm__ volatile("" : : : "memory");
#endif
        index = *stream;
        matrix = D_8007F89C;
        wordIndex = index * 3;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=r"(wordIndex) : "0"(wordIndex));
#endif
        vertexOffset = wordIndex * 4;
        vertex = (float *)((u8 *)vertices + vertexOffset);
        x = vertex[0];
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : : "f"(x) : "memory");
#endif
        m0 = *matrix++;
        m1 = *matrix;
        INDEXED_HAZARD(m0, m1);
        first = m0 * x;
        INDEXED_ADVANCE_AFTER(matrix, first);
        matrix++;
        z = *(float *)(zOffset + (unsigned long)vertex);
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : : "f"(z) : "memory");
#endif
        m2 = *matrix;
        third = m2 * z;
        m2 = vertex[1];
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : : "f"(m2) : "memory");
#endif
        destination = (volatile IndexedProjectionWord *)D_8007F87C;
        outputOffset = wordIndex * 8;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=f"(m2) : "0"(m2), "r"(outputOffset));
#endif
        y = m2 + height;
        INDEXED_ADVANCE_AFTER(matrix, y);
        matrix++;
        m3 = *matrix++;
        INDEXED_HAZARD(m1, m3);
        second = m1 * y;

        /* Retail uses the output's first two words as intermediate float slots. */
        m4 = *matrix;
        destination = (volatile IndexedProjectionWord *)((u8 *)destination + outputOffset);
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=r"(matrix) : "0"(matrix), "r"(destination) : "memory");
#endif
        matrix++;
        destination->f = third;
        m5 = *matrix;
        otherY = m5 * y;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=f"(first) : "0"(first), "f"(otherY));
#endif
        first = first + m3;
        scratch = destination->f;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=f"(first) : "0"(first), "f"(scratch));
#endif
        first = first + second;
        INDEXED_HAZARD(m4, first);
        otherX = m4 * x;
        INDEXED_ADVANCE_AFTER(matrix, otherX);
        matrix++;
        first = first + scratch;
        m6 = *matrix++;
        INDEXED_HAZARD(m6, first);
        otherZ = m6 * z;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : : "f"(otherZ) : "memory");
#endif
        destination->f = first;
        m7 = *matrix;
        destination++;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=r"(matrix) : "0"(matrix), "r"(destination) : "memory");
#endif
        matrix++;
        destination->f = otherX;
        m8 = *matrix++;
        m9 = *matrix;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=f"(otherZ) : "0"(otherZ), "f"(m9));
#endif
        otherZ = otherZ + m7;
        INDEXED_HAZARD(m9, otherZ);
        depth = m9 * y;
        otherZ = otherZ + otherY;
        otherZ = otherZ + otherX;
        INDEXED_HAZARD(m8, otherZ);
        depthX = m8 * x;
        INDEXED_ADVANCE_AFTER(matrix, depthX);
        matrix++;
        destination->f = otherZ;
        m10 = *matrix++;
        depthZ = m10 * z;
        m11 = *matrix;
        depth = depth + m11;
        scratch = depthZ + depthX;
        depth = depth + scratch;
        stream++;
        if (depth < one) depth = one;

        outputX = destination[-1].f;
        outputY = destination->f;
        destination[-1].i = (s32)outputX >> 1;
        destination->i = (s32)outputY >> 1;
#ifndef OFFROAD_HOST_TEST
        /* Keep the shared scale read after the intermediate integer stores. */
        __asm__ volatile("" : : : "memory");
#endif
        factor = D_8006D090 / depth;
        projectedX = outputX * factor;
        last--;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("nop" : "=f"(factor) : "0"(factor), "f"(projectedX), "r"(last));
#endif
        projectedY = outputY * factor;
        integerDepth = (s32)depth;
        halfDepth = integerDepth >> 1;
        destination[1].i = halfDepth;
        destination[2].i = (s32)projectedX >> 1;
        destination[3].i = (s32)projectedY >> 1;
    } while (last >= 0);
    *streamCursor = stream;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
