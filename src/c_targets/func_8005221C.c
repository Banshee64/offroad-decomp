/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;

/* Sequence channel (0x18 bytes). */
typedef struct {
    u32 active : 1;
    u32 looping : 1;
    u32 rest : 6;
    u8 mode;
    s16 id;
    u8 ntracks;
    u8 nstopped;
    u8 volume;
    u8 pan;
    s32 handle;
    u8 *tracks;
    u8 unk10[8];
} Channel;

/* Sequence track (0x50 bytes). */
typedef struct {
    u32 active : 1;
    u32 muted : 1;
    u32 b29 : 1;
    u32 b28 : 1;
    u32 rest : 4;
    u8 id;
    u8 channel;
    u8 unk3[0x4D];
} Track;

typedef struct {
    u8 unk0[0xC];
} SongData;

typedef struct {
    s16 ntracks;
    u8 unk2[0xA];
    SongData *tracks;
} Song;

typedef struct {
    u8 unk0[0x20];
    Song *songs;
} SeqHeader;

typedef struct {
    u8 unk0[4];
    u8 nchannels;
    u8 ntracks;
    u8 unk6[6];
    SeqHeader *header;
    u8 unk10[8];
    Channel *channels;
    Track *tracks;
} Player;

extern u8 D_80084B07;
extern u8 D_80084B0B;
extern Player *D_8008B67C;
extern s32 func_8005137C(s32);
extern void func_80051EDC(Track *, SongData *, s32);
extern void func_800521A8(Track *, SongData *);
extern void func_80054010(s32, s32);
extern void func_8005720C(void);
extern void func_8005724C(void);

/* Start a song on the first free channel; returns the channel number + 1.
 * Matching notes (IDO 5.3): the free-track test is written on
 * `D_8008B67C->tracks + j` before `t` is assigned (retail computes the
 * address into v0 and copies it to s0); `if (count)` keeps count in one
 * register; declaration order sets the stack homes. */
s32 func_8005221C(Song *song, s32 key, s32 handle, s32 loop, s32 arg4)
{
    Track *t;
    u8 n;
    s16 left;
    SongData *data;
    u8 *ids;
    Channel *ch;
    u8 j;
    u8 count;
    u8 i;

    if (func_8005137C(key) == 0) {
        return 0;
    }
    func_8005720C();
    n = D_80084B07;
    for (i = 0; i < n; i++) {
        if (!D_8008B67C->channels[i].active) {
            break;
        }
    }
    if (i == n) {
        func_8005724C();
        return 0;
    }
    ch = &D_8008B67C->channels[i];
    n = D_80084B0B;
    left = song->ntracks;
    count = 0;
    ids = ch->tracks;
    for (j = 0; j < n; j++) {
        if ((D_8008B67C->tracks + j)->active) {
            continue;
        }
        t = D_8008B67C->tracks + j;
        data = &song->tracks[count];
        t->channel = i;
        func_80051EDC(t, data, arg4);
        func_800521A8(t, data);
        if (loop) {
            t->b29 = 1;
            t->b28 = 1;
        } else {
            t->b29 = 0;
            t->b28 = 0;
            ch->nstopped++;
        }
        ch->ntracks++;
        D_8008B67C->ntracks++;
        *ids++ = j;
        count++;
        left--;
        if (left == 0) {
            break;
        }
    }
    if (count) {
        ch->id = key;
        ch->handle = handle;
        if (loop) {
            ch->looping = 1;
            ch->mode = 0;
        } else {
            ch->looping = 0;
            ch->mode = 1;
        }
        ch->volume = 0x80;
        ch->pan = 0x40;
        ch->active = 1;
        D_8008B67C->nchannels++;
    }
    func_8005724C();
    if (count) {
        return i + 1;
    }
    return 0;
}

void func_80052500(s32 arg0)
{
    func_80054010(arg0, 0);
}

void func_80052520(s32 song, s32 arg1)
{
    func_8005221C(&D_8008B67C->header->songs[song], song, 0, 0, arg1);
}

s32 func_80052570(s32 key)
{
    u8 count;
    Channel *ch;
    s32 state;
    u8 i;

    if (func_8005137C(key) == 0) {
        return 0;
    }
    state = 1;
    func_8005720C();
    count = D_8008B67C->nchannels;
    ch = D_8008B67C->channels;
    i = D_80084B07;
    if (count != 0) {
        while (i--) {
            if (ch->active) {
                if (key == ch->id) {
                    if (ch->mode == 0) {
                        state = 2;
                    } else if (ch->mode == 1) {
                        state = 3;
                    }
                }
                if (--count == 0) {
                    break;
                }
            }
            ch++;
        }
    }
    func_8005724C();
    return state;
}
