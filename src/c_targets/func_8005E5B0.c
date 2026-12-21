#include "offroad_scheduler_matching.h"
#include "offroad_os.h"

extern u8 __osMaxControllers;

/* Decode each controller response record from the PIF DMA buffer. */
void osContGetReadData(OSContPad *data) {
    u8 *input = (u8 *)&__osContPifRam;
    s32 index;
    __OSContReadFormat read_format;

    for (index = 0; index < __osMaxControllers; index++, input += 8, data++) {
        read_format = *(__OSContReadFormat *)input;
        data->errno = (read_format.rxsize & 0xc0) >> 4;
        if (data->errno == 0) {
            data->button = read_format.button;
            data->stick_x = read_format.stick_x;
            data->stick_y = read_format.stick_y;
        }
    }
}
