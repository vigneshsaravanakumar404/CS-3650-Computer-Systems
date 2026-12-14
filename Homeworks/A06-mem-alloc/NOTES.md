# A06 — Memory Allocator
**Due:** Nov 20 · **Score:** 100/100 (see [GRADES.md](../../GRADES.md)) · **Topics:** malloc/calloc/free, mmap/munmap, free lists, splitting and coalescing

Pair assignment with Brandon Zau. `mymalloc.c` replaces `malloc`, `calloc` and `free` using only `mmap`/`munmap`.
Small requests come from a first-fit free list that is kept sorted by address, so freed neighbours coalesce;
oversized blocks are split on allocation, at most two free pages are kept around, and `calloc` only zeroes memory
that was reused (fresh `mmap` pages are already zero). Large requests get their own mapping.
The work was done in checkpoints, alternating between partners (see the commit history).
Handout: <https://khoury-cs3650.github.io/a06.html> · course README: [README.md](README.md).

| File | What it is |
|---|---|
| `mymalloc.c` | The allocator (our code) |
| `malloc.h`, `debug.h` | Course-provided headers |
| `tests/test1.c` … `test7.c` | Course-provided tests (`make test`, or `make demo` with the system malloc) |
