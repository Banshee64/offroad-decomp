/* Object-thread task that cycles four states (two timed spins, a rise and
 * a fall with a spawned child that follows it) (752 bytes). Matching notes:
 * - The child position uses `AngleSinCos(yaw, &c)` (sine returned, cosine
 *   through c). The first read of c goes into x, which is then reassigned
 *   (`x = c; x *= K; x += ...`): CSE drops the c equivalence when x changes,
 *   so `c *= -20.761f` reloads c from the stack as retail does.
 * - `f = obj->pos.z - f; f += c;` reuses f (global pseudo): the subtraction
 *   then cannot tie to the loaded pos.z temp and lands in f's f10.
 */
/* kmc-flags: -g */
#include "offroad_object.h"

/* This task's thread (one file; no shared type). */
typedef struct Ctx Ctx;
struct Ctx {
    GAME_TASK_HEAD
    /* 0x14 */ SceneObject *obj;
    /* 0x18 */ SceneObject *child;
    /* 0x1C */ s32 timer;
    /* 0x20 */ s32 state;
    /* 0x24 */ s32 height;
}; /* 0x28 bytes */

extern Ctx *gCurrentTask; /* current scheduler context */
extern s32 gFrameTicks;
extern u8 gSpinChildTemplate[];
extern s32 gObjSheetPaletteTables[2], gObjSheetPaletteBases[2], gObjSheetImageBases[2];
extern SceneObject *ObjAlloc(void *);
extern void ObjAdd(SceneObject *);
extern void ObjFree(SceneObject *);
extern float AngleSinCos(s32, float *);
extern void TaskWait(s32, s32);

void ObjSpinWithChildTask(void)
{
    Ctx *ctx = gCurrentTask;
    SceneObject *obj = ctx->obj;
    s32 state;
    s32 timer;
    s32 step;
    float f;
    float c;
    float x;
    SceneObject *child;
    SceneObject *n;
    s32 yaw;

    obj->flags = (obj->flags & ~1) | 0x10;
    ctx->timer = 0;
    ctx->child = 0;
    state = 3;
    ctx->state = state;
    obj->angle[1] += 0xBE93E93E;
loop: /* goto loop: retail block order (the add block follows it) */
    TaskWait(0, 1);
    timer = ctx->timer;
    if (timer > 0) {
        timer -= gFrameTicks;
        f = gFrameTicks;
        ctx->timer = timer;
    } else {
        state++;
        state &= 3;
        ctx->state = state;
        switch (state) {
        case 0:
            n = ObjAlloc(gSpinChildTemplate);
            if (n != 0) {
                ctx->child = n;
                n->slot = obj->slot;
                n->progress = obj->progress;
                n->tag = obj->tag;
                n->paletteTable = gObjSheetPaletteTables[1];
                n->paletteBase = gObjSheetPaletteBases[1];
                n->imageBase = gObjSheetImageBases[1];
                n->flags = 0x800;
                n->angle[0] = 0;
                n->angle[2] = 0;
                ObjAdd(n);
            }
            timer += 30;
            ctx->height = -2372;
            ctx->timer = timer;
            break;
        case 1:
            timer += 60;
            ctx->timer = timer;
            break;
        case 2:
            timer += 30;
            ctx->timer = timer;
            break;
        default:
            n = ctx->child;
            timer += 60;
            ctx->timer = timer;
            if (n != 0) {
                ctx->child = 0;
                ObjFree(n);
            }
            break;
        }
        f = gFrameTicks;
    }
    f *= -36586760.0f;
    step = f;
    if (state & 1) {
        if (state == 3) {
            goto add; /* retail places this block after the loop */
        }
        step = obj->angle[1] - step;
        obj->angle[1] = step;
    } else {
        f = 76.5333328f;
        c = ctx->height;
        if (state != 0) {
            f = -76.5333328f;
        }
        c = c + f;
        ctx->height = c;
    }
    f = ctx->height + 2168.0f;
    child = ctx->child;
    if (child == 0) {
        goto loop;
    }
    f += obj->pos.y;
    child->pos.y = f;
    yaw = obj->angle[1];
    child->angle[1] = yaw;
    f = AngleSinCos(yaw, &c);
    x = c;
    x *= 1474.29602f;
    x += obj->pos.x;
    x += f * -20.7609997f;
    child->pos.x = x;
    f *= 1474.29602f;
    c *= -20.7609997f;
    f = obj->pos.z - f;
    f += c;
    child->pos.z = f;
    goto loop;
add:
    step += obj->angle[1];
    obj->angle[1] = step;
    goto loop;
}
