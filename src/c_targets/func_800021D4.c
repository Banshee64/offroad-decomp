/* kmc-flags: -g */
/* Picks a free lane for a racer from the lane-occupancy table. The |d|
   step is written in both arms of the flag test (GCC cross-jumps them, and
   the extra definition keeps retail's copy into d), and the backward search
   is a guarded do-while with d set after the entry test, which places the
   d setup after the index shift as in retail. hit/bestd and cur/lane-index
   share variables as in retail. */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct Racer {
    u32 flags;
    u8 unk4[0x40 - 0x4];
    s32 index;
    u8 unk44[0x54 - 0x44];
    s32 progress;
    float target;
    float lane;
    u8 unk60[0x2F4 - 0x60];
} Racer; /* 0x2F4 bytes */

extern s32 gAiLaneOccupied[];
extern Vec3f *gPathEdgeB;
extern Vec3f *gPathEdgeA;
extern s32 gNumRacers;
extern Racer gRacers[];
extern float FloatRecipSafe(float);

/* Pick a target lane for `r`: split the road width at the racer's path
   point into lanes, mark the lanes of racers within 3200 progress units
   (only those ahead unless either flag allows), then aim for the nearest
   free run of lanes next to the current one. */
void AiPickLane(Racer *r)
{
    Racer *o;
    float dx;
    float dz;
    s32 n;
    s32 m;
    s32 i;
    s32 d;
    s32 hit;
    s32 cur;
    s32 best;
    s32 last;
    s32 k;
    float lane;

    dx = gPathEdgeA[r->index].x - gPathEdgeB[r->index].x;
    dz = gPathEdgeA[r->index].z - gPathEdgeB[r->index].z;
    n = (dx * dx + dz * dz) * 1.695421e-6f;
    if (n >= 15) {
        n = 14;
    } else if (n <= 0) {
        n = 1;
    }
    m = n - 1;
    hit = 0;
    if (m > 0) {
        for (i = 0; i < n; i++) {
            gAiLaneOccupied[i] = 0;
        }
        for (i = 0; i < gNumRacers; i++) {
            o = &gRacers[i];
            if (o == r) {
                continue;
            }
            d = o->progress - r->progress;
            if (!(r->flags & 0x200000)) {
                if (!(o->flags & 0x100000)) {
                    if (d < -256) {
                        continue;
                    }
                }
                d = d < 0 ? -d : d;
            } else {
                d = d < 0 ? -d : d;
            }
            if (d < 3200) {
                hit = 1;
                cur = o->lane * m;
                gAiLaneOccupied[cur] = 1;
            }
        }
    }
    best = -1;
    if (hit) {
        lane = r->lane;
        hit = 15;
        cur = lane * m;
        last = 0;
        for (i = cur; i < n; i++) {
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
            d = cur - i;
            do {
                if (gAiLaneOccupied[i] == 0) {
                    if (d < hit) {
                        hit = d;
                        best = i;
                        last = best;
                    } else if (best < cur) {
                        last = i;
                    } else {
                        break;
                    }
                } else if (hit < d) {
                    break;
                }
                d++;
                i--;
            } while (i >= 0);
        }
        if (best >= 0) {
            last = (last - best) >> 1;
            best += last;
            r->target = best * FloatRecipSafe(m);
        } else {
            r->target = lane;
        }
        return;
    }
    if (r->target >= 0.5f) {
        r->target = 0.75f;
    } else {
        r->target = 0.25f;
    }
}
