/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef float f32;
extern s32 (*D_8008B6C4)(u8, s32, s32, s32, s32);

s32 func_80057184(u8 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4)
{
    if (D_8008B6C4 != 0) {
        return D_8008B6C4(arg0, arg1, arg2, arg3, arg4);
    }
    return -1;
}
