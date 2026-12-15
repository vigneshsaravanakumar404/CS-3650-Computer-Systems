# McMini Principles CTF

(CTF stands for *capture the flag*; section 4 explains the idea.)

Sixteen small C programs, each built around one principle of thread
synchronization. In every lab you first make a concurrency bug happen
on demand with the **McMini** model checker, and capture the flag it
leaves behind. Then you name a principle that the program breaks, show
where your trace breaks it, and fix the program by restoring that
principle.

The complete list of principles is in **`PRINCIPLES.md`**. You get it
before you start, and you will use it in every lab: the bugs teach you
what goes wrong when a principle is ignored, and the principles tell
you how to write code that cannot fail that way.

<!-- This is a companion to the *McMini Concurrency CTF*, a larger set of
challenges that surveys many more kinds of multithreaded bugs. McMini
Principles uses fewer labs, chosen and ordered to teach the principles. -->

After setting up (section 1), do the warm-up in section 2. Section 3
lists the parts and their labs.

**For the Extra Credit assignment, only Labs 1-10 are evaluated.  Also, while 
the printed and location flags are checked, the GDB flags are not.**

---

## 1. Setup

You need Linux on x86-64 with `gcc`, `make`, and `gdb` (with Python
support; any recent distribution GDB has it).  Either GitHub Codespaces, WSL2
on Windows, or the Docker container posted to Piazza at the beginning
of the semester should work fine for this.  **Parts 6 and 7 are not
assigned**, but if you want to try them, you also
need `clang` and the LLVM development packages (`llvm llvm-dev clang` on
Debian/Ubuntu, `llvm-devel` on Red Hat-based systems).

**Install McMini** (once):

**Do not commit mcmini to your repository!**
```sh
git clone https://github.com/mcminickpt/mcmini.git mcmini
cd mcmini
./configure
make -j8
export PATH=$PWD/mcmini:$PATH  # put this in your ~/.bashrc
```


**[OPTIONAL: Parts 6-7 are not part of the extra credit asssignment]**

**For Parts 6–7**, also build McMini's LLVM plugin (once):

```sh
cd mcmini && make -f Makefile_llvm && make -f Makefile_llvm check
```

**Build the labs:**

```sh
cd mcmini-principles
make                            # builds every lab with -g3 -O0
make MCMINI_DIR=[full path to directory with mcmini executable]       # if McMini is not in ~/mcmini
```
<!--
If your instructor gave you a personal salt, install it before you start
(your flags are only valid for your salt):

```sh
make salt SALT=0x1a2b3c4d       # writes common/salt.h and rebuilds
```
-->
---

## 2. Warm up

Before Lab 1, do these three things, in this order:

1. **Read McMini's first tutorial, "Tutorial: Running McMini"**, and only
   that one for now:
   <https://mcmini-doc.readthedocs.io/usage/tutorial-basic.html>.
   It shows how McMini explores a small program's thread schedules and
   how `mcmini-gdb` steps through a deadlock. Try its commands as you
   read.
2. **Do Lab 0** (`lab00-practice/README.md`). It is a fully worked
   example of the classic two-mutex deadlock that walks you through every
   tool used in these labs, with the output you should expect at each
   step, and it shows you how to name a principle.
3. **Read `PRINCIPLES.md`** from start to finish.

---

## 3. The parts and their labs

| Part | Theme | Labs |
|---|---|---|
| 0 | Warm-up (a worked example: type it in, check your results) | 0 |
| 1 | Atomicity: what a mutex protects | 1, 2★ |
| 2 | Ordering: making one thing happen before another | 3, 4 |
| 3 | Counting: semaphores as resources | 5, 6 |
| 4 | Deadlock: lock discipline | 7, 8★ |
| 5 | Condition variables | 9, 10 |
|  | **Below not evaluated for Extra Credit** | |
| *6* | *Memory: data races (LLVM-instrumented builds)* | *11, 12★, 13* |
| *7* | *Capstone: principles together* | *14, 15★* |

★ marks an advanced lab, whose McMini trace is hard to read on its own:
you will step through it in `mcmini-gdb` and print the variables that
explain the bug.

A part's theme does not give away the answer. In any lab, the principle
the program breaks may come from any section of `PRINCIPLES.md`.

Each part's directory has its own README with that part's labs, flags
and hints.

---

## 4. Flags, principles and deliverables

**What is a flag?** This format borrows its name from *capture-the-flag*
contests in computer security. In those contests the organizers hide
secret strings, called **flags**, inside deliberately vulnerable
programs. A flag only becomes visible to someone who has found and
exploited the weakness, and so submitting it proves you did the work
rather than guessed.

