/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef float f32;
s32 func_80050270(s32 arg0, f32 arg1) {
    return (s32) ((f32) arg0 * (arg1 / 1000.0f)) & ~7;
}
