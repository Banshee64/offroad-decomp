/* kmc-flags: -g */
#include "offroad_types.h"
extern int osPfsFindFile(void *, u16, u32, u8 *, u8 *, int *);
/* osPfsFindFile on a Controller Pak. */
int PakFindFile(void *pfs, u32 companyCode, u32 gameCode, u8 *gameName, u8 *extName, int *fileNo) {
    int result = osPfsFindFile(pfs, (u16)companyCode, gameCode, gameName, extName, fileNo);
    return result;
}
