# Part 6 — Memory: data races

Until now McMini could switch threads only at a thread operation (a
lock, a semaphore, a condition variable, a thread starting or exiting).
A **data race** happens *between* such operations: two threads access
the same variable, at least one writes it, and nothing orders them.
Plain McMini cannot see that.

McMini's **LLVM plugin** recompiles a program so that every read and
write of a **global variable** becomes a transition, shown as
`READ (x)` or `WRITE (x)`. McMini then reports a data race, and can
switch threads between any two such accesses.

### Building instrumented programs

Once per machine: `cd ~/mcmini && make -f Makefile_llvm`. Then, here:

```sh
make llvm-lab11      # produces ./lab11-decoy_mcmini
make llvm-lab12      # produces ./lab12-torn-snapshot_mcmini
make llvm-lab13      # produces ./lab13-benign_mcmini
```

* An `_mcmini` program **only runs under McMini**.
* Every global access is now a transition, and traces get long. Use
  small arguments and `-m`.
* By default McMini stops at the first race. `--continue-after-data-race`
  lets it keep exploring, which is how you see what the race *does*.
* For `mcmini-gdb` on an `_mcmini` program you need debug info. If GDB
  shows no source lines, add `-g` to the compiler flags in McMini's
  `Makefile_llvm`.

**After a flag:** name a principle that the program breaks and your fix
restores (see `../PRINCIPLES.md` and section 4 of the top-level README),
then fix the program and verify the fix with McMini.

---

## Lab 11: The Decoy

Two threads each add `n` to a shared counter.

```sh
mcmini -f ./lab11-decoy 3                     # plain McMini
./lab11-decoy 10000000                        # natively
make llvm-lab11
mcmini -m 12 --continue-after-data-race ./lab11-decoy_mcmini 2
```

**Flag:** PRINTED, captured **under McMini** with the instrumented build
(a native run shows you the string, but only a McMini trace sequence
counts). In your explanation, also answer: why did plain McMini report
nothing?

**Try this first (not graded):** declare `counter` as `volatile long`.

---

## Lab 12★: Torn Snapshot

A pilot thread moves a drone along the line x + y = 100, updating both
coordinates under a lock. A telemetry thread reads them without the
lock: it only reads.

```sh
mcmini -f ./lab12-torn-snapshot                                   # plain
make llvm-lab12
mcmini -m 12 --continue-after-data-race ./lab12-torn-snapshot_mcmini
```

**Flags:**
* PRINTED ×2: two different torn readings (x + y too big, and too
  small). `-f` gives you one; steer McMini to the other.
* GDB `FLAG{LAB12-<x>-<pos_y>}`: in the schedule where x + y = 110,
  stop telemetry just before its `READ (pos_y)` transition, and give its
  local `x` and the global `pos_y`.

**GDB mission:**
1. `mcmini-gdb -m 12 --continue-after-data-race -t 0 -t '<seq>' ./lab12-torn-snapshot_mcmini`
2. `set pagination off`, `mcmini forward end`, `mcmini printTransitions`.
   Find telemetry's `READ (pos_y)` and note its number.
3. `mcmini back` to the transition just before it. Switch to telemetry
   (`thread <k+1>`, `frame function telemetry`), `print x`,
   `print pos_x`, `print pos_y`. Where is the pilot at this moment?

**Try this first (not graded):** have telemetry read `pos_y` before
`pos_x`.

---

## Lab 13: Benign, They Said

Lazy initialization with "double-checked locking": check the flag
without the lock, and lock only if initialization seems necessary. The
assertion never fails, natively or under McMini.

```sh
mcmini -f ./lab13-benign                     # plain
make llvm-lab13
mcmini -m 20 ./lab13-benign_mcmini           # instrumented
```

**Flag:** LOCATION `FLAG{LAB13-<variable>-<line of the unlocked
access>-<line of the conflicting locked access>}`, from McMini's race
report. Confirm both lines with `mcmini where`.

In your explanation, answer: if no schedule McMini explores makes the
assertion fail, why is this still a bug? Mention what McMini assumes
about memory, what C says about data races, and what a compiler or an
ARM processor may do with the two stores in `ensure_init()`.

**Try this first (not graded):** declare `initialized` as
`volatile int`.
