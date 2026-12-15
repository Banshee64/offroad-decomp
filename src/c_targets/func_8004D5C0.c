/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_os.h"
/* osPfsFindFile on a Controller Pak. */
s32 PakFindFile(OSPfs *pfs, u32 companyCode, u32 gameCode, u8 *gameName, u8 *extName, s32 *fileNo) {
    int result = osPfsFindFile(pfs, (u16)companyCode, gameCode, gameName, extName, fileNo);
    return result;
}
