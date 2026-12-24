/* libultra: osPfsIsPlug, __osPfsRequestData, __osPfsGetInitData. One retail object (pfsisplug.o in the SDK archive). */
/* module: 0x80068050 0x80068350 */
#include "offroad_names.h"
#include "offroad_os.h"
#include "offroad_audio.h"

extern unsigned char __osMaxControllers;
extern void __osSiGetAccess(void);
extern void __osSiRelAccess(void);
extern void __osPfsRequestData(unsigned char command);
extern void __osPfsGetInitData(unsigned char *pattern, OSContStatus *data);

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
        for (channel = 0; channel < __osMaxControllers; channel++) {
            if ((data[channel].status & 4) == 0) {
                crcErrorCount--;
                break;
            }
        }
        if (channel == __osMaxControllers) crcErrorCount = 0;
        if (crcErrorCount < 1) break;
    }
    for (channel = 0; channel < __osMaxControllers; channel++) {
        if (data[channel].errno == 0 && (data[channel].status & 1) != 0) {
            bits |= 1 << channel;
        }
    }
    __osSiRelAccess();
    *pattern = bits;
    return ret;
}

extern unsigned char __osContLastCmd;
/*
 * __osPfsRequestData: fills __osPfsPifRam with `command` (status request) for every
 * controller and records it as __osContLastCmd.
 */
void __osPfsRequestData(unsigned char command) {
    unsigned char *ptr;
    unsigned int *pifStatus;
    __OSContRequesFormat packet;
    int i;
    __osContLastCmd = command;
    for (i = 15; i >= 0; i--) ((unsigned int *)&__osPfsPifRam)[i] = 0;
    pifStatus = &__osPfsPifRam.pifstatus;
    ptr = (unsigned char *)pifStatus - 60;
    *pifStatus = 1;
    packet.dummy = 0xff;
    packet.txsize = 1;
    packet.rxsize = 3;
    packet.cmd = command;
    packet.typeh = 0xff;
    packet.typel = 0xff;
    packet.status = 0xff;
    packet.dummy1 = 0xff;
    for (i = 0; i < __osMaxControllers; i++) {
        *(__OSContRequesFormat *)ptr = packet;
        ptr += sizeof(__OSContRequesFormat);
    }
    *ptr = 0xfe;
}

/*
 * __osPfsGetInitData: reads each controller's status reply from __osPfsPifRam into
 * data[] and sets bit n of *pattern for each controller that answered.
 */
void __osPfsGetInitData(unsigned char *pattern, OSContStatus *data) {
    unsigned char *ptr;
    __OSContRequesFormat packet;
    int i;
    unsigned char bits;
    bits = 0;
    ptr = (unsigned char *)&__osPfsPifRam;
    for (i = 0; i < __osMaxControllers;
         i++, ptr += sizeof(__OSContRequesFormat), data++) {
        packet = *(__OSContRequesFormat *)ptr;
        data->errno = (packet.rxsize & 0xc0) >> 4;
        if (data->errno == 0) {
            data->type = (packet.typel << 8) | packet.typeh;
            data->status = packet.status;
            bits |= 1 << i;
        }
    }
    *pattern = bits;
}
