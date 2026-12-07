#include "uart0_irq.h"

#define UART0_BASE       0x01C28000UL

#define UART_RBR         0x00U
#define UART_IER         0x04U
#define UART_FCR         0x08U
#define UART_LSR         0x14U

#define UART_LSR_DR      (1U << 0)
#define UART_IER_ERBFI   (1U << 0)

#define RX_BUFFER_SIZE   256U
#define RX_BUFFER_MASK   (RX_BUFFER_SIZE - 1U)

static volatile uint8_t rx_buffer[RX_BUFFER_SIZE];
static volatile uint32_t rx_head;
static volatile uint32_t rx_tail;
static volatile uint32_t rx_dropped;

static inline uint32_t uart_read(uint32_t offset)
{
    return *(volatile uint32_t *)(UART0_BASE + offset);
}

static inline void uart_write(uint32_t offset, uint32_t value)
{
    *(volatile uint32_t *)(UART0_BASE + offset) = value;
}

/*
 * Call after UART clock/pinmux/baud setup.
 * DLAB (UART_LCR bit 7) must be clear before writing UART_IER.
 */
void uart0_rx_irq_init(void)
{
    rx_head = 0U;
    rx_tail = 0U;
    rx_dropped = 0U;

    /* Disable UART interrupts while clearing FIFO and stale RX bytes. */
    uart_write(UART_IER, 0U);
    uart_write(UART_FCR, 0x07U); /* FIFO enable + RX reset + TX reset */

    while ((uart_read(UART_LSR) & UART_LSR_DR) != 0U)
        (void)uart_read(UART_RBR);

    /* Enable Received Data Available interrupt. */
    uart_write(UART_IER, UART_IER_ERBFI);

    __asm__ volatile("dsb sy" ::: "memory");
}

/* Runs in IRQ context: drain the hardware RX FIFO into the software ring. */
void uart0_rx_irq_dispatch(void)
{
    while ((uart_read(UART_LSR) & UART_LSR_DR) != 0U)
    {
        uint8_t ch = (uint8_t)uart_read(UART_RBR);
        uint32_t head = rx_head;
        uint32_t next = (head + 1U) & RX_BUFFER_MASK;

        if (next != rx_tail)
        {
            rx_buffer[head] = ch;
            __asm__ volatile("dmb ish" ::: "memory");
            rx_head = next;
        }
        else
        {
            /* Drop newest byte when the ring is full. */
            rx_dropped++;
        }
    }
}

/* Main-context consumer; single producer is the IRQ handler. */
int uart0_getchar(uint8_t *ch)
{
    uint32_t tail;

    if (ch == 0)
        return 0;

    tail = rx_tail;
    if (tail == rx_head)
        return 0;

    __asm__ volatile("dmb ish" ::: "memory");
    *ch = rx_buffer[tail];
    rx_tail = (tail + 1U) & RX_BUFFER_MASK;

    return 1;
}

uint32_t uart0_rx_dropped(void)
{
    return rx_dropped;
}
