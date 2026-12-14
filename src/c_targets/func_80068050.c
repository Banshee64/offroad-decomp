#include "offroad_names.h"
#include "offroad_os.h"
#include "offroad_audio.h"
extern OSPifRam __osPfsPifRam;
extern unsigned char D_800970E4; /* __osMaxControllers */
extern void __osSiGetAccess(void);
extern void __osSiRelAccess(void);
extern void __osPfsRequestData(unsigned char command);
extern void __osPfsGetInitData(unsigned char *pattern, OSContStatus *data);
extern long __osSiRawStartDma(long direction, void *address);
extern long osRecvMesg(OSMesgQueue *queue, void **message, long flags);

/*
 * osPfsIsPlug (libultra pfsisplug.c): polls the controllers' status (retrying while
 * any reports a CRC error, at most three times) and sets bit n of *pattern for
 * each controller n with a pak inserted.
 */
long osPfsIsPlug(OSMesgQueue *mq, unsigned char *pattern)
{
    long ret = 0;
    void *dummy;
    unsigned char bitpattern;
    OSContStatus data[4];
    int channel;
    unsigned char bits = 0;
    int crcErrorCount = 3;

    __osSiGetAccess();
    while (1) {
        __osPfsRequestData(0);
        ret = __osSiRawStartDma(1, &__osPfsPifRam);
        osRecvMesg(mq, &dummy, 1);
        ret = __osSiRawStartDma(0, &__osPfsPifRam);
        osRecvMesg(mq, &dummy, 1);
        __osPfsGetInitData(&bitpattern, data);
        for (channel = 0; channel < D_800970E4; channel++) {
            if ((data[channel].status & 4) == 0) {
                crcErrorCount--;
                break;
            }
        }
        if (channel == D_800970E4) crcErrorCount = 0;
        if (crcErrorCount < 1) break;
    }
    for (channel = 0; channel < D_800970E4; channel++) {
        if (data[channel].errno == 0 && (data[channel].status & 1) != 0) {
            bits |= 1 << channel;
        }
    }
    __osSiRelAccess();
    *pattern = bits;
    return ret;
}
