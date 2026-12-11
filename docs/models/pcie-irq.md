<!--
(C) 2026 Nokia
SPDX-License-Identifier: GPL-2.0-only
-->

# PCIe IRQ Demo Model

## Overview
This example model demonstrates the PCI device interrupt capabilities of TSS: MSI-X, MSI, and line-based interrupts.

## Features

### Register Interface
The model exposes a simple register bank with three 64-bit registers:

| Offset | Name | Description | Initial Value |
|--------|------|-------------|---------------|
| 0x00 | IRQ Register | Writing 1 to this register will generate a traditional IRQ if configured; 0 clears the IRQ | 0x0 |
| 0x08 | Component Code | Device identification | 0x755e0001 |
| 0x10 | Version Number | Version information | 0x00011000 |

### Interrupt Types Supported
1. **Traditional IRQ**: Line-based interrupts triggered by user input
2. **MSI**: Message Signaled Interrupts with up to 10 vectors
3. **MSI-X**: Enhanced MSI with up to 10 vectors

## Usage

### Command Line Arguments

#### Basic Endpoint Configuration
You can map the registers anywhere in the TSS address space using the `epbases` argument:
```bash
./pcie-irq epbases=<addressSpace>:<baseAddress>:<size>
```
You must also specify an IRQ for IRQ generation to work when writing to offset 0x0.

#### Traditional IRQ Configuration
```bash
./pcie-irq epbases=0:0x10000000:1024 irq=<irqAddrSpace>:<irqBaseAddr>
```

#### MSI Configuration
```bash
./pcie-irq epbases=0:0x10000000:1024 msi=<irqAddrSpace>:<irqBaseAddr>:<vectors>
```

#### MSI-X Configuration
```bash
./pcie-irq epbases=0:0x10000000:1024 msix=<irqAddrSpace>:<irqBaseAddr>:<vectors>
```

## Example
See [PCIe IRQ Example](../examples/pcie-irq-example.md) for a complete example with QEMU and Linux.