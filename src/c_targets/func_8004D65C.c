/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
#include "offroad_audio.h"
#include "offroad_os.h"
/* PakAllocateFile: create a 0x800-byte note (osPfsAllocateFile). PadIsConnected:
   query the controllers and return 1 if port index reports no error. */
s32 PakAllocateFile(OSPfs *pfs, u32 companyCode, u32 gameCode, u8 *gameName, u8 *extName, s32 *fileNo) {
    int result = osPfsAllocateFile(pfs, (u16)companyCode, gameCode, gameName, extName, 0x800, fileNo);
    return result;
}
int PadIsConnected(int index) {
    int result;
    osContStartQuery(&gSiQueue);
    osRecvMesg(&gSiQueue, 0, 1);
    osContGetQuery(gContStatus);
    result = gContStatus[index].errno == 0;
    return result;
}
