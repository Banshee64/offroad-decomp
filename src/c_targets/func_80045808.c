#include "offroad_scheduler_matching.h"
#ifdef OFFROAD_HOST_TEST
#define LOCAL(type, name, reg) type name
#else
#define LOCAL(type, name, reg) register type name __asm__(reg)
#endif

/* Transform packed XYZ triples by the 3x3 portion of a row-stride-four matrix. */
void func_80045808(float *input, float *matrix, float *output, u32 count)
{
    LOCAL(float *, source, "$2") = input;
    LOCAL(float *, destination, "$8") = output;
    LOCAL(float *, tail, "$4");
    LOCAL(s32, sentinel, "$7");
    LOCAL(float, x, "$f4");
    LOCAL(float, y, "$f6");
    LOCAL(float, z, "$f2");
    LOCAL(float, component, "$f0");
    LOCAL(s32, remaining, "$3") = (s32)(count - 1);
#ifndef OFFROAD_HOST_TEST
    u32 frame[2];
#endif
    if (count) {
        sentinel = -1;
        output += 2;
        tail = input + 2;
again:
        {
            x = matrix[0]; component = source[0]; x *= component;
            y = matrix[1]; component = tail[-1]; y *= component;
            z = matrix[2]; component = tail[0]; z *= component;
            x = (x + y) + z;
            destination[0] = x;
            x = matrix[4]; component = source[0]; x *= component;
            y = matrix[5]; component = tail[-1]; y *= component;
            z = matrix[6]; component = tail[0]; z *= component;
            x = (x + y) + z;
            output[-1] = x;
            x = matrix[8]; component = source[0]; x *= component;
            y = matrix[9]; component = tail[-1]; y *= component;
            z = matrix[10]; component = tail[0]; z *= component;
            x = (x + y) + z;
            remaining--;
            destination += 3;
            source += 3;
            tail += 3;
            output[0] = x;
            output += 3;
        }
        if (remaining != sentinel) goto again;
    }
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=m"(frame));
#endif
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
