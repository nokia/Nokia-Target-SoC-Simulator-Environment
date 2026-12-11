<!--
(C) 2026 Nokia
SPDX-License-Identifier: GPL-2.0-only
-->

# TSS PCIe IRQ Example

This example demonstrates the PCI device interrupt capabilities of TSS: MSI-X, MSI, and line-based interrupts.
For details about the model, see [PCIe IRQ Demo Model](../models/pcie-irq.md).

## QEMU Configuration
You can use the provided [QEMU configuration script](../../config/pcie-irq-example/pcie-irq-example-qemu.sh) to run a QEMU instance with pre-configured IRQ endpoints on the `tss-pci-dev` devices. The address space and base address parameters must match those used when starting the `pcie-irq` model.

## TSS Configuration
The TSS startup script for this example is [pcie-irq-example.tss](../../config/pcie-irq-example/pcie-irq-example.tss).
It starts three instances of the `pcie-irq` model, each configured to use a different interrupt type, matching the QEMU configuration.

## Interactive Operation

### Traditional IRQ Mode
- **Input**: Press Enter
- **Action**: Sends an interrupt with the current IRQ register value
- **Output**: `"IRQ Sent <value>"`

### MSI/MSI-X Mode
- **Input**: Press a number (0-9) + Enter
- **Action**: Sends an interrupt on the specified vector
- **Output**: `"MSI/MSI-X Vector <vector> Sent"`
