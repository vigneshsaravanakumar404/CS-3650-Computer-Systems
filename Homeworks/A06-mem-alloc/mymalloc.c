/* mymalloc.c -- a memory allocator built on mmap/munmap. */

/* -std=c11 hides MAP_ANONYMOUS on older glibc; must come before any #include. */
#define _DEFAULT_SOURCE

/* System headers must come before malloc.h, which rewrites malloc/calloc/free. */
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#include <malloc.h>
#include <debug.h>

/* Block header. Small blocks: size = user bytes. Large: size = region bytes. */
typedef struct block {
  size_t size;
  struct block *next;
} block_t;

#define HEADER sizeof(block_t)

/* Free small blocks, sorted by address. */
static block_t *free_list = NULL;

/* True if the last mymalloc came straight from mmap, so it is already zero. */
static bool fresh_map = false;

/* Returns the OS page size, queried once. */
static size_t page_size(void) {
  static size_t page = 0;
  if (page == 0) {
    page = (size_t) sysconf(_SC_PAGESIZE);
  }
  return page;
}

/* Returns the largest user size that fits in one page with a header. */
static size_t max_small(void) {
  return page_size() - HEADER;
}

/* Maps a fresh region of `bytes` bytes and writes a header; NULL on failure. */
static block_t *map_block(size_t bytes, size_t size) {
  void *region = mmap(NULL, bytes, PROT_READ | PROT_WRITE,
                      MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (region == MAP_FAILED) {
    return NULL;
  }
  block_t *block = region;
  block->size = size;
  block->next = NULL;
  return block;
}

/* Inserts `block` into the sorted free list; returns its predecessor or NULL. */
static block_t *insert_free(block_t *block) {
  assert(block->size >= HEADER);
  block_t *prev = NULL;
  block_t *cur = free_list;
  while (cur != NULL && (uintptr_t) cur < (uintptr_t) block) {
    prev = cur;
    cur = cur->next;
  }
  assert(cur == NULL || (uintptr_t) block < (uintptr_t) cur);
  block->next = cur;
  if (prev == NULL) {
    free_list = block;
  } else {
    prev->next = block;
  }
  return prev;
}

/* Removes and returns the first free block with at least `need` bytes. */
static block_t *take_first_fit(size_t need) {
  block_t *prev = NULL;
  for (block_t *cur = free_list; cur != NULL; cur = cur->next) {
    if (cur->size >= need) {
      if (prev == NULL) {
        free_list = cur->next;
      } else {
        prev->next = cur->next;
      }
      return cur;
    }
    prev = cur;
  }
  return NULL;
}

/* Splits off the unused tail of `block` if it can hold a header + 16 bytes. */
static void split_block(block_t *block, size_t need) {
  if (block->size - need < 2 * HEADER) {
    return;
  }
  block_t *rest = (block_t *) ((char *) (block + 1) + need);
  rest->size = block->size - need - HEADER;
  block->size = need;
  insert_free(rest);
  debug_printf("malloc: splitting - blocks of size %zu and %zu created\n",
               block->size, rest->size);
}

/* Serves a small request from the free list, mapping a new page if needed. */
static void *malloc_small(size_t need) {
  block_t *block = take_first_fit(need);
  fresh_map = block == NULL;
  if (block == NULL) {
    debug_printf("malloc: block of size %zu not found - calling mmap\n", need);
    block = map_block(page_size(), max_small());
    if (block == NULL) {
      return NULL;
    }
  }
  split_block(block, need);
  debug_printf("malloc: block of size %zu found\n", block->size);
  return block + 1;
}

/* Serves a large request with its own mmap of whole pages. */
static void *malloc_large(size_t size) {
  size_t page = page_size();
  if (size > SIZE_MAX - HEADER - (page - 1)) {
    return NULL;
  }
  size_t total = (size + HEADER + page - 1) / page * page;
  block_t *block = map_block(total, total);
  if (block == NULL) {
    return NULL;
  }
  fresh_map = true;
  debug_printf("malloc: large block - mmap region of size %zu\n", total);
  return block + 1;
}

/* Allocates `size` bytes, 16-byte aligned; NULL on failure. */
void *mymalloc(size_t size) {
  debug_printf("Malloc %zu bytes\n", size);
  if (size > SIZE_MAX - HEADER) {
    return NULL;
  }
  size_t need = (size + HEADER - 1) / HEADER * HEADER;
  if (need == 0) {
    need = HEADER;
  }
  void *ptr;
  if (need <= max_small()) {
    ptr = malloc_small(need);
  } else {
    ptr = malloc_large(size);
  }
  assert((uintptr_t) ptr % HEADER == 0);
  return ptr;
}

/* Allocates zeroed memory for `nmemb` objects of `size` bytes. */
void *mycalloc(size_t nmemb, size_t size) {
  if (nmemb != 0 && size > SIZE_MAX / nmemb) {
    return NULL;
  }
  size_t total = nmemb * size;
  void *ptr = mymalloc(total);
  if (ptr != NULL && !fresh_map) {
    memset(ptr, 0, total);
  }
  debug_printf("Calloc %zu bytes\n", total);
  return ptr;
}

/* Merges `left` with the next free block if adjacent and in the same page. */
static void try_merge(block_t *left) {
  block_t *right = left->next;
  if (right == NULL || (char *) (left + 1) + left->size != (char *) right) {
    return;
  }
  /* Each page is its own mmap; a block spanning two could never be unmapped. */
  uintptr_t mask = ~(uintptr_t) (page_size() - 1);
  if (((uintptr_t) left & mask) != ((uintptr_t) right & mask)) {
    return;
  }
  size_t merged = left->size + HEADER + right->size;
  debug_printf("free: coalesce blocks of size %zu and %zu to new block of "
               "size %zu\n", left->size, right->size, merged);
  left->size = merged;
  left->next = right->next;
}

/* Keeps at most two whole free pages on the list and unmaps the rest. */
static void trim_free_pages(void) {
  int kept = 0;
  block_t *prev = NULL;
  block_t *cur = free_list;
  while (cur != NULL) {
    block_t *next = cur->next;
    int whole = (uintptr_t) cur % page_size() == 0 && cur->size == max_small();
    if (whole && ++kept > 2) {
      if (prev == NULL) {
        free_list = next;
      } else {
        prev->next = next;
      }
      munmap(cur, page_size());
    } else {
      prev = cur;
    }
    cur = next;
  }
}

/* Frees a block from mymalloc/mycalloc; NULL is a no-op. */
void myfree(void *ptr) {
  if (ptr == NULL) {
    return;
  }
  block_t *block = (block_t *) ptr - 1;
  size_t freed = block->size;
  if (block->size > max_small()) {
    debug_printf("free: munmap region of size %zu\n", block->size);
    munmap(block, block->size);
  } else {
    block_t *prev = insert_free(block);
    try_merge(block);
    if (prev != NULL) {
      try_merge(prev);
    }
    trim_free_pages();
  }
  debug_printf("Freed %zu bytes\n", freed);
  (void) freed;
}
