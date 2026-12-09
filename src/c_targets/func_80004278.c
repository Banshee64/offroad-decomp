/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct ListNode80004278 {
    struct ListNode80004278 *next;
    s32 key;
} ListNode80004278;

extern ListNode80004278 *gAnimActiveList; /* active list */
extern ListNode80004278 *gAnimFreeList; /* released list */

/* Unlink the first node with this key from gAnimActiveList and push it onto
   gAnimFreeList; returns the node or NULL. */
ListNode80004278 *AnimStop(s32 key)
{
    ListNode80004278 *prev = 0;
    ListNode80004278 *node;

    for (node = gAnimActiveList; node != 0; node = node->next) {
        if (node->key == key) {
            if (prev == 0) {
                gAnimActiveList = node->next;
            } else {
                prev->next = node->next;
            }
            node->next = gAnimFreeList;
            gAnimFreeList = node;
            break;
        }
        prev = node;
    }
    return node;
}
