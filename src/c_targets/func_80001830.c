/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct Racer Racer;
struct Racer {
    u8 pad0[0x18];
    void *next;
    void *update;
    s32 drive;
    float throttle;
    s32 unk28;
    u8 pad2C[0x4];
    s32 timer;
    u8 pad34[0x14];
    u8 slot;
    u8 pad49[0x1B];
    s32 unk64;
    u8 pad68[0x80];
    float progress;
    u8 padEC[0x1EC];
    float unk2D8;
    u8 pad2DC[0x8];
    float unk2E4;
    u8 pad2E8[0xC];
}; /* 0x2F4 bytes */

typedef struct {
    s32 count;
    float bias;
} CourseTune;

extern s16 D_8006BFC4;
extern s16 D_8006BFC6;
extern float D_8006BFF4[][4];
extern CourseTune D_8006C068[];
extern s32 D_80103BF0;
extern float D_80103EC8;
extern float D_80103ED4;
extern Racer *D_80105FA0[];
extern void D_80002DA4(void);
extern void func_80001CB0(Racer *, s32 *);
extern void func_80001DCC(Racer *);

/* Per-frame callback for racer records (installed by func_80001B10).
   At timer 0 it seeds unk2D8/unk2E4 from the course tables and hands over
   to D_80002DA4; after 60 frames it nudges throttle (0..1.5) by 0.05 to
   keep progress within 2% of the record in D_80105FA0[slot]. */
void func_80001830(Racer *r)
{
    s32 slot;
    s32 go;

    r->unk28 = 0;
    r->throttle = 1.5f;
    func_80001CB0(r, &r->drive);
    func_80001DCC(r);
    slot = r->slot & 0xF;
    if (r->timer == 0) {
        if (D_8006BFC6 != 0) {
            r->unk2D8 = D_8006BFF4[slot][0] + D_8006C068[D_8006BFC4].bias;
            if (D_8006C068[D_8006BFC4].count >= slot) {
                if (r->unk2D8 < D_80103EC8) {
                    r->unk2D8 = D_80103EC8 * 0.85f;
                }
                if (r->unk2E4 < D_80103ED4) {
                    r->unk2E4 = D_80103ED4 * 0.85f;
                }
                if (D_8006BFC4 >= 3 && r->unk64 == 0) {
                    r->unk2E4 += -0.02f;
                    r->unk2D8 += -0.02f;
                }
            }
        }
        r->next = r->update = D_80002DA4;
        return;
    }
    if ((D_80103BF0 & 0x400001) == 0x400001 && D_8006BFC6 != 0) {
        r->unk2D8 = 2.0f * D_8006BFF4[slot][0] + D_8006C068[D_8006BFC4].bias;
    }
    if (r->timer >= 61) {
        if (D_8006BFC6 != 0) {
            go = D_8006C068[D_8006BFC4].count < slot;
        } else {
            go = slot >= 2;
        }
        if (go) {
            Racer *ref = D_80105FA0[slot];

            if (r->progress < ref->progress * 0.98f) {
                r->throttle += 0.05f;
                if (r->throttle > 1.5f) {
                    r->throttle = 1.5f;
                }
            } else if (ref->progress * 1.02f < r->progress) {
                r->throttle -= 0.05f;
                if (r->throttle < 0.0f) {
                    r->throttle = 0.0f;
                }
            }
        }
    }
}
