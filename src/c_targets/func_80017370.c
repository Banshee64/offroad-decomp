#include "offroad_scheduler_matching.h"

#include "offroad_projection.h"

extern float D_8006D090;

typedef union ProjectionBits {
    u32 u;
    float f;
} ProjectionBits;

#ifdef OFFROAD_HOST_TEST
#define OFFROAD_REG_FLOAT(name, reg) float name
#define OFFROAD_REG_U32(name, reg) u32 name
#define LOAD_PROJECTION_COEFFICIENT(dst, bits) do { \
    ProjectionBits projectionBits; projectionBits.u = (bits); (dst) = projectionBits.f; \
} while (0)
#else
#define OFFROAD_REG_FLOAT(name, reg) register float name __asm__(reg)
#define OFFROAD_REG_U32(name, reg) register u32 name __asm__(reg)
#define LOAD_PROJECTION_COEFFICIENT(dst, bits) \
    __asm__ volatile("mtc1 %1, %0" : "=f"(dst) : "r"(bits))
#endif

#ifdef OFFROAD_HOST_TEST
#define PROJECTION_ORDER_BARRIER(value) ((void)0)
#else
#define PROJECTION_ORDER_BARRIER(value) \
    __asm__ volatile("" : : "f"(value) : "memory")
#endif

#define PROJECTION_WORD(matrix, offset) (*(u32 *)(void *)((u8 *)(matrix) + (offset)))

