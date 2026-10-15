/* ido: 5.3 */
/* section: .bss 0x8008B680 */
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
    s16 unk1A;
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
    s32 unk4C;
} Track;


typedef struct {
    u32 active : 1;
    u32 b30 : 1;
    u32 b29 : 1;
    u32 b28 : 1;
    u32 dirty : 1;
    u32 b26 : 27;
    u8 ntracks;
    u8 unk5[7];
    u8 *tracks;
    u8 unk10[8];
} Channel;

typedef struct {
    u8 used;
    u8 id;
    s16 unk2;
    s32 value;
} Event;

typedef struct {
    u8 unk0[4];
    u8 nchannels;
    u8 unk5[4];
    u8 nevents;
    u8 ntracks;
    u8 unkB[5];
    Event *events;
    u8 unk14[4];
    Channel *channels;
    Track *tracks;
} SeqState;

typedef void (*TrackHandler)(Track *);

extern s32 func_80051358(void);
extern void func_8005720C(void);
extern void func_8005724C(void);
extern void func_80059894(s32);
extern s32 func_800598A0(void);
extern TrackHandler *D_80084AC0[];
extern u8 D_80084B07;
extern u8 D_80084B17;
extern u8 D_80084CDC;
extern u8 D_80084CE0;
extern SeqState *D_8008B67C;

void func_80052BB4(s32 setPri, s32 pri)
{
    u8 n;
    u8 left;
    Channel *ch;
    u8 *list;
    s32 cnt;
    s32 m;
    Track *t;
    s32 old;

    if (func_80051358() != 0) {
        func_8005720C();
        n = D_80084B07;
        left = D_8008B67C->nchannels;
        ch = D_8008B67C->channels;
        if (left != 0) {
            if (setPri) {
                old = func_800598A0();
                func_80059894(pri);
            }
            while (n--) {
                if (ch->active && ch->dirty) {
                    cnt = ch->ntracks;
                    ch->dirty = 0;
                    list = ch->tracks;
                    m = D_8008B67C->ntracks;
                    while (m--) {
                        if (*list != 0xFF) {
                            t = &D_8008B67C->tracks[*list];
                            D_80084AC0[t->type][5](t);
                            if (--cnt == 0) {
                                break;
                            }
                        }
                        list++;
                    }
                    if (--left == 0) {
                        break;
                    }
                }
                ch++;
            }
            if (setPri) {
                func_80059894(old);
            }
        }
        func_8005724C();
    }
}

void func_80052DA0(u8 id, s32 value)
{
    static u8 i;
    static u8 used;
    static Event *e;

    if (func_80051358() != 0) {
        func_8005720C();
        used = D_8008B67C->nevents;
        i = D_80084B17;
        if (used != i) {
            e = D_8008B67C->events;
            while (i--) {
                if (e->used == 0) {
                    e->id = id;
                    e->unk2 = 0;
                    e->value = value;
                    D_8008B67C->nevents++;
                    break;
                }
                e++;
            }
        }
        func_8005724C();
    }
}

void func_80052EA0(u8 id)
{
    static u8 i;
    static u8 left;
    static Event *e;

    if (func_80051358() != 0) {
        func_8005720C();
        left = D_8008B67C->nevents;
        if (left != 0) {
            i = D_80084B17;
            e = D_8008B67C->events;
            while (i--) {
                if (e->used != 0) {
                    if (e->id == id) {
                        e->used = 0;
                        D_8008B67C->nevents--;
                        break;
                    }
                    if (--left == 0) {
                        break;
                    }
                }
                e++;
            }
        }
        func_8005724C();
    }
}

u8 func_80052FD0(void)
{
    if (func_80051358() == 0) {
        return 0;
    }
    return D_80084CDC;
}

u8 func_80053008(void)
{
    if (func_80051358() == 0) {
        return 0;
    }
    return D_80084CE0;
}
