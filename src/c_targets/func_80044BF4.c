#include "offroad_names.h"
#include "offroad_object.h"

/* Link node into a doubly linked object list right after head. */
void ObjListPushDouble(ObjDListNode *head, ObjDListNode *node) {
    ObjDListNode *next = head->next;

    node->prev = head;
    node->next = next;
    head->next = node;
    if (next != 0) {
        next->prev = node;
    }
}
