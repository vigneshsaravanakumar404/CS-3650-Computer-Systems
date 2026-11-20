/*
 * mymalloc.c -- a user-space memory allocator backed by mmap/munmap.
 *
 * CHECKPOINT 1: foundations.
 *
 * Establishes the block header, the page-size lookup, and the pointer
 * arithmetic that converts between a header and the user memory following it.
 * The allocation paths are declared with their contracts but not yet
 * implemented, so mymalloc currently fails every request.
 *
 * Header include order matters here. malloc.h textually rewrites the tokens
 * malloc/calloc/free into mymalloc/mycalloc/myfree, so every system header we
 * need must be pulled in BEFORE it -- otherwise libc's own prototypes for
 * those three functions get rewritten into declarations of ours. That same
 * rewriting is what makes the starter stub infinitely recursive. <stdlib.h> is
 * never included at all.
 */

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

/* 
 * Planned helpers. */

/* Returns the bytes to mmap so `user_size` plus a header fits, rounded up to
 * whole pages; 0 if that would overflow. Callers treat 0 as out of memory. */
static size_t large_region_bytes(size_t user_size);

/* Requests `total_bytes` of anonymous private read/write memory from the OS.
 * Returns the region, or NULL on failure. The only mmap call in the file, so
 * the MAP_FAILED check lives in exactly one place. */
static void *map_region(size_t total_bytes);

/* Writes a header with the given size at the start of `region`, returning it.
 * Precondition: region is 16-byte aligned and large enough to hold both. */
static block_t *init_block(void *region, size_t size);

/* Returns non-zero iff `block` describes a large (multi-page) region. The two
 * size ranges cannot overlap, so one comparison suffices and no tag bit is
 * needed: a small block tops out at PAGE_SIZE - 16, while a large request
 * needs that much user memory PLUS a header and so spans at least two pages. */
static int is_large_block(const block_t *block);

/* Serves a request with a fresh region of whole pages for it alone. Returns
 * the user pointer, or NULL on overflow or mapping failure. */
static void *allocate_large(size_t user_size);

/* Returns a large block's whole region to the OS. Precondition:
 * is_large_block(block), and block->size is exactly the mapped length. */
static void free_large(block_t *block);


/* Public interface: allocates at least `size` bytes
 * and returns a 16-byte-aligned pointer to
 * them, or NULL if the request cannot be satisfied. Contents are
 * uninitialized.
 */
void *mymalloc(size_t size) {
  debug_printf("Malloc %zu bytes\n", size);
  /* Checkpoint 2 routes this to allocate_large; checkpoint 3 adds the small
   * path in front of it. */
  return NULL;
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

  /* Checkpoint 2 releases the region here. */

  debug_printf("Freed %zu bytes\n", freed);
  (void) freed; /* used only by debug_printf, which -DSHUSH compiles away */
}
