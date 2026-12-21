#include "offroad_scheduler_matching.h"
#include "offroad_os.h"

extern u8 __osMaxControllers;

/* Build the PIF status-request command list for every active controller. */
void __osPackRequestData(u8 command) {
    u8 *output;
    __OSContRequesFormat request;
    s32 index;
    u32 *word;
    u32 *status;

    for (index = 15, word = &__osContPifRam.pifstatus; index >= 0; index--) {
        *word = 0;
        word--;
    }
    status = &__osContPifRam.pifstatus;
    output = (u8 *)status - 0x3c;
    *status = 1;

    request.dummy = 0xff;
    request.txsize = 1;
    request.rxsize = 3;
    request.cmd = command;
    request.typeh = 0xff;
    request.typel = 0xff;
    request.status = 0xff;
    request.dummy1 = 0xff;

    for (index = 0; index < __osMaxControllers; index++, output += sizeof(request)) {
        *(__OSContRequesFormat *)output = request;
    }
    *output = 0xfe;
}
