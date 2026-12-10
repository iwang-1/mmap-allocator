#include <string.h>
#include "el_malloc.h"

int main(void) {
  el_init();

  char *a = el_malloc(100);
  char *b = el_malloc(200);
  char *c = el_malloc(50);
  assert(a && b && c && a != b && b != c);
  memset(a, 'a', 100);
  memset(b, 'b', 200);
  memset(c, 'c', 50);
  assert(a[99] == 'a' && b[0] == 'b' && c[49] == 'c');
  assert(el_ctl->used->length == 3);

  // freeing neighbours must merge them back into one block
  el_free(b);
  el_free(a);
  el_free(c);
  assert(el_ctl->used->length == 0);
  assert(el_ctl->avail->length == 1);

  // the heap does not grow by itself: too big fails until pages are appended
  assert(el_malloc(10000) == NULL);
  assert(el_append_pages_to_heap(3) == 0);
  char *big = el_malloc(10000);
  assert(big != NULL);
  memset(big, 'x', 10000);
  el_free(big);
  assert(el_ctl->avail->length == 1);

  el_print_stats();
  el_cleanup();
  puts("all allocator checks passed");
  return 0;
}
