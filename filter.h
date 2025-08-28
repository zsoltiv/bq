#ifndef FILTER_H
#define FILTER_H

#include <stddef.h>

#include "bdecode.h"

enum filter_kind {
    FILTER_IDENTITY = 1 << 0,
    FILTER_INDEX = 1 << 1,
    FILTER_KEY = 1 << 2,
    FILTER_LENGTH = 1 << 3,
    FILTER_KEYS = 1 << 4,
    FILTER_LIST_ITERATOR = 1 << 5,
    FILTER_CHAIN_HEAD = 1 << 31,
};

#define FILTER_KIND(x) ((x) & (~FILTER_CHAIN_HEAD))

struct filter {
    void *arg;
    enum filter_kind kind;
};

struct filter_pool {
    struct filter *filters;
    size_t len, capacity;
};

void filter_pool_init(struct filter_pool *pool);
int filter_string_parse(struct filter_pool *pool, const char *filter_string);
void filter_run(struct filter_pool *filters, struct bdecoded_pool *bdecoded);

#endif /* end of include guard FILTER_H */
