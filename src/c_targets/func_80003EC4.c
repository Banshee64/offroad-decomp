/* kmc-flags: -g */
/* Pace check for a racer against the leader: pick a target fraction from the
   per-slot table gAiPaceTable (column by the 0x10000000/0x20000000 flags),
   add the course bias (or subtract a fixed margin far back), scale by the
   leader's progress and compare with this racer's progress. Returns 1 when
   behind (or under 136.88889), else 2; clears flag bits 28-29.

   Source shape (matched 2026-10-27, pass 44):
   - Every arm ends with its own `bias = lead->progress; target *= bias;
     bias = r->progress;`. jump2 cross-jumps those tails into the shared
     code before the compare, which puts all seven arms on a label that
     jump2 itself created; GCC 2.7.2 only searches for other jumps to the
     same label when the label existed when the pass started (jump.c
     `INSN_UID (JUMP_LABEL (insn)) < max_uid`), so the four identical
     slot < count / slot < count + 2 table arms stay separate, as in
     retail. With one shared tail they merge.
   - The seven copies also set the integer allocation: r (16 refs) outranks
     the C090 index (a2/a3) and lead (8 refs) outranks the C068 index
     (t0/t1).
   - One float, bias, is reused (course bias, far-arm margin, leader and
     racer progress): a variable that dies more than once goes to
     global-alloc after target, which gives retail's f0/f2.
   - count is the max of the two course counts as a conditional
     expression (retail's copy and load order). */
#include "offroad_types.h"

typedef struct {
    u8 pad0[0x48];
    union {
        u8 slot;
        s32 flags;
    } u48;
    u8 pad4C[0x18];
    s32 place;
    u8 pad68[0x80];
    float forwardSpeed;
    u8 padEC[0x2F4 - 0xEC];
} Racer; /* 0x2F4 bytes */

typedef struct {
    s32 count;
    float bias;
} CourseTune;

extern s16 gAiDifficulty;
extern float gAiPaceTable[][4];
extern CourseTune gAiDifficultyPace[];
extern CourseTune gAiTrackPace[];
extern CourseTune gAiStagePace[];
extern s32 gPlayerRacers;
extern s32 D_801001C4;
extern s32 gQualifyStage;
extern Racer gRacers[];
extern s32 gTrack;

s32 AiPaceMode(Racer *r)
{
    float bias;
    s32 slot;
    Racer *lead;
    s32 count;
    float target;
    s32 result;
    s32 i;

    slot = r->u48.slot & 0xF;
    bias = gAiDifficultyPace[gAiDifficulty].bias;
    lead = &gRacers[gPlayerRacers];
    if (D_801001C4 != 0) {
        count = gAiStagePace[gQualifyStage].count;
        bias += gAiStagePace[gQualifyStage].bias;
        if (gAiTrackPace[gTrack].bias < 0.015f) {
            bias -= 0.015f - gAiTrackPace[gTrack].bias;
        }
    } else {
        count = (i = gAiTrackPace[gTrack].count) < gAiDifficultyPace[gAiDifficulty].count ? gAiDifficultyPace[gAiDifficulty].count : i;
        bias += gAiTrackPace[gTrack].bias;
    }
    if (slot < count) {
        if (r->u48.flags & 0x10000000) {
            target = gAiPaceTable[slot][0] + bias;
            bias = lead->forwardSpeed; target *= bias; bias = r->forwardSpeed;
        } else {
            target = gAiPaceTable[slot][1] + bias;
            bias = lead->forwardSpeed; target *= bias; bias = r->forwardSpeed;
        }
    } else if (slot < count + 2) {
        if (r->u48.flags & 0x10000000) {
            target = gAiPaceTable[slot][0] + bias;
            bias = lead->forwardSpeed; target *= bias; bias = r->forwardSpeed;
        } else {
            target = gAiPaceTable[slot][1] + bias;
            bias = lead->forwardSpeed; target *= bias; bias = r->forwardSpeed;
        }
    } else {
        if (r->u48.flags & 0x20000000) {
            target = gAiPaceTable[slot][1];
            bias = 0.02f;
            target -= bias;
            bias = lead->forwardSpeed; target *= bias; bias = r->forwardSpeed;
        } else if (slot + 1 < r->place) {
            target = gAiPaceTable[slot][0];
            bias = 0.02f;
            target -= bias;
            bias = lead->forwardSpeed; target *= bias; bias = r->forwardSpeed;
        } else {
            target = gAiPaceTable[slot][0] + bias;
            bias = 0.04f;
            target -= bias;
            bias = lead->forwardSpeed; target *= bias; bias = r->forwardSpeed;
        }
    }
    result = 2;
    if (bias < target) {
        result = 1;
    }
    r->u48.flags &= 0xCFFFFFFF;
    if (result == 2 && r->forwardSpeed < 136.88889f) {
        result = 1;
    }
    return result;
}
