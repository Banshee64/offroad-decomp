/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef float f32;
extern s32 D_8008B690;

void func_80056108(void *arg0, s32 arg1, void (*arg2)())
{
    s32 *saved;

    saved = *(s32 **)((u8 *)arg0 + 0x34);
    *(s32 **)((u8 *)arg0 + 0x34) = &D_8008B690;
    arg2(arg0, arg1);
    *(s32 **)((u8 *)arg0 + 0x34) = saved;
}
