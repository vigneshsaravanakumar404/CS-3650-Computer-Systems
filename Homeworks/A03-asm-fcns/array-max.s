# Assembly Design Recipe:
# 1. Signature: unsigned long array_max(unsigned long n, unsigned long *items)
# 2. Pseudocode: for i in 0..n-1: if items[i] > max: max = items[i]; return max
# 3. Variable Mappings: n: %rdi, items: %rsi, max: %rax, i: %rcx, items[i]: %rdx

.global array_max
.text

array_max:
    # Set up stack frame
    pushq %rbp
    movq %rsp, %rbp

    # Initialize max and loop index to 0
    movq $0, %rax
    movq $0, %rcx

.Lloop_cond:
    # Check if loop index has reached n
    cmpq %rdi, %rcx
    jae .Lloop_done

    # Update max if current element is larger
    movq (%rsi, %rcx, 8), %rdx
    cmpq %rax, %rdx
    jbe .Lnext
    movq %rdx, %rax

.Lnext:
    # Increment loop index
    incq %rcx
    jmp .Lloop_cond

.Lloop_done:
    # Restore stack frame and return max
    popq %rbp
    ret
