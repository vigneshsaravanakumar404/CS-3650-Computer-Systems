
.global main

.text

main:
  # we are using callee-save registers to preserve information when calling atol/printf
  push %r12
  push %r13
  push %r14
  enter $8, $0

  mov %rdi, %r12   # number of arguments
  mov %rsi, %r13   # argument addresses
  mov $1, %r14     # counter (start at 1 to skip the program name)
  movq $0, -8(%rbp) # running sum

loop:
  cmp %r12, %r14
  jge loop_end

  # convert each argument to a long and add it to the sum
  mov (%r13, %r14, 8), %rdi
  call atol
  add %rax, -8(%rbp)

  inc %r14
  jmp loop
  
loop_end:

  # print the sum
  mov $format, %rdi
  mov -8(%rbp), %rsi
  mov $0, %al
  call printf

  leave
  pop %r14
  pop %r13
  pop %r12
  mov $0, %rax     # return 0
  ret

.data

format: 
  .asciz "Sum: %ld\n"
