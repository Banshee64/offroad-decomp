#include "offroad_names.h"
#include "offroad_object.h"
void ObjDListUnlink(ObjDListNode *node) {
    node->prev->next = node->next;
    if (node->next != 0) node->next->prev = node->prev;
}
