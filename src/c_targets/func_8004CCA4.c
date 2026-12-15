/* Squared view-space distance of an object's position, signed by the side
 * of the view plane, stored in object->viewDepth[slot] and returned (caller
 * ObjActivateInside uses the result). Matching notes:
 * - The y row and the sign share one variable: `y` is live across the
 *   branch, so it is not local, and local-alloc cannot tie the partial sum
 *   to it; (P + Q) + R then lands in R's register as in retail.
 * - y's row is summed in two statements (`y = P + Q + R; y += cam->mtx[0][3];`), as is
 *   x's; z's is one expression.
 * - px is reused for the unscaled x row (`px = x;`), giving retail's mov.s;
 *   the sign test reads it.
 * - One sum expression; `sum *= y;` before the truncation.
 * - Returning the stored int gives the mfc1 v0 / sw tail. */
/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_scene.h"
#include "offroad_camera.h"

extern float gOneOver32;

s32 ObjViewDistSq(SceneObject *object, s32 slot)
{
    Camera *cam;
    float px;
    float py;
    float pz;
    float x;
    float y;
    float z;
    float sum;

    py = object->pos.y;
    pz = object->pos.z;
    cam = gCamera;
    px = object->pos.x;
    y = px * cam->mtx[0][0] + py * cam->mtx[0][1] + pz * cam->mtx[0][2];
    y += cam->mtx[0][3];
    x = px * cam->mtx[2][0] + py * cam->mtx[2][1] + pz * cam->mtx[2][2];
    x += cam->mtx[2][3];
    z = px * cam->mtx[1][0] + py * cam->mtx[1][1] + pz * cam->mtx[1][2] + cam->mtx[1][3];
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
    return object->viewDepth[slot] = (s32)sum;
}
