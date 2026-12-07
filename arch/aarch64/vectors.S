.section .text.vectors, "ax"
.balign 2048

.global vector_table
.type vector_table, %function

.macro VECTOR_ENTRY handler
    b       \handler
    .space  124
.endm

vector_table:
    /* Current EL with SP0 */
    VECTOR_ENTRY unexpected_handler
    VECTOR_ENTRY unexpected_handler
    VECTOR_ENTRY unexpected_handler
    VECTOR_ENTRY unexpected_handler

    /* Current EL with SPx: Sync, IRQ, FIQ, SError */
    VECTOR_ENTRY unexpected_handler
    VECTOR_ENTRY irq_entry
    VECTOR_ENTRY unexpected_handler
    VECTOR_ENTRY unexpected_handler

    /* Lower EL using AArch64 */
    VECTOR_ENTRY unexpected_handler
    VECTOR_ENTRY unexpected_handler
    VECTOR_ENTRY unexpected_handler
    VECTOR_ENTRY unexpected_handler

    /* Lower EL using AArch32 */
    VECTOR_ENTRY unexpected_handler
    VECTOR_ENTRY unexpected_handler
    VECTOR_ENTRY unexpected_handler
    VECTOR_ENTRY unexpected_handler

.global irq_entry
.type irq_entry, %function

irq_entry:
    /* 31 registers occupy 248 bytes; reserve 256 to keep SP 16-byte aligned. */
    sub     sp, sp, #256

    stp     x0,  x1,  [sp, #0]
    stp     x2,  x3,  [sp, #16]
    stp     x4,  x5,  [sp, #32]
    stp     x6,  x7,  [sp, #48]
    stp     x8,  x9,  [sp, #64]
    stp     x10, x11, [sp, #80]
    stp     x12, x13, [sp, #96]
    stp     x14, x15, [sp, #112]
    stp     x16, x17, [sp, #128]
    stp     x18, x19, [sp, #144]
    stp     x20, x21, [sp, #160]
    stp     x22, x23, [sp, #176]
    stp     x24, x25, [sp, #192]
    stp     x26, x27, [sp, #208]
    stp     x28, x29, [sp, #224]
    str     x30,      [sp, #240]

    bl      irq_handler_c

    ldr     x30,      [sp, #240]
    ldp     x28, x29, [sp, #224]
    ldp     x26, x27, [sp, #208]
    ldp     x24, x25, [sp, #192]
    ldp     x22, x23, [sp, #176]
    ldp     x20, x21, [sp, #160]
    ldp     x18, x19, [sp, #144]
    ldp     x16, x17, [sp, #128]
    ldp     x14, x15, [sp, #112]
    ldp     x12, x13, [sp, #96]
    ldp     x10, x11, [sp, #80]
    ldp     x8,  x9,  [sp, #64]
    ldp     x6,  x7,  [sp, #48]
    ldp     x4,  x5,  [sp, #32]
    ldp     x2,  x3,  [sp, #16]
    ldp     x0,  x1,  [sp, #0]

    add     sp, sp, #256
    eret

unexpected_handler:
    b       unexpected_handler

.size vector_table, . - vector_table
