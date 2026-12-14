#include "offroad_names.h"
#include "offroad_object.h"
/* Unlink a node from its doubly linked object list. */
void ObjDListUnlink(ObjDListNode *node) {
    node->prev->next = node->next;
    if (node->next != 0) node->next->prev = node->prev;
}
