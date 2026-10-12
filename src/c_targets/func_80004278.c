/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct ListNode80004278 {
    struct ListNode80004278 *next;
    s32 key;
} ListNode80004278;

extern ListNode80004278 *D_80105EAC; /* active list */
extern ListNode80004278 *D_8012C338; /* released list */

/* Unlink the first node with this key from D_80105EAC and push it onto
   D_8012C338; returns the node or NULL. */
ListNode80004278 *func_80004278(s32 key)
{
    ListNode80004278 *prev = 0;
    ListNode80004278 *node;

    for (node = D_80105EAC; node != 0; node = node->next) {
        if (node->key == key) {
            if (prev == 0) {
                D_80105EAC = node->next;
            } else {
                prev->next = node->next;
            }
            node->next = D_8012C338;
            D_8012C338 = node;
            break;
        }
        prev = node;
    }
    return node;
}
