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

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <errno.h>
#include <tgmath.h>

#include "bdecode.h"
#include "vec.h"
#include "filter.h"

void filter_pool_init(struct filter_pool *pool)
{
    pool->len = 0;
    pool->capacity = 10;
    pool->filters = calloc(pool->capacity, sizeof(struct filter));
}

static void filter_pool_push(struct filter_pool *pool, enum filter_kind kind, void *arg)
{
    if (pool->len == pool->capacity) {
        pool->capacity *= 2;
        pool->filters = realloc(pool->filters, pool->capacity * sizeof(struct filter));
    }

    pool->filters[pool->len].arg = arg;
    pool->filters[pool->len].kind = kind;
    pool->len++;
}

int filter_string_parse(struct filter_pool *pool, const char *filter_string)
{
    const size_t filter_string_len = strlen(filter_string);
    size_t i = 0, num_arg;
    char *str_arg;
    while (i < filter_string_len) {
        switch(filter_string[i]) {
            case '.':
                filter_pool_push(pool, FILTER_IDENTITY, NULL);
                i++;
                break;
            case '[':
                if (i + 1 < filter_string_len) {
                    switch (filter_string[i + 1]) {
                        case ']':
                            filter_pool_push(pool, FILTER_LIST_ITERATOR, NULL);
                            i += 2;
                            break;
                        case '0':
                            /* fallthrough */
                        case '1':
                            /* fallthrough */
                        case '2':
                            /* fallthrough */
                        case '3':
                            /* fallthrough */
                        case '4':
                            /* fallthrough */
                        case '5':
                            /* fallthrough */
                        case '6':
                            /* fallthrough */
                        case '7':
                            /* fallthrough */
                        case '8':
                            /* fallthrough */
                        case '9': {
                            //printf("FILTER_INDEX processing\n");
                            errno = 0;
                            int64_t val = strtoll(&filter_string[i + 1], NULL, 10);
                            if (errno) {
                                fprintf(stderr, "Illegal index in filter string\n");
                                return -1;
                            }
                            //printf("val=%ld\n", val);
                            filter_pool_push(pool, FILTER_INDEX, (void *)val);
                            while (i < filter_string_len && filter_string[i] != ']')
                                i++;
                            if (filter_string[i] != ']') {
                                fprintf(stderr, "Unclosed bracket at the end of the filter string: %s\n", filter_string);
                                return -1;
                            }
                            i++;
                            break;
                        }
                    }
                } else {
                    fprintf(stderr, "Unclosed bracket at the end of the filter string: %s\n", filter_string);
                    return -1;
                }
                break;
            case '"': {
                //printf("FILTER_KEY processing\n");
                size_t keylen = i + 1;
                bool escaped = false;
                while (keylen < filter_string_len && !escaped && filter_string[keylen] != '"') {
                    // sets escaped to true if we aren't already escaped and
                    // the current character is a backslash, otherwise,
                    // set it to false
                    escaped = !escaped && filter_string[keylen] == '\\';

                    keylen++;
                }
                keylen--; // step back a character
                keylen -= i;
                char *key = calloc(keylen + 1, 1);
                memcpy(key, &filter_string[i + 1], keylen);
                filter_pool_push(pool, FILTER_KEY, key);
                i += keylen + 2;
                break;
            }
            case ' ':
            case '\t':
            case '\n':
                i++;
                break;
            default:
                fprintf(stderr, "Illegal character in filter string: %c\n", filter_string[i]);
                i++;
                break;
        }
    }

    if (pool->len < 1 || FILTER_KIND(pool->filters[0].kind) != FILTER_IDENTITY) {
        fprintf(stderr, "Illegal filter string: %s\n", filter_string);
        return -1;
    }

    return 0;
}

