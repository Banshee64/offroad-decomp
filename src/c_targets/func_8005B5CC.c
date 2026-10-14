/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef float f32;
extern s32 D_8008DF38;

s32 func_8005B5CC(s32 arg0) {
    if ((arg0 < 0) || (arg0 >= D_8008DF38)) {
        return 0;
    }
    return 1;
}
