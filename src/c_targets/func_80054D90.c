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
typedef struct {
    u32 active : 1;
    u32 b30 : 1;
    u32 b29 : 1;
    u32 b28 : 1;
    u32 b27 : 1;
    u32 rest : 3;
    u8 state;
    s16 id;
    u8 notes;
    u8 refs;
    u8 unk6[2];
    s32 handle;
    u8 *ids;
    u8 unk10[8];
} Channel;

typedef struct {
    u32 active : 1;
    u32 muted : 1;
    u32 b29 : 1;
    u32 rest : 5;
    u8 unk1[2];
    u8 unk3;
    u8 unk4[9];
    u8 unkD;
    u8 unkE[2];
    u8 type;
    u8 unk11[0x23];
    u8 *cmd;
    u8 unk38[0x18];
} Track;

typedef struct {
    u8 unk0[4];
    u8 count;
    u8 unk5[5];
    u8 nids;
    u8 unkB;
    struct {
        u8 unk0[0x20];
        struct {
            u8 data[0x10];
        } *slots;
    } *bank;
    u8 unk10[8];
    Channel *channels;
    Track *tracks;
} Player;

extern u32 D_80084B04;
extern u8 D_80084B07;
extern Player *D_8008B67C;
extern s32 func_80051358(void);
extern s32 func_8005137C(s32);
extern void func_8005720C(void);
extern void func_8005724C(void);

/* Per-type command handlers; handlers[op - 5] runs sequence opcode op. */
typedef struct {
    u8 unk0[0x14];
    void (*handlers[16])(Track *);
} TrackType;

#define TRACK_HANDLER(t, op) (D_80084AC0[(t)->type]->handlers[(op) - 5])
extern TrackType *D_80084AC0[];
extern s32 func_8005221C(void *, s32, s32, s32, s32);
extern Channel *func_80054D30(s32);

/* Track playing channel slot `index` of handle number `n` (1-based). */
Track *func_80054D90(s32 n, s32 index)
{
    Channel *chan;
    u8 id;
    Track *track;

    if (n > 0 && (u32)n <= D_80084B04) {
        chan = &D_8008B67C->channels[(n - 1) & 0xFF];
        if (chan->b30) {
            id = chan->ids[index];
            if (id != 0xFF) {
                track = id + D_8008B67C->tracks;
                if (track->b29) {
                    return track;
                }
            }
        }
    }
    return 0;
}

s32 func_80054E30(s32 key)
{
    if (func_8005137C(key) == 0) {
        return 0;
    }
    return func_8005221C(&D_8008B67C->bank->slots[key], key, 0, 1, 0);
}

/* 0: not playing, 1: playing, 2: stopping. */
s32 func_80054E88(s32 handle)
{
    Channel *chan;
    s32 result;

    if (func_80051358() == 0) {
        return 0;
    }
    result = 0;
    chan = func_80054D30(handle);
    if (chan != 0) {
        if (chan->state == 0) {
            result = 1;
        } else if (chan->state == 1) {
            result = 2;
        }
    }
    return result;
}

void func_80054EF8(s32 handle)
{
    Channel *chan;
    s32 left;
    u8 *id;
    s32 m;
    Track *track;

    if (func_80051358() != 0) {
        func_8005720C();
        chan = func_80054D30(handle);
        if (chan != 0) {
            left = chan->notes;
            m = D_8008B67C->nids;
            id = chan->ids;
            while (m--) {
                if (*id != 0xFF) {
                    track = &D_8008B67C->tracks[*id];
                    track->b29 = 0;
                    TRACK_HANDLER(track, 5)(track);
                    if (--left == 0) {
                        break;
                    }
                }
                id++;
            }
            chan->b30 = 0;
        }
        func_8005724C();
    }
}
