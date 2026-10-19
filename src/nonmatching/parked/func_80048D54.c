/* Parked non-matching draft (2026-10-18): kscore 21 lines (32 before).
 * D_80105F18 is read as a one-pointer struct array (`.p`), which keeps the
 * symbol in the load address (retail's i*4 offset and lui/addu at the use).
 * Left: global allocation order; retail gives the D_80096A48 walker s0,
 * `changed` s1 and the i*72 offset s3 (here changed s0, i*72 s1, walker s3),
 * plus the object pointer in v0 and x in f0.
 * 2026-10-19: global priorities (floor_log2(refs)*refs/len): changed 16/40
 * = 1.6, i*72 offset 14/32 = 1.31, walker 14/33 = 1.27. Retail needs walker
 * > changed > i*72, which these counts cannot give; retail also has two
 * changed++ sites, so the difference is in the walker/offset givs. */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u8 unk0[0x3C];
    float x;
    float unk40;
    float z;
} Record80094A70; /* 72 bytes */

extern s32 D_8006DA10;
extern u32 D_80103AAC[];
extern u32 D_80105978[];
extern u32 D_80096A48[];
typedef struct { float *p; } PtrSlot;
extern PtrSlot D_80105F18[];
extern Record80094A70 D_80094A70[];
extern u32 D_8015E5CC;
extern s32 func_8004904C(u32, s32, s32);
extern void func_80048A50(u32, s32, u32);
extern void func_80048B88(void);
extern void func_80043FBC(s32, s32);
extern void func_80048C14(void);

/* Task loop: each frame, for every player whose D_80105978 entry is
   unchanged, check its D_80096A48 entry against the player's x/z
   (D_80105F18 object, else the D_80094A70 record) with func_8004904C and
   reset it to D_8015E5CC when that reports a change. When anything changed
   (including D_80105978 entries), refresh all players through
   func_80048A50, then func_80048B88, wait a frame and func_80048C14. */
void func_80048D54(void)
{
    s32 changed;
    s32 i;
    float x;
    float z;

    while (1) {
        changed = 0;
        for (i = 0; i < D_8006DA10; i++) {
            if (D_80103AAC[i] != D_80105978[i]) {
                changed++;
            } else {
                if (D_80105F18[i].p != 0) {
                    x = D_80105F18[i].p[12];
                    z = D_80105F18[i].p[14];
                } else {
                    x = D_80094A70[i].x;
                    z = D_80094A70[i].z;
                }
                if (func_8004904C(D_80096A48[i], (s32)x, (s32)z)) {
                    changed++;
                    D_80096A48[i] = D_8015E5CC;
                }
            }
            D_80103AAC[i] = D_80105978[i];
        }
        if (changed > 0) {
            for (i = 0; i < D_8006DA10; i++) {
                func_80048A50(D_80096A48[i], i, D_80105978[i]);
            }
            func_80048B88();
            func_80043FBC(0, 1);
            func_80048C14();
        }
        func_80043FBC(0, 1);
    }
}
