/* Parked non-matching draft (2026-10-12): asm_diff penalty 1693.
 * Body matches structurally; retail schedules the 0.1 multiply before the
 * prologue stores and loads the 10.0 constant late.
 * 2026-10-22 (pass 29): kscore 33 -> 28 with scaled = value * 0.1f;
 * saved = D_80100130; scaled += 0.01f; as separate statements. Left: retail
 * loads each float constant just before its use (all in f0); it copies x
 * into a0 in the first block (the else path computes x - 1 from a0, the
 * then path reaches the shared final call with it); and the digit for the
 * final call goes through v1 in both paths.
 * 2026-10-22 (pass 32): 28 -> 21. The else path matches with the tens
 * truncation going through `ones` (`ones = scaled; tens = ones; n = value;
 * ones = n - tens * 10;`, giving retail's s0 then a2 copy), `n = ones`
 * after the call (retail's v1 copy) and a column variable `px` set at the
 * top, decremented for the tens digit and reset after the call. Left: only
 * the first block's schedule (retail computes scaled and loads saved before
 * the compare; here sched1 moves the compare up and the add into the
 * branch delay slot).
 * 2026-10-27 (pass 44): 21 -> 20 with the three constants in one float
 * `k` (retail loads each into f0 right before its use; accepted as an
 * evidence-backed constant variable). 3,000-seed semtest identical (the
 * harness rejects 0.01 -> 0.02). Left: sched2's first-block order. The
 * DAG and every register now equal retail's, and turning sched1 off
 * (-fno-schedule-insns) gives the same first block, so the difference is
 * sched2's tie-breaking: retail fills the li.s 10.0 -> c.lt.s latency
 * with the x/y parameter copies and their saves and keeps lw s3 (saved)
 * right after its save; here lw s3 fills it. All 120 dependency-valid
 * orders of the first block's statements, px variants and a 30-minute
 * permuter run give no gain. */
/* kmc-flags: -g */
#include "offroad_types.h"

extern u32 D_80100130; /* text flags */
extern void func_80030544(s32, s32, s32);

/* Draw `value` as a number at (x, y): below 10 as one digit with text
   flags 5, otherwise the tens (flags 3, one unit left) and then the ones
   (flags 1). Restores the text flags. */
void func_8004D200(float value, s32 x, s32 y)
{
    float scaled;
    float k;
    u32 saved;
    s32 tens;
    s32 ones;
    s32 n;
    s32 px;

    px = x;
    k = 0.1f; scaled = value * k; saved = D_80100130; k = 0.01f; scaled += k; k = 10.0f;
    if (value < k) {
        D_80100130 = 5;
        n = value;
    } else {
        ones = scaled;
        tens = ones;
        n = value;
        ones = n - tens * 10;
        D_80100130 = 3;
        px--;
        func_80030544(px, y, tens);
        px = x;
        D_80100130 = 1;
        n = ones;
    }
    func_80030544(px, y, n);
    D_80100130 = saved;
}
