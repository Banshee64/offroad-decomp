/* libultra: __osContRamRead, __osPackRamReadData. One retail object (contramread.o in the SDK archive). */
/* module: 0x800666F0 0x80066AD0 */
#include "offroad_names.h"
#include "offroad_os.h"
#include "offroad_audio.h"

extern unsigned char __osContLastCmd;
extern void __osSiGetAccess(void);
extern void __osSiRelAccess(void);
extern void __osPackRamReadData(int channel, unsigned short address);
extern unsigned char __osContDataCrc(unsigned char *data);
extern int __osPfsGetStatus(void *queue, int channel);
/*
 * __osContRamRead: reads the 32-byte Controller Pak block at address on channel
 * into buffer, retrying up to three times on a data CRC mismatch (a changed or
 * removed pak returns __osPfsGetStatus's error).
 */
int __osContRamRead(void *mq, int channel, unsigned short address,
                  unsigned char *buffer) {
    int result;
    int i;
    unsigned char *ptr;
    __OSContRamReadFormat packet;
    int retry;
    result = 0;
    ptr = (unsigned char *)&__osPfsPifRam;
    retry = 2;
    __osSiGetAccess();
    __osContLastCmd = 2;
    __osPackRamReadData(channel, address);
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
            unsigned char crc = __osContDataCrc(packet.data);
            if (crc != packet.datacrc) {
                result = __osPfsGetStatus(mq, channel);
                if (result != 0) {
                    __osSiRelAccess();
                    return result;
                }
                result = 4;
            } else {
                for (i = 0; i < 32; i++) *buffer++ = packet.data[i];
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
 * __osPackRamReadData: builds the PIF command block for a Controller Pak read
 * (command 2, address with its CRC) on channel in __osPfsPifRam.
 */
void __osPackRamReadData(int channel, unsigned short address) {
    unsigned char *ptr;
    __OSContRamReadFormat packet;
    int i;
    ptr = (unsigned char *)__osPfsPifRam.ramarray;
    for (i = 15; i >= 0; i--) ((unsigned int *)&__osPfsPifRam)[i] = 0;
    __osPfsPifRam.pifstatus = 1;
    packet.dummy = 0xff;
    packet.txsize = 3;
    packet.rxsize = 0x21;
    packet.cmd = 2;
    packet.address = (address << 5) | __osContAddressCrc(address);
    packet.datacrc = 0xff;
    for (i = 0; i < 32; i++) packet.data[i] = 0xff;
    if (channel != 0) {
        for (i = 0; i < channel; i++) *ptr++ = 0;
    }
    *(__OSContRamReadFormat *)ptr = packet;
    ptr += sizeof(__OSContRamReadFormat);
    ptr[0] = 0xfe;
}
