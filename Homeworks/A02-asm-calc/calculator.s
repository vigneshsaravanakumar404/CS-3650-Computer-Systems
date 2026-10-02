# A terminal calculator
#
# Reads a line of input, interprets it as a simple arithmetic expression,
# and prints the result. The input format is
# <long_integer> <operation> <long_integer>
#
# Example: typing "12 * 5" prints "60" and exits with status 0.
# Bad operator or divide by zero prints an error and exits with status 1.
#
# Syntax reminder (AT&T): `instr source, destination`
#   $x    = the constant x (for a label, that's its ADDRESS)
#   x     = the value stored in memory at label x
#   %reg  = a register
#   suffix b = 1 byte, q = 8 bytes (movb, movq, cmpb, cmpq, ...)

# Make `main` accessible outside of this module, so the C runtime that
# starts the program can find and call it
.global main

# Start of the code section (instructions live here)
.text

main:
  # Function prologue: same as `push %rbp; mov %rsp, %rbp`.
  # Saves the caller's base pointer and sets up our stack frame. The push
  # also fixes stack alignment: on entry %rsp is 8 bytes off from a multiple
  # of 16 (the `call` pushed a return address), and the ABI requires 16-byte
  # alignment before we call scanf/printf.
  enter $0, $0

  # Use scanf to retrieve and process a line of input
  # This block implements the following line of C code:
  #   scanf("%ld %c %ld", &a, &op, &b);
  # Arguments go in %rdi, %rsi, %rdx, %rcx (in that order). We pass
  # ADDRESSES ($a, not a) so scanf knows where to write what it reads.
  # %al must hold the number of floating-point args for variadic functions
  # like scanf; we have none, so it is zeroed (x xor x = 0).
  # Take a look at the man page for scanf and ask questions. You can also look
  # at scanf_example.c
  movq $scanf_fmt, %rdi     # arg 1: the format string "%ld %c %ld"
  movq $a, %rsi             # arg 2: &a  (first number goes here)
  movq $op, %rdx            # arg 3: &op (operator char goes here)
  movq $b, %rcx             # arg 4: &b  (second number goes here)
  xorb %al, %al             # %al = 0 floating-point args
  call scanf                # read the line; fills in a, op, b

  # Load the operation and both operands
  # scanf may have overwritten these registers, so read the values fresh
  # from memory now. op is a 1-byte char, so it uses movb and the 1-byte
  # register %dl. a and b are 8-byte longs, so they use movq.
  movb op, %dl              # %dl  = operator character
  movq a, %rax              # %rax = left-hand number (result builds here)
  movq b, %rcx              # %rcx = right-hand number

  # Jump to the matching operation, or fail if it is not one we know
  # cmpb computes %dl - '+' and sets flags (result is thrown away).
  # je ("jump if equal") jumps when that difference was zero.
  # If none match, fall through to the unconditional jmp to the error.
  cmpb $'+', %dl
  je add_op
  cmpb $'-', %dl
  je sub_op
  cmpb $'*', %dl
  je mul_op
  cmpb $'/', %dl
  je div_op
  jmp unknown_op

# Each operation below leaves its answer in %rax, then jumps to
# print_result. Overflow silently wraps around (64-bit two's complement).

# Add the right-hand side to the left-hand side
add_op:
  addq %rcx, %rax           # %rax = a + b
  jmp print_result

# Subtract the right-hand side from the left-hand side
sub_op:
  subq %rcx, %rax           # %rax = a - b
  jmp print_result

# Multiply the two sides
mul_op:
  imulq %rcx, %rax          # %rax = a * b (signed, low 64 bits kept)
  jmp print_result

# Divide, but only after ruling out a zero divisor
# idivq divides the 128-bit number %rdx:%rax by its operand, putting the
# quotient in %rax and the remainder in %rdx. Result rounds toward zero
# (-7 / 2 = -3). Note: LONG_MIN / -1 still crashes (answer doesn't fit).
div_op:
  cmpq $0, %rcx             # is b == 0?
  je div_by_zero            # yes -> print error instead of crashing
  cqto              # sign-extend %rax into %rdx:%rax, which idivq divides
  idivq %rcx                # %rax = a / b, %rdx = a % b
  jmp print_result

# Print the result and return 0
# Same as C: printf("%ld\n", result); return 0;
# main's return value goes in %rax and becomes the program's exit code.
print_result:
  movq $output_fmt, %rdi    # arg 1: format string "%ld\n"
  movq %rax, %rsi   # copy the result out before clearing %al, its low byte
  xorb %al, %al             # 0 floating-point args (printf is variadic)
  call printf

  movq $0, %rax             # return 0 = success
  jmp done

# Print an error and return 1
# Reached when the operator isn't + - * /
unknown_op:
  movq $unknown_msg, %rdi   # arg 1: "Unknown operation\n"
  xorb %al, %al
  call printf

  movq $1, %rax             # return 1 = error
  jmp done

# Print an error and return 1
# Reached when dividing by zero
div_by_zero:
  movq $div_zero_msg, %rdi  # arg 1: "Division by zero\n"
  xorb %al, %al
  call printf

  movq $1, %rax             # return 1 = error
  # no jmp needed: falls straight through into done

done:
  # Function epilogue: same as `mov %rbp, %rsp; pop %rbp`.
  # Undoes the prologue, then ret returns to the caller with %rax as the
  # exit code (check it with `echo $?`).
  leave
  ret


# Start of the data section (global variables and strings live here)
# .asciz = string with a null byte (\0) at the end, like a C string
.data

output_fmt:
  .asciz "%ld\n"
scanf_fmt:
  .asciz "%ld %c %ld"

unknown_msg:
  .asciz "Unknown operation\n"
div_zero_msg:
  .asciz "Division by zero\n"

# "Slots" for scanf
# .quad = 8 bytes (a long), .byte = 1 byte (a char). All start at 0.
a:  .quad 0
b:  .quad 0
op: .byte 0
