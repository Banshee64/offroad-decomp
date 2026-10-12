typedef struct {
    void *head;
    void *tail;
    int valid_count;
    int first;
    int message_count;
    void *buffer;
} SemanticPiQueue;
extern int D_80085AA0;
extern SemanticPiQueue create_queue __asm__("__osPiAccessQueue");
extern SemanticPiQueue send_queue __asm__("__osPiAccessQueue");
extern SemanticPiQueue receive_queue __asm__("__osPiAccessQueue");
extern void *D_80090390;
extern void func_80061EF0(SemanticPiQueue *queue, void *buffer, int count);
extern int func_80062570(SemanticPiQueue *queue, void *message, int flags);
extern int func_800623F0(SemanticPiQueue *queue, void **message, int flags);
void func_80061324(void) {
    void *message;
    if (!D_80085AA0) {
        D_80085AA0 = 1;
        func_80061EF0(&create_queue, &D_80090390, 1);
        func_80062570(&send_queue, 0, 0);
    }
    func_800623F0(&receive_queue, &message, 1);
}
