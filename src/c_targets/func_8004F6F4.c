/* kmc-flags: -g */
/* kmc-rodata: 0x80087B80 20 */
#include "offroad_types.h"

extern u8 gVideoQueue[];
extern s32 func_800623F0(void *, s32 *, s32);
extern void VideoOnSpDone(void);
extern void VideoOnDpDone(void);
extern void VideoOnRetrace(void);
extern void VideoStartNextTask(void);
extern void VideoOnPreNmi(void);

/* Thread entry (started by 8004F148): block on the message queue at
   gVideoQueue and run the handler for each request code 1..5. */
void VideoEventThread(void *arg)
{
    s32 msg;

    for (;;) {
        func_800623F0(gVideoQueue, &msg, 1);
        switch (msg) {
        case 1:
            VideoOnSpDone();
            break;
        case 2:
            VideoOnDpDone();
            break;
        case 3:
            VideoOnRetrace();
            break;
        case 4:
            VideoStartNextTask();
            break;
        case 5:
            VideoOnPreNmi();
            break;
        }
    }
}
