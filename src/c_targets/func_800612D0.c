typedef struct {
    void *head;
    void *tail;
    int valid_count;
    int first;
    int message_count;
    void *buffer;
} SemanticPiQueue;
extern int D_80085AA0;
extern SemanticPiQueue D_800D53F8;
extern void *D_80090390;
extern void func_80061EF0(SemanticPiQueue *queue, void *buffer, int count);
extern int func_80062570(SemanticPiQueue *queue, void *message, int flags);
void func_800612D0(void) {
    D_80085AA0 = 1;
    func_80061EF0(&D_800D53F8, &D_80090390, 1);
    func_80062570(&D_800D53F8, 0, 0);
}
