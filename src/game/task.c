/* Cooperative task scheduler (0x80043C50-0x80044300).
 * One retail object: a pad word follows it. */
/* module: 0x80043C50 0x80044300 */
/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_scheduler_matching.h"

extern OffroadSchedulerItem schedulerItemPool[135];
extern OffroadSchedulerItem *activeSchedulerItemHead, *freeSchedulerItemHead;
extern OffroadSchedulerContext rootSchedulerContext;
extern int gTaskInitUnused; /* write-only: cleared here, never read */
extern void MemFill(void *, int, int);
extern void TaskSaveContext(OffroadSchedulerContext *);
extern void *gTaskGp;
extern void TaskExit(void);
extern void TaskMain(void);
extern u32 gTaskScratch[16];
extern u32 gTaskScratchFlag;
extern void TaskSwitchContext(OffroadSchedulerContext *, OffroadSchedulerContext *);
extern void TaskLoadContext(OffroadSchedulerContext *);

/* Reset the task scheduler: clear the 135-item pool (MemFill fill),
 * chain it into the free list, empty the active list, make the list head the
 * current item and save the root context. */
void TaskInit(void) {
    int i;
    activeSchedulerItemHead = 0;
    freeSchedulerItemHead = schedulerItemPool;
    MemFill(schedulerItemPool, sizeof(schedulerItemPool), 0);
    for (i = 0; i < 134; i++) {
        schedulerItemPool[i].next = &schedulerItemPool[i + 1];
    }
    gTaskInitUnused = 0;
    currentSchedulerItem = (OffroadSchedulerItem *)&activeSchedulerItemHead;
    TaskSaveContext(&rootSchedulerContext);
}

/* Take a free task item, push it on the active list and prepare it to start
 * at entry (class mask, stack and frame at the end of the item, gp). Returns
 * 0 when the pool is empty. */
void *TaskCreateRaw(OffroadSchedulerCallback entry, u32 mask) {
    OffroadSchedulerItem *item;
    if (freeSchedulerItemHead != 0) {
        item = freeSchedulerItemHead;
        freeSchedulerItemHead = item->next;
        if (activeSchedulerItemHead != 0)
            item->next = activeSchedulerItemHead;
        else
            item->next = 0;
        activeSchedulerItemHead = item;
        item->delay = 0;
        item->classMask = mask;
        item->entry = entry;
        item->context.sp = item + 1;
        item->context.fp = item + 1;
        item->context.ra = entry;
        item->context.gp = gTaskGp;
        return item;
    }
    return 0;
}

/* Take a free item and link it after the current item; null when none is
   free. TaskCreateRaw has just pushed it on the active list, so the first
   store writes item->next onto itself and the item stays at the head as
   well (as in retail; TaskCreateAfter sets the head to item->next). */
OffroadSchedulerItem *TaskCreateRawAfter(OffroadSchedulerCallback entry, u32 mask) {
    OffroadSchedulerItem *item = TaskCreateRaw(entry, mask);
    if (item == 0) return 0;
    activeSchedulerItemHead->next = item->next;
    item->next = currentSchedulerItem->next;
    currentSchedulerItem->next = item;
    return item;
}

/* Task body loop: run the current task's callback; a negative delay exits
 * the task, a positive one waits that many frames. */
void TaskMain(void) {
    for (;;) {
        currentSchedulerItem->callback();
        if (currentSchedulerItem->delay < 0)
            TaskExit();
        if (currentSchedulerItem->delay != 0) {
            TaskWait(0, currentSchedulerItem->delay);
        }
    }
}

/* Allocate a scheduler item for callback; null when none is free. */
void *TaskCreate(OffroadSchedulerCallback callback, u32 mask) {
    OffroadSchedulerItem *item = TaskCreateRaw(callback, mask);
    if (item != 0) {
        item->callback = callback;
        item->context.ra = TaskMain;
        return item;
    }
    return 0;
}

/* Take a free item, make its successor the active head and link it after the current item. */
void *TaskCreateAfter(OffroadSchedulerCallback callback, u32 mask) {
    OffroadSchedulerItem *item = TaskCreate(callback, mask);
    if (item != 0) {
        activeSchedulerItemHead = item->next;
        item->next = currentSchedulerItem->next;
        currentSchedulerItem->next = item;
        return item;
    }
    return 0;
}

/* Set the current task's next callback and its delay in frames (-1 ends the
 * task). */
void TaskSetNext(u32 callback, s32 delay) {
    currentSchedulerItem->delay = delay;
    currentSchedulerItem->callback = (OffroadSchedulerCallback)(unsigned long)callback;
}

/* Restart a raw task at entry: reset its stack and frame pointers to the end
 * of the item and run it next frame. */
void TaskRestartRaw(OffroadSchedulerItem *item, OffroadSchedulerCallback entry) {
    void *stack_top = item + 1;
    item->context.sp = stack_top;
    item->context.fp = stack_top;
    item->context.ra = entry;
    item->delay = 1;
}

/* Point a task's callback at callback and run it next frame. */
void TaskRestart(OffroadSchedulerItem *item, OffroadSchedulerCallback callback) {
    item->callback = callback;
    item->delay = 1;
}

