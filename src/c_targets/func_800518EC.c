/* ido: 5.3 */
/* kmc-rodata: 0x80087BE8 8 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;

typedef struct {
    u8 unk0[0xC];
    u8 *ids;
    u8 *unk10;
    u8 *unk14;
} Channel;

typedef struct {
    u8 unk0;
    u8 id;
    u8 unk2[0x3A];
    u8 *loops;
    u8 unk40[4];
    u8 *loopend;
    u8 unk48[8];
} Track;

typedef struct {
    u8 unk0;
    u8 active;
    u8 id;
    u8 unk3[0x11];
} Voice;

typedef struct {
    s32 magic;
    s32 version;
    u8 unk8[8];
    u8 compressed;
    u8 unk11[7];
    s32 size;
    u8 unk1C[4];
} SeqHeader;

typedef struct {
    u8 unk0[0x18];
    u8 *data;
} SeqInfo;

typedef struct {
    void *unk0;
    u8 channels_on;
    u8 notes;
    u8 unk6;
    u8 nvoices;
    u8 unk8;
    u8 unk9;
    u8 nids;
    u8 nloops;
    SeqHeader *header;
    void *hooks;
    SeqInfo *info;
    Channel *channels;
    Track *tracks;
    Voice *voices;
} Player;

typedef struct {
    void (*init)(Player *);
    void (*free)(Player *);
} Driver;

#define ALIGN4_BITS(x) ((x) += (x) & 1, (x) += (x) & 2)

extern s32 D_80084A70;
extern s32 D_80084A78;
extern s32 D_80084A80;
extern s32 D_80084A84;
extern s32 D_80084A88;
extern s32 D_80084A8C;
extern Driver *D_80084AC0;
extern Driver *D_80084AC4;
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
extern SeqInfo D_8008B638;
extern Player D_8008B658;
extern Player *D_8008B67C;
extern void func_800512B0(s32);
extern void func_800512E8(s32, s32);
extern s32 func_80051334(void);
extern void func_80051554(void);
extern void func_800515A4(void);
extern s32 func_80057184(u8, s32, s32, u8 *, s32);
extern s32 func_800571DC(s32);
extern void func_800571FC(void);
extern s32 func_800573BC(s32);
extern s32 func_800573D0(void *, s32, s32);
extern void func_8005746C(s32);

/* Open a sequence file into a heap and set up its player (the heap is
 * allocated when none is given). `datalen` and the read result `n` are
 * separate locals: IDO gives every local a stack home in declaration order,
 * so the frame size and spill slots follow the declarations. */
s32 func_800518EC(s32 file, s32 heap, s32 len)
{
    s32 i;
    u8 *p;
    u32 n;
    u32 size;
    s32 datalen;

    if (D_80084A78 != 0) {
        func_800515A4();
    }
    if (heap == 0) {
        D_80084A80 = 1;
        D_80084A84 = func_800571DC(len);
        if (D_80084A84 == 0) {
            return D_80084A78;
        }
    } else {
        D_80084A80 = 0;
        D_80084A84 = heap;
    }
    D_80084A8C = len;
    func_800512E8(D_80084A84, D_80084A8C);
    if (func_80051334() == 0) {
        func_80051554();
        return D_80084A78;
    }
    if (file == 0) {
        func_80051554();
        return D_80084A78;
    }
    D_80084A70 = func_800573BC(file);
    if (D_80084A70 == 0) {
        func_800512B0(1);
        func_80051554();
        return D_80084A78;
    }
    D_8008B67C = &D_8008B658;
    D_8008B67C->nvoices = D_80084AFC;
    D_8008B67C->unk0 = &D_80084B2C;
    D_8008B67C->header = &D_8008B610;
    D_8008B67C->info = &D_8008B638;
    if (func_800573D0(D_8008B67C->header, 0x20, D_80084A70) != 0x20) {
        func_800512B0(2);
        func_80051554();
        return 0;
    }
    if (D_8008B67C->header->magic != *(s32 *)"SN64" || D_8008B67C->header->version != 2) {
        func_80051554();
        return 0;
    }
    if (func_800573D0(&D_8008B638, 0x18, D_80084A70) != 0x18) {
        func_800512B0(2);
        func_80051554();
        return 0;
    }
    size = D_80084A84;
    size += size & 1;
    size += size & 2;
    size += size & 4;
    D_8008B67C->info->data = (u8 *)size;
    size += D_8008B67C->header->size;
    datalen = D_8008B67C->header->size;
    if (D_8008B67C->header->compressed == 0) {
        n = func_800573D0(D_8008B67C->info->data, datalen, D_80084A70);
        if (datalen != n) {
            func_800512B0(2);
            func_80051554();
            return 0;
        }
        func_8005746C(D_80084A70);
    } else {
        func_8005746C(D_80084A70);
        if (func_80057184(D_8008B67C->header->compressed, file, 0x38, D_8008B67C->info->data, D_8008B67C->header->size) < 0) {
            return 0;
        }
    }
    D_8008B67C->channels = (Channel *)size;
    size += D_80084B04 * sizeof(Channel);
    D_8008B67C->tracks = (Track *)size;
    size += D_80084B08 * sizeof(Track);
    D_8008B67C->voices = (Voice *)size;
    size += D_8008B67C->nvoices * sizeof(Voice);
    for (i = 0; i < D_8008B67C->nvoices; i++) {
        D_8008B67C->voices[i].active = 1;
        D_8008B67C->voices[i].id = i;
    }
    D_8008B67C->hooks = (void *)size;
    size += D_80084B14 * 8;
    D_8008B67C->nids = D_80084B18;
    for (i = 0; i < D_80084B04; i++) {
        D_8008B67C->channels[i].unk10 = (u8 *)size;
        size += D_80084B0C;
        ALIGN4_BITS(size);
        D_8008B67C->channels[i].unk14 = (u8 *)size;
        size += D_80084B10;
        ALIGN4_BITS(size);
        n = D_8008B67C->nids;
        D_8008B67C->channels[i].ids = (u8 *)size;
        p = (u8 *)size;
        size += n;
        ALIGN4_BITS(size);
        while (n--) {
            *p++ = 0xFF;
        }
    }
    D_8008B67C->nloops = D_80084B1C;
    for (i = 0; i < D_80084B08; i++) {
        D_8008B67C->tracks[i].id = i;
        D_8008B67C->tracks[i].loops = (u8 *)size;
        size += D_8008B67C->nloops * 4;
        D_8008B67C->tracks[i].loopend = (u8 *)size;
    }
    ALIGN4_BITS(size);
    D_80084AC0->init(D_8008B67C);
    D_80084AC4->init(D_8008B67C);
    D_80084A88 = size;
    D_80084A78 = 1;
    func_800571FC();
    return 1;
}