static void print_filter_chain(struct filter_pool *filter_chain)
{
    printf("FILTER CHAIN\n");
    for (size_t i = 0; i < filter_chain->len; i++) {
        struct filter *f = &filter_chain->filters[i];
        switch (FILTER_KIND(f->kind)) {
            case FILTER_IDENTITY:
                printf("\tFILTER_IDENTITY\n");
                break;
            case FILTER_KEY:
                printf("\tFILTER_KEY\t%s\n", (const char *)f->arg);
                break;
            case FILTER_INDEX:
                printf("\tFILTER_INDEX\t%ld\n", (int64_t)f->arg);
                break;
            default:
                printf("\tUNIMPLEMENTED\n");
                break;
        }
    }
}

// TODO make sure filter chain starts with FILTER_IDENTITY, and enforce syntax
void filter_run(struct filter_pool *filter_chain, struct bdecoded_pool *bdecoded)
{
    //print_filter_chain(filter_chain);

    // this stores indices of `bdecoded->data`
    struct vec stack = {
        .capacity = 100,
        .len = 0,
        .elems = NULL,
    };
    vec_init(&stack);
    for (size_t i = 0; i < bdecoded->elems; i++)
        if (bdecoded->data[i].kind & BENCODED_TOPLEVEL) {
            //printf("pushin toplevel\n");
            vec_push(&stack, i);
        }
    if (stack.len == 0) {
        fprintf(stderr, "No data to run the filter chain on\n");
        return;
    }

    // this stores indices of `stack.elems` array, to mark the beginnings
    // of each filter's stack
    struct vec stack_frames = {
        .capacity = 100,
        .len = 0,
        .elems = NULL,
    };
    vec_init(&stack_frames);
    vec_push(&stack_frames, 0);

    for (size_t i = 0; i < filter_chain->len; i++) {
        struct filter *f = &filter_chain->filters[i];
        size_t stack_frame_start = stack.len;
        size_t prev_frame_start = 0;
        if (stack_frames.len > 0) {
            prev_frame_start = stack_frames.elems[stack_frames.len - 1];
        }
        switch (FILTER_KIND(f->kind)) {
            case FILTER_IDENTITY:
                break;
            case FILTER_LIST_ITERATOR:
                vec_push(&stack_frames, stack_frame_start);
                break;
            case FILTER_KEY: {
                vec_push(&stack_frames, stack_frame_start);
                const char *key = f->arg;
                const size_t keylen = strlen(f->arg);
                bool found_key = false;

                for (size_t j = prev_frame_start; j < stack_frame_start; j++) {
                    struct bdecoded *b = &bdecoded->data[stack.elems[j]];
                    if (BDECODED_KIND(b->kind) != BENCODED_DICT)
                        continue;
                    for (size_t k = 0; k < b->u.dictionary.len; k += 2) {
                        struct bdecoded *e = &bdecoded->data[b->u.dictionary.elems[k]];
                        if (BDECODED_KIND(e->kind) == BENCODED_STRING &&
                            e->u.string.len == keylen &&
                            memcmp(e->u.string.start, key, keylen) == 0) {
                            //printf("pushin key\n");
                            vec_push(&stack, b->u.dictionary.elems[k + 1]);
                            //print_bdecoded(bdecoded, b->u.dictionary.elems[k + 1]);
                            break;
                        }
                    }
                }
                break;
            }
            case FILTER_INDEX: {
                vec_push(&stack_frames, stack_frame_start);
                int64_t idx = (int64_t)f->arg;

                for (size_t j = prev_frame_start; j < stack_frame_start; j++) {
                    struct bdecoded *b = &bdecoded->data[stack.elems[j]];
                    if (BDECODED_KIND(b->kind) != BENCODED_LIST)
                        continue;
                    if (idx < 0 && b->u.list.len > abs(idx)) {
                        //printf("pushin' negative\n");
                        size_t len = b->u.list.len;
                        vec_push(&stack, b->u.list.elems[len + idx]);
                    } else if (idx < b->u.list.len) {
                        //printf("pushin' positive\n");
                        vec_push(&stack, b->u.list.elems[idx]);
                    }
                }
                break;
            }
        }
    }

    for (size_t i = stack_frames.elems[stack_frames.len - 1]; i < stack.len; i++) {
        print_bdecoded(bdecoded, stack.elems[i], 0);
    }
}
