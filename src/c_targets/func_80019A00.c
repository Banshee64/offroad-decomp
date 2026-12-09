/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float a;
    float b;
    float c;
    s32 limit;
} Params19A00;

typedef struct {
    u8 unk0[0xC];
    u32 flags;
    Params19A00 params;
    u32 mask;
} Entry8008277C; /* 36 bytes */

typedef struct {
    u32 flags;
    u8 unk4[0xC - 0x4];
    s32 index;
    u8 unk10[0x20 - 0x10];
    Params19A00 params;
    u8 unk30[0xE0 - 0x30];
    float unkE0;
} Record19A00;

extern Entry8008277C *gLinkPackets;
extern u32 D_80092954;
extern float gLinkSteerBase;

/* Load the record's parameters from its gLinkPackets entry (setting field
   0xE0 to -0.363 first when its old limit is below the entry's), merge
   the entry's flags (0x10002400 bits) and mask, clamp a to [-1, 1] and
   b, c to [0, 1], then scale a by gLinkSteerBase +/- (1 - gLinkSteerBase) * a. */
void RacerControlFromLink(Record19A00 *r)
{
    float k;

    if (!(r->flags & 0x20000000) && r->params.limit != 0) {
        if (gLinkPackets[r->index].params.limit != 0 && r->params.limit < gLinkPackets[r->index].params.limit) {
            r->unkE0 = -0.36300004f;
        }
    }
    r->params = gLinkPackets[r->index].params;
    r->flags |= gLinkPackets[r->index].flags & 0x10002400;
    D_80092954 |= gLinkPackets[r->index].mask;
    if (r->params.a < -1.0f) {
        r->params.a = -1.0f;
    }
    if (r->params.b < 0.0f) {
        r->params.b = 0.0f;
    }
    if (r->params.c < 0.0f) {
        r->params.c = 0.0f;
    }
    if (r->params.a > 1.0f) {
        r->params.a = 1.0f;
    }
    if (r->params.b > 1.0f) {
        r->params.b = 1.0f;
    }
    if (r->params.c > 1.0f) {
        r->params.c = 1.0f;
    }
    if (r->params.a < 0.0f) {
        k = gLinkSteerBase - (1.0f - gLinkSteerBase) * r->params.a;
    } else {
        k = gLinkSteerBase + (1.0f - gLinkSteerBase) * r->params.a;
    }
    r->params.a *= k;
}
