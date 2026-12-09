#include "offroad_names.h"
typedef struct OffroadKeyNode {
    struct OffroadKeyNode *next;
    int key;
} OffroadKeyNode;

extern OffroadKeyNode *gAnimActiveList;

OffroadKeyNode *AnimFind(int key) {
    OffroadKeyNode *node = gAnimActiveList;

    while (node != 0) {
        if (node->key == key) {
            break;
        }
        node = node->next;
    }

    return node;
}
