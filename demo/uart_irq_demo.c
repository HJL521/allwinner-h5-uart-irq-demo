#include <stdint.h>

#include "gicv2.h"
#include "uart0_irq.h"

extern char vector_table[];
extern void debug_uart_putc(char ch); /* Existing polling UART TX routine. */

static inline void irq_disable(void)
{
    __asm__ volatile("msr daifset, #2
isb" ::: "memory");
}

static inline void irq_enable(void)
{
    __asm__ volatile("msr daifclr, #2
isb" ::: "memory");
}

/*
 * Call in Non-secure EL2h after UART0 clock, pinmux and baud setup.
 * EL3 must already have called gicv2_el3_uart0_config().
 */
void uart_irq_demo(void)
{
    uint8_t ch;
    uintptr_t vbar = (uintptr_t)vector_table;

    irq_disable();

    /* Install the EL2 vector table. The linker must retain it at 2 KiB alignment. */
    __asm__ volatile(
        "msr vbar_el2, %0
"
        "isb"
        :
        : "r"(vbar)
        : "memory"
    );

    /* Enable Non-secure Group 1 at the Distributor and CPU interface. */
    gicv2_el2_cpuif_init();

    /* Initialize the software queue and enable UART RX-data interrupt. */
    uart0_rx_irq_init();

    /* Only unmask IRQ after every part of the path is ready. */
    irq_enable();

    for (;;)
    {
        if (uart0_getchar(&ch))
            debug_uart_putc((char)ch);
    }
}
