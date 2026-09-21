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

  movb op, %dl
  movq a, %rax
  movq b, %rcx

  cmpb $'+', %dl
  je add_op
  cmpb $'-', %dl
  je sub_op
  cmpb $'*', %dl
  je mul_op
  cmpb $'/', %dl
  je div_op
  jmp unknown_op

add_op:
  addq %rcx, %rax
  jmp print_result

sub_op:
  subq %rcx, %rax
  jmp print_result

mul_op:
  imulq %rcx, %rax
  jmp print_result

div_op:
  cmpq $0, %rcx
  je div_by_zero
  cqto
  idivq %rcx
  jmp print_result

print_result:
  movq $output_fmt, %rdi
  movq %rax, %rsi
  xorb %al, %al
  call printf

  movq $0, %rax
  jmp done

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

