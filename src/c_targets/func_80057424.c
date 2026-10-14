/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef float f32;
typedef struct {
    s32 base;
    s32 pos;
} Stream;

s32 func_80057424(Stream *s, s32 offset, s32 whence)
{
    if (whence == 0) {
        s->pos = s->base + offset;
    } else if (whence == 1) {
        s->pos += offset;
    }
    return 0;
}

s32 func_80057460(Stream *s)
{
    return s->pos;
}
