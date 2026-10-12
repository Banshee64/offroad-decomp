typedef struct Node {
    int pad0;
    struct Node *next;
    struct Node *prev;
    int state;
} Node;

void func_80044BE0(Node *head, Node *node) {
    node->next = head->next;
    head->next = node;
    node->state = 0;
}
