/* Parked non-matching draft (2026-10-18): kscore 40 lines (58 before).
 * The steer block matches with `a = abs(stick_x)` and the direction block
 * with the x/y reads through a pad pointer (so the branch reads reload).
 * Left: the direction block's layout; retail jumps from the x<y test to a
 * stick_y block placed after the stick_x block and rebuilds p*6 there.
 * 2026-10-22 (pass 29): kscore 27 -> 25 with `if (x >= y) { stick_x
 * block } else { stick_y block }` (retail places the stick_x block first).
 * Left: retail reads x/y with direct lui/addu/lb (no pad pointer) and
 * duplicates the x < y test into both paths of the y negation (bltzl to
 * a second copy); each direction block recomputes p*6 and reloads the
 * stick byte. Direct reads here let CSE reuse them (31).
 * 2026-10-22 (pass 32): 25 -> 6 with the direction test written as
 * `if (x >= (y < 0 ? -y : y))` (x and y read directly, x made positive
 * first). do_jump on the comparison expands the COND_EXPR operand into two
 * copies of the x < |y| test, which is retail's bltzl-to-second-copy
 * layout, and each direction block then re-reads the stick byte as retail
 * does. Left: reorg fills the two `slti -25` branch delay slots from the
 * fall-through (`lui a0, bit`) where retail fills them from the target
 * (`slti v0,v1,26`); same code otherwise.
 * 2026-10-27 (pass 43): exact mechanism. jump2 cross-jumps the four
 * `or/sw` tails, the simple pass fills each arm's `j` with its
 * `lui a0, bit`, and fill_eager_delay_slots on the beqz (EQ: predicted
 * not taken, fallthrough first) walks the arm, stops at the j SEQUENCE
 * and steal_delay_list_from_fallthrough takes the lui because a0 is not
 * in opposite_needed. mark_target_live_regs stops its forward scan at the
 * target's own bnez, so a0 counts as live there only through
 * basic_block_live_at_start of the else-if block (a pseudo in a0 live on
 * entry per flow, use removed later) or find_basic_block() == -1 (target
 * label not a flow block head). The permuter (1 h, legal transforms) found
 * nothing below 6. */
/* kmc-flags: -g */
#include "offroad_types.h"
extern int abs(int);

typedef struct {
    u16 button;
    signed char stick_x;
    signed char stick_y;
    u8 errnum;
    u8 pad5;
} Pad; /* OSContPad-sized */

typedef struct {
    float steer;
    u8 unk4[12];
} Steering; /* 16 bytes */

extern Pad D_80103988[];
extern u8 D_80096134[];
extern s32 D_8006D9B4[];
extern float D_8006D054[];
extern float D_8006D014[];
extern volatile Steering D_80103A68[];
extern s32 D_80322C70;
extern s32 D_8006EC20;
extern u32 D_801021FC[];

/* Steering input for player `p`: while either bound button (two bit
   numbers in binds[p]) is held, map |stick x| (less the player's dead
   zone, capped at 75) through D_8006D014 scaled by the player's
   sensitivity, clamped to 1 and signed like the stick; otherwise 0. In
   modes 5, 8, 10 or when D_8006EC20 is set, also flag the dominant stick
   direction past +-25 in D_801021FC. */
void func_80011748(u32 *buttons, s32 p, u8 (*binds)[10])
{
    s32 x;
    s32 y;
    s32 a;
    Pad *pad;

    if (buttons[p] & ((1 << binds[p][0]) | (1 << binds[p][1]))) {
        a = abs(D_80103988[p].stick_x);
        if (75 - D_80096134[p] < a) {
            a = 75;
        }
        D_80103A68[p].steer = D_8006D054[D_8006D9B4[p]] * D_8006D014[a / 5];
        if (D_80103A68[p].steer > 1.0f) {
            D_80103A68[p].steer = 1.0f;
        }
        if (D_80103988[p].stick_x < 0) {
            D_80103A68[p].steer = -D_80103A68[p].steer;
        }
    } else {
        D_80103A68[p].steer = 0;
    }
    if (D_80322C70 == 10 || D_80322C70 == 8 || D_8006EC20 != 0 || D_80322C70 == 5) {
        x = D_80103988[p].stick_x;
        y = D_80103988[p].stick_y;
        if (x < 0) {
            x = -x;
        }
        if (x >= (y < 0 ? -y : y)) {
            if (D_80103988[p].stick_x < -25) {
                D_801021FC[p] |= 0x800000;
            } else if (D_80103988[p].stick_x >= 26) {
                D_801021FC[p] |= 0x1000000;
            }
        } else {
            if (D_80103988[p].stick_y < -25) {
                D_801021FC[p] |= 0x2000000;
            } else if (D_80103988[p].stick_y >= 26) {
                D_801021FC[p] |= 0x4000000;
            }
        }
    }
}
