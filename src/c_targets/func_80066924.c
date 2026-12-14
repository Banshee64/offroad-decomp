#include "offroad_names.h"
#include "offroad_os.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
extern OSPifRam __osPfsPifRam;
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
