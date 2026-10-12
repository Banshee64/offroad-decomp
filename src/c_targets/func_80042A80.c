#include "offroad_scheduler_matching.h"

#ifdef OFFROAD_HOST_TEST
#define BASIS_REG(type, name, reg) type name
#define BASIS_HAZARD(value, before) ((void)0)
#else
#define BASIS_REG(type, name, reg) register type name __asm__(reg)
#define BASIS_HAZARD(value, before) \
    __asm__ volatile("nop" : "=f"(value) : "0"(value), "f"(before) : "memory")
#endif

extern float func_8004239C(s32, float *);

/* The lookup returns one component and writes its companion through a pointer. */
void func_80042A80(s32 *incomingParameters, float *incomingPosition, float incomingOutput[][4]) {
    BASIS_REG(s32 *, parameters, "$16") = incomingParameters;
    BASIS_REG(float *, position, "$18") = incomingPosition;
    typedef float (*Matrix)[4];
    BASIS_REG(Matrix, output, "$17");
    BASIS_REG(float, a, "$f22");
    BASIS_REG(float, b, "$f20");
    BASIS_REG(float, c, "$f0");
    BASIS_REG(float, p, "$f12");
    BASIS_REG(float, q, "$f18");
    BASIS_REG(float, r, "$f6");
    BASIS_REG(float, ba, "$f2");
    BASIS_REG(float, qr, "$f14");
    BASIS_REG(float, qc, "$f8");
    BASIS_REG(float, bp, "$f26");
    BASIS_REG(float, qa, "$f10");
    BASIS_REG(float, pr, "$f28");
    BASIS_REG(float, br, "$f30");
    BASIS_REG(float, minusPC, "$f4");
    BASIS_REG(float, bac, "$f24");
    BASIS_REG(float, qac, "$f16");
    BASIS_REG(s32, parameter, "$4");
    BASIS_REG(float *, companionArgument, "$5");
    float companion[3];
    parameter = parameters[0];
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : "r"(parameter) : "$17");
#endif
    output = incomingOutput;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(position), "=r"(output)
                     : "0"(position), "1"(output), "r"(parameter));
#endif
    a = func_8004239C(parameter, &companion[0]);
    c = func_8004239C(parameters[1], &companion[1]);
    parameter = parameters[2];
    companionArgument = &companion[2];
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=f"(c) : "0"(c), "r"(parameter), "r"(companionArgument));
#endif
    b = c;
    c = func_8004239C(parameter, companionArgument);
    BASIS_HAZARD(c, c);
    ba = b * a;
    q = companion[1];
    r = companion[2];
    qr = q * r;
    BASIS_HAZARD(qr, qr);
    qc = q * c;
    p = companion[0];
    bp = b * p;
    BASIS_HAZARD(bp, bp);
    qa = q * a;
    BASIS_HAZARD(qa, qa);
    pr = p * r;
    BASIS_HAZARD(pr, pr);
    br = b * r;
    minusPC = -p;
    minusPC *= c;
    b = -b;
    b *= c;
    BASIS_HAZARD(b, b);
    bac = ba * c;
    BASIS_HAZARD(bac, bac);
    ba *= r;
    BASIS_HAZARD(ba, ba);
    qac = qa * c;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=f"(qr) : "0"(qr), "f"(qac));
#endif
    qr += bac;
    qc -= ba;
    BASIS_HAZARD(qc, qc);
    qa *= r;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : "f"(qa) : "memory");
#endif
    output[0][2] = bp;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=f"(qac) : "0"(qac) : "memory");
#endif
    qac -= br;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : "f"(qac) : "memory");
#endif
    output[0][0] = qr;
    output[0][1] = qc;
    c = position[0];
    BASIS_HAZARD(c, c);
    q *= p;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=f"(b) : "0"(b), "f"(q));
#endif
    b -= qa;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : "f"(q), "f"(b) : "memory");
#endif
    output[1][0] = minusPC;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : : "memory");
#endif
    output[1][1] = pr;
    output[1][2] = a;
    output[0][3] = c;
    c = position[1];
    output[2][0] = qac;
    output[2][1] = b;
    output[2][2] = q;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : : "memory");
#endif
    output[1][3] = c;
    c = position[2];
    output[2][3] = c;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
