#include "offroad_names.h"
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
extern SemanticPifRam __osPfsPifRam;
extern unsigned char D_800970E4;
extern void __osSiGetAccess(void);
extern void __osSiRelAccess(void);
extern void __osPfsRequestData(unsigned char command);
extern void __osPfsGetInitData(unsigned char *pattern, SemanticPlugStatus *data);
extern long __osSiRawStartDma(long direction, void *address);
extern long func_800623F0(SemanticMesgQueue *queue, void **message, long flags);

long osPfsIsPlug(SemanticMesgQueue *queue, unsigned char *pattern)
{
    long ret = 0;
    void *dummy;
    unsigned char bitpattern;
    SemanticPlugStatus data[4];
    int channel;
    unsigned char bits = 0;
    int crc_error_cnt = 3;

    __osSiGetAccess();
    while (1) {
        __osPfsRequestData(0);
        ret = __osSiRawStartDma(1, &__osPfsPifRam);
        func_800623F0(queue, &dummy, 1);
        ret = __osSiRawStartDma(0, &__osPfsPifRam);
        func_800623F0(queue, &dummy, 1);
        __osPfsGetInitData(&bitpattern, data);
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
    __osSiRelAccess();
    *pattern = bits;
    return ret;
}
