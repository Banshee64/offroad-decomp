/* kmc-flags: -g */
#include "offroad_types.h"

/* 800176DC is the continuation of this eight-record loop, not another entry. */
extern u32 D_8006D13C[];
extern u32 D_8006D0E0[];
typedef struct PreloadTriplet {
    u8 first, second, third;
} PreloadTriplet;
extern PreloadTriplet D_8006D114[];
extern u32 D_80096348;
extern u32 D_80103B74;
/* Observed 0x3c-byte stride; untouched fields retain their existing contents. */
typedef struct PreloadRecord {
    u32 flags, palette;
    u32 untouched08[8];
    u32 word28, word2C, word30, word34, word38;
} PreloadRecord;
extern PreloadRecord D_80101B30[];
extern u8 D_8012C170;
extern u8 D_800971CC;
extern u8 D_80102328;
extern u32 D_80087258[];
extern float D_80094B60;
extern void func_8004DFE8(int index, int dramOverride);
extern u32 func_80040DE8(const void *descriptor, u32 *secondary);

void func_800175C0(int index) {
    u32 selector = D_8006D13C[index];
    u32 primary;
    float scale;
    int recordIndex;
    u32 recordFlags;
    u32 oddColor;

    if (selector != 0xFFFFFFFFu)
        func_8004DFE8((int)selector, 0);
    primary = func_80040DE8((const void *)(unsigned long)D_8006D0E0[index],
                            &D_80096348);
    recordIndex = 0;
    recordFlags = 0x100;
    oddColor = 0xAEFF;
    D_80103B74 = primary;
    D_8012C170 = D_8006D114[index].first;
    D_800971CC = D_8006D114[index].second;
    D_80102328 = D_8006D114[index].third;
    for (; recordIndex < 8; recordIndex++) {
        D_80101B30[recordIndex].flags = recordFlags;
        if (recordIndex & 1) {
            D_80101B30[recordIndex].palette = primary + 0x20;
            D_80101B30[recordIndex].word28 = 0;
            D_80101B30[recordIndex].word2C = 0xFF;
            D_80101B30[recordIndex].word30 = oddColor;
            D_80101B30[recordIndex].word34 = 0xAE00;
        } else {
            D_80101B30[recordIndex].palette = primary;
            D_80101B30[recordIndex].word28 = 0;
            D_80101B30[recordIndex].word2C = 0xFF;
            D_80101B30[recordIndex].word30 = 0xFFFF;
            D_80101B30[recordIndex].word34 = 0xFF00;
        }
    }
    D_80101B30[8].flags = D_80087258[index] | 0x1000;
    D_80101B30[8].palette = D_80103B74;
    scale = 0.007914570160210132598876953125f;
    D_80094B60 = scale;
}
