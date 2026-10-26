/* OFFROAD_TRAILING_ZERO_PADDING */
typedef struct SemanticNode { struct SemanticNode *next; struct SemanticNode *prev; } SemanticNode;
void func_8005C34C(SemanticNode *node) {
    if (node->next != 0) node->next->prev = node->prev;
    if (node->prev != 0) node->prev->next = node->next;
}
