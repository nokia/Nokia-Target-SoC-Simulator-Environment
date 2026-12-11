<!--
(C) 2026 Nokia
SPDX-License-Identifier: GPL-2.0-only
-->

# Example 1 Model

A simple multiplier component that computes `a * b` through a register interface. Multiplication is performed by summing in a naive loop, to demonstrate a blocking TSS model.
When this model is compiled with `-O0` and run under QEMU, for example, multiplying large numbers should block QEMU execution for a noticeable time.

## Configuration

Use `epbases=<addressSpace>:<baseAddress>:<sizeBytes>` to configure the model's memory-mapped I/O region.

```bash
ex1 epbases=0:0x17000000:0x1000
```

## Registers

All registers are 64-bit and read/write accessible:

| Offset | Name           | Description                    |
|--------|----------------|--------------------------------|
| 0x00   | component_code | Component identification       |
| 0x08   | version_number | Version information            |
| 0x10   | a              | First operand                  |
| 0x18   | b              | Second operand                 |
| 0x20   | product        | Result of a × b                |
| 0x28   | busy           | Write 1 to start, reads 0 when done |

## Operation

1. Write values to the `a` and `b` registers
2. Write `1` to the `busy` register to start multiplication
3. Poll the `busy` register until it returns `0`
4. Read the result from the `product` register

## Time

The transaction delta time is `100 * b` picoseconds.

## Example

```c
devmem 0x17000010 64 100    # a = 100
devmem 0x17000018 64 50     # b = 50
devmem 0x17000028 64 1      # start multiplication
devmem 0x17000020 64        # read result = 5000
```