#include "offroad_scheduler_matching.h"
#ifdef OFFROAD_HOST_TEST
#define TASK_REG(type, name, reg) type name
#else
#define TASK_REG(type, name, reg) register type name __asm__(reg)
#endif
extern u32 D_80105EB0[][5], D_800971A8[][2];
extern s32 D_8012C220;
extern u8 D_80069D70[], D_80069CA0[], D_800849E0[];
extern volatile u32 D_80084A14, D_80084A38, D_80084A34, D_80084A3C;

void func_8004FEC4(s32 index)
{
    TASK_REG(u32 *, commands, "$3") = (u32 *)(unsigned long)D_80105EB0[index][0];
    TASK_REG(u32, command, "$4") = 0xBC000406;
    s32 current = D_8012C220;
    u32 command2 = 0xBC000806;
    TASK_REG(u32, image, "$2");
    TASK_REG(s32, other, "$4");
    TASK_REG(u32, length, "$3");
    commands[0] = command;
    image = D_800971A8[current][0];
    other = D_8012C220;
    commands[1] = image - 0x80000000U;
    commands += 2;
    other ^= 1;
    commands[0] = command2;
    commands[1] = D_800971A8[other][0] - 0x80000000U;
    __asm__ volatile("" : : : "memory");
    D_80084A14 = (u32)(unsigned long)D_80069D70 - (u32)(unsigned long)D_80069CA0;
    __asm__ volatile("" : : : "memory");
    D_80084A38 = D_80105EB0[index][0];
    __asm__ volatile("" : : : "memory");
    length = D_80105EB0[index][2];
    __asm__("" : "=r"(length) : "0"(length));
    D_80084A34 = (u32)(unsigned long)D_800849E0;
    D_80084A3C = length;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

void func_8004FF9C(void) {}
#undef TASK_REG
