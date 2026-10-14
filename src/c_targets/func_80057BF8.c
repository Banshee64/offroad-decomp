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
extern volatile s32 D_80084B7C;
extern s32 D_80084B80;
extern u8 *D_80084B84;
extern u8 D_8008B8D0[];
extern void func_80057B70(u8 *, void *, s32);

/* Append a command argument to the queue; drop the command on overflow. */
void func_80057BF8(void *data, s32 len)
{
    if (D_80084B80 == 0) {
        if (D_8008B8D0 - D_80084B84 + 0x2000 >= len) {
            func_80057B70(D_80084B84, data, len);
            D_80084B84 += len;
        } else {
            if (D_80084B7C > 0) {
                D_80084B7C--;
            }
            D_80084B80 = 1;
        }
    }
}
