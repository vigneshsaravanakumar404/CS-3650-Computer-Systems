# EC — McMini Principles CTF
**Score:** 1275/1275 automated (flags 775, fixes 500); principle points pending instructor review · **Topics:** atomicity, ordering, semaphores, deadlock, condition variables, model checking with McMini

Extra credit: Labs 1–10 of the McMini Principles capture-the-flag. Each lab is a small multithreaded C program with
a concurrency bug. For each one I used the McMini model checker to make the bug happen on demand and captured its
flags (printed flags, or the line numbers where blocked threads are stuck), named the principle from
`PRINCIPLES.md` that the program breaks, and fixed it with the smallest change that McMini's full search verifies.
Lab 8's deadlock depends on reads McMini cannot see, so its schedule was built by hand.
Handout: the course-provided [README.md](README.md).

| Lab | Principle | Fix |
|---|---|---|
| 1 Split Personality | A2 | One critical section for the whole read-add-write |
| 2 The Auditor | A3 | Auditor holds all three account locks while it reads |
| 3 A Mutex Is Not a Clock | B1 | Semaphore so the scheduler waits for the config |
| 4 Did You Hear That? | E1 | `ready` predicate and a `while` loop |
| 5 The Doorman | C1 | Doorman starts at `N - 1` |
| 6 Full House | C2 | Wait for a slot before taking the mutex |
| 7 Last One Out | D3 | Unlock before `pthread_join` |
| 8 Bank Run | D2 | Lock accounts in index order |
| 9 Just One Int | E2 | Set `done` and signal under the mutex |
| 10 Wake Me Up Before You Go | E3 | `if` becomes `while` |

| File | What it is |
|---|---|
| `fixes/` | Fixed copies of Labs 1–10 (my changes) |
| `submission.json` | Flags, trace sequences, principles (my answers) |
| `mcmini-principles/` | Course-provided labs, `PRINCIPLES.md`, tools |
