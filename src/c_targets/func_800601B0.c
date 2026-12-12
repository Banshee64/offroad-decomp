#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef struct {
    unsigned short type;
    unsigned char status;
    unsigned char error;
} SemanticStatusData;
extern unsigned char __osPfsPifRam[64];
extern void __osPfsRequestData(unsigned char command);
extern void __osPfsGetInitData(unsigned char *pattern, SemanticStatusData *data);
extern int __osSiRawStartDma(int direction, void *address);
extern int func_800623F0(void *queue, void *message, int flags);
int __osPfsGetStatus(void *queue, int channel) {
    int result;
    void *message;
    SemanticStatusData data[4];
    unsigned char pattern;
    result = 0;
    __osPfsRequestData(0);
    result = __osSiRawStartDma(1, __osPfsPifRam);
    func_800623F0(queue, &message, 1);
    result = __osSiRawStartDma(0, __osPfsPifRam);
    func_800623F0(queue, &message, 1);
    __osPfsGetInitData(&pattern, data);
    if ((data[channel].status & 1) != 0 &&
        (data[channel].status & 2) != 0) return 2;
    if (data[channel].error != 0 ||
        (data[channel].status & 1) == 0) return 1;
    if ((data[channel].status & 4) != 0) return 4;
    return result;
}
