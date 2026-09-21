# A terminal calculator
#
# Reads a line of input, interprets it as a simple arithmetic expression,
# and prints the result. The input format is
# <long_integer> <operation> <long_integer>

# Make `main` accessible outside of this module
.global main

# Start of the code section
.text

main:
  # Function prologue
  enter $0, $0

  # Use scanf to retrieve and process a line of input
  # This block implements the following line of C code: 
  #   scanf("%ld %c %ld", &a, &op, &b);
  # Take a look at the man page for scanf and ask questions. You can also look 
  # at scanf_example.c
  movq $scanf_fmt, %rdi
  movq $a, %rsi
  movq $op, %rdx
  movq $b, %rcx
  xorb %al, %al
  call scanf

  # Load the operation and both operands
  movb op, %dl
  movq a, %rax
  movq b, %rcx

  # Jump to the matching operation, or fail if it is not one we know
  cmpb $'+', %dl
  je add_op
  cmpb $'-', %dl
  je sub_op
  cmpb $'*', %dl
  je mul_op
  cmpb $'/', %dl
  je div_op
  jmp unknown_op

# Add the right-hand side to the left-hand side
add_op:
  addq %rcx, %rax
  jmp print_result

# Subtract the right-hand side from the left-hand side
sub_op:
  subq %rcx, %rax
  jmp print_result

# Multiply the two sides
mul_op:
  imulq %rcx, %rax
  jmp print_result

# Divide, but only after ruling out a zero divisor
div_op:
  cmpq $0, %rcx
  je div_by_zero
  cqto              # sign-extend %rax into %rdx:%rax, which idivq divides
  idivq %rcx
  jmp print_result

# Print the result and return 0
print_result:
  movq $output_fmt, %rdi
  movq %rax, %rsi   # copy the result out before clearing %al, its low byte
  xorb %al, %al
  call printf

  movq $0, %rax
  jmp done

# Print an error and return 1
unknown_op:
  movq $unknown_msg, %rdi
  xorb %al, %al
  call printf

  movq $1, %rax
  jmp done

div_by_zero:
  movq $div_zero_msg, %rdi
  xorb %al, %al
  call printf

  movq $1, %rax

done:
  # Function epilogue
  leave
  ret


# Start of the data section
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
a:  .quad 0
b:  .quad 0
op: .byte 0

