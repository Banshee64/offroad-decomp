#include "offroad_names.h"
#include "offroad_os.h"
#include "offroad_audio.h"
extern unsigned char __osPfsPifRam[64];
extern unsigned char D_80102110; /* __osContLastCmd */
extern void __osSiGetAccess(void);
extern void __osSiRelAccess(void);
extern void __osPackRamWriteData(int channel, unsigned short address,
                         unsigned char *buffer);
extern int __osSiRawStartDma(int direction, void *address);
extern int osRecvMesg(void *queue, void *message, int flags);
extern unsigned char __osContDataCrc(unsigned char *data);
extern int __osPfsGetStatus(void *queue, int channel);
/*
 * __osContRamWrite: writes buffer to the 32-byte Controller Pak block at address on
 * channel (blocks 1-6 only when forced), retrying up to three times when the
 * returned data CRC does not match.
 */
int __osContRamWrite(void *mq, int channel, unsigned short address,
                  unsigned char *buffer, int force) {
    int result;
    int i;
    unsigned char *ptr;
    __OSContRamReadFormat packet;
    int retry;
    result = 0;
    ptr = __osPfsPifRam;
    retry = 2;
    if (force != 1 && address < 7 && address != 0) return 0;
    __osSiGetAccess();
    D_80102110 = 3;
    __osPackRamWriteData(channel, address, buffer);
    result = __osSiRawStartDma(1, __osPfsPifRam);
    osRecvMesg(mq, 0, 1);
    do {
        result = __osSiRawStartDma(0, __osPfsPifRam);
        osRecvMesg(mq, 0, 1);
        ptr = __osPfsPifRam;
        if (channel != 0) {
            for (i = 0; i < channel; i++) ptr++;
        }
        packet = *(__OSContRamReadFormat *)ptr;
        result = (packet.rxsize & 0xc0) >> 4;
        if (result == 0) {
            if (__osContDataCrc(buffer) != packet.datacrc) {
                result = __osPfsGetStatus(mq, channel);
                if (result != 0) {
                    __osSiRelAccess();
                    return result;
                }
                result = 4;
            }
        } else {
            result = 1;
        }
        if (result != 4) break;
    } while (retry-- >= 0);
    __osSiRelAccess();
    return result;
}
