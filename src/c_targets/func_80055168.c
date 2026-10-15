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
    u8 unk0[8];
    s32 delta;
    u8 unkC[4];
    u8 type;
    u8 unk11[3];
    s16 unk14;
    s16 unk16;
    u8 unk18[4];
    s32 unk1C;
    s32 unk20;
    s32 unk24;
    s32 unk28;
    s32 unk2C;
    u8 *base;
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

extern Player *D_8008B67C;
extern s32 func_80051358(void);
extern void func_8005720C(void);
extern void func_8005724C(void);

typedef struct {
    u8 unk0[0x14];
    void (*fn14)(Track *);
    void (*fn18)(Track *);
} TrackType;

extern TrackType *D_80084AC0[];
extern void func_80053500(Track *, Channel *);
extern Channel *func_80054D30(s32);
extern Track *func_80054D90(s32, s32);
extern void func_8005614C(Track *, s32);
extern void func_800563B8(Track *, s32);
extern s16 func_8005728C(void);
extern s32 func_80057294(s16, s16, s16);
extern u8 *func_80057E30(u8 *, s32 *);

void func_80055168(s32 handle, s32 index, s32 arg2)
{
    Channel *chan;
    Track *track;

    if (func_80051358() != 0) {
        func_8005720C();
        chan = func_80054D30(handle);
        if (chan != 0) {
            track = func_80054D90(handle, index);
            if (track != 0) {
                func_80053500(track, chan);
                func_8005614C(track, arg2);
            }
        }
        func_8005724C();
    }
}

void func_800551F4(s32 handle, s32 index)
{
    func_80055168(handle, index, 0);
}

void func_80055214(s32 handle, s32 arg1)
{
    Channel *chan;
    s32 left;
    u8 *id;
    s32 m;

    if (func_80051358() != 0) {
        func_8005720C();
        chan = func_80054D30(handle);
        if (chan != 0) {
            left = chan->notes;
            m = D_8008B67C->nids;
            id = chan->ids;
            while (m--) {
                if (*id != 0xFF) {
                    func_800563B8(&D_8008B67C->tracks[*id], arg1);
                    if (--left == 0) {
                        break;
                    }
                }
                id++;
            }
        }
        func_8005724C();
    }
}

void func_80055304(s32 handle, s32 arg1)
{
    Channel *chan;
    s32 left;
    u8 *id;
    s32 m;

    if (func_80051358() != 0) {
        func_8005720C();
        chan = func_80054D30(handle);
        if (chan != 0) {
            left = chan->notes;
            m = D_8008B67C->nids;
            id = chan->ids;
            while (m--) {
                if (*id != 0xFF) {
                    func_8005614C(&D_8008B67C->tracks[*id], arg1);
                    if (--left == 0) {
                        break;
                    }
                }
                id++;
            }
        }
        func_8005724C();
    }
}

void func_800553F4(s32 handle)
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
                    D_80084AC0[track->type]->fn14(track);
                    if (--left == 0) {
                        break;
                    }
                }
                id++;
            }
        }
        func_8005724C();
    }
}

void func_80055508(s32 handle, s16 value)
{
    s32 rate;
    Channel *chan;
    s32 left;
    u8 *id;
    s32 m;
    Track *track;

    if (func_80051358() != 0) {
        rate = 0;
        func_8005720C();
        chan = func_80054D30(handle);
        if (chan != 0) {
            left = chan->notes;
            m = D_8008B67C->nids;
            id = chan->ids;
            while (m--) {
                if (*id != 0xFF) {
                    track = &D_8008B67C->tracks[*id];
                    track->unk16 = value;
                    if (rate == 0) {
                        rate = func_80057294(func_8005728C(), track->unk14, track->unk16);
                    }
                    track->unk1C = rate;
                    if (--left == 0) {
                        break;
                    }
                }
                id++;
            }
        }
        func_8005724C();
    }
}

void func_80055638(s32 arg0, s32 arg1, s32 arg2)
{
    func_80051358();
}

s32 func_80055660(s32 handle)
{
    Channel *chan;
    s32 left;
    u8 *id;
    s32 m;
    Track *track;

    if (func_80051358() == 0) {
        return 0;
    }
    func_8005720C();
    chan = func_80054D30(handle);
    if (chan != 0) {
        left = chan->notes;
        m = D_8008B67C->nids;
        id = chan->ids;
        while (m--) {
            if (*id != 0xFF) {
                track = &D_8008B67C->tracks[*id];
                D_80084AC0[track->type]->fn18(track);
                track->unk20 = 0;
                track->unk28 = 0;
                track->cmd = func_80057E30(track->base, &track->delta);
                if (--left == 0) {
                    break;
                }
            }
            id++;
        }
    }
    func_8005724C();
    return 0;
}
