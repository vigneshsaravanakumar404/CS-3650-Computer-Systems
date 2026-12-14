# A02 — A Calculator in Assembly
**Due:** week of Sep 21 · **Score:** 67.5/70 (see [GRADES.md](../../GRADES.md)) · **Topics:** x86-64 assembly (AT&T), scanf/printf from assembly, branching, stack alignment

A command-line calculator written directly in x86-64 assembly: `main` reads `<long> <op> <long>` with `scanf`,
dispatches on `+ - * /`, prints the result with `printf`, and exits with status 1 on a bad operator or a divide by
zero. The source is commented line by line. A longer walkthrough is in
[Notes/calculator-walkthrough.md](../../Notes/calculator-walkthrough.md).
Handout: <https://khoury-cs3650.github.io/a02.html> · the course's starter README is [README.md](README.md).

| File | What it is |
|---|---|
| `calculator.s` | The calculator (my code) |
| `scanf_example.c` | Course-provided example of calling `scanf` |
| `Makefile` | Builds `calculator` (`make`) |
