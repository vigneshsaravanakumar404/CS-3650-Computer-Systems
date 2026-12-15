# Part 7 — Capstone: principles together

Real programs break more than one principle at a time, and principles
interact. Before you run McMini on Lab 14, read the program with
`PRINCIPLES.md` beside you and write down which principles you suspect
it breaks, and where. Compare with what McMini finds.

**After a flag:** name a principle that the program breaks and your fix
restores (see `../PRINCIPLES.md` and section 4 of the top-level README),
then fix the program and verify the fix with McMini.

---

## Lab 14: The Pipeline

Main puts jobs into a queue, two workers take and process them, and main
closes the queue at the end. The program contains **three independent
bugs of three different kinds**. McMini shows them one at a time: fix
the one it finds (in a copy), re-run, and it finds the next. One of the
three is invisible until you rebuild with the LLVM plugin
(`make llvm-lab14`; see the Part 6 README).

```sh
mcmini -f ./lab14-pipeline
mcmini-gdb -f ./lab14-pipeline
make llvm-lab14
mcmini -m 30 --continue-after-data-race ./lab14-pipeline_mcmini
```

**Flags:**
* **Deadlock** (LOCATION): `FLAG{LAB14-<main>-<the worker still
  blocked>}`.
* **Assertion failure** (PRINTED): printed when the queue's count goes
  negative.
* **Data race** (PRINTED): printed when the job tally at the end is
  wrong (instrumented build).
* **At the deadlock** (GDB): `FLAG{LAB14-<q.closed>-<q.count>-<processed>}`.

You may capture a printed flag from the original program or from a
partially fixed copy; if you use a copy, submit it too.

**Principles:** name one principle for **each** of the three bugs,
each only after you have captured that bug's flag.

**Fix:** one program with all three bugs fixed, verified with plain
McMini and with the instrumented build.

---

## Lab 15★: Writer's Block

A real bug, from DMTCP, a checkpointing package for Linux. The comment
at the top of `lab15-writers-block.c` explains the three threads, the
two locks, and why DMTCP needs them. The program's reader-writer lock
follows the `pthread_rwlock_*` interface under the names `rwlock_*`,
and `main()` makes it writer-preferred, like DMTCP's.

```sh
mcmini -f ./lab15-writers-block
mcmini-gdb -f ./lab15-writers-block
```

**Flags:**
* LOCATION `FLAG{LAB15-<main>-<creator>-<exiter>-<checkpointer>}`.
  Two of the threads are stuck inside the lock's own functions; give the
  line in `rwlock_rdlock()` or `rwlock_wrlock()`.
* GDB `FLAG{LAB15-<readers>-<writer>-<waiting_writers>}`: the counters
  inside `wrapper_lock` at the moment of deadlock.

**GDB mission:**
1. `mcmini forward end`, `mcmini printPendingTransitions`. Two threads
   are asleep on condition variables: which `cond:` is `readers_ok`, and
   which is `writer_ok`?
2. `print wrapper_lock`. Does any writer *hold* the lock? Then why is a
   thread that only wants to read refused?
3. For each blocked thread, `thread <k+1>` and `mcmini where`. Which lock
   does each already hold, and which does it want? Draw the wait-for
   graph: it has a cycle of three edges.

**Fix requirement:** keep the lock writer-preferred, and answer the two
questions at the top of the file in your write-up. After you have
solved it, read the real fix, DMTCP commit `a79db09`:
<https://github.com/dmtcp/dmtcp/commit/a79db09089bf752b8bbdd4969081fcd770159c15>.
