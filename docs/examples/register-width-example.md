<!--
(C) 2026 Nokia
SPDX-License-Identifier: GPL-2.0-only
-->

# Register Width Testing Example

This example demonstrates how to test the register width model's transaction size enforcement using devmem commands in Linux.

## Configuration

The TSS startup script for this example is [register-width-example.tss](../../config/register-width-example/register-width-example.tss) and the QEMU launch script is [register-width-example-qemu.sh](../../config/register-width-example/register-width-example-qemu.sh).

The configuration maps the register-width model to address space 0 at base address `0x16000000` in TSS, which is then mapped to physical address `0x16000000` in QEMU for Linux access.

## Running the Example

Run `tss-server` with the register-width startup script:
```bash
tss-server ${TSS_CONFIG_DIR}/register-width-example/register-width-example.tss
```

## Testing Transaction Size Enforcement

### Testing reg64_32_enforced (offset 0x00)

When enforcement is enabled, this register accepts only 64-bit and 32-bit transactions.

**Valid accesses:**
```bash
devmem 0x16000000 64 0x1234567890ABCDEF
devmem 0x16000000 64
devmem 0x16000000 32 0x12345678
devmem 0x16000000 32
```

**Invalid accesses:**
Accesses of invalid sizes (8-bit and 16-bit) trigger a bus error and an error message in the TSS console:
```bash
devmem 0x16000000 8 0xFF
devmem 0x16000000 8
devmem 0x16000000 16 0xEEEE
devmem 0x16000000 16
```

### Testing reg8_flexible (offset 0x08)

This register is configured for 8-bit transactions, but because enforcement is disabled, it accepts any size.

**All transactions succeed:**
Non-8-bit sizes generate a warning in the TSS console, but the transactions still succeed:
```bash
devmem 0x16000008 8 0x42
devmem 0x16000008 8
devmem 0x16000008 16 0x1234
devmem 0x16000008 16
devmem 0x16000008 32 0x12345678
devmem 0x16000008 32
devmem 0x16000008 64 0xFEDCBA9876543210
devmem 0x16000008 64
```

## Related documents

* [Register Width Model](../models/register-width.md)
* [TSS Bridge Device](../tss-qemu/tss-bridge.md)
