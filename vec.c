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
#include <inttypes.h>
#include <stdio.h>

#include "vec.h"

void vec_push(struct vec *v, size_t val)
{
    if (v->len >= v->capacity) {
        v->capacity *= 2;
        v->elems = realloc(v->elems, v->capacity * sizeof(size_t));
    }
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

int vec_remove(struct vec *v, size_t i)
{
    if (v->len == 0)
        return -1;
    else {
        v->elems[i] = v->elems[v->len - 1];
        v->len--;
        return 0;
    }
}

void vec_init(struct vec *v)
{
    v->capacity = 10;
    v->len = 0;
    v->elems = calloc(v->capacity, sizeof(size_t));
}
