/* Squared view-space distance of an object's position, signed by the side
 * of the view plane, stored in object->unk28[slot] and returned (caller
 * ObjActivateInside uses the result). Matching notes:
 * - The y row and the sign share one variable: `y` is live across the
 *   branch, so it is not local, and local-alloc cannot tie the partial sum
 *   to it; (P + Q) + R then lands in R's register as in retail.
 * - y's row is summed in two statements (`y = P + Q + R; y += m->mtx[0][3];`), as is
 *   x's; z's is one expression.
 * - px is reused for the unscaled x row (`px = x;`), giving retail's mov.s;
 *   the sign test reads it.
 * - One sum expression; `sum *= y;` before the truncation.
 * - Returning the stored int gives the mfc1 v0 / sw tail. */
/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"

typedef struct {
    u32 angle[3];
    float mtx[3][4];
    float eye[3];
} Camera; /* 0x48 bytes */

typedef struct {
    u8 pad0[0x28];
    s32 unk28[2];
    float pos[3];
} SceneObj;

extern Camera *gCamera;
extern float gOneOver32;

s32 ObjViewDistSq(SceneObj *object, s32 slot)
{
    Camera *m;
    float px;
    float py;
    float pz;
    float x;
    float y;
    float z;
    float sum;

    py = object->pos[1];
    pz = object->pos[2];
    m = gCamera;
    px = object->pos[0];
    y = px * m->mtx[0][0] + py * m->mtx[0][1] + pz * m->mtx[0][2];
    y += m->mtx[0][3];
    x = px * m->mtx[2][0] + py * m->mtx[2][1] + pz * m->mtx[2][2];
    x += m->mtx[2][3];
    z = px * m->mtx[1][0] + py * m->mtx[1][1] + pz * m->mtx[1][2] + m->mtx[1][3];
    px = x;
    x *= gOneOver32;
    y *= gOneOver32;
    z *= gOneOver32;
    sum = x * x + y * y + z * z;

    y = 1.0f;
    if (px < 0.0f) {
        y = -1.0f;
    }
    sum *= y;
    return object->unk28[slot] = (s32)sum;
}
