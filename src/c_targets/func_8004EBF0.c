/* kmc-flags: -g */
#include "offroad_types.h"
/* Split a ROM-to-RAM transfer into 0x6000-byte requests, submitting each one;
   unless flag 0x20 is set, wait until the last request reports completion.
   Returns the nonzero 0x20 flag or the completion bit. */
typedef struct {
    u32 romAddr;
    u32 dramAddr;
    s32 size;
    u32 flags;
} DmaTransfer;
extern OffroadDmaRequest D_80106020[];
extern DmaTransfer D_80088368;
extern OffroadDmaRequest *func_8004ECF8(OffroadDmaRequest *);

s32 func_8004EBF0(u32 romAddr, u32 dramAddr, s32 size, u32 flags)
{
    OffroadDmaRequest *request = D_80106020;
    s32 chunk;
    s32 result;

    D_80088368.romAddr = romAddr;
    D_80088368.dramAddr = dramAddr;
    D_80088368.size = size;
    D_80088368.flags = flags & ~0x20;
    for (;;) {
        chunk = D_80088368.size;
        if (chunk > 0x6000) chunk = 0x6000;
        request->romAddr = D_80088368.romAddr;
        request->dramAddr = (void *)D_80088368.dramAddr;
        request->size = chunk;
        request->flags = D_80088368.flags;
        func_8004ECF8(request);
        D_80088368.size -= chunk;
        if (D_80088368.size == 0) break;
        request++;
        D_80088368.romAddr += chunk;
        D_80088368.dramAddr += chunk;
    }
    result = flags & 0x20;
    if (!result) {
        do {
            result = request->flags & 0x8000;
        } while (!result);
    }
    return result;
}
