# Part 5 — Condition variables

A condition variable is a place to sleep until something *might* have
changed. It has no memory, and waking up guarantees nothing about the
state you were waiting for. In McMini, `pthread_cond_wait` appears in two
steps: `(awake -> asleep)` when the thread sleeps, and
`(asleep -> awake)` when it gets the mutex back. Another thread can run
in between.

**After a flag:** name a principle that the program breaks and your fix
restores (see `../PRINCIPLES.md` and section 4 of the top-level README),
then fix the program and verify the fix with McMini.

---

## Lab 9: Just One Int

The author of Lab 4 learned a lesson: main now waits in a loop for a
predicate, `done`. The worker sets `done` and signals, without the
mutex, because writing one `int` is atomic.

```sh
mcmini -f ./lab09-just-one-int
```

**Flag:** LOCATION `FLAG{LAB9-<line where main sleeps forever>-<line of
the lost signal>}`.

**Try this first (not graded):** declare `done` as `volatile int`.

<details><summary>Hint</summary>

The code between two transitions runs right after the earlier one.
Where, in McMini's schedule, does main *read* `done`? Where does the
worker *write* it?
</details>

---

## Lab 10: Wake Me Up Before You Go

Two producers each add one item; two consumers each remove one. A
consumer that finds no items waits until a producer signals. Every
access to `items` is under the mutex.

```sh
mcmini -f ./lab10-wake-me-up
```

**Flag:** PRINTED, when a consumer finds the count negative. In your
explanation, name the thread that took the item first, and point to the
two lines of the trace between which it did so.

**Try this first (not graded):** keep the `if`, and use
`pthread_cond_broadcast()` in the producers.
