#ifndef BDECODE_H
#define BDECODE_H

#include <inttypes.h>
#include <string.h>

#include "vec.h"

enum bencoded_type {
    BENCODED_DICT = 1 << 0,
    BENCODED_LIST = 1 << 1,
    BENCODED_STRING = 1 << 2,
    BENCODED_NUMBER = 1 << 3,
    // we only print top-level objects
    BENCODED_TOPLEVEL = 1 << 4,
};

#define BDECODED_KIND(x) ((x) & (~BENCODED_TOPLEVEL))

struct bdecoded {
    union {
        int64_t number;
        struct {
            const char *start;
            size_t len;
        } string;
        struct vec list;
        // XXX every even index is a key, every odd index is a value
        struct vec dictionary;
    } u;
    enum bencoded_type kind;
};

struct bdecoded_pool {
    struct bdecoded *data;
    size_t elems, capacity;
};

int bdecode(const char *restrict bencoded, const size_t bencoded_len, struct bdecoded_pool *out);
void print_bdecoded(const struct bdecoded_pool *pool, const size_t i, const unsigned depth);

#endif
