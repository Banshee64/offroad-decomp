typedef struct SemanticNode { struct SemanticNode *next; struct SemanticNode *prev; } SemanticNode;
void func_8005C32C(SemanticNode *node, SemanticNode *target) {
    node->next = target->next;
    node->prev = target;
    if (target->next != 0) target->next->prev = node;
    target->next = node;
}
