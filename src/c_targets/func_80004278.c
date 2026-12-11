/* kmc-flags: -g */
#include "offroad_camera.h"

extern AnimState *gAnimActiveList; /* active list */
extern AnimState *gAnimFreeList; /* released list */

/* Unlink the first state animating this object from gAnimActiveList and
   push it onto gAnimFreeList; returns the state or NULL. */
AnimState *AnimStop(SceneObject *obj)
{
    AnimState *prev = 0;
    AnimState *node;

    for (node = gAnimActiveList; node != 0; node = node->next) {
        if (node->obj == obj) {
            if (prev == 0) {
                gAnimActiveList = node->next;
            } else {
                prev->next = node->next;
            }
            node->next = gAnimFreeList;
            gAnimFreeList = node;
            break;
        }
        prev = node;
    }
    return node;
}
