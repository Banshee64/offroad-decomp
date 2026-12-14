/* kmc-flags: -g */
/* Picks a free lane for a racer from the lane-occupancy table. The |gap|
   step is written in both arms of the flag test (GCC cross-jumps them, and
   the extra definition keeps retail's copy into gap), and the backward search
   is a guarded do-while with gap set after the entry test, which places the
   gap setup after the index shift as in retail. hit/bestd and cur/lane-index
   share variables as in retail. */
#include "offroad_racer.h"

extern s32 gAiLaneOccupied[];
extern RacerVec3 *gPathEdgeB;
extern RacerVec3 *gPathEdgeA;
extern s32 gNumRacers;
extern Racer gRacers[];
extern float FloatRecipSafe(float);

/* Pick a target lane for `racer`: split the road width at the racer's path
   point into lanes, mark the lanes of racers within 3200 progress units
   (only those ahead unless either flag allows), then aim for the nearest
   free run of lanes next to the current one. */
void AiPickLane(Racer *racer)
{
    Racer *other;
    float dx;
    float dz;
    s32 laneCount;
    s32 lastLane;
    s32 i;
    s32 gap;
    s32 hit;
    s32 cur;
    s32 best;
    s32 last;
    s32 k;
    float lane;

    dx = gPathEdgeA[racer->pathPoint].x - gPathEdgeB[racer->pathPoint].x;
    dz = gPathEdgeA[racer->pathPoint].z - gPathEdgeB[racer->pathPoint].z;
    laneCount = (dx * dx + dz * dz) * 1.695421e-6f;
    if (laneCount >= 15) {
        laneCount = 14;
    } else if (laneCount <= 0) {
        laneCount = 1;
    }
    lastLane = laneCount - 1;
    hit = 0;
    if (lastLane > 0) {
        for (i = 0; i < laneCount; i++) {
            gAiLaneOccupied[i] = 0;
        }
        for (i = 0; i < gNumRacers; i++) {
            other = &gRacers[i];
            if (other == racer) {
                continue;
            }
            gap = other->progress - racer->progress;
            if (!(racer->flags & 0x200000)) {
                if (!(other->flags & 0x100000)) {
                    if (gap < -256) {
                        continue;
                    }
                }
                gap = gap < 0 ? -gap : gap;
            } else {
                gap = gap < 0 ? -gap : gap;
            }
            if (gap < 3200) {
                hit = 1;
                cur = other->roadPos * lastLane;
                gAiLaneOccupied[cur] = 1;
            }
        }
    }
    best = -1;
    if (hit) {
        lane = racer->roadPos;
        hit = 15;
        cur = lane * lastLane;
        last = 0;
        for (i = cur; i < laneCount; i++) {
            k = i - cur;
            if (gAiLaneOccupied[i] == 0) {
                if (k < hit) {
                    hit = k;
                    best = i;
                    last = best;
                } else {
                    last = i;
                }
            } else if (best >= 0) {
                break;
            }
        }
        i = cur - 1;
        if (i >= 0) {
            gap = cur - i;
            do {
                if (gAiLaneOccupied[i] == 0) {
                    if (gap < hit) {
                        hit = gap;
                        best = i;
                        last = best;
                    } else if (best < cur) {
                        last = i;
                    } else {
                        break;
                    }
                } else if (hit < gap) {
                    break;
                }
                gap++;
                i--;
            } while (i >= 0);
        }
        if (best >= 0) {
            last = (last - best) >> 1;
            best += last;
            racer->laneTarget = best * FloatRecipSafe(lastLane);
        } else {
            racer->laneTarget = lane;
        }
        return;
    }
    if (racer->laneTarget >= 0.5f) {
        racer->laneTarget = 0.75f;
    } else {
        racer->laneTarget = 0.25f;
    }
}
