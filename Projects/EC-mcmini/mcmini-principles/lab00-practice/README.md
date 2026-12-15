# Lab 0 — The Deadly Embrace (a worked example)

This lab is not a challenge: every answer is in front of you. Type in a
40-line program, run the commands below one by one, and check that you
see the same results. By the end you will have used every tool these labs
needs (McMini, trace sequences, replay, `mcmini-gdb`, steering), captured a practice flag of each kind, and fixed and verified
a bug.

The bug is the classic *deadly embrace* (Dijkstra's name for it): two
threads, two mutexes, and the two threads lock them in opposite orders.
The program is McMini's own Quick Start example (`deadlock.c`) with
friendlier names and two bookkeeping variables. So if anything here is
unclear, the McMini documentation walks through the same output:
<https://mcmini-doc.readthedocs.io/>.

> **About the expected output.** McMini's spacing and some wording vary a
> little between versions. What must match is called out under each step
> as **Check**. If a *Check* fails, see Troubleshooting at the end.

---

## Step 0 — Tools

```sh
which mcmini mcmini-gdb gdb gcc
```

All four should print a path. If not, follow "Setup" in the top-level
README (and put `~/mcmini` on your `PATH`).

## Step 1 — Type the program

In this directory, create `embrace.c` and type the program below
**exactly**, including blank lines: later steps refer to line numbers.
(Line numbers are shown for reference; do not type them.)

```
 1  /* McMini Principles, Lab 0: the deadly embrace.
 2   * Two threads, two mutexes, opposite locking order. */
 3  #include <pthread.h>
 4  #include <stdio.h>
 5
 6  pthread_mutex_t lock_a = PTHREAD_MUTEX_INITIALIZER;
 7  pthread_mutex_t lock_b = PTHREAD_MUTEX_INITIALIZER;
 8  int a_owner = -1;    /* McMini id of the thread holding lock_a, or -1 */
 9  int b_owner = -1;    /* McMini id of the thread holding lock_b, or -1 */
10
11  void *child(void *arg) {
12    (void)arg;
13    pthread_mutex_lock(&lock_b);
14    b_owner = 1;
15    pthread_mutex_lock(&lock_a);
16    a_owner = 1;
17    printf("child: I have both locks.\n");
18    a_owner = -1;
19    pthread_mutex_unlock(&lock_a);
20    b_owner = -1;
21    pthread_mutex_unlock(&lock_b);
22    return NULL;
23  }
24
25  int main(void) {
26    pthread_t t;
27    pthread_create(&t, NULL, child, NULL);
28    pthread_mutex_lock(&lock_a);
29    a_owner = 0;
30    pthread_mutex_lock(&lock_b);
31    b_owner = 0;
32    printf("main: I have both locks.\n");
33    b_owner = -1;
34    pthread_mutex_unlock(&lock_b);
35    a_owner = -1;
36    pthread_mutex_unlock(&lock_a);
37    pthread_join(t, NULL);
38    printf("*** Done.\n");
39    return 0;
40  }
```

Things to notice while you type:

* `main` locks **A then B**; `child` locks **B then A**.
* `a_owner` and `b_owner` record which thread (by McMini id: main = 0,
  child = 1) currently holds each lock. They are only read and written
  while holding that lock, and they do not change the program's
  behaviour. They exist so that you will have something to print in GDB.

Now compare with the reference copy and build:

```sh
diff embrace.c lab00-deadly-embrace.c   # must print nothing
gcc -g3 -O0 -Wall -pthread -o embrace embrace.c
```

**Check:** `diff` prints nothing and `gcc` prints no warnings.
(`-g3 -O0` keeps every variable visible to GDB.)

## Step 2 — Run it natively

```sh
./embrace
```

Expected (the first two lines may come in either order):

```
main: I have both locks.
child: I have both locks.
*** Done.
```

Now run it 500 times, and count the runs that hang (`timeout` kills a run
after one second and returns status 124):

```sh
for i in $(seq 500); do timeout 1 ./embrace > /dev/null || echo HANG; done | grep -c HANG
```

**Check:** almost certainly `0`, or a handful at most. The deadlock is
real, but it needs one thread to be interrupted in a window a few
instructions wide. This is why testing alone does not find concurrency
bugs.

## Step 3 — Let McMini find it

```sh
mcmini -f -q -m15 ./embrace
```

`-f` stops at the first failure, `-q` hides the program's own output, and
`-m15` allows at most 15 thread operations per thread (plenty here).
Expected:

```
About to exec into ./embrace
TraceId 1, *** DEADLOCK DETECTED ***
THREAD BACKTRACE
 1. thread 0: starts
 2. thread 0: pthread_create(thr:1, _, _, _)
 3. thread 0: pthread_mutex_lock(mut:1)
 4. thread 1: starts
 5. thread 1: pthread_mutex_lock(mut:2)
0, 0, 0, 1, 1,
END
THREAD PENDING OPERATIONS
 * thread 0: pthread_mutex_lock(mut:2) [ Blocked ]
   thread 1: pthread_mutex_lock(mut:1) [ Blocked ]
END
***** Model checking completed! *****
*** DEADLOCK DETECTED ***
(Trace number (traceId): 1)
  Number of traces: 2
Total number of transitions: 15
Elapsed time: 0 seconds
```

**Check:** the five numbered transitions, the line `0, 0, 0, 1, 1,`, and
both threads `[ Blocked ]`.

### How to read it

| Output | Meaning |
|---|---|
| `TraceId 1` | McMini numbers the schedules (*traces*) it explores from 0. This is the second one. |
| `thread 0`, `thread 1` | McMini's thread ids: main is 0, then threads in creation order. |
| *transition* | One thread operation: `starts`, `pthread_create`, a lock, and so on. Ordinary statements between them (like `a_owner = 0;`) are not listed. |
| `mut:1`, `mut:2` | Mutexes, numbered in the order McMini first meets them. Here main locks `lock_a` first, and so `mut:1` is `lock_a` and `mut:2` is `lock_b`. Do not assume this in general; Step 7 shows how to check. |
| `0, 0, 0, 1, 1,` | The **trace sequence**: which thread performed each transition. It is the schedule's fingerprint; you will replay it in Step 6. |
| `THREAD PENDING OPERATIONS` | What each thread would do next. `*` marks the thread that would run next in this schedule. |
| `[ Blocked ]` | The thread cannot run until someone else acts. Every thread blocked = deadlock. |

In words: main created the child (2) and took `lock_a` (3). The child
started (4) and took `lock_b` (5). Now main wants `lock_b`, held by the
child, and the child wants `lock_a`, held by main. Neither can ever
proceed.

## Step 4 — Draw the wait-for graph

One node per thread, one arrow from each blocked thread to the thread it
is waiting for, labelled with what it waits on:

```
            waits for lock_b (mut:2)
   main  ──────────────────────────────▶  child
 (thread 0)                            (thread 1)
   ▲                                        │
   └────────────────────────────────────────┘
            waits for lock_a (mut:1)
```

A deadlock is a cycle in this graph. All four Coffman conditions hold:

| Condition | Where you see it |
|---|---|
| Mutual exclusion | A mutex has at most one owner. |
| Hold and wait | Each thread holds one lock (transitions 3 and 5) while waiting for another. |
| No preemption | Nobody can take a lock away from its owner. |
| Circular wait | The cycle above. |

Remove any one condition and the deadlock disappears. The usual fix
(Step 12) removes *circular wait*: that is principle D1.

## Step 5 — Why "2 traces" and "15 transitions"?

Ask McMini to print trace 0, the schedule it explored first:

```sh
mcmini -t0 -q -m15 ./embrace
```

Expected:

```
About to exec into ./embrace
*** -t or --trace requested.  Printing trace:
THREAD BACKTRACE
 1. thread 0: starts
 2. thread 0: pthread_create(thr:1, _, _, _)
 3. thread 0: pthread_mutex_lock(mut:1)
 4. thread 0: pthread_mutex_lock(mut:2)
 5. thread 0: pthread_mutex_unlock(mut:2)
 6. thread 0: pthread_mutex_unlock(mut:1)
 7. thread 1: starts
 8. thread 1: pthread_mutex_lock(mut:2)
 9. thread 1: pthread_mutex_lock(mut:1)
10. thread 1: pthread_mutex_unlock(mut:1)
11. thread 1: pthread_mutex_unlock(mut:2)
12. thread 1: exits
13. thread 0: pthread_join(thr:1, _)
0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 0,
END
THREAD PENDING OPERATIONS
 * thread 0: exits [ Done ]
   thread 1: exits [ Done ]
END
***** Model checking completed! *****
      (NO FAILURE DETECTED)
Number of traces: 1
Total number of transitions: 13
Elapsed time: 0 seconds
```

This is the "polite" schedule: main does everything, then the child does
everything. It has 13 transitions. McMini then *backtracked*: it kept the
first 3 transitions and asked "what if thread 1 ran next instead?". That
second schedule needed only 2 new transitions before it deadlocked.
13 + 2 = 15.

**Check:** 13 transitions, and `(NO FAILURE DETECTED)`.

## Step 6 — Replay the deadlock exactly

A trace sequence lets anyone (you, a TA, the grader) reproduce a schedule
exactly:

```sh
mcmini -q -m15 -t 0 -t '0, 0, 0, 1, 1,' ./embrace
```

`-t 0` together with `-t '<sequence>'` means "run exactly this schedule".
**Check:** the same deadlock report as in Step 3.

This is precisely what the grader's script does:

```sh
../tools/ctf-check.sh ./embrace '0, 0, 0, 1, 1,' deadlock
```

**Check:** it prints `PASS  ./embrace  [deadlock]`.

## Step 7 — Work out the source lines from the report

McMini's report names threads and objects by number. Turning it into
source lines is your job, and it is exactly what a location flag asks
for. Use only the Step 3 report and your listing.

**Which variable is each id?** Find the first line of `THREAD BACKTRACE`
that mentions it, and find that operation in the thread's code:

| Id | First appears in | That operation in the code | Meaning |
|---|---|---|---|
| `thr:1` | 2. thread 0: `pthread_create(thr:1, …)` | main's only create, line 27 | thread 1 runs `child()` |
| `mut:1` | 3. thread 0: `pthread_mutex_lock(mut:1)` | main's first lock, line 28 | `mut:1` is `lock_a` |
| `mut:2` | 5. thread 1: `pthread_mutex_lock(mut:2)` | the child's first lock, line 13 | `mut:2` is `lock_b` |

**Where is each blocked thread stuck?** Each operation in `THREAD PENDING
OPERATIONS` is one call in that thread's code:

| Blocked thread | Pending operation | The call in the code | Line |
|---|---|---|---|
| thread 0 (main) | `pthread_mutex_lock(mut:2)` | main's lock of `lock_b` | 30 |
| thread 1 (child) | `pthread_mutex_lock(mut:1)` | the child's lock of `lock_a` | 15 |

Lines 30 and 15 make up the location flag you will submit in Step 11.
In Step 8 you will confirm them with `mcmini where`.

## Step 8 — Look inside the deadlock with mcmini-gdb

`mcmini-gdb` takes the same arguments as `mcmini`. It first searches for
the failure, then replays it inside GDB:

```sh
mcmini-gdb -f -q -m15 ./embrace
```

It prints a faster command to reuse next time, like this:

```
** Running: .../mcmini-gdb -m15 -t 0 -t'0, 0, 0, 1, 1, ' ./embrace
```

At the `(gdb)` prompt (comments after `#` are for you, do not type them):

```
(gdb) set pagination off
(gdb) mcmini forward end              # run to the end of the trace
(gdb) mcmini printPendingTransitions  # same as Step 3: both Blocked
(gdb) print a_owner
$1 = 0
(gdb) print b_owner
$2 = 1
```

Main (0) holds `lock_a` and the child (1) holds `lock_b`: the cycle from
Step 4, read straight out of memory. Now see where each thread is
stopped:

```
(gdb) info threads
(gdb) thread 1                        # GDB thread 1 = McMini thread 0 (main)
(gdb) mcmini where                    # ends in main () ... embrace.c:30
(gdb) thread 2                        # GDB thread 2 = McMini thread 1 (child)
(gdb) mcmini where                    # ends in child (...) ... embrace.c:15
```

**Check:** lines 30 and 15, the lines you worked out in Step 7. This is
how you confirm every location flag: for a blocked thread, the innermost
frame in your own code is the line it is stuck on.

> **Numbering trap:** GDB counts threads from 1, McMini from 0. McMini
> thread *k* is GDB thread *k+1*. `info threads` may show them as `2.1`,
> `2.2` (inferior 2); `thread 1` and `thread 2` still work.

Why can you print `a_owner = 0` when the trace never mentions that line?
McMini stops each thread **before** its next transition. After main's
lock of `lock_a` (transition 3), main ran on through line 29
(`a_owner = 0;`) and stopped just before line 30. Everything a thread did
since its last transition has already happened.

Now step back one transition, to the moment that decided everything:

```
(gdb) mcmini back 1
(gdb) mcmini printTransitions         # transitions 1-4 have run
(gdb) mcmini printPendingTransitions  # both threads Enabled, both want mut:2
(gdb) print a_owner
$3 = 0
(gdb) print b_owner
$4 = -1
```

`lock_b` is free and **both** threads are about to lock it. If main gets
it, all is well. If the child gets it, deadlock. That is the whole bug in
one picture.

(`mcmini back` restarts the program and re-executes it. So GDB's thread
names change, for example to `3.1` and `3.2`. Type `quit` to leave.)

## Step 9 — Steer McMini: "what if main wins?"

Change the last entry of the sequence from `1` to `0` (main locks
`lock_b` instead of the child) and let McMini continue from there:

```sh
mcmini -m15 -v -v -t '0, 0, 0, 1, 0' ./embrace
```

Without `-t 0`, the sequence is a *prefix*: McMini runs it and then
explores what follows. **Check:** this trace sequence near the end of the
output, and both threads `exits [ Done ]`:

```
0, 0, 0, 1, 0, 0, 0, 1, 1, 1, 1, 1, 0,
```

You can do the same inside GDB:
`mcmini-gdb -m15 -t '0, 0, 0, 1, 0, ' ./embrace`, then
`mcmini forward 5` and `mcmini printPendingTransitions`: main is no
longer blocked.

## Step 10 — See every schedule

```sh
mcmini -q -v -a -m15 ./embrace 2>/dev/null | grep '^TraceId'
```

`-a` keeps searching after the deadlock. Expected:

```
TraceId 0:  0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 0,
TraceId 1, *** DEADLOCK DETECTED ***
TraceId 1:  0, 0, 0, 1, 1,
TraceId 2:  0, 0, 1, 1, 1, 1, 0, 1, 0, 0, 0, 1, 0,
```

Three kinds of schedule: main gets both locks first (0); the deadly
embrace (1); the child gets both locks first (2). Why not more? McMini
skips schedules that differ only in the order of *independent*
operations. For example, "main locks `lock_a`, then the child locks
`lock_b`" ends in the same state as the reverse order, and so McMini
explores only one of them.

**Check:** exactly one of the traces is a deadlock.

Bonus: run `mcmini -t 2 -v -v -q -m15 ./embrace`. In trace 2 the child
reaches a lock first. Which `mut:` number does `lock_b` get in this
trace? (This is why you work out the ids again for each trace you read.)

## Step 11 — Capture the practice flags

This is how every lab will ask for answers. Work these out yourself,
then open the answers.

* → TRACE: the trace sequence of the deadlock.
* LOCATION flag `FLAG{LAB0-<main>-<child>}`: the line where each
  blocked thread is stuck, main first.
* GDB flag `FLAG{LAB0-<a_owner>-<b_owner>}`: the values of the two
  globals at the moment of deadlock.
* PRINCIPLE: once you hold a flag, name one principle from
  `../PRINCIPLES.md` that the program breaks and your fix in Step 12
  restores. If two principles apply and one refines the other, name the
  more specific one.

<details><summary>Check your answers</summary>

* → TRACE `0, 0, 0, 1, 1,`
* LOCATION `FLAG{LAB0-30-15}`
* GDB `FLAG{LAB0-0-1}`
* PRINCIPLE **D1** (one global lock order). D2 refines D1, but D2 is
  about orders computed from changing data, which is not the issue here.
</details>

A filled-in submission (see `SUBMISSION-TEMPLATE.md`) would look like
this:

````
### Lab 0   Flag: FLAG{LAB0-30-15}

Reproduce:
    mcmini -q -m15 -t 0 -t '0, 0, 0, 1, 1,' ./embrace

What happens: main locks lock_a (line 28). Before main can lock lock_b,
the child starts and locks lock_b (line 13). Main then blocks on lock_b
(line 30) and the child blocks on lock_a (line 15): each holds the lock
the other needs, a cycle in the wait-for graph.

Principle: D1 (one global lock order).
Where it was violated: transitions 3 and 5. Main took lock_a first and
the child took lock_b first, two different orders for the same two
locks.
How the fix restores it: the child now locks lock_a before lock_b, the
same order as main. With one global order, a cycle is impossible.
McMini, full search: (NO FAILURE DETECTED).
````

## Step 12 — Fix it and prove it

Copy your program and make the child lock in the same order as main:

```sh
cp embrace.c embrace-fixed.c
```

In `child()`, swap the two lock/owner pairs (and, to keep things tidy,
the two unlock pairs), so that the child locks `lock_a` first. Compare with
the reference fix and build:

```sh
diff embrace-fixed.c lab00-deadly-embrace-fixed.c   # only comments should differ
gcc -g3 -O0 -Wall -pthread -o embrace-fixed embrace-fixed.c
mcmini -q -m15 ./embrace-fixed
```

**Check:** `(NO FAILURE DETECTED)`, with no `-f` needed and no failing
trace. McMini searched every distinct schedule (you should see a small
number of traces, probably 2: either main or the child takes `lock_a`
first) and none deadlocks. That is a proof for this program, which no
number of native test runs can give you.

Other fixes, and their costs:

* **One big lock** around both: correct, but the two locks no longer
  allow any concurrency.
* **Try-lock and back off** (`pthread_mutex_trylock`, release, retry):
  avoids the deadlock but invites *livelock*, in which both threads keep
  backing off forever. Principle G1 in `../PRINCIPLES.md` is about exactly that.

## Step 13 — You are ready for Lab 1 if…

* [ ] Your `diff` in Step 1 printed nothing.
* [ ] McMini found the deadlock with trace sequence `0, 0, 0, 1, 1,`.
* [ ] You can say what each line of the Step 3 report means.
* [ ] You replayed the deadlock with `-t 0 -t '…'` and `ctf-check.sh`.
* [ ] From the report alone, you worked out that `mut:1` is `lock_a`,
      `mut:2` is `lock_b`, and the blocked threads are stuck on lines 30
      and 15.
* [ ] In `mcmini-gdb` you confirmed lines 30 and 15 with `mcmini where`,
      printed `a_owner = 0` and `b_owner = 1`, and went back one
      transition.
* [ ] You steered McMini with a trace prefix.
* [ ] Your fixed version gives `(NO FAILURE DETECTED)`.

Next: `../part1-atomicity/README.md`.

---

## Troubleshooting

| Symptom | Fix |
|---|---|
| `mcmini: command not found` | `export PATH=$HOME/mcmini:$PATH` (see the top-level README). |
| `mcmini-gdb` complains about Python | Install a GDB built with Python support (the distribution's `gdb` package normally is). |
| GDB shows no source lines or `print` fails | You compiled without `-g3 -O0`. Rebuild exactly as in Step 1. |
| Line numbers differ from this lab | Your `embrace.c` differs from the reference: run the Step 1 `diff`. |
| Different trace numbers, or a different number of traces | Check that you used `-m15` and the same flags. Small differences between McMini versions are possible; the trace sequence `0, 0, 0, 1, 1,` and both threads blocked must match. |
| McMini prints the program's output in the middle of its own | You left out `-q`. Harmless. |
