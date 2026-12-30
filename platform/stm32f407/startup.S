.syntax unified
.cpu cortex-m4
.thumb

.section .isr_vector, "a"
.global _vectors
_vectors:
    .word _estack
    .word Reset_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word USART2_IRQHandler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1
    .word Default_Handler+1

.thumb
.global Default_Handler
Default_Handler:
    b .

.global Reset_Handler
Reset_Handler:
    ldr r0, =_sdata
    ldr r1, =_edata
    ldr r2, =_sidata
1:
    cmp r0, r1
    bhs 2f
    ldr r3, [r2], #4
    str r3, [r0], #4
    b 1b
2:
    ldr r0, =_sbss
    ldr r1, =_ebss
    movs r2, #0
3:
    cmp r0, r1
    bhs 4f
    str r2, [r0], #4
    b 3b
4:
    bl SystemInit
    bl main
5:
    b 5b
