#ifndef VEC_H
#define VEC_H

#include <stddef.h>

struct vec {
    size_t *elems;
    size_t len, capacity;
};

void vec_push(struct vec *v, size_t val);
int vec_pop(struct vec *v);
void vec_init(struct vec *v);


#endif
