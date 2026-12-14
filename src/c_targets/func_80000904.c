/* kmc-flags: -g */
#include "offroad_track.h"

extern s32 gPathBranchCounter; /* branch selection counter */
extern void PathSelectCurrent(Racer *);

/* Step the racer one point along its path (backwards when flag 0x800 is set), choosing
   the branch ten points before the path ends and switching path at its end. */
void PathStepPoint(Racer *racer)
{
    if (racer->flags & 0x800) {
        if (--racer->pathPoint == 10) {
            racer->pathBranch = gPathBranchCounter++ % racer->path->prevCount;
        }
        if (racer->pathPoint <= 0) {
            racer->path = racer->path->prev[racer->pathBranch];
            racer->pathPoint = racer->path->count - 2;
            PathSelectCurrent(racer);
        }
    } else {
        TrackPath *node = racer->path;

        if (++racer->pathPoint == node->count - 10) {
            racer->pathBranch = gPathBranchCounter++ % node->nextCount;
        }
        node = racer->path;
        if (node->count - 2 < racer->pathPoint) {
            TrackPath *next = node->next[racer->pathBranch];

            racer->pathPoint = 1;
            racer->path = next;
            PathSelectCurrent(racer);
        }
    }
    racer->prevPathPoint = racer->pathPoint - 1;
}
