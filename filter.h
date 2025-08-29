/*
 * Copyright (c) 2025 Zsolt Vadasz <zsolt_vadasz@protonmail.com>
 *
 * This file is part of bq.
 *
 * bq is free software: you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the
 * Free Software Foundation, either version 3 of the License,
 * or (at your option) any later version.
 *
 *  bq is distributed in the hope that it will be useful, but
 *  WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
 *  or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License
 *  for more details.
 *
 *  You should have received a copy of the GNU General Public License along
 *  with bq. If not, see <https://www.gnu.org/licenses/>. 
*/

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
