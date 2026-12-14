/* 2026-10-22 (pass 29): exact (1,008 bytes, no padding marker). Keys:
 * - aiState is not volatile (retail puts the stores in branch delay slots);
 *   the gAiPacing case stores in both arms, so the mode test reloads it.
 * - ref and the later racer pointers are one variable (other, retail t0).
 * - The progress-gap limit reuses `place` (dead there), so it shares a3.
 * - The 0x3F place resets compute `(x << 24) | 0x3F` into placeBits first (fold
 *   would otherwise reassociate the constant onto the masked bits).
 * - Separate locals for the pre-store place read, the |0x80000000 value
 *   and its counter-cleared copy; `++place << 24` for the last-place write.
 * - The ahead-range test is a nested if on other = gRacersByPlace[racer->place + 1]. */
/* kmc-flags: -g */
#include "offroad_racer.h"

extern Racer gRacers[];
extern s32 gPlayerRacers;
extern s32 D_800D5314;
extern s16 gAiPacing;
extern s32 gNumPlayers;
extern s32 gGameMode;
extern s32 gLinkSession;
extern s32 gNumRacers;
extern s32 gTrackFinishSection;
extern Racer *gRacersByPlace[];

/* Update the AI racer's position flags in `aiState`: bit 31 when it gained a
   place, bits 30/29/28 for near-leader, near-ahead and near-behind tests,
   bits 24-27 its last place, bits 8-15 and 0-7 hold-off counters. */
void AiUpdatePlaceBits(Racer *racer)
{
    Racer *other;
    u32 state;
    u32 old;
    u32 stateBits;
    s32 place;
    s32 n;
    s32 cur;
    u32 gained;
    s32 cleared;
    s32 placeBits;
    s32 gap;
    s32 counter;

    other = &gRacers[gPlayerRacers];
    old = racer->aiState;
    place = (old >> 24) & 0xF;
    if (gAiPacing != 0) {
        if (place >= racer->place) {
            racer->aiState = old | 0x20000000;
        } else {
            racer->aiState = old | 0x10000000;
        }
        if (gGameMode == 1) {
            racer->aiState |= 0x10000000;
        }
        return;
    }
    if (gNumPlayers == 2 && gRacers[D_800D5314].place > other->place) {
        other = &gRacers[D_800D5314];
    }
    if (gGameMode == 3 && gLinkSession == 0) {
        n = other->place;
        if (n >= gNumRacers - 1 && (n - 1 == racer->place || n - 2 == racer->place)) {
            state = racer->aiState & ~0x40000000;
            racer->aiState = state;
            place = 0x2580;
            if (n - 1 == racer->place) {
                place = 0x12C0;
            }
            gap = racer->progress - other->progress;
            if ((place < gap) & (gap > 0)) {
                racer->aiState = state | 0x40000000;
                return;
            }
        }
    }
    place = (racer->aiState >> 24) & 0xF;
    cur = racer->place;
    state = racer->aiState & 0x7FFFFFFF;
    racer->aiState = state;
    if (cur != place) {
        if (place >= racer->place) {
            stateBits = state & 0xFF0000;
            placeBits = (racer->place << 24) | 0x3F;
            racer->aiState = placeBits | stateBits;
        } else {
            gained = state | 0x80000000;
            counter = (s32)(gained & 0xFF00) >> 8;
            cleared = gained & 0xFFFF00FF;
            racer->aiState = cleared;
            if (counter != 0) {
                counter--;
                if (counter == 0) {
                    other = gRacersByPlace[racer->place - 1];
                    if (!(other->flags & 1)) {
                        racer->aiState = (cleared & 0xF0FFFFFF) | (++place << 24);
                    }
                }
                racer->aiState = racer->aiState | (counter << 8);
            } else {
                racer->aiState = cleared | 0xFF00;
            }
        }
        return;
    }
    if (place > 0) {
        other = gRacersByPlace[place - 1];
        gap = other->progress - racer->progress;
        if ((gap <= 0x4E1FF || (other->flags & 1)) && (gap >= 0x3201 || racer->section >= gTrackFinishSection - 2)) {
            racer->aiState = state | 0x10000000;
        } else {
            racer->aiState &= ~0x10000000;
        }
    } else {
        other = gRacersByPlace[place + 1];
        gap = racer->progress - other->progress;
        if ((racer->section >= gTrackFinishSection - 2) & (gap < 0xC80)) {
            racer->aiState = state | 0x10000000;
        } else {
            racer->aiState = state & ~0x10000000;
        }
    }
    if (racer->place < gNumRacers - 1) {
        other = gRacersByPlace[racer->place + 1];
        gap = racer->progress - other->progress;
        if (gap >= 0x3201 && gap <= 0x4E1FF && racer->section < gTrackFinishSection - 2) {
            racer->aiState |= 0x20000000;
        } else {
            racer->aiState &= ~0x20000000;
        }
    } else {
        racer->aiState &= ~0x20000000;
    }
    stateBits = racer->aiState;
    if (!(stateBits & 0x30000000)) {
        counter = stateBits & 0xFF;
        if (counter != 0) {
            counter--;
            racer->aiState = (stateBits & ~0xFF) | counter;
        } else if (racer->place != 0) {
            stateBits = stateBits & 0xFF0000;
            placeBits = ((racer->place - 1) << 24) | 0x3F;
            racer->aiState = placeBits | stateBits;
        }
    }
}
