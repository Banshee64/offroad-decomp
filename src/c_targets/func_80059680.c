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
    s16 key;
    s16 channel;
    u8 velocity;
    u8 pan;
    u8 unk6[2];
    void *region;
    void *wave;
} PendingNote;

typedef struct {
    s32 count;
    s32 unk4;
    PendingNote items[1];
} PendingList;

extern PendingList D_8008DC20;
extern s32 func_8005B0A8(void *, void *, void *, u8, u8);

void func_80059680(s16 key, u8 channel, void *event)
{
    s32 i;

    for (i = 0; i < D_8008DC20.count; i++) {
        if (channel == D_8008DC20.items[i].channel && key == D_8008DC20.items[i].key &&
            D_8008DC20.items[i].region != 0) {
            func_8005B0A8(event, D_8008DC20.items[i].region, D_8008DC20.items[i].wave,
                          D_8008DC20.items[i].velocity, D_8008DC20.items[i].pan);
            D_8008DC20.items[i].region = 0;
        }
    }
}
