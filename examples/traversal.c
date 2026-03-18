#define _GNU_SOURCE
#include <assert.h>
#include <fcntl.h>
#include <linux/perf_event.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/syscall.h>
#include <unistd.h>
#include "list.h"

#include "common.h"

#define NR_LIST_ITEM 100000000
#define NR_PERF_EVENTS 4

static long perf_event_open(struct perf_event_attr *hw_event,
                            pid_t pid,
                            int cpu,
                            int group_fd,
                            unsigned long flags)
{
    return syscall(__NR_perf_event_open, hw_event, pid, cpu, group_fd, flags);
}

struct perf_event_desc {
    uint32_t type;
    uint64_t config;
    const char *name;
};

static const struct perf_event_desc perf_events[NR_PERF_EVENTS] = {
    {PERF_TYPE_HARDWARE, PERF_COUNT_HW_CACHE_REFERENCES, "cache-references"},
    {PERF_TYPE_HARDWARE, PERF_COUNT_HW_CACHE_MISSES, "cache-misses"},
    {PERF_TYPE_HARDWARE, PERF_COUNT_HW_CPU_CYCLES, "cycles"},
    {PERF_TYPE_HARDWARE, PERF_COUNT_HW_INSTRUCTIONS, "instructions"},
};

static void perf_open(int fds[NR_PERF_EVENTS])
{
    struct perf_event_attr pe;

    for (int i = 0; i < NR_PERF_EVENTS; i++) {
        memset(&pe, 0, sizeof(pe));
        pe.type = perf_events[i].type;
        pe.size = sizeof(pe);
        pe.config = perf_events[i].config;
        pe.disabled = 1;
        pe.exclude_kernel = 1;
        pe.exclude_hv = 1;

        fds[i] = perf_event_open(&pe, 0, -1, -1, 0);
        assert(fds[i] >= 0 && "perf_event_open failed");
    }
}

static void perf_start(int fds[NR_PERF_EVENTS])
{
    for (int i = 0; i < NR_PERF_EVENTS; i++) {
        ioctl(fds[i], PERF_EVENT_IOC_RESET, 0);
        ioctl(fds[i], PERF_EVENT_IOC_ENABLE, 0);
    }
}

static void perf_stop_and_report(int fds[NR_PERF_EVENTS], int size)
{
    long long counts[NR_PERF_EVENTS];

    for (int i = 0; i < NR_PERF_EVENTS; i++) {
        ioctl(fds[i], PERF_EVENT_IOC_DISABLE, 0);
        read(fds[i], &counts[i], sizeof(counts[i]));
    }

    // output csv
    // node-count,cache-references,cache-miss,cycles,instructions
    printf("%d,", size);
    for (int i = 0; i < NR_PERF_EVENTS; i++) {
        printf("%lld", counts[i]);
        printf(i == NR_PERF_EVENTS - 1 ? "\n" : ",");
    }
}

static void perf_close(int fds[NR_PERF_EVENTS])
{
    for (int i = 0; i < NR_PERF_EVENTS; i++)
        close(fds[i]);
}

typedef struct list_item {
    uint32_t i;
    struct list_head list;
} list_item_t;


void experiment(int size)
{
    struct list_head head;
    struct list_head *node = NULL;
    INIT_LIST_HEAD(&head);

    list_item_t *item = NULL, *safe = NULL;
    int i = 0;
    for (; i <= size; i++) {
        item = (list_item_t *) malloc(sizeof(list_item_t));
        assert(item);
        list_add_tail(&item->list, &head);
    }

    list_shuffle(&head, size);
    list_for_each_entry (item, &head, list) {
        item->i = rand();
    }
    int perf_fds[NR_PERF_EVENTS];
    perf_open(perf_fds);
    perf_start(perf_fds);

#ifdef FAST_SLOW_POINTER
    struct list_head *fast = &head;
    list_for_each (node, &head) {
        fast = fast->next->next;
        if (fast == &head || fast->next == &head)
            break;
    }

#else  // single pointer
    i = 0;
    int last = 0;

    list_for_each (node, &head)
        last++;

    list_for_each (node, &head) {
        if (++i == last >> 1)
            break;
    }

#endif

    perf_stop_and_report(perf_fds, size);
    perf_close(perf_fds);
    list_for_each_entry_safe (item, safe, &head, list) {
        list_del(&item->list);
        free(item);
    }
}

int main(void)
{
    // for (int size = 1; size <= NR_LIST_ITEM; size *= 10)
    experiment(100000000);
    return 0;
}
