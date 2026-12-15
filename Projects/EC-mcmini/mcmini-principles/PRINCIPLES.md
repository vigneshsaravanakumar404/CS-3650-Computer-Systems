# Principles of Thread Synchronization

Read this page before Lab 1, and keep it open while you work. Every bug
in these labs breaks at least one of the principles below. After you
capture a lab's flag, you will name a principle that the program breaks
and your fix restores.

## Four kinds of bugs

Almost every concurrency bug is one of four kinds:

* **Atomicity violation:** steps that should appear indivisible are
  interleaved with another thread's steps.
* **Order violation:** an event that must come first does not.
* **Deadlock:** threads wait for each other in a cycle, and none can
  proceed.
* **Data race:** two threads access the same variable, at least one of
  them writes it, and nothing orders the two accesses.

Two rarer kinds are about progress: **livelock** (threads keep running
but none makes progress) and **starvation** (one thread waits forever
while others proceed).

Studies of real bugs bear this out: in one well-known study of
concurrency bugs in large open-source programs (Lu, Park, Seo and Zhou,
ASPLOS 2008), about 97% of the non-deadlock bugs were atomicity
violations or order violations.

## How to name a principle

1. Name **exactly one** principle: one that the original program
   breaks and that your fix restores. (A principle the original program
   never broke, or one your fix does not restore, does not count.)
2. Some principles **refine** another one: they are a more specific case
   of it, marked "*refines X*" below. If a principle and a principle
   that refines it both apply, name the more specific one. Refinement
   chains: if A4 refines A1, and A1 refines F1, then A4 is more specific
   than F1 too.
3. If two principles apply and neither refines the other, either one is
   accepted.
4. Show that it applies:
   * **where** your trace violates it (point to transition numbers);
   * **how** your fix restores it (one sentence).

A principle named without a link to your trace earns nothing, and so
does a generic statement such as "use locks correctly".

---

## A. Atomicity: "these steps must appear indivisible"

**A1. Name the guard.** Every shared variable has exactly one mutex that
guards it. Read and write the variable only while holding that mutex.
*Refines F1.*

**A2. Guard the invariant, not the access.** A critical section spans a
whole update: from the moment an invariant may become false until it
holds again. A check-then-act sequence, or a read-modify-write
sequence, belongs in a single critical section. Locking each access
separately is not enough.

**A3. One invariant, all its guards.** An invariant that involves
variables with different guards must be read or updated while holding
all of those guards at once (acquired in the global order, D1), or else
the variables must share a single guard. *Refines A2.*

**A4. Readers need the guard too.** A thread that only reads can still
see a broken invariant if it reads outside the critical section.
*Refines A1.*

## B. Ordering: "this must happen before that"

**B1. Mutual exclusion is not ordering, and timing is not ordering.** A
mutex says "not at the same time", never "this first". A `sleep()`
promises nothing. To make event X in one thread happen before event Y
in another, use a signal:
* a semaphore initialized to 0: `sem_post()` after X, `sem_wait()`
  before Y;
* a condition variable with a predicate (see part E);
* `pthread_create()` (everything before it happens before the new
  thread starts) or `pthread_join()` (everything the thread did happens
  before the join returns).

**B2. Choose the signal by its memory.** A semaphore remembers a post
made before anyone waits. A condition variable forgets a signal sent
while nobody waits. A one-time event ("loading is done") fits a
semaphore. A state that can change back and forth fits a condition
variable with a predicate. *Refines B1.*

## C. Counting: semaphores as resources

**C1. A semaphore counts something real.** Its value is the number of
available units of some resource. Its initial value is how many units
exist at the start, and choosing that value is a correctness argument,
not a tuning knob.

**C2. Resource first, then lock.** Wait on a counting semaphore before
taking the mutex that protects the resource, never while holding it.
*Refines D3.*

## D. Deadlock freedom: lock discipline

**D1. One global lock order.** Give the locks a single global order, and
acquire them in that order everywhere.

**D2. The order is fixed.** The order must depend only on unchanging
properties of the locks (a rank, an index), never on data that can
change. *Refines D1.*

**D3. Never wait while holding.** Never block on another thread while
holding a lock that the other thread may need. Blocking includes
`pthread_join()`, `sem_wait()`, and `pthread_cond_wait()` on a
different mutex.

**D4. Locks are scoped.** Acquire and release a lock in the same
function, release locks in the reverse order of acquiring them, and do
it on every path, including early returns and error paths.

**D5. Count the waiters.** A lock's policy can add wait edges. In a
writer-preferred reader-writer lock, a writer that is only *waiting*
already blocks new readers. When you draw a wait-for graph, treat such
a waiting writer as if it held the lock. *Refines D3.*

## E. Condition variables

**E1. Wait for a predicate, never for a signal.** Wait for a condition
on shared state, checked in a loop. Never assume a signal will arrive
after you start waiting. *Refines B2.*

**E2. The predicate is guarded.** Change the variables of a predicate
only while holding the condition variable's mutex, and signal after
changing them. *Refines A1.*

**E3. Re-check after waking.** Waking up is a hint, not a promise.
Another thread may run first and change the state. Wait in a `while`
loop, never under an `if`.

**E4. Wake every waiter the change can release.**
`pthread_cond_signal()` wakes one waiter. Use it only when the change
lets exactly one waiter proceed and every waiter on that condition
variable waits for the same predicate. When a change can release
several waiters (closing a queue, opening a barrier), or when waiters
wait for different predicates on one condition variable, use
`pthread_cond_broadcast()`, or one condition variable per predicate.

**E5. Don't reuse a predicate across rounds.** When shared state is
reset for reuse (a barrier used again and again), wait for a generation
number that only increases, not for the state itself.

## F. Memory: data races

**F1. Order every conflicting access.** Two accesses to the same
variable from different threads, at least one of them a write, need a
happens-before edge between them: a lock, `pthread_create()` or
`pthread_join()`, a semaphore, or atomic operations with
release/acquire ordering.

**F2. There is no benign data race.** In C and C++, a data race is
undefined behavior, even when no interleaving you can test goes wrong.
Compilers and weakly ordered processors (ARM, RISC-V) may reorder
accesses in ways that sequentially consistent testing never shows.
*Refines F1.*

**F3. No report is not proof.** Know what your tool can see. McMini
switches threads only at thread operations, its LLVM plugin adds reads
and writes of global variables, and it explores only sequentially
consistent executions. *(An insight about testing, not about code: it
is never the answer to "which principle does the program break?".)*

## G. Progress

**G1. Back-off needs asymmetry.** Threads that back off and retry in
step with each other can livelock. Break the symmetry: randomized
delays, a fixed priority, or a turn variable.

**G2. Preference policies trade risks.** A policy that favors one kind
of thread (readers over writers, or the reverse) can avoid one problem
and create another, such as starving the other kind.

---

### Refinements at a glance

| Principle | Refines |
|---|---|
| A1 | F1 |
| A3 | A2 |
| A4 | A1 |
| B2 | B1 |
| C2 | D3 |
| D2 | D1 |
| D5 | D3 |
| E1 | B2 |
| E2 | A1 |
| F2 | F1 |
