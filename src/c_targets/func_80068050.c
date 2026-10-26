/* osPfsIsPlug (libultra pfsisplug.c). */
typedef struct {
    unsigned short type;
    unsigned char status;
    unsigned char error;
} SemanticPlugStatus;
typedef struct SemanticMesgQueue SemanticMesgQueue;
typedef struct {
    unsigned long ramarray[15];
    unsigned long pifstatus;
} SemanticPifRam;
extern SemanticPifRam D_8012C2E8;
extern unsigned char D_800970E4;
extern void func_800665A4(void);
extern void func_80066610(void);
extern void func_800681CC(unsigned char command);
extern void func_80068290(unsigned char *pattern, SemanticPlugStatus *data);
extern long func_80066490(long direction, void *address);
extern long func_800623F0(SemanticMesgQueue *queue, void **message, long flags);

long func_80068050(SemanticMesgQueue *queue, unsigned char *pattern)
{
    long ret = 0;
    void *dummy;
    unsigned char bitpattern;
    SemanticPlugStatus data[4];
    int channel;
    unsigned char bits = 0;
    int crc_error_cnt = 3;

    func_800665A4();
    while (1) {
        func_800681CC(0);
        ret = func_80066490(1, &D_8012C2E8);
        func_800623F0(queue, &dummy, 1);
        ret = func_80066490(0, &D_8012C2E8);
        func_800623F0(queue, &dummy, 1);
        func_80068290(&bitpattern, data);
        for (channel = 0; channel < D_800970E4; channel++) {
            if ((data[channel].status & 4) == 0) {
                crc_error_cnt--;
                break;
            }
        }
        if (channel == D_800970E4) crc_error_cnt = 0;
        if (crc_error_cnt < 1) break;
    }
    for (channel = 0; channel < D_800970E4; channel++) {
        if (data[channel].error == 0 && (data[channel].status & 1) != 0) {
            bits |= 1 << channel;
        }
    }
    func_80066610();
    *pattern = bits;
    return ret;
}
