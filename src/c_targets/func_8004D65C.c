/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
#include "offroad_audio.h"
extern int osPfsAllocateFile(void *, u16, u32, u8 *, u8 *, int, int *);
extern u8 gSiQueue[], gContStatus[][4];
extern int osContStartQuery(void *), osRecvMesg(void *, void *, int);
extern void osContGetQuery(void *);
/* PakAllocateFile: create a 0x800-byte note (osPfsAllocateFile). PadIsConnected:
   query the controllers and return 1 if port index reports no error. */
int PakAllocateFile(void *pfs, u32 companyCode, u32 gameCode, u8 *gameName, u8 *extName, int *fileNo) {
    int result = osPfsAllocateFile(pfs, (u16)companyCode, gameCode, gameName, extName, 0x800, fileNo);
    return result;
}
int PadIsConnected(int index) {
    int result;
    osContStartQuery(gSiQueue);
    osRecvMesg(gSiQueue, 0, 1);
    osContGetQuery(gContStatus);
    result = gContStatus[index][3] == 0;
    return result;
}
