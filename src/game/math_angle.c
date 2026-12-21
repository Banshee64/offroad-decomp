/* Matrix copy and multiply, angle sine/cosine/asin/atan2 tables
 * (0x80042074-0x80042A80).
 * One retail object: a pad word follows it. */
/* module: 0x80042074 0x80042A80 */
/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_draw.h"
#include "offroad_names.h"

extern float *gSinTablePtr; /* quarter-wave table */
extern int abs(int);
extern float gAsinTable[]; /* 257-entry table for [0, 1] */
extern s32 gAtanAxisZ[];      /* results on the z axis, by octant >> 1 */
extern s32 gAtanAxisX[];      /* results on the x axis, by octant >> 2 */
extern s32 gAtanOctants[];      /* per-octant scale/offset pairs */
extern float gAtanTable[];    /* 257-entry ratio table */
extern float FloatRecipSafe(float);

/* For each of three columns i, accumulate a[n] * b[k * 4 + i] into out[n]
   over the nine (j, k) pairs (n = j * 3 + k). No references found.
   `bi = b; bi += i;` keeps loop.c from strength-reducing the column
   pointer: retail recomputes b + i * 4 at the top of every column. */
void MtxMulAcc33(float *a, float *b, float *out)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < 3; i++) {
        float *pa = a;
        float *bi;
        float *po;

        bi = b;
        bi += i;
        po = out;
        for (j = 0; j < 3; j++) {
            float *pb = bi;

            for (k = 0; k < 3; k++) {
                *po += *pa * *pb;
                pa++;
                pb += 4;
                po++;
            }
        }
    }
}

/* Copy a 3x4 matrix. */
void MtxCopy34(MtxF34 *dst, MtxF34 *src)
{
    *dst = *src;
}

/* Cosine uses the sine lookup routine with a quarter-turn phase offset. */
float AngleCos(s32 angle) {
    float result;

    result = AngleSin(angle + 0x40000000U);
    return result;
}

/* Table lookup on bits 16..30 of `angle` (magnitude), negated for
   negative angles. */
float AngleSin(s32 angle)
{
    s32 i = angle << 1;
    float sine;

    i >>= 17;
    i = (i < 0) ? -i : i;
    if (angle >= 0) {
        sine = gSinTablePtr[i];
    } else {
        sine = -gSinTablePtr[i];
    }
    return sine;
}

/* Sine and cosine of a 16.16 angle from the quarter-wave table gSinTablePtr,
   by quadrant. The abs forms differ per quadrant as in retail (abs() where
   the result goes to a second index, a ternary where i is updated in place),
   and the sine load comes before the 16383 - i update in the first quadrant,
   which keeps the table base in a0 and j in a3. */

float AngleSinCos(s32 angle, float *cosOut)
{
    s32 i = angle << 1;
    s32 j;
    float sine;
    float cosine;

    i >>= 17;
    if (angle < 0) {
        if (i > 0) {
            j = abs(i);
            sine = gSinTablePtr[j];
            i = 16383 - i;
            cosine = -gSinTablePtr[i];
            sine = -sine;
        } else {
            i = (i < 0) ? -i : i;
            sine = gSinTablePtr[i];
            sine = -sine;
            i = 16383 - i;
            cosine = gSinTablePtr[i];
        }
    } else if (i >= 0) {
        j = abs(i);
        i = 16383 - i;
        sine = gSinTablePtr[j];
        cosine = gSinTablePtr[i];
    } else {
        i = (i < 0) ? -i : i;
        sine = gSinTablePtr[i];
        i = 16383 - i;
        cosine = -gSinTablePtr[i];
    }
    *cosOut = cosine;
    return sine;
}

/* Apply the fixed half-cycle phase offset before rebuilding the orientation. */
void AngleCosLerp(u32 phase)
{
    AngleSinLerp(phase + 0x40000000U);
}

/* Quarter-wave sine table interpolation: the low 17 bits of the phase are the
   fraction, bits 17..30 the table index (negative indices walk backwards),
   and the sign bit negates the result. */
float AngleSinLerp(s32 phase) {
    s32 index = phase;
    s32 offset = index & 0x1ffff;
    float fraction = offset;
    float *table = gSinTablePtr;
    u32 sign = index & 0x80000000;
    float base, next;
    index = (index << 1) >> 17;
    fraction *= 0.000007629452738910914f;
    if (sign) {
        if (index >= 0) {
            table += index;
            base = table[0];
            next = table[1];
        } else {
            table -= index;
            base = table[0];
            next = table[-1];
        }
        return (base - next) * fraction - base;
    } else {
        if (index >= 0) {
            table += index;
            base = table[0];
            next = table[1];
        } else {
            table -= index;
            base = table[0];
            next = table[-1];
        }
        return (next - base) * fraction + base;
    }
}

/* Interpolated quarter-wave lookup, like AngleSinLerp, that also stores the
   companion (mirrored-index) value through `companion`. The low 17 bits of
   the phase are the fraction and bits 16..30 the table index (retail overlaps
   them at bit 16); the sign bit selects the half. Each arm advances `table`
   before re-reading gSinTablePtr for the mirrored entry, so CSE cannot reuse
   the top load (retail reloads it in every arm). */

