#include "offroad_names.h"
typedef struct Node {
    int unk0;
    struct Node *next;
    struct Node *prev;
    int state;
} Node;

void ObjListPushDouble(Node *head, Node *node) {
    Node *next = head->next;

    node->prev = head;
    node->next = next;
    head->next = node;
    if (next != 0) {
        next->prev = node;
    }
}
