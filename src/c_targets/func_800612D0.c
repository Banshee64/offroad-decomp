#include "offroad_names.h"
/* __osPiCreateAccessQueue and __osPiGetAccess (libultra piacs.c). Retail
   inlines the create call into the get function (fresh address loads for each
   call), so both share one source range. */
typedef struct {
    void *head;
    void *tail;
    int valid_count;
    int first;
    int message_count;
    void *buffer;
} SemanticPiQueue;
extern int D_80085AA0;
extern SemanticPiQueue __osPiAccessQueue;
extern void *D_80090390;
extern void func_80061EF0(SemanticPiQueue *queue, void *buffer, int count);
extern int osSendMesg(SemanticPiQueue *queue, void *message, int flags);
extern int func_800623F0(SemanticPiQueue *queue, void **message, int flags);
__inline__ void func_800612D0(void) {
    D_80085AA0 = 1;
    func_80061EF0(&__osPiAccessQueue, &D_80090390, 1);
    osSendMesg(&__osPiAccessQueue, 0, 0);
}
void func_80061324(void) {
    void *message;
    if (!D_80085AA0) {
        func_800612D0();
    }
    func_800623F0(&__osPiAccessQueue, &message, 1);
}
