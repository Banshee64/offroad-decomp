/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef float f32;
extern u8 *D_8008DAD0;
extern void func_80057B70(void *, void *, s32);

void func_80057CA4(void *dst, s32 len)
{
    func_80057B70(dst, D_8008DAD0, len);
    D_8008DAD0 += len;
}
