/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_model_geometry.h"
#include "offroad_projection.h"

typedef struct OffroadWheelModel {
    float headerValue;
    u32 reserved04[6];
    OffroadModelLodRecord lods[OFFROAD_SUBMESH_LOD_COUNT];
} OffroadWheelModel;

typedef struct OffroadWheelDescriptor {
    float x, y;
    u32 model;
    u32 pending;
    u32 reserved10;
} OffroadWheelDescriptor;

extern s32 D_8007F7F4, D_8007F7C4;
extern OffroadProjectedRecord D_801033F8[];
extern void func_80014820(u8 *, void *, OffroadProjectedRecord *);
extern void func_80013E7C(u8 *, void *, OffroadProjectedRecord *);
extern void func_80013C70(void *);

/* The third argument points to a wheel descriptor on entry. Its home slot is
 * then reused as the projection cursor (passed by address) and finally as the
 * pending-field pointer. `selected` is a u32 word like the model fields: the
 * LOD index, then the selected record address, then the pending list. */
void func_80013908(float height, void *unusedResource, void *cursor, float transform[][4], u8 *owner) {
    OffroadWheelDescriptor *wheel;
    u32 selected;
    u32 *scan;
    float *source;
    float (*product)[4];
    OffroadProjectedRecord *output;
    s32 last;
    u8 *face;

    scan = (u32 *)(unsigned long)((OffroadWheelDescriptor *)cursor)->model;
    selected = D_8007F7F4;
    D_8007F7C4 = ((OffroadWheelModel *)scan)->headerValue;
    scan += OFFROAD_SUBMESH_LOD_OFFSET / 4;
    transform[0][3] = *(float *)cursor;
    selected *= 5;
    selected = (u32)(unsigned long)(scan + selected);
    transform[1][3] = ((float *)cursor)[1];
    transform[2][3] = height;
    product = D_80102070;
    func_8001317C(D_80103BB8, transform, product);
    wheel = cursor;
    scan = (u32 *)(unsigned long)selected;
    output = D_801033F8;
    cursor = output;
    selected -= OFFROAD_SUBMESH_LOD_OFFSET;
    last = *scan++;
    D_80102070[0][3] += D_80103BB8[0][3];
    D_80102070[1][3] += D_80103BB8[1][3];
    D_80102070[2][3] += D_80103BB8[2][3];
    source = (float *)(unsigned long)*scan;
    scan += 2;
    func_80017370(product, &source, last, (OffroadProjectedRecord **)&cursor);
    last = *scan++;
    face = (u8 *)(unsigned long)*scan;
    /* The batch renderer expects the selected record minus the header size. */
    if (((s32 *)(unsigned long)selected)[OFFROAD_SUBMESH_LOD_OFFSET / 4] < 32) {
        func_80014820(owner, (void *)(unsigned long)selected, output);
    } else {
        for (; last >= 0; last--) {
            func_80013E7C(owner, face, D_801033F8);
            face += 24;
        }
    }
    cursor = &wheel->pending;
    selected = *(u32 *)cursor;
    *(u32 *)cursor = 0;
    if (selected) func_80013C70((void *)(unsigned long)selected);
}
