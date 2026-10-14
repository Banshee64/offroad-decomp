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
extern s32 D_8008DF50;
extern s32 func_8005BD78(s32);

s32 func_8005C0E0(s32 start, s32 count)
{
    s32 total = 0;
    s32 id;

    if (D_8008DF50 != 0) {
        if (count == 0) {
            return 0;
        }
        id = start;
        while (count--) {
            total += func_8005BD78(id);
            id++;
        }
    }
    return total;
}
