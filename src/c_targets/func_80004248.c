typedef struct OffroadKeyNode {
    struct OffroadKeyNode *next;
    int key;
} OffroadKeyNode;

extern OffroadKeyNode *D_80105EAC;

OffroadKeyNode *func_80004248(int key) {
    OffroadKeyNode *node = D_80105EAC;

    while (node != 0) {
        if (node->key == key) {
            break;
        }
        node = node->next;
    }

    return node;
}
