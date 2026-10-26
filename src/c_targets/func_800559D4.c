/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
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
    u32 b31 : 1;
    u32 b30 : 1;
    u32 b29 : 1;
    u32 b28 : 1;
    u32 b27 : 1;
    u32 b26 : 1;
    u32 hold : 1;
    u32 rest : 25;
    u8 unk4[4];
    s32 delta;
    u8 unkC[4];
    u8 type;
    u8 unk11[0xF];
    u32 frac;
    u8 unk24[4];
    u32 time;
    u8 unk2C[4];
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

/* Per-type command handlers; handlers[op - 5] runs sequence opcode op. */
typedef struct {
    u8 unk0[0x14];
    void (*handlers[16])(Track *);
} TrackType;

#define TRACK_HANDLER(t, op) (D_80084AC0[(t)->type]->handlers[(op) - 5])
extern TrackType *D_80084AC0[];
extern u8 D_80084B90[];
extern void (*D_80084C2C[])(Track *);
extern Player *D_8008B67C;
extern s32 func_80051358(void);
extern Channel *func_80054D30(s32);
extern u32 func_800557A0(Track *, u32, u8 **);
extern u32 func_80055EC0(s32);
extern void func_8005720C(void);
extern void func_8005724C(void);
extern u8 *func_80057E30(u8 *, s32 *);

/* Rewind a track to its first command and run it forward to `end`
 * (same command walk as func_800557A0). */
u32 func_800559D4(Track *t, u32 end, u8 **out)
{
    s32 pad[2];
    s32 delta;
    s32 done;
    u32 time;
    u8 *cmd;
    s32 op;

    delta = 0;
    time = 0;
    t->cmd = t->base;
    cmd = t->base;
    t->cmd = func_80057E30(cmd, &delta);
    while (1) {
        time += delta;
        if (time >= end) {
            done = 1;
            break;
        }
        op = *t->cmd;
        if (op == 0x22) {
            done = 0;
            break;
        }
        if (op != 0x11 && op != 0x12) {
            if (op >= 7 && op < 0x13) {
                TRACK_HANDLER(t, op)(t);
                t->cmd += D_80084B90[op];
                cmd = t->cmd;
                t->cmd = func_80057E30(t->cmd, &delta);
            } else if (op >= 0x13 && op < 0x24) {
                D_80084C2C[op - 0x13](t);
                if (!t->hold) {
                    t->cmd += D_80084B90[op];
                    cmd = t->cmd;
                    t->cmd = func_80057E30(t->cmd, &delta);
                } else {
                    t->hold = 0;
                }
            } else {
                D_80084C2C[10](t);
            }
        } else {
            t->cmd += D_80084B90[op];
            cmd = t->cmd;
            t->cmd = func_80057E30(t->cmd, &delta);
        }
    }
    if (done) {
        t->delta = time - end;
        t->frac = 0;
        t->time = end;
    } else {
        t->delta = 0;
        t->frac = 0;
        t->time = time;
    }
    *out = cmd;
    return t->time;
}

/* Advance every track of a playing handle by `offset` ticks; returns the
 * handle's longest track time. */
s32 func_80055C08(s32 handle, u32 offset)
{
    s32 pad[2];
    u8 *cmd;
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
                TRACK_HANDLER(track, 6)(track);
                func_800557A0(track, track->time + offset, &cmd);
                if (--left == 0) {
                    break;
                }
            }
            id++;
        }
    }
    func_8005724C();
    return func_80055EC0(handle);
}

/* Seek every track of a playing handle to `time` from the start. */
s32 func_80055D68(s32 handle, u32 time)
{
    Channel *chan;
    s32 left;
    u8 *cmd;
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
                TRACK_HANDLER(track, 6)(track);
                func_800559D4(track, time, &cmd);
                if (--left == 0) {
                    break;
                }
            }
            id++;
        }
    }
    func_8005724C();
    return func_80055EC0(handle);
}
