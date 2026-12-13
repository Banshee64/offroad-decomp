#include "offroad_names.h"
#include "offroad_object.h"

extern AnimState *gAnimActiveList;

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
