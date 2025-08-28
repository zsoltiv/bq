CC ?= cc
CFLAGS ?= -O2 -ggdb3
PREFIX ?= /usr/local

bq: bq.o vec.o bdecode.o filter.o
	$(CC) $^ $(CFLAGS) $(LDFLAGS) -o $@

bq.o: bq.c
	$(CC) -c $< $(CFLAGS) -o $@

vec.o: vec.c
	$(CC) -c $< $(CFLAGS) -o $@

bdecode.o: bdecode.c
	$(CC) -c $< $(CFLAGS) -o $@

filter.o: filter.c
	$(CC) -c $< $(CFLAGS) -o $@

.PHONY: clean install

clean:
	rm -rf *.o bq

install: bq
	install -Dm755 $< $(PREFIX)/bin/$<
