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

/* Build only the 3x3 basis; 80042A80 is the corresponding 3x4 form. */
void func_800433A4(s32 *incomingPhases, float output[][4]) {
    ORIENTATION_REG(s32 *, phases, "$16") = incomingPhases;
    typedef float (*Basis)[4];
    ORIENTATION_REG(Basis, basis, "$17");
    ORIENTATION_REG(float, a, "$f22");
    ORIENTATION_REG(float, b, "$f20");
    ORIENTATION_REG(float, c, "$f0");
    ORIENTATION_REG(float, p, "$f2");
    ORIENTATION_REG(float, q, "$f10");
    ORIENTATION_REG(float, r, "$f6");
    ORIENTATION_REG(float, ba, "$f8");
    ORIENTATION_REG(float, qr, "$f18");
    ORIENTATION_REG(float, qc, "$f16");
    ORIENTATION_REG(float, bp, "$f30");
    ORIENTATION_REG(float, qa, "$f4");
    ORIENTATION_REG(float, pr, "$f26");
    ORIENTATION_REG(float, br, "$f24");
    ORIENTATION_REG(float, minusPC, "$f12");
    ORIENTATION_REG(float, minusBC, "$f20");
    ORIENTATION_REG(float, bac, "$f28");
    ORIENTATION_REG(float, qac, "$f14");
    ORIENTATION_REG(s32, phase, "$4");
    ORIENTATION_REG(float *, companionArgument, "$5");
    float companions[3];
    phase = phases[0];
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : "r"(phase) : "$17");
#endif
    basis = output;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(basis) : "0"(basis), "r"(phase));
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
    qr = q * r;
    ORIENTATION_HAZARD(qr, qr);
    qc = q * c;
    p = companions[0];
    bp = b * p;
    ORIENTATION_HAZARD(bp, bp);
    qa = q * a;
    ORIENTATION_HAZARD(qa, qa);
    pr = p * r;
    ORIENTATION_HAZARD(pr, pr);
    br = b * r;
    ORIENTATION_HAZARD(br, br);
    q *= p;
    minusPC = -p;
    minusPC *= c;
    minusBC = -b;
    minusBC *= c;
    ORIENTATION_HAZARD(minusBC, minusBC);
    bac = ba * c;
    ORIENTATION_HAZARD(bac, bac);
    ba *= r;
    ORIENTATION_HAZARD(ba, ba);
    qac = qa * c;
    qr += bac;
    qc -= ba;
    ORIENTATION_HAZARD(qc, qc);
    qa *= r;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=f"(qa) : "0"(qa));
#endif
    basis[1][2] = a;
    basis[0][2] = bp;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=f"(qac) : "0"(qac), "f"(br));
#endif
    qac -= br;
    basis[1][1] = pr;
    basis[2][2] = q;
    basis[1][0] = minusPC;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=f"(minusBC)
                     : "0"(minusBC), "f"(minusPC), "f"(qa) : "memory");
#endif
    minusBC -= qa;
    basis[0][0] = qr;
    basis[0][1] = qc;
    basis[2][0] = qac;
    basis[2][1] = minusBC;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
