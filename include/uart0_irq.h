#ifndef H5_UART0_IRQ_H
#define H5_UART0_IRQ_H

#include <stdint.h>

void uart0_rx_irq_init(void);
void uart0_rx_irq_dispatch(void);

/* Non-blocking: returns 1 and stores a byte when data is available, else 0. */
int uart0_getchar(uint8_t *ch);

uint32_t uart0_rx_dropped(void);

#endif
