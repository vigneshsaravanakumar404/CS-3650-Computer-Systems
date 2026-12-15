# McMini Principles submission

Name / team:
Salt (from common/salt.h, if you were given one):

For each lab: one FLAG block per flag you captured, then one PRINCIPLE
block, then the FIX block. (Lab 14 has three bugs: give one PRINCIPLE
block for each bug whose flag you captured.)

---

## Lab 1

### FLAG `FLAG{LAB1-xxxxxxxx}`

**Reproduce** (the exact command; include program arguments and any
`-m`, `--continue-after-data-race`, etc.):

```
mcmini -t 0 -t '0, 0, 0, ...' ./lab01-split-personality
```

**For GDB flags:** the `mcmini-gdb` commands you used and what you
printed (paste the relevant part of the session):

```
(gdb) ...
```

### PRINCIPLE (only after a flag above)

**Principle:** one ID from `PRINCIPLES.md`, for example `A2`: a
principle the original program breaks and your fix restores. If two
apply and one refines the other, give the more specific one.

**Where your trace violates it** (point to transition numbers in the
trace you submitted above):

**How your fix restores it** (one sentence):

### FIX

The fixed file is in `fixes/`. Paste the last lines of McMini's output
showing *no failure* for the fixed program:

```
mcmini ./fixes/lab01-split-personality
...
```
