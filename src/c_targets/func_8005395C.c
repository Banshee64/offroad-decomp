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
    u8 data[0x50];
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

extern void func_80053500(Track *, Channel *);

void func_8005395C(s32 key)
{
    s32 count;
    Channel *chan;
    u32 n;
    s32 left;
    u8 *id;
    s32 m;

    if (func_8005137C(key) != 0) {
        func_8005720C();
        count = D_8008B67C->count;
        chan = D_8008B67C->channels;
        n = D_80084B04;
        if (count != 0) {
            while (n--) {
                if (chan->active) {
                    if (key == chan->id && chan->b28) {
                        left = chan->notes;
                        chan->b28 = 0;
                        id = chan->ids;
                        m = D_8008B67C->nids;
                        while (m--) {
                            if (*id != 0xFF) {
                                func_80053500(&D_8008B67C->tracks[*id], chan);
                                if (--left == 0) {
                                    break;
                                }
                            }
                            id++;
                        }
                    }
                    if (--count == 0) {
                        break;
                    }
                }
                chan++;
            }
        }
        func_8005724C();
    }
}
