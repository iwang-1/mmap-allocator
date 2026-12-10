#pragma once

#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <stdint.h>
#include <sys/mman.h>
#include <assert.h>

#define PTR_PLUS_BYTES(ptr,off) ((void *) (((size_t) (ptr)) + ((size_t) (off))))

#define PTR_MINUS_BYTES(ptr,off) ((void *) (((size_t) (ptr)) - ((size_t) (off))))

#define PTR_MINUS_PTR(ptr,ptq) ((long) (((size_t) (ptr)) - ((size_t) (ptq))))

#define EL_PAGE_BYTES (4096)
#define EL_CTL_START_ADDRESS  ((void *) 0x0000610000000000)
#define EL_HEAP_START_ADDRESS ((void *) 0x0000612000000000)
#define EL_HEAP_INITIAL_SIZE  ((size_t) EL_PAGE_BYTES)

#define EL_AVAILABLE     'a'
#define EL_USED          'u'
#define EL_BEGIN_BLOCK   'B'
#define EL_END_BLOCK     'E'
#define EL_UNINITIALIZED  0

typedef struct block {
  size_t size;
  char state;
  struct block *next;
  struct block *prev;
} el_blockhead_t;

typedef struct {
  size_t size;
} el_blockfoot_t;

#define EL_BLOCK_OVERHEAD (sizeof(el_blockhead_t) + sizeof(el_blockfoot_t))

typedef struct {
  el_blockhead_t beg_actual;
  el_blockhead_t end_actual;
  el_blockhead_t *beg;
  el_blockhead_t *end;
  size_t length;
  size_t bytes;
} el_blocklist_t;

typedef struct {
  void *heap_start;
  void *heap_end;
  size_t heap_bytes;
  el_blocklist_t avail_actual;
  el_blocklist_t used_actual;
  el_blocklist_t *avail;
  el_blocklist_t *used;
} el_ctl_t;

extern el_ctl_t *el_ctl;

int  el_init();
void el_print_heap_blocks();
void el_print_stats();
void el_cleanup();

el_blockfoot_t *el_get_footer(el_blockhead_t *block);
el_blockhead_t *el_get_header(el_blockfoot_t *foot);
el_blockhead_t *el_block_above(el_blockhead_t *block);
el_blockhead_t *el_block_below(el_blockhead_t *block);

void el_init_blocklist(el_blocklist_t *list);
void el_print_blocklist(el_blocklist_t *list);
void el_add_block_front(el_blocklist_t *list, el_blockhead_t *block);
void el_remove_block(el_blocklist_t *list, el_blockhead_t *block);

el_blockhead_t *el_find_first_avail(size_t size);
el_blockhead_t *el_split_block(el_blockhead_t *block, size_t new_size);
el_blockhead_t *el_allocate_block(size_t size);
void *el_malloc(size_t nbytes);

void el_merge_block_with_above(el_blockhead_t *lower);
void el_free(void *ptr);

int el_append_pages_to_heap(int npages);
