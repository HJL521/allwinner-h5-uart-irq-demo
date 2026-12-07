# Allwinner H5 UART0 IRQ Receive Demo

A minimal bare-metal UART0 interrupt-receive example for the Allwinner H5 (Cortex-A53), using AArch64 Non-secure EL2 and the GIC-400 (GICv2).

> **Status:** source template / integration example. It has not been built or hardware-tested in this repository. Adapt the UART clock, pinmux, linker script, startup and toolchain integration to your board project before use.

## Target and assumptions

- SoC: Allwinner H5; board: Orange Pi Zero Plus.
- CPU execution state: AArch64, Non-secure EL2h, using SP_EL2.
- Interrupt controller: GIC-400 / GICv2.
- UART: UART0 at `0x01C28000`.
- UART0 interrupt: GIC INTID 32 (SPI 0; verify against the H5 manual/device tree used by your board).
- Single-core CPU0 demo; no IRQ nesting, SMP, FIQ or FP/SIMD context support.
- UART0 clock, reset, GPIO pinmux, baud rate and basic polling TX are initialized elsewhere.
- EL3 executes the secure-side GIC setup before entering Non-secure EL2. EL2 can access the Non-secure GIC register view and the GIC/UART regions are mapped as Device memory.

## Receive flow

1. EL3 configures UART0's SPI as Non-secure Group 1, sets priority/target/level configuration, enables the SPI and enables Group 1 Non-secure in the Distributor.
2. EL3 sets `SCR_EL3.NS=1`, `SCR_EL3.RW=1`, and leaves `SCR_EL3.IRQ=0` so Non-secure IRQ is not routed back to EL3.
3. EL2 installs the 2 KiB-aligned vector table in `VBAR_EL2`.
4. EL2 enables Group 1 in the Non-secure Distributor and CPU interface, sets `GICC_PMR`, initializes the software ring buffer and enables UART RX-data interrupt in `UART_IER`.
5. CPU IRQ is unmasked with `DAIFCLR #2`.
6. The IRQ entry saves x0-x30, calls `irq_handler_c()`, then restores registers and executes `ERET`.
7. The C handler reads `GICC_IAR`, drains UART RX FIFO into a single-producer/single-consumer ring buffer, then writes the full IAR acknowledge value to `GICC_EOIR`.
8. The main loop consumes bytes and echoes them through an existing polling UART TX routine.

## Repository layout

- `include/gicv2.h`: H5 GIC register offsets and demo API.
- `drivers/gicv2.c`: minimal secure Distributor setup and Non-secure EL2 IRQ handling.
- `include/uart0_irq.h`, `drivers/uart0_irq.c`: UART0 RX IRQ and ring buffer.
- `arch/aarch64/vectors.S`: AArch64 EL2 vector table and IRQ entry.
- `demo/uart_irq_demo.c`: initialization and echo loop.
- `docs/interrupt-flow.md`: integration order and register notes.

## Integration order

### EL3 secure stage

Call `gicv2_el3_uart0_config()` while executing in the Secure state and before entering Non-secure EL2. This function assumes the GIC Distributor is accessible and its security configuration is still under Secure control. It does not initialize every interrupt in the system.

Before ERET to EL2, preserve the existing SCR_EL3 settings and ensure:
- `SCR_EL3.NS = 1`
- `SCR_EL3.RW = 1`
- `SCR_EL3.IRQ = 0` for this Non-secure IRQ-to-EL2 path

Do not blindly overwrite other SCR_EL3 bits. The EL2 entry must use EL2h and have a valid, 16-byte-aligned SP_EL2.

### Non-secure EL2 stage

Call `uart_irq_demo()` after UART0 clock/pinmux/baud initialization. The demo masks IRQ while setting up VBAR, GIC CPU interface and UART receive state, then unmasks IRQ.

The vector table must be retained by the linker and placed at a 2 KiB-aligned address. Example linker fragment:

```ld
.vectors ALIGN(2048) :
{
    KEEP(*(.text.vectors))
}
```

Compile the C interrupt path with `-mgeneral-regs-only` unless you add full FP/SIMD context save/restore.

## Important limitations and checks

- The secure-side Group 1 Non-secure configuration is intentionally separated from the Non-secure EL2 CPU-interface setup. Do not call the secure setup function from EL2.
- The demo assumes the H5 GIC-400 bases `GICD=0x01C81000` and `GICC=0x01C82000`; confirm against the H5 SoC documentation and your memory map.
- Confirm UART0 INTID 32 for the exact H5 interrupt mapping in use.
- The UART register layout is the Allwinner 16550-compatible layout. Ensure DLAB is clear before writing IER.
- RX FIFO is drained until LSR.DR clears. If another UART interrupt cause is enabled later, inspect IIR and handle each cause.
- The ring buffer stores at most 255 bytes (one slot distinguishes full from empty). New bytes are dropped when full; `uart0_rx_dropped()` reports the count.
- The IRQ handler EOIs every valid acknowledged interrupt, including unhandled IDs. Spurious IDs 1020-1023 are not EOI'd.
- Do not enable IRQ until vector table, stack, GIC and UART source are ready.
- No claim of hardware validation is made by this repository.

## Test

1. Initialize UART0 clock, reset, pinmux and baud rate using your existing board code.
2. Run the secure GIC setup in EL3.
3. Enter Non-secure EL2h with a valid SP_EL2.
4. Call `uart_irq_demo()`.
5. Open the UART0 serial terminal with matching baud/format and send text. The demo should echo received bytes.
6. If no IRQ arrives, inspect `SCR_EL3.IRQ`, `DAIF.I`, `GICD_IGROUPR1`, `GICD_ISENABLER1`, `GICD_CTLR`, `GICC_CTLR`, UART `IER`, and UART `LSR.DR`.

## License

MIT. See [LICENSE](LICENSE).
