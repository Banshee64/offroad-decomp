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
    s32 base;
    s32 pos;
} Stream;

typedef struct {
    u8 unk0[0xE];
    s16 npatterns;
    s32 size;
} Song;

typedef struct {
    Song *song;
    s32 *patterns;
    u8 *base;
} SongData;

typedef struct {
    u16 count;
    u8 compression;
    u8 unk3;
    s32 size;
    s32 offset;
    SongData *tracks;
} Slot;

typedef struct {
    u8 unk0[0x20];
    Slot *slots;
} Bank;

typedef struct {
    u8 unk0[0xC];
    Bank *bank;
} Player;

extern u32 D_80084B18;
extern Player *D_8008DF30;
extern s32 D_8008DF34;
extern Stream *D_8008DF48;
extern s32 D_8008DF4C;
extern s32 D_8008DF50;
extern s32 func_80057184(u8, s32, s32, void *, s32);
extern s32 func_800573D0(void *, s32, Stream *);
extern s32 func_80057424(Stream *, s32, s32);
extern void func_8005B570(s32);
extern s32 func_8005B5CC(void);
extern s32 func_8005B5F8(void);
extern void func_8005B668(void);

/* Load bank slot `index` into `dest` and relocate its song tables.
   Returns the number of bytes used. */
s32 func_8005B6BC(s32 index, u8 *dest)
{
    s32 i;
    s32 count;
    s32 size;
    s32 read;
    u8 *start;
    u8 *data;
    s32 offset;
    Slot *slot;

    start = dest;
    if (D_8008DF50 != 0) {
        if (func_8005B5CC() == 0) {
            return 0;
        }
        slot = &D_8008DF30->bank->slots[index];
        count = slot->count;
        if (D_80084B18 < slot->count) {
            return 0;
        }
        offset = slot->offset + D_8008DF4C;
        slot->tracks = (SongData *)dest;
        dest += slot->count * 12;
        dest += (s32)dest & 1;
        dest += (s32)dest & 2;
        dest += (s32)dest & 4;
        data = dest;
        dest += slot->size;
        if (slot->compression == 0) {
            if (func_8005B5F8() == 0) {
                func_8005B570(1);
                return 0;
            }
            if (func_80057424(D_8008DF48, offset, 0) != 0) {
                func_8005B570(3);
                return 0;
            }
            size = slot->size;
            read = func_800573D0(data, size, D_8008DF48);
            if (size != read) {
                func_8005B570(2);
                return 0;
            }
            func_8005B668();
        } else if (func_80057184(slot->compression, D_8008DF34, offset, data, slot->size) < 0) {
            return 0;
        }
        for (i = 0; i < count; i++) {
            slot->tracks[i].song = (Song *)data;
            data += 0x14;
            slot->tracks[i].patterns = (s32 *)data;
            data += slot->tracks[i].song->npatterns * 4;
            slot->tracks[i].base = data;
            data += slot->tracks[i].song->size;
        }
    }
    return dest - start;
}
