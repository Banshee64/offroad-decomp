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

/* Per-type command handlers; handlers[op - 5] runs sequence opcode op. */
typedef struct {
    u8 unk0[0x14];
    void (*handlers[16])(Track *);
} TrackType;

#define TRACK_HANDLER(t, op) (D_80084AC0[(t)->type]->handlers[(op) - 5])
extern TrackType *D_80084AC0[];
extern u8 D_8008B690[];
extern Track *func_80054D90(s32, s32);
extern void func_80055FF4(Track *, s32);
extern void func_80056058(Track *, s32);
extern void func_800560B0(Track *, s32);
void func_800566EC(Track *, s32);
void func_800567A0(Track *, s32);
void func_80056824(Track *, s32);
void func_80056900(Track *, s32);
void func_80056984(Track *, s32);
void func_80056A08(Track *, s32);
extern void func_80056A8C(s32, s32, s32, void (*)(Track *, s32));

/* Run opcode 0x11 with two arguments on one track of a handle. */
void func_80056618(s32 handle, s32 index, u8 arg2, u8 arg3)
{
    Track *t;
    u8 *saved;

    if (func_80051358() != 0) {
        func_8005720C();
        t = func_80054D90(handle, index);
        if (t != 0) {
            saved = t->cmd;
            t->cmd = D_8008B690;
            D_8008B690[0] = 0x11;
            t->cmd[1] = arg2;
            t->cmd[2] = arg3;
            TRACK_HANDLER(t, 0x11)(t);
            t->cmd = saved;
        }
        func_8005724C();
    }
}

void func_800566EC(Track *t, s32 value)
{
    t->cmd[0] = 0x12;
    t->cmd[1] = value;
    TRACK_HANDLER(t, 0x12)(t);
}

void func_80056744(s32 arg0, s32 arg1, u8 value)
{
    func_80056A8C(arg0, arg1, value, func_800566EC);
}

void func_80056770(s32 arg0, s32 arg1, s16 value)
{
    func_80056A8C(arg0, arg1, value, func_80055FF4);
}

void func_800567A0(Track *t, s32 value)
{
    t->cmd[0] = 0xA;
    t->cmd[1] = value;
    TRACK_HANDLER(t, 0xA)(t);
}

void func_800567F8(s32 arg0, s32 arg1, u8 value)
{
    func_80056A8C(arg0, arg1, value, func_800567A0);
}

void func_80056824(Track *t, s32 value)
{
    t->cmd[0] = 0xB;
    t->cmd[1] = value;
    TRACK_HANDLER(t, 0xB)(t);
}

void func_8005687C(s32 arg0, s32 arg1, u8 value)
{
    func_80056A8C(arg0, arg1, value, func_80056824);
}

void func_800568A8(s32 arg0, s32 arg1, u8 value)
{
    func_80056A8C(arg0, arg1, value, func_80056058);
}

void func_800568D4(s32 arg0, s32 arg1, u8 value)
{
    func_80056A8C(arg0, arg1, value, func_800560B0);
}

void func_80056900(Track *t, s32 value)
{
    t->cmd[0] = 0xE;
    t->cmd[1] = value;
    TRACK_HANDLER(t, 0xE)(t);
}

void func_80056958(s32 arg0, s32 arg1, u8 value)
{
    func_80056A8C(arg0, arg1, value, func_80056900);
}

void func_80056984(Track *t, s32 value)
{
    t->cmd[0] = 0xF;
    t->cmd[1] = value;
    TRACK_HANDLER(t, 0xF)(t);
}

void func_800569DC(s32 arg0, s32 arg1, u8 value)
{
    func_80056A8C(arg0, arg1, value, func_80056984);
}

void func_80056A08(Track *t, s32 value)
{
    t->cmd[0] = 0x10;
    t->cmd[1] = value;
    TRACK_HANDLER(t, 0x10)(t);
}

void func_80056A60(s32 arg0, s32 arg1, u8 value)
{
    func_80056A8C(arg0, arg1, value, func_80056A08);
}
