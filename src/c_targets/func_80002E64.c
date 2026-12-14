/* Smoothing of gAiThrottleScale from the flagged racer's place (392 bytes).
 * Matching notes:
 * - The places table is gRacersByPlace, indexed from 0 (gRacersByPlace[i] in the
 *   loop, [0], [1], [n - 1], [n - 2] after it), as in RacerPlaceOnGrid and
 *   AiThrottle. Read with a 1-based view at 0x80105FA4, CSE anchors the
 *   post-loop accesses on its [1]; with gRacersByPlace, `last =
 *   gRacersByPlace[n - 1]` is expanded first and its address
 *   (const (plus gRacersByPlace -4)) becomes the anchor (retail's la 0x80105FA4,
 *   lw 4/8). A CONST anchor is not folded back by cse2, a SYMBOL_REF one is.
 * - The frame's `vars= 16` comes from two phantom pseudos (combine's
 *   `(use reg)` at a CODE_LABEL; see the m2c notes). */
/* kmc-flags: -g */
#include "offroad_types.h"
extern s16 gAiPacing;
extern s32 gGameMode;
extern s32 D_801067D0;
extern s32 gNumRacers;       /* racer count */
extern s32 *gRacersByPlace[];    /* racers by place */
extern float gCatchUpBase;
extern float gCatchUpGain;
extern float gAiThrottleScale;
extern float FloatRecipSafe(float);

/* Smooth gAiThrottleScale toward gCatchUpBase plus a term from where the racer with
   flag bit 0 sits between the leader and the last-placed racer (values at
   word 21); outside mode 3 it is 1.0. */
void AiUpdateCatchUp(void)
{
    if (gAiPacing == 0 && gGameMode == 3 && D_801067D0 == 0) {
        s32 *flagged;
        s32 *front;
        s32 *back;
        s32 *first;
        s32 *last;
        s32 i;
        float fraction;

        for (i = 0; i < gNumRacers; i++) {
            flagged = gRacersByPlace[i];
            if (flagged[0] & 1) {
                break;
            }
        }
        last = gRacersByPlace[gNumRacers - 1];
        first = gRacersByPlace[0];
        front = first;
        back = last;
        if (flagged[25] == 0) {
            front = gRacersByPlace[1];
        } else if (flagged[25] >= gNumRacers - 1) {
            back = gRacersByPlace[gNumRacers - 2];
        }
        fraction = FloatRecipSafe((float)front[21] - (float)back[21] + 6400.0f);
        fraction *= (float)flagged[21] - ((float)back[21] + 3200.0f);
        gAiThrottleScale = gAiThrottleScale * 0.5f + (gCatchUpBase + fraction * gCatchUpGain) * 0.5f;
    } else {
        gAiThrottleScale = 1.0f;
    }
}
