#include <stdint.h>

#include "gicv2.h"
#include "uart0_irq.h"

extern char vector_table[];
extern void debug_uart_putc(char ch);

static inline void irq_disable(void)
{
    __asm__ volatile("msr daifset, #2\nisb" ::: "memory");
}

static inline void irq_enable(void)
{
    __asm__ volatile("msr daifclr, #2\nisb" ::: "memory");
}

/* Call in Non-secure EL2h after UART clock, pinmux and baud setup. */
void uart_irq_demo(void)
{
    uint8_t ch;
    uintptr_t vbar = (uintptr_t)vector_table;

    irq_disable();

    __asm__ volatile(
        "msr vbar_el2, %0\n"
        "isb"
        :
        : "r"(vbar)
        : "memory"
    );

    gicv2_el2_cpuif_init();
    uart0_rx_irq_init();
    irq_enable();

    for (;;)
    {
        if (uart0_getchar(&ch))
            debug_uart_putc((char)ch);
    }
}
