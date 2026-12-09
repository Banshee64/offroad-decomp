/* kmc-flags: -g */
/* Construct a companion and copy its initial position and orientation words. */
#include "offroad_dma_matching.h"
extern u32 *ObjAllocIndexed(u32);
u32 *ObjCloneAttached(u32 *parent)
{
    u32 *child = ObjAllocIndexed(0);
    u32 flags;
    ((float *)child)[12] = ((float *)parent)[12];
    ((float *)child)[13] = ((float *)parent)[13];
    ((float *)child)[14] = ((float *)parent)[14];
    child[15] = parent[15];
    child[16] = parent[16];
    child[17] = parent[17];
    flags = parent[6] & 0xFF00FFFFu;
    child[7] = 6;
    child[2] = (u32)(unsigned long)parent;
    child[6] = flags;
    return child;
}
