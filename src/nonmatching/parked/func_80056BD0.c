/* NONMATCHING draft (IDO 5.3 -O2), func_80056BD0 range (stream start).
 * 2026-12-08 (pass 57): aligned 193/24 -> 14/0. Left: one register swap in
 * func_80056C64; retail keeps &D_80084AA0 in s3 and j in s4.
 * - `u8 n` (as matched 8005221C) gives retail's lbu/blez/sw of the count.
 * - `base` is computed once, stored as slots and walked through p. That
 *   leaves `size` in its argument slot (t0 reloads) as in retail.
 * - stack before unk48 and id before looping fix the temp numbering.
 * Probes (wrong semantics): one D_80084AA0 read more, or one j use less,
 * gives retail's order. About 22,000 hand variants stay at 14.
 * Permuter runs before 2026-12-08 10:30 permuted the wrong function of this
 * range (base score 32800) and say nothing. A correct 1 h run (base 80,
 * 1.3M iterations) found no match: writing the flag block through a second
 * Track pointer fixes the swap but grows the frame and moves a v0 temp to v1
 * (42/34); its 1-word result stores ids[idx] = idx, which is wrong.
 * Pass 58: a wider 2 h run counting stack differences (2.9M iterations)
 * found only that same wrong form; about 180,000 more hand variants (types,
 * shared locals, wrapped loop, global definitions) stay at 14 or worse. */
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
    u8 n;
    s32 k;
    Channel *ch;
    Track *t;
    s32 *p;
    u8 *ids;
    u8 *base;
    s32 started;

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
        t->unk1C = func_80057294(func_8005728C(), t->unk14, t->unk16);
        t->unk20 = 0;
        t->unk28 = 0;
        t->npatterns = 0;
        t->stack = t->stackbase;
        t->unk48 = 2;
        base = (u8 *)(idx * size + D_80084AB4);
        t->nslots = D_80084AA0;
        t->slots = (s32 *)base;
        p = (s32 *)base;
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
        ch->id = -1;
        ch->looping = 1;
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
