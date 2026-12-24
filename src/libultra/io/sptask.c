/* libultra: osSpTaskLoad, osSpTaskStartGo. One retail object (sptask.o in the SDK archive). */
/* module: 0x8005D880 0x8005DAC0 */
#include "offroad_types.h"
#include "offroad_os.h"
#include "offroad_audio.h"
#include "offroad_names.h"

extern OSTask tmp_task;
extern void bcopy(void *source, void *destination, s32 size);
extern s32 __osSpSetPc(u32 pc);
extern s32 __osSpRawStartDma(s32 direction, u32 sp_address, void *dram_address,
                          u32 size);
extern s32 __osSpDeviceBusy(void);

/* _VirtualToPhysicalTask: copy the task to tmp_task and turn its non-null
 * pointers into physical addresses. */
static __inline__ OSTask *physical_task(OSTask *input)
{
    OSTask *task;

    task = &tmp_task;
    bcopy(input, task, 0x40);
    if (task->t.ucode != 0)
        task->t.ucode = (void *)osVirtualToPhysical(task->t.ucode);
    if (task->t.ucode_data != 0)
        task->t.ucode_data = (void *)osVirtualToPhysical(task->t.ucode_data);
    if (task->t.dram_stack != 0)
        task->t.dram_stack = (void *)osVirtualToPhysical(task->t.dram_stack);
    if (task->t.output_buff != 0)
        task->t.output_buff = (void *)osVirtualToPhysical(task->t.output_buff);
    if (task->t.output_buff_size != 0)
        task->t.output_buff_size =
            (void *)osVirtualToPhysical(task->t.output_buff_size);
    if (task->t.data_ptr != 0)
        task->t.data_ptr = (void *)osVirtualToPhysical(task->t.data_ptr);
    if (task->t.yield_data_ptr != 0)
        task->t.yield_data_ptr =
            (void *)osVirtualToPhysical(task->t.yield_data_ptr);
    return task;
}

/* osSpTaskLoad: prepare a task's physical descriptor and upload its boot code. */
void osSpTaskLoad(OSTask *input)
{
    OSTask *task;

    task = physical_task(input);
    if (task->t.flags & 1) {
        task->t.ucode_data = task->t.yield_data_ptr;
        task->t.ucode_data_size = task->t.yield_data_size;
        input->t.flags &= ~1;
        if (task->t.flags & 4)
            task->t.ucode = *(void **)((u32)input->t.yield_data_ptr + 0xbfc | 0xa0000000);
    }
    osWritebackDCache(task, 0x40);
    __osSpSetStatus(0x2b00);
    while (__osSpSetPc(0x04001000) == -1)
        ;
    while (__osSpRawStartDma(1, 0x04000fc0, task, 0x40) == -1)
        ;
    while (__osSpDeviceBusy() != 0)
        ;
    while (__osSpRawStartDma(1, 0x04001000, task->t.ucode_boot,
                           task->t.ucode_boot_size) == -1)
        ;
}

extern int __osSpDeviceBusy(void);

/* osSpTaskStartGo: wait for SP readiness, then clear halt/broke/signals. */
void osSpTaskStartGo(void *task)
{
    while (__osSpDeviceBusy()) {
    }
    __osSpSetStatus(0x125);
}
