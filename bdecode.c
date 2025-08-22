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
    switch (pool->data[container_idx].kind) {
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
        printf("doing %c\n", bencoded[i]);
        switch (bencoded[i]) {
            case 'd':
                object_idx = bdecoded_pool_add_elem(out, BENCODED_DICT);
                vec_init(&out->data[object_idx].u.dictionary);
                if (context.len > 0)
                    add_to_container(out, &context, object_idx);
                vec_push(&context, object_idx);
                i++;
                break;
            case 'e':
                printf("not quite owari da\n");
                if (vec_pop(&context) < 0) {
                    printf("owari da\n");
                }
                i++;
                break;
            case 'i':
                object_idx = bdecoded_pool_add_elem(out, BENCODED_NUMBER);
                if (i + 1 < bencoded_len) {
                    out->data[object_idx].u.number = strtoll(&bencoded[i+1], NULL, 10);
                }
                if (context.len > 0)
                    add_to_container(out, &context, object_idx);
                while (i < bencoded_len && bencoded[i] != 'e')
                    i++;
                i++;
                break;
            case 'l':
                object_idx = bdecoded_pool_add_elem(out, BENCODED_LIST);
                vec_init(&out->data[object_idx].u.list);
                if (context.len > 0)
                    add_to_container(out, &context, object_idx);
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
                i += out->data[object_idx].u.string.len;
                break;
            default:
                fprintf(stderr, "Not supposed to happen\n");
                exit(1);
                break;
        }
    }

    free(context.elems);
    return 0;
}

void print_bdecoded(struct bdecoded_pool *pool)
{
    for (size_t i = 0; i < pool->elems; i++) {
        switch (pool->data[i].kind) {
            case BENCODED_NUMBER:
                printf("num %"PRIi64"\n", pool->data[i].u.number);
                break;
            case BENCODED_STRING:
                printf("str ");
                fwrite(pool->data[i].u.string.start, 1, pool->data[i].u.string.len, stdout);
                printf("\n");
                break;
            default:
                break;
        }
    }
}
