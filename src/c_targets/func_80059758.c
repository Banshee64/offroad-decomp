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
    s32 flags;
    PendingNote items[32];
} PendingList;

typedef struct {
    u8 unk0[3];
    u8 kind;
} Event;

extern PendingList *D_80084CEC;

/* Remember a note that could not start yet. */
void func_80059758(Event *event, s16 key, s16 channel, u8 velocity, u8 pan, void *region, void *wave)
{
    if (D_80084CEC != 0 &&
        ((event->kind == 1 && (D_80084CEC->flags & 1)) || (event->kind == 0 && (D_80084CEC->flags & 2)))) {
        if (D_80084CEC->count < 32) {
            D_80084CEC->items[D_80084CEC->count].key = key;
            D_80084CEC->items[D_80084CEC->count].channel = channel;
            D_80084CEC->items[D_80084CEC->count].velocity = velocity;
            D_80084CEC->items[D_80084CEC->count].pan = pan;
            D_80084CEC->items[D_80084CEC->count].region = region;
            D_80084CEC->items[D_80084CEC->count].wave = wave;
            D_80084CEC->count++;
        }
    }
}
