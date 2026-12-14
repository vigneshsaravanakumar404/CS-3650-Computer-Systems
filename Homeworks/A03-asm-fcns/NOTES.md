# A03 — Functions and Loops in Assembly
**Due:** week of Sep 28 · **Score:** 100/100 (see [GRADES.md](../../GRADES.md)) · **Topics:** x86-64 calling convention, the Assembly Design Recipe, loops, calling C from assembly and back

Two parts: (1) `mystery-main.s`, an assembly translation of `mystery-main.c` that parses two command-line
arguments and calls a function from the provided binary-only `libmystery.a`; (2) `array-max.s`, an assembly
`array_max(n, items)` called from C. Each function starts with the Design Recipe header (signature, pseudocode,
register mapping). Handout: <https://khoury-cs3650.github.io/a03.html> · course README: [README.md](README.md).

| File | What it is |
|---|---|
| `mystery-main.s` | Assembly `main` driving the mystery library (my code) |
| `array-max.s` | Assembly `array_max` (my code) |
| `mystery-main.c`, `array-max-main.c` | Course-provided C reference / driver |
| `libmystery.a` | Course-provided static library (needed to build `mystery`) |
| `examples/` | Course examples: assembly from C, and C from assembly |
| `Makefile` | `make mystery`, `make array-max` |
