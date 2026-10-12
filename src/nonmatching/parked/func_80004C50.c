/* Parked non-matching draft (2026-10-12): asm_diff penalty 100.
 * Register choice only: retail moves `track` to a1 and keeps the
 * D_80096170 entry pointer in a3. */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s32 value;
    s32 unk4;
    s32 unk8;
    float unkC;
    float unk10;
    float unk14[6];
} Record80102288; /* 44 bytes */

typedef struct {
    s32 count;
    Record80102288 **keys;
    s32 *times;
    s32 *durations;
} KeyTrack;

extern s32 D_801001F4;
extern s32 D_800969AC;
extern s32 D_80096170[];
extern s32 D_80097174[];
extern Record80102288 D_80094A08[];
extern float func_80042A30(float);

/* Advance the current player's keyframe track: step to the next key when
   the clock passes its time (wrapping at `count`), then interpolate the
   D_80094A08 record between the current and next keys and advance the
   clock by D_800969AC. */
void func_80004C50(KeyTrack *track)
{
    s32 *times = track->times;
    s32 *durations = track->durations;
    s32 k;
    Record80102288 *from;
    Record80102288 *to;
    s32 elapsed;
    float f;
    s32 d;

    k = D_80096170[D_801001F4];
    if (!(D_80097174[D_801001F4] < times[k])) {
        D_80096170[D_801001F4] = k + 1;
    }
    if (D_80096170[D_801001F4] == track->count) {
        D_80097174[D_801001F4] -= times[D_80096170[D_801001F4] - 1];
        D_80096170[D_801001F4] = 0;
    }
    k = D_80096170[D_801001F4];
    from = track->keys[k];
    to = track->keys[k + 1];
    if (k > 0) {
        elapsed = D_80097174[D_801001F4] - times[k - 1];
    } else {
        elapsed = D_80097174[D_801001F4];
    }
    f = (float)elapsed * func_80042A30((float)durations[D_80096170[D_801001F4]]);
    D_80094A08[D_801001F4].value = from->value + (d = (s32)((float)(to->value - from->value) * f));
    D_80094A08[D_801001F4].unk4 = from->unk4 + (d = (s32)((float)(to->unk4 - from->unk4) * f));
    D_80094A08[D_801001F4].unk8 = from->unk8 + (d = (s32)((float)(to->unk8 - from->unk8) * f));
    D_80094A08[D_801001F4].unkC = from->unkC + (d = (s32)((to->unkC - from->unkC) * f));
    D_80094A08[D_801001F4].unk10 = from->unk10 + (d = (s32)((to->unk10 - from->unk10) * f));
    D_80097174[D_801001F4] += D_800969AC;
}
