#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "list.h"

#include "common.h"

#define NR_LIST_ITEM 1000000000

int main(void)
{
    int i;
    struct list_head head;
    struct listitem *item = NULL, *temp = NULL;
    INIT_LIST_HEAD(&head);

    for (i = 0; i < NR_LIST_ITEM; i++) {
        item = (struct listitem *) malloc(sizeof(struct listitem));
        assert(item);
        item->i = get_unsigned16();
        list_add_tail(&item->list, &head);
    }

    i = 0;


    list_for_each_entry_safe (item, temp, &head, list) {
        list_del(&item->list);
        free(item);
    }
    return 0;
}