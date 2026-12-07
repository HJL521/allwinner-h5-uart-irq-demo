# H5 UART0 IRQ integration notes

## 1. Interrupt identity and register addresses

This demo uses the following H5 platform values; verify them against the exact H5 manual/device tree and board configuration:

- GIC Distributor: `0x01C81000`
- GIC CPU Interface: `0x01C82000`
- UART0: `0x01C28000`
- UART0 SPI INTID: `32` (SPI 0)

For INTID 32:
- `GICD_IGROUPR1[0]` selects Group 1 Non-secure.
- `GICD_ISENABLER1[0]` enables the interrupt.
- `GICD_IPRIORITYR[32]` is its priority byte.
- `GICD_ITARGETSR[32]` is its CPU target mask.
- `GICD_ICFGR2[1:0] = 00` selects level-sensitive triggering.

The code configures the SPI in Secure EL3 because the security grouping is controlled from the Secure view. It then uses the Non-secure view from EL2.

## 2. EL3 secure setup

Call `gicv2_el3_uart0_config()` while Secure EL3 has access to the Distributor. It disables INTID 32 while changing its group, priority, target and trigger configuration, clears stale pending state, then enables it.

In the Secure view of GICD_CTLR, bit 2 enables Group 1 Non-secure. Preserve other control bits. This is a minimal single-interrupt setup, not a full Distributor initialization routine.

Before ERET to Non-secure EL2:
- Set `SCR_EL3.NS` and `SCR_EL3.RW`.
- Keep `SCR_EL3.IRQ` clear so the Non-secure IRQ is not routed to EL3.
- Preserve unrelated SCR_EL3 bits.
- Program a valid, 16-byte-aligned `SP_EL2`.
- Return to EL2h with IRQ masked initially.

## 3. EL2 setup

The Non-secure view of GICD_CTLR uses bit 0 to enable Group 1. GICC_CTLR bit 0 enables Group 1 at the CPU interface. The demo sets PMR to 0xFF and BPR to 0.

The vector table:
- Must be aligned to 2048 bytes.
- Uses the Current EL with SPx IRQ slot at VBAR_EL2 + 0x280.
- Saves x0-x30 in a 256-byte stack frame.
- Calls the C dispatcher and restores the interrupted general-purpose context.

This entry does not save V0-V31/FP state and does not support nested IRQ. Compile the C IRQ path with `-mgeneral-regs-only`.

## 4. UART receive interrupt

The code assumes the Allwinner UART register layout:
- RBR/THR/DLL: 0x00
- IER/DLH: 0x04
- FCR: 0x08
- LCR: 0x0C
- LSR: 0x14

UART clock, reset, GPIO mux and baud rate must already be configured. DLAB (LCR bit 7) must be clear before writing IER. IER bit 0 enables Received Data Available interrupt.

The ISR reads LSR.DR and drains RBR until the RX FIFO is empty. It copies bytes to a 256-byte ring buffer. Because one slot is reserved to distinguish full from empty, 255 bytes are usable. When full, the ISR drops the newest byte and increments a counter.

Do not call printf or a blocking TX routine from the ISR. The main loop consumes bytes and performs echo.

## 5. GIC acknowledge and completion

The dispatcher reads GICC_IAR and extracts INTID from bits [9:0]. Preserve the complete IAR value and write that same value to GICC_EOIR after servicing the peripheral. The complete acknowledge value contains source CPU information as well as INTID.

INTIDs 1020-1023 are spurious and must not be EOI'd. For all other valid acknowledged interrupts, this demo EOIs even if the INTID is not recognized, preventing an uncompleted active interrupt.

## 6. Debug checklist

If no interrupt arrives, inspect in this order:

1. UART pinmux, clock, reset, baud and physical RX wiring.
2. UART LCR.DLAB is zero; IER bit 0 is set; LSR.DR changes when bytes arrive.
3. Secure GICD_IGROUPR1 bit 0 is set for Group 1 Non-secure.
4. GICD_ISENABLER1 bit 0 is set.
5. GICD_ITARGETSR[32] targets CPU0.
6. Secure-view GICD_CTLR bit 2 enables Group 1 Non-secure.
7. Non-secure-view GICD_CTLR bit 0 and GICC_CTLR bit 0 are enabled.
8. SCR_EL3.IRQ is clear; DAIF.I is clear after setup.
9. VBAR_EL2 is 2 KiB aligned and SP_EL2 is valid and 16-byte aligned.
10. GICC_IAR returns INTID 32 when the CPU takes the interrupt.

## 7. Important caveats

- The exact UART0 interrupt ID and GIC base addresses must be verified for the board's H5 integration.
- Distributor and CPU-interface register access must be mapped as Device memory with appropriate permissions.
- This example assumes a single CPU and a single active UART RX interrupt.
- If enabling additional UART interrupt causes (line status, modem, timeout), read GIC/UART IIR and service each cause correctly.
- The code is a minimal integration example, not a drop-in replacement for the full TF-A GICv2 driver.