float AngleSinCosLerp(s32 index, float *companion) {
    float fraction = index & 0x1ffff;
    float *table = gSinTablePtr;
    u32 sign = index & 0x80000000;
    float *reverse;
    float first, next;
    index = (index << 1) >> 17;
    fraction *= 0.000007629452738910914f;
    if (sign) {
        if (index >= 0) {
            table += index;
            reverse = gSinTablePtr;
            index = 0x3fff - index;
            reverse += index;
            first = reverse[0];
            next = reverse[-1];
            next = first - next;
            next = next * fraction - first;
            first = table[0];
            *companion = next;
            next = table[1];
        } else {
            index = -index;
            table += index;
            reverse = gSinTablePtr;
            index = 0x3fff - index;
            reverse += index;
            first = reverse[0];
            next = reverse[1];
            next -= first;
            next = next * fraction + first;
            first = table[0];
            *companion = next;
            next = table[-1];
        }
        return (first - next) * fraction - first;
    } else {
        if (index >= 0) {
            table += index;
            reverse = gSinTablePtr;
            index = 0x3fff - index;
            reverse += index;
            first = reverse[0];
            next = reverse[-1];
            next -= first;
            next = next * fraction + first;
            first = table[0];
            *companion = next;
            next = table[1];
        } else {
            index = -index;
            table += index;
            reverse = gSinTablePtr;
            index = 0x3fff - index;
            reverse += index;
            first = reverse[0];
            next = reverse[1];
            next = first - next;
            next = next * fraction - first;
            first = table[0];
            *companion = next;
            next = table[-1];
        }
        return first + (next - first) * fraction;
    }
}

/* Clamp value to [-1, 1], scale to 1/256 steps and look the magnitude up in
   gAsinTable, keeping the sign. The negated test sets the retail branch sense. */
s32 AngleAsin(float value)
{
    s32 index;

    if (value > 1.0f) {
        value = 1.0f;
    }
    if (value < -1.0f) {
        value = -1.0f;
    }
    value *= 256.0f;
    index = value;
    if (!(value < 0.0f)) {
        return gAsinTable[index];
    }
    return -(s32)gAsinTable[-index];
}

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

/* atan2-like angle of (x, z) in 2^32 units per turn: octant from the signs,
   table lookup on min/max magnitude ratio. The retail source reuses `zero`
   as the swap temporary and the ratio, and zq/xq as integer temporaries. */
s32 AngleAtan2(float x, float z)
{
    float zero = 0.0f;
    s32 zq = 0;
    s32 xq = 0;
    u32 octant;
    float step;
    s32 *map;

    if (x < zero) {
        xq = 4;
    }
    if (z < zero) {
        zq = 2;
    }
    octant = zq + xq;
    if (x == zero) {
        goto on_z_axis; /* retail block order: axis cases after the main return */
    }
    step = (x < zero) ? -x : x;
    x = step;
    step = (z < zero) ? -z : z;
    z = step;
    if (z == zero) {
        goto on_x_axis;
    }
    if (!(z <= x)) {
        zero = x;
        x = z;
        z = zero;
    } else {
        octant++;
    }
    zero = FloatRecipSafe(x);
    zero *= z;
    zero *= 256.0f;
    map = gAtanOctants;
    zq = (s32)zero;
    zero = gAtanTable[zq];
    map += octant * 2;
    zero *= (float)map[0];
    zq = (s32)zero;
    return zq + map[1];
on_z_axis:
    octant >>= 1;
    return gAtanAxisZ[octant];
on_x_axis:
    octant >>= 2;
    return gAtanAxisX[octant];
}

/* atan2-like angle of (x, z): octant from the signs, then a linearly
   interpolated table lookup on the min/max magnitude ratio. The interpolating
   sibling of AngleAtan2. The retail source works on a local copy `zCopy` of z
   made after the zero initialisers (the copy's place in the insn stream sets
   the prologue order), and reuses `zero` as the swap temporary, the ratio and
   the table value. */
s32 AngleAtan2Lerp(float x, float z)
{
    float zero = 0.0f;
    s32 zq = 0;
    s32 xq = 0;
    float zCopy = z;
    u32 octant;
    float frac;
    float *entry;
    s32 *map;

    if (x < zero) {
        xq = 4;
    }
    if (zCopy < zero) {
        zq = 2;
    }
    if (x == zero) {
        octant = zq + xq;
        goto on_z_axis; /* retail block order: axis cases after the main return */
    }
    if (zCopy == zero) {
        octant = xq + zq;
        goto on_x_axis;
    }
    octant = xq + zq;
    x = (x < zero) ? -x : x;
    zCopy = (zCopy < zero) ? -zCopy : zCopy;
    if (!(zCopy <= x)) {
        zero = x;
        x = zCopy;
        zCopy = zero;
    } else {
        octant++;
    }
    octant <<= 1;
    zero = FloatRecipSafe(x) * zCopy;
    zero *= 256.0f;
    entry = gAtanTable;
    map = gAtanOctants;
    xq = (s32)zero;
    frac = (float)xq;
    frac = zero - frac;
    entry += xq;
    zero = *entry++;
    if (frac != 0.0f) {
        x = *entry - zero;
        x *= frac;
        zero += x;
    }
    map += octant;
    zero *= (float)map[0];
    zq = (s32)zero;
    return zq + map[1];
on_z_axis:
    octant >>= 1;
    return gAtanAxisZ[octant];
on_x_axis:
    octant >>= 2;
    return gAtanAxisX[octant];
}

/* 9999900000000.0f: ROM bits 0x55118488 (neither infinity nor 1e13f). */
float FloatRecipSafe(float value) {
    return value != 0.0f ? 1.0f / value : 9999900000000.0f;
}
