/* NONMATCHING draft (IDO 5.3 -O2), func_80056BD0 range (stream start).
 * 2026-10-27 (pass 41): masked 47 -> 38 lines (sbs.py, registers masked),
 * frame layout now identical to retail. The nested call result is a named
 * local (`tempo = func_8005728C();`, declared between started and n): the
 * nested call otherwise costs a compiler spill temp, so retail's n at 68 and
 * i at 64 come out only with the extra local. p is computed before the
 * nslots store (retail loads D_80084AB4 before `sh nslots`).
 * Left: `size` is register-allocated here (a3, saved/reloaded around calls)
 * where retail keeps it in its arg slot (t0 reloads after calls only).
 * Probes: removing any one loop use of size, or adding one call in the loop,
 * flips it to retail's memory pattern; moving one use from an arm to the
 * common path also flips it. So retail's uopt saw slightly less register
 * benefit; declaration order, size types (s32/u32/int), arm nesting,
 * continue vs wrap, IDO 7.1 and -Olimit do not change it. Also left: j and
 * the &D_80084AA0 base swap s3/s4, and the nc arm loads len before AA0. */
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
    u32 looping : 1;
    u32 b26 : 1;
    u32 next : 1;
    u32 b24 : 1;
    u8 id;
    u8 channel;
    u8 kind;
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
    s16 unk16;
    s16 npatterns;
    s16 nslots;
    s32 unk1C;
    s32 unk20;
    s32 unk24;
    s32 unk28;
    s32 unk2C;
    u8 *base;
    u8 *cmd;
    s32 *slots;
    u8 **stackbase;
    u8 **stack;
    u8 unk44[4];
    s32 unk48;
    s32 size;
} Track;

typedef struct {
    u8 unk0[4];
    u8 nchannels;
    u8 ntracks;
    u8 unk6[0x12];
    Channel *channels;
    Track *tracks;
} Player;

extern s32 D_80084AA0;
extern s32 D_80084AA4;
extern s32 D_80084AA8;
extern s32 D_80084AAC;
extern s32 D_80084AB0;
extern s32 D_80084AB4;
extern s32 D_80084AB8;
extern u8 D_80084B0B;
extern Player *D_8008B67C;
extern s32 func_80051358(void);
extern s32 func_800571DC(s32);
extern void func_800571E8(s32);
extern void func_8005720C(void);
extern void func_8005724C(void);
extern s16 func_8005728C(void);
extern s32 func_80057294(s16, s16, s16);
extern u8 *func_80057E30();

void func_80056BD0(void)
{
    if (D_80084AB0 != 0) {
        if (D_80084AB4 != 0) {
            func_800571E8(D_80084AB4);
            D_80084AB4 = 0;
        }
        D_80084AB0 = 0;
    }
}

s32 func_80056C20(void)
{
    return D_80084AB4;
}

s32 func_80056C30(void)
{
    return D_80084AB8;
}

void func_80056C40(s32 nslots, s32 na, s32 nb, s32 nc)
{
    D_80084AA0 = nslots;
    D_80084AA4 = na;
    D_80084AA8 = nb;
    D_80084AAC = nc;
}

/* Start a stream channel: every free track becomes a stream voice. */
s32 func_80056C64(s32 heap, s32 size, s32 len)
{
    u8 i;
    u8 j;
    u8 idx;
    u8 na;
    u8 nb;
    u8 nc;
    s32 k;
    Channel *ch;
    Track *t;
    s32 *p;
    u8 *ids;
    u8 *base;
    s32 started;
    s16 tempo;
    s32 n;

    if (func_80051358() == 0) {
        return 0;
    }
    na = 0;
    nb = 0;
    nc = 0;
    started = 0;
    if (heap == 0) {
        D_80084AB0 = 1;
        D_80084AB4 = func_800571DC(len);
        if (D_80084AB4 == 0) {
            return 0;
        }
    } else {
        D_80084AB0 = 0;
        D_80084AB4 = heap;
    }
    D_80084AB8 = len;
    func_8005720C();
    n = D_80084B0B;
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
    ids = ch->tracks;
    for (j = 0; j < n; j++) {
        if ((D_8008B67C->tracks + j)->active) {
            continue;
        }
        t = D_8008B67C->tracks + j;
        if (na < D_80084AA4) {
            t->kind = 0;
            t->type = 1;
            idx = na;
            na++;
            t->size = size - D_80084AA0 * 4;
            started = 1;
        } else if (nb < D_80084AA8) {
            idx = nb + D_80084AA4;
            nb++;
            t->kind = 1;
            t->type = 1;
            t->size = size - D_80084AA0 * 4;
            started = 1;
        } else if (nc < D_80084AAC) {
            idx = nc + D_80084AA4 + D_80084AA8;
            nc++;
            t->kind = 2;
            t->type = 1;
            t->size = len - (D_80084AA4 + D_80084AA8) * size - D_80084AA0 * 4;
            started = 1;
        } else {
            break;
        }
        ids[idx] = j;
        t->channel = i;
        t->unk4 = 0;
        t->unkD = 0x7F;
        t->unk6 = 0;
        t->unkE = 0x40;
        t->unk11 = 0;
        t->unk14 = 0x78;
        t->unk16 = 0x78;
        tempo = func_8005728C();
        t->unk1C = func_80057294(tempo, t->unk14, t->unk16);
        t->unk20 = 0;
        t->unk28 = 0;
        t->npatterns = 0;
        t->unk48 = 2;
        t->stack = t->stackbase;
        p = (s32 *)(idx * size + D_80084AB4);
        t->nslots = D_80084AA0;
        t->slots = p;
        for (k = 0; k < t->nslots; k++) {
            *p++ = 0;
        }
        t->base = base = (u8 *)(idx * size + D_80084AB4 + D_80084AA0 * 4);
        base[0] = 0;
        base[1] = 0x22;
        t->cmd = func_80057E30(t->base, &t->delta);
        t->muted = 0;
        t->b29 = 1;
        t->b28 = 1;
        t->active = 1;
        t->looping = 0;
        t->b26 = 0;
        t->next = 0;
        t->mask = 0;
        t->b24 = 1;
        ch->ntracks++;
        D_8008B67C->ntracks++;
    }
    if (started) {
        ch->looping = 1;
        ch->id = -1;
        ch->handle = 0;
        ch->mode = 0;
        ch->volume = 0x80;
        ch->pan = 0x40;
        ch->active = 1;
        D_8008B67C->nchannels++;
    }
    func_8005724C();
    if (started) {
        return i + 1;
    }
    return 0;
}
