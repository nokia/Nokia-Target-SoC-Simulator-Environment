<!--
(C) 2026 Nokia
SPDX-License-Identifier: GPL-2.0-only
-->

# Example Counter Model
The example Counter Model is a simple counter device that counts up to a specified maximum value and can generate an interrupt on overflow. It supports auto-restart functionality and is controlled via a set of registers. The counter period is fixed at 1 second **in host time**.

The model has a hard-coded TSS IRQ address space of 7, and the IRQ number is always 0. This means IRQ transactions are sent to address 0x0 in address space 7.

## Usage
### Command Line Arguments
You can map the registers anywhere in the TSS address space using the `epbases` argument:
```bash
./counter epbases=<addressSpace>:<baseAddress>:<size>
```

## Register Map

| Offset | Register Name   | Size   | Access | Description                               |
|--------|----------------|--------|--------|-------------------------------------------|
| 0x00   | counter_value  | 64-bit | RW     | Current value of the counter              |
| 0x08   | counter_max    | 64-bit | RW     | Maximum value before overflow/restart     |
| 0x10   | control_status | 64-bit | RW     | Control and status register               |

### Control/Status Register Bit Fields

| Bit | Name           | Access | Description                                       |
|-----|---------------|--------|----------------------------------------------------|
| 0   | START         | RW     | 0 = Counter stopped, 1 = Counter running           |
| 1   | RESET         | RW     | Write 1 to reset counter      (auto-clears)        |
| 2   | AUTO_RESTART  | RW     | 0 = Stop at max, 1 = Restart from 0 after overflow |
| 3   | IRQ_ENABLE    | RW     | 0 = Interrupts disabled, 1 = Interrupts enabled    |
| 4-63| Reserved      | -      | Not Used                                           |

## Example
See [Counter IRQ example](../examples/counter-irq-example.md) for a complete example with QEMU and Linux.
