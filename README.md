# mmap-allocator

[![CI](https://github.com/iwang-1/mmap-allocator/actions/workflows/ci.yml/badge.svg)](https://github.com/iwang-1/mmap-allocator/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-green.svg)](LICENSE)

A `malloc`/`free` written from scratch on top of `mmap`, in C.

- The heap is one anonymous `mmap` region at a fixed address, carved into blocks with a header and a footer.
- Free and used blocks sit on two doubly linked lists. Allocation takes the first free block that fits and splits off the remainder. If that block is larger than the request by no more than the header and footer size, it cannot be split: `el_malloc` returns `NULL` and the block stays on the used list.
- Freeing merges a block with free neighbours above and below, using the footer to find the one below, so adjacent frees collapse back into one block.
- `el_append_pages_to_heap` extends the region by whole pages; allocation does not grow the heap by itself.
- `el_init` sets up the heap and `el_cleanup` unmaps it.
- `el_print_heap_blocks` and `el_print_stats` dump the block layout.

```bash
make test
```

`test_malloc.c` allocates three blocks, writes to them, frees them in a different order and checks that they merge into one block, then checks that a too-large request fails until pages are appended. It passes on Linux. It is written for Linux: the fixed `mmap` addresses and page-by-page growth assume 4 KB-aligned mappings, which macOS on Apple silicon does not give.
