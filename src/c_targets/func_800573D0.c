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

extern s32 func_800501D4(s32, void *, s32);

s32 func_800573D0(void *dst, s32 len, Stream *s)
{
    func_800501D4(s->pos, dst, len);
    s->pos += len;
    return len;
}
