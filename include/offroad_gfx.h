#ifndef OFFROAD_GFX_H
#define OFFROAD_GFX_H

/* Display-list building: the SDK's gbi.h (F3DEX microcode: Gfx, Vtx, Mtx and
 * the gSP/gDP macros) on top of the offroad_draw.h records. The game builds
 * one display list per frame in a gGfxLists buffer and the vertices it
 * needs in gVtxBuffers. */
#include "offroad_draw.h"
#ifndef _LANGUAGE_C
#define _LANGUAGE_C
#endif
#define F3DEX_GBI
#include <PR/mbi.h>

/* The display list being built: GfxBeginList points it at the frame's list
 * buffer, every gSP/gDP macro advances it, GfxEndList closes it. */
extern Gfx *gDisplayListHead;
/* Next free vertex in the frame's gVtxBuffers area (GfxBeginFrame resets it). */
extern Vtx *gVtxHead;

/* Fill one vertex: position, texture coordinates and opaque alpha
 * (GfxDrawSprite, GfxDrawSpriteCI8). */
static __inline__ void SetVtx(Vtx *vtx, s32 x, s32 y, s32 z, s32 s, s32 t)
{
    vtx->v.ob[0] = x;
    vtx->v.ob[1] = y;
    vtx->v.ob[2] = z;
    vtx->v.tc[0] = s;
    vtx->v.tc[1] = t;
    vtx->v.cn[3] = 0xFF;
}

#endif
