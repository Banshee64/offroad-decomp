/* kmc-flags: -g */
#include "offroad_projection.h"

extern float *gModelViewMtxPtr;
extern OffroadProjectedRecord *gXformVertsPtr;
extern float gFocalLength;

/* Full 0x1FC-byte retail span. The stream starts with an inclusive last index;
 * retail enters the loop once even for header -1. Output records are selected
 * by vertex index; their first two words hold the X/Y sums (and one product)
 * as floats before being rewritten as halved integers.
 * The incoming height parameter is reused as the vertex Y (the offset is kept
 * in height), the integer depth reuses index, and Z is read through a variable
 * index: retail keeps the 8-byte offset in a register (li 8 hoisted before
 * the loop, addu at the load), which a constant subscript would fold. */

void ObjXformVertsOffsetY(float y, float vertices[][3], const s32 **streamCursor) {
    const s32 *stream = *streamCursor;
    float height = y;
    s32 last = *stream++;
    float *m;
    float *v;
    float *p;
    float x, z, a, b, c, d, scale, px, py;
    s32 index;
    s32 k = 2;

    do {
        index = *stream;
        m = gModelViewMtxPtr;
        v = vertices[index];
        x = v[0];
        z = v[k];
        y = v[1] + height;
        p = (float *)gXformVertsPtr;
        p += index * 6;
        a = *m++ * x;
        b = *m++ * y;
        c = *m++ * z;
        a += *m++;
        a += b;
        b = *m++ * x;
        *p = c;
        c = *m++ * y;
        a += *p;
        d = *m * z;
        m++;
        *p++ = a;
        d += *m++;
        *p = b;
        d += c;
        d += b;
        c = *m++ * x;
        a = *m++ * y;
        *p = d;
        b = *m++ * z;
        a += *m++;
        a += b + c;
        stream++;
        if (a < 1.0f) a = 1.0f;
        b = p[-1];
        *(s32 *)(p - 1) = (s32)b >> 1;
        c = p[0];
        *(s32 *)p = (s32)c >> 1;
        scale = gFocalLength / a; px = b * scale;
        last--;
        py = c * scale;
        index = (s32)a;
        *(s32 *)(p + 1) = index >> 1;
        *(s32 *)(p + 2) = (s32)px >> 1;
        *(s32 *)(p + 3) = (s32)py >> 1;
    } while (last >= 0);
    *streamCursor = stream;
}
