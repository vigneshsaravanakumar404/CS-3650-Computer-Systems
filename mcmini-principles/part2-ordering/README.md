# Part 2 — Ordering: making one thing happen before another

Sometimes correctness is not about two threads being in the same place
at once, but about *order*: one event must happen before another. This
part is about the tools that create order between threads, and the
tools that only seem to.

**After a flag:** name a principle that the program breaks and your fix
restores (see `../PRINCIPLES.md` and section 4 of the top-level README),
then fix the program and verify the fix with McMini.

---

## Lab 3: A Mutex Is Not a Clock

To save start-up time, the service starts its scheduler thread *before*
it loads the configuration. The config pointer is protected by a mutex,
and the scheduler takes that mutex before reading.

```sh
for i in $(seq 1000); do ./lab03-not-a-clock > /dev/null || echo CRASH; done | sort | uniq -c
mcmini -f ./lab03-not-a-clock
```

**Flag:** LOCATION `FLAG{LAB3-<line>}`: the line at which the program
crashes in the failing schedule. In McMini's report, find the scheduler
thread's last transition: the crash is in the ordinary code right after
it. Confirm in `mcmini-gdb`: `mcmini forward end`, then `continue`; GDB
stops at the fault, and `where` shows the line.

**Fix requirement:** keep the early start (the scheduler thread is still
created before the configuration is loaded).

**Try this first (not graded):** add `sleep(1);` at the start of
`scheduler()`. Run it natively, then under McMini.

---

## Lab 4: Did You Hear That?

Main starts a loader thread and waits on a condition variable until the
loader signals that the assets are ready. The signal is sent while
holding the mutex, exactly as textbooks say.

```sh
mcmini -f ./lab04-did-you-hear-that
```

**Flag:** LOCATION `FLAG{LAB4-<line where main sleeps forever>-<line of
the signal that McMini marks as a possible lost wakeup>}`.

**Fix:** there are two good fixes, one keeping the condition variable
and one replacing it. Either is accepted. The principle you name depends
on which fix you choose: it must be one that your fix restores.

**Try this first (not graded):** replace `pthread_cond_signal()` with
`pthread_cond_broadcast()`.
