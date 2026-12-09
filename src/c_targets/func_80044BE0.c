#include "offroad_names.h"
typedef struct Node {
    int pad0;
    struct Node *next;
    struct Node *prev;
    int state;
} Node;

void ObjListPush(Node *head, Node *node) {
    node->next = head->next;
    head->next = node;
    node->state = 0;
}
