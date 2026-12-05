/* kmc-flags: -g */
/* Parked clean-C draft of func_8003E38C (pass 49, 2026-12-03); the installed
 * src/c_targets version still uses DMA_LOCAL/SCHEDULER register pins.
 * Native score: aligned 9 / masked 5 (all after the first block are branch
 * offsets shifted by one word). Plain C with -g reproduces everything except
 * retail's entry `move t4,a3`. Forms with retail evidence:
 * - The fourth parameter is the `flags` variable (retail: lh a3,24(a3),
 *   delta in a3, object[0] / node[1] / node[5] all in a3).
 * - `id` is reused as the tag (sll v0,a1,16; ori a1,v0,0x8000).
 * - Search loop tests before copying: `flags = node[1]; if (!flags) goto
 *   done; node = flags;` (beqz a3 with move t4,a3 in the delay slot; a copy
 *   before the test makes node canonical in CSE and the test reads node).
 * - The 0x800 test exits early: `if (!second) { result = node; goto done; }`
 *   (reorg puts result = node in the beqz delay slot; written as an if/else
 *   CSE makes result canonical and node[2] becomes result[2]).
 * Left: retail keeps the incoming pointer in t4 (node's register) for the
 * early return. With `node = flags` at entry, cse.c make_regs_eqv makes node
 * canonical (it outlives flags), the parameter's entry copy dies, combine
 * folds it into node = a3, node prefers a3 and flags drops to t0. With a
 * separate `saved` copy (this file), saved is short-lived and gets v0, and
 * reorg emits bne/j instead of beql. global.c set_preference only records
 * hard-register copies, so flags never prefers a3 on its own.
 * Pass 51: retail's delay slots show a shared tail `found: result = node;
 * done: return result;` (beql/beqz steal `move t5,t4` from it), so the
 * early path is `if (flags == result) goto found;` with `node = flags` at
 * entry (node is live from entry anyway: flow cannot correlate the
 * first/second tests). With that tail every branch and delay slot matches
 * (masked 2, same length); only registers differ: make_regs_eqv makes node
 * canonical (its last use, at found, is after flags' last use), so the lh
 * reads node, node takes a3 and flags t0. Copy placements tried (before
 * the if, inside both arms, after the lh, in the condition) all keep it. */
#include "offroad_types.h"
extern s32 D_8006DA10;
extern u32 D_80102058,D_8010389C[],D_801001AC[],D_801001BC[];
extern u32 D_8007F85C,D_8007F860,D_8007F868;
/* Returns the input ID when unresolved, otherwise a cached or linked address. */
u32 func_8003E38C(u32 *object,s32 id,u32 position,u32 flags)
{
    u32 saved=flags;
    u32 node;
    u32 result=(u32)id;
    s32 i;
    u32 first;
    u32 second;
    if((s32)flags<0){
        flags=(s32)((s16 *)flags)[12];
        if(flags==result){result=saved;goto done;}
    }
    for(i=0;i<D_8006DA10;i++){
        flags=position-D_8010389C[i];
        if((s32)flags<0)flags+=D_80102058;
        flags-=D_801001AC[i];
        if((s32)D_801001BC[i]>=(s32)flags)break;
    }
    if(i==D_8006DA10)goto done;
    second=(u32)id<<16;
    flags=object[0];
    first=flags&0x100;
    id=second|0x8000;
    if(first)node=D_8007F85C;
    second=flags&0x200;
    if(second)node=D_8007F860;
    if(first)goto search;
    if(second)goto search;
    node=D_8007F868;
search:
    do {
        flags=((u32 *)node)[1];
        if(!flags)goto done;
        node=flags;
    }while(((u32 *)node)[6]!=(u32)id);
    flags=((u32 *)node)[5];
    second=flags&0x800;
    if(!second){result=node;goto done;}
    result=((u32 *)node)[2];
    if((s32)result<0)goto done;
    result=node;
done:
    return result;
}
