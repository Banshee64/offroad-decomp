/* ido: 5.3 */
/* kmc-rodata: 0x80087BE0 8 */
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

extern s32 D_80084A70;
extern s32 D_80084A78;
extern u32 D_80084AFC;
extern u32 D_80084B04;
extern u32 D_80084B08;
extern s32 D_80084B0C;
extern s32 D_80084B10;
extern s32 D_80084B14;
extern s32 D_80084B18;
extern s32 D_80084B1C;
extern s32 D_80084B2C;
extern SeqHeader D_8008B610;
extern s32 D_8008B638[6];
extern Player D_8008B658;
extern Player *D_8008B67C;
extern void func_800512B0(s32);
extern s32 func_800573BC(s32);
extern s32 func_800573D0(void *, s32, s32);
extern void func_8005746C(s32);

/* Open a sequence file and return the memory its player needs. */
s32 func_80051620(s32 file)
{
    u32 size;
    u32 i;

    if (file == 0) {
        return 0;
    }
    D_80084A70 = func_800573BC(file);
    if (D_80084A70 == 0) {
        func_800512B0(1);
        return D_80084A78;
    }
    D_8008B67C = &D_8008B658;
    D_8008B67C->nvoices = D_80084AFC;
    D_8008B67C->unk0 = &D_80084B2C;
    D_8008B67C->header = &D_8008B610;
    D_8008B67C->unk14 = D_8008B638;
    if (func_800573D0(D_8008B67C->header, 0x20, D_80084A70) != 0x20) {
        func_800512B0(2);
        return 0;
    }
    if (D_8008B67C->header->magic != *(s32 *)"SN64" || D_8008B67C->header->version != 2) {
        return 0;
    }
    if (func_800573D0(D_8008B638, 0x18, D_80084A70) != 0x18) {
        func_800512B0(2);
        return 0;
    }
    func_8005746C(D_80084A70);
    D_8008B67C->unk14[6] = 8;
    size = D_8008B67C->header->size + 8;
    D_8008B67C->channels = (void *)size;
    size += D_80084B04 * 0x18;
    D_8008B67C->tracks = (void *)size;
    size += D_80084B08 * 0x50;
    D_8008B67C->voices = (void *)size;
    size += D_8008B67C->nvoices * 0x14;
    D_8008B67C->hooks = (void *)size;
    size += D_80084B14 * 8;
    D_8008B67C->nids = D_80084B18;
    for (i = 0; i < D_80084B04; i++) {
        size += D_80084B0C;
        ALIGN4_BITS(size);
        size += D_80084B10;
        ALIGN4_BITS(size);
        size += D_8008B67C->nids;
        ALIGN4_BITS(size);
    }
    D_8008B67C->nloops = D_80084B1C;
    for (i = 0; i < D_80084B08; i++) {
        size += D_8008B67C->nloops * 4;
    }
    ALIGN4_BITS(size);
    return size;
}
