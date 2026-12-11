#include "offroad_names.h"
#include "offroad_object.h"

void ObjListPush(SceneObject *head, SceneObject *node) {
    node->listNext = head->listNext;
    head->listNext = node;
    node->link = 0;
}
