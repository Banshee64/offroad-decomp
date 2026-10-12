/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"

#include "offroad_projection.h"

#ifndef OFFROAD_HOST_TEST
__asm__(".set nomove");
#endif

#ifdef OFFROAD_HOST_TEST
#define HAZARD_PRODUCT(left, right, before0, before1) ((left) * (right))
#else
/* The coefficient's hazard slot follows both preceding products in retail. */
#define HAZARD_PRODUCT(left, right, before0, before1) ({ float lhs = (left), rhs = (right); \
    __asm__("nop" : "=f"(lhs) : "0"(lhs), "f"(rhs), "f"(before0), "f"(before1)); lhs * rhs; })
#endif

#ifdef OFFROAD_HOST_TEST
#define MODE_VALUE_DEPENDENCY(value, selected) ((void)0)
#else
#define MODE_VALUE_DEPENDENCY(value, selected) \
    __asm__ volatile("" : "=f"(value) : "0"(value), "f"(selected))
#endif

void func_8001328C(float height, float *incomingPosition, float incomingMatrix[][4],
                   int unused_a, int unused_b, int mode) {
#ifdef OFFROAD_HOST_TEST
    float *position = incomingPosition;
    float (*matrix)[4];
#else
    /* Matching constraint for the retail incoming-position register move. */
    register float *position __asm__("$2") = incomingPosition;
    register float (*matrix)[4] __asm__("$5");
#endif
#ifdef OFFROAD_HOST_TEST
    float x, y, z, tx, ty, tz, first, second;
#else
    /* Bind only the live values needed for the retail arithmetic allocation. */
    register float x __asm__("$f18");
    register float y __asm__("$f16");
    float z, tz;
    register float tx __asm__("$f10");
    register float ty __asm__("$f4");
    register float first __asm__("$f2");
    register float second __asm__("$f0");
#endif
    struct {
        float *source;
        OffroadProjectedRecord *destination;
    } cursors;
    int last;
    /* Retail reuses the destination slot for the position pointer before calls. */
    cursors.destination = (OffroadProjectedRecord *)position;
    __asm__ volatile("" : "=m"(cursors.destination) : "m"(cursors.destination));
    first = position[0];
#ifndef OFFROAD_HOST_TEST
    /* Keep the matrix copy after this load, available for the branch slot. */
    __asm__ volatile("" : : "f"(first) : "$5");
#endif
    matrix = incomingMatrix;
    /* Keep the negation within each mode branch, as in the retail schedule. */
    if (!mode) {
        second = position[1];
        MODE_VALUE_DEPENDENCY(first, second);
        x = -first;
    } else {
        second = position[4];
        MODE_VALUE_DEPENDENCY(first, second);
        x = -first;
    }
    matrix[0][3] = first;
    matrix[1][3] = second;
    matrix[2][3] = height;
    if (!mode) second = ((float *)cursors.destination)[4];
    y = -second;
    __asm__ volatile("" : : : "memory");
    z = -height;
    tx = ((matrix[0][0] * x + matrix[0][1] * y) +
          HAZARD_PRODUCT(matrix[0][2], z, matrix[0][0] * x, matrix[0][1] * y)) + matrix[0][3];
    ty = ((matrix[1][0] * x + matrix[1][1] * y) + matrix[1][2] * z) + matrix[1][3];
    tz = ((matrix[2][0] * x + matrix[2][1] * y) + matrix[2][2] * z) + matrix[2][3];
    matrix[0][3] = tx;
    matrix[1][3] = ty;
    matrix[2][3] = tz;
    func_8001317C(D_80103BB8, matrix, D_80102070);
    D_80102070[0][3] += D_80103BB8[0][3];
    D_80102070[1][3] += D_80103BB8[1][3];
    D_80102070[2][3] += D_80103BB8[2][3];
    last = mode ? 3 : 23;
    cursors.destination = D_8007F7D0;
    cursors.source = D_8007F7D4;
    func_80017370(D_80102070, &cursors.source, last, &cursors.destination);
    D_8007F7D4 = cursors.source;
    D_8007F7D0 = cursors.destination;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif
