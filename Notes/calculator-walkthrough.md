# Calculator Walkthrough: Start to Finish

This guide follows **one run** of the calculator from start to finish, in the
order the computer executes it. The file jumps around (labels, `jmp`), but
the computer only ever does one instruction at a time. We follow it.

Our example input is:

```
12 * 5
```

---

## Part 0: Five ideas you need first

**1. Registers** are 64-bit storage slots inside the CPU. They're very fast,
but there are only a few, and each has a name like `%rax`, `%rdi`, `%rsi`,
`%rdx` or `%rcx`. Think of them as the CPU's scratch paper.

**2. Memory** is a huge array of bytes, each with an address (a number like
`0x404030`). Variables live in memory.

**3. Instruction format (AT&T syntax)**

```
operation   source, destination
```

Data flows **left to right**. `movq $5, %rax` means "put 5 into rax".

**4. Operand types**

| Written as | Meaning | Example |
|---|---|---|
| `$number` | that exact number | `$0` is zero |
| `$label` | the **address** of the label | `$a` is where `a` lives (like `&a` in C) |
| `label` | the **value stored** at that address | `a` is what's inside `a` |
| `%reg` | a register | `%rax` |

**5. Size suffix** (the last letter of the instruction)

| Suffix | Size | Used for |
|---|---|---|
| `b` | 1 byte | a `char` |
| `q` | 8 bytes | a `long` |

So `movq` moves 8 bytes and `movb` moves 1 byte.

---

## Part 1: Before anything runs (building and loading)

You type `make`, which runs:

```
gcc -no-pie calculator.s -o calculator
```

- `gcc` assembles your `.s` file into machine code and **links** it with the
  C library, which is where `scanf` and `printf` come from.
- `-no-pie` means "load the program at a fixed address". That's why `$a` can
  be used as a plain number.

Then you run `./calculator`. The operating system loads the file into memory.
Two sections get placed:

### The `.data` section (variables and strings)

This is at the **bottom** of the file, but it exists in memory **before the
first instruction runs**, so we read it first.

```asm
.data
```
**Operation:** assembler directive (not an instruction). It means "everything
after this is data, not code".

```asm
output_fmt:
  .asciz "%ld\n"
```
- `output_fmt:` is a **label**, a name for this memory location.
- `.asciz` stores a string and adds a `\0` byte at the end (C strings need it).
- `"%ld\n"` is the text printf will use: "print a long, then a newline".

```asm
scanf_fmt:
  .asciz "%ld %c %ld"
```
- The text scanf will use: "read a long, a char, a long, with whitespace
  allowed between them".

```asm
unknown_msg:
  .asciz "Unknown operation\n"
div_zero_msg:
  .asciz "Division by zero\n"
```
- Two error messages, stored the same way.

```asm
a:  .quad 0
b:  .quad 0
op: .byte 0
```
- `.quad 0` reserves **8 bytes** set to 0, the size of a `long`.
- `.byte 0` reserves **1 byte** set to 0, the size of a `char`.
- This is the same as C's `long a = 0; long b = 0; char op = 0;`

Memory now looks roughly like this (addresses are made up for illustration):

```
address    label         contents
0x404010   output_fmt    "%ld\n\0"
0x404015   scanf_fmt     "%ld %c %ld\0"
   ...     unknown_msg   "Unknown operation\n\0"
   ...     div_zero_msg  "Division by zero\n\0"
0x404030   a             0          (8 bytes)
0x404038   b             0          (8 bytes)
0x404040   op            0          (1 byte)
```

### The `.global main` and `.text` lines (top of file)

```asm
.global main
```
**Operation:** directive. It makes the label `main` visible outside this file.
The C startup code (which runs before your program) looks for `main` and
**calls** it. Without this line, linking fails.

```asm
.text
```
**Operation:** directive. "Everything after this is code (instructions)."

---

## Part 2: `main` starts

The C startup code does `call main`. A `call` does two things:
1. Pushes the **return address** (where to come back to) onto the stack.
2. Jumps to `main`.

```asm
main:
```
A **label**. It's not an instruction, just the name of this spot in the code.
Execution begins at the next line.

### Step 1: Set up the stack frame

```asm
  enter $0, $0
```
- **Operation:** `enter`, which creates a stack frame for this function.
- **Arg 1, `$0`:** bytes of local space to reserve on the stack. We use none
  (our variables are in `.data`).
- **Arg 2, `$0`:** nesting level (always 0 in this course).
- **Effect:** same as two instructions:
  ```asm
  push %rbp        # save the caller's base pointer on the stack
  mov  %rsp, %rbp  # our base pointer = current top of stack
  ```
- **Why it matters:** the `call main` pushed 8 bytes, so the stack is
  misaligned. This push adds 8 more, making it a multiple of 16. `scanf`
  and `printf` **require** 16-byte alignment and can crash without it.

---

## Part 3: Read the input with `scanf`

Goal: do the C line `scanf("%ld %c %ld", &a, &op, &b);`

To call any function, you put its arguments in registers **in this order**:

| Arg # | Register |
|---|---|
| 1 | `%rdi` |
| 2 | `%rsi` |
| 3 | `%rdx` |
| 4 | `%rcx` |
| 5 | `%r8` |
| 6 | `%r9` |

### Step 2: Argument 1, the format string

```asm
  movq $scanf_fmt, %rdi
```
- **Operation:** `movq`, copy 8 bytes.
- **Source, `$scanf_fmt`:** the **address** of the string `"%ld %c %ld"`
  (the `$` means address, not contents).
- **Destination, `%rdi`:** the first-argument register.
- **Result:** `%rdi = 0x404015` (where the format string lives).

### Step 3: Argument 2, where to put the first number

```asm
  movq $a, %rsi
```
- **Operation:** `movq`, copy 8 bytes.
- **Source, `$a`:** the **address** of `a` (like `&a` in C).
- **Destination, `%rsi`:** the second-argument register.
- **Result:** `%rsi = 0x404030`.
- **Why an address?** scanf needs to **write** into `a`, so it needs to know
  **where** `a` is. Its current value (0) would be useless.

### Step 4: Argument 3, where to put the operator

```asm
  movq $op, %rdx
```
- **Source, `$op`:** address of `op`.
- **Destination, `%rdx`:** third-argument register.
- **Result:** `%rdx = 0x404040`.

### Step 5: Argument 4, where to put the second number

```asm
  movq $b, %rcx
```
- **Source, `$b`:** address of `b`.
- **Destination, `%rcx`:** fourth-argument register.
- **Result:** `%rcx = 0x404038`.

### Step 6: Tell scanf "no floating-point arguments"

```asm
  xorb %al, %al
```
- **Operation:** `xorb`, bitwise XOR on 1 byte, result stored in the destination.
- **Source, `%al`:** the lowest byte of `%rax`.
- **Destination, `%al`:** same register.
- **Result:** `%al = 0`. Anything XOR itself is 0. It's a short way of
  writing `movb $0, %al`.
- **Why:** scanf takes a variable number of arguments. For those functions,
  the rule is that `%al` = how many floating-point arguments were passed in
  vector registers. We passed none.

### Step 7: Call scanf

```asm
  call scanf
```
- **Operation:** `call`. It pushes the return address and jumps to `scanf`.
- **Argument, `scanf`:** the function to run (from the C library).
- **What scanf does with our registers:**
  1. It reads the format `"%ld %c %ld"` from the address in `%rdi`.
  2. At the first `%ld`, it reads `12` from the keyboard and writes 8 bytes to
     the address in `%rsi`, so **`a = 12`**.
  3. At the space, it skips whitespace.
  4. At `%c`, it reads `*` and writes 1 byte to the address in `%rdx`, so
     **`op = '*'`**.
  5. At the space, it skips whitespace.
  6. At the second `%ld`, it reads `5` and writes 8 bytes to the address in
     `%rcx`, so **`b = 5`**.
- When scanf is done, `ret` brings us back to the next line.

**Memory now:**
```
a  = 12
b  = 5
op = '*'
```

**Warning:** scanf is allowed to **overwrite** `%rax, %rcx, %rdx, %rsi, %rdi,
%r8–%r11`. We can't trust anything left in them, so the next step reloads.

---

## Part 4: Load the values into registers

The CPU can only do math on registers, so we copy the values out of memory.

### Step 8: Load the operator

```asm
  movb op, %dl
```
- **Operation:** `movb`, copy **1 byte** (op is a char).
- **Source, `op`:** no `$`, so this is the **value stored** at `op`, which is `'*'`.
- **Destination, `%dl`:** the lowest byte of `%rdx`.
- **Result:** `%dl = '*'` (ASCII 42).

### Step 9: Load the left number

```asm
  movq a, %rax
```
- **Operation:** `movq`, copy 8 bytes.
- **Source, `a`:** the value stored at `a`, which is `12`.
- **Destination, `%rax`:** we build the answer here, because `%rax` is
  where functions return values.
- **Result:** `%rax = 12`.

### Step 10: Load the right number

```asm
  movq b, %rcx
```
- **Source, `b`:** value at `b`, which is `5`.
- **Destination, `%rcx`.**
- **Result:** `%rcx = 5`.

**Registers now:**
```
%rax = 12     (left number, answer goes here)
%rcx = 5      (right number)
%dl  = '*'    (operator)
```

---

## Part 5: Figure out which operation to do

This is like a C `if / else if` chain:
```c
if      (op == '+') goto add_op;
else if (op == '-') goto sub_op;
else if (op == '*') goto mul_op;
else if (op == '/') goto div_op;
else                goto unknown_op;
```

### How `cmp` + `je` work
- `cmp X, Y` computes **Y − X**, throws the answer away, and only sets **flags**
  (hidden true/false bits in the CPU). If they were equal, the **zero flag** is set.
- `je label` means "**j**ump if **e**qual". If the zero flag is set, go to `label`.
  Otherwise just continue to the next line.

### Step 11: Is it `+`?

```asm
  cmpb $'+', %dl
```
- **Operation:** `cmpb`, compare 1 byte.
- **Source, `$'+'`:** the constant character `+` (ASCII 43).
- **Destination, `%dl`:** our operator, `'*'` (42).
- **Computes:** 42 − 43 = −1, which isn't zero, so the zero flag is **off**.

```asm
  je add_op
```
- **Operation:** `je`, jump if equal.
- **Argument, `add_op`:** the label to jump to.
- **Result:** the flag is off, so **no jump**. Continue.

### Step 12: Is it `-`?

```asm
  cmpb $'-', %dl      # 42 - 45 = -3, not equal
  je sub_op           # no jump
```

### Step 13: Is it `*`?

```asm
  cmpb $'*', %dl      # 42 - 42 = 0, EQUAL, zero flag ON
  je mul_op           # JUMP to mul_op
```

The CPU now leaves this block and continues at `mul_op`. The `/` check and
the `jmp unknown_op` lines are **skipped** this time.

(For the record, if nothing had matched:)
```asm
  cmpb $'/', %dl
  je div_op
  jmp unknown_op
```
- `jmp` is an **unconditional** jump that always goes to `unknown_op`.

---

## Part 6: Do the math

### Step 14: Multiply

```asm
mul_op:
  imulq %rcx, %rax
```
- `mul_op:` is the label we just jumped to.
- **Operation:** `imulq`, **signed** integer multiply, 8 bytes.
- **Source, `%rcx`:** 5.
- **Destination, `%rax`:** 12. The result **overwrites** it.
- **Result:** `%rax = 12 × 5 = 60`.
- If the true answer were too big for 64 bits, the extra bits would be
  dropped (it wraps around).

### Step 15: Go print

```asm
  jmp print_result
```
- **Operation:** `jmp`, always jump.
- **Argument, `print_result`:** label.
- Without this, the CPU would keep going down into `div_op` by accident.

---

## Part 7: Print the answer with `printf`

Goal: do the C line `printf("%ld\n", result);`

### Step 16: Argument 1, the format string

```asm
print_result:
  movq $output_fmt, %rdi
```
- **Source, `$output_fmt`:** the address of `"%ld\n"`.
- **Destination, `%rdi`:** first argument.

### Step 17: Argument 2, the number to print

```asm
  movq %rax, %rsi
```
- **Source, `%rax`:** our answer, 60.
- **Destination, `%rsi`:** second argument.
- **Result:** `%rsi = 60`. This time we pass the **value**, not an address,
  because printf only needs to read the number.
- **Why this must come before the next line:** `%al` is the bottom byte of
  `%rax`. Clearing `%al` first would wreck our answer.

### Step 18: No floating-point args

```asm
  xorb %al, %al
```
- Same as Step 6. `%al = 0`.

### Step 19: Call printf

```asm
  call printf
```
- printf reads `"%ld\n"` from `%rdi`, sees `%ld`, prints the value in `%rsi`,
  and then prints a newline.
- **Screen shows:** `60`

### Step 20: Set the exit code to 0

```asm
  movq $0, %rax
```
- **Source, `$0`:** the number 0.
- **Destination, `%rax`:** the return-value register.
- **Result:** main will return 0, which means **success**.

### Step 21: Go to the end

```asm
  jmp done
```
- Skips over the error-handling code below.

---

## Part 8: Finish

### Step 22: Undo the stack frame

```asm
done:
  leave
```
- **Operation:** `leave`, which takes no arguments.
- **Effect:** same as
  ```asm
  mov %rbp, %rsp    # rsp = rbp: throw away anything we put on the stack
  pop %rbp          # restore the caller's base pointer
  ```
- This exactly undoes Step 1 (`enter`).

### Step 23: Return

```asm
  ret
```
- **Operation:** `ret`, which pops the return address off the stack and jumps
  there. That address is back in the C startup code.
- The startup code takes `%rax` (0) and passes it to `exit()`.
- Check it in the terminal:
  ```
  $ ./calculator
  12 * 5
  60
  $ echo $?
  0
  ```

**That's the whole run.** Everything else in the file is just the paths we
didn't take this time. Here they are.

---

## Part 9: The other paths

### Addition (`+`)
```asm
add_op:
  addq %rcx, %rax      # %rax = %rax + %rcx
  jmp print_result     # then same as Steps 16–23
```
- **Operation:** `addq`, add 8 bytes. Source `%rcx` (b), destination `%rax` (a).

### Subtraction (`-`)
```asm
sub_op:
  subq %rcx, %rax      # %rax = %rax - %rcx
  jmp print_result
```
- **Operation:** `subq`. Destination minus source, so `a − b`. Order matters.

### Division (`/`), for example `17 / 5`
```asm
div_op:
  cmpq $0, %rcx
```
- **Operation:** `cmpq`, compare 8 bytes. Is `%rcx` (b) equal to 0?

```asm
  je div_by_zero
```
- If b is 0, jump to the error. Dividing by zero would crash the program.

```asm
  cqto
```
- **Operation:** `cqto` ("convert quad to octo"), which takes no arguments.
- **Why:** `idivq` divides a **128-bit** number made of `%rdx` (top half) and
  `%rax` (bottom half). We only have a 64-bit number in `%rax`, so `cqto`
  fills `%rdx` with copies of `%rax`'s sign bit:
  - positive a gives `%rdx = 0`
  - negative a gives `%rdx = all 1s` (−1)
- This is what makes negative division work correctly.

```asm
  idivq %rcx
```
- **Operation:** `idivq`, **signed** divide.
- **Argument, `%rcx`:** the divisor (b). The dividend is always `%rdx:%rax`.
- **Results (two of them):**
  - `%rax` = quotient = 17 / 5 = **3**
  - `%rdx` = remainder = 17 % 5 = **2** (unused here)
- It rounds **toward zero**: `-7 / 2 = -3`, not −4.

```asm
  jmp print_result     # prints 3
```

### Unknown operator, for example `5 x 3`
```asm
unknown_op:
  movq $unknown_msg, %rdi   # arg 1: address of "Unknown operation\n"
  xorb %al, %al             # no float args
  call printf               # prints the message (no %ld, so no arg 2)
  movq $1, %rax             # return 1 = error
  jmp done                  # Steps 22–23
```

### Divide by zero, for example `5 / 0`
```asm
div_by_zero:
  movq $div_zero_msg, %rdi  # arg 1: address of "Division by zero\n"
  xorb %al, %al
  call printf
  movq $1, %rax             # return 1 = error
                            # no jmp: the next line IS done, so it falls through
```

---

## Part 10: The whole program as a map

```
          [OS loads program, .data is placed in memory]
                              │
                       C startup: call main
                              │
                     enter  (set up stack)
                              │
              set rdi, rsi, rdx, rcx, al → call scanf
                              │
                 load op→dl, a→rax, b→rcx
                              │
           compare dl against '+', '-', '*', '/'
                              │
     '+' → add_op:  addq   ───┐
     '-' → sub_op:  subq   ───┤
     '*' → mul_op:  imulq  ───┤
     '/' → div_op:            │
             b == 0? ── yes ──┼──────────► div_by_zero: print error, rax = 1 ──┐
             no: cqto, idivq ─┤                                                 │
   other → unknown_op: print error, rax = 1 ───────────────────────────────────┤
                              │                                                 │
                              ▼                                                 │
           print_result: printf("%ld\n", rax), rax = 0                          │
                              │                                                 │
                              ▼                                                 │
                    done: leave, ret  ◄─────────────────────────────────────────┘
                    (rax becomes the exit code)
```

---

## Cheat sheet: every instruction used

| Instruction | Args | What it does |
|---|---|---|
| `enter $0, $0` | local space, nesting | push rbp; rbp = rsp |
| `movq S, D` | source, dest | D = S (8 bytes) |
| `movb S, D` | source, dest | D = S (1 byte) |
| `xorb S, D` | source, dest | D = D XOR S; `xorb %al,%al` zeroes it |
| `call f` | function | push return address, jump to f |
| `cmpb S, D` / `cmpq S, D` | source, dest | compute D − S, set flags only |
| `je L` | label | jump to L if last compare was equal |
| `jmp L` | label | always jump to L |
| `addq S, D` | source, dest | D = D + S |
| `subq S, D` | source, dest | D = D − S |
| `imulq S, D` | source, dest | D = D × S (signed) |
| `cqto` | none | sign-extend rax into rdx |
| `idivq S` | divisor | rax = rdx:rax ÷ S, rdx = remainder |
| `leave` | none | rsp = rbp; pop rbp |
| `ret` | none | pop return address, jump there |
