# Assembly Design Recipe:
# 1. Signature: int main(int argc, char *argv[])
# 2. Pseudocode: in mystery-main.c
# 3. Variable Mappings: argc: %edi, argv: %rsi, a: -16(%rbp), b: %rax, res: %rax

.global main
.text

main:
    # Set up stack frame with space for local variables
    pushq %rbp
    movq %rsp, %rbp
    subq $16, %rsp

    # Check for exactly two arguments
    cmpl $3, %edi
    jne .Lerror

    # Convert first argument to long and save to stack
    movq %rsi, -8(%rbp)
    movq 8(%rsi), %rdi
    call atol
    movq %rax, -16(%rbp)

    # Convert second argument to long
    movq -8(%rbp), %rax
    movq 16(%rax), %rdi
    call atol

    # Call crunch with both arguments
    movq -16(%rbp), %rdi
    movq %rax, %rsi
    call crunch

    # Branch based on crunch return value
    cmpq $0, %rax
    jl .Lhat
    je .Ltea

    # Print beer for positive result
    leaq beer_msg(%rip), %rdi
    call puts
    jmp .Ldone

.Lhat:
    # Print hat for negative result
    leaq hat_msg(%rip), %rdi
    call puts
    jmp .Ldone

.Ltea:
    # Print tea for zero result
    leaq tea_msg(%rip), %rdi
    call puts
    jmp .Ldone

.Ldone:
    # Clean up stack and return 0
    movq $0, %rax
    leave
    ret

.Lerror:
    # Print error message and return 1
    leaq error_msg(%rip), %rdi
    call puts
    movq $1, %rax
    leave
    ret

.data
error_msg:
  .asciz "Two arguments required."
hat_msg:
  .asciz "hat"
tea_msg:
  .asciz "tea"
beer_msg:
  .asciz "beer"