Here the weaknesses are concurrency bugs. Each lab's program holds flags
that you can only obtain by making its bug actually happen and examining
it: some the program prints at the moment it goes wrong, others you read
from McMini's report or from GDB at the moment of the bug. A flag looks
like `FLAG{LAB1-9c41e07a}`, where `LAB1` names the lab and the rest is
what you found. If your instructor gave you a personal salt (see
Setup), your printed flags differ from your classmates'.

**The order matters.** In every lab:

1. **Capture a flag**, with the trace sequence that produces it.
2. **Then name a principle** that the program breaks and your fix
   restores, from `PRINCIPLES.md`. This
   earns credit only after you have captured at least one of that lab's
   flags. Name exactly one principle; if two apply and one refines the
   other, name the more specific one (the rules are at the top of
   `PRINCIPLES.md`). Say where your trace violates it, and how your fix
   restores it.
3. **Fix the program**, and let McMini verify the fix.

| Label | What | How you get it |
|---|---|---|
| **PRINTED** | Printed flag `FLAG{LAB1-9c41e07a}` | The program prints it when its own correctness check fails. Run McMini *without* `-q` so that you can see it. |
| **LOCATION** | Location flag `FLAG{LAB0-30-15}` | For a deadlock or crash: the line numbers (in the lab's `.c` file) where each stuck thread is blocked, in increasing McMini thread order (thread 0, main, first). Work them out from McMini's report (section 5, step 4), then confirm each line with `mcmini where` in `mcmini-gdb`. When a thread is blocked inside a helper function, give the helper's line: the innermost frame in the program's own code. |
| **GDB** | GDB flag `FLAG{LAB0-0-1}` | Values of variables at the moment of the bug, read with `print` inside `mcmini-gdb`. Only the ★ labs have these. |
| **PRINCIPLE** | One principle from `PRINCIPLES.md` | Named after you capture a flag, with where your trace violates it and how your fix restores it. |
| **→ TRACE** | Trace sequence (not a flag) | Required with every flag, as proof; not scored separately. |
| **✓ FIX** | Fix (not a flag) | A patched copy of the program for which McMini's full search reports no failure. |

### Scoring

 
Each entry in the "Flags" column is one flag and the points it is worth
when you capture it. For example, "PRINTED 50 + PRINTED 75" means the lab
hides two printed flags: 50 points for one and 75 points for the other.
The PRINCIPLE column counts only if you captured at least one of the
lab's flags. The last column gives the points for a fix that McMini
verifies.

| Lab | Flags (points for each) | PRINCIPLE (points) | ✓ FIX (points) |
|---|---|---|---|
| 0 The Deadly Embrace (warm-up) | ungraded: answers included | – | – |
| 1 Split Personality | PRINTED 50 + PRINTED 75 | 50 | 50 |
| 2★ The Auditor | PRINTED 50 + PRINTED 50 + PRINTED 100 + GDB 75 | 50 | 50 |
| 3 A Mutex Is Not a Clock | LOCATION 50 | 50 | 50 |
| 4 Did You Hear That? | LOCATION 50 | 50 | 50 |
| 5 The Doorman | LOCATION 50 | 50 | 50 |
| 6 Full House | LOCATION 50 + LOCATION 50 | 50 | 50 |
| 7 Last One Out | LOCATION 50 | 50 | 50 |
| 8★ Bank Run | LOCATION 50 + GDB 100 | 50 | 50 |
| 9 Just One Int | LOCATION 50 | 50 | 50 |
| 10 Wake Me Up Before You Go | PRINTED 50 | 50 | 50 |
| |**Below not evaluated for Extra Credit** | | | 
| 11 The Decoy | PRINTED 50 | 50 | 50 |
| 12★ Torn Snapshot | PRINTED 50 + PRINTED 50 + GDB 75 | 50 | 50 |
| 13 Benign, They Said | LOCATION 50 | 50 | 50 |
| 14 The Pipeline | LOCATION 50 + PRINTED 50 + PRINTED 50 + GDB 75 | 50 for each of its three bugs | 100 |
| 15★ Writer's Block | LOCATION 50 + GDB 100 | 50 | 50 |

<!--
### Bonus: trace golf

In golf, the lowest score wins. Here your golf score for a failure is the
length of your trace sequence: the number of entries in it. You can
often shorten a trace sequence by limiting how far McMini lets threads
run, with `-m` and `-M` (see "Using `-m` and `-M`" below). For each
failure, the shortest trace sequence submitted in the class earns +25
points. A golf entry counts only if its trace sequence passes the same
replay as any other submission (`tools/ctf-check.sh`).

**To be eligible,** write all of your golf scores in a file named
`README.golf` and submit it with your other files. Use one line per
failure: the lab, the flag or kind of failure, the length, and the
trace sequence. For example, for the practice lab:

```
Lab 0   deadlock   5   0, 0, 0, 1, 1,
```
-->
**Using `-m` and `-M`.** By default, McMini tries threads in
lexicographic order: thread 1 executes until it blocks, then thread 2, and
so on. If a thread does not block, McMini explores its transitions
exhaustively before moving to the next thread, unless `-m` is used to
bound the depth.

One can also limit the total number of transitions by all threads during
a single trace by `-M`. A good general strategy is to raise the value for
`-m` on each execution of `mcmini` until a bug is seen. But if the
execution of `mcmini` takes too long, then reduce the value of `-M`. (Its
default is very large.) For the details, see the `-m` and `-M` options in
the McMini manual:
<https://mcmini-doc.readthedocs.io/#mcmini-man-page>

---

## 5. The hunter's loop

1. **Run it natively** a few hundred times. Notice how rarely (if ever)
   it fails. That is the whole point.
   `for i in $(seq 500); do ./prog; done 2>&1 | sort | uniq -c`
2. **Run McMini:** `mcmini -f ./prog`. It explores schedules in a fixed
   order and stops at the first failure (deadlock, assertion failure,
   segfault, or, for instrumented builds, data race).
3. **Read the report.** `THREAD BACKTRACE` is the schedule, one thread
   operation (*transition*) per line. The line of numbers under it is the
   trace sequence. `THREAD PENDING OPERATIONS` shows what each thread
   would do next and whether it is `Enabled`, `Blocked`, or `Done`; the
   `*` marks the thread that would run next.
4. **Map the report to the code.** `mut:1`, `sem:2`, `cond:1`, `thr:3`
   are numbered in the order McMini first meets each object in that
   schedule, not by variable name. To find out which variable an id is,
   find the first line of `THREAD BACKTRACE` that mentions it, note which
   thread performed it and what operation it was, and find that operation
   in the thread's code. For a deadlock, do the same for each
   `[ Blocked ]` thread in `THREAD PENDING OPERATIONS`: its pending
   operation is one call in its code, and that call's line is what a
   location flag asks for. Then confirm in `mcmini-gdb`:
   `mcmini forward end`, switch to the thread, and `mcmini where` shows
   the line where it is stopped.
5. **Steer.** Edit the trace sequence ("what if thread 2 ran here instead
   of thread 1?") and replay it with `-t`. Leave off `-t 0` to treat the
   sequence as a prefix and let McMini explore what follows.
6. **Explain** the bug in plain words: which threads, which operations,
   in which order, and why that order breaks the program.
7. **Fix** it in a copy, then **verify**: let McMini search everything
   (`mcmini fixes/[program_name]`) and confirm *no failure detected*.

> **Why McMini sometimes says "no bug" when there is one.** McMini can
> switch threads only at a transition: a pthread, semaphore or
> condition-variable call, or a thread starting or exiting. The code
> between two transitions runs in one piece, right after the earlier
> transition. So a bug that needs a thread switch *between two ordinary
> memory accesses* is invisible to it, until Part 6 shows you how to
> make memory accesses into transitions too.
-->
---

## 6. McMini cheat sheet

| Command | What it does |
|---|---|
| `mcmini -f ./prog args` | Search schedules; stop at the first failure (the default). |
| `mcmini -q ...` | Quiet: hide the program's own output. **Omit it when you want to see a printed flag.** |
| `mcmini -v ./prog` | Print the trace sequence of every schedule explored. `-v -v` prints every transition too. |
| `mcmini -a ./prog` | Keep searching after a failure (find all of them). |
| `mcmini -t 5 ./prog` | Stop after trace number (traceId) 5 and print it. |
| `mcmini -t 0 -t '0, 0, 1, 1,' ./prog` | Replay exactly this one schedule. |
| `mcmini -t '0, 0, 1,' ./prog` | Explore only schedules that *start* with this prefix. |
| `mcmini -m 20 ./prog` | At most 20 transitions per thread. Smaller = faster, shorter traces, but too small hides the bug. |
| `mcmini -M 60 ./prog` | At most 60 transitions per schedule. |
| `mcmini --continue-after-data-race ...` | (Instrumented builds) keep going after reporting a race. |
| `tools/ctf-check.sh ./prog '<seq>' deadlock` | Replay a trace sequence the way the grader will. Also `assert`, `segv`, `race`, or a literal `FLAG{...}`. |

> **Stuck?** If you have trouble finding a bug, `mcmini-annotate -t '<seq>'
> ./prog` prints the same trace with the function, file and line of every
> transition. That extra information may help you discover what is going
> on. (It needs McMini built with `./configure --enable-debug`.)

---

## 7. mcmini-gdb cheat sheet

Start it with exactly the same arguments you gave `mcmini`:
`mcmini-gdb -f ./prog` (it first searches, then replays the failing
trace inside GDB, and prints the faster `-t` command line to reuse).

| Command | What it does |
|---|---|
| `mcmini help` | List the McMini commands (`mcmini <TAB>` also works). |
| `mcmini forward` / `mcmini forward 7` / `mcmini forward end` | Run to the next transition / 7 transitions ahead / the end of the trace. |
| `mcmini back` / `mcmini back 3` | Go back by re-executing from the start. |
| `mcmini printTransitions` | The transitions executed so far, numbered. |
| `mcmini printPendingTransitions` | Each thread's next transition and whether it can run. |
| `mcmini where` | Backtrace without McMini's internal frames. For a blocked thread, the innermost frame in your own code is the line it is stuck on: use this to confirm location flags. |
| `info threads`, `thread 3` | List / switch threads. |
| `bt`, `up`, `down`, `frame function transfer` | Move between stack frames to reach a function's locals. |
| `info locals`, `print x`, `print balance`, `print *q`, `print door` | Look at locals and globals (arrays and structs print whole). |
| `break ctf_fail` then `continue` | Stop at the exact moment a correctness check fails. |
| `layout src` (or Ctrl-X a), `focus cmd` / `focus src` (Ctrl-X o) | Full-screen source view. |
| `set pagination off`, `set print address off` | Less noise. |

> **Two numbering traps.**
> (1) McMini numbers threads from **0** (main is thread 0); GDB numbers
> them from **1**, and so McMini thread *k* is GDB thread *k+1*.
> (2) `mcmini back` restarts the program in a new GDB *inferior*, and so GDB
> thread names change from `2.1, 2.2, …` to `3.1, 3.2, …`. The number
> after the dot is still McMini id + 1.

> **Where are the variables?** McMini stops a thread *before* its next
> transition. Everything the thread computed since its previous
> transition (a comparison, a local copy of a global) has already
> happened, and so you can print it.

---

## 8. Submitting to Gradescope

<!-- Use `SUBMISSION-TEMPLATE.md`: one block per flag, with the flag and the
exact command that reproduces it (including the trace sequence and any
program arguments), then one block per lab with the principle. --> 
Use the template below to create `submission.json`.  
Put all the fixed programs in a single `fixes/` directory with the lab's file name. 
<!-- If you want
trace-golf points, also submit `README.golf` (see "Bonus: trace golf" in
section 4). 
-->

The `submission.json` holds your flag claims, principle explanations, and paths to
fixed source files. The data for each lab is written in a separate `{}` section 
in `flags`, `principles`, and `fixes`. 

```json
{
  "flags": [
    {
      "lab": 1,
      "kind": "printed",
      "flag": "FLAG{LAB1-your-hash}",
      "trace": "<captured trace sequence>"
    }
  ],
  "principles": [
    {
      "lab": 1,
      "id": "REPLACE_WITH_PRINCIPLE_ID",
      "where": "Name the trace transitions that violate the principle.",
      "how": "Explain how the fix restores it."
    }
  ],
  "fixes": [
    {
      "lab": 1,
      "source": "fixes/lab01-split-personality.c"
    }
  ]
}
```

Printed flags are validated against replayed program output. GDB flags are not checked. 
Principle IDs and non-empty explanations are
checked automatically.  McMini rebuilds the files in `fixes/` and searches them. A
complete run expects every scored flag, a principle for each
lab/bug, and one fixed source file for each Lab 1–10; missing entries are
reported as incomplete.

<!-- Printed flags are validated against replayed program output. Location and
GDB values are checked against the instructor rubric and their traces
are replayed; whether the trace proves that exact location/value still
needs instructor review. Principle IDs and non-empty explanations are
checked automatically, but explanation correctness needs human review.
Fixes are rebuilt and searched by McMini; Labs 11–14 use LLVM-instrumented
builds. It reports objective flag/fix points; point values in a partially
captured flag group and principle points are left for instructor review. A
complete run expects every scored flag, a principle for each
lab/bug, and one fixed source file for each Lab 1–15; missing entries are
reported as incomplete. 
-->

**Students should upload a ZIP containing
`submission.json` at its root, plus the `fixes/` subdirectory with its contents.**
Do not upload binaries or compilation artifacts, the mcmini directory, or the mcmini-principles directory. 

## 9. References

* McMini documentation: <https://mcmini-doc.readthedocs.io/>
* M. Pirtle, L. Jovanovic, G. Cooperman, "McMini: A Programmable
  DPOR-based Model Checker for Multithreaded Programs," *The Art, Science,
  and Engineering of Programming* 8(1), 2024.
* `tools/chaos.c`: an optional "schedule shaker" for native runs. It adds
  random delays at the same points McMini treats as transitions. Compare
  how many shaken native runs a bug needs with how fast McMini finds it.
  Build it with `make tools`.
