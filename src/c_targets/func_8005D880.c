#include "offroad_types.h"

typedef struct {
    u32 type;
    u32 flags;
    void *ucode_boot;
    u32 ucode_boot_size;
    void *ucode;
    u32 ucode_size;
    void *ucode_data;
    u32 ucode_data_size;
    void *dram_stack;
    u32 dram_stack_size;
    void *output_buffer;
    void *output_buffer_size;
    void *data_ptr;
    u32 data_size;
    void *yield_data_ptr;
    u32 yield_data_size;
} OffroadSpTask;

extern OffroadSpTask D_8008DF60;
extern void func_80061470(void *source, void *destination, s32 size);
extern u32 func_80062D10(u32 address);
extern void osWritebackDCache(void *address, s32 size);
extern void func_80066130(s32 status);
extern s32 func_80066140(u32 pc);
extern s32 func_80066170(s32 direction, u32 sp_address, void *dram_address,
                          u32 size);
extern s32 func_80066100(void);

static __inline__ OffroadSpTask *physical_task(OffroadSpTask *input)
{
    OffroadSpTask *task;

    task = &D_8008DF60;
    func_80061470(input, task, 0x40);
    if (task->ucode != 0)
        task->ucode = (void *)func_80062D10((u32)task->ucode);
    if (task->ucode_data != 0)
        task->ucode_data = (void *)func_80062D10((u32)task->ucode_data);
    if (task->dram_stack != 0)
        task->dram_stack = (void *)func_80062D10((u32)task->dram_stack);
    if (task->output_buffer != 0)
        task->output_buffer = (void *)func_80062D10((u32)task->output_buffer);
    if (task->output_buffer_size != 0)
        task->output_buffer_size =
            (void *)func_80062D10((u32)task->output_buffer_size);
    if (task->data_ptr != 0)
        task->data_ptr = (void *)func_80062D10((u32)task->data_ptr);
    if (task->yield_data_ptr != 0)
        task->yield_data_ptr =
            (void *)func_80062D10((u32)task->yield_data_ptr);
    return task;
}

/* osSpTaskLoad: prepare a task's physical descriptor and upload its boot code. */
void osSpTaskLoad(OffroadSpTask *input)
{
    OffroadSpTask *task;

    task = physical_task(input);
    if (task->flags & 1) {
        task->ucode_data = task->yield_data_ptr;
        task->ucode_data_size = task->yield_data_size;
        input->flags &= ~1;
        if (task->flags & 4)
            task->ucode = *(void **)((u32)input->yield_data_ptr + 0xbfc | 0xa0000000);
    }
    osWritebackDCache(task, 0x40);
    func_80066130(0x2b00);
    while (func_80066140(0x04001000) == -1)
        ;
    while (func_80066170(1, 0x04000fc0, task, 0x40) == -1)
        ;
    while (func_80066100() != 0)
        ;
    while (func_80066170(1, 0x04001000, task->ucode_boot,
                           task->ucode_boot_size) == -1)
        ;
}
