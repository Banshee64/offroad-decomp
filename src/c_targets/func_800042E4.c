/* kmc-flags: -g */
#include "offroad_object.h"

extern AnimState *gAnimActiveList;
extern s32 gFrameTicks;
extern void ObjFree(SceneObject *);
extern void TaskWait(s32, s32);

/* Thread running the gAnimActiveList list of object animation scripts. Each
   op word either waits (adds its value to the timer and then sets the
   object's model to the argument), sets its alpha (0x10000000), jumps
   (0x40000000), frees the object (0x20000000), or ends the script (0). */
void AnimTask(void)
{
    AnimState *anim;
    AnimState *next;
    s32 *cmd;
    s32 *script;
    u32 op;

top:
    anim = gAnimActiveList;
    if (anim == 0) {
        goto wait;
    }
anim:
    if (anim->timer < 0) {
        goto advance;
    }
    if ((anim->timer -= gFrameTicks) > 0) {
        goto advance;
    }
    script = anim->script;
step:
    if (anim->pc < script[0]) {
        anim->pc++;
    }
fetch:
    cmd = &script[anim->pc * 2 + 1];
    op = cmd[0];
    if (op == 0) {
        goto advance;
    }
    if (op & 0x20000000) {
        goto free;
    }
    if (op & 0x10000000) {
        anim->obj->alpha = cmd[1] | 0x60000000;
        anim->pc++;
        goto fetch;
    }
    if (op & 0x40000000) {
        anim->pc = cmd[1];
        goto fetch;
    }
    if ((anim->timer += op) <= 0) {
        goto step;
    }
    anim->obj->model = (SceneModel *)cmd[1];
advance:
    anim = anim->next;
    if (anim != 0) {
        goto anim;
    }
    goto wait;
free:
    next = anim->next;
    ObjFree(anim->obj);
    if (next != 0) {
        anim = next;
        goto anim;
    }
wait:
    TaskWait(0, 1);
    goto top;
}
