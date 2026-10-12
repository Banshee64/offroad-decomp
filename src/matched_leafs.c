typedef struct InitListStruct {
    char pad0[0x10];
    int active;
    char pad14[0x54];
    int value;
    void *head;
    void *tail;
} InitListStruct;

typedef struct ActiveValueStruct {
    char pad0[4];
    int value;
    char pad8[8];
    int active;
} ActiveValueStruct;

typedef struct Node {
    int pad0;
    struct Node *next;
    struct Node *prev;
    int state;
} Node;

void *func_80040E3C(void *ptr) {
    return ptr;
}

void func_80043ED0(InitListStruct *self, int value) {
    void *list = (char *)self + 0x4B0;
    self->head = list;
    self->tail = list;
    self->value = value;
    self->active = 1;
}

void func_80043EEC(ActiveValueStruct *self, int value) {
    self->value = value;
    self->active = 1;
}

void func_80044BE0(Node *head, Node *node) {
    node->next = head->next;
    head->next = node;
    node->state = 0;
}

int func_8005728C(void) {
    return 120;
}
