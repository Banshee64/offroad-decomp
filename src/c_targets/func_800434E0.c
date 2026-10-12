#include "offroad_scheduler_matching.h"

#ifdef OFFROAD_HOST_TEST
#define ORIENTATION_REG(type, name, reg) type name
#define ORIENTATION_HAZARD(value, before) ((void)0)
#else
#define ORIENTATION_REG(type, name, reg) register type name __asm__(reg)
#define ORIENTATION_HAZARD(value, before) \
    __asm__ volatile("nop" : "=f"(value) : "0"(value), "f"(before) : "memory")
#endif

extern float func_8004239C(s32, float *);

/* Rotate an integer vector by the three-angle basis and truncate with a bias. */
void func_800434E0(s32 *incomingOutput, s32 *incomingVector, s32 *incomingPhases) {
    ORIENTATION_REG(s32 *, output, "$18") = incomingOutput;
    ORIENTATION_REG(s32 *, phases, "$16") = incomingPhases;
    ORIENTATION_REG(s32 *, vector, "$17");
    ORIENTATION_REG(s32, phase, "$4");
    ORIENTATION_REG(float *, companionArgument, "$5");
    ORIENTATION_REG(float, a, "$f22");
    ORIENTATION_REG(float, b, "$f20");
    ORIENTATION_REG(float, c, "$f0");
    ORIENTATION_REG(float, p, "$f2");
    ORIENTATION_REG(float, q, "$f10");
    ORIENTATION_REG(float, r, "$f6");
    ORIENTATION_REG(float, ba, "$f4");
    ORIENTATION_REG(float, qa, "$f8");
    ORIENTATION_REG(float, row0x, "$f24");
    ORIENTATION_REG(float, row0y, "$f16");
    ORIENTATION_REG(float, row0z, "$f30");
    ORIENTATION_REG(float, row1x, "$f12");
    ORIENTATION_REG(float, row1y, "$f28");
    ORIENTATION_REG(float, br, "$f18");
    ORIENTATION_REG(float, bac, "$f26");
    ORIENTATION_REG(float, row2x, "$f14");
    ORIENTATION_REG(float, bias, "$f8");
    float matrix[3][4];
    float companions[3];
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(output), "=r"(phases) : "0"(output), "1"(phases));
#endif
    phase = phases[0];
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : "r"(phase) : "$17");
#endif
    vector = incomingVector;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(vector) : "0"(vector), "r"(phase));
#endif
    a = func_8004239C(phase, &companions[0]);
    c = func_8004239C(phases[1], &companions[1]);
    phase = phases[2];
    companionArgument = &companions[2];
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=f"(c) : "0"(c), "r"(phase), "r"(companionArgument));
#endif
    b = c;
    c = func_8004239C(phase, companionArgument);
    ORIENTATION_HAZARD(c, c);
    ba = b * a;
    q = companions[1];
    r = companions[2];
    row0x = q * r;
    ORIENTATION_HAZARD(row0x, row0x);
    row0y = q * c;
    p = companions[0];
    row0z = b * p;
    ORIENTATION_HAZARD(row0z, row0z);
    row1x = p * c;
    ORIENTATION_HAZARD(row1x, row1x);
    qa = q * a;
    ORIENTATION_HAZARD(qa, qa);
    row1y = p * r;
    ORIENTATION_HAZARD(row1y, row1y);
    br = b * r;
    ORIENTATION_HAZARD(br, br);
    b *= c;
    ORIENTATION_HAZARD(b, b);
    q *= p;
    ORIENTATION_HAZARD(q, q);
    bac = ba * c;
    ORIENTATION_HAZARD(bac, bac);
    ba *= r;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=f"(ba) : "0"(ba) : "memory");
#endif
    row0x += bac;
    ORIENTATION_HAZARD(row0x, row0x);
    row2x = qa * c;
    row0y -= ba;
    matrix[1][2] = a;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=f"(row1x) : "0"(row1x), "f"(row0y) : "memory");
#endif
    row1x = -row1x;
    ORIENTATION_HAZARD(row1x, row1x);
    qa *= r;
    b = -b;
    matrix[0][2] = row0z;
    row2x -= br;
    matrix[1][1] = row1y;
    matrix[2][2] = q;
    matrix[1][0] = row1x;
    b -= qa;
    matrix[0][0] = row0x;
    matrix[0][1] = row0y;
    matrix[2][0] = row2x;
    matrix[2][1] = b;
    bias = 0.01f;
    output[0] = (s32)((float)vector[0] * matrix[0][0] + (float)vector[1] * matrix[0][1]
                      + (float)vector[2] * matrix[0][2] + bias);
    output[1] = (s32)((float)vector[0] * matrix[1][0] + (float)vector[1] * matrix[1][1]
                      + (float)vector[2] * matrix[1][2] + bias);
    output[2] = (s32)((float)vector[0] * matrix[2][0] + (float)vector[1] * matrix[2][1]
                      + (float)vector[2] * matrix[2][2] + bias);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
