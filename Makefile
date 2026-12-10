test: test_malloc
	./test_malloc

test_malloc: test_malloc.c el_malloc.c el_malloc.h
	$(CC) -Wall -g -o $@ test_malloc.c el_malloc.c

clean:
	rm -f test_malloc
