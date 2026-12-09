/* kmc-flags: -g */
/* Transform the eight corners of the object's bounding box by its rotation
   (MtxEuler builds the 3x4 matrix gObjRotMtx) into gObjBoxCorners and
   return the transformed corner with the lowest y.

   Source shape (matched 2026-10-27, pass 44):
   - The corner list gXformVerts is written through two pointers: p for the
     first corner and every even word after it, q (copied from p, then
     stepped before each store) for the odd words. Copying q from p and
     incrementing it separately (p changes in between, so combine cannot
     fold the two) is retail's `move v0,v1; addiu v0,v0,4`; the loop then
     walks the list from q - 22.
   - One set of floats serves the whole function: a/b/c hold the box
     minimum (box[1..3]) and then the loop's partial products, u/v/w hold
     the box maximum (box[4..6]) and then the corner being transformed.
     Retail gives box[1]/box[2]/box[3] the product registers (f8/f6/f4)
     and box[4..6] the point registers (f10..f14); only shared pseudos
     explain that. p is likewise reused as the matrix walker (retail v1).
   - k = 2 is a variable: retail hoists `li a3,8` out of the loop and uses
     it for `q += 2` and the second matrix skip, while the first skip is an
     immediate (a constant subscript would fold into the offset).
   - Rows 0/1 accumulate in memory: once the temporary holding a stored
     partial product is reassigned, CSE has no register for it and reloads
     *o (retail's reload after the m2*z store); row 0/2 sums accumulate in
     c, which lifts c above b and a in global-alloc (f4/f6/f8). */
#include "offroad_types.h"

typedef struct {
    u8 unk0[0x3C];
    s32 angles[6];
    float *bounds;
} Obj;

extern void MtxEuler(s32 *, float *);
extern float gObjRotMtx[12];
extern float gXformVerts[24];
extern float gObjBoxCorners[24];
extern float gReciprocals;

float *ObjBoxLowestCorner(Obj *obj)
{
    float *box;
    float *p;
    float *q;
    float *o;
    float *best;
    float lo;
    float a, b, c;
    float u, v, w;
    float t;
    s32 i;
    s32 k;

    MtxEuler(obj->angles, gObjRotMtx);
    box = obj->bounds;
    a = box[1];
    c = box[3];
    b = box[2];
    p = gXformVerts;
    *p++ = a;
    v = box[4];
    *p++ = b;
    w = box[5];
    *p++ = c;
    u = box[6];
    q = p;
    *p = v;
    p += 2;
    q++;
    *q = b;
    *p = c;
    p += 2;
    q += 2;
    *q = v;
    *p = b;
    p += 2;
    q += 2;
    *q = u;
    *p = a;
    p += 2;
    q += 2;
    *q = b;
    *p = u;
    p += 2;
    q += 2;
    *q = a;
    *p = w;
    p += 2;
    q += 2;
    *q = c;
    *p = v;
    p += 2;
    q += 2;
    *q = w;
    *p = c;
    p += 2;
    q += 2;
    *q = v;
    *p = w;
    p += 2;
    q += 2;
    *q = u;
    *p = a;
    p += 2;
    q += 2;
    *q = w;
    *p = u;
    best = o = gObjBoxCorners;
    lo = gReciprocals;
    q -= 22;
    k = 2;
    for (i = 7; i >= 0; i--) {
        p = gObjRotMtx;
        u = q[0];
        v = q[1];
        q += k;
        w = *q++;
        a = *p++ * u;
        c = *p++ * v;
        *o = a;
        b = *p * w;
        p += 2;
        c = c + *o;
        a = *p++ * u;
        *o = b;
        b = *p++ * v;
        t = *p * w;
        p += k;
        c = c + *o;
        *o = c;
        o++;
        c = *p++ * u;
        *o = a;
        t = t + b;
        b = *p++ * v;
        t = t + *o;
        a = *p * w;
        *o = t;
        o++;
        if (t < lo) {
            lo = t;
            best = o;
        }
        c = c + b;
        c = c + a;
        *o = c;
        o++;
    }
    return best - 2;
}
