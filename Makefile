CC ?= cc
CFLAGS ?= -O2 -ggdb3

bq: bq.o vec.o bdecode.o
	$(CC) $^ $(CFLAGS) $(LDFLAGS) -o $@

bq.o: bq.c
	$(CC) -c $< $(CFLAGS) -o $@

vec.o: vec.c
	$(CC) -c $< $(CFLAGS) -o $@

bdecode.o: bdecode.c
	$(CC) -c $< $(CFLAGS) -o $@

.PHONY: clean

clean:
	rm -rf *.o bq
