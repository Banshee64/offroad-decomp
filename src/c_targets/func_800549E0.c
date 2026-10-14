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
    u8 unk0[3];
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
    u8 unkB[0xD];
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

typedef struct {
    u8 unk0[0x14];
    void (*fn14)(void *);
    void (*fn18)(void *);
    u8 unk1C[0x14];
    void (*fn30)(void *);
} TrackType;


/* Number of active channels playing sequence id `key`. */
s32 func_800549E0(s32 key)
{
    s32 count;
    Channel *chan;
    u32 n;
    s32 total;

    if (func_8005137C(key) == 0) {
        return 0;
    }
    total = 0;
    func_8005720C();
    count = D_8008B67C->count;
    chan = D_8008B67C->channels;
    n = D_80084B04;
    if (count != 0) {
        while (n--) {
            if (chan->active) {
                count--;
                if (key == chan->id) {
                    total++;
                }
                if (count == 0) {
                    break;
                }
            }
            chan++;
        }
    }
    func_8005724C();
    return total;
}

/* Collect the distinct sequence ids of the active channels. */
s32 func_80054A98(s32 *out)
{
    s32 count;
    Channel *chan;
    u32 n;
    s32 pad;
    s32 total;
    s32 found;
    s32 i;

    if (func_80051358() == 0) {
        return 0;
    }
    total = 0;
    func_8005720C();
    count = D_8008B67C->count;
    chan = D_8008B67C->channels;
    n = D_80084B04;
    if (count != 0) {
        while (n--) {
            found = 0;
            if (chan->active) {
                for (i = 0; i < total; i++) {
                    if (chan->id == out[i]) {
                        found = 1;
                        break;
                    }
                }
                count--;
                if (!found) {
                    out[total++] = chan->id;
                }
                if (count == 0) {
                    break;
                }
            }
            chan++;
        }
    }
    func_8005724C();
    return total;
}

/* Number of active channels started with handle `handle`. */
s32 func_80054B84(s32 handle)
{
    s32 count;
    Channel *chan;
    u32 n;
    s32 total;

    if (func_80051358() == 0) {
        return 0;
    }
    total = 0;
    func_8005720C();
    count = D_8008B67C->count;
    chan = D_8008B67C->channels;
    n = D_80084B04;
    if (count != 0) {
        while (n--) {
            if (chan->active) {
                count--;
                if (handle == chan->handle) {
                    total++;
                }
                if (count == 0) {
                    break;
                }
            }
            chan++;
        }
    }
    func_8005724C();
    return total;
}

/* Collect the distinct handles of the active channels. */
s32 func_80054C3C(s32 *out)
{
    s32 count;
    Channel *chan;
    u32 n;
    s32 pad;
    s32 total;
    s32 found;
    s32 i;

    if (func_80051358() == 0) {
        return 0;
    }
    total = 0;
    func_8005720C();
    count = D_8008B67C->count;
    chan = D_8008B67C->channels;
    n = D_80084B04;
    if (count != 0) {
        while (n--) {
            found = 0;
            if (chan->active) {
                for (i = 0; i < total; i++) {
                    if (chan->handle == out[i]) {
                        found = 1;
                        break;
                    }
                }
                count--;
                if (!found) {
                    out[total++] = chan->handle;
                }
                if (count == 0) {
                    break;
                }
            }
            chan++;
        }
    }
    func_8005724C();
    return total;
}
