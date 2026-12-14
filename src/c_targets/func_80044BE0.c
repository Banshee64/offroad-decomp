#include "offroad_names.h"
#include "offroad_object.h"

/* Push node on the front of a singly linked object list and clear its link
 * word. */
void ObjListPush(SceneObject *head, SceneObject *node) {
    node->listNext = head->listNext;
    head->listNext = node;
    node->link = 0;
}
