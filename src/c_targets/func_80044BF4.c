typedef struct Node {
    int unk0;
    struct Node *next;
    struct Node *prev;
    int state;
} Node;

void func_80044BF4(Node *head, Node *node) {
    Node *next = head->next;

    node->prev = head;
    node->next = next;
    head->next = node;
    if (next != 0) {
        next->prev = node;
    }
}
