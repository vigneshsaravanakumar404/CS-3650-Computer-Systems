# Hello World in Assembly using printf

.global main

.text

main:
    enter $0, $0

    # Part 1, Task 1: print the greeting
    mov $message, %rdi
    mov $0, %al
    call printf

    # Part 1, Task 2: (2 * a + b * c) >> 4
    mov a, %r10
    add %r10, %r10
    mov b, %r11
    mov c, %rcx
    imul %rcx, %r11
    add %r11, %r10
    sar $4, %r10

    mov $long_format, %rdi
    mov %r10, %rsi
    mov $0, %al
    call printf

    # Part 2, Task 1: labs(d)
    mov d, %rdi
    call labs

    mov $long_format, %rdi
    mov %rax, %rsi
    mov $0, %al
    call printf

    # Part 2, Task 2: labs((d * e) << 3)
    mov d, %rax
    mov e, %rcx
    imul %rcx, %rax
    sal $3, %rax

    mov %rax, %rdi
    call labs

    mov $long_format, %rdi
    mov %rax, %rsi
    mov $0, %al
    call printf

    mov $0, %eax
    leave
    ret

.data
message:
    .asciz "Hello, World!\n"

a: .quad 0x3908
b: .quad 0x721
c: .quad 16

d: .quad -32
e: .quad 64

long_format:
    .asciz "%ld\n"
