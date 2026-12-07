#include "gicv2.h"
#include "uart0_irq.h"

#define BIT(n) (1U << (n))

/*
 * Secure EL3 setup:
 * - INTID 32 is SPI 0, hence IGROUPR1 bit 0.
 * - Group 1 Non-secure.
 * - Level-sensitive (ICFGR field 00).
 * - Route to CPU interface 0.
 *
 * Requires Secure access to the GIC Distributor. Do not call from NS EL2.
 */
void gicv2_el3_uart0_config(void)
{
    uint32_t value;

    /* Disable this interrupt while changing its configuration. */
    gicd_write32(GICD_ICENABLER + 4U, BIT(0));

    /* Assign INTID 32 to Group 1 Non-secure. */
    value = gicd_read32(GICD_IGROUPR + 4U);
    value |= BIT(0);
    gicd_write32(GICD_IGROUPR + 4U, value);

    /* Priority byte for INTID 32. */
    *(volatile uint8_t *)(H5_GICD_BASE + GICD_IPRIORITYR + H5_UART0_INTID) = 0x80U;

    /* SPI target CPU mask: CPU0. */
    *(volatile uint8_t *)(H5_GICD_BASE + GICD_ITARGETSR + H5_UART0_INTID) = 0x01U;

    /* INTID 32 is ICFGR2[1:0]; 00 means level-sensitive. */
    value = gicd_read32(GICD_ICFGR + 8U);
    value &= ~3U;
    gicd_write32(GICD_ICFGR + 8U, value);

    /* Clear stale pending state, then enable INTID 32. */
    gicd_write32(GICD_ICPENDR + 4U, BIT(0));
    gicd_write32(GICD_ISENABLER + 4U, BIT(0));

    /*
     * Secure view GICD_CTLR bit 2 enables Group 1 Non-secure.
     * Preserve all other Distributor control bits.
     */
    value = gicd_read32(GICD_CTLR);
    value |= BIT(2);
    gicd_write32(GICD_CTLR, value);

    __asm__ volatile("dsb sy
isb" ::: "memory");
}

/*
 * Non-secure EL2 view:
 * GICD_CTLR bit 0 enables Group 1.
 * GICC_CTLR bit 0 enables Group 1 on the CPU interface.
 */
void gicv2_el2_cpuif_init(void)
{
    uint32_t value;

    value = gicd_read32(GICD_CTLR);
    value |= BIT(0);
    gicd_write32(GICD_CTLR, value);

    gicc_write32(GICC_PMR, 0xFFU);
    gicc_write32(GICC_BPR, 0U);

    value = gicc_read32(GICC_CTLR);
    value |= BIT(0);
    gicc_write32(GICC_CTLR, value);

    __asm__ volatile("dsb sy
isb" ::: "memory");
}

/*
 * EL2 IRQ dispatcher.
 * Preserve the full IAR value for EOIR; low 10 bits contain INTID.
 */
void irq_handler_c(void)
{
    uint32_t iar = gicc_read32(GICC_IAR);
    uint32_t intid = iar & 0x3FFU;

    /* 1020-1023 are spurious interrupt IDs; do not write EOIR. */
    if (intid >= 1020U)
        return;

    if (intid == H5_UART0_INTID)
        uart0_rx_irq_dispatch();

    /* Complete the acknowledged interrupt after servicing its source. */
    __asm__ volatile("dsb sy" ::: "memory");
    gicc_write32(GICC_EOIR, iar);
    __asm__ volatile("dsb sy" ::: "memory");
}
