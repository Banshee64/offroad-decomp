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
    s16 unk16;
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

typedef struct {
    s32 magic;
    s32 version;
    u8 unk8[0x10];
    s32 size;
    u8 unk1C[4];
} SeqHeader;

typedef struct {
    void *unk0;
    u8 channels_on;
    u8 notes;
    u8 unk6;
    u8 nvoices;
    u8 unk8;
    u8 nhooks;
    u8 nids;
    u8 nloops;
    SeqHeader *header;
    void *hooks;
    s32 *unk14;
    void *channels;
    void *tracks;
    void *voices;
} Player;

#define ALIGN4_BITS(x) ((x) += (x) & 1, (x) += (x) & 2)

/* Read a track's current settings back into a parameter block. */
void func_800563B8(Track *t, TrackParams *params)
{
    s32 flags;

    if (params->flags == 0) {
        return;
    }
    flags = params->flags;
    if (flags & 1) {
        params->unk4 = t->unkD;
        if ((flags &= ~1) == 0) {
            return;
        }
    }
    if (flags & 2) {
        params->unk5 = t->unkE;
        if ((flags &= ~2) == 0) {
            return;
        }
    }
    if (flags & 4) {
        params->unk6 = t->unk4;
        if ((flags &= ~4) == 0) {
            return;
        }
    }
    if (flags & 8) {
        params->unk8 = t->unk6;
        if ((flags &= ~8) == 0) {
            return;
        }
    }
    if (flags & 0x10) {
        params->unkA = t->mask;
        if ((flags &= ~0x10) == 0) {
            return;
        }
    }
    if (flags & 0x20) {
        params->unkC = t->unk16;
        if ((flags &= ~0x20) == 0) {
            return;
        }
    }
    if (flags & 0x40) {
        if (!t->looping) {
            params->flags &= ~0x40;
        } else {
            params->unk10 = t->unk2C - t->unk28;
        }
        if ((flags &= ~0x40) == 0) {
            return;
        }
    }
    if (flags & 0x80) {
        if (!t->b26) {
            params->flags &= ~0x80;
        }
    }
}
