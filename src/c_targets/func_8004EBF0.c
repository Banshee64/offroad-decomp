/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_os.h"
/* Split a ROM-to-RAM transfer into 0x6000-byte requests, submitting each one;
   unless flag 0x20 is set, wait until the last request reports completion.
   Returns the nonzero 0x20 flag or the completion bit. */
typedef struct {
    u32 romAddr;
    u32 dramAddr;
    s32 size;
    u32 flags;
} DmaTransfer;
extern OffroadDmaRequest gDmaRequests[];
extern DmaTransfer gDmaReadState;
extern OffroadDmaRequest *DmaSubmit(OffroadDmaRequest *);

s32 DmaRead(u32 romAddr, u32 dramAddr, s32 size, u32 flags)
{
    OffroadDmaRequest *request = gDmaRequests;
    s32 chunk;
    s32 result;

    gDmaReadState.romAddr = romAddr;
    gDmaReadState.dramAddr = dramAddr;
    gDmaReadState.size = size;
    gDmaReadState.flags = flags & ~0x20;
    for (;;) {
        chunk = gDmaReadState.size;
        if (chunk > 0x6000) chunk = 0x6000;
        request->romAddr = gDmaReadState.romAddr;
        request->dramAddr = (void *)gDmaReadState.dramAddr;
        request->size = chunk;
        request->flags = gDmaReadState.flags;
        DmaSubmit(request);
        gDmaReadState.size -= chunk;
        if (gDmaReadState.size == 0) break;
        request++;
        gDmaReadState.romAddr += chunk;
        gDmaReadState.dramAddr += chunk;
    }
    result = flags & 0x20;
    if (!result) {
        do {
            result = request->flags & 0x8000;
        } while (!result);
    }
    return result;
}
