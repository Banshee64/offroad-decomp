/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    s32 unk0;
    s32 count;
    Vec3f *left;
    Vec3f *right;
    s32 unk10;
    u8 unk14[0x20 - 0x14];
    s32 unk20;
} Path;

typedef struct {
    u8 unk0[0x38];
    Path *path;
    s32 prev;
    s32 index;
    s32 unk44;
    u8 unk48[0x50 - 0x48];
    s32 unk50;
    u8 unk54[0x70 - 0x54];
    float x;
    float unk74;
    float z;
    u8 unk7C[0x98 - 0x7C];
    float heading;
} Racer;

typedef struct {
    u8 unk0[0x3C];
    s32 *table;
    s32 base;
} Course;

extern s32 D_8006BFC0;
extern s32 D_800D52D4;
extern Course *D_801038B0;
extern Path **D_80103BB0;
extern s32 D_801067A4;
extern void func_80000470(Racer *);
extern void func_80000A94(Racer *);
extern s32 func_80042868(float, float);

/* Find the path point nearest the racer (midpoint of the left/right edge
   points), set the neighbour index for the travel direction, step the racer
   along the path until the index settles, then set its heading from the
   path. The heading's second term pairs left[prev] with right[index], as in
   retail. */
void func_80000F1C(Racer *r)
{
    float best;
    float dx;
    float dz;
    float d;
    s32 i;
    s32 j;
    s32 n;
    Path *path;
    s32 unused[2]; /* retail frame is 8 bytes larger */

    best = 1e11f;
    n = D_800D52D4;
    i = 0;
    r->path = 0;
    if (n > 0) {
        do {
            path = D_80103BB0[i];
            for (j = 1; j < path->count - 2; j++) {
                dx = r->x - (path->left[j].x + path->right[j].x) * 0.5f;
                dz = r->z - (path->left[j].z + path->right[j].z) * 0.5f;
                d = dx * dx + dz * dz;
                if (d < best) {
                    best = d;
                    r->index = j;
                    r->path = path;
                }
            }
            i++;
        } while (i < n);
    }
    if (D_801067A4 == 1) {
        Path *p = r->path;

        r->prev = r->index - 1;
        if (r->index >= p->count - 10) {
            r->unk44 = D_8006BFC0++ % p->unk20;
        }
    } else {
        r->prev = r->index + 1;
        if (r->index < 11) {
            r->unk44 = D_8006BFC0++ % r->path->unk10;
        }
    }
    i = -1;
    while (i != r->index) {
        i = r->index;
        func_80000470(r);
        r->unk50 = D_801038B0->table[r->prev] + D_801038B0->base;
        func_80000A94(r);
    }
    dx = ((r->path->left[r->index].x + r->path->right[r->index].x) - (r->path->left[r->prev].x + r->path->right[r->index].x)) * 0.5f;
    dz = ((r->path->left[r->index].z + r->path->right[r->index].z) - (r->path->left[r->prev].z + r->path->right[r->index].z)) * 0.5f;
    r->heading = func_80042868(dx, dz);
}
