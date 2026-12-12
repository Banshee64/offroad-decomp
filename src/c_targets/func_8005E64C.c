#include "offroad_scheduler_matching.h"

typedef struct {
    u8 dummy;
    u8 tx_size;
    u8 rx_size;
    u8 command;
    u16 button;
    signed char stick_x;
    signed char stick_y;
} OffroadContReadFormat;

typedef struct {
    u32 ramarray[15];
    u32 pif_status;
} OffroadPifRam;

extern u8 D_800970E4;
extern OffroadPifRam D_80094B00;

/* __osPackReadData: build one controller-read PIF command for each channel. */
void __osPackReadData(void)
{
    OffroadContReadFormat read_format;
    u8 *output;
    s32 index;

    output = (u8 *)&D_80094B00;
    for (index = 15; index >= 0; index--)
        ((u32 *)output)[index] = 0;
    D_80094B00.pif_status = 1;
    read_format.dummy = 0xff;
    read_format.tx_size = 1;
    read_format.rx_size = 4;
    read_format.command = 1;
    read_format.button = -1;
    read_format.stick_x = -1;
    read_format.stick_y = -1;
    for (index = 0; index < D_800970E4; index++) {
        *(OffroadContReadFormat *)output = read_format;
        output += sizeof(read_format);
    }
    *output = 0xfe;
}

/* OFFROAD_TRAILING_ZERO_PADDING: indexed range has one zero alignment word. */
