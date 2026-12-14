# A04 — Data Structures in C
**Due:** Oct 15, 10 PM · **Score:** 100/100 (see [GRADES.md](../../GRADES.md)) · **Topics:** C, dynamic memory, growable arrays, tokenizing, unit testing, valgrind

Implemented a growable string vector (`vect`) and a shell-style tokenizer on top of it. The vector grows by a fixed factor
up to a maximum capacity, owns copies of its strings and frees everything cleanly under valgrind; extra unit tests were added to
`vect_test.c`. The tokenizer splits input into words, quoted strings and the special tokens `( ) < > ; |`.
Both pieces were reused later in [Project 1](../../Projects/P1-shell).
Handout: <https://khoury-cs3650.github.io/a04.html> · course README: [README.md](README.md), vector notes: [vector.md](vector.md).

| File | What it is |
|---|---|
| `vector/vect.c`, `vect.h` | Vector implementation (my code) |
| `vector/vect_test.c` | munit unit tests (provided + my additions) |
| `tokenizer/tokens.c`, `tokens.h`, `tokenize.c` | Tokenizer and its command-line driver (my code) |
| `tokenizer/tests/` | Python tests (provided + my additions) |
| `munit/` | Course-provided unit test framework |
