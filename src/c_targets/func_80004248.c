#include "offroad_names.h"
#include "offroad_object.h"

extern AnimState *gAnimActiveList;

/* Return the active AnimState running on obj, or 0. */
AnimState *AnimFind(SceneObject *obj) {
    AnimState *node = gAnimActiveList;

    while (node != 0) {
        if (node->obj == obj) {
            break;
        }
        node = node->next;
    }

    return node;
}
