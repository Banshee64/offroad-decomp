#include "offroad_scheduler_matching.h"

#ifdef OFFROAD_HOST_TEST
#define OFFROAD_REGISTER(name)
#else
#define OFFROAD_REGISTER(name) __asm__(name)
#endif

/* Low-word arithmetic preserves the MIPS determinant's wraparound behavior. */
int func_80015084(int *a, int *b, int *c, int *d) {
    register int *left OFFROAD_REGISTER("$10") = a;
    register int *second OFFROAD_REGISTER("$9") = b;
    register unsigned int first OFFROAD_REGISTER("$8");
    unsigned int cy, by;
    register unsigned int ax OFFROAD_REGISTER("$12");
    register unsigned int bx OFFROAD_REGISTER("$3");
    register unsigned int cx OFFROAD_REGISTER("$6");
    register unsigned int ay OFFROAD_REGISTER("$4");
    register unsigned int dx OFFROAD_REGISTER("$2");
    register unsigned int dy OFFROAD_REGISTER("$3");
    int determinant;
    SCHEDULER_RESULT(int, result);
    __asm__ volatile("" : : "r"(left), "r"(second));
    {
        register unsigned int leftFlags OFFROAD_REGISTER("$2") = left[2];
        register unsigned int secondFlags OFFROAD_REGISTER("$3") = second[2];
        register unsigned int thirdFlags OFFROAD_REGISTER("$4") = c[2];
        register unsigned int fourthFlags OFFROAD_REGISTER("$5") = d[2];
        first = leftFlags | secondFlags | thirdFlags | fourthFlags;
    }
    if ((int)first < 0) {
        result = 0;
        goto done;
    }
    ax = left[3];
    __asm__ volatile("" : : "r"(ax));
    bx = second[3];
    __asm__ volatile("" : : "r"(bx));
    cy = c[4];
    __asm__ volatile("" : : "r"(cy));
    by = second[4];
    __asm__ volatile("" : : "r"(by));
    {
        register unsigned int delta OFFROAD_REGISTER("$5");
        first = ax - bx;
        delta = cy - by;
        __asm__ volatile("nop");
        first *= delta;
        __asm__ volatile("nop\n\tnop");
    }
    cx = c[3]; ay = left[4];
    {
        register unsigned int delta OFFROAD_REGISTER("$5") = cx - bx;
        register unsigned int product OFFROAD_REGISTER("$2") = ay - by;
        __asm__ volatile("nop");
        product *= delta;
        __asm__ volatile("nop\n\tnop");
        determinant = (int)(first - product);
    }
    if (determinant >= 0) {
        result = 0;
        goto done;
    }
    dx = d[3];
    __asm__ volatile("" : : "r"(dx));
    dy = d[4];
    {
        register unsigned int delta OFFROAD_REGISTER("$5");
        first = ax - dx;
        delta = cy - dy;
        __asm__ volatile("nop");
        first *= delta;
        __asm__ volatile("nop\n\tnop");
    }
    {
        register unsigned int delta OFFROAD_REGISTER("$5") = cx - dx;
        register unsigned int product OFFROAD_REGISTER("$2") = ay - dy;
        __asm__ volatile("nop");
        product *= delta;
        __asm__ volatile("nop\n\tnop");
        determinant = (int)(first - product);
    }
    result = determinant >= 0;
done:
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();

#undef OFFROAD_REGISTER
