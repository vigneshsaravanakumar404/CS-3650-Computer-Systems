# E05 — POSIX File I/O
**Due:** Oct 28 · **Score:** 1/1 (see [GRADES.md](../../GRADES.md)) · **Topics:** file descriptors, open/read/write/close, dup2, pipes, fork/exec

Worked through the six examples in the handout (reading and writing with file descriptors, redirection with
`dup2`, pipes between processes) and wrote `task.c`, which builds the pipeline
`sort < many_words.txt | tail > sorted_tail.txt` by hand with `pipe`, `fork`, `dup2` and `execlp`.
The handout is the course-provided [README.md](README.md).

| File | What it is |
|---|---|
| `example1.c` … `example6.c` | Handout examples (my versions) |
| `task.c` | The `sort | tail` pipeline (my code) |
| `copy.c` | Provided example |
| `words.txt`, `many_words.txt` | Input data |
