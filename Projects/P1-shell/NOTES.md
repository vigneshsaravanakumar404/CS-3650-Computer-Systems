# P1 — Shell
**Due:** Nov 6 · **Score:** 98/100 (see [GRADES.md](../../GRADES.md)) · **Topics:** fork/exec/wait, I/O redirection, pipes, built-ins, process management

Pair project with Brandon Zau: a small Unix shell in C. It reads lines at a `shell $ ` prompt, tokenizes them with
the A4 tokenizer, and supports `;` sequencing, `<` and `>` redirection, pipelines of any length, and the built-ins
`exit`, `cd`, `help`, `prev` (rerun the last line) and `source` (run a script). Checkpoints alternated between
the two partners; the commit history shows who wrote each feature.
Handout: <https://khoury-cs3650.github.io/p01.html> · course README: [README.md](README.md).

| File | What it is |
|---|---|
| `shell.c` | Prompt loop, line processing, `;`, built-ins (our code) |
| `exec.c`, `exec.h` | fork/exec/wait, redirection, pipelines (our code) |
| `tokens.c`, `tokens.h`, `vect.c`, `vect.h` | Tokenizer and vector from [A4](../../Homeworks/A04-data-structs) |
| `tests/` | Course-provided tests (`make test`) |
| `Makefile` | `make shell`, `make shell-tests`, `make test` |
