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
    u8 unk11[0x17];
    u32 time;
    u8 unk2C[8];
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

/* Per-type command handlers; handlers[op - 5] runs sequence opcode op. */
typedef struct {
    u8 unk0[0x14];
    void (*handlers[16])(Track *);
} TrackType;

#define TRACK_HANDLER(t, op) (D_80084AC0[(t)->type]->handlers[(op) - 5])
extern TrackType *D_80084AC0[];
extern Channel *func_80054D30(s32);

/* Longest elapsed time among the tracks of a playing handle. */
u32 func_80055EC0(s32 handle)
{
    u32 longest = 0;
    Channel *chan;
    s32 left;
    u8 *id;
    s32 m;
    u8 index;
    u32 time;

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
            index = *id++;
            if (index != 0xFF) {
                Track *t = index + D_8008B67C->tracks;

                left--;
                if (longest < t->time) {
                    longest = t->time;
                }
                if (left == 0) {
                    break;
                }
            }
        }
    }
    func_8005724C();
    return longest;
}

void func_80055F90(Track *t, s32 value)
{
    t->cmd[0] = 7;
    t->cmd[1] = value & 0xFF;
    t->cmd[2] = value >> 8;
    TRACK_HANDLER(t, 7)(t);
}

void func_80055FF4(Track *t, s32 value)
{
    t->cmd[0] = 9;
    t->cmd[1] = value & 0xFF;
    t->cmd[2] = value >> 8;
    TRACK_HANDLER(t, 9)(t);
}

void func_80056058(Track *t, s32 value)
{
    t->cmd[0] = 12;
    t->cmd[1] = value;
    TRACK_HANDLER(t, 12)(t);
}

void func_800560B0(Track *t, s32 value)
{
    t->cmd[0] = 13;
    t->cmd[1] = value;
    TRACK_HANDLER(t, 13)(t);
}
