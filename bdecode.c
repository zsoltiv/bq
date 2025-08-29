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

#include <sys/types.h>
#include <stdio.h>
#include <stdlib.h>

#include "vec.h"
#include "bdecode.h"

static size_t bdecoded_pool_add_elem(struct bdecoded_pool *pool, enum bencoded_type kind)
{
    if (pool->elems >= pool->capacity) {
        pool->capacity *= 2;
        pool->data = realloc(pool->data, pool->capacity * sizeof(struct bdecoded));
    }
    size_t ret = pool->elems;
    pool->data[pool->elems++].kind = kind;
    return ret;
}

static void add_to_container(struct bdecoded_pool *pool, struct vec *context, size_t idx)
{
    size_t container_idx = context->elems[context->len - 1];
    switch (BDECODED_KIND(pool->data[container_idx].kind)) {
        case BENCODED_LIST:
            vec_push(&pool->data[container_idx].u.list, idx);
            break;
        case BENCODED_DICT:
            vec_push(&pool->data[container_idx].u.dictionary, idx);
            break;
        default:
            break;
    }
}

int bdecode(const char *restrict bencoded, const size_t bencoded_len, struct bdecoded_pool *out)
{
    struct vec context;
    vec_init(&context);
    size_t i = 0, object_idx;
    while (i < bencoded_len) {
        switch (bencoded[i]) {
            case 'd':
                object_idx = bdecoded_pool_add_elem(out, BENCODED_DICT);
                vec_init(&out->data[object_idx].u.dictionary);
                if (context.len > 0)
                    add_to_container(out, &context, object_idx);
                else
                    out->data[object_idx].kind |= BENCODED_TOPLEVEL;
                vec_push(&context, object_idx);
                i++;
                break;
            case 'e':
                if (context.len > 0)
                    (void) vec_pop(&context);
                i++;
                break;
            case 'i':
                object_idx = bdecoded_pool_add_elem(out, BENCODED_NUMBER);
                if (i + 1 < bencoded_len) {
                    out->data[object_idx].u.number = strtoll(&bencoded[i+1], NULL, 10);
                }
                if (context.len > 0)
                    add_to_container(out, &context, object_idx);
                else
                    out->data[object_idx].kind |= BENCODED_TOPLEVEL;
                while (i < bencoded_len && bencoded[i] != 'e')
                    i++;
                i++;
                break;
            case 'l':
                object_idx = bdecoded_pool_add_elem(out, BENCODED_LIST);
                vec_init(&out->data[object_idx].u.list);
                if (context.len > 0)
                    add_to_container(out, &context, object_idx);
                else
                    out->data[object_idx].kind |= BENCODED_TOPLEVEL;
                vec_push(&context, object_idx);
                i++;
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
            case '9':
                object_idx = bdecoded_pool_add_elem(out, BENCODED_STRING);
                out->data[object_idx].u.string.len = strtoull(&bencoded[i], NULL, 10);
                while (i < bencoded_len && bencoded[i] != ':')
                    i++;
                i++; // go to beginning of string
                out->data[object_idx].u.string.start = &bencoded[i];
                if (context.len > 0)
                    add_to_container(out, &context, object_idx);
                else
                    out->data[object_idx].kind |= BENCODED_TOPLEVEL;
                i += out->data[object_idx].u.string.len;
                break;
            default:
                fprintf(stderr, "Not supposed to happen %x\n", bencoded[i]);
                exit(1);
                break;
        }
    }

    free(context.elems);
    return 0;
}

void print_bdecoded(const struct bdecoded_pool *pool, const size_t i, const unsigned depth)
{
    // ignore BENCODED_TOPLEVEL bit
    switch (BDECODED_KIND(pool->data[i].kind)) {
        case BENCODED_NUMBER:
            printf("%"PRIi64"", pool->data[i].u.number);
            break;
        case BENCODED_STRING:
            putc('"', stdout);
            fwrite(pool->data[i].u.string.start, 1, pool->data[i].u.string.len, stdout);
            putc('"', stdout);
            break;
        case BENCODED_LIST:
            printf("[");
            for (size_t j = 0; j < pool->data[i].u.list.len; j++) {
                print_bdecoded(pool, pool->data[i].u.list.elems[j], depth + 1);
                if (j < pool->data[i].u.list.len - 1)
                    printf(", ");
            }
            printf("]");
            break;
        case BENCODED_DICT:
            printf("{");
            for (size_t j = 0; j < pool->data[i].u.dictionary.len; j++) {
                print_bdecoded(pool, pool->data[i].u.dictionary.elems[j], depth + 1);
                if (j % 2 == 0)
                    printf(": ");
                else if (j < pool->data[i].u.dictionary.len - 1) {
                    printf(", ");
                }
            }
            printf("}");
            break;
        default:
            break;
    }
}
