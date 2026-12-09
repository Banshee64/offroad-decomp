/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct Anim Anim;
struct Anim {
    Anim *next;
    u32 *obj;
    s32 timer;
    s32 pc;
    s32 *script; /* [0] = count, then (op, arg) pairs */
};

extern Anim *gAnimActiveList;
extern s32 gFrameTicks;
extern void ObjFree(u32 *);
extern void TaskWait(s32, s32);

/* Thread running the gAnimActiveList list of object animation scripts. Each
   op word either waits (adds its value to the timer and then sets object
   word 0x54 to the argument), sets object word 0x5C (0x10000000), jumps
   (0x40000000), frees the object (0x20000000), or ends the script (0). */
void AnimTask(void)
{
    Anim *a;
    Anim *next;
    s32 *e;
    s32 *script;
    u32 op;

top:
    a = gAnimActiveList;
    if (a == 0) {
        goto wait;
    }
anim:
    if (a->timer < 0) {
        goto advance;
    }
    if ((a->timer -= gFrameTicks) > 0) {
        goto advance;
    }
    script = a->script;
step:
    if (a->pc < script[0]) {
        a->pc++;
    }
fetch:
    e = &script[a->pc * 2 + 1];
    op = e[0];
    if (op == 0) {
        goto advance;
    }
    if (op & 0x20000000) {
        goto free;
    }
    if (op & 0x10000000) {
        a->obj[23] = e[1] | 0x60000000;
        a->pc++;
        goto fetch;
    }
    if (op & 0x40000000) {
        a->pc = e[1];
        goto fetch;
    }
    if ((a->timer += op) <= 0) {
        goto step;
    }
    a->obj[21] = e[1];
advance:
    a = a->next;
    if (a != 0) {
        goto anim;
    }
    goto wait;
free:
    next = a->next;
    ObjFree(a->obj);
    if (next != 0) {
        a = next;
        goto anim;
    }
wait:
    TaskWait(0, 1);
    goto top;
}
