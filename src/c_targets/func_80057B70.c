/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef float f32;
void func_80057B70(u8 *dst, u8 *src, s32 len)
{
    while (len--) {
        *dst++ = *src++;
    }
}
