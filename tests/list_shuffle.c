#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "list.h"

#include "common.h"

#define NR_LIST_ITEM 1000000
#define alignment(x, num) (((x) + num) & (-num))
static int tolerate = 3;
int main(void)
{
    int i;
    struct list_head head;
    struct listitem *item = NULL, *prev = NULL;

    struct listitem *tmp = NULL;
    INIT_LIST_HEAD(&head);

    for (i = 0; i < NR_LIST_ITEM; i++) { /* NR_LIST can be 10^4, 10^6, 10^8 */
        item = malloc(sizeof(struct listitem));
        assert(item);
        item->i = i;
        list_add_tail(&item->list, &head);
    }
    i = 0;


    list_shuffle(&head, NR_LIST_ITEM);
    list_for_each_entry_safe (item, tmp, &head, list) {
        intptr_t diff = (intptr_t) item - (intptr_t) prev;

#ifdef DEBUG_PRINT
        printf("diff(0x%lx, 0x%lx) = %ld\n", (uintptr_t) prev, (uintptr_t) item,
               prev == NULL ? 0 : diff);
#endif
        if (diff == alignment(sizeof(struct listitem), 16)) {
            fprintf(stderr,
                    "Contiguous memory detected. remain %d time toleration\n",
                    --tolerate);
        }
        assert(prev == NULL || tolerate > 0);
        prev = item;

        list_del(&item->list);
        free(item);
    }
    return 0;
}
