/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef float f32;
extern s32 D_80084A58;
extern s32 D_80084A5C;
extern s32 D_80084A60;
extern s32 D_80084A64;
extern s32 D_8008B518[3];
extern s32 func_80050A78(s32, s32 *);

s32 func_800509CC(void)
{
    s32 result;

    if (D_80084A64 == 0) {
        return 0;
    }
    result = func_80050A78(D_8008B518[D_80084A5C], &D_80084A5C);
    D_80084A60 = D_8008B518[D_80084A5C];
    if (++D_80084A5C == 3) {
        D_80084A5C = 0;
    }
    if (result != 0) {
        D_80084A58 ^= 1;
    }
    return result;
}