/* The count argument is an inclusive last index; the sixth output word is untouched. */
void func_80017370(float matrix[][4], float **sourceCursor, int last,
                   OffroadProjectedRecord **destinationCursor) {
    float *source = *sourceCursor;
    OffroadProjectedRecord *destination = *destinationCursor;
    OFFROAD_REG_U32(m00Bits, "$12") = PROJECTION_WORD(matrix, 0x00);
    OFFROAD_REG_U32(m01Bits, "$11") = PROJECTION_WORD(matrix, 0x04);
    OFFROAD_REG_U32(m02Bits, "$10") = PROJECTION_WORD(matrix, 0x08);
    OFFROAD_REG_FLOAT(m10, "$f30") = matrix[1][0];
    OFFROAD_REG_FLOAT(m11, "$f28") = matrix[1][1];
    OFFROAD_REG_FLOAT(m12, "$f26") = matrix[1][2];
    OFFROAD_REG_FLOAT(m20, "$f24") = matrix[2][0];
    OFFROAD_REG_U32(m21Bits, "$14") = PROJECTION_WORD(matrix, 0x24);
    OFFROAD_REG_FLOAT(m22, "$f20");
    OFFROAD_REG_FLOAT(coefficient, "$f22");
    OFFROAD_REG_FLOAT(first, "$f8");
    OFFROAD_REG_FLOAT(second, "$f2");
    OFFROAD_REG_FLOAT(third, "$f0");
    OFFROAD_REG_FLOAT(termM11, "$f4");
    OFFROAD_REG_FLOAT(termM12, "$f6");
    OFFROAD_REG_FLOAT(termM01, "$f10");
    OFFROAD_REG_FLOAT(termM02, "$f12");
#ifdef OFFROAD_HOST_TEST
    float tx, ty, tz, scale;
#else
    register float tx __asm__("$f14");
    register float ty __asm__("$f16");
    register float tz __asm__("$f18");
    register float scale __asm__("$f12");
#endif
#ifdef OFFROAD_HOST_TEST
    float one, zeroValue;
#else
    register float one __asm__("$f10");
    register float zeroValue __asm__("$f20");
#endif
    int savedLast;
#ifdef OFFROAD_HOST_TEST
    m22 = matrix[2][2];
#else
    __asm__ volatile("lwc1 %0, 0x28(%1)" : "=f"(m22) : "r"(matrix));
#endif
    savedLast = last;
    for (; last >= 0;) {
#ifdef OFFROAD_HOST_TEST
        float x, y, z;
#else
        register float x __asm__("$f14");
        register float y __asm__("$f16");
        register float z __asm__("$f18");
#endif
        x = source[0];
        LOAD_PROJECTION_COEFFICIENT(coefficient, m00Bits);
        first = x * coefficient;
        __asm__ volatile("nop" : : "f"(first) : "memory");
        second = x * m10;
        y = source[1];
        __asm__ volatile("nop" : : "f"(y) : "memory");
        termM11 = y * m11;
        z = source[2];
        __asm__ volatile("nop" : : "f"(z) : "memory");
        termM12 = z * m12;
        __asm__ volatile("nop" : : "f"(termM12) : "memory");
        third = x * m20;
        LOAD_PROJECTION_COEFFICIENT(coefficient, m01Bits);
        termM01 = y * coefficient;
        LOAD_PROJECTION_COEFFICIENT(coefficient, m02Bits);
        termM02 = z * coefficient;
        second = second + termM11;
        LOAD_PROJECTION_COEFFICIENT(coefficient, m21Bits);
        __asm__ volatile("nop" : : "f"(coefficient) : "memory");
        first = first + termM01;
        __asm__ volatile("nop" : : "f"(first) : "memory");
        termM11 = y * coefficient;
        second = second + termM12;
        __asm__ volatile("" : : "f"(second) : "memory");
        first = first + termM02;
        __asm__ volatile("nop" : : "f"(first) : "memory");
        termM12 = z * m22;
        third = third + termM11;
        source += 3;
        last--;
        third = third + termM12;
        destination->f[0] = first;
        destination->f[1] = second;
        destination->f[2] = third;
        destination++;
    }
    *sourceCursor = source;
    destination = *destinationCursor;
#ifdef OFFROAD_HOST_TEST
    last = savedLast;
#else
    __asm__ volatile("addu %0, %1, $0" : "=r"(last) : "r"(savedLast));
#endif
    tx = matrix[0][3];
    ty = matrix[1][3];
    tz = matrix[2][3];
    scale = D_8006D090;
    if (last < 0) goto done;
    one = 1.0f;
    __asm__ volatile("nop" : : "f"(one) : "memory");
    zeroValue = 0.0f;
    for (; last >= 0; last--) {
#ifdef OFFROAD_HOST_TEST
        float x, y, depth;
        float scratch;
        float projectedX, projectedY;
        int halfDepth;
        int integerDepth;
        int integerX;
#else
        register float x __asm__("$f6");
        register float y __asm__("$f8");
        register float depth __asm__("$f4");
        register float scratch __asm__("$f0");
        register float projectedX __asm__("$f4");
        register float projectedY __asm__("$f2");
        register int halfDepth __asm__("$4");
        register int integerDepth __asm__("$2");
        register int integerX __asm__("$2");
#endif
        int negative;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("nop" : : "f"(zeroValue) : "memory");
#endif
        scratch = destination->f[2];
        depth = scratch + tz;
        PROJECTION_ORDER_BARRIER(depth);
        scratch = destination->f[0];
        x = scratch + tx;
        PROJECTION_ORDER_BARRIER(x);
        scratch = destination->f[1];
#ifndef OFFROAD_HOST_TEST
        /* Let the compare precede this slot, but keep its v0 constant after it. */
        __asm__("nop" : "=f"(scratch) : "0"(scratch), "f"(x) : "$2");
#endif
        y = scratch + ty;
        negative = x < zeroValue;
        /* Retail selects the near-depth sign from X, not from depth. */
#ifdef OFFROAD_HOST_TEST
        scratch = depth < 0.0f ? -depth : depth;
#else
        __asm__("abs.s %0,%1" : "=f"(scratch) : "f"(depth));
#endif
        if (scratch < one) {
            depth = one;
            if (negative) depth = -1.0f;
#ifndef OFFROAD_HOST_TEST
            __asm__("nop" : "=f"(depth) : "0"(depth));
#endif
        }
        scratch = scale / depth;
        PROJECTION_ORDER_BARRIER(scratch);
        integerDepth = (int)depth;
#ifndef OFFROAD_HOST_TEST
        __asm__("" : "=r"(integerDepth) : "0"(integerDepth));
#endif
        halfDepth = integerDepth >> 1;
        integerX = (int)x;
#ifndef OFFROAD_HOST_TEST
        __asm__("nop\n\tnop" : "=f"(x) : "0"(x), "r"(integerX), "f"(scratch));
#endif
        destination->i[0] = integerX >> 1;
        projectedX = x * scratch;
        destination->i[1] = (int)y >> 1;
        projectedY = y * scratch;
        if (halfDepth > 32767) halfDepth = 32767;
        destination->i[2] = halfDepth;
        destination->i[3] = (int)projectedX >> 1;
        destination->i[4] = (int)projectedY >> 1;
        destination++;
    }
done:
    *destinationCursor = destination;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
