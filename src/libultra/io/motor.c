/* libultra: osMotorStop, osMotorStart, osMotorInit. One retail object (motor.o in the SDK archive). */
/* module: 0x800602B0 0x800609F0 */
#include "offroad_names.h"
#include "offroad_os.h"
#include "offroad_audio.h"

extern unsigned char __osContLastCmd;
extern void __osSiGetAccess(void);
extern void __osSiRelAccess(void);
/* osMotorStop: send the prebuilt rumble-off write for this channel and
 * check the reply's data CRC. */
int osMotorStop(OSPfs *pfs) {
    int i;
    int result;
    unsigned char *pointer;
    __OSContRamReadFormat response;
    pointer = (unsigned char *)&__osPfsPifRam;
    __osSiGetAccess();
    __osContLastCmd = 3;
    __osSiRawStartDma(1, &_MotorStopData[pfs->channel]);
    osRecvMesg(pfs->queue, 0, 1);
    result = __osSiRawStartDma(0, &__osPfsPifRam);
    osRecvMesg(pfs->queue, 0, 1);
    pointer = (unsigned char *)&__osPfsPifRam;
    if (pfs->channel != 0) {
        for (i = 0; i < pfs->channel; i++) pointer++;
    }
    response = *(__OSContRamReadFormat *)pointer;
    result = (response.rxsize & 0xc0) >> 4;
    if (result == 0 && response.datacrc != 0) result = 4;
    __osSiRelAccess();
    return result;
}

/* osMotorStart: send the prebuilt rumble-on write for this channel and
 * check the reply's data CRC (0xEB for a block of ones). */
int osMotorStart(OSPfs *pfs) {
    int i;
    int result;
    unsigned char *pointer;
    __OSContRamReadFormat response;
    pointer = (unsigned char *)&__osPfsPifRam;
    __osSiGetAccess();
    __osContLastCmd = 3;
    __osSiRawStartDma(1, &_MotorStartData[pfs->channel]);
    osRecvMesg(pfs->queue, 0, 1);
    result = __osSiRawStartDma(0, &__osPfsPifRam);
    osRecvMesg(pfs->queue, 0, 1);
    pointer = (unsigned char *)&__osPfsPifRam;
    if (pfs->channel != 0) {
        for (i = 0; i < pfs->channel; i++) pointer++;
    }
    response = *(__OSContRamReadFormat *)pointer;
    result = (response.rxsize & 0xc0) >> 4;
    if (result == 0 && response.datacrc != 0xeb) result = 4;
    __osSiRelAccess();
    return result;
}

extern unsigned char _motorstartbuf[32];
extern unsigned char _motorstopbuf[32];
extern unsigned char __osContAddressCrc(unsigned short address);
extern int __osContRamWrite(void *queue, int channel, unsigned short address,
                        unsigned char *buffer, int force);
extern int __osContRamRead(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
/* osMotorInit (below) probes the Rumble Pak at 0x400 and prebuilds the
 * start/stop PIF write commands; this helper builds one of them. */
static __inline void semantic_make_motor_data(
        int channel, unsigned short address, unsigned char *buffer,
        OSPifRam *motor_data) {
    unsigned char *pointer;
    __OSContRamReadFormat command;
    int i;
    pointer = (unsigned char *)motor_data->ramarray;
    for (i = 0; i < 15; i++) motor_data->ramarray[i] = 0;
    motor_data->pifstatus = 1;
    command.dummy = -1;
    command.txsize = 0x23;
    command.rxsize = 1;
    command.cmd = 3;
    command.address = (address << 5) | __osContAddressCrc(address);
    command.datacrc = -1;
    for (i = 0; i < 32; i++) command.data[i] = *buffer++;
    if (channel != 0) {
        for (i = 0; i < channel; i++) *pointer++ = 0;
    }
    *(__OSContRamReadFormat *)pointer = command;
    pointer += sizeof(__OSContRamReadFormat);
    pointer[0] = 0xfe;
}
int osMotorInit(OSMesgQueue *queue, OSPfs *pfs, int channel) {
    int i;
    int result;
    unsigned char temporary[32];
    pfs->queue = queue;
    pfs->channel = channel;
    pfs->status = 0;
    pfs->activebank = 128;
    for (i = 0; i < 32; i++) temporary[i] = 128;
    result = __osContRamWrite(queue, channel, 1024, temporary, 0);
    if (result == 2)
        result = __osContRamWrite(queue, channel, 1024, temporary, 0);
    if (result != 0) return result;
    result = __osContRamRead(queue, channel, 1024, temporary);
    if (result == 2) result = 4;
    if (result != 0) return result;
    if (temporary[31] != 128) return 11;
    for (i = 0; i < 32; i++) {
        _motorstartbuf[i] = 1;
        _motorstopbuf[i] = 0;
    }
    semantic_make_motor_data(channel, 1536, _motorstartbuf,
                             &_MotorStartData[channel]);
    semantic_make_motor_data(channel, 1536, _motorstopbuf,
                             &_MotorStopData[channel]);
    return 0;
}
