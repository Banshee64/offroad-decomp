#include "offroad_scheduler_matching.h"
extern u32 *D_80103AFC, *D_8015E5CC;
#ifdef OFFROAD_HOST_TEST
#define WINDOW_REG(type, name, reg) type name
#define WINDOW_HAZARD(value) ((void)0)
#else
#define WINDOW_REG(type, name, reg) register type name __asm__(reg)
#define WINDOW_HAZARD(value) __asm__ volatile("nop" : "=f"(value) : "0"(value))
#endif

s32 func_8004904C(u32 *record, s32 x, s32 z)
{
    WINDOW_REG(s32 *, cursor, "$7");
    u32 *selected;
    WINDOW_REG(s32, x0, "$9");
    WINDOW_REG(s32, z0, "$8");
    WINDOW_REG(s32, remaining, "$11");
    WINDOW_REG(s32, delta, "$10");
    WINDOW_REG(float, dx, "$f2");
    WINDOW_REG(float, dz, "$f0");
    WINDOW_REG(float, product, "$f4");
    WINDOW_REG(float, zero, "$f6");
    SCHEDULER_RESULT(s32, count);
    s32 x1, z1;
    cursor = (s32 *)(unsigned long)record[3];
    x0 = *cursor++;
    remaining = (s32)((u32)x0 - 1U);
    count = x0;
    x0 = *cursor;
    if (count == 0) goto backward_setup;
    if (remaining < 0) goto backward_setup;
    zero = 0.0f;
    WINDOW_HAZARD(zero);
    cursor++;
    do {
        z0 = *cursor;
        delta = (s32)((u32)x - (u32)x0);
        cursor++;
        x1 = *cursor++;
        z1 = *cursor;
        dx = (float)delta;
        delta = (s32)((u32)z - (u32)z0);
        z0 = (s32)((u32)z0 - (u32)z1);
        dz = (float)z0;
        WINDOW_HAZARD(dz);
        product = dz * dx;
        x0 = (s32)((u32)x1 - (u32)x0);
        dx = (float)x0;
        dz = (float)delta;
        WINDOW_HAZARD(dz);
        dz = dx * dz;
        dz = dz + product;
        cursor++;
        if (zero <= dz) goto forward;
        x0 = *cursor;
        if (--remaining < 0) break;
        cursor++;
    } while (1);
backward_setup:
    x0 = (s32)((u32)x0 - 1U);
    remaining = x0;
    if (x0 < 0) goto unchanged;
    cursor++;
    x0 = *cursor;
    zero = 0.0f;
    WINDOW_HAZARD(zero);
    cursor++;
    do {
        z0 = *cursor;
        delta = (s32)((u32)x - (u32)x0);
        cursor++;
        x1 = *cursor++;
        z1 = *cursor;
        dx = (float)delta;
        delta = (s32)((u32)z - (u32)z0);
        z0 = (s32)((u32)z0 - (u32)z1);
        dz = (float)z0;
        WINDOW_HAZARD(dz);
        product = dz * dx;
        x0 = (s32)((u32)x1 - (u32)x0);
        dx = (float)x0;
        dz = (float)delta;
        WINDOW_HAZARD(dz);
        dz = dx * dz;
        dz = dz + product;
        cursor++;
        if (zero <= dz) goto backward;
        x0 = *cursor++;
    } while (--remaining >= 0);
unchanged:
    D_8015E5CC = record;
    count = 0;
    goto done;
backward:
    x0 = -1;
    if (record[0] & 1) goto wrap;
    selected = record - 4;
    goto selected;
forward:
    x0 = 1;
    if ((s32)record[0] < 0) goto wrap;
    selected = record + 4;
    goto selected;
wrap:
    selected = D_80103AFC;
selected:
    D_8015E5CC = selected;
    count = x0;
done:
    SCHEDULER_RETURN_BARRIER(count);
    return count;
}
SCHEDULER_RETURN_TAIL();
