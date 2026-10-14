/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef unsigned long long u64;
typedef float f32;
/* Sequence track (0x50 bytes; array at D_80084C78). */
typedef struct Track {
    u32 active : 1;
    u32 muted : 1;
    u32 b29 : 1;
    u32 b28 : 1;
    u32 looping : 1;
    u32 b26 : 1;
    u32 next : 1;
    u32 b24 : 1;
    u8 id;
    u8 channel;
    u8 unk3;
    s16 unk4;
    s16 unk6;
    s32 delta;
    u8 unkC;
    u8 unkD;
    u8 unkE;
    u8 mask;
    u8 type;
    u8 unk11;
    u8 unk12[2];
    s16 unk14;
    u16 unk16;
    s16 npatterns;
    u8 unk1A[2];
    s32 unk1C;
    s32 unk20;
    s32 unk24;
    s32 unk28;
    s32 unk2C;
    u8 *base;
    u8 *cmd;
    s32 *patterns;
    u8 **stackbase;
    u8 **stack;
    u8 unk44[4];
    s32 unk48;
    u8 unk4C[4];
} Track;

typedef struct {
    u8 unk0;
    u8 unk1;
    s16 unk2;
    s16 unk4;
    u8 unk6;
    u8 unk7;
    u8 unk8;
    u8 unk9;
    s16 unkA;
    s16 unkC;
    s16 unkE;
    s32 unk10;
} Song;

typedef struct {
    s32 flags;
    u8 unk4;
    u8 unk5;
    s16 unk6;
    s16 unk8;
    u8 unkA;
    u8 unkB;
    u16 unkC;
    u8 unkE[2];
    s32 unk10;
} TrackParams;

extern s16 func_8005728C(void);
extern s32 func_80057294(s16, s16, s16);

void func_80051EDC(Track *t, Song **song, TrackParams *params)
{
    s32 flags;

    t->active = 1;
    t->looping = 0;
    t->b26 = 0;
    t->next = 0;
    t->b24 = 1;
    t->unk3 = (*song)->unk0;
    t->type = 1;
    t->unk11 = 0;
    t->unk14 = (*song)->unkA;
    t->unk20 = 0;
    t->unk24 = 0;
    t->unk28 = 0;
    t->stack = t->stackbase;
    t->npatterns = (*song)->unkE;
    t->unk48 = (*song)->unk10;
    t->mask = (*song)->unk9;
    if (params == 0 || params->flags == 0) {
        flags = 0;
    } else {
        flags = params->flags;
    }
    if (flags & 1) {
        t->unkD = params->unk4;
    } else {
        t->unkD = (*song)->unk6;
    }
    if (flags & 2) {
        t->unkE = params->unk5;
    } else {
        t->unkE = (*song)->unk7;
    }
    if (flags & 4) {
        t->unk4 = params->unk6;
    } else {
        t->unk4 = (*song)->unk2;
    }
    if (flags & 8) {
        t->unk6 = params->unk8;
    } else {
        t->unk6 = (*song)->unk4;
    }
    if (flags & 0x10) {
        if (t->mask & (1 << params->unkA)) {
            t->muted = 1;
        } else {
            t->muted = 0;
        }
    } else {
        t->muted = 0;
    }
    if (flags & 0x20) {
        t->unk16 = params->unkC;
    } else {
        t->unk16 = (*song)->unkC;
    }
    t->unk1C = func_80057294(func_8005728C(), t->unk14, t->unk16);
    if (flags & 0x40) {
        t->unk2C = t->unk28 + params->unk10;
        t->looping = 1;
    } else {
        t->looping = 0;
    }
    if (flags & 0x80) {
        t->b26 = 1;
    } else {
        t->b26 = 0;
    }
    if (flags & 0x100) {
        t->unkC = params->unkB;
    } else {
        t->unkC = (*song)->unk1;
    }
}
