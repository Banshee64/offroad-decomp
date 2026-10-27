/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_projection.h"

typedef struct OffroadPendingItem {
    u32 next;
    u32 reserved04[9];
    s32 depth[2];
    float position[3];
    u32 reserved3C[6];
    u32 model;
    u32 reserved58;
    u32 renderState;
} OffroadPendingItem;

typedef struct OffroadPendingModel {
    u32 reserved00[8];
    u32 vertices;
    u32 reserved24[2];
    u32 face;
} OffroadPendingModel;

extern u8 D_800D5500;
extern s32 D_8006D0A0;
extern float *D_80100100;
extern float D_800970F0[3][4];
extern OffroadProjectedRecord D_801033F8[];
extern void func_80013E7C(void *, void *, OffroadProjectedRecord *);

/* The caller supplies a nonempty list. Links are read after face submission. */
void func_80013C70(OffroadPendingItem *item) {
    u8 savedState = D_800D5500;
    float *camera;
    OffroadPendingModel *model;
    OffroadPendingItem *next;
    float *source;
    OffroadProjectedRecord *destination;
loop:
        camera = D_80100100;
        D_80102070[0][3] = camera[3] * item->position[0] + camera[4] * item->position[1] + camera[5] * item->position[2] + camera[6];
        D_80102070[1][3] = camera[7] * item->position[0] + camera[8] * item->position[1] + camera[9] * item->position[2] + camera[10];
        D_80102070[2][3] = camera[11] * item->position[0] + camera[12] * item->position[1] + camera[13] * item->position[2] + camera[14];
        item->depth[D_8006D0A0] = D_80102070[2][3];
        model = (OffroadPendingModel *)item->model;
        D_80102070[0][0] = D_800970F0[0][0];
        D_80102070[0][1] = D_800970F0[0][1];
        D_80102070[0][2] = D_800970F0[0][2];
        D_80102070[1][0] = D_800970F0[1][0];
        D_80102070[1][1] = D_800970F0[1][1];
        D_80102070[1][2] = D_800970F0[1][2];
        D_80102070[2][0] = D_800970F0[2][0];
        D_80102070[2][1] = D_800970F0[2][1];
        D_80102070[2][2] = D_800970F0[2][2];
        source = (float *)model->vertices;
        destination = D_801033F8;
        func_80017370(D_80102070, &source, 3, &destination);
        D_800D5500 = item->renderState;
        func_80013E7C(item, (void *)model->face, D_801033F8);
        next = (OffroadPendingItem *)item->next;
        item->next = 0;
        item = next;
        if (item) goto loop;
    D_800D5500 = savedState;
}
