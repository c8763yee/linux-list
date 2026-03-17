#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "list.h"

#include "common.h"

#define NR_LIST_ITEM 1000000

typedef struct list_item {
    uint32_t i;
    struct list_head list;
} list_item_t;

int main(void)
{
    struct list_head head;
    struct list_head *node = NULL;
    list_item_t *item = NULL;

    uint32_t i = 0;
    INIT_LIST_HEAD(&head);

    for (size_t i = 1; i <= NR_LIST_ITEM; i++) {
        item = (list_item_t *) malloc(sizeof(list_item_t));
        assert(item);
        list_add_tail(&item->list, &head);
    }

    list_shuffle(&head, NR_LIST_ITEM);

    list_for_each_entry (item, &head, list) {
        item->i = ++i;
    }


#ifdef FAST_SLOW_POINTER
    struct list_head *fast = &head;
    list_for_each (node, &head) {
        fast = fast->next->next;
        if (fast == &head || fast->next == &head)
            break;
    }

#else  // single pointer
    size_t size = 0;
    i = 0;

    list_for_each (node, &head)
        size++;

    list_for_each (node, &head) {
        if (++i == size >> 1)
            break;
    }

#endif
    return 0;
}
