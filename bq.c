#include <getopt.h>
#include <stdlib.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include "bdecode.h"

int main(int argc, char **argv)
{
    if (argc == 3) {
    } else if (argc == 2) {
        int fd = open(argv[1], O_RDONLY);
        if (fd < 0)
            return 1;
        struct stat st;
        if (fstat(fd, &st) < 0)
            return 1;
        char *bencoded = calloc(st.st_size + 1, 1);
        int ret = read(fd, bencoded, st.st_size);
        if (ret != st.st_size)
            return 1;
        struct bdecoded_pool pool = {
            .elems = 0,
            .capacity = 100,
            .data = NULL,
        };
        pool.data = calloc(pool.capacity, sizeof(struct bdecoded));
        bdecode(bencoded, st.st_size, &pool);
        for (size_t i = 0; i < pool.elems; i++) {
            if (pool.data[i].kind & BENCODED_TOPLEVEL) {
                print_bdecoded(&pool, i);
            }
        }
    } else {
    }

    return 0;
}
