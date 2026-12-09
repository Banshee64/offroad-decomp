#include "offroad_names.h"
typedef struct SemanticNode { int pad0; struct SemanticNode *next; struct SemanticNode *prev; } SemanticNode;
void ObjDListUnlink(SemanticNode *node) {
    node->prev->next = node->next;
    if (node->next != 0) node->next->prev = node->prev;
}
