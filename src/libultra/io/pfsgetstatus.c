/* libultra: __osPfsGetStatus. One retail object (pfsgetstatus.o in the SDK archive). */
/* module: 0x800601B0 0x800602B0 */
#include "offroad_names.h"
#include "offroad_os.h"
#include "offroad_audio.h"

extern void __osPfsRequestData(unsigned char command);
extern void __osPfsGetInitData(unsigned char *pattern, OSContStatus *data);
/* __osPfsGetStatus: query controller status over SI and report whether a
 * pak is present (0), missing (1), changed (2) or in error (4). */
int __osPfsGetStatus(void *queue, int channel) {
    int result;
    void *message;
    OSContStatus data[4];
    unsigned char pattern;
    result = 0;
    __osPfsRequestData(0);
    result = __osSiRawStartDma(1, &__osPfsPifRam);
    osRecvMesg(queue, &message, 1);
    result = __osSiRawStartDma(0, &__osPfsPifRam);
    osRecvMesg(queue, &message, 1);
    __osPfsGetInitData(&pattern, data);
    if ((data[channel].status & 1) != 0 &&
        (data[channel].status & 2) != 0) return 2;
    if (data[channel].errno != 0 ||
        (data[channel].status & 1) == 0) return 1;
    if ((data[channel].status & 4) != 0) return 4;
    return result;
}
