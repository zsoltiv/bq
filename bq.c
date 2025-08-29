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
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>

#include "bdecode.h"
#include "filter.h"

int main(int argc, char **argv)
{
    char *filter_string = NULL, *filepath = NULL;
    if (argc == 3) {
        filepath = argv[2];
        filter_string = argv[1];
    } else if (argc == 2) {
        filter_string = argv[1];
    } else {
        fprintf(stderr, "Usage: bq [filter] [<file>]");
        return 1;
    }

    struct filter_pool filter_chain = {
        .capacity = 10,
        .len = 0,
        .filters = NULL,
    };
    filter_pool_init(&filter_chain);
    if (filter_string_parse(&filter_chain, filter_string) < 0) {
        free(filter_chain.filters);
        return 1;
    }

    char *bencoded = NULL;
    size_t len = 0;
    int ret;
    if (filepath) {
        printf("filepath yes\n");
        int fd = open(filepath, O_RDONLY);
        if (fd < 0)
            return 1;
        struct stat st;
        if (fstat(fd, &st) < 0)
            return 1;
        len = st.st_size;
        bencoded = calloc(len, 1);
        int ret = read(fd, bencoded, len);
        if (ret != len)
            return 1;
    } else {
        len = BUFSIZ;
        bencoded = calloc(len, 1);
        ssize_t nbytes = 0;
        size_t offset = 0;
        while ((nbytes = read(STDIN_FILENO, &bencoded[offset], BUFSIZ)) > 0) {
            offset += nbytes;
            if (nbytes < BUFSIZ) {
                len = offset;
                bencoded = realloc(bencoded, len);
                break;
            }
            if (offset == len) {
                len += BUFSIZ;
                bencoded = realloc(bencoded, len);
            }
        }
        if (nbytes < 0) {
            fprintf(stderr, "Failed to read from stdin: %s\n", strerror(errno));
            return 1;
        }
    }
    struct bdecoded_pool pool = {
        .elems = 0,
        .capacity = 100,
        .data = NULL,
    };
    pool.data = calloc(pool.capacity, sizeof(struct bdecoded));
    bdecode(bencoded, len, &pool);
    filter_run(&filter_chain, &pool);

    return 0;
}
