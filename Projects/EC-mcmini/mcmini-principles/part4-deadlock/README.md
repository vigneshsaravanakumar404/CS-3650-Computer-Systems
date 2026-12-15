# Part 4 — Deadlock: lock discipline

A deadlock is a cycle of threads, each waiting for something only
another thread in the cycle can provide. For both labs, draw the
**wait-for graph** at the moment of deadlock: one node per thread, an
arrow from each blocked thread to the thread it waits for, labelled with
what it waits on. Not every arrow is a mutex.

**After a flag:** name a principle that the program breaks and your fix
restores (see `../PRINCIPLES.md` and section 4 of the top-level README),
then fix the program and verify the fix with McMini.

---

## Lab 7: Last One Out

To shut down cleanly, main sets the state to STOPPING and waits for the
worker to finish, and then prints the exact number of jobs done.

```sh
mcmini -f ./lab07-last-one-out
```

**Flag:** LOCATION `FLAG{LAB7-<main>-<worker>}`.

**Think about this (not graded):** removing the lock from the worker's
check of `state` also makes the deadlock disappear, and plain McMini
then reports no failure. Why is that still not a fix? (Look at
section F of `PRINCIPLES.md`.)

---

## Lab 8★: Bank Run

The bank's deadlock-avoidance policy: a transfer always locks the
**richer** account first. Every teller follows the same rule. Three
tellers (P, Q, R = McMini threads 1, 2, 3) each perform one transfer.

```sh
mcmini -f ./lab08-bank-run
mcmini-gdb -f ./lab08-bank-run
```

**Flags:**
* LOCATION `FLAG{LAB8-<main>-<P>-<Q>}`.
* GDB `FLAG{LAB8-<b0>-<b1>-<b2>-<P.first><P.second>-<Q.first><Q.second>}`:
  the three balances at the moment of deadlock, then the values of the
  locals `first` and `second` inside `transfer()` for P and for Q.
  Example of the shape: `FLAG{LAB8-1-2-3-01-21}`.

**GDB mission:**
1. `mcmini-gdb -f ./lab08-bank-run`, `set pagination off`,
   `mcmini forward end`, `mcmini printPendingTransitions`.
2. `print balance`.
3. For each blocked teller: `thread <k+1>`, `frame function transfer`,
   `info locals`. Which account did it lock first, and why?
4. Travel back. A teller decides right after its `starts` transition.
   Use `mcmini printTransitions` and `mcmini back <n>` to stand just
   after P's `starts`, and `print balance`; then the same for Q. What
   happened in between, and who did it?

**Try this first (not graded):** break ties in "richer first" by
account index. Does McMini still find the deadlock?
