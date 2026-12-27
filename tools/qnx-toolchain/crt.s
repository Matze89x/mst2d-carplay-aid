@ Program start for the radio, same order as the start code in its own programs (read from NavigationServer at 0x123eb8):
@ _init_libc(argc, argv, envp, auxv, exit function of the loader), errno = 0, exit(main(argc, argv, envp)). No constructors in this program.
.text
.arm
.globl _start
.type _start,%function
_start:
    mov r4, r0
    ldr r0, [sp]
    add r1, sp, #4
    add r2, r1, r0, lsl #2
    add r2, r2, #4
    mov r3, r2
1:  ldr ip, [r3], #4
    teq ip, #0
    bne 1b
    sub sp, sp, #8
    str r4, [sp]
    mov r4, r0
    mov r5, r1
    mov r6, r2
    bl _init_libc
    add sp, sp, #8
    bl __get_errno_ptr
    mov r1, #0
    str r1, [r0]
    mov r0, r4
    mov r1, r5
    mov r2, r6
    bic sp, sp, #7
    bl main
    bl exit
2:  b 2b
