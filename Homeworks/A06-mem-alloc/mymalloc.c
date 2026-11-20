/*
 * mymalloc.c -- a user-space memory allocator backed by mmap/munmap.
 *
 * CHECKPOINT 5: sorted free list and coalescing.
 *
 * Small requests are served from an embedded free list using first-fit. A
 * block bigger than the request is split, and the leftover goes back on the
 * list, so many small requests can share one page. The list is kept sorted
 * by address, and a freed block is merged with free neighbours in its page.
 *
 * Header include order matters here. malloc.h textually rewrites the tokens
 * malloc/calloc/free into mymalloc/mycalloc/myfree, so every system header we
 * need must be pulled in BEFORE it -- otherwise libc's own prototypes for
 * those three functions get rewritten into declarations of ours. That same
 * rewriting is what makes the starter stub infinitely recursive. <stdlib.h> is
 * never included at all.
 */

/* The Makefile builds with -std=c11, which hides MAP_ANONYMOUS on older glibc.
 * This must come before any #include. */
#define _DEFAULT_SOURCE

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#include <malloc.h>
#include <debug.h>

/*
 * A block header, immediately followed in memory by the user's bytes:
 *
 *   |block|---user memory---|block|------user memory-------|
 *
 * The meaning of `size` depends on how the block was allocated:
 *   SMALL (user size <= PAGE_SIZE - sizeof(block_t)): bytes of user memory
 *     available after this header.
 *   LARGE (user size >  PAGE_SIZE - sizeof(block_t)): total size of the mmap
 *     region, which is exactly the length munmap needs later.
 */
typedef struct block {
  size_t size;
  struct block *next;
} block_t;

/* Payload alignment depends on the header being exactly 16 bytes, which is
 * also a suitable alignment for any scalar type on a 64-bit system. */
_Static_assert(sizeof(block_t) == 16, "block header must be 16 bytes");

/* The OS page size, queried once by page_size() and cached here. */
static size_t cached_page_size = 0;

/* Head of the free list: small blocks that have been handed back and can be
 * reused. Large regions never appear here -- they go straight back to the OS.
 * Sorted by address so that neighbouring blocks can be merged. */
static block_t *free_list = NULL;

/*
 * Returns the system's page size in bytes.
 * Queries the OS on the first call only and caches the answer; this is the
 * single place the page size is obtained, so it is never hard-coded.
 */
static size_t page_size(void) {
  if (cached_page_size == 0) {
    long reported = sysconf(_SC_PAGESIZE);
    /* POSIX requires _SC_PAGESIZE to be supported, so this cannot be -1. */
    cached_page_size = (size_t) reported;
  }
  return cached_page_size;
}

/*
 * Returns the largest user size that still counts as a small block, i.e. the
 * most user memory that fits in one page alongside a header. This is the
 * small/large boundary, and it is always a multiple of 16.
 */
static size_t max_small_payload(void) {
  return page_size() - sizeof(block_t);
}

/*
 * Returns `bytes` rounded up to the next multiple of the header size, with a
 * floor of one header's worth.
 *
 * Every block size is kept at a multiple of 16 so that splitting a block
 * leaves the next header 16-byte aligned, which in turn keeps every payload
 * suitably aligned for any scalar type. The floor keeps the free list clear of
 * blocks too small to hold a header once they are freed.
 * Precondition: bytes <= SIZE_MAX - sizeof(block_t) + 1, checked by callers.
 */
static size_t round_up_to_alignment(size_t bytes) {
  size_t aligned = (bytes + sizeof(block_t) - 1) & ~(sizeof(block_t) - 1);
  return aligned < sizeof(block_t) ? sizeof(block_t) : aligned;
}

/*
 * Returns a pointer to the first user byte of `block`.
 * Precondition: block is non-NULL.
 */
static void *payload_of(block_t *block) {
  return (void *) ((char *) block + sizeof(block_t));
}

/*
 * Returns the header that precedes a user pointer.
 * Precondition: payload is non-NULL and was returned by mymalloc/mycalloc.
 */
static block_t *header_of(void *payload) {
  return (block_t *) payload - 1;
}

/* ------------------------------------------------------------------------
 * The large-block path: one dedicated mmap region per request.
 * ------------------------------------------------------------------------ */

/*
 * Returns the number of bytes to mmap so that `user_size` bytes of user memory
 * plus a header fit, rounded up to a whole number of pages.
 * Returns 0 if that computation would overflow; callers treat 0 as OOM.
 */
static size_t large_region_bytes(size_t user_size) {
  size_t page = page_size();
  if (user_size > SIZE_MAX - sizeof(block_t) - (page - 1)) {
    return 0;
  }
  return ((user_size + sizeof(block_t) + page - 1) / page) * page;
}

/*
 * Requests `total_bytes` of anonymous, private, readable/writable memory from
 * the OS. Returns the region, or NULL if the mapping failed.
 *
 * This is the only call to mmap in the file, which keeps the MAP_FAILED check
 * in one place -- mmap signals failure with (void *) -1, not NULL, so a bare
 * null check elsewhere would miss it and dereference -1.
 * Precondition: total_bytes is non-zero and a multiple of page_size().
 */
