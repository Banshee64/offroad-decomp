#include "offroad_names.h"
#include "offroad_object.h"

void ObjListPushDouble(ObjDListNode *head, ObjDListNode *node) {
    ObjDListNode *next = head->next;

    node->prev = head;
    node->next = next;
    head->next = node;
    if (next != 0) {
        next->prev = node;
    }
}
