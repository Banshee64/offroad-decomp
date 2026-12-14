/* kmc-flags: -g */
/* Matched as plain C in pass 57 (2026-12-08); replaces the register-pinned
 * version. Forms with retail evidence:
 * - The fourth parameter doubles as the working variable `flags` (retail a3:
 *   lh a3,24(a3), the time delta, item->flags, node->listNext, ->flags); `id` becomes
 *   the tag (a1).
 * - The search loop has its advance step above the label and again at the
 *   bottom (goto-loop habit of 8003DA6C/8003D0A0). jump2 merges the copies,
 *   so retail shows one. The label between the copy and node->tag makes the
 *   compare read node (t4), and the bottom copy makes flags' last use no
 *   earlier than node's, so CSE keeps the entry `node = flags` copy
 *   (retail move t4,a3) and reads flags for the first test and load.
 * - Separate first/second tests (retail does not merge 0x100/0x200).
 * - Every exit goes through `done` (direct returns change 24 words). */
#include "offroad_track.h"
extern s32 gNumPlayers;
extern u32 gTrackSectionCount, gWindowBackEndId[], gWindowBackCount[], gWindowAheadCount[];
extern u32 gObjList100Ptr, gObjList200Ptr, gObjLinkedListPtr;

/* Returns the input ID when unresolved, otherwise a cached or linked address. */
u32 ObjFindTaggedInList(TrackItem *item, s32 id, u32 position, u32 flags)
{
    u32 node = flags;
    u32 result = (u32)id;
    s32 i;
    u32 first;
    u32 second;

    if ((s32)flags < 0) {
        flags = (s16)OBJ_TAG_HI((SceneObject *)(unsigned long)flags);
        if (flags == result) {
            result = node;
            goto done;
        }
    }
    for (i = 0; i < gNumPlayers; i++) {
        flags = position - gWindowBackEndId[i];
        if ((s32)flags < 0) flags += gTrackSectionCount;
        flags -= gWindowBackCount[i];
        if ((s32)gWindowAheadCount[i] >= (s32)flags) break;
    }
    if (i == gNumPlayers) goto done;
    second = (u32)id << 16;
    flags = item->flags;
    first = flags & 0x100;
    id = second | 0x8000;
    if (first) node = gObjList100Ptr;
    second = flags & 0x200;
    if (second) node = gObjList200Ptr;
    if (first) goto search;
    if (second) goto search;
    node = gObjLinkedListPtr;
search:
    flags = (u32)(unsigned long)((SceneObject *)(unsigned long)node)->listNext;
    if (!flags) goto done;
    node = flags;
loop:
    if (((SceneObject *)(unsigned long)node)->tag == (u32)id) {
        flags = ((SceneObject *)(unsigned long)node)->flags;
        second = flags & 0x800;
        if (!second) {
            result = node;
            goto done;
        }
        result = ((SceneObject *)(unsigned long)node)->slot;
        if ((s32)result < 0) goto done;
        result = node;
        goto done;
    }
    flags = (u32)(unsigned long)((SceneObject *)(unsigned long)node)->listNext;
    if (!flags) goto done;
    node = flags;
    goto loop;
done:
    return result;
}