static void *map_region(size_t total_bytes) {
  void *region = mmap(NULL, total_bytes, PROT_READ | PROT_WRITE,
                      MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (region == MAP_FAILED) {
    return NULL;
  }
  return region;
}

/*
 * Writes a block header at the start of `region` and returns it.
 * Precondition: region is 16-byte aligned and spans at least
 * sizeof(block_t) + size bytes.
 */
static block_t *init_block(void *region, size_t size) {
  block_t *block = (block_t *) region;
  block->size = size;
  block->next = NULL;
  return block;
}

/*
 * Returns non-zero iff `block` describes a large (multi-page) region.
 *
 * The two size ranges cannot overlap, so this one comparison is enough and no
 * tag bit is needed. A small block's size is at most PAGE_SIZE - 16. A large
 * request needs more than PAGE_SIZE - 16 user bytes PLUS a 16-byte header, so
 * it never fits in one page: the smallest large region is two pages. Nothing,
 * not even a completely free page (exactly PAGE_SIZE - 16), lands in between.
 */
static int is_large_block(const block_t *block) {
  return block->size > max_small_payload();
}

/*
 * Serves a request by mapping a fresh region of whole pages for it alone.
 * Returns the user pointer, or NULL if the size computation overflowed or the
 * OS refused the mapping.
 * Side effect: prints the large-block trace line on success only.
 */
static void *allocate_large(size_t user_size) {
  size_t total = large_region_bytes(user_size);
  if (total == 0) {
    return NULL;
  }

  void *region = map_region(total);
  if (region == NULL) {
    return NULL;
  }

  block_t *block = init_block(region, total);
  debug_printf("malloc: large block - mmap region of size %zu\n", total);
  return payload_of(block);
}

/*
 * Returns a large block's whole region to the OS.
 * The trace line is printed before the unmap, since the header is unreadable
 * afterwards.
 * Precondition: is_large_block(block), and block->size is exactly the length
 * that was originally mapped.
 */
static void free_large(block_t *block) {
  debug_printf("free: munmap region of size %zu\n", block->size);
  munmap(block, block->size);
}

/* ------------------------------------------------------------------------
 * The small-block path: a pooled free list carved out of single pages.
 * ------------------------------------------------------------------------ */

/*
 * Adds `block` to the free list, keeping the list sorted by address.
 * Returns the block now just before it, or NULL if it is the new head.
 * Precondition: block is free, not already on the list, and is a small block
 * of at least sizeof(block_t) user bytes.
 * Side effect: mutates free_list.
 */
static block_t *insert_free_block(block_t *block) {
  block_t *prev = NULL;
  block_t *cur = free_list;
  while (cur != NULL && (uintptr_t) cur < (uintptr_t) block) {
    prev = cur;
    cur = cur->next;
  }
  block->next = cur;
  if (prev == NULL) {
    free_list = block;
  } else {
    prev->next = block;
  }
  return prev;
}

/*
 * Returns non-zero iff `left`'s user memory ends exactly where `right` starts.
 * Not enough on its own to merge: see in_same_page.
 */
static int blocks_are_adjacent(const block_t *left, const block_t *right) {
  return (const char *) left + sizeof(block_t) + left->size ==
         (const char *) right;
}

/*
 * Returns non-zero iff `a` and `b` lie in the same page.
 * The small heap maps one page per mmap call, so same page means same
 * mapping. Blocks from separate mappings can still be adjacent, and merging
 * them would make a block that spans two mappings and can't be unmapped.
 */
static int in_same_page(const void *a, const void *b) {
  uintptr_t mask = ~(uintptr_t) (page_size() - 1);
  return ((uintptr_t) a & mask) == ((uintptr_t) b & mask);
}

/*
 * Merges `left` with the block after it on the free list if the two are
 * adjacent and in the same page. Returns non-zero iff they merged.
 * Side effect: mutates the list and prints the coalesce trace line.
 */
static int try_merge(block_t *left) {
  block_t *right = left->next;
  if (right == NULL || !blocks_are_adjacent(left, right) ||
      !in_same_page(left, right)) {
    return 0;
  }
  size_t merged = left->size + sizeof(block_t) + right->size;
  debug_printf("free: coalesce blocks of size %zu and %zu to new block of "
               "size %zu\n", left->size, right->size, merged);
  left->size = merged;
  left->next = right->next;
  return 1;
}

/*
 * Merges a just-inserted `block` with its free neighbours: first the block
 * after it, then `prev` (the block before it, or NULL) with it.
 */
static void coalesce_around(block_t *block, block_t *prev) {
  try_merge(block);
  if (prev != NULL) {
    try_merge(prev);
  }
}

/*
 * Removes and returns the first block on the free list with at least `need`
 * user bytes, or NULL if none fits. This is the first-fit strategy.
 * Side effect: unlinks the block from free_list.
 *
 * Deliberately prints nothing: the "found" trace line has to come after any
 * split, so the caller owns it.
 */
static block_t *take_first_fit(size_t need) {
  block_t *previous = NULL;
  block_t *current = free_list;

  while (current != NULL) {
    if (current->size >= need) {
      if (previous == NULL) {
        free_list = current->next;
      } else {
        previous->next = current->next;
      }
      current->next = NULL;
      return current;
    }
    previous = current;
    current = current->next;
  }
  return NULL;
}

/*
 * Shrinks `block` to `need` user bytes and puts the leftover on the free list
 * as its own block, but only if the leftover can hold a header plus at least
 * sizeof(block_t) user bytes. Otherwise the slack stays inside `block`.
 * Precondition: block is off the free list, block->size >= need, and both are
 * multiples of 16.
 * Side effect: mutates free_list and prints the splitting trace line.
 */
static void split_block(block_t *block, size_t need) {
  if (block->size - need < 2 * sizeof(block_t)) {
    return;
  }
  block_t *rest = init_block((char *) payload_of(block) + need,
                             block->size - need - sizeof(block_t));
  block->size = need;
  insert_free_block(rest);
  debug_printf("malloc: splitting - blocks of size %zu and %zu created\n",
               block->size, rest->size);
}

/*
 * Maps one page, sets it up as a single free block spanning that whole page,
 * and puts it on the free list. Returns the new block, or NULL if the OS
 * refused the mapping.
 *
 * Mapping exactly one page at a time is what later lets coalescing decide
 * whether two blocks came from the same mmap call by comparing page bases.
 */
static block_t *new_free_page(void) {
  void *region = map_region(page_size());
  if (region == NULL) {
    return NULL;
  }
  block_t *block = init_block(region, max_small_payload());
  insert_free_block(block);
  return block;
}

/*
 * Serves a small request out of the free list, mapping a fresh page first if
 * nothing on the list fits. Returns the user pointer, or NULL on OOM.
 * Precondition: need is a multiple of 16 and at most max_small_payload().
 *
 * The loop runs at most twice: a fresh page is a block of exactly
 * max_small_payload() user bytes, which the precondition guarantees is big
 * enough, so the second search cannot miss.
 */
static void *allocate_small(size_t need) {
  for (;;) {
    block_t *block = take_first_fit(need);
    if (block != NULL) {
      split_block(block, need);
      debug_printf("malloc: block of size %zu found\n", block->size);
      return payload_of(block);
    }

    debug_printf("malloc: block of size %zu not found - calling mmap\n", need);
    if (new_free_page() == NULL) {
      return NULL;
    }
  }
}

/*
 * Returns a small block to the pool and merges it with its free neighbours.
 * Side effect: mutates free_list.
 *
 * Checkpoint 6 hands whole spare pages back to the OS here.
 */
static void free_small(block_t *block) {
  coalesce_around(block, insert_free_block(block));
}

/* ------------------------------------------------------------------------
 * Public interface.
 * ------------------------------------------------------------------------ */

/*
 * Allocates at least `size` bytes and returns a 16-byte-aligned pointer to
 * them, or NULL if the request cannot be satisfied. Contents are
 * uninitialized.
 */
void *mymalloc(size_t size) {
  debug_printf("Malloc %zu bytes\n", size);
  /* Guard the rounding itself: without this a size near SIZE_MAX would wrap
   * to a tiny value and be misclassified as a small request. */
  if (size > SIZE_MAX - sizeof(block_t)) {
    return NULL;
  }

  size_t need = round_up_to_alignment(size);
  if (need <= max_small_payload()) {
    return allocate_small(need);
  }
  return allocate_large(size);
}

/*
 * Allocates memory for `nmemb` objects of `size` bytes each and zeroes it.
 * Returns NULL if the product overflows or the allocation fails.
 */
void *mycalloc(size_t nmemb, size_t size) {
  if (nmemb != 0 && size > SIZE_MAX / nmemb) {
    return NULL;
  }
  size_t total = nmemb * size;

  void *payload = mymalloc(total);
  /* Now that small blocks are recycled, this memset is load-bearing: a reused
   * block still holds whatever the previous owner wrote. Checkpoint 6 skips it
   * again for large requests, which always come from freshly mapped -- and so
   * already zeroed -- pages. */
  if (payload != NULL) {
    memset(payload, 0, total);
  }

  debug_printf("Calloc %zu bytes\n", total);
  return payload;
}

/*
 * Releases a block previously returned by mymalloc or mycalloc.
 * Freeing NULL is a no-op, which the provided tests rely on: testmalloc in
 * tests 5, 6 and 7 returns NULL when out of memory and the tests then free
 * that pointer unconditionally.
 */
void myfree(void *ptr) {
  if (ptr == NULL) {
    return;
  }

  block_t *block = header_of(ptr);
  /* Read the size before releasing the block: once the region is unmapped the
   * header is gone, and once coalescing exists it is stale. */
  size_t freed = block->size;

  if (is_large_block(block)) {
    free_large(block);
  } else {
    free_small(block);
  }

  debug_printf("Freed %zu bytes\n", freed);
  (void) freed; /* used only by debug_printf, which -DSHUSH compiles away */
}
