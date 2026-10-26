/* OFFROAD_TRAILING_ZERO_PADDING */
typedef struct {
    unsigned short type;
    unsigned char status;
    unsigned char error;
} SemanticStatusData;
extern unsigned char D_8012C2E8[64];
extern void func_800681CC(unsigned char command);
extern void func_80068290(unsigned char *pattern, SemanticStatusData *data);
extern int func_80066490(int direction, void *address);
extern int func_800623F0(void *queue, void *message, int flags);
int func_800601B0(void *queue, int channel) {
    int result;
    void *message;
    SemanticStatusData data[4];
    unsigned char pattern;
    result = 0;
    func_800681CC(0);
    result = func_80066490(1, D_8012C2E8);
    func_800623F0(queue, &message, 1);
    result = func_80066490(0, D_8012C2E8);
    func_800623F0(queue, &message, 1);
    func_80068290(&pattern, data);
    if ((data[channel].status & 1) != 0 &&
        (data[channel].status & 2) != 0) return 2;
    if (data[channel].error != 0 ||
        (data[channel].status & 1) == 0) return 1;
    if ((data[channel].status & 4) != 0) return 4;
    return result;
}
