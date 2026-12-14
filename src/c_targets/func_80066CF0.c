#include "offroad_names.h"
#include "offroad_os.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
extern OSPifRam __osPfsPifRam;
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
