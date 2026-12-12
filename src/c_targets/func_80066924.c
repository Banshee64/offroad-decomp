#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef struct {
    unsigned char dummy;
    unsigned char txsize;
    unsigned char rxsize;
    unsigned char command;
    unsigned short address;
    unsigned char data[32];
    unsigned char datacrc;
} SemanticRamPacket;
typedef struct {
    unsigned int ram[15];
    unsigned int status;
} SemanticPifRam;
extern SemanticPifRam __osPfsPifRam;
extern unsigned char __osContAddressCrc(unsigned short address);
void __osPackRamReadData(int channel, unsigned short address) {
    unsigned char *ptr;
    SemanticRamPacket packet;
    int i;
    ptr = (unsigned char *)__osPfsPifRam.ram;
    for (i = 15; i >= 0; i--) ((unsigned int *)&__osPfsPifRam)[i] = 0;
    __osPfsPifRam.status = 1;
    packet.dummy = 0xff;
    packet.txsize = 3;
    packet.rxsize = 0x21;
    packet.command = 2;
    packet.address = (address << 5) | __osContAddressCrc(address);
    packet.datacrc = 0xff;
    for (i = 0; i < 32; i++) packet.data[i] = 0xff;
    if (channel != 0) {
        for (i = 0; i < channel; i++) *ptr++ = 0;
    }
    *(SemanticRamPacket *)ptr = packet;
    ptr += sizeof(SemanticRamPacket);
    ptr[0] = 0xfe;
}
