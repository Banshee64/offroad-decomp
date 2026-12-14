/* kmc-flags: -g */
#include "offroad_types.h"
extern float gAsinTable[]; /* 257-entry table for [0, 1] */

/* Odd-symmetric table lookup with linear interpolation; x is clamped to
   [-1, 1] and scaled by 256. Returns the interpolated value as an int. */
s32 AngleAsinLerp(float x)
{
    float scaled;
    float whole;
    float value;
    float step;
    float *entry;
    s32 i;

    if (x > 1.0f) {
        x = 1.0f;
    } else if (x < -1.0f) {
        x = -1.0f;
    }
    entry = gAsinTable;
    scaled = x * 256.0f;
    i = (s32)scaled;
    whole = (float)i;
    if (scaled < 0.0f) {
        entry -= i;
        scaled -= whole;
        value = -entry[0];
        step = value + entry[-1];
        value -= step * scaled;
    } else {
        entry += i;
        value = entry[0];
        scaled -= whole;
        step = entry[1] - value;
        value += step * scaled;
    }
    i = value;
    return i;
}
