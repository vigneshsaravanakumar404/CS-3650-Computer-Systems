# Part 3 — Counting: semaphores as resources

A counting semaphore holds a number. These labs are about what that
number means, and what goes wrong when the number, or the order in
which threads wait for it, is chosen carelessly.

**After a flag:** name a principle that the program breaks and your fix
restores (see `../PRINCIPLES.md` and section 4 of the top-level README),
then fix the program and verify the fix with McMini.

---

## Lab 5: The Doorman

Three philosophers, three forks. To prevent the classic deadlock, a
doorman (a counting semaphore) limits how many philosophers sit at the
table at once.

```sh
mcmini -f ./lab05-doorman
```

**Flag:** LOCATION `FLAG{LAB5-<main>-<p0>-<p1>-<p2>}` (McMini threads 0
to 3).

**Fix requirement:** keep every philosopher picking up the left fork
first. Explain, with a counting argument, the largest initial value of
the doorman for which deadlock is impossible.

**Try this first (not graded):** make every philosopher pick up the
right fork first instead.

---

## Lab 6: Full House

The textbook bounded buffer, built from three semaphores: `mutex`,
`empty_slots` and `full_slots`. Every wait has a matching post. The
buffer holds two items.

```sh
mcmini -f ./lab06-full-house          # 2 items
mcmini -f ./lab06-full-house 3        # 3 items
```

**Flags:**
* LOCATION `FLAG{LAB6-<main>-<producer>-<consumer>}` for the deadlock
  McMini finds with the default (2 items).
* LOCATION, same format, for a **different** deadlock in which the
  producer is the thread holding the mutex. Run with 3 items and steer
  McMini until you find it.

**Try this first (not graded):** make the buffer bigger (`CAP 4`). Does
the deadlock go away, or does it only need more items?
