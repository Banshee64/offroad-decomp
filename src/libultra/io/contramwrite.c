/* libultra: __osContRamWrite, __osPackRamWriteData. One retail object (contramwrite.o in the SDK archive). */
/* module: 0x80066AD0 0x80066EB0 */
#include "offroad_names.h"
#include "offroad_os.h"
#include "offroad_audio.h"

extern unsigned char __osContLastCmd;
extern void __osSiGetAccess(void);
extern void __osSiRelAccess(void);
extern void __osPackRamWriteData(int channel, unsigned short address,
                         unsigned char *buffer);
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
    ptr = (unsigned char *)&__osPfsPifRam;
    retry = 2;
    if (force != 1 && address < 7 && address != 0) return 0;
    __osSiGetAccess();
    __osContLastCmd = 3;
    __osPackRamWriteData(channel, address, buffer);
    result = __osSiRawStartDma(1, &__osPfsPifRam);
    osRecvMesg(mq, 0, 1);
    do {
        result = __osSiRawStartDma(0, &__osPfsPifRam);
        osRecvMesg(mq, 0, 1);
        ptr = (unsigned char *)&__osPfsPifRam;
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

extern unsigned char __osContAddressCrc(unsigned short address);
/*
 * __osPackRamWriteData: builds the PIF command block for a Controller Pak write
 * (command 3, address with its CRC, 32 data bytes) on channel in __osPfsPifRam.
 */
void __osPackRamWriteData(int channel, unsigned short address, unsigned char *buffer) {
    unsigned char *ptr;
    __OSContRamReadFormat packet;
    int i;
    ptr = (unsigned char *)__osPfsPifRam.ramarray;
    for (i = 15; i >= 0; i--) ((unsigned int *)&__osPfsPifRam)[i] = 0;
    __osPfsPifRam.pifstatus = 1;
    packet.dummy = 0xff;
    packet.txsize = 0x23;
    packet.rxsize = 1;
    packet.cmd = 3;
    packet.address = (address << 5) | __osContAddressCrc(address);
    packet.datacrc = 0xff;
    for (i = 0; i < 32; i++) packet.data[i] = *buffer++;
    if (channel != 0) {
        for (i = 0; i < channel; i++) *ptr++ = 0;
    }
    *(__OSContRamReadFormat *)ptr = packet;
    ptr += sizeof(__OSContRamReadFormat);
    ptr[0] = 0xfe;
}
