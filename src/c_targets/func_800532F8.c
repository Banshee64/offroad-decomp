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

extern TrackType *D_80084AC0[];
extern u8 D_80084CE0;

void func_800532F8(u8 arg0)
{
    u8 n;
    u8 count;
    Channel *chan;
    s32 left;
    u8 *id;
    s32 m;
    u8 buf[4];
    Track *track;
    u8 *saved;

    if (func_80051358() != 0) {
        D_80084CE0 = arg0;
        func_8005720C();
        n = D_80084B04;
        count = D_8008B67C->count;
        chan = D_8008B67C->channels;
        if (count != 0) {
            while (n--) {
                if (chan->active) {
                    left = chan->notes;
                    m = D_8008B67C->nids;
                    id = chan->ids;
                    while (m--) {
                        if (*id != 0xFF) {
                            track = &D_8008B67C->tracks[*id];
                            if (track->unk3 == 1) {
                                saved = track->cmd;
                                track->cmd = buf;
                                buf[0] = 0xC;
                                track->cmd[1] = track->unkD;
                                track->unkD = 0;
                                D_80084AC0[track->type]->fn30(track);
                                track->cmd = saved;
                            }
                            if (--left == 0) {
                                break;
                            }
                        }
                        id++;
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
