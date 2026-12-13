#include "offroad_scheduler_matching.h"
#include "offroad_os.h"

extern u8 D_800970E4;
extern OSPifRam D_80094B00; /* __osContPifRam */

/* __osPackReadData: build one controller-read PIF command for each channel. */
void __osPackReadData(void)
{
    __OSContReadFormat read_format;
    u8 *output;
    s32 index;

    output = (u8 *)&D_80094B00;
    for (index = 15; index >= 0; index--)
        ((u32 *)output)[index] = 0;
    D_80094B00.pifstatus = 1;
    read_format.dummy = 0xff;
    read_format.txsize = 1;
    read_format.rxsize = 4;
    read_format.cmd = 1;
    read_format.button = -1;
    read_format.stick_x = -1;
    read_format.stick_y = -1;
    for (index = 0; index < D_800970E4; index++) {
        *(__OSContReadFormat *)output = read_format;
        output += sizeof(read_format);
    }
    *output = 0xfe;
}

/* OFFROAD_TRAILING_ZERO_PADDING: indexed range has one zero alignment word. */
