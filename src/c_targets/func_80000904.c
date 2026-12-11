/* kmc-flags: -g */
#include "offroad_track.h"

extern s32 gPathBranchCounter; /* branch selection counter */
extern void PathSelectCurrent(Racer *);

/* Step the racer one point along its path (backwards when flag 0x800 is set), choosing
   the branch ten points before the path ends and switching path at its end. */
void PathStepPoint(Racer *f)
{
    if (f->flags & 0x800) {
        if (--f->pathPoint == 10) {
            f->pathBranch = gPathBranchCounter++ % f->path->prevCount;
        }
        if (f->pathPoint <= 0) {
            f->path = f->path->prev[f->pathBranch];
            f->pathPoint = f->path->count - 2;
            PathSelectCurrent(f);
        }
    } else {
        TrackPath *node = f->path;

        if (++f->pathPoint == node->count - 10) {
            f->pathBranch = gPathBranchCounter++ % node->nextCount;
        }
        node = f->path;
        if (node->count - 2 < f->pathPoint) {
            TrackPath *next = node->next[f->pathBranch];

            f->pathPoint = 1;
            f->path = next;
            PathSelectCurrent(f);
        }
    }
    f->prevPathPoint = f->pathPoint - 1;
}
