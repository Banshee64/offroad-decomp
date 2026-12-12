#include "offroad_names.h"
typedef struct {
    unsigned char dummy;
    unsigned char txsize;
    unsigned char rxsize;
    unsigned char command;
    unsigned short address;
    unsigned char data[32];
    unsigned char datacrc;
} SemanticRamReadPacket;
extern unsigned char __osPfsPifRam[64];
extern unsigned char D_80102110;
extern void __osSiGetAccess(void);
extern void __osSiRelAccess(void);
extern void __osPackRamReadData(int channel, unsigned short address);
extern int __osSiRawStartDma(int direction, void *address);
extern int func_800623F0(void *queue, void *message, int flags);
extern unsigned char __osContDataCrc(unsigned char *data);
extern int __osPfsGetStatus(void *queue, int channel);
int __osContRamRead(void *queue, int channel, unsigned short address,
                  unsigned char *buffer) {
    int result;
    int i;
    unsigned char *ptr;
    SemanticRamReadPacket packet;
    int retry;
    result = 0;
    ptr = __osPfsPifRam;
    retry = 2;
    __osSiGetAccess();
    D_80102110 = 2;
    __osPackRamReadData(channel, address);
    result = __osSiRawStartDma(1, __osPfsPifRam);
    func_800623F0(queue, 0, 1);
    do {
        result = __osSiRawStartDma(0, __osPfsPifRam);
        func_800623F0(queue, 0, 1);
        ptr = __osPfsPifRam;
        if (channel != 0) {
            for (i = 0; i < channel; i++) ptr++;
        }
        packet = *(SemanticRamReadPacket *)ptr;
        result = (packet.rxsize & 0xc0) >> 4;
        if (result == 0) {
            unsigned char crc = __osContDataCrc(packet.data);
            if (crc != packet.datacrc) {
                result = __osPfsGetStatus(queue, channel);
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
