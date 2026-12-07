#ifndef H5_GICV2_H
#define H5_GICV2_H

#include <stdint.h>

#define H5_GICD_BASE       0x01C81000UL
#define H5_GICC_BASE       0x01C82000UL

/* GIC Distributor offsets */
#define GICD_CTLR          0x000U
#define GICD_TYPER         0x004U
#define GICD_IGROUPR       0x080U
#define GICD_ISENABLER     0x100U
#define GICD_ICENABLER     0x180U
#define GICD_ICPENDR       0x280U
#define GICD_IPRIORITYR    0x400U
#define GICD_ITARGETSR     0x800U
#define GICD_ICFGR         0xC00U

/* GIC CPU Interface offsets */
#define GICC_CTLR          0x000U
#define GICC_PMR           0x004U
#define GICC_BPR           0x008U
#define GICC_IAR           0x00CU
#define GICC_EOIR          0x010U

#define H5_UART0_INTID     32U

static inline uint32_t gicd_read32(uint32_t offset)
{
    return *(volatile uint32_t *)(H5_GICD_BASE + offset);
}

static inline void gicd_write32(uint32_t offset, uint32_t value)
{
    *(volatile uint32_t *)(H5_GICD_BASE + offset) = value;
}

static inline uint32_t gicc_read32(uint32_t offset)
{
    return *(volatile uint32_t *)(H5_GICC_BASE + offset);
}

static inline void gicc_write32(uint32_t offset, uint32_t value)
{
    *(volatile uint32_t *)(H5_GICC_BASE + offset) = value;
}

/* Call only from Secure EL3 before entering Non-secure EL2. */
void gicv2_el3_uart0_config(void);

/* Call from Non-secure EL2 with IRQ masked and valid VBAR_EL2/stack. */
void gicv2_el2_cpuif_init(void);

/* Called by the AArch64 EL2 vector entry. */
void irq_handler_c(void);

#endif
