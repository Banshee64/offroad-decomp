#include "offroad_scheduler_matching.h"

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
    u32 recordOffset;
#ifdef OFFROAD_HOST_TEST
    u32 recordFlags;
    u32 oddColor;
#else
    /* Keep the invariant flags load outside the loop in the retail register. */
    register u32 recordFlags __asm__("$24");
    /* Retail keeps the odd-record color in s0 across the initialization loop. */
    register u32 oddColor __asm__("$16");
#endif

    if (selector != 0xFFFFFFFFu)
        func_8004DFE8((int)selector, 0);
    primary = func_80040DE8((const void *)(unsigned long)D_8006D0E0[index],
                            &D_80096348);
    oddColor = 0xAEFF;
    recordIndex = 0;
    recordFlags = 0x100;
    D_80103B74 = primary;
    D_8012C170 = D_8006D114[index].first;
    D_800971CC = D_8006D114[index].second;
    D_80102328 = D_8006D114[index].third;
    for (; recordIndex < 8; recordIndex++) {
        /* Derive the byte stride so the compiler owns its induction variable. */
        recordOffset = recordIndex * 60;
#ifdef OFFROAD_HOST_TEST
        /* Preserve the retail store order; volatility is a matching constraint. */
        *(volatile u32 *)((u8 *)D_80101B30 + recordOffset) = recordFlags;
#else
        /* One indexed store avoids a copy of the compiler's induction value. */
        __asm__ volatile("sw %1,D_80101B30(%0)"
                         : : "r"(recordOffset), "r"(recordFlags) : "memory");
#endif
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
#ifndef OFFROAD_HOST_TEST
    /* Keep the retail float-transfer slot and the final record-before-scale stores. */
    __asm__("nop" : "=f"(scale) : "0"(scale));
    __asm__ volatile("" : : : "memory");
#endif
    D_80094B60 = scale;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