/* Run one scheduler pass: for each active task whose delay counts down to 0,
 * clear gTaskScratchFlag and the 16 scratch words and switch to its context; the
 * task switches back when it waits or ends. */
void TaskRunAll(void) {
    int i;

    currentSchedulerItem = (OffroadSchedulerItem *)&activeSchedulerItemHead;
    while (currentSchedulerItem->next != 0) {
        currentSchedulerItem = currentSchedulerItem->next;
        if (--currentSchedulerItem->delay <= 0) {
            currentSchedulerItem->delay = 0;
            gTaskScratchFlag = 0;
            for (i = 15; i >= 0; i--)
                gTaskScratch[i] = 0;
            TaskSwitchContext(&currentSchedulerItem->context, &rootSchedulerContext);
        }
    }
    currentSchedulerItem = 0;
}

/* Suspend the current task for delay frames and switch back to the
 * scheduler. */
void TaskWait(s32 unused, s32 delay) {
    currentSchedulerItem->delay = delay;
    TaskSwitchContext(&rootSchedulerContext, &currentSchedulerItem->context);
}

/* End the current task: unlink it from the active list, return it to the
 * free list and resume the scheduler's root context. */
void TaskExit(void) {
    OffroadSchedulerItem *cursor = (OffroadSchedulerItem *)&activeSchedulerItemHead;
    OffroadSchedulerItem *previous = cursor;
    OffroadSchedulerItem *item = currentSchedulerItem;
    while (cursor->next != 0) {
        cursor = cursor->next;
        if (cursor == item) {
            previous->next = cursor->next;
            cursor->next = freeSchedulerItemHead;
            freeSchedulerItemHead = cursor;
            currentSchedulerItem = previous;
            TaskLoadContext(&rootSchedulerContext);
        }
        previous = cursor;
    }
}

/* Kill another task: unlink item from the active list and free it (ignored
 * for 0 or the current task). */
void TaskKill(void *item) {
    OffroadSchedulerItem *cursor;
    OffroadSchedulerItem *next;
    if (item != 0 && item != currentSchedulerItem) {
        cursor = (OffroadSchedulerItem *)&activeSchedulerItemHead;
        while (cursor->next != 0) {
            next = cursor->next;
            if (item == next) {
                cursor->next = next->next;
                next->next = freeSchedulerItemHead;
                freeSchedulerItemHead = next;
                break;
            }
            cursor = next;
        }
    }
}

/* Kill every task other than the current one whose class mask matches value
 * under mask. */
void TaskKillClass(u32 value, u32 mask) {
    OffroadSchedulerItem *cursor = (OffroadSchedulerItem *)&activeSchedulerItemHead;
    OffroadSchedulerItem *previous;
    value &= mask;
    while (cursor->next != 0) {
        previous = cursor;
        cursor = cursor->next;
        if (value == (cursor->classMask & mask) && cursor != currentSchedulerItem) {
            previous->next = cursor->next;
            cursor->next = freeSchedulerItemHead;
            freeSchedulerItemHead = cursor;
            cursor = previous;
        }
    }
}

/* First task other than the current one whose class mask matches value under
 * mask, or 0. */
OffroadSchedulerItem *TaskFindClass(u32 value, u32 mask) {
    OffroadSchedulerItem *cursor = (OffroadSchedulerItem *)&activeSchedulerItemHead;
    value &= mask;
    while (cursor->next != 0) {
        cursor = cursor->next;
        if (value == (cursor->classMask & mask) && cursor != currentSchedulerItem)
            return cursor;
    }
    return 0;
}

/* First task other than the current one whose class mask matches value under
 * mask and for which predicate returns 1, or 0. */
OffroadSchedulerItem *TaskFindClassIf(u32 value, u32 mask, OffroadSchedulerPredicate predicate) {
    OffroadSchedulerItem *cursor = (OffroadSchedulerItem *)&activeSchedulerItemHead;
    value &= mask;
    while (cursor->next != 0) {
        cursor = cursor->next;
        if (value == (cursor->classMask & mask) && cursor != currentSchedulerItem &&
            predicate(cursor) == 1) {
            return cursor;
        }
    }
    return 0;
}

/* First active task started at entry, or 0. */
void *TaskFind(void *entry) {
    OffroadSchedulerItem **link;
    OffroadSchedulerItem *item;

    link = &activeSchedulerItemHead;
    while (*link != 0) {
        item = *link;
        if (entry == (void *)item->entry) {
            return item;
        }
        link = &item->next;
    }

    return 0;
}

/* First active task started at entry for which predicate returns 1, or 0. */
OffroadSchedulerItem *TaskFindIf(
    OffroadSchedulerCallback entry, OffroadSchedulerPredicate predicate
) {
    OffroadSchedulerItem *cursor = (OffroadSchedulerItem *)&activeSchedulerItemHead;
    while (cursor->next != 0) {
        cursor = cursor->next;
        if (entry == cursor->entry && predicate(cursor) == 1) {
            return cursor;
        }
    }
    return 0;
}
