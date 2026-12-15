/* kmc-flags: -g */
#include "offroad_projection.h"

extern float *gModelViewMtxPtr;
extern float gFocalLength;

/* Full 0x1FC-byte retail span. The stream starts with an inclusive last index;
 * retail enters the loop once even for header -1. Output records are selected
 * by vertex index; their first two words hold the X/Y sums (and one product)
 * as floats before being rewritten as halved integers.
 * The incoming height parameter is reused as the vertex Y (the offset is kept
 * in height), the integer depth reuses index, and Z is read through a variable
 * index: retail keeps the 8-byte offset in a register (li 8 hoisted before
 * the loop, addu at the load), which a constant subscript would fold.
 * ObjDrawAll passes the body as a fourth argument (a3); it goes unread. */

void ObjXformVertsOffsetY(float y, float vertices[][3], s32 **streamCursor, RacerBody *body) {
    s32 *stream = *streamCursor;
    float height = y;
    s32 last = *stream++;
    float *mtx;
    float *vert;
    float *out;
    float x, z, a, b, c, d, scale, px, py;
    s32 index;
    s32 k = 2;

    do {
        index = *stream;
        mtx = gModelViewMtxPtr;
        vert = vertices[index];
        x = vert[0];
        z = vert[k];
        y = vert[1] + height;
        out = (float *)gXformVertsPtr;
        out += index * 6;
        a = *mtx++ * x;
        b = *mtx++ * y;
        c = *mtx++ * z;
        a += *mtx++;
        a += b;
        b = *mtx++ * x;
        *out = c;
        c = *mtx++ * y;
        a += *out;
        d = *mtx * z;
        mtx++;
        *out++ = a;
        d += *mtx++;
        *out = b;
        d += c;
        d += b;
        c = *mtx++ * x;
        a = *mtx++ * y;
        *out = d;
        b = *mtx++ * z;
        a += *mtx++;
        a += b + c;
        stream++;
        if (a < 1.0f) a = 1.0f;
        b = out[-1];
        *(s32 *)(out - 1) = (s32)b >> 1;
        c = out[0];
        *(s32 *)out = (s32)c >> 1;
        scale = gFocalLength / a; px = b * scale;
        last--;
        py = c * scale;
        index = (s32)a;
        *(s32 *)(out + 1) = index >> 1;
        *(s32 *)(out + 2) = (s32)px >> 1;
        *(s32 *)(out + 3) = (s32)py >> 1;
    } while (last >= 0);
    *streamCursor = stream;
}
