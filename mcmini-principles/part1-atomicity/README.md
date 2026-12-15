# Part 1 — Atomicity: what a mutex protects

A mutex lets one thread at a time into a critical section. That much is
easy. The hard question is what belongs *inside* the critical section.
Both programs in this part lock every single access to their shared
data, and both are still wrong.

**After a flag:** name a principle that the program breaks and your fix
restores (see `../PRINCIPLES.md` and section 4 of the top-level README),
then fix the program and verify the fix with McMini.

---

## Lab 1: Split Personality

Alice deposits $100 and Bob deposits $50 into a shared account. Every
access to `balance` holds the account lock. The final balance should be
$150.

```sh
for i in $(seq 1000); do ./lab01-split-personality; done | sort | uniq -c
mcmini -f ./lab01-split-personality
```

**Flags:** two different wrong outcomes, each a PRINTED flag.
`mcmini -f` hands you one. For the second, *steer* McMini: take the trace
sequence of the first failure and edit it to swap the roles of Alice
(thread 1) and Bob (thread 2).

**Try this first (not graded):** lock around `b = b + amount;` too, so
that every line of `deposit()` holds the lock at some point. Does McMini
still find a failure? Why?

<details><summary>Hint</summary>

Draw a timeline of the critical sections (Alice read, Alice write, Bob
read, Bob write). Which orders give $150? Which don't? Swapping thread
ids in a trace sequence can schedule a thread before it has been
created: you may need to move a `0` or two.
</details>

---

## Lab 2★: The Auditor

Three accounts hold $100 each; two tellers move money between them; an
auditor adds up the balances. Every balance access holds that account's
lock, and transfers lock in index order. Yet the auditor sometimes
reports the wrong total.

```sh
mcmini -f ./lab02-auditor
mcmini-gdb -f ./lab02-auditor
```

**Flags:**
* PRINTED ×3: three different wrong totals are possible, each a
  different flag. The third needs *both* tellers to act at just the
  right moments, and you will almost certainly have to construct its
  schedule yourself.
* GDB `FLAG{LAB2-<s0>-<s1>-<s2>}`: for that hardest total, the three
  values in the auditor's local array `seen[]` when its check fails.

**GDB mission:**
1. Replay your schedule: `mcmini-gdb -t 0 -t '<seq>' ./lab02-auditor`.
2. `set pagination off`, `break ctf_fail`, `mcmini forward end`,
   `continue`. You are inside the failing check. `up` (or
   `frame function auditor`), then `print seen`, `print total`.
3. `print balance`. Is money actually missing from the bank?
4. `mcmini printTransitions`; use `mcmini back <n>` to stop just before
   each of the auditor's locks and `print balance` each time. Which
   transfers happened between the auditor's reads?

**Try this first (not graded):** make the auditor lock all three
accounts before reading, in the order 2, 1, 0. Run McMini on it.

<details><summary>Hint</summary>

Think of the auditor's three reads as times t0 < t1 < t2, and each
transfer as happening at one instant. For each transfer, does it happen
before t0, between t0 and t1, between t1 and t2, or after t2?
</details>
