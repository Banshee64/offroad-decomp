/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct PathNode {
    s32 unk0;
    s32 count;              /* points in this node */
    s32 unk8[2];
    s32 prev_count;         /* +0x10 */
    struct PathNode *prev[3]; /* +0x14 */
    s32 next_count;         /* +0x20 */
    struct PathNode *next[3]; /* +0x24 */
} PathNode;

typedef struct {
    u32 flags;
    u8 unk4[0x34];
    PathNode *node;  /* +0x38 */
    s32 last;        /* +0x3C */
    s32 index;       /* +0x40 */
    s32 branch;      /* +0x44 */
} PathFollower;

extern s32 gPathBranchCounter; /* branch selection counter */
extern void PathSelectCurrent(PathFollower *);

/* Appears to step along a node path (backwards when flag 0x800 is set), choosing the
   branch ten points before a node ends and switching node at its end. */
void PathStepPoint(PathFollower *f)
{
    if (f->flags & 0x800) {
        if (--f->index == 10) {
            f->branch = gPathBranchCounter++ % f->node->prev_count;
        }
        if (f->index <= 0) {
            f->node = f->node->prev[f->branch];
            f->index = f->node->count - 2;
            PathSelectCurrent(f);
        }
    } else {
        PathNode *node = f->node;

        if (++f->index == node->count - 10) {
            f->branch = gPathBranchCounter++ % node->next_count;
        }
        node = f->node;
        if (node->count - 2 < f->index) {
            PathNode *next = node->next[f->branch];

            f->index = 1;
            f->node = next;
            PathSelectCurrent(f);
        }
    }
    f->last = f->index - 1;
}
