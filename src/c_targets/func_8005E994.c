#include "offroad_scheduler_matching.h"

typedef struct {
    u8 dummy;
    u8 tx_size;
    u8 rx_size;
    u8 command;
    u8 type_h;
    u8 type_l;
    u8 status;
    u8 dummy_1;
} OffroadContRequestFormat;

typedef struct {
    u32 ramarray[15];
    u32 pif_status;
} OffroadPifRam;

extern u8 D_800970E4;
extern OffroadPifRam D_80094B00;

/* Build the PIF status-request command list for every active controller. */
void __osPackRequestData(u8 command) {
    u8 *output;
    OffroadContRequestFormat request;
    s32 index;
    u32 *word;
    u32 *status;

    for (index = 15, word = &D_80094B00.pif_status; index >= 0; index--) {
        *word = 0;
        word--;
    }
    status = &D_80094B00.pif_status;
    output = (u8 *)status - 0x3c;
    *status = 1;

    request.dummy = 0xff;
    request.tx_size = 1;
    request.rx_size = 3;
    request.command = command;
    request.type_h = 0xff;
    request.type_l = 0xff;
    request.status = 0xff;
    request.dummy_1 = 0xff;

    for (index = 0; index < D_800970E4; index++, output += sizeof(request)) {
        *(OffroadContRequestFormat *)output = request;
    }
    *output = 0xfe;
}
