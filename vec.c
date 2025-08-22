#include <stdlib.h>
#include <inttypes.h>
#include <stdio.h>

#include "vec.h"

void vec_push(struct vec *v, size_t val)
{
    if (v->len >= v->capacity) {
        v->capacity *= 2;
        v->elems = realloc(v->elems, v->capacity * sizeof(size_t));
    }
    //printf("v->len=%lu\n", v->len);
    v->elems[v->len++] = val;
}
int vec_pop(struct vec *v)
{
    v->len--;
    if (v->len <= 0)
        return -1;
    else
        return 0;
}

void vec_init(struct vec *v)
{
    v->capacity = 10;
    v->len = 0;
    v->elems = calloc(v->capacity, sizeof(size_t));
}
