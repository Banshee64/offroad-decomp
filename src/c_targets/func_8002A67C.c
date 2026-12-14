/* Point-list mover (268 bytes). Matching notes:
 * - The time loop is a do-while entered by goto (retail j + bgezl; a while
 *   loop's exit test would be duplicated by jump.c).
 * - The time scale goes through dx (`dx = context[6]; rate *= dx;`) and the
 *   list base through point (`point = context[7]; ... point = point + index`): both
 *   variables are set more than once, so sched1 does not give their loads
 *   the birthing-insn maximum priority, and they stay at the top of the
 *   block as in retail.
 * - `index *= 12` (a byte offset added to the u32 base) puts the offset in
 *   index's register (a1).
 * - Each difference loads the current point into its own variable first
 *   (`dx = *point; dx = *nextPoint++ - dx;`); reassigning it makes CSE forget the load,
 *   so the sums reload point[-1], point[0], point[1] as retail does. Only one increment
 *   per pointer (nextPoint inside the first difference, then point).
 * - The z product and sum reuse rate (retail mul.s f8,f8,f2 into rate's
 *   register; `dz *= rate` gives the operands the other way round). */
/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern s32 gFrameTicks;

/* Advance along the point list in context word 7 (count in word 8, current
   index in word 9, time in word 6) and place the context object between
   points index and index + 1. Returns how far past the last segment it is. */
s32 ObjFollowPoints(s32 period, float rate)
{
    u32 *context = gCurrentTask;
    s32 time;
    s32 index;
    float *point;
    float *nextPoint;
    float dx;
    float dy;
    float dz;
    float *obj;
    s32 over;

    time = context[6] + gFrameTicks;
    context[6] = time;
    index = context[9];
    goto next;
    do {
        context[6] = time;
        index++;
    next:;
    } while ((time -= period) >= 0);
    if (index > (s32)context[8] - 2) {
        index = context[8] - 2;
    }
    context[9] = index;
    point = (float *)context[7];
    dx = (s32)context[6];
    rate *= dx;
    index *= 12;
    nextPoint = (float *)((u32)point + index);
    nextPoint += 3;
    point = (float *)((u32)point + index);
    dx = *point;
    dx = *nextPoint++ - dx;
    point++;
    dx *= rate;
    dy = point[0];
    dy = nextPoint[0] - dy;
    dy *= rate;
    dz = point[1];
    dz = nextPoint[1] - dz;
    rate *= dz;
    dx += point[-1];
    dy += point[0];
    rate += point[1];
    obj = (float *)context[5];
    obj[12] = dx;
    obj[13] = dy;
    obj[14] = rate;
    over = context[9] - context[8] + 2;
    return over < 0 ? 0 : over;
}
